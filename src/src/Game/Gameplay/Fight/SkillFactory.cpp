#include "Game/__internalConfig/LoggerConfig.h"
#include "SkillFactory.h"
#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <vector>
#include "Base/IO/Readers/IniReader.h"
#include <algorithm>
#include "SkillDescriptor.h"
#include "SkillsHolderComponent.h"
#include "Moveset.h"
#include "Game/Gameplay/Fight/BattleRules.h"

void LoadRawStatistics(RawStatistics<int>& stats, ska::IniReader& data, const std::string& block) {
	stats.hp = data.get<int>(block + " hp");
	stats.defense = data.get<int>(block + " defense");
	stats.speDefense = data.get<int>(block + " spe_defense");
	stats.speAttack = data.get<int>(block + " spe_attack");
	stats.speed = data.get<int>(block + " speed") / 2;
	stats.attack = data.get<int>(block + " attack");
}

SkillFactory::SkillFactory(WorldState& ws, unsigned int level): 
	m_worldState(ws),
	m_level(level) {
	
}

void SkillFactory::createSkill(SkillDescriptor& sd, const std::string& skillPath) const {
	Load(sd, skillPath, m_worldState.getWorld().getBlockSize());
}

void SkillFactory::Load(SkillDescriptor& sd, const std::string& skillPath, const unsigned int blockSize) {
	ska::IniReader skillData;
	if (!skillData.load(skillPath)) {
		SLOG_STATIC(ska::LogLevel::Warn, SkillFactory) << "Skill file not found : " << skillPath;
		return;
	}

	sd.style1 = skillData.get<std::string>("Description style_1");
	sd.style2 = skillData.get<std::string>("Description style_2");
	sd.description = skillData.get<std::string>("Description description");
	sd.name = skillData.get<std::string>("Description name");
	sd.type = skillData.get<std::string>("Description type");
	sd.context = skillData.get<std::string>("Description context");

	const std::string& particleNumber = "Particle number";
	const std::string& particleSpeed = "Particle speed";
	const std::string& particleKnockback = "Particle knockback";
	const std::string& particleNoise = "Particle noise";
	const std::string& particleAmplitude = "Particle amplitude";

	sd.particleNumber = skillData.exists(particleNumber) ? skillData.get<int>(particleNumber) : 0;
	sd.speed = skillData.exists(particleSpeed) ? skillData.get<float>(particleSpeed) : 0;
	sd.knockback = static_cast<int>(skillData.exists(particleKnockback) ? skillData.get<float>(particleKnockback) : 0);
	sd.noise = static_cast<int>(skillData.exists(particleNoise) ? skillData.get<float>(particleNoise) : 0);
	sd.amplitude = skillData.exists(particleAmplitude) ? skillData.get<float>(particleAmplitude) : 0;;


	sd.id = skillData.get<int>("Description id");
	const auto path = skillData.exists("Particle path") ? skillData.get<std::string>("Particle path") : std::string{ "straight" };
	sd.path = path == "fall" ? SkillPath::Fall : (path == "beam" ? SkillPath::Beam : (path == "boomerang" ? SkillPath::Boomerang : (path == "bounce" ? SkillPath::Bounce : SkillPath::Straight)));
	sd.spacing = skillData.exists("Particle spacing") ? std::max(0, skillData.get<int>("Particle spacing")) : 0;
	sd.spread = skillData.exists("Particle spread") ? std::max(0, skillData.get<int>("Particle spread")) : 0;

	sd.cooldown = skillData.get<unsigned int>("Stats cooldown");
	sd.range = skillData.get<int>("Stats blocks_range") * static_cast<int>(blockSize);

	if (sd.style1 == "Buff" || sd.style2 == "Buff") {
		LoadRawStatistics(sd.buffAlly, skillData, "BuffsAlly");
		LoadRawStatistics(sd.buffEnemy, skillData, "BuffsEnemy");
		sd.alterAlly = skillData.get<int>("StatusAlter ally");
		sd.alterEnemy = skillData.get<int>("StatusAlter enemy");
	}

	sd.power = skillData.exists("Particle damage") ? skillData.get<int>("Particle damage") : -sd.buffEnemy.hp;
	// A dash skill touches as a contact one (its drawing in a clash)
	const auto dash = sd.style2 == "Dash";
	sd.contact = dash || sd.style1 == "Contact" || sd.style2 == "Contact";
	sd.kind = dash ? SkillKind::Dash : (sd.contact ? SkillKind::Contact : (sd.style2 == "Area" ? SkillKind::Area : (sd.style2 == "Self" ? SkillKind::Self : SkillKind::Projectile)));
	if (dash) {
		const auto value = [&skillData](const std::string& key, int fallback) {
			return skillData.exists("Dash " + key) ? std::max(0, skillData.get<int>("Dash " + key)) : fallback;
		};
		const auto defaults = DashDescriptor{};
		sd.dash.count = std::max(1, value("count", defaults.count));
		sd.dash.speed = static_cast<float>(value("speed", static_cast<int>(defaults.speed)));
		sd.dash.duration = static_cast<unsigned int>(value("duration", static_cast<int>(defaults.duration)));
		sd.dash.strikeDuration = static_cast<unsigned int>(value("strike_duration", static_cast<int>(defaults.strikeDuration)));
		sd.dash.window = static_cast<unsigned int>(value("window", static_cast<int>(defaults.window)));
		sd.dash.missRecovery = static_cast<unsigned int>(value("miss_recovery", static_cast<int>(defaults.missRecovery)));
		const auto style = skillData.exists("Dash style") ? skillData.get<std::string>("Dash style") : std::string{};
		sd.dash.style = style == "leap" ? DashStyle::Leap : (style == "roll" ? DashStyle::Roll : (style == "burrow" ? DashStyle::Burrow : DashStyle::Rush));
		sd.particleNumber = std::max(sd.particleNumber, 1);
	}
	// An area or self skill has no particle : it can be used all the same
	if (sd.kind == SkillKind::Area || sd.kind == SkillKind::Self) {
		sd.particleNumber = std::max(sd.particleNumber, 1);
	}
	const auto effect = [&skillData](const std::string& key, int fallback) {
		return skillData.exists("Effects " + key) ? skillData.get<int>("Effects " + key) : fallback;
	};
	for (auto stat = 0; stat < StatCount; stat++) {
		sd.targetStages[static_cast<std::size_t>(stat)] = effect(std::string{ "target_" } + StatKeys[stat], 0);
		sd.selfStages[static_cast<std::size_t>(stat)] = effect(std::string{ "self_" } + StatKeys[stat], 0);
	}
	sd.status = skillData.exists("Effects status") ? skillData.get<std::string>("Effects status") : std::string{};
	sd.statusChance = effect("status_chance", 100);
	sd.stageChance = effect("stage_chance", 100);
	sd.effectDuration = static_cast<unsigned int>(effect("duration", 6000));
	sd.fixedDamage = effect("fixed_damage", 0);
	sd.damageBy = skillData.exists("Effects damage_by") ? skillData.get<std::string>("Effects damage_by") : std::string{};
	sd.riposte = static_cast<unsigned int>(std::max(0, effect("riposte", 0)));
	sd.stockpile = effect("stockpile", 0) != 0;
	sd.swallow = effect("swallow", 0) != 0;
	sd.heal = std::clamp(effect("heal", 0), 0, 100);
	sd.healBy = skillData.exists("Effects heal_by") ? skillData.get<std::string>("Effects heal_by") : std::string{};
	sd.cure = effect("cure", 0) != 0;
	sd.rest = effect("rest", 0) != 0;
	sd.root = static_cast<unsigned int>(std::max(0, effect("root", 0)));
	sd.endure = static_cast<unsigned int>(std::max(0, effect("endure", 0)));
	sd.mist = static_cast<unsigned int>(std::max(0, effect("mist", 0)));
	sd.safeguard = static_cast<unsigned int>(std::max(0, effect("safeguard", 0)));
	sd.push = std::max(0, effect("push", 0));
	sd.haze = effect("haze", 0) != 0;
	sd.teleport = effect("teleport", 0) != 0;
	sd.drain = effect("drain", 0);
	sd.recoil = effect("recoil", 0);
	sd.cost = effect("cost", 0);
	sd.missCost = effect("miss_cost", 0);
	sd.spare = effect("spare", 0) != 0;
	sd.pierceGuard = effect("pierce_guard", 0) != 0;
	// ("2-5" : a die between the two)
	const auto hits = skillData.exists("Particle hits") ? skillData.get<std::string>("Particle hits") : std::string{ "1" };
	const auto dashAt = hits.find('-');
	sd.hitsMin = std::max(1, std::atoi(hits.substr(0, dashAt).c_str()));
	sd.hitsMax = dashAt == std::string::npos ? sd.hitsMin : std::max(sd.hitsMin, std::atoi(hits.substr(dashAt + 1).c_str()));
	sd.hits = (sd.hitsMin + sd.hitsMax) / 2;
	const auto when = skillData.exists("Effects when") ? skillData.get<std::string>("Effects when") : std::string{};
	sd.when = when == "asleep" ? SkillWhen::Asleep : (when == "target_asleep" ? SkillWhen::TargetAsleep : (when == "first" ? SkillWhen::First :
		(when == "target_preparing" ? SkillWhen::TargetPreparing : SkillWhen::Always)));
	sd.boost = skillData.exists("Effects boost") ? skillData.get<std::string>("Effects boost") : std::string{};
	sd.chain = std::max(0, effect("chain", 0));
	sd.rage = std::max(0, effect("rage", 0));
	sd.rampage = std::max(0, effect("rampage", 0));
	sd.delay = static_cast<unsigned int>(std::max(0, effect("delay", 0)));
	sd.coins = effect("coins", 0) != 0;
	sd.steal = effect("steal", 0) != 0;
	sd.blind = static_cast<unsigned int>(std::max(0, effect("blind", 0)));
	sd.showSprite = !skillData.exists("Particle show_sprite") || skillData.get<int>("Particle show_sprite") != 0;
	sd.startup = skillData.exists("Stats startup") ? skillData.get<unsigned int>("Stats startup") : (sd.contact ? 200 : 250);
	sd.heavy = skillData.exists("Stats weight") && skillData.get<std::string>("Stats weight") == "heavy";
	sd.hold = skillData.exists("Stats hold") ? skillData.get<unsigned int>("Stats hold") : 0;
	sd.recovery = skillData.exists("Stats recovery") ? skillData.get<unsigned int>("Stats recovery") : 250;
	sd.special = skillData.exists("Description class") && skillData.get<std::string>("Description class") == "Speciale";
}

