#include "Game/__internalConfig/LoggerConfig.h"
#include "ClashSystem.h"
#include <algorithm>
#include <cmath>
#include <utility>
#include "Base/IO/Readers/IniReader.h"
#include "Base/Values/Numbers/NumberUtils.h"
#include "Core/Data/Events/SoundEvent.h"
#include "Core/Inputs/InputContextManager.h"
#include "../BattleEffects.h"
#include "../BattleHit.h"
#include "../BattleItems.h"
#include "Scripting/ScriptVM.h"
#include "../../Data/Bag.h"
#include "../../Data/Team.h"
#include "../BattleRules.h"
#include "../../Mobs/Grade.h"
#include "../SkillsHolderComponent.h"
#include "../../World/WorldState.h"

ClashSystem::ClashSystem(ska::EntityManager& em, CreatureGameEventDispatcher& ged, WorldState& worldState, BattleStage& stage, unsigned int blockSize) :
	OfFighters(em),
	m_entities(em),
	m_ged(ged),
	m_worldState(worldState),
	m_rules(worldState.getBattleRules()),
	m_stage(stage),
	m_blockSize(static_cast<float>(blockSize)),
	m_music("./Music/clash.ogg") {
}

void ClashSystem::leave() {
	if (m_stage.turn.active()) {
		end();
	}
}

int ClashSystem::preparingHeavy(ska::EntityId entity) const {
	const auto& fighter = m_componentAccessor.get<FighterComponent>(entity);
	if (fighter.windUp == 0 || fighter.pendingSkill < 0 || !m_entities.hasComponent<SkillsHolderComponent>(entity)) {
		return -1;
	}
	return m_entities.getComponent<SkillsHolderComponent>(entity).skills[static_cast<std::size_t>(fighter.pendingSkill)].heavy ? fighter.pendingSkill : -1;
}

std::string ClashSystem::name(ska::EntityId entity) const {
	const auto data = ska::IniReader{ "./Data/Monsters/" + std::to_string(m_componentAccessor.get<BattleComponent>(entity).monster) + ".ini" };
	return data.exists("Description name") ? data.get<std::string>("Description name") : "?";
}

unsigned long ClashSystem::cooldown() {
	if (!m_cooldown) {
		m_cooldown = m_rules.turnCooldown();
	}
	return *m_cooldown;
}

bool ClashSystem::collides(int grade) {
	if (m_collidesGrade != grade) {
		m_collidesGrade = grade;
		m_collides = m_rules.clashCollides(GradeName(static_cast<Grade>(grade)));
	}
	return m_collides;
}

