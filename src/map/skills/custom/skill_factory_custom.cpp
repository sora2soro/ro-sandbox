// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "skill_factory_custom.hpp"

#include <algorithm>
#include <unordered_map>

#include <common/strlib.hpp>

#include "map/clif.hpp"
#include "map/map.hpp"
#include "map/pc.hpp"
#include "map/status.hpp"

#include "../archer/doublestrafe.hpp"
#include "../merchant/adrenalinerush.hpp"
#include "map/battle.hpp"
#include "map/mob.hpp"
#include "map/skill.hpp"
#include "map/unit.hpp"

// [RO Sandbox] Rapid Strikes (BS_ADRENALINE reskin for Thief/Assassin)
// Base (Lv 1..5):
//   Lv 1: ASPD +3, HIT +10, DMG -75%, 2.4s
//   Lv 2: ASPD +5, HIT +20, DMG -70%, 2.4s
//   Lv 3: ASPD +6, HIT +30, DMG -55%, 2.4s
//   Lv 4: ASPD +7, HIT +40, DMG -50%, 2.6s
//   Lv 5: ASPD +9, HIT +50, DMG -45%, 3.0s
// Katar Passive Bonus (AS_SONICBLOW Lv 1..5 when wielding Katar):
//   Lv 1: +4 ASPD, +10 HIT, +15% DMG, +0.2s
//   Lv 2: +5 ASPD, +20 HIT, +20% DMG, +0.32s
//   Lv 3: +6 ASPD, +30 HIT, +45% DMG, +0.4s
//   Lv 4: +8 ASPD, +40 HIT, +50% DMG, +0.6s
//   Lv 5: +9 ASPD, +50 HIT, +65% DMG, +1.2s
//   + 15% chance to Stun for 2.5s on hit, locks weapon switching, displays Sonic Blow visual,
//   and converts any excess total ASPD above 192 into +1% damage per excess ASPD.
class SkillCustomAdrenalineRush : public SkillAdrenalineRush {
public:
void castendNoDamageId(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32& flag) const override {
map_session_data* sd = BL_CAST(BL_PC, src);

if (sd != nullptr && (sd->class_ & MAPID_FIRSTMASK) == MAPID_THIEF) {
static const int32 base_aspd[5] = { 3, 5, 6, 7, 9 };
static const int32 base_hit[5]  = { 10, 20, 30, 40, 50 };
static const int32 base_dmg[5]  = { -75, -70, -55, -50, -45 };
static const t_tick base_dur[5] = { 2400, 2400, 2400, 2600, 3000 };

int32 idx = std::clamp<int32>(skill_lv, 1, 5) - 1;
int32 total_aspd = base_aspd[idx];
int32 total_hit  = base_hit[idx];
int32 total_dmg  = base_dmg[idx];
t_tick duration  = base_dur[idx];
bool has_katar_bonus = false;
uint16 sb_lv = 0;

if (sd->status.weapon == W_KATAR) {
sb_lv = std::min<uint16>(5, pc_checkskill(sd, AS_SONICBLOW));
if (sb_lv > 0) {
static const int32 katar_aspd[5] = { 4, 5, 6, 8, 9 };
static const int32 katar_hit[5]  = { 10, 20, 30, 40, 50 };
static const int32 katar_dmg[5]  = { 15, 20, 45, 50, 65 };
static const t_tick katar_dur[5] = { 200, 320, 400, 600, 1200 };

int32 sidx = sb_lv - 1;
total_aspd += katar_aspd[sidx];
total_hit  += katar_hit[sidx];
total_dmg  += katar_dmg[sidx];
duration   += katar_dur[sidx];
has_katar_bonus = true;
}
}

// Encode katar flag (1000) + signed damage modifier offset (+200) into val4
// Excess ASPD > 192 is computed dynamically in status.cpp and stored in upper digits (* 10000)
int32 packed_val4 = (has_katar_bonus ? 1000 : 0) + (total_dmg + 200);
bool started = sc_start4(src, src, SC_RSTRIKES, 100, skill_lv, total_aspd, total_hit, packed_val4, duration);

if (has_katar_bonus) {
clif_skill_nodamage(src, *src, AS_SONICBLOW, sb_lv, started);
} else {
clif_skill_nodamage(src, *src, getSkillId(), skill_lv, started);
}
return;
}

SkillAdrenalineRush::castendNoDamageId(src, target, skill_lv, tick, flag);
}
};


