#include "Game/__internalConfig/LoggerConfig.h"
#include "BattleDirectorSystem.h"
#include "../../../Audio/Sfx.h"
#include "../BattleEffects.h"
#include <algorithm>
#include "Base/Values/Numbers/NumberUtils.h"
#include "../BattleHit.h"
#include <optional>
#include <cmath>
#include <array>
#include "Base/IO/Readers/IniReader.h"
#include "Core/ECS/EntityLocator.h"
#include "Graphic/System/CameraSystem.h"
#include "Graphic/System/CameraFixedStrategy.h"
#include "../../Control/ExploreCameraStrategy.h"
#include "../BattleRules.h"
#include "../../Data/MapEvent.h"
#include "../../../Script/ScriptConstants.h"
#include "Game/Gameplay/Data/SavePaths.h"
#include "Scripting/ScriptVM.h"
#include "../../Data/Team.h"
#include "../../VesselComponent.h"
#include "../../System/VesselSystem.h"
#include "../../CustomEntityManager.h"
#include "Core/ECS/Basics/Graphic/AnimationComponent.h"

BattleDirectorSystem::BattleDirectorSystem(ska::EntityManager& em, WorldState& ws, CreatureGameEventDispatcher& ged, BattleStage& stage, int teamIndex) :
	OfFighters(em),
	m_entities(em),
	m_worldState(ws),
	m_ged(ged),
	m_stage(stage),
	m_teamIndex(teamIndex) {
	m_stage.setCamera(&m_worldState.getCamera());
}

bool BattleDirectorSystem::present(ska::EntityId fighter) const {
	const auto& processed = getEntities();
	return processed.find(fighter) != processed.end();
}

void BattleDirectorSystem::start() {
	// The arena : around the fighters, in the map
	const auto blockSize = static_cast<int>(m_worldState.getWorld().getBlockSize());
	auto a = center(m_stage.player);
	auto b = a;
	for (const auto entity : m_stage.fighters) {
		const auto position = center(entity);
		a = ska::Point<float>{ std::min(a.x, position.x), std::min(a.y, position.y) };
		b = ska::Point<float>{ std::max(b.x, position.x), std::max(b.y, position.y) };
	}
	const auto width = ArenaWidth * blockSize;
	const auto height = ArenaHeight * blockSize;
	const auto worldWidth = static_cast<int>(m_worldState.getWorld().getPixelWidth());
	const auto worldHeight = static_cast<int>(m_worldState.getWorld().getPixelHeight());
	auto x = static_cast<int>((a.x + b.x) / 2.F) - width / 2;
	auto y = static_cast<int>((a.y + b.y) / 2.F) - height / 2;
	x = std::max(0, std::min(x, worldWidth - width));
	y = std::max(0, std::min(y, worldHeight - height));
	m_stage.arena = ska::Rectangle{ x, y, width, height };
	// (On the roof of a tower : all of it, its parapet around)
	if (m_worldState.roof()) {
		m_stage.arena = ska::Rectangle{ 3 * blockSize - blockSize / 2, blockSize / 4, 12 * blockSize, 10 * blockSize + blockSize / 2 };
	}

	// The camera of the battle : BattleCameraSystem

	for (const auto entity : getEntities()) {
		m_componentAccessor.get<FighterComponent>(entity).shownHp = static_cast<float>(m_componentAccessor.get<BattleComponent>(entity).hp);
	}
	m_stage.changePhase(BattlePhase::Starting);
	const auto opponent = m_stage.fighters.size() > 1 ? m_stage.fighters[1] : m_stage.player;
	runStep({ "start", name(m_stage.player), name(opponent), std::to_string(m_componentAccessor.get<BattleComponent>(opponent).level) });
	SLOG(ska::LogLevel::Info) << "Battle : fight in the arena " << x << ", " << y << " (" << width << " x " << height << ")";
}