void ClashSystem::watch() {
	const auto player = m_stage.player;
	if (!standing(player)) {
		return;
	}
	auto& fighter = m_componentAccessor.get<FighterComponent>(player);
	const auto opponent = fighter.opponent;
	const auto ready = !m_hadTurn || m_time - m_lastTurn >= cooldown();
	// Asked by a script (Battle.clash) : now, with the strongest skill of the opponent
	if (m_stage.clashRequested) {
		m_stage.clashRequested = false;
		if (standing(opponent)) {
			start(opponent);
			return;
		}
	}

	// Forced by a script (Battle.clashAt) : once, the opponent at that share of its hit points
	if (m_stage.clashAt > 0 && standing(opponent)) {
		const auto& weakened = m_componentAccessor.get<BattleComponent>(opponent);
		if (weakened.maxHp > 0 && weakened.hp * 100 <= weakened.maxHp * m_stage.clashAt) {
			m_stage.clashAt = 0;
			m_collided = true;
			SLOG(ska::LogLevel::Info) << "Battle : a clash forced by the script";
			start(opponent);
			return;
		}
	}

	// "Duel !" (BondSystem) : the call of the trainer, now
	if (m_stage.duelAsked) {
		m_stage.duelAsked = false;
		if (standing(opponent)) {
			m_collided = true;
			SLOG(ska::LogLevel::Info) << "Battle : a duel, a clash";
			start(opponent);
			return;
		}
	}

	// An opening : an attack went through the dodge of the chromis of the player, at its start
	for (const auto& passed : std::exchange(m_stage.passed, {})) {
		if (ready && passed.target == player && standing(passed.attacker) && m_componentAccessor.get<FighterComponent>(passed.attacker).team != fighter.team &&
			m_rules.opening(static_cast<int>(passed.age))) {
			open(passed.attacker);
			break;
		}
	}

	if (!standing(opponent)) {
		return;
	}
	const auto& strong = m_componentAccessor.get<BattleComponent>(opponent);
	const auto grade = std::string{ GradeName(static_cast<Grade>(strong.grade)) };
	// A strong one : at its turning point
	if (strong.grade > 0 && strong.maxHp > 0 && !m_turned) {
		if (m_turningGrade != strong.grade) {
			m_turningGrade = strong.grade;
			m_turning = m_rules.clashTurning(grade);
		}
		if (m_turning > 0 && strong.hp * 100 <= strong.maxHp * m_turning) {
			m_turned = true;
			SLOG(ska::LogLevel::Info) << "Battle : a clash at its turning point";
			start(opponent);
			return;
		}
	}
	// The collision : both preparing a heavy attack against each other, near enough
	const auto mine = preparingHeavy(player);
	const auto theirs = preparingHeavy(opponent);
	if (m_collided || mine < 0 || theirs < 0 || m_componentAccessor.get<FighterComponent>(opponent).opponent != player || !collides(strong.grade)) {
		return;
	}
	const auto reach = static_cast<float>(std::max(m_entities.getComponent<SkillsHolderComponent>(player).skills[static_cast<std::size_t>(mine)].range,
		m_entities.getComponent<SkillsHolderComponent>(opponent).skills[static_cast<std::size_t>(theirs)].range)) + m_blockSize;
	const auto between = center(opponent) - center(player);
	if (std::hypot(between.x, between.y) <= reach) {
		m_collided = true;
		SLOG(ska::LogLevel::Info) << "Battle : two heavy attacks collide, a clash";
		start(opponent);
	}
}

void ClashSystem::open(ska::EntityId enemy) {
	auto& fighter = m_componentAccessor.get<FighterComponent>(enemy);
	fighter.windUp = 0;
	fighter.pendingSkill = -1;
	fighter.lunge = 0;
	fighter.dashAttack = {};
	// (In battle time : longer on the screen, the motion is slow)
	constexpr auto Stunned = 700U;
	fighter.stun = std::max(fighter.stun, Stunned);
	m_stage.slowMotion(0.35F, 500);
	m_stage.sound(BattleSound::ClashShine);
	m_stage.shake(120, 4);
	MarkText(m_entities, m_stage, enemy, m_rules.mark("opening"), 2);
	m_stage.cue(BattleCue{ "opening", "" });
	m_lastTurn = m_time;
	m_hadTurn = true;
	SLOG(ska::LogLevel::Info) << "Battle : an opening";
}

void ClashSystem::start(ska::EntityId opponent) {
	// Their attacks stop : the rounds replace them
	for (const auto entity : { m_stage.player, opponent }) {
		auto& fighter = m_componentAccessor.get<FighterComponent>(entity);
		fighter.windUp = 0;
		fighter.pendingSkill = -1;
		fighter.lunge = 0;
		fighter.dash = 0;
		fighter.dashAttack = {};
		fighter.dodgeRequested = false;
		fighter.knockback = {};
	}
	auto& turn = m_stage.turn;
	turn = BattleTurn{};
	turn.kind = BattleTurn::Kind::Clash;
	turn.id = ++m_turns;
	turn.player = m_stage.player;
	turn.opponent = opponent;
	const auto mine = center(m_stage.player);
	const auto theirs = center(opponent);
	turn.center = ska::Point<float>{ (mine.x + theirs.x) / 2.F, (mine.y + theirs.y) / 2.F };
	turn.creature = name(m_stage.player);
	turn.opponentName = name(opponent);
	step(BattleTurn::Step::Impact);
	interface(true);
	m_stage.hitStop(200);
	m_stage.sound(BattleSound::ClashImpact);
	m_stage.sound(BattleSound::StrongHit);
	m_stage.shake(320, 9);
	m_stage.cue(BattleCue{ "clash", "" });
	SLOG(ska::LogLevel::Info) << "Battle : a clash, a chain";
	auto over = std::make_shared<bool>(false);
	m_over = over;
	auto context = ska::scripting::ScriptContext{};
	context.name = ScriptFile;
	const auto started = m_worldState.getScripts().start(ScriptFile, { "clash", GradeName(static_cast<Grade>(m_componentAccessor.get<BattleComponent>(opponent).grade)) }, context,
		[over](bool ok, const std::string& text) {
			if (!ok) {
				SLOG_STATIC(ska::LogLevel::Error, ClashSystem) << "Battle : the turn failed : " << text;
			}
			*over = true;
		});
	if (!started) {
		*over = true;
	}
}

