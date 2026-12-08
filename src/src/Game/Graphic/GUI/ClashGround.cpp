#include "Game/__internalConfig/LoggerConfig.h"
#include "ClashArena.h"
#include "ClashArt.h"
#include "Draw.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <unordered_map>
#include <unordered_set>
#include <SDL3/SDL.h>
#include "Core/Draw/Renderer.h"
#include "Core/ECS/EntityManager.h"
#include "Core/ECS/Basics/Physic/PositionComponent.h"
#include "Core/ECS/Basics/Physic/HitboxComponent.h"
#include "Core/Utils/SpritePath.h"
#include "Core/Utils/SkaConstants.h"
#include "Graphic/GraphicComponent.h"
#include "Graphic/SDLSurface.h"
#include "Graphic/System/CameraSystem.h"
#include "World/TileWorld.h"
#include "World/Tileset.h"
#include "../../Gameplay/Fight/BattleComponent.h"
#include "../../Gameplay/Mobs/Grade.h"
#include "../../Gameplay/Fight/BattleEffects.h"
#include "BattleAuras.h"
#include "../../Gameplay/Fight/FighterComponent.h"
#include "../../Gameplay/World/WorldState.h"
#include "../../Gameplay/Fight/BattleRules.h"
#include "../../Gameplay/World/Generation/Png.h"

// The battleground of a clash : the tiles around it, rebuilt in perspective (ClashArena)
using namespace clash;

void ClashArena::capture() const {
	const auto& turn = m_stage.turn;
	if (m_captured == turn.id) {
		return;
	}
	m_captured = turn.id;
	auto& world = m_worldState.getWorld();
	const auto blockSize = static_cast<float>(world.getBlockSize());
	const auto& profile = world.getCollisionProfile();
	const auto block = [&](ska::EntityId entity, ska::Point<float> fallback) {
		if (!m_entities.hasComponent<ska::PositionComponent>(entity) || !m_entities.hasComponent<ska::HitboxComponent>(entity)) {
			return fallback;
		}
		const auto center = ska::PositionComponent::getCenterPosition(m_entities.getComponent<ska::PositionComponent>(entity), m_entities.getComponent<ska::HitboxComponent>(entity));
		return ska::Point<float>{ center.x / blockSize, center.y / blockSize };
	};
	const auto middle = ska::Point<float>{ turn.center.x / blockSize, turn.center.y / blockSize };
	const auto player = block(turn.player, middle);
	m_clashX = static_cast<int>(middle.x);
	m_clashY = static_cast<int>(middle.y);
	m_centerX = static_cast<int>(player.x);
	m_centerY = static_cast<int>(player.y);
	m_cells.clear();
	m_sheets.clear();
	const auto layers = std::min<std::size_t>(3, profile.layers());
	for (auto y = m_centerY - Radius; y <= m_centerY + Radius; y++) {
		for (auto x = m_centerX - Radius; x <= m_centerX + Radius; x++) {
			auto cell = Cell{};
			cell.x = x;
			cell.y = y;
			if (x >= 0 && y >= 0 && static_cast<std::size_t>(x) < profile.getBlocksX() && static_cast<std::size_t>(y) < profile.getBlocksY()) {
				// The tileset of its chunk
				const auto& tileset = m_worldState.getTileset({ x, y });
				const auto known = std::find(m_sheets.begin(), m_sheets.end(), &tileset);
				cell.sheet = static_cast<int>(known - m_sheets.begin());
				if (known == m_sheets.end()) {
					m_sheets.push_back(&tileset);
				}
				for (auto layer = std::size_t{ 0 }; layer < layers; layer++) {
					const auto* tile = profile.getBlock(layer, static_cast<std::size_t>(x), static_cast<std::size_t>(y));
					if (tile != nullptr) {
						cell.clips[layer] = tileset.getAnimation(tile->id).animation.getOffsetBase();
						cell.bases[layer] = tileset.getTile(tile->id).properties.base;
					}
				}
			}
			m_cells.push_back(cell);
		}
	}
	m_laidOut = ska::Point<int>{};
}

