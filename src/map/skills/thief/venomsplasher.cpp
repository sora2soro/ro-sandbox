// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "venomsplasher.hpp"

#include <config/core.hpp>

#include "map/battle.hpp"
#include "map/clif.hpp"
#include "map/map.hpp"
#include "map/pc.hpp"
#include "map/skill.hpp"
#include "map/status.hpp"

SkillVenomSplasher::SkillVenomSplasher() : SkillImplRecursiveDamageSplash(AS_SPLASHER) {
}

void SkillVenomSplasher::calculateSkillRatio(const Damage *wd, const block_list *src, const block_list *target, uint16 skill_lv, int32 &base_skillratio, int32 mflag) const {
	// [RO Sandbox] Venom Splasher: dual physical + magic hit, 75% ATK & 75% MATK per level (up to 750% ATK + 750% MATK at Lv 10)
	base_skillratio = 75 * skill_lv;
}

void SkillVenomSplasher::castendDamageId(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32& flag) const {
	map_session_data* sd = BL_CAST(BL_PC, src);

	// On initial primary cast, require target to be afflicted with Poison or Deadly Poison
	if (!(flag & SD_ANIMATION) && !(flag & SD_LEVEL)) {
		status_change* tsc = (target != nullptr) ? status_get_sc(target) : nullptr;
		if (tsc == nullptr || (tsc->getSCE(SC_POISON) == nullptr && tsc->getSCE(SC_DPOISON) == nullptr)) {
			if (sd != nullptr) {
				clif_skill_fail(*sd, getSkillId());
			}
			return;
		}
	}

	// Physical 9x9 splash detonation
	SkillImplRecursiveDamageSplash::castendDamageId(src, target, skill_lv, tick, flag);

	// Simultaneous magic-conjured MATK hit on each target struck by the explosion
	if (target != nullptr && !status_isdead(*target)) {
		skill_attack(BF_MAGIC, src, src, target, getSkillId(), skill_lv, tick, flag | SD_ANIMATION | SD_LEVEL);
	}

	if (!(flag & 1)) {
		flag |= SKILL_NOCONSUME_REQ;
	}
}

int16 SkillVenomSplasher::getSearchSize(block_list* src, uint16 skill_lv) const {
	// 9x9 AoE radius (4 cells in each direction)
	return 4;
}

void SkillVenomSplasher::applyAdditionalEffects(block_list *src, block_list *target, uint16 skill_lv, t_tick tick, int32 attack_type, enum damage_lv dmg_lv) const {
	// Spread Deadly Poison on weapon hit
	if (attack_type & BF_WEAPON) {
		sc_start2(src, target, SC_DPOISON, 100, skill_lv, src->id, skill_get_time2(getSkillId(), skill_lv));
	}
}
