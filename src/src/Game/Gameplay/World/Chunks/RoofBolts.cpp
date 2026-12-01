#include "RoofBolts.h"
#include <algorithm>
#include <cmath>

const std::vector<std::pair<int, int>>& chunks::RoofBolts::Sockets() {
	static const auto sockets = std::vector<std::pair<int, int>>{ { 8, 2 }, { 5, 5 }, { 11, 5 }, { 6, 8 }, { 10, 8 } };
	return sockets;
}

void chunks::RoofBolts::begin(const Act act, const unsigned int seed) {
	m_act = act;
	m_bolts.clear();
	m_random.seed(seed + 1U);
	m_next = 1200;
	m_great = 1800;
	m_hurt = Safe;
	m_grounded = 0;
	m_last = -1;
	m_planted = false;
}

int chunks::RoofBolts::target() const {
	for (const auto& b : m_bolts) {
		if (b.socket >= 0 && !b.fallen) {
			return b.socket;
		}
	}
	return -1;
}

float chunks::RoofBolts::charge() const {
	for (const auto& b : m_bolts) {
		if (b.socket >= 0 && !b.fallen) {
			return std::clamp(static_cast<float>(b.age) / static_cast<float>(b.announced), 0.F, 1.F);
		}
	}
	return 0.F;
}

float chunks::RoofBolts::light() const {
	auto result = 0.F;
	for (const auto& b : m_bolts) {
		if (b.fallen) {
			result = std::max(result, 1.F - static_cast<float>(b.age - b.announced) / Light);
		}
	}
	return std::clamp(result, 0.F, 1.F);
}

bool chunks::RoofBolts::plant(const int socket) {
	if (m_planted || socket < 0 || target() != socket) {
		return false;
	}
	m_planted = true;
	return true;
}

chunks::RoofBolts::Events chunks::RoofBolts::update(const int ellapsed, const float x, const float y) {
	auto events = Events{};
	m_hurt += ellapsed;
	for (auto& b : m_bolts) {
		b.age += ellapsed;
		if (b.fallen || b.age < b.announced) {
			continue;
		}
		b.fallen = true;
		events.fell = true;
		const auto great = b.socket >= 0;
		if (std::hypot(b.x - x, b.y - y) < (great ? GreatTouched : Touched) && m_hurt >= Safe) {
			m_hurt = 0;
			(great ? events.greatHit : events.hit) = true;
		}
		if (great) {
			(m_planted ? events.grounded : events.missed) = true;
			m_grounded += m_planted ? 1 : 0;
			m_planted = false;
			m_great = Between;
		}
	}
	m_bolts.erase(std::remove_if(m_bolts.begin(), m_bolts.end(), [](const Bolt& b) { return b.age > b.announced + Gone; }), m_bolts.end());
	if (m_act == Act::None || done()) {
		return events;
	}
	m_next -= ellapsed;
	if (m_next <= 0) {
		m_next = static_cast<int>(static_cast<float>(Pace[static_cast<int>(m_act)]) * (0.8F + 0.4F * random()));
		const auto angle = random() * 6.2831853F;
		const auto away = random() < 0.6F ? 0.F : 1.5F + 2.5F * random();
		auto b = Bolt{};
		b.x = x + std::cos(angle) * away;
		b.y = y + std::sin(angle) * away;
		m_bolts.push_back(b);
	}
	if (m_act == Act::Grounding && target() < 0) {
		m_great -= ellapsed;
		if (m_great <= 0) {
			const auto& sockets = Sockets();
			const auto count = static_cast<int>(sockets.size());
			// (Never the same one twice)
			const auto socket = m_last < 0 ? static_cast<int>(m_random() % static_cast<unsigned int>(count))
				: (m_last + 1 + static_cast<int>(m_random() % static_cast<unsigned int>(count - 1))) % count;
			m_last = socket;
			auto b = Bolt{};
			b.x = static_cast<float>(sockets[static_cast<std::size_t>(socket)].first) + 0.5F;
			b.y = static_cast<float>(sockets[static_cast<std::size_t>(socket)].second) + 0.75F;
			b.announced = GreatAnnounced;
			b.socket = socket;
			m_bolts.push_back(b);
		}
	}
	return events;
}