void ClashSystem::step(BattleTurn::Step next) {
	auto& turn = m_stage.turn;
	turn.step = next;
	turn.time = 0;
	switch (next) {
	case BattleTurn::Step::Zoom:
		m_stage.sound(BattleSound::ClashWoosh);
		break;
	case BattleTurn::Step::Shatter:
		m_stage.sound(BattleSound::ClashShatter);
		break;
	case BattleTurn::Step::Versus:
		m_stage.sound(BattleSound::ClashVersus);
		music(true);
		break;
	case BattleTurn::Step::Rebuild:
		m_stage.sound(BattleSound::ClashSwoosh);
		break;
	case BattleTurn::Step::Round:
		m_stage.sound(BattleSound::ClashRound);
		break;
	case BattleTurn::Step::KnockOut:
		m_stage.sound(BattleSound::ClashKnockOut);
		m_stage.sound(BattleSound::KnockOut);
		break;
	case BattleTurn::Step::Return:
		m_stage.sound(BattleSound::ClashWoosh);
		m_stage.sound(BattleSound::ClashShatter);
		break;
	default:
		break;
	}
}

void ClashSystem::intro(unsigned int before, unsigned int now) {
	const auto crossed = [before, now](unsigned int at) { return before < at && now >= at; };
	switch (m_stage.turn.step) {
	case BattleTurn::Step::Shatter:
		if (crossed(380) || crossed(620)) {
			m_stage.sound(BattleSound::ClashShatter);
		}
		break;
	case BattleTurn::Step::Versus:
		// "VS" lands
		if (crossed(420)) {
			m_stage.sound(BattleSound::StrongHit);
		}
		if (crossed(1250)) {
			m_stage.sound(BattleSound::ClashSwoosh);
		}
		break;
	case BattleTurn::Step::Rebuild:
		// The two platforms land
		if (crossed(700) || crossed(860)) {
			m_stage.sound(BattleSound::ClashLand);
		}
		break;
	case BattleTurn::Step::Round:
		if (crossed(BattleTurn::FightAt)) {
			m_stage.sound(BattleSound::ClashShine);
			m_stage.sound(BattleSound::StrongHit);
		}
		break;
	default:
		break;
	}
}

ska::EntityId ClashSystem::side(int side) const {
	return side == 0 ? m_stage.turn.player : m_stage.turn.opponent;
}

void ClashSystem::clear() {
	auto& turn = m_stage.turn;
	turn.attacker = 0;
	turn.target = 0;
	turn.skillSprite = -1;
	turn.contact = false;
	turn.hit = false;
	turn.tick = false;
	turn.damage = 0;
	turn.healed = 0;
	turn.item = -1;
	turn.vessel = false;
	turn.caught = false;
	turn.shakes = 0;
	turn.length = BattleTurn::ActionDuration;
}

void ClashSystem::take() {
	auto& turn = m_stage.turn;
	turn.taken = turn.serial;
	switch (turn.command.order) {
	case BattleTurn::Order::Round:
		clear();
		turn.round = turn.command.value;
		turn.rounds = turn.command.other;
		step(BattleTurn::Step::Round);
		break;
	case BattleTurn::Order::Menu:
		clear();
		step(BattleTurn::Step::Menu);
		turn.busy = false;
		break;
	case BattleTurn::Order::Act:
		act();
		break;
	case BattleTurn::Order::Hurt:
		clear();
		step(BattleTurn::Step::Acting);
		turn.target = side(turn.command.side);
		turn.attacker = turn.target;
		turn.tick = true;
		break;
	case BattleTurn::Order::Item:
		useItem();
		break;
	case BattleTurn::Order::Wear:
		wear();
		turn.busy = false;
		break;
	case BattleTurn::Order::KnockOut:
		turn.knockedOut = side(turn.command.side);
		turn.knockOutLine = turn.command.text;
		step(BattleTurn::Step::KnockOut);
		break;
	case BattleTurn::Order::Leave:
		step(BattleTurn::Step::Return);
		break;
	default:
		break;
	}
}

