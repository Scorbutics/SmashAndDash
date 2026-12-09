#include "Game/__internalConfig/LoggerConfig.h"
#include "BattleSystem.h"
#include <cmath>
#include <cstdlib>
#include <utility>
#include "../SkillComponent.h"
#include "Core/Inputs/InputContextManager.h"
#include "../../CustomEntityManager.h"
#include "Core/Utils/RectangleUtils.h"
#include "Graphic/GraphicComponent.h"
#include "../BattleRules.h"
#include "FighterSystem.h"
#include "Base/Values/Numbers/NumberUtils.h"
#include "../BattleHit.h"
#include "../BattleEffects.h"
#include "../FighterComponent.h"
#include "../../Mobs/Grade.h"

BattleSystem::BattleSystem(CustomEntityManager& em, CreatureGameEventDispatcher& ged, BattleRules& rules, BattleStage& stage, unsigned int blockSize) :
	OfFighters(em),
	SubObserver<ska::InputKeyEvent>(std::bind(&BattleSystem::onKeyInputEvent, this, std::placeholders::_1), ged),
	m_customEM(em),
	m_ged(ged),
	m_rules(rules),
	m_stage(stage),
	m_blockSize(blockSize == 0 ? 1 : blockSize) {
	if (const auto* player = std::getenv("SAD_BATTLE_PLAYER")) {
		m_testPlayer = player;
	}
	if (const auto* reaction = std::getenv("SAD_BATTLE_REACTION")) {
		m_reaction = std::atoi(reaction);
	}
}

bool BattleSystem::canAct(ska::EntityId fighter) const {
	if (m_stage.phase() != BattlePhase::Fight || m_stage.frozen() || !standing(fighter)) {
		return false;
	}
	return !m_componentAccessor.get<FighterComponent>(fighter).busy();
}

bool BattleSystem::canActAsleep(ska::EntityId fighter) const {
	if (m_stage.phase() != BattlePhase::Fight || m_stage.frozen() || !standing(fighter)) {
		return false;
	}
	const auto& state = m_componentAccessor.get<FighterComponent>(fighter);
	return state.status == FighterStatus::Sleep && !state.busyAwake();
}

bool BattleSystem::conditionMet(unsigned int index, ska::EntityId from) const {
	const auto& skill = m_componentAccessor.get<SkillsHolderComponent>(from).skills[index];
	const auto& fighter = m_componentAccessor.get<FighterComponent>(from);
	// A rampage : only its skill
	if (fighter.rampageSlot >= 0 && fighter.rampageSlot != static_cast<int>(index)) {
		return false;
	}
	const auto* opponent = standing(fighter.opponent) ? &m_componentAccessor.get<FighterComponent>(fighter.opponent) : nullptr;
	switch (skill.when) {
	case SkillWhen::Asleep:
		return fighter.status == FighterStatus::Sleep;
	case SkillWhen::TargetAsleep:
		return opponent != nullptr && opponent->status == FighterStatus::Sleep;
	case SkillWhen::First:
		return !fighter.acted;
	case SkillWhen::TargetPreparing:
		return opponent != nullptr && ((opponent->windUp > 0 && opponent->pendingSkill >= 0) || opponent->dashAttack.active());
	default:
		return true;
	}
}

bool BattleSystem::skillReady(unsigned int index, ska::EntityId from) const {
	if (!standing(from) || index >= 4) {
		return false;
	}
	const auto& skill = m_componentAccessor.get<SkillsHolderComponent>(from).skills[index];
	const auto lastUse = m_componentAccessor.get<FighterComponent>(from).lastUses[index];
	if (skill.close() && m_time < m_componentAccessor.get<FighterComponent>(from).closeUntil) {
		return false;
	}
	return skill.particleNumber > 0 && (lastUse == 0 || m_time - lastUse >= skill.cooldown) && conditionMet(index, from);
}

bool BattleSystem::worthIt(unsigned int index, ska::EntityId from) {
	const auto& skill = m_componentAccessor.get<SkillsHolderComponent>(from).skills[index];
	// (Téléport : the AI of a wild chromis only, the autoplay never flees)
	if (skill.teleport) {
		return !m_componentAccessor.get<FighterComponent>(from).player;
	}
	if (!skill.mends()) {
		return true;
	}
	const auto& bc = m_componentAccessor.get<BattleComponent>(from);
	const auto& fighter = m_componentAccessor.get<FighterComponent>(from);
	const auto heals = skill.heal > 0 || !skill.healBy.empty() || skill.rest || skill.root > 0;
	return m_rules.healWorth(bc.hp, bc.maxHp, (skill.cure || skill.rest) && fighter.status != FighterStatus::None, skill.rest, heals);
}

float BattleSystem::cooldown(unsigned int index, ska::EntityId from) const {
	if (!standing(from) || index >= 4) {
		return 0.F;
	}
	const auto& skill = m_componentAccessor.get<SkillsHolderComponent>(from).skills[index];
	const auto lastUse = m_componentAccessor.get<FighterComponent>(from).lastUses[index];
	// Its own one, or the wait after another close one : the one that ends last
	const auto ownUntil = lastUse == 0 ? 0UL : lastUse + skill.cooldown;
	const auto& fighter = m_componentAccessor.get<FighterComponent>(from);
	const auto shared = skill.close() && fighter.closeUntil > ownUntil;
	const auto since = shared ? fighter.closeSince : lastUse;
	const auto until = shared ? fighter.closeUntil : ownUntil;
	if (m_time >= until || until <= since) {
		return 0.F;
	}
	return 1.F - static_cast<float>(m_time - since) / static_cast<float>(until - since);
}

void BattleSystem::cast() {
	// The first fighter standing of that side, free to act : the skill in its last slot, used at once (no cooldown) ; else at a next update
	for (const auto entity : getEntities()) {
		auto& fighter = m_componentAccessor.get<FighterComponent>(entity);
		// (Ronflement : asleep too)
		const auto asleep = m_stage.castSkill.when == SkillWhen::Asleep && canActAsleep(entity);
		if (fighter.team != m_stage.castSide || !standing(entity) || !(canAct(entity) || asleep)) {
			continue;
		}
		auto& skills = m_componentAccessor.get<SkillsHolderComponent>(entity).skills;
		const auto slot = skills.size() - 1;
		// (Its last use kept : the same skill cast again is in a row, Taillade)
		skills[slot] = m_stage.castSkill;
		if (useSkill(static_cast<unsigned int>(slot), entity, true)) {
			m_stage.castSide = -1;
		}
		return;
	}
}