void BattleDirectorSystem::updateArena() {
	auto& rules = m_stage.arenaTurn;
	if (!rules.on) {
		return;
	}
	// The master that turned it : the first one standing of the wild side ; none : it is over
	auto source = std::optional<ska::EntityId>{};
	for (const auto entity : getEntities()) {
		const auto& fighter = m_componentAccessor.get<FighterComponent>(entity);
		if (!source && fighter.team == 1 && !fighter.knockedOut && !fighter.captured) {
			source = entity;
		}
	}
	if (!source) {
		rules.on = false;
		m_stage.hazards.clear();
		return;
	}
	const auto dt = m_stage.delta();
	// The zones whose time is up strike what stands in them
	for (auto& hazard : m_stage.hazards) {
		hazard.left = hazard.left > dt ? hazard.left - dt : 0;
		if (hazard.left > 0) {
			continue;
		}
		auto touched = 0;
		for (const auto entity : getEntities()) {
			const auto& fighter = m_componentAccessor.get<FighterComponent>(entity);
			if (fighter.team != 0 || fighter.knockedOut || fighter.inVessel) {
				continue;
			}
			const auto at = center(entity);
			const auto dx = at.x - hazard.at.x, dy = at.y - hazard.at.y;
			const auto distance = std::sqrt(dx * dx + dy * dy);
			if (distance > rules.radius) {
				continue;
			}
			auto hit = BattleHit{};
			hit.attacker = *source;
			hit.target = entity;
			hit.skill = &rules.skill;
			hit.direction = distance > 1.F ? ska::Point<float>{ dx / distance, dy / distance } : ska::Point<float>{ 0.F, 1.F };
			hit.impact = at;
			touched += ApplyBattleHit(m_entities, m_ged, m_worldState.getBattleRules(), m_stage, hit) >= 0 ? 1 : 0;
		}
		m_stage.shake(180, 4);
		SLOG(ska::LogLevel::Info) << "Battle : the arena strikes (" << rules.skill.name << ") at " << hazard.at.x << ", " << hazard.at.y << ", " << touched << " touched";
	}
	m_stage.hazards.erase(std::remove_if(m_stage.hazards.begin(), m_stage.hazards.end(), [](const ArenaHazard& h) { return h.left == 0; }), m_stage.hazards.end());
	// A wave : the first zone on the chromis of the player, the others around it, in the arena
	rules.next = rules.next > dt ? rules.next - dt : 0;
	if (rules.next > 0 || !present(m_stage.player)) {
		return;
	}
	rules.next = rules.period;
	const auto target = center(m_stage.player);
	const auto& arena = m_stage.arena;
	for (auto k = 0; k < rules.count; k++) {
		auto at = target;
		if (k > 0) {
			const auto spread = static_cast<int>(rules.radius * 3.F);
			at.x += static_cast<float>(ska::NumberUtils::random(-spread, spread));
			at.y += static_cast<float>(ska::NumberUtils::random(-spread, spread));
		}
		at.x = std::max(static_cast<float>(arena.x), std::min(at.x, static_cast<float>(arena.x + arena.w)));
		at.y = std::max(static_cast<float>(arena.y), std::min(at.y, static_cast<float>(arena.y + arena.h)));
		m_stage.hazards.push_back(ArenaHazard{ at, rules.warning });
	}
}

void BattleDirectorSystem::runStep(std::vector<std::string> arguments) {
	auto done = std::make_shared<bool>(false);
	m_stepDone = done;
	auto context = ska::scripting::ScriptContext{};
	context.name = StepsFile;
	const auto step = arguments.empty() ? std::string{} : arguments[0];
	SLOG(ska::LogLevel::Info) << "Battle : step " << step;
	const auto started = m_worldState.getScripts().start(StepsFile, std::move(arguments), context, [done, step](bool ok, const std::string& text) {
		if (!ok) {
			SLOG_STATIC(ska::LogLevel::Error, BattleDirectorSystem) << "Battle : the step " << step << " failed : " << text;
		}
		*done = true;
	});
	if (!started) {
		*done = true;
	}
}