void ClashSystem::act() {
	auto& turn = m_stage.turn;
	clear();
	step(BattleTurn::Step::Acting);
	turn.effects.clear();
	turn.effectiveness = 100;
	turn.guarded = false;
	turn.damaging = false;
	const auto attacker = side(turn.command.side);
	if (!standing(attacker) || !m_entities.hasComponent<SkillsHolderComponent>(attacker)) {
		turn.busy = false;
		return;
	}
	const auto& skills = m_entities.getComponent<SkillsHolderComponent>(attacker).skills;
	if (turn.command.value < 0 || turn.command.value >= static_cast<int>(skills.size())) {
		turn.busy = false;
		return;
	}
	const auto& skill = skills[static_cast<std::size_t>(turn.command.value)];
	turn.attacker = attacker;
	turn.target = side(1 - turn.command.side);
	turn.skillSprite = skill.id;
	turn.contact = skill.contact;
	SLOG(ska::LogLevel::Debug) << "Battle : the clash, " << name(attacker) << " uses " << skill.name;
	m_stage.sound(BattleSound::ClashAttack);
	m_stage.sound(BattleSound::Cast);
}

void ClashSystem::hit() {
	auto& turn = m_stage.turn;
	turn.hit = true;
	turn.hitAge = 0;
	const auto attacker = turn.attacker;
	const auto target = turn.target;
	// The whole skill at once (no particles to share its power), it cannot miss
	auto skill = m_entities.getComponent<SkillsHolderComponent>(attacker).skills[static_cast<std::size_t>(turn.command.value)];
	skill.particleNumber = 1;
	// A skill of several hits (Furie, Dards jumeaux) : all its hits at once, so many by its die, the power of all of them (not shared)
	auto struck = 1;
	if (skill.hitsMax > 1) {
		struck = ska::NumberUtils::random(skill.hitsMin, skill.hitsMax);
		skill.power = skill.power > 0 ? std::max(1, skill.power * struck / std::max(1, skill.hits)) : 0;
	}
	skill.hits = skill.hitsMin = skill.hitsMax = 1;
	// (No room to blow back in a clash : Hurlement scares only)
	skill.push = 0;
	// (Its place in the chain)
	skill.power = skill.power > 0 ? std::max(1, skill.power * turn.command.other / 100) : 0;
	m_stage.sound(BattleSound::ClashHit);
	// What it did, said after the hit as in the first games
	auto effects = std::vector<SkillEffect>{};
	auto effectiveness = 100;
	turn.damaging = skill.hurts();
	if (skill.kind == SkillKind::Self) {
		turn.damaging = false;
		ApplySkillEffects(m_entities, m_stage, m_rules, skill, attacker, 0, &effects);
		// Téléport : out of the clash at once (then out of the battle, if it may : BattleDirectorSystem)
		if (skill.teleport) {
			turn.escaped = true;
			SLOG(ska::LogLevel::Info) << "Battle : the clash, " << name(attacker) << " teleports out of it";
		}
	} else if (standing(target)) {
		auto& hp = m_componentAccessor.get<BattleComponent>(target).hp;
		const auto before = hp;
		auto& fighter = m_componentAccessor.get<FighterComponent>(target);
		fighter.invulnerable = 0;
		turn.guarded = fighter.guard > 0;
		if (turn.damaging) {
			auto battleHit = BattleHit{};
			battleHit.attacker = attacker;
			battleHit.target = target;
			battleHit.skill = &skill;
			const auto toTarget = center(target) - center(attacker);
			const auto length = std::sqrt(toTarget.x * toTarget.x + toTarget.y * toTarget.y);
			battleHit.direction = length < 0.001F ? ska::Point<float>{ 1.F, 0.F } : ska::Point<float>{ toTarget.x / length, toTarget.y / length };
			battleHit.impact = center(target);
			battleHit.effects = &effects;
			battleHit.effectiveness = &effectiveness;
			ApplyBattleHit(m_entities, m_ged, m_rules, m_stage, battleHit);
			hold(target);
		} else if (turn.guarded) {
			MarkText(m_entities, m_stage, target, m_rules.mark("blocked"), 1);
			m_stage.sound(BattleSound::Guard);
		} else {
			ApplySkillEffects(m_entities, m_stage, m_rules, skill, attacker, target, &effects);
		}
		turn.damage = std::max(0, before - hp);
		if (struck > 1 && turn.damage > 0) {
			MarkText(m_entities, m_stage, target, m_rules.mark("hits", struck), 2);
			SLOG(ska::LogLevel::Debug) << "Battle : the clash, " << skill.name << " hits " << struck << " times, " << turn.damage << " damage";
		}
		if (turn.damage > 0) {
			turn.combo = attacker == m_stage.player ? turn.combo + 1 : 0;
		}
	}
	turn.effectiveness = effectiveness;
	for (const auto& effect : effects) {
		auto told = TurnEffect{};
		told.kind = effect.kind == SkillEffect::Kind::Stat ? "stat" : (effect.kind == SkillEffect::Kind::Status ? "status" : (effect.kind == SkillEffect::Kind::Flinch ? "flinch" : "guard"));
		told.side = effect.fighter == turn.player ? 0 : 1;
		told.stat = effect.stat;
		told.change = effect.change;
		told.changed = effect.changed;
		told.status = StatusKey(effect.status);
		turn.effects.push_back(std::move(told));
	}
}

