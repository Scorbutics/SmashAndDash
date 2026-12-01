#include "Painted.h"
#include <algorithm>
#include <cmath>
#include <istream>
#include <ostream>

namespace {
	int FloorDiv(int a, int b) { return a >= 0 ? a / b : -((b - 1 - a) / b); }
	std::size_t Index(int cellX, int cellY) {
		using chunks::Painted;
		const auto x = cellX - FloorDiv(cellX, Painted::Side) * Painted::Side;
		const auto y = cellY - FloorDiv(cellY, Painted::Side) * Painted::Side;
		return static_cast<std::size_t>(y * Painted::Side + x);
	}
}

bool chunks::Painted::get(const int cellX, const int cellY) const {
	const auto found = m_chunks.find({ FloorDiv(cellX, Side), FloorDiv(cellY, Side) });
	return found != m_chunks.end() && found->second[Index(cellX, cellY)];
}

bool chunks::Painted::set(const int cellX, const int cellY) {
	auto& bits = m_chunks[{ FloorDiv(cellX, Side), FloorDiv(cellY, Side) }];
	const auto index = Index(cellX, cellY);
	if (bits[index]) {
		return false;
	}
	bits[index] = true;
	m_dirty = true;
	return true;
}

int chunks::Painted::paint(const int blockX, const int blockY, const float radius) {
	const auto reach = static_cast<int>(std::ceil(radius / Cell));
	const auto cx = FloorDiv(blockX, Cell);
	const auto cy = FloorDiv(blockY, Cell);
	auto count = 0;
	for (auto y = cy - reach; y <= cy + reach; y++) {
		for (auto x = cx - reach; x <= cx + reach; x++) {
			const auto dx = (static_cast<float>(x) + 0.5F) * Cell - static_cast<float>(blockX) - 0.5F;
			const auto dy = (static_cast<float>(y) + 0.5F) * Cell - static_cast<float>(blockY) - 0.5F;
			if (dx * dx + dy * dy <= radius * radius && set(x, y)) {
				m_fresh[{ x, y }] = 0;
				count++;
			}
		}
	}
	return count;
}

int chunks::Painted::paintAll(const int blockX, const int blockY, const int width, const int height) {
	auto count = 0;
	for (auto y = FloorDiv(blockY, Cell); y < FloorDiv(blockY + height + Cell - 1, Cell); y++) {
		for (auto x = FloorDiv(blockX, Cell); x < FloorDiv(blockX + width + Cell - 1, Cell); x++) {
			count += set(x, y) ? 1 : 0;
		}
	}
	return count;
}

std::pair<int, int> chunks::Painted::wash(const int blockX, const int blockY) {
	const auto cell = std::make_pair(FloorDiv(blockX, Cell), FloorDiv(blockY, Cell));
	const auto found = m_chunks.find({ FloorDiv(cell.first, Side), FloorDiv(cell.second, Side) });
	if (found != m_chunks.end() && found->second[Index(cell.first, cell.second)]) {
		found->second[Index(cell.first, cell.second)] = false;
		m_fresh.erase(cell);
		m_washed[cell] = FadeTime;
		m_dirty = true;
	}
	return cell;
}

void chunks::Painted::restore(const std::pair<int, int> cell) {
	if (set(cell.first, cell.second)) {
		m_washed.erase(cell);
		m_fresh[cell] = 0;
	}
}

void chunks::Painted::update(const unsigned int elapsed) {
	for (auto it = m_washed.begin(); it != m_washed.end();) {
		it->second -= std::min(it->second, elapsed);
		it = it->second == 0 ? m_washed.erase(it) : std::next(it);
	}
	for (auto it = m_fresh.begin(); it != m_fresh.end();) {
		it->second += elapsed;
		it = it->second >= FadeTime ? m_fresh.erase(it) : std::next(it);
	}
}

int chunks::Painted::blocks() const {
	auto count = std::size_t{ 0 };
	for (const auto& [at, bits] : m_chunks) {
		count += bits.count();
	}
	return static_cast<int>(count) * Cell * Cell;
}

bool chunks::Painted::painted(const int blockX, const int blockY) const {
	return get(FloorDiv(blockX, Cell), FloorDiv(blockY, Cell));
}

float chunks::Painted::value(const int cellX, const int cellY) const {
	if (!get(cellX, cellY)) {
		const auto washed = m_washed.find({ cellX, cellY });
		return washed == m_washed.end() ? 0.F : static_cast<float>(washed->second) / FadeTime;
	}
	const auto fresh = m_fresh.find({ cellX, cellY });
	return fresh == m_fresh.end() ? 1.F : static_cast<float>(fresh->second) / FadeTime;
}

float chunks::Painted::at(const float x, const float y) const {
	const auto cx = x / Cell - 0.5F;
	const auto cy = y / Cell - 0.5F;
	const auto x0 = static_cast<int>(std::floor(cx));
	const auto y0 = static_cast<int>(std::floor(cy));
	const auto fx = cx - static_cast<float>(x0);
	const auto fy = cy - static_cast<float>(y0);
	const auto top = value(x0, y0) * (1.F - fx) + value(x0 + 1, y0) * fx;
	const auto bottom = value(x0, y0 + 1) * (1.F - fx) + value(x0 + 1, y0 + 1) * fx;
	return top * (1.F - fy) + bottom * fy;
}

int chunks::Painted::percent(const int blockX, const int blockY, const int width, const int height) const {
	auto count = 0;
	auto all = 0;
	for (auto y = FloorDiv(blockY, Cell); y < FloorDiv(blockY + height, Cell); y++) {
		for (auto x = FloorDiv(blockX, Cell); x < FloorDiv(blockX + width, Cell); x++) {
			count += get(x, y) ? 1 : 0;
			all++;
		}
	}
	return all == 0 ? 0 : static_cast<int>(static_cast<long long>(count) * 100 / all);
}

// A line a chunk : its coordinates, its cells by rows (4 a letter, hexadecimal), or * : all of them
void chunks::Painted::save(std::ostream& out) {
	for (const auto& [at, bits] : m_chunks) {
		out << at.first << " " << at.second << " ";
		if (bits.all()) {
			out << "*\n";
			continue;
		}
		for (auto i = 0U; i < bits.size(); i += 4) {
			const auto digit = (bits[i] ? 1 : 0) + (bits[i + 1] ? 2 : 0) + (bits[i + 2] ? 4 : 0) + (bits[i + 3] ? 8 : 0);
			out << "0123456789abcdef"[digit];
		}
		out << "\n";
	}
	m_dirty = false;
}

void chunks::Painted::load(std::istream& in) {
	m_chunks.clear();
	m_fresh.clear();
	m_washed.clear();
	m_dirty = false;
	auto x = 0, y = 0;
	auto text = std::string{};
	while (in >> x >> y >> text) {
		auto bits = Bits{};
		if (text == "*") {
			bits.set();
		} else if (text.size() == bits.size() / 4) {
			for (auto i = 0U; i < bits.size(); i++) {
				const auto c = text[i / 4];
				const auto digit = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : 0;
				bits[i] = ((digit >> (i % 4)) & 1) != 0;
			}
		} else {
			// (A file cut : what comes after is not read)
			break;
		}
		m_chunks[{ x, y }] = bits;
	}
}