bool BattleSystem::useSkill(unsigned int index, ska::EntityId from, bool anyway) {
	if (!standing(from) || index >= 4) {
		return false;
	}
	const auto& used = m_componentAccessor.get<SkillsHolderComponent>(from).skills[index];
	// (Ronflement : asleep too)
	const auto free = used.when == SkillWhen::Asleep ? canActAsleep(from) || (anyway && canAct(from)) : canAct(from);
	if (!free || (!anyway && !skillReady(index, from))) {
		return false;
	}
	auto& fighter = m_componentAccessor.get<FighterComponent>(from);
	// Stronger each time in a row it lands (Taillade, Roulade : [Effects] chain) : the same skill again soon after it landed
	const auto previous = fighter.lastUses[index];
	const auto inRow = used.chain > 0 && fighter.chainSlot == static_cast<int>(index) && fighter.chainLanded && previous != 0 && m_time - previous <= used.cooldown + ChainGap;
	fighter.chain = inRow ? fighter.chain + 1 : 0;
	fighter.chainSlot = used.chain > 0 ? static_cast<int>(index) : -1;
	fighter.chainLanded = false;
	fighter.acted = true;
	// 0 means "never used"
	fighter.lastUses[index] = m_time == 0 ? 1 : m_time;
	if (used.close()) {
		fighter.closeSince = m_time;
		fighter.closeUntil = m_time + m_rules.closeWait(used.cooldown);
	}
	// A status makes it fail a skill sometimes (the cooldown is lost) : 1 time in "failOdds" (Data/Battle/status.miniska)
	const auto failOdds = fighter.status == FighterStatus::None || anyway ? 0 : m_rules.statusFailOdds(StatusKey(fighter.status));
	if (failOdds > 0 && ska::NumberUtils::random(0, failOdds - 1) == 0) {
		fighter.stun = std::max(fighter.stun, std::max(m_rules.statusStun(StatusKey(fighter.status)), 400U));
		auto& bc = m_componentAccessor.get<BattleComponent>(from);
		const auto hurt = m_rules.statusFailHurts(StatusKey(fighter.status), bc.maxHp);
		MarkText(m_customEM, m_stage, from, m_rules.mark(hurt > 0 ? "confused" : "paralyzed"), 2);
		if (hurt > 0) {
			HurtItself(m_customEM, m_stage, from, hurt);
		}
		return true;
	}
	const auto& skill = used;
	// A rampage (Mania, Colère : [Effects] rampage) : it goes on with it by itself 1 to so many times more, then it is confused
	if (skill.rampage > 0 && fighter.rampageSlot < 0) {
		fighter.rampageSlot = static_cast<int>(index);
		fighter.rampageLeft = ska::NumberUtils::random(1, skill.rampage);
	}
	// Frénésie : the hits it takes raise its attack, for a while
	if (skill.rage > 0) {
		fighter.rage = skill.effectDuration;
		fighter.rageRises = skill.rage;
	}
	// The startup : it stands still, facing its opponent (it is committed to that direction)
	fighter.landed = false;
	fighter.blindMiss = false;
	// (A delayed one holds its blow ; an attack of the opponent is seen coming longer : dodge.miniska "warning")
	const auto warning = fighter.team != 0 && skill.kind != SkillKind::Self ? m_stage.dodge.warning : 0U;
	fighter.windUp = std::max(1u, skill.startup + skill.hold + warning);
	fighter.windUpDuration = fighter.windUp;
	fighter.recoveryDuration = skill.recovery;
	fighter.pendingSkill = static_cast<int>(index);
	fighter.contactAttack = skill.contact;
	m_stage.sound(CastSound(skill.type));
	const auto position = center(from);
	const auto toOpponent = center(fighter.opponent) - position;
	const auto length = std::sqrt(toOpponent.x * toOpponent.x + toOpponent.y * toOpponent.y);
	fighter.attackDirection = length < 0.001F ? ska::Point<float>{ 1.F, 0.F } : ska::Point<float>{ toOpponent.x / length, toOpponent.y / length };
	fighter.aimDistance = length;
	SLOG(ska::LogLevel::Debug) << "Battle t=" << m_time << " : " << (fighter.player ? "the chromis of the player" : "the wild chromis") << " uses its skill " << index
		<< " (" << m_componentAccessor.get<SkillsHolderComponent>(from).skills[index].name << ") from " << position.x << ", " << position.y;
	return true;
}

ska::EntityId BattleSystem::playedByKeys() const {
	for (const auto entity : getEntities()) {
		const auto& fighter = m_componentAccessor.get<FighterComponent>(entity);
		if (fighter.player && !fighter.controlledByAI) {
			return entity;
		}
	}
	return 0;
}

bool BattleSystem::onKeyInputEvent(ska::InputKeyEvent& event) {
	const auto player = playedByKeys();
	// A turn as in the classic battles : its menu takes the keys (ClashSystem)
	if (player == 0 || m_stage.turn.active() || m_stage.choosing()) {
		return true;
	}
	const auto& actions = event.icm.getActions();
	const ska::InputAction skillActions[] = { ska::InputAction::ShotSkill1, ska::InputAction::ShotSkill2, ska::InputAction::ShotSkill3, ska::InputAction::ShotSkill4 };
	auto& dash = m_componentAccessor.get<FighterComponent>(player).dashAttack;
	for (auto index = 0u; index < 4; index++) {
		// The key of the dash skill going on, again : its next dash (at the end of this one)
		if (actions[skillActions[index]] && dash.active() && dash.skill == static_cast<int>(index)) {
			dash.again = dash.phase != DashAttack::Phase::Strike;
			continue;
		}
		if (actions[skillActions[index]] && !useSkill(index, player) && m_stage.phase() == BattlePhase::Fight) {
			// Ready, but not now (Mange-rêve on one awake, Bluff after the first, Coup Bas with nothing coming, a rampage) : told
			if (cooldown(index, player) <= 0.F && !conditionMet(index, player) && (canAct(player) || canActAsleep(player))) {
				MarkText(m_customEM, m_stage, player, m_rules.mark("cannot"), 0);
				continue;
			}
			m_bufferedSkill = static_cast<int>(index);
			m_bufferedUntil = m_time + InputBuffer;
		}
	}
	return true;
}

void BattleSystem::decide(ska::EntityId entity, FighterComponent& fighter) {
	// (Asleep : only what can be used asleep, Ronflement)
	const auto asleep = !canAct(entity) && canActAsleep(entity);
	if ((!canAct(entity) && !asleep) || !standing(fighter.opponent)) {
		return;
	}
	const auto& bc = m_componentAccessor.get<BattleComponent>(entity);
	const auto toOpponent = center(fighter.opponent) - center(entity);
	const auto pixels = std::sqrt(toOpponent.x * toOpponent.x + toOpponent.y * toOpponent.y);
	const auto distance = static_cast<int>(pixels / m_blockSize);

	// The skills it can use now : ready, and reaching its opponent. "reach" : the longest of the ready skills
	const auto& skills = m_componentAccessor.get<SkillsHolderComponent>(entity).skills;
	auto ready = std::vector<bool>{};
	auto reach = 0;
	for (auto index = 0u; index < 4; index++) {
		// (A skill that heals : when it is worth it, rules.miniska healWorth)
		const auto skillReadyNow = skillReady(index, entity) && (!asleep || skills[index].when == SkillWhen::Asleep) && worthIt(index, entity);
		if (skillReadyNow && skills[index].kind != SkillKind::Self) {
			reach = std::max(reach, skills[index].range);
		}
		ready.push_back(skillReadyNow && (skills[index].kind == SkillKind::Self || pixels <= static_cast<double>(skills[index].range)));
	}
	// A wild chromis : its habit first
	if (fighter.team != 0 && !asleep && byHabit(entity, fighter, pixels)) {
		if (fighter.windUp > 0 && fighter.pendingSkill >= 0 && skills[static_cast<std::size_t>(fighter.pendingSkill)].hurts()) {
			attacked(entity, fighter);
		}
		return;
	}
	const auto decision = m_rules.decide(bc.monster, distance, bc.hp, bc.maxHp, ready);
	const auto intent = m_rules.move(bc.monster, static_cast<int>(pixels), reach, bc.hp, bc.maxHp);
	fighter.intent = static_cast<FighterIntent>(intent);
	SLOG(ska::LogLevel::Debug) << "Battle t=" << m_time << " : " << (fighter.player ? "player" : "wild") << " at " << static_cast<int>(center(entity).x) << ", "
		<< static_cast<int>(center(entity).y) << " distance " << static_cast<int>(pixels) << " px, decision " << decision << ", movement " << intent;
	if (decision >= 0 && useSkill(static_cast<unsigned int>(decision), entity) && fighter.team != 0 && skills[static_cast<std::size_t>(decision)].hurts()) {
		attacked(entity, fighter);
	}
}

