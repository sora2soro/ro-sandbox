// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "throwvenomknife.hpp"

#include <config/core.hpp>

#include "map/battle.hpp"
#include "map/pc.hpp"
#include "map/skill.hpp"
#include "map/status.hpp"

SkillThrowVenomKnife::SkillThrowVenomKnife() : WeaponSkillImpl(AS_VENOMKNIFE) {
}

void SkillThrowVenomKnife::castendDamageId(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32& flag) const {
	// Strike 1: Physical Venom Knife attack
	WeaponSkillImpl::castendDamageId(src, target, skill_lv, tick, flag);

	// Ensure 1 Venom Knife is flagged for consumption by skill_castend_damage_id
	if (map_session_data* sd = BL_CAST(BL_PC, src); sd != nullptr && !(flag & 1)) {
		sd->state.arrow_atk = 1;
	}

	// Strike 2: Simultaneous magic-conjured MATK strike (SD_LEVEL prevents extra ammo/delay consumption)
	if (target != nullptr && !status_isdead(*target)) {
		skill_attack(BF_MAGIC, src, src, target, getSkillId(), skill_lv, tick, flag | SD_ANIMATION | SD_LEVEL);
	}
}

void SkillThrowVenomKnife::calculateSkillRatio(const Damage *wd, const block_list *src, const block_list *target, uint16 skill_lv, int32 &base_skillratio, int32 mflag) const {
	// [RO Sandbox] Twin Needle: 75% ATK per level on physical hit, 150% MATK per level on magic hit
	if (mflag & BF_MAGIC) {
		base_skillratio = 150 * skill_lv;
	} else {
		base_skillratio = 75 * skill_lv;
	}
}

void SkillThrowVenomKnife::applyAdditionalEffects(block_list *src, block_list *target, uint16 skill_lv, t_tick tick, int32 attack_type, enum damage_lv dmg_lv) const {
	// [RO Sandbox] 75% chance to inflict Deadly Poison (roll once on the primary weapon hit)
	if (attack_type & BF_WEAPON) {
		sc_start2(src, target, SC_DPOISON, 68, skill_lv, src->id, skill_get_time2(getSkillId(), skill_lv));
	}
}