bool BattleDirectorSystem::stepDone() const {
	if (m_stepDone == nullptr || *m_stepDone) {
		return true;
	}
	// The dialogs of the outro wait for the player
	if (m_stage.phase() != BattlePhase::Outro && m_stage.phaseTime() >= StepTimeout) {
		SLOG(ska::LogLevel::Warn) << "Battle : the step script runs for too long, the battle goes on";
		*m_stepDone = true;
	}
	return *m_stepDone;
}

std::string BattleDirectorSystem::name(ska::EntityId fighter) const {
	const auto& bc = m_componentAccessor.get<BattleComponent>(fighter);
	const auto data = ska::IniReader{ "./Data/Monsters/" + std::to_string(bc.monster) + ".ini" };
	return data.exists("Description name") ? data.get<std::string>("Description name") : std::string{ "?" };
}

void BattleDirectorSystem::updateBars(unsigned int ellapsedTime) {
	for (const auto entity : getEntities()) {
		auto* fighter = &m_componentAccessor.get<FighterComponent>(entity);
		const auto& bc = m_componentAccessor.get<BattleComponent>(entity);
		const auto hp = static_cast<float>(std::max(0, bc.hp));
		fighter->barShake = fighter->barShake > ellapsedTime ? fighter->barShake - ellapsedTime : 0;
		if (fighter->shownHp <= hp) {
			fighter->shownHp = hp;
			continue;
		}
		// The lost part stays a moment, then drains
		if (fighter->hpDelay > ellapsedTime) {
			fighter->hpDelay -= ellapsedTime;
			continue;
		}
		fighter->hpDelay = 0;
		const auto drain = std::max(1.F, static_cast<float>(bc.maxHp) * 0.9F) * static_cast<float>(ellapsedTime) / 1000.F;
		fighter->shownHp = std::max(hp, fighter->shownHp - drain);
	}
}