float BattleSystem::distanceTo(ska::EntityId from, ska::EntityId to) const {
	const auto between = center(to) - center(from);
	return std::sqrt(between.x * between.x + between.y * between.y);
}

bool BattleSystem::answerHeavy(ska::EntityId entity, float distance, bool wanted) {
	if (!wanted) {
		return false;
	}
	const auto& skills = m_componentAccessor.get<SkillsHolderComponent>(entity).skills;
	for (auto index = 0u; index < 4; index++) {
		if (skills[index].heavy && skillReady(index, entity) && distance <= static_cast<float>(skills[index].range) + static_cast<float>(m_blockSize)) {
			return useSkill(index, entity);
		}
	}
	return false;
}

void BattleSystem::playTest(ska::EntityId entity, FighterComponent& fighter) {
	if (!standing(fighter.opponent)) {
		return;
	}
	const auto toOpponent = center(fighter.opponent) - center(entity);
	const auto pixels = std::sqrt(toOpponent.x * toOpponent.x + toOpponent.y * toOpponent.y);
	const auto& enemy = m_componentAccessor.get<FighterComponent>(fighter.opponent);
	// An attack prepared against it (the startup of a skill, the time before the next dash of a dash skill : seen already), near
	// enough : dodged once
	const auto dashing = enemy.dashAttack.phase == DashAttack::Phase::Wait;
	const auto coming = dashing ? enemy.dashAttack.skill : (enemy.windUp > 0 ? enemy.pendingSkill : -1);
	if (coming >= 0 && enemy.opponent == entity) {
		const auto& skill = m_componentAccessor.get<SkillsHolderComponent>(fighter.opponent).skills[static_cast<std::size_t>(coming)];
		const auto shown = dashing ? m_reaction : static_cast<int>(enemy.windUpDuration - enemy.windUp);
		const auto left = static_cast<int>(dashing ? enemy.dashAttack.left : enemy.windUp);
		if (skill.kind != SkillKind::Self && pixels <= static_cast<float>(skill.range) + 60.F && fighter.dodgeChecked == 0 && canAct(entity) && fighter.dashCooldown == 0 && fighter.spentPips < m_stage.dodge.pips &&
			m_rules.testDodges(m_testPlayer, shown, left, m_reaction)) {
			fighter.dodgeRequested = true;
			fighter.dodgeChecked = fighter.opponent;
			return;
		}
	} else {
		fighter.dodgeChecked = 0;
	}
	// The punisher answers a heavy one with its own
	if (enemy.windUp > 0 && enemy.pendingSkill >= 0 && enemy.opponent == entity && canAct(entity) &&
		m_componentAccessor.get<SkillsHolderComponent>(fighter.opponent).skills[static_cast<std::size_t>(enemy.pendingSkill)].heavy &&
		static_cast<int>(enemy.windUpDuration - enemy.windUp) >= m_reaction && answerHeavy(entity, pixels, m_testPlayer == "punisher" || m_testPlayer == "reader")) {
		return;
	}
	// An attack flying at it, near
	if (m_stage.incoming >= 0.F && m_stage.incoming <= ProjectileNear && canAct(entity) && fighter.dashCooldown == 0 && fighter.spentPips < m_stage.dodge.pips &&
		m_rules.testDodges(m_testPlayer, m_reaction, 0, m_reaction)) {
		fighter.dodgeRequested = true;
		return;
	}
	if (!canAct(entity)) {
		return;
	}
	// How long its opponent cannot act
	const auto window = static_cast<int>(enemy.stun > 0 ? enemy.stun : (enemy.windUp > 0 ? enemy.windUp : (enemy.lunge > 0 ? enemy.lunge + enemy.recoveryDuration : enemy.recovery)));
	const auto& skills = m_componentAccessor.get<SkillsHolderComponent>(entity).skills;
	auto ready = std::vector<bool>{};
	auto powers = std::vector<int>{};
	auto startups = std::vector<int>{};
	auto reach = 0;
	auto lastUse = 0UL;
	for (auto index = 0u; index < 4; index++) {
		const auto now = skillReady(index, entity) && worthIt(index, entity);
		// (A damage by a quantity : about a power of 50 for the choices)
		const auto power = skills[index].damageBy.empty() ? std::max(skills[index].power, skills[index].fixedDamage) : 50;
		if (now && power > 0 && skills[index].kind != SkillKind::Self) {
			reach = std::max(reach, skills[index].range);
		}
		ready.push_back(now && pixels <= static_cast<float>(skills[index].range));
		powers.push_back(power);
		startups.push_back(static_cast<int>(skills[index].startup));
		lastUse = std::max(lastUse, fighter.lastUses[index]);
	}
	const auto idle = static_cast<int>(m_time - lastUse);
	// An attack around it prepared, it is inside
	auto around = false;
	if (enemy.windUp > 0 && enemy.pendingSkill >= 0) {
		const auto& prepared = m_componentAccessor.get<SkillsHolderComponent>(fighter.opponent).skills[static_cast<std::size_t>(enemy.pendingSkill)];
		around = prepared.kind == SkillKind::Area && pixels <= static_cast<float>(prepared.range);
	}
	// (The reader knows the habit of its opponent : its breath, the dodge to bait)
	const auto habit = enemy.team != 0 ? habitOf(fighter.opponent, m_componentAccessor.get<FighterComponent>(fighter.opponent)) : std::string{};
	const auto resting = enemy.rest > 0;
	const auto pips = m_stage.dodge.pips - enemy.spentPips;
	fighter.intent = static_cast<FighterIntent>(m_rules.testMoves(m_testPlayer, static_cast<int>(pixels), reach, window, idle, around, habit, resting));
	const auto baiting = habit == "wary" && pips > 0 && m_componentAccessor.get<BattleComponent>(fighter.opponent).hp * 100 < m_componentAccessor.get<BattleComponent>(fighter.opponent).maxHp * 60;
	const auto skill = m_rules.testAttacks(m_testPlayer, ready, powers, startups, window, idle, resting, baiting);
	if (skill >= 0) {
		useSkill(static_cast<unsigned int>(skill), entity);
	}
}

void BattleSystem::whiff(ska::EntityId entity, FighterComponent& fighter, bool recovering) {
	// (Unleashed by the bond : no)
	if (fighter.bondTime > 0 || m_stage.reading.whiff == 0) {
		return;
	}
	if (recovering) {
		// A projectile gone far : its recovery may be over, it stands again
		fighter.recovery = std::max(fighter.recovery, m_stage.reading.whiff);
	} else {
		// As the attack goes : its recovery is longer
		fighter.recoveryDuration += m_stage.reading.whiff;
	}
	MarkText(m_customEM, m_stage, entity, m_rules.mark("miss"), 0);
	SLOG(ska::LogLevel::Debug) << "Battle t=" << m_time << " : " << (fighter.player ? "the chromis of the player" : "a wild chromis") << " missed, open";
}

