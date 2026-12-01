#include <algorithm>
#include <cstdlib>
#include <stdexcept>
#include "ScreenModel.h"

Ui::Color4 Ui::ParseColor(const std::string& text) {
	const auto valid = (text.size() == 7 || text.size() == 9) && text[0] == '#' && text.find_first_not_of("0123456789abcdefABCDEF", 1) == std::string::npos;
	if (!valid) {
		throw std::runtime_error("\"" + text + "\" is not a colour (#rrggbb or #rrggbbaa)");
	}
	const auto part = [&text](std::size_t at) { return static_cast<unsigned char>(std::stoi(text.substr(at, 2), nullptr, 16)); };
	return Color4{ part(1), part(3), part(5), text.size() == 9 ? part(7) : static_cast<unsigned char>(255) };
}

namespace Ui {
bool ScreenModel::open(std::weak_ptr<void> owner, int width, int height, bool battle) {
	if (m_active && !orphan()) {
		return false;
	}
	close();
	m_active = true;
	m_battle = battle;
	m_limit = 0;
	m_owner = std::move(owner);
	m_width = width;
	m_height = height;
	m_notice.clear();
	m_layers.emplace_back();
	return true;
}

void ScreenModel::close() {
	m_active = false;
	m_layers.clear();
	m_events.clear();
}

void ScreenModel::push() {
	if (m_active) {
		// (What was asked to the layer below is not for this one)
		m_events.clear();
		m_layers.emplace_back();
	}
}

void ScreenModel::pop() {
	if (m_layers.size() > 1) {
		m_events.clear();
		m_layers.pop_back();
	}
}

void ScreenModel::clear() {
	if (m_active) {
		m_layers.back().nodes.clear();
	}
}

int ScreenModel::add(ScreenNode node) {
	if (!m_active) {
		return 0;
	}
	if (node.parent != 0) {
		const auto* parent = find(node.parent);
		if (parent == nullptr) {
			throw std::runtime_error("no node " + std::to_string(node.parent) + " on the screen");
		}
		node.box.x += parent->box.x;
		node.box.y += parent->box.y;
		node.item = parent->kind == NodeKind::Item ? parent->id : parent->item;
		node.bindShown = parent->bindShown;
		node.bindX = parent->bindX;
		node.bindY = parent->bindY;
		node.slideX += parent->slideX;
		node.slideY += parent->slideY;
	}
	auto& layer = m_layers.back();
	if (node.kind == NodeKind::Item) {
		if (node.key.empty()) {
			throw std::runtime_error("an item of a screen has a key");
		}
		for (const auto& other : layer.nodes) {
			if (other.kind == NodeKind::Item && other.key == node.key) {
				throw std::runtime_error("two items \"" + node.key + "\" on the screen");
			}
		}
		if (layer.focus.empty()) {
			layer.focus = node.key;
		}
	}
	node.id = m_nextId++;
	layer.nodes.push_back(std::move(node));
	return layer.nodes.back().id;
}

ScreenNode* ScreenModel::find(int id) {
	for (auto& layer : m_layers) {
		for (auto& node : layer.nodes) {
			if (node.id == id) {
				return &node;
			}
		}
	}
	return nullptr;
}

float ScreenModel::value(const std::string& name, float fallback) const {
	const auto found = m_values.find(name);
	return found == m_values.end() ? fallback : found->second;
}

std::string ScreenModel::text(const std::string& name) const {
	const auto found = m_texts.find(name);
	return found == m_texts.end() ? std::string{} : found->second;
}

const ScreenBox* ScreenModel::itemBox(const std::string& key) const {
	for (const auto& layer : m_layers) {
		for (const auto& node : layer.nodes) {
			if (node.kind == NodeKind::Item && node.key == key) {
				return &node.box;
			}
		}
	}
	return nullptr;
}

const ScreenNode* ScreenModel::focusedNode() const {
	if (m_layers.empty()) {
		return nullptr;
	}
	const ScreenNode* first = nullptr;
	for (const auto& node : m_layers.back().nodes) {
		if (node.kind == NodeKind::Item) {
			if (node.key == m_layers.back().focus) {
				return &node;
			}
			first = first == nullptr ? &node : first;
		}
	}
	// (The one that had it is not there anymore)
	return first;
}

std::string ScreenModel::focused() const {
	const auto* node = focusedNode();
	return node == nullptr ? "" : node->key;
}

void ScreenModel::focus(const std::string& key) {
	if (m_active) {
		m_layers.back().focus = key;
	}
}

bool ScreenModel::hasFocus(const ScreenLayer& layer, const ScreenNode& node) const {
	const auto id = node.kind == NodeKind::Item ? node.id : node.item;
	if (id == 0) {
		return false;
	}
	if (!m_layers.empty() && &layer == &m_layers.back()) {
		const auto* focused = focusedNode();
		return focused != nullptr && focused->id == id;
	}
	// A layer under another keeps its focus shown
	return std::any_of(layer.nodes.begin(), layer.nodes.end(), [&](const ScreenNode& n) { return n.id == id && n.key == layer.focus; });
}

void ScreenModel::update(unsigned int elapsed, int width, int height, bool large) {
	if (!m_active) {
		return;
	}
	m_noticeAge += elapsed;
	for (auto& layer : m_layers) {
		layer.age += elapsed;
	}
	if (m_limit > 0) {
		m_limit = m_limit > elapsed ? m_limit - elapsed : 0;
		if (m_limit == 0) {
			event("timeout", "");
		}
	}
	if (width != m_width || height != m_height || large != m_large) {
		m_large = large;
		m_width = width;
		m_height = height;
		event("resize", "");
	}
}

void ScreenModel::setFocus(const std::string& key) {
	if (m_layers.back().focus != key) {
		m_layers.back().focus = key;
		event("focus", key);
	}
}

void ScreenModel::move(int dx, int dy) {
	if (!m_active) {
		return;
	}
	const auto horizontal = dx != 0;
	const auto* edge = horizontal ? (dx < 0 ? "left" : "right") : (dy < 0 ? "up" : "down");
	const auto* from = focusedNode();
	const ScreenNode* best = nullptr;
	auto bestScore = 0L;
	if (from != nullptr) {
		const auto center = [](const ScreenNode& n, bool x) { return x ? 2 * n.box.x + n.box.w : 2 * n.box.y + n.box.h; };
		for (const auto& node : m_layers.back().nodes) {
			if (node.kind != NodeKind::Item || node.id == from->id || node.group != from->group) {
				continue;
			}
			const auto sign = horizontal ? dx : dy;
			const auto ahead = sign * (center(node, horizontal) - center(*from, horizontal));
			const auto beside = std::abs(center(node, !horizontal) - center(*from, !horizontal));
			const auto overlaps = horizontal
				? node.box.y < from->box.y + from->box.h && from->box.y < node.box.y + node.box.h
				: node.box.x < from->box.x + from->box.w && from->box.x < node.box.x + node.box.w;
			// Straight ahead first ; sideways, what is not in front is better than nothing (a list beside a short grid)
			// (A neighbour of the same column that is a little off is not beside)
			const auto sameColumn = node.box.x < from->box.x + from->box.w && from->box.x < node.box.x + node.box.w;
			if (ahead <= 0 || (horizontal ? sameColumn : !overlaps)) {
				continue;
			}
			const auto score = static_cast<long>(ahead) + 2L * beside + (overlaps ? 0L : 100000L);
			if (best == nullptr || score < bestScore) {
				best = &node;
				bestScore = score;
			}
		}
	}
	if (best == nullptr || (horizontal && from != nullptr && from->adjustable)) {
		event("edge", edge);
	} else {
		setFocus(std::string{ best->key });
	}
}

void ScreenModel::choose() {
	const auto key = focused();
	if (m_active && !key.empty()) {
		event("choose", key);
	}
}

void ScreenModel::press(int hotkey) {
	if (!m_active || hotkey <= 0) {
		return;
	}
	for (const auto& node : m_layers.back().nodes) {
		if (node.kind == NodeKind::Item && node.hotkey == hotkey) {
			const auto key = node.key;
			setFocus(key);
			event("choose", key);
			return;
		}
	}
}

void ScreenModel::back() {
	if (m_active) {
		event("back", "");
	}
}

void ScreenModel::pointAt(int x, int y, bool moved, bool clicked) {
	if (!m_active || (!moved && !clicked)) {
		return;
	}
	// The last drawn is above
	const auto& nodes = m_layers.back().nodes;
	for (auto it = nodes.rbegin(); it != nodes.rend(); ++it) {
		const auto& box = it->box;
		if (it->kind == NodeKind::Item && x >= box.x && x < box.x + box.w && y >= box.y && y < box.y + box.h) {
			const auto key = it->key;
			const auto id = it->id;
			setFocus(key);
			if (clicked) {
				for (const auto& other : nodes) {
					const auto& bar = other.box;
					if (other.slider && other.item == id && x >= bar.x && x <= bar.x + bar.w && bar.w > 0) {
						m_slid = (100 * (x - bar.x) + bar.w / 2) / bar.w;
						event("slide", key);
						return;
					}
				}
				event("choose", key);
			}
			return;
		}
	}
	// Beside the items of a layer over the others (a small menu) : out of it
	if (clicked && m_layers.size() > 1) {
		event("back", "");
	}
}

void ScreenModel::event(std::string kind, std::string value) {
	// The script is told of the last focus only
	if (kind == "focus" && !m_events.empty() && m_events.back().kind == "focus") {
		m_events.pop_back();
	}
	m_events.push_back(ScreenEvent{ std::move(kind), std::move(value) });
}

ScreenEvent ScreenModel::next() {
	if (!m_active || m_events.empty()) {
		return ScreenEvent{ "closed", "" };
	}
	auto event = std::move(m_events.front());
	m_events.pop_front();
	return event;
}

void ScreenModel::notice(std::string text) {
	m_notice = std::move(text);
	m_noticeAge = 0;
}
}