void BattleDirectorSystem::refresh(unsigned int ellapsedTime) {
	// The scripts go on during the battle (the map, that updates them, is not running) : its steps wait
	m_worldState.getScripts().update(ellapsedTime);
	m_stage.update(ellapsedTime);
	updateBars(ellapsedTime);

	switch (m_stage.phase()) {
	case BattlePhase::Intro:
		if (std::all_of(m_stage.fighters.begin(), m_stage.fighters.end(), [this](ska::EntityId entity) { return present(entity); })) {
			start();
		}
		break;

	case BattlePhase::Starting:
		if (stepDone()) {
			m_stage.changePhase(BattlePhase::Fight);
		}
		break;

	case BattlePhase::Fight:
		// A clash (ClashSystem) shows its K.O. itself : the battle ends after it
		if (m_stage.turn.active()) {
			break;
		}
		{
			// A fighter without hit points is K.O. : it leaves the fight. A side without fighter standing lost
			std::array<int, 2> standing{ 0, 0 };
			for (const auto entity : getEntities()) {
				auto& fighter = m_componentAccessor.get<FighterComponent>(entity);
				// A master does not fall at once : it kneels, time to catch it (not from a vessel : it waits)
				if (fighter.team == 1 && !fighter.knockedOut && !fighter.captured) {
					auto& kneeling = m_componentAccessor.get<BattleComponent>(entity);
					if (fighter.kneel < 0 && kneeling.hp <= 0) {
						fighter.kneel = m_worldState.getBattleRules().kneel(kneeling.monster, GradeName(static_cast<Grade>(kneeling.grade)));
						if (fighter.kneel > 0) {
							m_stage.announce(m_worldState.getBattleRules().banner("kneel"));
							m_stage.hitStop(220);
							m_stage.shake(350, 8);
							SLOG(ska::LogLevel::Info) << "Battle : a wild chromis kneels";
						}
					}
					if (fighter.kneel > 0) {
						fighter.kneel = fighter.inVessel ? fighter.kneel : std::max(0, fighter.kneel - static_cast<int>(ellapsedTime));
						kneeling.hp = fighter.kneel > 0 ? 1 : 0;
						fighter.stun = std::max(fighter.stun, 250U);
						fighter.windUp = 0;
						fighter.pendingSkill = -1;
						fighter.dashAttack = {};
					}
				}
				if (!fighter.knockedOut && m_componentAccessor.get<BattleComponent>(entity).hp <= 0) {
					fighter.knockedOut = true;
					fighter.knockedOutTime = 0;
					// Its experience : for those that fought it and stand (a chromis of the player K.O. : none for it)
					if (fighter.player || fighter.team == 1) {
						m_stage.knockedOut(entity, fighter.player);
					}
					// The last one out of the fight is K.O., not captured
					m_stage.captured = false;
					m_stage.hitStop(180);
					m_stage.shake(260, 7);
					m_stage.sound(BattleSound::KnockOut);
					SLOG(ska::LogLevel::Info) << "Battle : " << (fighter.player ? "the chromis of the player" : "a wild chromis") << " is K.O.";
				}
				if (!fighter.knockedOut && fighter.team >= 0 && fighter.team < 2) {
					standing[static_cast<std::size_t>(fighter.team)]++;
				}
				// A boss at half of its hit points : its second phase (Mobs/Grade.h)
				const auto& battle = m_componentAccessor.get<BattleComponent>(entity);
				if (!fighter.knockedOut && !fighter.enraged && static_cast<Grade>(battle.grade) == Grade::Boss && battle.hp * 2 <= battle.maxHp) {
					fighter.enraged = true;
					Enrage(m_entities, m_stage, m_worldState.getBattleRules(), entity);
					m_stage.announce(m_worldState.getBattleRules().banner("enrage"));
					m_stage.shake(400, 9);
					SLOG(ska::LogLevel::Info) << "Battle : the boss is enraged";
					// Its turn (the step "turn" : a master's arena turns against the player, a clash ; the battle goes on meanwhile)
					runStep({ "turn", name(entity), std::to_string(battle.monster) });
				}
			}
			if (standing[0] == 0 || standing[1] == 0) {
				m_stage.winnerTeam = standing[0] == 0 ? 1 : 0;
				m_stage.changePhase(BattlePhase::KnockOut);
				const auto opponent = m_stage.fighters.size() > 1 ? m_stage.fighters[1] : m_stage.player;
				const auto byCapture = m_stage.winnerTeam == 0 && m_stage.captured;
				// A K.O. : a hit stop, a slow motion, a shake (a capture : none, the vessel clicked)
				if (!byCapture) {
					m_stage.hitStop(250);
					m_stage.slowMotion(0.25F, 1400);
					m_stage.shake(400, 10);
				}
				runStep({ "knockout", byCapture ? "captured" : (m_stage.winnerTeam == 0 ? "won" : "lost"), name(m_stage.player), byCapture ? m_stage.capturedName : name(opponent) });
				SLOG(ska::LogLevel::Info) << "Battle : the side " << m_stage.winnerTeam << " won";
			}
		}
		if (m_stage.phase() == BattlePhase::Fight) {
			updateArena();
		}
		// Téléport : the player flees (if it can), a wild chromis alone escapes ; else it fails
		if (m_stage.phase() == BattlePhase::Fight && m_stage.teleported != 0) {
			const auto who = std::exchange(m_stage.teleported, 0);
			if (present(who) && m_entities.hasComponent<FighterComponent>(who)) {
				const auto team = m_componentAccessor.get<FighterComponent>(who).team;
				auto others = 0;
				for (const auto fighter : m_stage.fighters) {
					if (fighter != who && present(fighter) && m_componentAccessor.get<FighterComponent>(fighter).team == team
							&& !m_componentAccessor.get<FighterComponent>(fighter).knockedOut) {
						others++;
					}
				}
				if (team == 0 ? m_stage.canFlee : others == 0) {
					m_stage.changePhase(BattlePhase::Fled);
					Sfx::play("teleport", 0.8F);
					runStep({ team == 0 ? "fled" : "escaped", name(who) });
					SLOG(ska::LogLevel::Info) << "Battle : " << (team == 0 ? "the player flees" : "the wild chromis escapes") << " by Téléport";
				} else {
					MarkText(m_entities, m_stage, who, m_worldState.getBattleRules().mark("fails"), 1);
				}
			}
		}
		if (m_stage.phase() == BattlePhase::Fight && m_stage.canFlee && present(m_stage.player) && m_componentAccessor.get<FighterComponent>(m_stage.player).outside >= m_stage.fleeDelay) {
			m_stage.changePhase(BattlePhase::Fled);
			m_stage.sound(BattleSound::Flee);
			runStep({ "fled", name(m_stage.player) });
			SLOG(ska::LogLevel::Info) << "Battle : the player flees, " << m_componentAccessor.get<FighterComponent>(m_stage.player).outside << " ms out of the arena";
		}
		break;

	case BattlePhase::KnockOut:
		if (m_stage.phaseTime() >= KnockOutDuration && stepDone()) {
			outro();
		}
		break;

	case BattlePhase::Fled:
		if (m_stage.phaseTime() >= FleeDuration && stepDone()) {
			outro();
		}
		break;

	case BattlePhase::Outro:
		updateOutro();
		break;

	default:
		break;
	}
}