const std::string& BattleSystem::habitOf(ska::EntityId entity, FighterComponent& fighter) {
	if (fighter.habit.empty()) {
		const auto& bc = m_componentAccessor.get<BattleComponent>(entity);
		auto setups = 0;
		for (const auto& skill : m_componentAccessor.get<SkillsHolderComponent>(entity).skills) {
			if (!skill.name.empty() && !skill.hurts()) {
				setups++;
			}
		}
		fighter.habit = m_rules.habit(bc.attack, bc.defense, setups);
		SLOG(ska::LogLevel::Info) << "Battle : the wild chromis is " << fighter.habit;
	}
	return fighter.habit;
}

bool BattleSystem::followsHabit(ska::EntityId entity) {
	const auto grade = static_cast<Grade>(m_componentAccessor.get<BattleComponent>(entity).grade);
	return m_rules.habitFollows(GradeName(grade), ska::NumberUtils::random(0, 99));
}

bool BattleSystem::byHabit(ska::EntityId entity, FighterComponent& fighter, float pixels) {
	const auto& habit = habitOf(entity, fighter);
	if (fighter.rest > 0) {
		fighter.intent = FighterIntent::Retreat;
		return true;
	}
	if (!followsHabit(entity)) {
		return false;
	}
	const auto& skills = m_componentAccessor.get<SkillsHolderComponent>(entity).skills;
	const auto since = fighter.lastSetup == 0 ? 100000 : static_cast<int>(m_time - fighter.lastSetup);
	const auto setUp = m_rules.habitSetsUp(habit, static_cast<int>(pixels / static_cast<float>(m_blockSize)), since);
	auto chosen = -1;
	for (auto index = 0u; index < 4; index++) {
		const auto& skill = skills[index];
		const auto hits = skill.hurts();
		if (!skillReady(index, entity) || !worthIt(index, entity) || hits == setUp || (hits && pixels > static_cast<float>(skill.range))) {
			continue;
		}
		if (chosen < 0 || skill.power > skills[static_cast<std::size_t>(chosen)].power) {
			chosen = static_cast<int>(index);
		}
	}
	// (Only the fierce one never hesitates : the others strike as the AI decides)
	if (chosen < 0 || (!setUp && habit != "fierce")) {
		return false;
	}
	fighter.intent = FighterIntent::Hold;
	if (!useSkill(static_cast<unsigned int>(chosen), entity)) {
		return false;
	}
	if (setUp) {
		fighter.lastSetup = m_time;
	}
	return true;
}

void BattleSystem::attacked(ska::EntityId entity, FighterComponent& fighter) {
	fighter.inRow++;
	if (const auto quick = m_rules.habitQuick(fighter.habit, fighter.inRow); quick > 0) {
		fighter.nextDecision = m_time + fighter.windUp + fighter.recoveryDuration + quick;
	}
	if (const auto rest = m_rules.habitRest(fighter.habit, fighter.inRow); rest > 0) {
		fighter.rest = rest;
		fighter.inRow = 0;
		fighter.intent = FighterIntent::Retreat;
		MarkText(m_customEM, m_stage, entity, "...", 0);
		SLOG(ska::LogLevel::Debug) << "Battle t=" << m_time << " : a wild chromis catches its breath";
	}
}

void BattleSystem::retarget() {
	// Each fighter fights the nearest fighter of the other side still standing (it keeps its opponent when there is none)
	for (const auto entity : getEntities()) {
		auto& fighter = m_componentAccessor.get<FighterComponent>(entity);
		if (!standing(entity)) {
			continue;
		}
		const auto position = center(entity);
		auto best = -1.F;
		for (const auto other : getEntities()) {
			if (!standing(other) || m_componentAccessor.get<FighterComponent>(other).team == fighter.team) {
				continue;
			}
			const auto toOther = center(other) - position;
			const auto distance = toOther.x * toOther.x + toOther.y * toOther.y;
			if (best < 0.F || distance < best) {
				best = distance;
				fighter.opponent = other;
			}
		}
	}
}

void BattleSystem::refresh(unsigned int ellapsedTime) {
	if (m_stage.phase() == BattlePhase::Fight) {
		m_lasted += ellapsedTime;
	} else if (m_lasted > 0 && !m_told) {
		m_told = true;
		SLOG(ska::LogLevel::Info) << "Battle : the fight lasted " << m_lasted << " ms";
	}
	const auto delta = m_stage.delta();
	m_time += delta;
	retarget();
	if (m_stage.castSide >= 0 && m_stage.phase() == BattlePhase::Fight) {
		cast();
	}

	for (const auto shooter : std::exchange(m_stage.missed, {})) {
		if (standing(shooter) && !m_componentAccessor.get<FighterComponent>(shooter).landed) {
			whiff(shooter, m_componentAccessor.get<FighterComponent>(shooter), true);
		}
	}
	for (const auto entity : getEntities()) {
		auto& fighter = m_componentAccessor.get<FighterComponent>(entity);
		fighter.rest = fighter.rest > delta ? fighter.rest - delta : 0;
		fighter.sinceHurt = std::min(FighterComponent::NoHurt, fighter.sinceHurt + delta);
		fighter.rage = fighter.rage > delta ? fighter.rage - delta : 0;
		fighter.blind = fighter.blind > delta ? fighter.blind - delta : 0;
		updateAttack(entity, fighter, delta);
	}
	if (m_bufferedSkill >= 0) {
		const auto player = playedByKeys();
		if (player == 0 || m_time > m_bufferedUntil || useSkill(static_cast<unsigned int>(m_bufferedSkill), player)) {
			m_bufferedSkill = -1;
		}
	}

	if (m_stage.phase() == BattlePhase::Fight) {
		foresee();
		for (const auto entity : getEntities()) {
			rampage(entity, m_componentAccessor.get<FighterComponent>(entity));
		}
		for (const auto entity : getEntities()) {
			auto& fighter = m_componentAccessor.get<FighterComponent>(entity);
			if (fighter.player && fighter.controlledByAI && !m_testPlayer.empty()) {
				if (standing(entity)) {
					playTest(entity, fighter);
				}
				continue;
			}
			if (fighter.controlledByAI && standing(entity)) {
				considerDodging(entity, fighter);
			}
			if (fighter.controlledByAI && m_time >= fighter.nextDecision) {
				// A little irregular : the AI do not act at the same time
				fighter.nextDecision = m_time + m_rules.pause() + static_cast<unsigned long>(ska::NumberUtils::random(0, 120));
				decide(entity, fighter);
			}
		}
	}
}

void BattleSystem::foresee() {
	// The blows foreseen (Prescience : [Effects] delay) : they fall onto the opponent now, wherever it stands
	for (auto it = m_foreseen.begin(); it != m_foreseen.end();) {
		if (m_time < it->at) {
			++it;
			continue;
		}
		const auto from = it->from;
		const auto index = it->skill;
		it = m_foreseen.erase(it);
		if (!standing(from) || !standing(m_componentAccessor.get<FighterComponent>(from).opponent)) {
			continue;
		}
		SLOG(ska::LogLevel::Debug) << "Battle t=" << m_time << " : the blow foreseen falls";
		createSkill(index, from, true);
	}
}