void ClashSystem::useItem() {
	auto& turn = m_stage.turn;
	clear();
	step(BattleTurn::Step::Acting);
	turn.result = "none";
	const auto item = turn.command.value;
	auto& bag = m_worldState.getBag();
	const auto data = Bag::data(item);
	const auto kind = m_rules.itemKind(item);
	if (!data.has_value() || bag.count(item) <= 0 || kind.empty()) {
		turn.busy = false;
		return;
	}
	turn.item = item;
	turn.attacker = turn.player;
	turn.target = turn.player;
	if (kind == "capture") {
		if (!RoomForAnother(m_worldState) || !standing(turn.opponent)) {
			turn.item = -1;
			turn.busy = false;
			return;
		}
		turn.target = turn.opponent;
		turn.vessel = true;
		bag.remove(item, 1);
		const auto dice = RollCapture(m_entities, m_worldState, turn.target, item);
		turn.caught = dice.caught;
		turn.shakes = dice.shakes;
		turn.length = turn.vesselEnd() + (turn.caught ? 1700U : 1100U);
		m_stage.sound(BattleSound::BallThrow);
	} else {
		m_stage.sound(BattleSound::Cast);
	}
	m_stage.cue(BattleCue{ turn.vessel ? "capture" : "potion", data->name });
}

void ClashSystem::playItem(unsigned int before) {
	auto& turn = m_stage.turn;
	const auto crossed = [before, &turn](unsigned int at) { return before < at && turn.time >= at; };
	if (turn.vessel) {
		const auto end = turn.vesselEnd();
		if (crossed(BattleTurn::VesselFlight)) {
			m_stage.sound(BattleSound::VesselIn);
		}
		if (crossed(BattleTurn::VesselDrop - 120)) {
			m_stage.sound(BattleSound::VesselDrop);
		}
		for (auto k = 1; k <= turn.shakes; k++) {
			if (crossed(BattleTurn::VesselDrop + static_cast<unsigned int>(k - 1) * BattleTurn::ShakeTime + 200)) {
				m_stage.sound(BattleSound::BallShake);
			}
		}
		if (crossed(end)) {
			turn.hit = true;
			turn.hitAge = 0;
			if (turn.caught && standing(turn.target)) {
				CaptureFighter(m_entities, m_ged, m_worldState, m_stage, turn.target);
				turn.result = "caught";
				m_stage.sound(BattleSound::BallCaught);
				m_stage.sound(BattleSound::ClashShine);
			} else {
				turn.result = "free";
				SLOG(ska::LogLevel::Info) << "Battle : the clash, the wild chromis breaks free";
				m_stage.sound(BattleSound::BallOpen);
			}
			turn.busy = false;
		}
	} else if (!turn.hit && turn.time >= BattleTurn::HitDelay) {
		turn.hit = true;
		turn.hitAge = 0;
		if (standing(turn.attacker)) {
			turn.healed = HealFighter(m_entities, m_stage, m_rules, m_worldState.getBag(), turn.item, turn.attacker);
		}
		turn.result = turn.healed > 0 ? "healed" : "none";
		turn.busy = false;
	}
}