class SkillCustomPhantomLeap : public SkillImpl {
public:
	SkillCustomPhantomLeap() : SkillImpl(GC_DARKILLUSION) {}
	void castendNoDamageId(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32& flag) const override {
		map_session_data* sd = BL_CAST(BL_PC, src);
		status_change* sc = status_get_sc(src);
		if (target == nullptr || sc == nullptr || (!sc->getSCE(SC_HIDING) && !sc->getSCE(SC_CLOAKING) && !sc->getSCE(SC_CLOAKINGEXCEED))) {
			if (sd != nullptr) clif_skill_fail(*sd, getSkillId());
			return;
		}
		int16 dir = map_calc_dir(src, target->x, target->y);
		int16 dx = (dir > 0 && dir < 4) ? 1 : (dir > 4 ? -1 : 0);
		int16 dy = (dir > 2 && dir < 6) ? 1 : ((dir == 7 || dir < 2) ? -1 : 0);
		if (unit_movepos(src, target->x + dx, target->y + dy, 1, 1)) {
			clif_blown(src);
			bool started = sc_start(src, src, SC_PHANTOMLEAP, 100, skill_lv, 10000);
			clif_skill_nodamage(src, *target, getSkillId(), skill_lv, started);
		} else if (sd != nullptr) {
			clif_skill_fail(*sd, getSkillId());
		}
	}
};

class SkillCustomVenomDust : public SkillImpl {
public:
	SkillCustomVenomDust() : SkillImpl(AS_VENOMDUST) {}
	void castendPos2(block_list* src, int32 x, int32 y, uint16 skill_lv, t_tick tick, int32& flag) const override {
		flag |= 1;
		skill_unitsetting(src, getSkillId(), skill_lv, x, y, 0);
	}
	void calculateSkillRatio(const Damage* wd, const block_list* src, const block_list* target, uint16 skill_lv, int32& base_skillratio, int32 mflag) const override {}
};

// [RO Sandbox] Binding Shot (AC_DOUBLE reskin for Rogue/Stalker; other jobs keep Double Strafe)
// Bow required (native). Each hit deals (100% + 9% x Lv) ATK (190% per hit at Lv 10).
// - No other enemy within 3x3 of the target: shoots the target twice.
// - Another enemy within 3x3 of the target: binds the two together, hitting each once and
//   stunning both for (0.5 + 0.1 x Lv) s (1.5 s at Lv 10). Bosses are not stunned.
// - The bind can trigger at most once every 8 s per Rogue; otherwise it shoots twice.
namespace {
	constexpr t_tick BINDING_SHOT_BIND_COOLDOWN = 8000;
	bool s_binding_shot_single_hit = false; // true while a bind hit resolves: one hit instead of two
	std::unordered_map<uint32, t_tick> s_binding_shot_ready; // char_id -> tick when the bind is ready again

	bool binding_shot_is_rogue(const block_list* src) {
		const map_session_data* sd = BL_CAST(BL_PC, src);

		return sd != nullptr && (sd->class_ & MAPID_SECONDMASK) == MAPID_ROGUE;
	}

	int32 binding_shot_find_partner(block_list* bl, va_list ap) {
		block_list* src = va_arg(ap, block_list*);
		block_list* target = va_arg(ap, block_list*);
		block_list** partner = va_arg(ap, block_list**);

		if (*partner != nullptr || bl == target || status_isdead(*bl))
			return 0;
		if (battle_check_target(src, bl, BCT_ENEMY) <= 0)
			return 0;
		*partner = bl;
		return 1;
	}