const ClashArena::Cell* ClashArena::cell(int x, int y) const {
	constexpr auto Side = 2 * Radius + 1;
	const auto cx = x - (m_centerX - Radius);
	const auto cy = y - (m_centerY - Radius);
	if (m_cells.empty() || cx < 0 || cy < 0 || cx >= Side || cy >= Side) {
		return nullptr;
	}
	return &m_cells[static_cast<std::size_t>(cy * Side + cx)];
}

const ClashArena::Cell* ClashArena::wrapped(int x, int y) const {
	// Beyond the blocks kept, the ground goes on as a mirror of them
	constexpr auto Side = 2 * Radius + 1;
	const auto mirror = [](int v) {
		const auto period = 2 * Side;
		v = ((v % period) + period) % period;
		return v < Side ? v : period - 1 - v;
	};
	return cell(m_centerX - Radius + mirror(x - (m_centerX - Radius)), m_centerY - Radius + mirror(y - (m_centerY - Radius)));
}

ClashArena::View ClashArena::view() const {
	const auto screen = screenSize();
	const auto w = static_cast<float>(screen.x);
	const auto h = static_cast<float>(screen.y);
	auto v = View{};
	v.width = w;
	v.horizon = h * 0.42F;
	// The chromis of the player at 0.69 of the height : its block, "PlayerDepth" from the camera
	v.focal = (h * 0.69F - v.horizon) * PlayerDepth / CameraHeight;
	const auto playerSize = v.focal / PlayerDepth;
	v.lateral = (w * 0.5F - w * 0.26F) / playerSize + std::sin(static_cast<float>(m_time) / 3300.F) * 0.7F;
	// The opponent, in front, on the right
	const auto opponentDepth = CameraHeight * v.focal / (h * 0.16F);
	v.opponentForward = opponentDepth - PlayerDepth;
	v.opponentLateral = (w * 0.5F - w * 0.26F) / playerSize + (w * 0.71F - w * 0.5F) / (v.focal / opponentDepth);
	return v;
}

ska::Point<float> ClashArena::project(const View& v, float forward, float lateral, float up, float* size) const {
	const auto z = std::max(0.2F, PlayerDepth + forward);
	const auto s = v.focal / z;
	if (size != nullptr) {
		*size = s;
	}
	return ska::Point<float>{ v.width / 2.F + (lateral - v.lateral) * s, v.horizon + (CameraHeight - up) * s };
}