void BattleDirectorSystem::outro() {
	const auto fled = m_stage.phase() == BattlePhase::Fled;
	const auto won = !fled && m_stage.winnerTeam == 0;
	m_stage.outro = BattleOutro{};
	// The screen was gray (a K.O., not a capture)
	m_stage.outro.fromKnockOut = !fled && !(won && m_stage.captured);
	m_stage.changePhase(BattlePhase::Outro);
	SLOG(ska::LogLevel::Info) << "Battle " << (fled ? "fled" : (won ? "won" : "lost")) << " : the outro";

	// Result : hit points left of the chromis of the player, experience won for each wild chromis K.O. (battle rules)
	m_result = BattleResult{};
	m_result.won = won;
	m_result.fled = fled;
	m_teamIndex = m_stage.teamIndex;
	m_result.teamIndex = m_teamIndex;
	const auto& creature = m_componentAccessor.get<BattleComponent>(m_stage.player);
	m_result.hpLeft = std::max(0, creature.hp);
	m_result.monster = creature.monster;
	m_result.maxHp = creature.maxHp;
	// The rewards (Data/Battle/rewards.miniska) : for the wild chromis K.O.
	auto dropped = std::vector<int>{};
	auto levels = std::vector<int>{};
	auto fallen = std::vector<ska::EntityId>{};
	// The strongest grade K.O. (its loot : the outro)
	auto& gradeRules = m_worldState.getBattleRules();
	m_lootGrade = Grade::Ordinary;
	for (const auto entity : m_stage.fighters) {
		if (!present(entity) || m_componentAccessor.get<FighterComponent>(entity).team != 1 || !m_componentAccessor.get<FighterComponent>(entity).knockedOut) {
			continue;
		}
		const auto& opponent = m_componentAccessor.get<BattleComponent>(entity);
		const auto data = ska::IniReader{ "./Data/Monsters/" + std::to_string(opponent.monster) + ".ini" };
		// A grade : more experience (rewards.miniska gradeExperience)
		const auto grade = static_cast<Grade>(opponent.grade);
		const auto base = data.exists("Experience level_1_exp_dropped") ? data.get<int>("Experience level_1_exp_dropped") : 0;
		dropped.push_back(grade == Grade::Ordinary ? base : base * gradeRules.gradeExperience(GradeName(grade)) / 100);
		m_lootGrade = std::max(m_lootGrade, grade);
		levels.push_back(static_cast<int>(opponent.level));
		fallen.push_back(entity);
	}
	auto& rules = m_worldState.getBattleRules();
	// Shared as in the first games : each wild chromis K.O. between the chromis of the team that fought it and stood as it
	// fell (BattleStage::knockedOut), each its part by its own level. Not from the team : all of it to the one that fought
	const auto shares = [this, &fallen](int index) {
		auto parts = std::vector<int>{};
		for (const auto entity : fallen) {
			const auto found = std::find_if(m_stage.sharers.begin(), m_stage.sharers.end(), [entity](const auto& s) { return s.first == entity; });
			const auto& sharers = found != m_stage.sharers.end() ? found->second : std::vector<int>{};
			parts.push_back(index < 0 ? 1 : (std::find(sharers.begin(), sharers.end(), index) != sharers.end() ? static_cast<int>(sharers.size()) : 0));
		}
		return parts;
	};
	m_result.experience = rules.rewardExperience(dropped, levels, shares(m_teamIndex), static_cast<int>(creature.level), won, fled);
	// The others sent out : their name, experience, level before and after, place in the team (the outro : their dialogs)
	auto others = std::vector<std::string>{};
	const auto team = Team{ m_worldState.getSaveGame().getPathName() };
	for (const auto index : m_teamIndex < 0 ? std::vector<int>{} : m_stage.sentOut) {
		const auto member = index == m_teamIndex ? std::nullopt : team.member(index);
		if (!member.has_value()) {
			continue;
		}
		const auto data = ska::IniReader{ "./Data/Monsters/" + std::to_string(member->id) + ".ini" };
		const auto needed = data.exists("Experience level_1_exp_needed") ? data.get<int>("Experience level_1_exp_needed") : 0;
		const auto level = rules.level(member->experience, needed);
		const auto experience = rules.rewardExperience(dropped, levels, shares(index), level, won, fled);
		if (experience <= 0) {
			continue;
		}
		m_result.shared.emplace_back(index, experience);
		others.insert(others.end(), { data.exists("Description name") ? data.get<std::string>("Description name") : std::string{ "?" }, std::to_string(experience),
			std::to_string(level), std::to_string(rules.level(member->experience + experience, needed)), std::to_string(index) });
	}

	// The experience bar of the outro : the level and its progress, before and after
	m_stage.outro.creature = name(m_stage.player);
	m_stage.outro.experience = m_result.experience;
	m_stage.outro.levelBefore = m_stage.outro.levelAfter = static_cast<int>(creature.level);
	if (m_teamIndex >= 0) {
		const auto member = team.member(m_teamIndex);
		if (member.has_value()) {
			const auto data = ska::IniReader{ "./Data/Monsters/" + std::to_string(member->id) + ".ini" };
			const auto needed = data.exists("Experience level_1_exp_needed") ? data.get<int>("Experience level_1_exp_needed") : 0;
			const auto progress = [&rules, needed](int experience, int& level) {
				level = rules.level(experience, needed);
				const auto start = rules.levelExperience(level, needed);
				const auto next = rules.levelExperience(level + 1, needed);
				return next > start ? std::clamp(static_cast<float>(experience - start) / static_cast<float>(next - start), 0.F, 1.F) : 1.F;
			};
			m_stage.outro.progressBefore = progress(member->experience, m_stage.outro.levelBefore);
			m_stage.outro.progressAfter = progress(member->experience + m_result.experience, m_stage.outro.levelAfter);
		}
	}

	// The chromis of the player goes back in its capture item (K.O. : it already disappeared, the vessel comes back at once)
	auto& fighter = m_componentAccessor.get<FighterComponent>(m_stage.player);
	fighter.recall = fighter.knockedOut ? FighterComponent::RecallDuration : 0;
	m_recallVessel.reset();
	m_recallThrown = false;
	m_stage.sound(BattleSound::Cast);

	const auto opponent = m_stage.fighters.size() > 1 ? m_stage.fighters[1] : m_stage.player;
	const auto byCapture = won && m_stage.captured;
	auto args = std::vector<std::string>{ "outro", fled ? "fled" : (byCapture ? "captured" : (won ? "won" : "lost")), name(m_stage.player), byCapture ? m_stage.capturedName : name(opponent), std::to_string(m_result.experience),
		std::to_string(m_stage.outro.levelBefore), std::to_string(m_stage.outro.levelAfter), std::to_string(m_teamIndex),
		// The loot of the strongest grade K.O. (rewards.miniska loot : the dice rolled here)
		GradeName(m_lootGrade), std::to_string(ska::NumberUtils::random(0, 99)),
		// What its chromis picks up : the coins it scattered (Jackpot), the item it took (Implore, -1 : none)
		std::to_string(m_stage.coins), std::to_string(m_stage.stolen) };
	// Then the others that won a part of the experience, 5 arguments each
	args.insert(args.end(), others.begin(), others.end());
	runStep(args);
}