	void binding_shot_stun(block_list* src, block_list* bl, uint16 skill_lv) {
		if (status_isdead(*bl) || status_get_class_(bl) == CLASS_BOSS)
			return;
		status_change_start(src, bl, SC_STUN, 10000, skill_lv, 0, 0, 0, 500 + 100 * skill_lv, SCSTART_NOAVOID | SCSTART_NOTICKDEF);
	}
}

class SkillCustomBindingShot : public SkillDoubleStrafe {
public:
	void calculateSkillRatio(const Damage* wd, const block_list* src, const block_list* target, uint16 skill_lv, int32& base_skillratio, int32 mflag) const override {
		if (binding_shot_is_rogue(src)) {
			base_skillratio += 9 * skill_lv;
			return;
		}
		SkillDoubleStrafe::calculateSkillRatio(wd, src, target, skill_lv, base_skillratio, mflag);
	}

	void modifyDamageData(Damage& dmg, const block_list& src, const block_list& target, uint16 skill_lv) const override {
		if (s_binding_shot_single_hit)
			dmg.div_ = 1;
	}

	void castendDamageId(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32& flag) const override {
		map_session_data* sd = BL_CAST(BL_PC, src);

		if (sd == nullptr || !binding_shot_is_rogue(src)) {
			SkillDoubleStrafe::castendDamageId(src, target, skill_lv, tick, flag);
			return;
		}

		block_list* partner = nullptr;
		auto ready = s_binding_shot_ready.find(sd->status.char_id);

		if (ready == s_binding_shot_ready.end() || DIFF_TICK(tick, ready->second) >= 0)
			map_foreachinallrange(binding_shot_find_partner, target, 1, BL_CHAR, src, target, &partner);

		if (partner == nullptr) {
			skill_attack(BF_WEAPON, src, src, target, getSkillId(), skill_lv, tick, flag);
			return;
		}

		s_binding_shot_ready[sd->status.char_id] = tick + BINDING_SHOT_BIND_COOLDOWN;
		s_binding_shot_single_hit = true;
		bool target_hit = skill_attack(BF_WEAPON, src, src, target, getSkillId(), skill_lv, tick, flag) > 0;
		bool partner_hit = skill_attack(BF_WEAPON, src, src, partner, getSkillId(), skill_lv, tick, flag) > 0;
		s_binding_shot_single_hit = false;

		// Only arrows that land bind (a miss does not stun)
		if (target_hit)
			binding_shot_stun(src, target, skill_lv);
		if (partner_hit)
			binding_shot_stun(src, partner, skill_lv);
	}
};

// [RO Sandbox] Divest Strikes (RG_STRIPHELM reskin, replaces the four Divest skills)
// A (50% x Lv) ATK melee strike. If it lands, the level band applies divests (guaranteed,
// still blocked by Chemical Protection and unstrippable gear):
//   Lv 1-3: Helm | Lv 4-6: Helm, Weapon | Lv 7-8: Helm, Shield, Weapon | Lv 9-10: all four
// Each divest cuts a stat (monsters: Helm -40% INT, Weapon -25% ATK, Shield -15% DEF,
// Armor -40% VIT; players and bosses/MVPs half; players also lose the gear) and the Rogue
// gains the amount cut (SC_DIVESTSTEAL). Duration 60s + 15s x Lv for both.
// A new strike replaces the previously stolen stats.
class SkillCustomDivestStrikes : public WeaponSkillImpl {
public:
	SkillCustomDivestStrikes() : WeaponSkillImpl(RG_STRIPHELM) {}

	void calculateSkillRatio(const Damage* wd, const block_list* src, const block_list* target, uint16 skill_lv, int32& base_skillratio, int32 mflag) const override {
		base_skillratio += 50 * skill_lv - 100;
	}