void BattleSystem::rampage(ska::EntityId entity, FighterComponent& fighter) {
	if (fighter.rampageSlot < 0) {
		return;
	}
	// (Its opponent is down : over, not confused)
	if (!standing(entity) || !standing(fighter.opponent)) {
		fighter.rampageSlot = -1;
		fighter.rampageLeft = 0;
		return;
	}
	if (!canAct(entity)) {
		return;
	}
	const auto slot = static_cast<unsigned int>(fighter.rampageSlot);
	if (fighter.rampageLeft > 0) {
		// Again, by itself (no cooldown)
		fighter.rampageLeft--;
		SLOG(ska::LogLevel::Debug) << "Battle t=" << m_time << " : " << (fighter.player ? "the chromis of the player" : "a wild chromis") << " rampages on";
		useSkill(slot, entity, true);
		return;
	}
	// Over : it is confused by it
	fighter.rampageSlot = -1;
	auto tired = SkillDescriptor{};
	tired.status = "confusion";
	tired.statusChance = 100;
	tired.effectDuration = m_componentAccessor.get<SkillsHolderComponent>(entity).skills[slot].effectDuration;
	ApplySkillEffects(m_customEM, m_stage, m_rules, tired, entity, entity);
}

void BattleSystem::createSkill(const unsigned int index, ska::EntityId from, bool foreseen) {
	auto& shc = m_componentAccessor.get<SkillsHolderComponent>(from);
	if (index >= shc.skills.size()) {
		return;
	}
	// From the side of the fighter, where it aimed as it began to prepare it (shown on the ground : it can be stepped aside)
	const auto origin = center(from);
	const auto direction = m_componentAccessor.get<FighterComponent>(from).attackDirection;
	const auto range = static_cast<float>(shc.skills[index].range);
	const auto aim = ska::Point<float>{ origin.x + direction.x * range, origin.y + direction.y * range };
	const auto& hc = m_componentAccessor.get<ska::HitboxComponent>(from);
	const auto front = static_cast<float>(std::max(hc.width, hc.height)) / 2.F;
	const auto start = ska::Point<float>{ origin.x + direction.x * front, origin.y + direction.y * front };

	const auto& descriptor = shc.skills[index];
	const auto particles = descriptor.particleNumber;
	// Falling : onto the opponent where it stands now, in the range
	auto landing = aim;
	if (descriptor.path == SkillPath::Fall) {
		const auto opponent = m_componentAccessor.get<FighterComponent>(from).opponent;
		landing = standing(opponent) ? center(opponent) : aim;
		const auto toLanding = landing - origin;
		const auto distance = std::sqrt(toLanding.x * toLanding.x + toLanding.y * toLanding.y);
		if (distance > range && distance > 0.001F) {
			landing = ska::Point<float>{ origin.x + toLanding.x * range / distance, origin.y + toLanding.y * range / distance };
		}
	}
	for (auto i = 0; i < particles; i++) {
		// Each particle is the skill used (not the skill at the index of the particle)
		auto skill = m_customEM.createSkill(shc, index);

		const auto& scPtr = m_componentPossibleAccessor.get<SkillComponent>(skill);
		if (scPtr == nullptr) {
			continue;
		}

		auto& gcSkill = m_componentAccessor.get<ska::GraphicComponent>(skill);
		auto& sc = *scPtr;
		const auto half = ska::Point<int>(gcSkill.animatedSprites[0].getWidth() / 2, gcSkill.animatedSprites[0].getHeight() / 2);
		auto from_ = start;
		auto to = aim;
		if (descriptor.path == SkillPath::Fall) {
			// From above the spot (a salvo : spread around it), straight down through it
			const auto side = particles > 1 ? (static_cast<float>(i) - static_cast<float>(particles - 1) / 2.F) * static_cast<float>(std::max(descriptor.spacing, 24)) : 0.F;
			from_ = ska::Point<float>{ landing.x + side, landing.y - FallHeight - static_cast<float>(i) * 40.F };
			to = ska::Point<float>{ landing.x + side, landing.y + FallHeight };
			sc.range = static_cast<unsigned int>(FallHeight + static_cast<float>(i) * 40.F + 24.F);
		} else {
			// Fanned out (spread), one after the other (spacing : the later ones start behind)
			const auto angle = particles > 1 && descriptor.spread > 0 ? (static_cast<float>(i) / static_cast<float>(particles - 1) - 0.5F) * static_cast<float>(descriptor.spread) * 3.14159265F / 180.F : 0.F;
			const auto c = std::cos(angle);
			const auto s = std::sin(angle);
			const auto turned = ska::Point<float>{ direction.x * c - direction.y * s, direction.x * s + direction.y * c };
			const auto behind = static_cast<float>(descriptor.spacing * i);
			from_ = ska::Point<float>{ start.x - direction.x * behind, start.y - direction.y * behind };
			to = ska::Point<float>{ from_.x + turned.x * range, from_.y + turned.y * range };
		}
		sc.origin = ska::Point<int>{ static_cast<int>(from_.x), static_cast<int>(from_.y) } - half;
		m_componentAccessor.add<ska::PositionComponent>(skill, sc.origin);
		sc.target = ska::Point<int>{ static_cast<int>(to.x), static_cast<int>(to.y) } - half;
		sc.battler = from;
		sc.foreseen = foreseen;
		// Unleashed : bigger
		if (m_componentAccessor.get<FighterComponent>(from).bondTime > 0) {
			auto& box = m_componentAccessor.get<ska::HitboxComponent>(skill);
			box.xOffset -= static_cast<int>(box.width) / 2;
			box.yOffset -= static_cast<int>(box.height) / 2;
			box.width *= 2;
			box.height *= 2;
			gcSkill.effect.scaleX = 2.F;
			gcSkill.effect.scaleY = 2.F;
			gcSkill.effect.anchorBottom = false;
		}
	}
}