void BattleDirectorSystem::updateOutro() {
	auto& fighter = m_componentAccessor.get<FighterComponent>(m_stage.player);
	const auto* trainer = m_stage.trainer.has_value() && m_entities.hasComponent<ska::PositionComponent>(*m_stage.trainer) && m_entities.hasComponent<ska::HitboxComponent>(*m_stage.trainer) ?
		&*m_stage.trainer : nullptr;
	// Recalled : the vessel flies from it back to the trainer (who faces it)
	if (!m_recallThrown && fighter.recall >= FighterComponent::RecallDuration) {
		m_recallThrown = true;
		m_recallThrownAt = m_stage.phaseTime();
		if (trainer != nullptr) {
			const auto from = center(m_stage.player);
			const auto to = ska::PositionComponent::getCenterPosition(m_entities.getComponent<ska::PositionComponent>(*trainer), m_entities.getComponent<ska::HitboxComponent>(*trainer));
			m_recallVessel = VesselSystem::Throw(m_entities, from, to, true);
			if (m_entities.hasComponent<ska::AnimationComponent>(*trainer)) {
				const auto dx = from.x - to.x;
				const auto dy = from.y - to.y;
				m_entities.getComponent<ska::AnimationComponent>(*trainer).state = std::abs(dx) > std::abs(dy) ? (dx > 0.F ? 1 : 3) : (dy > 0.F ? 0 : 2);
			}
		}
	}
	const auto vesselBack = m_recallThrown && (!m_recallVessel.has_value() || !m_entities.hasComponent<VesselComponent>(*m_recallVessel) ||
		m_stage.phaseTime() - m_recallThrownAt >= RecallBallTimeout);
	if (vesselBack && !m_stage.trainerReturns && m_stage.trainerHome) {
		m_stage.trainerReturns = true;
		m_stage.trainerBack = false;
	}
	if (vesselBack && m_stage.phaseTime() >= OutroDuration && stepDone() && m_stage.trainerBack) {
		end();
	}
}