	void castendDamageId(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32& flag) const override {
		if (skill_attack(BF_WEAPON, src, src, target, getSkillId(), skill_lv, tick, flag) <= 0)
			return; // Missed: nothing divested

		status_change* tsc = status_get_sc(target);
		status_data* tstatus = status_get_status_data(*target);

		if (tsc == nullptr || tstatus == nullptr || status_isdead(*target))
			return;

		struct s_divest { int32 min_lv; sc_type sc; sc_type protect; int32 full_rate; };
		static const s_divest divests[4] = {
			{ 1, SC_STRIPHELM,   SC_CP_HELM,   40 }, // INT
			{ 4, SC_STRIPWEAPON, SC_CP_WEAPON, 25 }, // ATK
			{ 7, SC_STRIPSHIELD, SC_CP_SHIELD, 15 }, // DEF
			{ 9, SC_STRIPARMOR,  SC_CP_ARMOR,  40 }, // VIT
		};
		bool half = target->type == BL_PC || status_get_class_(target) == CLASS_BOSS;
		t_tick duration = skill_get_time(getSkillId(), skill_lv);
		// Read the stats before any cut applies
		const int32 base[4] = { tstatus->int_, tstatus->batk + tstatus->rhw.atk, tstatus->def, tstatus->vit };
		int32 stolen[4] = {};
		bool any = false;

		for (int32 i = 0; i < 4; i++) {
			if (skill_lv < divests[i].min_lv || tsc->getSCE(divests[i].protect) != nullptr)
				continue;

			int32 rate = half ? divests[i].full_rate / 2 : divests[i].full_rate; // 20 / 12 / 7 / 20 when halved
			// Players need the rate passed in; monsters get it (halved for bosses) inside status_change_start
			if (!status_change_start(src, target, divests[i].sc, 10000, skill_lv, target->type == BL_PC ? rate : 0, 0, 0, duration, SCSTART_NOTICKDEF))
				continue; // e.g. nothing equipped in that slot

			stolen[i] = base[i] * rate / 100;
			any = true;
		}

		if (!any)
			return;

		status_change_end(src, SC_DIVESTSTEAL);
		sc_start4(src, src, SC_DIVESTSTEAL, 100, stolen[0], stolen[1], stolen[2], stolen[3], duration);

		if (map_session_data* sd = BL_CAST(BL_PC, src); sd != nullptr) {
			char msg[CHAT_SIZE_MAX];

			safesnprintf(msg, sizeof(msg), "Divest Strikes: stole +%d INT, +%d ATK, +%d DEF, +%d VIT for %ds.",
				stolen[0], stolen[1], stolen[2], stolen[3], (int32)(duration / 1000));
			clif_displaymessage(sd->fd, msg);
		}
	}
};

// [RO Sandbox] Domain Set (RG_FLAGGRAFFITI reskin; Piece + Intimidate merged), Lv 10
// Paints a Graffiti (7x7, only the center is drawn) lasting 60s + 30s x Lv. Effects live in
// skill.cpp (onplace/onleft, skill_domainset_shields), status.cpp (SC_DOMAINSET) and mob.cpp.
// One Domain per Rogue: casting again moves it.
class SkillCustomDomainSet : public SkillImpl {
public:
	SkillCustomDomainSet() : SkillImpl(RG_FLAGGRAFFITI) {}

	void castendPos2(block_list* src, int32 x, int32 y, uint16 skill_lv, t_tick tick, int32& flag) const override {
		if (unit_data* ud = unit_bl2ud(src); ud != nullptr) {
			std::shared_ptr<s_skill_unit_group> old;

			do {
				old = nullptr;
				for (const auto& group : ud->skillunits) {
					if (group->skill_id == RG_FLAGGRAFFITI) {
						old = group;
						break;
					}
				}
				if (old != nullptr)
					skill_delunitgroup(old);
			} while (old != nullptr);
		}

		skill_unitsetting(src, getSkillId(), skill_lv, x, y, 0);
		flag |= 1;
	}
};

std::unique_ptr<const SkillImpl> SkillFactoryCustom::create(const e_skill skill_id) const {
switch (skill_id) {
case AC_DOUBLE:
return std::make_unique<SkillCustomBindingShot>();
case RG_STRIPHELM:
return std::make_unique<SkillCustomDivestStrikes>();
case RG_FLAGGRAFFITI:
return std::make_unique<SkillCustomDomainSet>();
case BS_ADRENALINE:
return std::make_unique<SkillCustomAdrenalineRush>();
default:
break;
}

return nullptr;
}