void BattleSystem::updateAttack(ska::EntityId entity, FighterComponent& fighter, unsigned int delta) {
	if (delta == 0) {
		return;
	}
	if (fighter.dashAttack.active()) {
		updateDash(entity, fighter, delta);
		return;
	}
	// Recovery, then free
	if (fighter.recovery > 0) {
		fighter.recovery = fighter.recovery > delta ? fighter.recovery - delta : 0;
		return;
	}
	// Lunge of a contact skill, then its recovery ; a contact of several hits strikes again during it
	if (fighter.lunge > 0) {
		fighter.lunge = fighter.lunge > delta ? fighter.lunge - delta : 0;
		if (fighter.comboLeft > 0 && fighter.comboSkill >= 0) {
			fighter.comboNext = fighter.comboNext > delta ? fighter.comboNext - delta : 0;
			if (fighter.comboNext == 0) {
				fighter.comboLeft--;
				fighter.comboNext = LungeDuration;
				contact(static_cast<unsigned int>(fighter.comboSkill), entity, fighter, true);
			}
		}
		if (fighter.lunge == 0) {
			fighter.recovery = fighter.recoveryDuration;
		}
		return;
	}
	if (fighter.windUp == 0) {
		return;
	}
	// The startup ends : the skill goes
	fighter.windUp = fighter.windUp > delta ? fighter.windUp - delta : 0;
	if (fighter.windUp > 0 || fighter.pendingSkill < 0) {
		return;
	}
	const auto index = static_cast<unsigned int>(fighter.pendingSkill);
	fighter.pendingSkill = -1;
	if (m_stage.phase() != BattlePhase::Fight || !standing(entity) || !standing(fighter.opponent)) {
		return;
	}
	const auto& skill = m_componentAccessor.get<SkillsHolderComponent>(entity).skills[index];
	// Its opponent got away while it prepared it (Poursuite : [Effects] boost fleeing), a dodge as well
	fighter.chasing = distanceTo(entity, fighter.opponent) > fighter.aimDistance + ChaseMargin || m_componentAccessor.get<FighterComponent>(fighter.opponent).dash > 0;
	// Sand in its eyes : its aim wavers, its blow may miss (status.miniska blindAim, blindMisses)
	if (fighter.blind > 0 && skill.kind != SkillKind::Self && skill.kind != SkillKind::Area) {
		const auto angle = static_cast<float>(m_rules.blindAim(ska::NumberUtils::random(0, 99))) * 3.14159265F / 180.F;
		const auto c = std::cos(angle);
		const auto sn = std::sin(angle);
		const auto d = fighter.attackDirection;
		fighter.attackDirection = ska::Point<float>{ d.x * c - d.y * sn, d.x * sn + d.y * c };
		fighter.blindMiss = skill.contact && m_rules.blindMisses(ska::NumberUtils::random(0, 99));
	}
	// What it costs, as it goes (Explosion : all of it, after its blast : below)
	const auto cost = ShareOfMaxHp(m_customEM, entity, skill.cost);
	if (skill.kind == SkillKind::Dash) {
		auto dash = DashAttack{};
		dash.skill = static_cast<int>(index);
		dash.next = skill.dash.count - 1;
		dash.speed = skill.dash.speed;
		// The dice of the dashes the keys do not aim
		dash.angle = m_rules.dashAngle(ska::NumberUtils::random(0, 99));
		dash.style = skill.dash.style;
		// Under the ground : straight at its opponent
		if (dash.style == DashStyle::Burrow) {
			dash.angle = 0;
		}
		dash.delay = m_rules.dashDelay(ska::NumberUtils::random(0, 99), skill.dash.window);
		fighter.dashAttack = dash;
		startDash(entity, fighter);
	} else if (skill.kind == SkillKind::Area || skill.kind == SkillKind::Self) {
		area(index, entity, fighter);
		fighter.release = FighterSystem::ReleaseDuration;
		fighter.recovery = fighter.recoveryDuration;
	} else if (fighter.contactAttack) {
		fighter.lunge = LungeDuration;
		fighter.comboLeft = 0;
		contact(index, entity, fighter);
	} else if (skill.delay > 0) {
		// Foreseen : it strikes later (foresee)
		m_foreseen.push_back(Foreseen{ entity, index, m_time + skill.delay });
		MarkText(m_customEM, m_stage, fighter.opponent, m_rules.mark("foreseen"), 2);
		fighter.release = FighterSystem::ReleaseDuration;
		fighter.recovery = fighter.recoveryDuration;
	} else {
		createSkill(index, entity);
		fighter.release = FighterSystem::ReleaseDuration;
		fighter.recovery = fighter.recoveryDuration;
	}
	if (cost > 0) {
		MarkText(m_customEM, m_stage, entity, m_rules.mark("recoil"), 2);
		HurtItself(m_customEM, m_stage, entity, cost);
	}
}

void BattleSystem::startDash(ska::EntityId entity, FighterComponent& fighter) {
	auto& dash = fighter.dashAttack;
	const auto& skill = m_componentAccessor.get<SkillsHolderComponent>(entity).skills[static_cast<std::size_t>(dash.skill)];
	const auto strike = dash.next == 0;
	dash.phase = strike ? DashAttack::Phase::Strike : DashAttack::Phase::Move;
	dash.left = strike ? skill.dash.strikeDuration : skill.dash.duration;
	dash.length = dash.left;
	dash.again = false;
	dash.aim = true;
	dash.ghost = 0;
	if (!strike) {
		// (Under the ground : out of reach until it comes out)
		fighter.invulnerable = std::max(fighter.invulnerable, dash.style == DashStyle::Burrow ? skill.dash.duration + std::max(skill.dash.window, BurrowWarning) : DashAttackInvulnerability);
	}
	// It digs in, it comes out : a cloud of earth
	if (dash.style == DashStyle::Burrow) {
		auto dust = BattleMark{};
		dust.kind = BattleMark::Kind::Slash;
		dust.position = center(entity);
		dust.value = BurrowDustSprite;
		m_stage.mark(dust);
	}
	m_stage.sound(BattleSound::Dash);
	SLOG(ska::LogLevel::Debug) << "Battle t=" << m_time << " : " << (fighter.player ? "the chromis of the player" : "the wild chromis")
		<< (strike ? " strikes (" : " dashes (") << skill.name << ")";
}

void BattleSystem::updateDash(ska::EntityId entity, FighterComponent& fighter, unsigned int delta) {
	auto& dash = fighter.dashAttack;
	if (m_stage.phase() != BattlePhase::Fight || !standing(entity) || !standing(fighter.opponent)) {
		dash = DashAttack{};
		return;
	}
	const auto& skill = m_componentAccessor.get<SkillsHolderComponent>(entity).skills[static_cast<std::size_t>(dash.skill)];
	// The strike : it hits what it touches on its way (its direction chosen : FighterSystem)
	if (dash.phase == DashAttack::Phase::Strike && !dash.aim && dashHit(entity, fighter)) {
		dash = DashAttack{};
		fighter.recovery = fighter.recoveryDuration;
		return;
	}
	dash.left = dash.left > delta ? dash.left - delta : 0;
	switch (dash.phase) {
	case DashAttack::Phase::Move:
		if (dash.left == 0) {
			dash.phase = DashAttack::Phase::Wait;
			// (Under the ground : the earth rises where it will come out, long enough to be seen, GUIBattle)
			const auto burrow = dash.style == DashStyle::Burrow;
			dash.left = burrow ? std::max(skill.dash.window, BurrowWarning) : skill.dash.window;
			dash.length = dash.left;
			if (burrow) {
				auto mound = BattleMark{};
				mound.kind = BattleMark::Kind::Slash;
				mound.position = center(entity);
				mound.value = BurrowDustSprite;
				m_stage.mark(mound);
			}
			if (dash.again && !burrow) {
				dash.next--;
				startDash(entity, fighter);
			}
		}
		break;
	case DashAttack::Phase::Wait:
		// The next dash : asked by the keys or the AI, by itself at the end of the window (under the ground : not before it was seen)
		if (dash.left == 0 || ((dash.again || (fighter.controlledByAI && dash.length - dash.left >= dash.delay)) &&
				(dash.style != DashStyle::Burrow || dash.length - dash.left >= BurrowWarning))) {
			dash.next--;
			startDash(entity, fighter);
		}
		break;
	case DashAttack::Phase::Strike:
		if (dash.left == 0) {
			SLOG(ska::LogLevel::Debug) << "Battle t=" << m_time << " : " << (fighter.player ? "the chromis of the player" : "the wild chromis") << " misses (" << skill.name << ")";
			dash = DashAttack{};
			fighter.recovery = skill.dash.missRecovery;
			fighter.recoveryDuration = skill.dash.missRecovery;
			if (skill.missCost > 0) {
				MarkText(m_customEM, m_stage, entity, m_rules.mark("recoil"), 2);
				HurtItself(m_customEM, m_stage, entity, ShareOfMaxHp(m_customEM, entity, skill.missCost));
			}
		}
		break;
	default:
		break;
	}
}