void BattleDirectorSystem::end() {
	m_stage.changePhase(BattlePhase::Over);
	SLOG(ska::LogLevel::Info) << "Battle " << (m_result.fled ? "fled" : (m_result.won ? "won" : "lost"));

	// The wild chromis of the map is defeated (the others of its group only exist during the battle : StateFight). Its
	// physics body goes away (the map is not loaded again)
	// Captured : it is in the team now (the battle can still be lost or fled after)
	const auto capturedOnMap = m_stage.fighters.size() > 1 && present(m_stage.fighters[1]) && m_componentAccessor.get<FighterComponent>(m_stage.fighters[1]).captured;
	if ((m_result.won || capturedOnMap) && m_stage.fighters.size() > 1) {
		m_worldState.releaseBodies(m_stage.fighters[1]);
		scheduleDeferredRemove(m_stage.fighters[1]);
	}
	m_worldState.battleEnded(m_result);
	// The next battle : easy, unless a script asks otherwise (Battle.difficulty)
	m_worldState.getBattleRules().setDifficulty(BattleRules::Easy);

	if (m_stage.freeTrainer) {
		m_stage.freeTrainer();
	}
	// Back to the map, as it is : no fade, no loading (the camera already went back to the trainer)
	MapEvent me(MapEventType::Switch_Map);
	me.mapName = m_worldState.getMapName();
	const auto* trainer = m_worldState.getEntityLocator().getEntityId(SCRIPT_ENTITY_TRAINER);
	const auto& pc = m_entities.getComponent<ska::PositionComponent>(trainer != nullptr && m_entities.hasComponent<ska::PositionComponent>(*trainer) ? *trainer : m_stage.player);
	me.position = pc;
	me.resume = true;
	m_worldState.getCamera().changeStrategy(std::make_unique<ExploreCameraStrategy>(m_entities, m_worldState));
	m_worldState.getCamera().setZoom(m_worldState.mapZoom());
	m_ged.ska::Observable<MapEvent>::notifyObservers(me);
}