void ClashArena::layout(int width, int height) const {
	if (m_laidOut.x == width && m_laidOut.y == height) {
		return;
	}
	m_laidOut = ska::Point<int>{ width, height };
	m_ground.clear();
	m_standing.clear();
	m_rows.clear();
	const auto v = view();
	// The battleground looks north, as the tiles are drawn, wherever the opponent is : the columns of an object stay side by
	// side, at the same distance (seen from the side, they would be at different distances : apart by the parallax)
	const auto at = [&](int forward, int lateral) {
		return ska::Point<int>{ m_centerX + lateral, m_centerY - forward };
	};
	// The ground where a tile stands (a wall, a cliff) : the flat ground of the block of the player, else any
	auto fallback = std::optional<ska::Rectangle>{};
	auto fallbackSheet = 0;
	if (const auto* own = cell(m_centerX, m_centerY); own != nullptr && own->clips[0].has_value() && own->bases[0] < 0) {
		fallback = own->clips[0];
		fallbackSheet = own->sheet;
	}
	for (const auto& c : m_cells) {
		if (!fallback.has_value() && c.clips[0].has_value() && c.bases[0] < 0) {
			fallback = c.clips[0];
			fallbackSheet = c.sheet;
		}
	}
	const auto shadeOf = [](float forward) { return Byte(255.F - Clamp01(forward / static_cast<float>(FarRow)) * 135.F); };
	const auto delayOf = [](float forward) { return 60.F + (1.F - Clamp01(forward / static_cast<float>(FarRow))) * 420.F; };

	// The ground : its flat tiles, row by row from the farthest
	for (auto forward = FarRow; forward >= NearRow; forward--) {
		if (fallback.has_value()) {
			auto row = Piece{};
			row.clip = *fallback;
			row.sheet = fallbackSheet;
			row.forward = static_cast<float>(forward);
			row.floor = true;
			row.shade = shadeOf(static_cast<float>(forward));
			row.delay = delayOf(static_cast<float>(forward));
			m_rows.push_back(row);
		}
		for (auto lateral = -SideBlocks; lateral <= SideBlocks; lateral++) {
			const auto block = at(forward, lateral);
			const auto* c = wrapped(block.x, block.y);
			if (c == nullptr) {
				continue;
			}
			auto piece = Piece{};
			piece.forward = static_cast<float>(forward);
			piece.lateral = static_cast<float>(lateral);
			piece.floor = true;
			piece.shade = shadeOf(piece.forward);
			piece.seed = Hash(block.x, block.y, 7);
			piece.delay = delayOf(piece.forward) + piece.seed * 60.F;
			const auto own = c->clips[0].has_value() && c->bases[0] < 0;
			const auto ground = own ? c->clips[0] : fallback;
			if (ground.has_value()) {
				piece.clip = *ground;
				piece.sheet = own ? c->sheet : fallbackSheet;
				m_ground.push_back(piece);
			}
			// The flat tiles over it (a carpet, a path)
			for (auto layer = 1; layer < 3; layer++) {
				const auto index = static_cast<std::size_t>(layer);
				if (c->clips[index].has_value() && c->bases[index] < 0) {
					piece.clip = *c->clips[index];
					piece.sheet = c->sheet;
					m_ground.push_back(piece);
				}
			}
		}
	}

	// The tiles that stand (their depth : the block of their object on the ground, how high they are) : upright, as the
	// trees and the signs of the racing games, scaled by their distance
	// The ground around each tile that stands (its neighbour), to cut it out of the tile
	// By tile : its sheet, its place in it
	auto grounds = std::map<std::array<int, 3>, std::vector<ska::Rectangle>>{};
	const auto groundsNear = [&](const Cell& c, std::vector<ska::Rectangle>& found) {
		for (auto dy = -2; dy <= 2; dy++) {
			for (auto dx = -2; dx <= 2; dx++) {
				const auto* n = cell(c.x + dx, c.y + dy);
				// (Of the same tileset)
				if (n != nullptr && n->sheet == c.sheet && n->clips[0].has_value() && n->bases[0] < 0) {
					const auto& clip = *n->clips[0];
					if (std::none_of(found.begin(), found.end(), [&clip](const ska::Rectangle& r) { return r.x == clip.x && r.y == clip.y; })) {
						found.push_back(clip);
					}
				}
			}
		}
	};
	// The objects : the tiles that stand, side by side, on the same row of the ground (a tree, a house, a row of trees).
	// An object is drawn whole or not at all : not when it goes beyond the blocks kept, behind the camera or too far
	struct Node { const Cell* cell; int layer; int baseY; };
	auto nodes = std::vector<Node>{};
	auto byCell = std::map<std::pair<int, int>, std::vector<std::size_t>>{};
	for (const auto& c : m_cells) {
		for (auto layer = 0; layer < 3; layer++) {
			const auto index = static_cast<std::size_t>(layer);
			if (c.clips[index].has_value() && c.bases[index] >= 0) {
				byCell[{ c.x, c.y }].push_back(nodes.size());
				nodes.push_back(Node{ &c, layer, c.y + c.bases[index] });
			}
		}
	}
	auto parent = std::vector<std::size_t>(nodes.size());
	for (auto i = std::size_t{ 0 }; i < parent.size(); i++) {
		parent[i] = i;
	}
	const auto root = [&parent](std::size_t i) {
		while (parent[i] != i) {
			parent[i] = parent[parent[i]];
			i = parent[i];
		}
		return i;
	};
	for (auto i = std::size_t{ 0 }; i < nodes.size(); i++) {
		const int around[][2] = { { 0, 0 }, { 1, 0 }, { 0, 1 } };
		for (const auto& d : around) {
			const auto found = byCell.find({ nodes[i].cell->x + d[0], nodes[i].cell->y + d[1] });
			if (found == byCell.end()) {
				continue;
			}
			for (const auto j : found->second) {
				if (j != i && nodes[j].baseY == nodes[i].baseY) {
					parent[root(j)] = root(i);
				}
			}
		}
	}
	auto dropped = std::vector<char>(nodes.size(), 0);
	for (auto i = std::size_t{ 0 }; i < nodes.size(); i++) {
		const auto& n = nodes[i];
		const auto forward = static_cast<float>(m_centerY - n.baseY);
		const auto border = std::abs(n.cell->x - m_centerX) >= Radius - 1 || std::abs(n.cell->y - m_centerY) >= Radius - 1;
		if (border || forward < -0.5F || forward > static_cast<float>(FarRow)) {
			dropped[root(i)] = 1;
		}
	}
	for (auto i = std::size_t{ 0 }; i < nodes.size(); i++) {
		if (dropped[root(i)] != 0) {
			continue;
		}
		const auto& c = *nodes[i].cell;
		const auto layer = nodes[i].layer;
		const auto index = static_cast<std::size_t>(layer);
		const auto forward = static_cast<float>(m_centerY - nodes[i].baseY);
		const auto lateral = static_cast<float>(c.x - m_centerX);
		auto piece = Piece{};
		piece.clip = *c.clips[index];
		piece.sheet = c.sheet;
		const auto key = std::array<int, 3>{ c.sheet, piece.clip.x, piece.clip.y };
		// The two lowest rows of an object (a trunk and the foliage over it, the base of a wall) : drawn over the ground
		if (c.bases[index] <= 1) {
			groundsNear(c, grounds[key]);
		}
		piece.forward = forward;
		piece.lateral = lateral;
		piece.up = static_cast<float>(c.bases[index]) + 0.5F;
		piece.shade = shadeOf(forward);
		// The tiles of an object come together
		piece.seed = Hash(static_cast<int>(root(i)), 3);
		piece.delay = 280.F + (1.F - Clamp01(forward / static_cast<float>(FarRow))) * 360.F + piece.seed * 120.F;
		m_standing.push_back(piece);
	}
	// The farthest first, the lowest first
	std::stable_sort(m_standing.begin(), m_standing.end(), [](const Piece& a, const Piece& b) {
		return a.forward != b.forward ? a.forward > b.forward : a.up < b.up;
	});
	cutGround(grounds);
}

