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

### Rogue client lua (manual, not in repo)
Edit in `custom.grf` (`data\luafiles514\lua files\skillinfoz\`), then repack.
- `skillinfolist.lub`: `SKID.AC_DOUBLE` SkillName -> `"Binding Shot"` (Hunters/Archers will also see this name); `SKID.RG_PLAGIARISM` SkillName -> `"Mimicry"`.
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
- Startup: no `[Error]` about Abra / skill_db.

## Quality-of-Life Additions
- **DoT Damage Channels (`src/map/status.cpp`):** Poison & Deadly Poison use `spdamage = true` (blue digits); Bleed uses `spdamage = false` (white digits).
- **Shops (`npc/pre-re/merchants/shops.txt`, `npc/merchants/shops.txt`):** All Gemstones (`715, 716, 717, 7300, 7710`) added to all Jewellers & Geffen Magic Shops; Venom Knife (`1771`) added to all Tool Dealers.