ska::Point<float> BattleSystem::centerBeforeDodge(ska::EntityId entity) {
	const auto& fighter = m_componentAccessor.get<FighterComponent>(entity);
	const auto& position = m_componentAccessor.get<ska::PositionComponent>(entity);
	const auto now = center(entity);
	return ska::Point<float>{ now.x + fighter.dashFrom.x - static_cast<float>(position.x), now.y + fighter.dashFrom.y - static_cast<float>(position.y) };
}

bool BattleSystem::dashHit(ska::EntityId entity, FighterComponent& fighter) {
	// (Sand in its eyes : it goes past)
	if (fighter.blindMiss) {
		return false;
	}
	const auto& skill = m_componentAccessor.get<SkillsHolderComponent>(entity).skills[static_cast<std::size_t>(fighter.dashAttack.skill)];
	const auto direction = fighter.dashAttack.direction;
	const auto origin = center(entity);
	const auto radius = [this](ska::EntityId id) {
		const auto& hitbox = m_componentAccessor.get<ska::HitboxComponent>(id);
		return static_cast<float>(std::max(hitbox.width, hitbox.height)) / 2.F;
	};
	// The nearest fighter of the other side it touches, in front of it
	auto target = ska::EntityId{ 0 };
	auto nearest = -1.F;
	for (const auto other : getEntities()) {
		if (!standing(other) || m_componentAccessor.get<FighterComponent>(other).team == fighter.team) {
			continue;
		}
		const auto toOther = center(other) - origin;
		const auto distance = std::sqrt(toOther.x * toOther.x + toOther.y * toOther.y);
		if (distance <= radius(entity) + radius(other) + DashReach && toOther.x * direction.x + toOther.y * direction.y >= 0.F) {
			if (nearest < 0.F || distance < nearest) {
				nearest = distance;
				target = other;
			}
		} else if (EscapingDodge(m_componentAccessor.get<FighterComponent>(other))) {
			const auto before = centerBeforeDodge(other) - origin;
			if (std::sqrt(before.x * before.x + before.y * before.y) <= radius(entity) + radius(other) + DashReach && before.x * direction.x + before.y * direction.y >= 0.F) {
				Escaped(m_customEM, m_rules, m_stage, entity, other);
			}
		}
	}
	if (target == 0) {
		return false;
	}
	SLOG(ska::LogLevel::Debug) << "Battle t=" << m_time << " : " << (fighter.player ? "the chromis of the player" : "the wild chromis") << " touches (" << skill.name << ")";
	auto hit = BattleHit{};
	hit.attacker = entity;
	hit.target = target;
	hit.skill = &skill;
	hit.direction = direction;
	const auto targetCenter = center(target);
	hit.impact = ska::Point<float>{ targetCenter.x - direction.x * radius(target), targetCenter.y - direction.y * radius(target) };
	ApplyBattleHit(m_customEM, m_ged, m_rules, m_stage, hit);
	if (skill.showSprite) {
		auto slash = BattleMark{};
		slash.kind = BattleMark::Kind::Slash;
		slash.position = hit.impact;
		slash.value = skill.id;
		m_stage.mark(slash);
	}
	return true;
}

void BattleSystem::contact(unsigned int index, ska::EntityId entity, FighterComponent& fighter, bool again) {
	// It hits its opponent when it is in its range, in front of it (the direction chosen at the startup)
	const auto& skill = m_componentAccessor.get<SkillsHolderComponent>(entity).skills[index];
	const auto origin = center(entity);
	const auto toOpponent = center(fighter.opponent) - origin;
	const auto distance = std::sqrt(toOpponent.x * toOpponent.x + toOpponent.y * toOpponent.y);
	const auto facing = distance < 0.001F ? 1.F : (toOpponent.x * fighter.attackDirection.x + toOpponent.y * fighter.attackDirection.y) / distance;
	// In front : less than 70 degrees from its direction (always when they touch each other). The nearest of the
	// fighters of the other side it touches
	auto target = ska::EntityId{ 0 };
	auto nearest = -1.F;
	for (const auto other : getEntities()) {
		if (!standing(other) || m_componentAccessor.get<FighterComponent>(other).team == fighter.team) {
			continue;
		}
		const auto toOther = center(other) - origin;
		const auto otherDistance = std::sqrt(toOther.x * toOther.x + toOther.y * toOther.y);
		const auto otherFacing = otherDistance < 0.001F ? 1.F : (toOther.x * fighter.attackDirection.x + toOther.y * fighter.attackDirection.y) / otherDistance;
		// (A next hit of several : it follows the one it pushed, a little further)
		const auto reach = static_cast<float>(skill.range) * (again ? 1.5F : 1.F);
		if (otherDistance <= reach && (otherFacing >= 0.34F || otherDistance < 40.F) && (nearest < 0.F || otherDistance < nearest)) {
			nearest = otherDistance;
			target = other;
		}
	}
	// Those a dodge got out of it
	for (const auto other : getEntities()) {
		if (other == target || !standing(other) || m_componentAccessor.get<FighterComponent>(other).team == fighter.team || !EscapingDodge(m_componentAccessor.get<FighterComponent>(other))) {
			continue;
		}
		const auto before = centerBeforeDodge(other) - origin;
		const auto beforeDistance = std::sqrt(before.x * before.x + before.y * before.y);
		const auto beforeFacing = beforeDistance < 0.001F ? 1.F : (before.x * fighter.attackDirection.x + before.y * fighter.attackDirection.y) / beforeDistance;
		if (beforeDistance <= static_cast<float>(skill.range) && (beforeFacing >= 0.34F || beforeDistance < 40.F)) {
			Escaped(m_customEM, m_rules, m_stage, entity, other);
		}
	}
	// (Sand in its eyes : beside)
	if (!again && fighter.blindMiss) {
		target = 0;
	}
	SLOG(ska::LogLevel::Debug) << "Battle t=" << m_time << " : " << (fighter.player ? "the chromis of the player" : "the wild chromis") << " lunges (" << skill.name << "), "
		<< static_cast<int>(distance) << " px from its opponent : " << (target != 0 ? "it hits" : "missed");
	if (target == 0) {
		// (A next hit of several that finds no one : the others are lost, the first one touched)
		if (again) {
			fighter.comboLeft = 0;
			return;
		}
		whiff(entity, fighter, false);
		if (skill.missCost > 0) {
			// It crashes ([Effects] miss_cost : Pied bondissant)
			MarkText(m_customEM, m_stage, entity, m_rules.mark("recoil"), 2);
			HurtItself(m_customEM, m_stage, entity, ShareOfMaxHp(m_customEM, entity, skill.missCost));
		}
		return;
	}
	// Several hits : the next ones during its lunge, made longer
	if (!again && skill.hitsMax > 1) {
		// (So many by a die : Furie, 2 to 5)
		const auto hits = skill.hitsMax > skill.hitsMin ? ska::NumberUtils::random(skill.hitsMin, skill.hitsMax) : skill.hitsMax;
		fighter.comboSkill = static_cast<int>(index);
		fighter.comboLeft = hits - 1;
		fighter.comboNext = LungeDuration;
		fighter.lunge = LungeDuration * static_cast<unsigned int>(hits);
	}
	auto hit = BattleHit{};
	hit.attacker = entity;
	hit.target = target;
	hit.skill = &skill;
	hit.direction = fighter.attackDirection;
	const auto& targetHitbox = m_componentAccessor.get<ska::HitboxComponent>(target);
	const auto reach = static_cast<float>(std::max(targetHitbox.width, targetHitbox.height)) / 2.F;
	const auto targetCenter = center(target);
	hit.impact = ska::Point<float>{ targetCenter.x - fighter.attackDirection.x * reach, targetCenter.y - fighter.attackDirection.y * reach };
	ApplyBattleHit(m_customEM, m_ged, m_rules, m_stage, hit);
	if (skill.showSprite) {
		auto slash = BattleMark{};
		slash.kind = BattleMark::Kind::Slash;
		slash.position = hit.impact;
		slash.value = skill.id;
		m_stage.mark(slash);
	}
}

