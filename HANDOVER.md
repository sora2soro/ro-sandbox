# RO-Sandbox Project Handover

## Environment & Repository Paths
- **Server Repository (WSL):** `~/ro-sandbox` (rAthena Pre-Renewal engine, `PACKETVER 20220406`)
- **Client Folder (Windows):** `D:\ProgramFiles\Games\Ragnarok Online\fROggo-folder-main`
- **Client Skill Info Lua Path:** `System\LuaFiles514\Lua Files\SkillInfoz\` (`skilltreeview.lub`, `skillinfolist.lub`, `skilldescript.lub`)
- **Client GRF Archive:** `custom.grf` (`0=custom.grf` at top of `DATA.INI`; repack via **GRF Editor -> File -> Save As** after updating files inside `data\luafiles514\lua files\skillinfoz\`)
- **Build & Restart Commands:**
  `cd ~/ro-sandbox && make -j$(nproc) server && ./athena-start stop && ./athena-start start`

---

## Implemented Gameplay & System Mechanics
1. **Snatcher / Gank (`RG_SNATCHER`) :** Removed bow-only (`W_BOW`) restriction in `src/map/skill.cpp`; triggers on auto-attacks with any equipped weapon.
2. **Steal Coin (`RG_STEALCOIN`):** Configured with `Range: -1` in `db/import/skill_db.yml`.
3. **Item Stealing (`pc_steal_item`):** Removed `entry->steal_protected` in `src/map/pc.cpp` so all drops can be stolen.
4. **Max Weight Limit (`status_calc_pc_`):** Updated in `src/map/status.cpp` to `5000 + (50 * Base STR) + Job Modifier`.
5. **Pet Intimacy Feeding Streak (`src/map/pet.hpp`, `src/map/pet.cpp`):** Added `feed_streak` granting `streak^2` bonus intimacy (streak capped at 10, up to +100 intimacy).

---

## Thief & Assassin Class Reworks
1. **Hiding (`TF_HIDING`):** Cooldown reduced to **6 seconds** (`Cooldown: 6000` in `db/import/skill_db.yml`).
2. **Improve Swiftness (`MC_INCCARRY` reskin):** +1.5% ASPD & +1.5% Movement Speed per level for Thief-line classes (`src/map/status.cpp`).
3. **Rapid Strikes (`BS_ADRENALINE` reskin, `SC_RSTRIKES`):** Attack Speed boost & Katar auto-attack stun synergy.
4. **Phantom Leap (`GC_DARKILLUSION`, inactive in tree):** Removed from Assassin skill tree; active buff code retained (+3% ATK & +3% Movement Speed per level).
5. **Soul Breaker (`ASC_BREAKER`):** Removed from Assassin skill tree.
6. **Sonic Blow (`AS_SONICBLOW`):** Passive +3% CRIT Rate (`+30`) and +6% CRIT DMG per level (`src/map/status.cpp`).
7. **Critical Acceleration (`AS_SONICACCEL`):** Passive (Max Lv 5, Req: Katar Mastery Lv 5). Crits grant uncapped stacks (+1 Base ATK, +1% CRIT DMG per stack) with independent durations of 4 / 5 / 7 / 8 / 10s.
8. **Twin Needle (`AS_VENOMKNIFE`):** Active (Max Lv 5, Req: Envenom Lv 5). Range 7, 2s CD, 0 delay, Poison element, consumes 1 Venom Knife. Deals `75% * Lv` ATK + `150% * Lv` MATK with 68% chance for Deadly Poison (`SC_DPOISON`, 6s).
9. **Toxicology (`GC_RESEARCHNEWPOISON`):** Passive (Max Lv 5). +2 INT/lv, +10% Poison trigger rate/lv, upgrades `SC_POISON` to `SC_DPOISON` (6s), bonus tick damage `0.10 * INT * ATK * (2 * UserLv / (UserLv + TargetLv))`.
10. **Poison React (`AS_POISONREACT`):** Passively doubles Enchant Poison ATK and boosts all damaging skills by +250% against Poison/Deadly Poison targets (`src/map/battle.cpp`).
11. **Venom Splasher (`AS_SPLASHER`):** Active (Max Lv 10, Req: Poison React Lv 5, Venom Dust Lv 5). Range 9, 3s CD, 0 cast time, 30 SP, no gemstones. Requires Poison/Deadly Poison target; instant 9x9 AoE dealing `75% * Lv` ATK + `75% * Lv` MATK and spreading Deadly Poison (6s).

## Rogue Class Rework (Phase 6 Part 2, branch `feat/rogue-skills`)
Design source: `RO_Skill_Trees` sheet, Rogue tab. Rogue/Stalker/Baby Rogue are matched with `(sd->class_ & MAPID_SECONDMASK) == MAPID_ROGUE`.
1. **Back Stab (`RG_BACKSTAP`):** Now a **passive** (`TargetType: Passive` in `db/import/skill_db.yml`; removed from `db/abra_db.yml`). Physical attacks and skills from behind the target deal **+3% damage per level** (+30% at Lv 10) and **cannot miss** (bypass FLEE and Lucky Dodge). "Behind" = the target faces away from the Rogue (`battle_is_behind_target` in `src/map/battle.cpp`). Item bonuses tied to Back Stab now work through the passive: `bSkillAtk,"RG_BACKSTAP"` adds to the from-behind damage bonus, and `bAddEffOnSkill` / `bAutoSpellOnSkill` on `RG_BACKSTAP` trigger on any physical hit from behind (`skill_additional_effect` in `src/map/skill.cpp`). Affected: Dagger of Hunter (+20%, 10% Bash Lv 10 autocast), Krieg (+15%, 10% Bleed), Stainer/Wander Man/Shinobi/Wild Rose/Whikebain combo (+10%). Item scripts are unchanged.
2. **Binding Shot (`AC_DOUBLE` reskin, Rogue only):** `SkillCustomBindingShot` in `src/map/skills/custom/skill_factory_custom.cpp`; other jobs keep Double Strafe. Bow required. `(100% + 9% x Lv)` ATK per hit (190% at Lv 10). No other enemy within 3x3 of the target: 2 hits on the target. Another enemy within 3x3: 1 hit on each and a guaranteed Stun of `(0.5 + 0.1 x Lv)` s on each arrow that lands (bosses immune). Bind triggers at most once per 8 s per Rogue (in-memory, resets on server restart).
3. **Haggle (`RG_COMPULSION`):** No longer discounts the shown NPC price. After every NPC zeny purchase the Rogue rolls `min(LUK/10, 6 x Lv)%` .. `(6 x Lv)%` (total LUK) and gets that share **refunded**; after every NPC sale the same roll is paid as a **sell bonus**. Result shown in the chat box (`pc_haggle_payout` in `src/map/pc.cpp`, called from `npc_buylist` / `npc_selllist`).
4. **Mimicry (`RG_PLAGIARISM`):** The copy is learned at **Mimicry's level** (capped at the skill's max level), not the level it was hit with. Skills that cost spirit spheres or coins (any `SpiritSphereCost`) cannot be copied (`skill_isCopyable` / `skill_do_copy` in `src/map/skill.cpp`). Prerequisite stays Intimidate 5 (native). Elite skills aren't tagged in the engine yet, so they are not blocked yet.
5. **Divest Strikes (`RG_STRIPHELM` reskin, Lv 10):** Replaces the four Divests (`RG_STRIPSHIELD` / `RG_STRIPARMOR` / `RG_STRIPWEAPON` removed from the Rogue tree). Melee strike for `50% x Lv` ATK; if it lands, divests are guaranteed by level band: Lv 1-3 Helm; 4-6 Helm + Weapon; 7-8 Helm + Shield + Weapon; 9-10 all four. Each divest cuts a stat (monsters: Helm -40% INT, Weapon -25% ATK, Shield -15% DEF, Armor -40% VIT; players and bosses/MVPs half: 20/12/7/20%; players also lose the gear) and the Rogue gains the exact amount cut (`SC_DIVESTSTEAL`, chat message shows it). Both last `60s + 15s x Lv` (75-210 s). A new strike replaces the previous steal. Chemical Protection and unstrippable gear still block; a player with nothing in a slot loses nothing there. SP 12 + 2/lv (12-30). `SkillCustomDivestStrikes` in `skill_factory_custom.cpp`; Divest stat cuts now also apply to players (`status.cpp`, `battle.cpp`; native player strips pass 0 so they still only remove gear); `BossResist` lifted for the four strip statuses (`db/import/status.yml`), bosses take half (`status_change_start`).
   - Tree: Slyness now requires Steal Coin 2. Full Divestment (`ST_FULLSTRIP`) is removed from the Stalker tree; Divest Strikes replaces it. Sheet updated (Hate Raid and Corrosive Shower now list Stealcoin 2).
   - `db/import/skill_tree.yml` and the generated block of `db/import/skill_db.yml` are hand-edited (they already were). Re-running `tools/sandbox/skills2yaml.py` would drop hand edits that aren't in the sheet (Back Stab passive, Twin Needle, Sonic Blow, Divest Strikes details); fold them into the generator before using it again.
6. **Domain Set (`RG_FLAGGRAFFITI` reskin, Lv 10):** Merges Piece and Intimidate (`RG_INTIMIDATE` removed from the tree). Ground skill, range 9, SP 22-40. Paints a Graffiti (text: "<name>'s Domain"; `RangedSingleUnit` so only the center is drawn) covering 7x7 for `60s + 30s x Lv` (90-360 s); one per Rogue, recasting moves it. Standing inside gives `SC_DOMAINSET` (icon: ground-magic):
   - Rogue + party members: +10%/lv HP and SP regen (doubled while sitting; `status_calc_regen_rate`, refreshed on sit/stand in `skill_sit`), +2 DEX and LUK per level.
   - While the Rogue and at least one other party member are inside, non-boss monsters lose aggro on the party members inside (`skill_domainset_shields`, hooked into the mob AI next to Slyness; MVPs/bosses ignore it).
   - Enemy players inside: -2%/lv ATK and DEF.
   - Prereqs: Back Stab 4 + Sightless Mind 5 (Intimidate's). Mimicry now requires Domain Set 5.
   - **Free unlocks:** learning Domain Set grants Remover and Scribble (`ADDSKILL_PERMANENT_GRANTED` in `pc_skillup`: no points, not refunded on reset); their prereq is Domain Set 1. Remover still erases Graffiti, including Domains. A Domain no longer stops Scribble from being cast.
   - **Preserve (`ST_PRESERVE`, the sheet's Skill Lock):** granted free (`ADDSKILL_PERMANENT_GRANTED`) when Mimicry reaches Lv 10, in `pc_skillup`; `pc_calc_skilltree` also grants it on login to characters already at Mimicry 10. Native behavior kept: 30 SP, 10 minutes during which Mimicry can't overwrite the copied skill. Added to the Rogue tree (prereq Mimicry 10, Lv 1). It's a Stalker (rebirth) skill used by a non-rebirth Rogue: check it can be cast.
   - Note: the existing Thief auto-unlocks (Detoxify, Pick Stone) use `ADDSKILL_PERMANENT`, so a skill reset refunds points for them that were never paid.
7. **Martial Prowess (`RA_RANGERMAIN` reskin, Rogue line, Lv 1, requires Double Attack 10 + Improve Swiftness 10):** Rogue-tab passive that must be learned. While wielding a bow or a one-handed weapon (dagger, 1H sword, 1H axe, mace, rod, book, knuckle): +10% ASPD (`aspd_rate -= 100`, next to Improve Swiftness), and Double Attack (`TF_DOUBLE`, the Thief skill, 5%/lv) works with that weapon, not just daggers. Ranger Main's own race bonuses are switched off for Rogues. `pc_martial_prowess` in `pc.cpp`, used in `status.cpp` (ASPD) and `battle.cpp` (Double Attack). Sword Mastery (`SM_SWORD`) is back to normal for every job (an earlier version reused it, which made Martial Prowess free for anyone who learned Sword Mastery as a Novice). First third-job skill used as a passive donor here: check it isn't greyed out in the tree.
8. **Slyness (`RG_GANGSTER`):** keeps its native group effect and now also (1) works solo: a sitting Rogue with Slyness isn't attacked by non-boss monsters (`skill_sit` / `skill_sit_out` in `skill.cpp`, using the existing `gangsterparadise` mob-AI check); (2) Stalk (hidden movement) runs at full walking speed (`status.cpp` move-slow value); (3) while hidden, non-boss detector monsters (insects, demons, etc.) can't see the Rogue (`status_check_visibility`). Bosses and MVPs are unaffected.

### Items and equipment affected by the Rogue rework (scanned 2026-12-01)
- **Changed:** Rogue card set (Stainer + Wander Man + Shinobi + Wild Rose + Whikebain): the dead 5% Strip Armor Lv 5 autocast now autocasts **Divest Strikes at the learned level** (`db/import/item_combos.yml` override; the rest of the combo is unchanged).
- **Still work, behave differently:** Wanderer Card (2% autocast Intimidate/teleport, though Intimidate left the tree); Metaling Card / Wickebine Tres Card (5% autocast Strip Weapon / Strip Armor Lv 1) and Drill Katar (15% autocast Full Divestment Lv 1) now also hit bosses at half effect; Ahura Mazdah (GM) still grants Full Divestment Lv 5; **Gangster Scarf** gives Rogues the new Slyness for free; Wool Mask grants Scribble (harmless).
- **Boost Binding Shot for Rogues** (they target `AC_DOUBLE`): Double Bound (autocast), Nepenthes Bow (Charge Arrow on use), Bow of Evil +25%, Falken Blitz +10%, Dragon Tail Card +5%, Glorious Hunter Bow (refine bonus).
- **Back Stab items** (Dagger of Hunter, Krieg, card set +10%) apply to hits from behind (see Back Stab).
- **Double Attack grants** (Nagan, Refined Nagan, Snake Head Hat, Baby Dragon Hat, Thief Manual, Chick Hat, Sidewinder Card): with Martial Prowess, that Double Attack also works with bows and 1H weapons; item levels don't satisfy Martial Prowess's Double Attack 10 prerequisite.
- **Client tooltips** (item description lua) still use the old skill names; not updated.

### Rogue client lua (manual, not in repo)
Edit in `custom.grf` (`data\luafiles514\lua files\skillinfoz\`), then repack.
**Load order gotcha (found 2026-11-27):** the client also has a loose `data\luafiles514\lua files\skillinfoz\` folder, and it reads that folder **before** `custom.grf`. Update the loose copies too (or remove them), then fully restart FroggoClient.
**Scripted:** `tools/sandbox/client_lua_rogue.py` applies every edit below (plus Slyness/Remover/Scribble requirement text) to extracted copies of the three `.lub` files; see its header for the extract/run steps. Put the outputs back with GRF Editor (client closed).
- `skillinfolist.lub`: `SKID.AC_DOUBLE` SkillName -> `"Binding Shot"` (Hunters/Archers will also see this name); `SKID.RG_PLAGIARISM` SkillName -> `"Mimicry"`; `SKID.RG_STRIPHELM` SkillName -> `"Divest Strikes"`, MaxLv -> 10, `_NeedSkillList` -> Steal Coin 2; `SKID.RG_GANGSTER` `_NeedSkillList` -> `{ SKID.RG_STEALCOIN, 2 }`.
- `skillinfolist.lub`: `SKID.RA_RANGERMAIN` SkillName -> `"Martial Prowess"`, MaxLv -> 1, `_NeedSkillList` -> `{ SKID.TF_DOUBLE, 10 }, { SKID.MC_INCCARRY, 10 }`. `skilltreeview.lub`: add `[15] = SKID.RA_RANGERMAIN` to the Rogue block. (`SM_SWORD` keeps its original name and text.)
- `skilltreeview.lub` (Rogue `JT_` block): remove `RG_STRIPSHIELD`, `RG_STRIPARMOR`, `RG_STRIPWEAPON`, `RG_INTIMIDATE`. Stalker block: remove `ST_FULLSTRIP`.
- `skillinfolist.lub`: `SKID.RG_FLAGGRAFFITI` SkillName -> `"Domain Set"`, MaxLv -> 10, `_NeedSkillList` -> `{ SKID.RG_BACKSTAP, 4 }, { SKID.RG_RAID, 5 }`; `SKID.RG_CLEANER` and `SKID.RG_GRAFFITI` `_NeedSkillList` -> `{ SKID.RG_FLAGGRAFFITI, 1 }`; `SKID.RG_PLAGIARISM` `_NeedSkillList` -> `{ SKID.RG_FLAGGRAFFITI, 5 }`.
- `skilldescript.lub` blocks:
```lua
[SKID.RG_BACKSTAP] = {
	"Back Stab",
	"Max Level: 10",
	"Skill Form: ^6666CCPassive^000000",
	"Description: ^777777Attacks and skills used from behind the target deal more damage and cannot miss.^000000",
	"[Lv 1]: +3% damage",
	"[Lv 2]: +6% damage",
	"[Lv 3]: +9% damage",
	"[Lv 4]: +12% damage",
	"[Lv 5]: +15% damage",
	"[Lv 6]: +18% damage",
	"[Lv 7]: +21% damage",
	"[Lv 8]: +24% damage",
	"[Lv 9]: +27% damage",
	"[Lv 10]: +30% damage",
},
[SKID.AC_DOUBLE] = {
	"Binding Shot",
	"Max Level: 10",
	"Skill Form: ^3F0099Active^000000",
	"Description: ^777777Requires a bow. Shoots the target twice. If another enemy stands within 3x3 of the target, the arrow binds them: hits both once and stuns both (not bosses). The bind can trigger once every 8 seconds.^000000",
	"[Lv 1]: 109% ATK per hit, Stun 0.6s",
	"[Lv 2]: 118% ATK per hit, Stun 0.7s",
	"[Lv 3]: 127% ATK per hit, Stun 0.8s",
	"[Lv 4]: 136% ATK per hit, Stun 0.9s",
	"[Lv 5]: 145% ATK per hit, Stun 1.0s",
	"[Lv 6]: 154% ATK per hit, Stun 1.1s",
	"[Lv 7]: 163% ATK per hit, Stun 1.2s",
	"[Lv 8]: 172% ATK per hit, Stun 1.3s",
	"[Lv 9]: 181% ATK per hit, Stun 1.4s",
	"[Lv 10]: 190% ATK per hit, Stun 1.5s",
},
[SKID.RG_COMPULSION] = {
	"Haggle",
	"Max Level: 5",
	"Skill Form: ^6666CCPassive^000000",
	"Description: ^777777A hidden gamble on LUK. After each NPC purchase, part of the price is refunded; after each NPC sale, you are paid extra. The roll is between LUK / 10 % and the maximum below.^000000",
	"[Lv 1]: up to 6%",
	"[Lv 2]: up to 12%",
	"[Lv 3]: up to 18%",
	"[Lv 4]: up to 24%",
	"[Lv 5]: up to 30%",
},
[SKID.RG_STRIPHELM] = {
	"Divest Strikes",
	"Max Level: 10",
	"Skill Form: ^3F0099Active^000000",
	"Description: ^777777A powerful strike that divests the target's equipment on hit. Stats the divest cuts (Helm: INT, Weapon: ATK, Shield: DEF, Armor: VIT) are gained by you. Players and MVPs are affected by half.^000000",
	"[Lv 1]: 50% ATK, Helm, 75s",
	"[Lv 2]: 100% ATK, Helm, 90s",
	"[Lv 3]: 150% ATK, Helm, 105s",
	"[Lv 4]: 200% ATK, Helm, Weapon, 120s",
	"[Lv 5]: 250% ATK, Helm, Weapon, 135s",
	"[Lv 6]: 300% ATK, Helm, Weapon, 150s",
	"[Lv 7]: 350% ATK, Helm, Shield, Weapon, 165s",
	"[Lv 8]: 400% ATK, Helm, Shield, Weapon, 180s",
	"[Lv 9]: 450% ATK, Helm, Armor, Shield, Weapon, 195s",
	"[Lv 10]: 500% ATK, Helm, Armor, Shield, Weapon, 210s",
},
[SKID.RG_FLAGGRAFFITI] = {
	"Domain Set",
	"Max Level: 10",
	"Skill Form: ^3F0099Active^000000",
	"Description: ^777777Paints a Graffiti that claims a 7x7 Domain. You and party members inside recover HP and SP faster (doubled while sitting) and gain DEX and LUK. With a party member inside, monsters lose interest in you (not MVPs). Enemy players inside lose ATK and DEF. Unlocks Remover and Scribble.^000000",
	"[Lv 1]: +10% recovery, +2 DEX/LUK, enemies -2% ATK/DEF, 90s",
	"[Lv 2]: +20% recovery, +4 DEX/LUK, enemies -4% ATK/DEF, 120s",
	"[Lv 3]: +30% recovery, +6 DEX/LUK, enemies -6% ATK/DEF, 150s",
	"[Lv 4]: +40% recovery, +8 DEX/LUK, enemies -8% ATK/DEF, 180s",
	"[Lv 5]: +50% recovery, +10 DEX/LUK, enemies -10% ATK/DEF, 210s",
	"[Lv 6]: +60% recovery, +12 DEX/LUK, enemies -12% ATK/DEF, 240s",
	"[Lv 7]: +70% recovery, +14 DEX/LUK, enemies -14% ATK/DEF, 270s",
	"[Lv 8]: +80% recovery, +16 DEX/LUK, enemies -16% ATK/DEF, 300s",
	"[Lv 9]: +90% recovery, +18 DEX/LUK, enemies -18% ATK/DEF, 330s",
	"[Lv 10]: +100% recovery, +20 DEX/LUK, enemies -20% ATK/DEF, 360s",
},
[SKID.RA_RANGERMAIN] = {
	"Martial Prowess",
	"Max Level: 1",
	"Skill Form: ^6666CCPassive^000000",
	"Description: ^777777While wielding a Bow or a one-handed weapon: ASPD +10%, and Double Attack works with that weapon at your Double Attack level.^000000",
	"[Lv 1]: ASPD +10%, Double Attack with bows and one-handed weapons",
},
[SKID.RG_PLAGIARISM] = {
	"Mimicry",
	"Max Level: 10",
	"Skill Form: ^6666CCPassive^000000",
	"Description: ^777777Copies the most recent skill that damaged you, learned at Mimicry's level (up to the skill's max). Skills that use spirit spheres or coins cannot be copied.^000000",
	"[Lv N]: copied skill usable up to Lv N",
},
```

### Rogue test checklist (grant-free char; `@allskill` blocks re-leveling)
- Back Stab: tree shows it as passive (no cast). Hit a mob that is chasing someone else (facing away) -> damage up ~3%/lv, no misses vs a high-FLEE mob.
- Back Stab items: with Krieg, hits from behind sometimes Bleed; with Dagger of Hunter, hits from behind sometimes autocast Bash Lv 10. Neither happens from the front.
- Binding Shot: lone mob -> 2 hits. Two mobs adjacent -> 1 hit each + stun icon; cast again within 8 s -> 2 hits on the target only. Boss -> no stun.
- Haggle: shop prices look normal; after buying, chat shows "Haggle: X% refunded"; after selling, "Haggle: sold for X% more".
- Mimicry: get hit by a Lv 1 skill -> copy appears at your Mimicry level. A spirit-sphere skill (e.g. Finger Offensive) does not copy.
- Divest Strikes: tree shows one Divest skill up to Lv 10 (others gone); Slyness learnable with Steal Coin 2. Lv 3 on a mob -> only Helm icon + "stole +X INT". Lv 10 -> four divest icons, chat shows all four stats; check your INT/ATK/DEF/VIT in the stat window went up, and back down after the duration. On an MVP the cut is half. On a player: gear comes off and they lose half the % stats.
- Domain Set: learning Lv 1 also gives Remover and Scribble (no points spent). Cast it: one graffiti appears; stand in the 7x7 -> ground-magic icon, DEX/LUK up, faster regen (more when sitting). Alone, mobs still attack; with a party member also inside, normal mobs drop aggro, MVPs don't. Recast -> the old Domain disappears. Remover erases it. Scribble still works with a Domain on the map. Enemy player inside (PvP map) -> ATK/DEF down.
- Martial Prowess: on a Rogue that has NOT learned it, bow and 1H sword ASPD are unchanged. Learn it (1 point; needs Double Attack 10 + Improve Swiftness 10) -> +10% ASPD with a bow or 1H weapon, none with a two-handed weapon; with Double Attack learned, bows and 1H swords double-hit. A Swordsman/Novice Sword Mastery still adds ATK. If the skill is greyed out in the tree, the third-job donor is blocked by the client.
- Preserve: raise Mimicry to 10 -> Preserve appears in the Rogue tab already at Lv 1 (no point spent). A character already at Mimicry 10 gets it on next login. Cast it, get hit by a different skill -> the copied skill doesn't change for 10 minutes.
- Slyness: sit alone near aggressive normal monsters -> not attacked (a boss still attacks). Hide + Stalk -> walk at normal speed. Hide near a detector monster (e.g. an insect or demon) -> it doesn't find you; a boss does.
- Startup: no `[Error]` about Abra / skill_db.

## Quality-of-Life Additions
- **DoT Damage Channels (`src/map/status.cpp`):** Poison & Deadly Poison use `spdamage = true` (blue digits); Bleed uses `spdamage = false` (white digits).
- **Shops (`npc/pre-re/merchants/shops.txt`, `npc/merchants/shops.txt`):** All Gemstones (`715, 716, 717, 7300, 7710`) added to all Jewellers & Geffen Magic Shops; Venom Knife (`1771`) added to all Tool Dealers.