void ClashSystem::hurt() {
	auto& turn = m_stage.turn;
	turn.hit = true;
	turn.hitAge = 0;
	if (!standing(turn.attacker)) {
		return;
	}
	auto& fighter = m_componentAccessor.get<FighterComponent>(turn.attacker);
	auto& battle = m_componentAccessor.get<BattleComponent>(turn.attacker);
	const auto before = battle.hp;
	battle.hp -= std::min(battle.hp, fighter.statusDamage);
	hold(turn.attacker);
	const auto damage = std::max(0, before - battle.hp);
	fighter.hpDelay = 300;
	fighter.statusBurst = FighterComponent::StatusBurstDuration;
	turn.damage = damage;
	m_stage.sound(BattleSound::Status);
	// Leech : the hit points heal the one who gave it
	if (fighter.statusLeech && standing(fighter.statusSource)) {
		auto& source = m_componentAccessor.get<BattleComponent>(fighter.statusSource);
		source.hp = std::min(source.maxHp, source.hp + damage);
	}
	SLOG(ska::LogLevel::Info) << "Battle : the clash, round " << turn.round << ", its status hurts " << name(turn.attacker) << " (" << damage << ")";
}

void ClashSystem::wear() {
	auto& turn = m_stage.turn;
	const auto time = static_cast<unsigned int>(std::max(0, turn.command.value));
	const auto passed = [time](unsigned int& left) {
		const auto before = left;
		left = left > time ? left - time : 0;
		return before > 0 && left == 0;
	};
	for (auto which = 0; which < 2; which++) {
		auto& worn = turn.worn[static_cast<std::size_t>(which)];
		worn.clear();
		const auto entity = side(which);
		if (!standing(entity)) {
			continue;
		}
		auto& fighter = m_componentAccessor.get<FighterComponent>(entity);
		// Protected for its round only (Abri ; its stance, Riposte ; Ténacité)
		fighter.guard = 0;
		fighter.riposte = 0;
		fighter.endure = 0;
		// The time of the round passes : its mist, its safeguard ; rooted, it heals (Racines : so much a second)
		passed(fighter.mist);
		passed(fighter.safeguard);
		if (fighter.root > 0) {
			auto& bc = m_componentAccessor.get<BattleComponent>(entity);
			const auto seconds = std::min(time, fighter.root) / 1000;
			const auto gain = std::min(bc.maxHp - bc.hp, m_rules.rootHeal(bc.maxHp) * static_cast<int>(seconds));
			passed(fighter.root);
			if (gain > 0 && bc.hp > 0) {
				bc.hp += gain;
				MarkText(m_entities, m_stage, entity, m_rules.mark("heal", gain), 0);
			}
		}
		if (fighter.status != FighterStatus::None && passed(fighter.statusTime)) {
			worn.emplace_back(StatusKey(fighter.status));
			fighter.clearStatus();
		}
		auto reset = false;
		for (std::size_t stat = 0; stat < fighter.stages.size(); stat++) {
			if (passed(fighter.stageTime[stat])) {
				fighter.stages[stat] = 0;
				fighter.stageMultipliers[stat] = 1.F;
				reset = true;
			}
		}
		if (reset) {
			worn.emplace_back("stats");
		}
	}
}

void ClashSystem::play(unsigned int before) {
	auto& turn = m_stage.turn;
	if (turn.command.order == BattleTurn::Order::Settle) {
		if (turn.time >= turn.length) {
			clear();
			turn.busy = false;
		}
		return;
	}
	if (!turn.busy) {
		return;
	}
	switch (turn.command.order) {
	case BattleTurn::Order::Act:
		// The wind up, then it charges
		if (before < 420 && turn.time >= 420) {
			m_stage.sound(BattleSound::Dash);
		}
		if (turn.time >= BattleTurn::HitDelay) {
			hit();
			turn.busy = false;
		}
		break;
	case BattleTurn::Order::Hurt:
		if (turn.time >= BattleTurn::HitDelay / 2) {
			hurt();
			turn.busy = false;
		}
		break;
	case BattleTurn::Order::Item:
		playItem(before);
		break;
	default:
		break;
	}
}