void BattleSystem::area(unsigned int index, ska::EntityId entity, FighterComponent& fighter) {
	const auto& skill = m_componentAccessor.get<SkillsHolderComponent>(entity).skills[index];
	const auto origin = center(entity);
	auto wave = BattleMark{};
	wave.kind = BattleMark::Kind::Wave;
	wave.position = origin;
	wave.onPlayer = fighter.team == 0;
	// Its picture over its user (a shield, an aura, a cloud of powder...), as a contact shows its own where it hits
	if (skill.showSprite) {
		auto picture = BattleMark{};
		picture.kind = BattleMark::Kind::Slash;
		picture.position = origin;
		picture.value = skill.id;
		m_stage.mark(picture);
	}
	if (skill.kind == SkillKind::Self) {
		// On itself only
		wave.value = 40;
		m_stage.mark(wave);
		// Unleashed : it shakes off what weakens it
		if (fighter.bondTime > 0) {
			fighter.clearStatus();
			for (auto stat = 0; stat < StatCount; stat++) {
				if (fighter.stages[static_cast<std::size_t>(stat)] < 0) {
					fighter.stages[static_cast<std::size_t>(stat)] = 0;
					fighter.stageMultipliers[static_cast<std::size_t>(stat)] = 1.F;
				}
			}
		}
		ApplySkillEffects(m_customEM, m_stage, m_rules, skill, entity, 0);
		SLOG(ska::LogLevel::Debug) << "Battle t=" << m_time << " : " << (fighter.player ? "the chromis of the player" : "a wild chromis") << " uses " << skill.name << " on itself";
		return;
	}
	// Every fighter of the other side in its range, around it (unleashed : wider)
	const auto range = fighter.bondTime > 0 ? skill.range * 3 / 2 : skill.range;
	wave.value = range;
	m_stage.mark(wave);
	auto touched = 0;
	for (const auto other : getEntities()) {
		if (!standing(other) || m_componentAccessor.get<FighterComponent>(other).team == fighter.team) {
			continue;
		}
		const auto toOther = center(other) - origin;
		const auto distance = std::sqrt(toOther.x * toOther.x + toOther.y * toOther.y);
		if (distance > static_cast<float>(range)) {
			if (EscapingDodge(m_componentAccessor.get<FighterComponent>(other))) {
				const auto before = centerBeforeDodge(other) - origin;
				if (std::sqrt(before.x * before.x + before.y * before.y) <= static_cast<float>(range)) {
					Escaped(m_customEM, m_rules, m_stage, entity, other);
				}
			}
			continue;
		}
		touched++;
		if (skill.hurts()) {
			auto hit = BattleHit{};
			hit.attacker = entity;
			hit.target = other;
			hit.skill = &skill;
			hit.direction = distance < 0.001F ? ska::Point<float>{ 1.F, 0.F } : ska::Point<float>{ toOther.x / distance, toOther.y / distance };
			hit.impact = center(other);
			ApplyBattleHit(m_customEM, m_ged, m_rules, m_stage, hit);
		} else {
			auto& target = m_componentAccessor.get<FighterComponent>(other);
			if (target.invulnerable > 0) {
				MarkText(m_customEM, m_stage, other, m_rules.mark("dodge"), 1);
			} else if (target.guard > 0) {
				MarkText(m_customEM, m_stage, other, m_rules.mark("blocked"), 1);
			} else {
				ApplySkillEffects(m_customEM, m_stage, m_rules, skill, entity, other);
			}
		}
	}
	if (touched == 0) {
		whiff(entity, fighter, false);
	}
	// The effects on itself, whatever it touched
	if (skill.selfStages != Stages{} && (skill.power > 0 || skill.targetStages != Stages{} || !skill.status.empty())) {
		auto selfOnly = skill;
		selfOnly.targetStages = {};
		selfOnly.status.clear();
		ApplySkillEffects(m_customEM, m_stage, m_rules, selfOnly, entity, 0);
	}
	SLOG(ska::LogLevel::Debug) << "Battle t=" << m_time << " : " << (fighter.player ? "the chromis of the player" : "a wild chromis") << " uses " << skill.name << " around it : " << touched << " touched";
}

void BattleSystem::considerDodging(ska::EntityId entity, FighterComponent& fighter) {
	// An attack of a fighter of the other side is coming (its startup, near enough) : the AI may dodge it, once
	for (const auto other : getEntities()) {
		if (!standing(other)) {
			continue;
		}
		const auto& enemy = m_componentAccessor.get<FighterComponent>(other);
		// The startup of a skill, the time before the next dash of a dash skill
		const auto waiting = enemy.dashAttack.phase == DashAttack::Phase::Wait;
		const auto coming = waiting ? enemy.dashAttack.skill : (enemy.windUp > 0 ? enemy.pendingSkill : -1);
		if (enemy.team == fighter.team || coming < 0 || enemy.opponent != entity || fighter.dodgeChecked == other) {
			continue;
		}
		const auto& skill = m_componentAccessor.get<SkillsHolderComponent>(other).skills[static_cast<std::size_t>(coming)];
		const auto toEnemy = center(other) - center(entity);
		const auto distance = std::sqrt(toEnemy.x * toEnemy.x + toEnemy.y * toEnemy.y);
		if (skill.kind == SkillKind::Self || distance > static_cast<float>(skill.range) + 60.F) {
			continue;
		}
		fighter.dodgeChecked = other;
		const auto& bc = m_componentAccessor.get<BattleComponent>(entity);
		// A heavy one : it may answer it with its own (they collide : a clash)
		if (skill.heavy && !waiting && canAct(entity) && answerHeavy(entity, distanceTo(entity, other), m_rules.clashAnswers(GradeName(static_cast<Grade>(bc.grade)), ska::NumberUtils::random(0, 99)))) {
			continue;
		}
		// A wild chromis : its habit first
		auto habit = -1;
		if (fighter.team != 0 && followsHabit(entity)) {
			habit = m_rules.habitDodges(habitOf(entity, fighter), bc.hp * 100 < bc.maxHp * 60,
				fighter.lastDodge == 0 ? 100000 : static_cast<int>(m_time - fighter.lastDodge));
		}
		if (habit == 1 || (habit < 0 && m_rules.dodge(bc.monster, static_cast<int>(waiting ? enemy.dashAttack.left : enemy.windUp), bc.hp, bc.maxHp))) {
			fighter.dodgeRequested = true;
			fighter.lastDodge = m_time;
		}
	}
	// The attack is over : the next one of this enemy will be considered
	if (fighter.dodgeChecked != 0 && (!standing(fighter.dodgeChecked) || m_componentAccessor.get<FighterComponent>(fighter.dodgeChecked).windUp == 0 &&
		!m_componentAccessor.get<FighterComponent>(fighter.dodgeChecked).dashAttack.active())) {
		fighter.dodgeChecked = 0;
	}
}
