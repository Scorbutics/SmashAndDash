#include "LakeCave.h"

namespace {
	std::string S(const int v) { return std::to_string(v); }

	dungeon::Tile Base(const lake::Look look) {
		switch (look) {
		case lake::Look::Ice: return dungeon::Tile::LakeIce;
		case lake::Look::Bed: return dungeon::Tile::LakeBed;
		case lake::Look::Lily: return dungeon::Tile::LakeLily;
		case lake::Look::Leaves: return dungeon::Tile::LakeLeaves;
		default: return dungeon::Tile::Floor;
		}
	}

	// The floor of a season (its tileset : tools/render3d/scenes/lake.js) : the nearly bare one 6 blocks in 10, each of the three others
	// 4 in 30, by the block
	dungeon::Tile SeasonFloor(const int season, const int x, const int y) {
		auto h = static_cast<unsigned>(x) * 73856093U ^ static_cast<unsigned>(y) * 19349663U;
		h ^= h >> 13U;
		h *= 0x5bd1e995U;
		h ^= h >> 15U;
		const auto roll = h % 30U;
		const auto v = roll < 18U ? 0 : 1 + static_cast<int>((roll - 18U) / 4U);
		return static_cast<dungeon::Tile>(static_cast<int>(dungeon::Tile::LakeFloor) + season * 4 + v);
	}

	lake::Spot EntrySpot(const lake::Plan& plan) {
		const auto m = lake::Middle(plan, plan.entry);
		return { m.x, m.y + lake::ChamberHeight / 2 };
	}
}

std::string dungeon::LakeMap(const int floor, const int season) {
	return "w_lac_" + S(floor) + "_" + S(season);
}

lake::Plan dungeon::LakePlan(const std::uint64_t seed) {
	return lake::Make(seed * 31 + 7);
}

std::string dungeon::LakeEntry(const lake::Plan& plan, const int season) {
	const auto e = EntrySpot(plan);
	// (A block in from the way out : a teleport ends with a step)
	return LakeMap(0, season) + ", " + S(e.x) + ", " + S(e.y - 1);
}

std::vector<dungeon::Floor> dungeon::LakeFloors(const lake::Plan& plan, const int level, const Mouth& mouth, const int rx, const int ry) {
	auto floors = std::vector<Floor>{};
	// The stairs (in a recess of the top wall of their chamber) : where each one leads, 2 blocks below the other end (a teleport puts the
	// trainer a block behind where it leads, the way it faces, and walks it there : never onto the stairs again)
	auto stairs = std::vector<std::tuple<int, lake::Spot, int, lake::Spot>>{};
	for (const auto& pass : plan.passes) {
		if (pass.stairs) {
			const auto fa = plan.chambers[static_cast<std::size_t>(pass.a)].floor, fb = plan.chambers[static_cast<std::size_t>(pass.b)].floor;
			stairs.emplace_back(fa, lake::StairsSpot(plan, pass.a, true), fb, lake::StairsSpot(plan, pass.b, false));
		}
	}
	const auto region = S(rx) + ", " + S(ry);
	for (auto f = 0; f < lake::Floors; f++) {
		const auto blocks = lake::Draw(plan, f);
		for (auto season = 0; season < lake::Seasons; season++) {
			auto floor = Floor{};
			floor.name = LakeMap(f, season);
			floor.width = blocks.width;
			floor.height = blocks.height;
			floor.base.assign(static_cast<std::size_t>(floor.width * floor.height), Tile::Floor);
			floor.middle.assign(floor.base.size(), Tile::None);
			const auto event = [&floor](const int x, const int y, const int trigger, const std::string& text) {
				floor.events.push_back(S(x) + " " + S(y) + " " + S(trigger) + " " + text);
			};
			for (auto y = 0; y < floor.height; y++) {
				for (auto x = 0; x < floor.width; x++) {
					const auto i = static_cast<std::size_t>(y * floor.width + x);
					const auto cell = blocks.at(x, y);
					const auto look = lake::LookOf(cell, season);
					if (look == lake::Look::Rock) {
						floor.middle[i] = Tile::WallTop;
					} else if (look == lake::Look::Water) {
						floor.middle[i] = Tile::Water;
					} else if (look == lake::Look::IceWall) {
						floor.middle[i] = Tile::LakeIceWall;
					} else if (look == lake::Look::Crystal) {
						floor.base[i] = SeasonFloor(season, x, y);
						floor.middle[i] = Tile::Mushroom;
					} else {
						floor.base[i] = look == lake::Look::Floor ? SeasonFloor(season, x, y) : Base(look);
					}
					if (cell == lake::Cell::Stone) {
						// (A character : Levels/lake.miniska places it as the floor comes)
						event(x, y, 0, "Levels/lake.miniska, stone, " + S(f) + ", " + S(x) + ", " + S(y) + ", " + region);
					} else if (cell == lake::Cell::Goal) {
						event(x, y, 0, "Levels/lake.miniska, goal, " + S(x) + ", " + S(y) + ", " + S(level) + ", " + S(season));
					}
				}
			}
			for (const auto& [fa, down, fb, up] : stairs) {
				if (fa == f) {
					floor.base[static_cast<std::size_t>(down.y * floor.width + down.x)] = Tile::Down;
					// (Its champion on the stairs to the last floor : beaten, they are free)
					if (fb == lake::Floors - 1) {
						event(down.x, down.y, 0, "Levels/lake.miniska, champion, " + S(down.x) + ", " + S(down.y) + ", " + S(level));
					}
					event(down.x, down.y, 2, "Levels/lake.miniska, go, " + S(fb) + ", " + S(up.x) + ", " + S(up.y + 2) + ", " + region);
				}
				if (fb == f) {
					floor.base[static_cast<std::size_t>(up.y * floor.width + up.x)] = Tile::Up;
					event(up.x, up.y, 2, "Levels/lake.miniska, go, " + S(fa) + ", " + S(down.x) + ", " + S(down.y + 2) + ", " + region);
				}
			}
			if (f == 0) {
				// The way out : the bottom edge of the chamber of the entry
				const auto e = EntrySpot(plan);
				const auto i = static_cast<std::size_t>((e.y + 1) * floor.width + e.x);
				floor.middle[i] = Tile::None;
				floor.base[i] = Tile::Mat;
				event(e.x, e.y + 1, 2, "Levels/lake.miniska, out, " + mouth.map + ", " + S(mouth.x) + ", " + S(mouth.y) + ", " + region);
			}
			// As it comes : its wild Pokemon (the chambers, by the seed of the plan), its season told
			auto chambers = std::string{};
			for (auto c = 0; c < static_cast<int>(plan.chambers.size()); c++) {
				if (plan.chambers[static_cast<std::size_t>(c)].floor == f && c != plan.entry && c != plan.goal) {
					const auto m = lake::Middle(plan, c);
					chambers += ", " + S(m.x) + ", " + S(m.y);
				}
			}
			event(0, 0, 0, "Levels/lake.miniska, floor, " + S(f) + ", " + S(season) + ", " + S(level) + ", " + S(static_cast<int>(plan.seed % 1000)) + chambers);
			FinishWalls(floor);
			// (Its wall faces : the ones of its season)
			for (auto& tile : floor.middle) {
				if (tile == Tile::WallFace) {
					tile = static_cast<Tile>(static_cast<int>(Tile::LakeFace) + season);
				}
			}
			floors.push_back(std::move(floor));
		}
	}
	return floors;
}