void SkillFactory::loadSkills(const ska::IniReader& reader, const ska::EntityId, SkillsHolderComponent& shc, const std::vector<int>* moveset) const {
	// The skills it knows : its moveset, else those of its level (Data/Battle/skills.miniska). A skill without its file
	// (not written yet) is left out
	const auto learnable = LearnableSkills(reader);
	const auto known = moveset != nullptr && !moveset->empty() ? *moveset : DefaultMoveset(m_worldState.getBattleRules(), reader, static_cast<int>(m_level));
	auto slot = std::size_t{ 0 };
	for (const auto index : known) {
		const auto found = std::find_if(learnable.begin(), learnable.end(), [index](const LearnableSkill& s) { return s.index == index; });
		if (found != learnable.end() && slot < shc.skills.size()) {
			createSkill(shc.skills[slot++], found->file);
		}
	}

	// Every chromis has Charge (the basic attack) : in the first slot that cannot be used in a battle
	// (no skill, or a skill without projectile : the buffs do not exist in this version of the game)
	// (Not twice : its moves can have it)
	auto basic = SkillDescriptor{};
	createSkill(basic, BasicAttack);
	if (std::any_of(shc.skills.begin(), shc.skills.end(), [&basic](const SkillDescriptor& s) { return s.name == basic.name; })) {
		return;
	}
	for (auto& skill : shc.skills) {
		if (skill.particleNumber <= 0) {
			skill = SkillDescriptor{};
			createSkill(skill, BasicAttack);
			break;
		}
	}
}