void ClashSystem::hold(const ska::EntityId target) {
	auto& turn = m_stage.turn;
	if (m_stage.clashFloor <= 0 || target != turn.opponent || !m_entities.hasComponent<BattleComponent>(target)) {
		return;
	}
	auto& battle = m_componentAccessor.get<BattleComponent>(target);
	const auto least = std::max(1, battle.maxHp * m_stage.clashFloor / 100);
	if (battle.hp <= least) {
		battle.hp = std::max(battle.hp, least);
		if (!turn.escaped) {
			SLOG(ska::LogLevel::Info) << "Battle : the clash, " << name(target) << " held at " << battle.hp << " hit points, it breaks free";
		}
		turn.escaped = true;
	}
}

void ClashSystem::end() {
	m_stage.turn = BattleTurn{};
	m_lastTurn = m_time;
	m_hadTurn = true;
	m_over.reset();
	music(false);
	interface(false);
	SLOG(ska::LogLevel::Info) << "Battle : the clash is over, the real time goes on";
}

void ClashSystem::interface(bool hidden) {
	auto event = InterfaceEvent{};
	event.hidden = hidden;
	m_ged.ska::Observable<InterfaceEvent>::notifyObservers(event);
}

void ClashSystem::music(bool clash) {
	if (clash == m_musicPlayed) {
		return;
	}
	// Over the music of the battle, and back to it where it was
	auto event = ska::SoundEvent{ clash ? &m_music : nullptr, clash ? ska::SoundEventType::PUSH_MUSIC : ska::SoundEventType::POP_MUSIC };
	m_ged.ska::Observable<ska::SoundEvent>::notifyObservers(event);
	m_musicPlayed = clash;
}

void ClashSystem::refresh(unsigned int ellapsedTime) {
	m_time += m_stage.delta();
	auto& turn = m_stage.turn;
	if (!turn.active()) {
		if (m_stage.phase() == BattlePhase::Fight && !m_stage.cinematic.active) {
			watch();
		}
		return;
	}
	// The battle ended meanwhile (it should not : the K.O. waits for the end of the clash)
	if (m_stage.phase() != BattlePhase::Fight) {
		end();
		return;
	}
	// The script is over without leaving (it failed) : the real time goes on
	if (m_over != nullptr && *m_over && turn.step != BattleTurn::Step::Return) {
		end();
		return;
	}
	if (turn.serial != turn.taken) {
		take();
	}
	const auto before = turn.time;
	turn.time += turn.step == BattleTurn::Step::Acting && turn.item < 0 ? static_cast<unsigned int>(static_cast<float>(ellapsedTime) * turn.speed) : ellapsedTime;
	turn.total += ellapsedTime;
	turn.hitAge += ellapsedTime;
	// The battle stays stopped during the clash (the bars drain : real time)
	m_stage.hitStop(120);
	intro(before, turn.time);
	const auto done = [&turn](BattleTurn::Order order) {
		if (turn.command.order == order) {
			turn.busy = false;
		}
	};
	switch (turn.step) {
	case BattleTurn::Step::Impact:
		if (turn.time >= BattleTurn::ImpactDuration) {
			step(BattleTurn::Step::Zoom);
		}
		break;
	case BattleTurn::Step::Zoom:
		if (turn.time >= BattleTurn::ZoomDuration) {
			step(BattleTurn::Step::Shatter);
		}
		break;
	case BattleTurn::Step::Shatter:
		if (turn.time >= BattleTurn::ShatterDuration) {
			step(BattleTurn::Step::Versus);
		}
		break;
	case BattleTurn::Step::Versus:
		if (turn.time >= BattleTurn::VersusDuration) {
			step(BattleTurn::Step::Rebuild);
		}
		break;
	case BattleTurn::Step::Rebuild:
		if (turn.time >= BattleTurn::RebuildDuration) {
			done(BattleTurn::Order::Intro);
		}
		break;
	case BattleTurn::Step::Round:
		if (turn.time >= BattleTurn::RoundDuration) {
			done(BattleTurn::Order::Round);
		}
		break;
	case BattleTurn::Step::Acting:
		play(before);
		break;
	case BattleTurn::Step::KnockOut:
		if (turn.time >= BattleTurn::KnockOutDuration) {
			done(BattleTurn::Order::KnockOut);
		}
		break;
	case BattleTurn::Step::Return:
		if (turn.time >= BattleTurn::ReturnDuration) {
			end();
		}
		break;
	case BattleTurn::Step::Menu:
		break;
	}
}