void ClashArena::cutGround(const std::map<std::array<int, 3>, std::vector<ska::Rectangle>>& grounds) const {
	m_standingTiles.clear();
	for (auto sheet = 0; sheet < static_cast<int>(m_sheets.size()); sheet++) {
		cutGround(sheet, grounds);
	}
}

void ClashArena::cutGround(int sheet, const std::map<std::array<int, 3>, std::vector<ska::Rectangle>>& grounds) const {
	const auto first = grounds.lower_bound({ sheet, 0, 0 });
	if (first == grounds.end() || first->first[0] != sheet) {
		return;
	}
	// The transparent colour of the tilesets (the colour key of the textures)
	constexpr std::uint8_t Key[] = { ska::Texture::DEFAULT_T_RED, ska::Texture::DEFAULT_T_GREEN, ska::Texture::DEFAULT_T_BLUE };
	try {
		auto image = worldgen::ReadPng(m_sheets[static_cast<std::size_t>(sheet)]->getName() + ".png");
		const auto isKey = [&](const std::uint8_t* p) { return p[0] == Key[0] && p[1] == Key[1] && p[2] == Key[2]; };
		for (auto it = first; it != grounds.end() && it->first[0] == sheet; ++it) {
			const auto at = std::make_pair(it->first[1], it->first[2]);
			const auto& near = it->second;
			if (near.empty()) {
				continue;
			}
			const auto size = std::min(near.front().w, near.front().h);
			if (at.first + size > image.width || at.second + size > image.height) {
				continue;
			}
			// The colours of the grounds around it
			auto palette = std::vector<std::array<int, 3>>{};
			auto inPalette = std::unordered_set<std::uint32_t>{};
			const auto packed = [](const std::uint8_t* p) { return static_cast<std::uint32_t>(p[0]) << 16U | static_cast<std::uint32_t>(p[1]) << 8U | p[2]; };
			for (const auto& ground : near) {
				if (ground.x + size > image.width || ground.y + size > image.height) {
					continue;
				}
				for (auto j = 0; j < size; j++) {
					for (auto i = 0; i < size; i++) {
						const auto* g = image.at(ground.x + i, ground.y + j);
						if (isKey(g)) {
							continue;
						}
						if (inPalette.insert(packed(g)).second) {
							palette.push_back({ g[0], g[1], g[2] });
						}
					}
				}
			}
			// A pixel of the ground, or of its shadow (a colour of the ground, darker)
			const auto likeGround = [&](const std::uint8_t* t) {
				for (const auto& c : palette) {
					if (std::abs(t[0] - c[0]) + std::abs(t[1] - c[1]) + std::abs(t[2] - c[2]) <= 9) {
						return true;
					}
					if (c[0] > 12 && c[1] > 12 && c[2] > 12) {
						const auto r = static_cast<float>(t[0]) / static_cast<float>(c[0]);
						const auto g = static_cast<float>(t[1]) / static_cast<float>(c[1]);
						const auto b = static_cast<float>(t[2]) / static_cast<float>(c[2]);
						if (r > 0.35F && r < 0.97F && std::abs(r - g) < 0.05F && std::abs(r - b) < 0.05F) {
							return true;
						}
					}
				}
				return false;
			};
			// (Each colour asked once : the palette is walked through for it)
			auto asked = std::unordered_map<std::uint32_t, bool>{};
			const auto groundLike = [&](const std::uint8_t* t) {
				const auto found = asked.find(packed(t));
				return found != asked.end() ? found->second : asked.emplace(packed(t), likeGround(t)).first->second;
			};
			// From the border of the tile inwards : the ground around the object (not the pixels inside it of the same colour)
			auto cut = std::vector<char>(static_cast<std::size_t>(size * size), 0);
			auto stack = std::vector<std::pair<int, int>>{};
			for (auto k = 0; k < size; k++) {
				stack.emplace_back(k, 0);
				stack.emplace_back(k, size - 1);
				stack.emplace_back(0, k);
				stack.emplace_back(size - 1, k);
			}
			while (!stack.empty()) {
				const auto [i, j] = stack.back();
				stack.pop_back();
				if (i < 0 || j < 0 || i >= size || j >= size) {
					continue;
				}
				auto& done = cut[static_cast<std::size_t>(j * size + i)];
				if (done != 0) {
					continue;
				}
				auto* t = image.at(at.first + i, at.second + j);
				if (!isKey(t) && !groundLike(t)) {
					continue;
				}
				done = 1;
				t[0] = Key[0];
				t[1] = Key[1];
				t[2] = Key[2];
				stack.emplace_back(i + 1, j);
				stack.emplace_back(i - 1, j);
				stack.emplace_back(i, j + 1);
				stack.emplace_back(i, j - 1);
			}
		}
		// A new name each time (the textures are kept by their name)
		static auto made = 0U;
		const auto key = ska::Color{ Key[0], Key[1], Key[2], 255 };
		auto surface = ska::SDLSurface{};
		surface.loadFromRgb(image.rgb.data(), image.width, image.height, &key);
		auto texture = ska::Texture{};
		texture.load("sad_clash_tiles_" + std::to_string(++made), std::move(surface));
		if (texture.getWidth() > 0) {
			m_standingTiles.insert_or_assign(sheet, std::move(texture));
		}
	} catch (const std::exception& e) {
		SLOG(ska::LogLevel::Warn) << "Clash : the tiles that stand keep their ground (" << e.what() << ")";
	}
}

void ClashArena::tile(ska::Renderer& renderer, int sheet, const ska::Rectangle& clip, float x, float y, float width, float height, double angle, unsigned char alpha, unsigned char shade, unsigned char flash, bool standing) const {
	if (alpha == 0 || clip.w <= 0 || clip.h <= 0 || sheet < 0 || sheet >= static_cast<int>(m_sheets.size())) {
		return;
	}
	const auto cut = standing ? m_standingTiles.find(sheet) : m_standingTiles.end();
	const auto& texture = cut != m_standingTiles.end() ? cut->second : m_sheets[static_cast<std::size_t>(sheet)]->getTexture();
	auto effect = ska::RenderEffect{};
	effect.scaleX = width / static_cast<float>(clip.w);
	effect.scaleY = height / static_cast<float>(clip.h);
	effect.anchorBottom = false;
	effect.alpha = alpha;
	effect.red = shade;
	effect.green = shade;
	effect.blue = shade;
	effect.flash = flash;
	effect.pixelArt = true;
	renderer.setEffect(&effect);
	renderer.render(texture, static_cast<int>(x) - clip.w / 2, static_cast<int>(y) - clip.h / 2, &clip, angle, nullptr);
	renderer.setEffect(nullptr);
}

void ClashArena::renderPieces(Ui::Canvas& canvas, const std::vector<Piece>& pieces, float build, float scatter, ska::Point<int> offset, float from, float to) const {
	const auto screen = screenSize();
	const auto w = static_cast<float>(screen.x);
	const auto h = static_cast<float>(screen.y);
	auto& renderer = canvas.renderer();
	const auto v = view();
	for (const auto& piece : pieces) {
		if (piece.forward < from || piece.forward >= to) {
			continue;
		}
		const auto p = (build - piece.delay) / 340.F;
		if (p <= 0.F) {
			continue;
		}
		auto size = 0.F;
		auto x = 0.F;
		auto y = 0.F;
		auto width = 0.F;
		auto height = 0.F;
		if (piece.floor) {
			// Its row : from the far edge of the block to its near edge
			const auto far = project(v, piece.forward + 0.5F, piece.lateral, 0.F, &size);
			const auto near = project(v, piece.forward - 0.5F, piece.lateral, 0.F);
			const auto centre = project(v, piece.forward, piece.lateral, 0.F, &size);
			x = centre.x;
			y = (far.y + near.y) / 2.F;
			width = size + 2.F;
			height = near.y - far.y + 2.F;
		} else {
			const auto centre = project(v, piece.forward, piece.lateral, piece.up, &size);
			x = centre.x;
			y = centre.y;
			// A pixel over its neighbours : no seam between the columns, whatever the rounding
			width = size + 2.F;
			height = size + 2.F;
		}
		x += static_cast<float>(offset.x);
		y += static_cast<float>(offset.y);
		auto angle = 0.F;
		auto alpha = Clamp01(p * 3.F);
		auto flash = 0.F;
		if (p < 1.F) {
			if (piece.floor) {
				// It flies in from where it broke
				const auto from = piece.seed * 2.F * Pi;
				const auto back = 1.F - EaseOutBack(p);
				x += std::cos(from) * w * 0.6F * back;
				y += (std::sin(from) * h * 0.5F - h * 0.3F) * back;
				angle = (piece.seed > 0.5F ? 1.F : -1.F) * 360.F * (1.F - EaseOut(p));
			} else {
				// It rises from its block on the ground
				const auto ground = project(v, piece.forward, piece.lateral, 0.F).y + static_cast<float>(offset.y);
				y = ground - (ground - y) * EaseOutBack(p);
				height *= std::max(0.05F, EaseOutBack(p));
			}
			flash = p > 0.85F ? 255.F * (1.F - (p - 0.85F) / 0.15F) * 0.6F : 0.F;
		}
		if (scatter >= 0.F) {
			// It breaks away
			const auto q = Clamp01((scatter - piece.seed * 220.F) / 520.F);
			const auto dx = x - w / 2.F;
			const auto dy = y - h * 0.55F;
			const auto length = std::max(1.F, std::sqrt(dx * dx + dy * dy));
			x += dx / length * EaseIn(q) * w * 0.8F;
			y += (dy / length * EaseIn(q) - 0.3F * q) * h * 0.8F;
			angle += (piece.seed > 0.5F ? 1.F : -1.F) * 420.F * q;
			alpha *= 1.F - q;
		}
		if (alpha <= 0.F || x + width < -20.F || x - width > w + 20.F || y + height < -20.F || y - height > h + 20.F) {
			continue;
		}
		tile(renderer, piece.sheet, piece.clip, x, y, width, height, static_cast<double>(angle), Byte(255.F * alpha), piece.shade, Byte(flash), !piece.floor);
	}
}
