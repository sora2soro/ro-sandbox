# RO-Sandbox Project Handover

## Environment & Repository Paths
- **Server Repository (WSL):** `~/ro-sandbox` (rAthena Pre-Reward engine, `PACKETVER 20220406`)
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
4. **Max Weight Limit (`status_calc_pc_`):** Updated in `src/map/status.cpp` to `ÔÀÀÀ€¬€ ÔÀ€¨	…Í”MQH¤€¬)½ˆ5½‘¥™¥•É€¸(Ô¸€¨©A•Ğ%¹Ñ¥µ…ä••‘¥¹œMÑÉ•…¬€¡ÍÉŒ½µ…À½Á•Ğ¹¡ÁÁ€°ÍÉŒ½µ…À½Á•Ğ¹ÁÁ€¤è¨¨‘‘•™••‘}ÍÑÉ•…­€É…¹Ñ¥¹œÍÑÉ•…­xÉ€‰½¹ÕÌ¥¹Ñ¥µ…ä€¡…ÁÁ•…Ğ€ÄÀ¤¼¬ÄÀÀ¥¹Ñ¥µ…ä¤¸((´´´((ŒŒQ¡¥•˜€˜ÍÍ…ÍÍ¥¸±…ÍÌI•İ½É­Ì(Ä¸€¨©!¥‘¥¹œ€¡Q}!%%9€¤è¨¨½½±‘½İ¸É•‘Õ•Ñ¼€¨¨ØÍ•½¹‘Ì¨¨€¡½½±‘½İ¸è€ØÀÀÁ€¥¸‘ˆ½¥µÁ½ÉĞ½Í­¥±±}‘ˆ¹åµ±€¸(È¸€¨©%µÁÉ½Ù”Mİ¥™Ñ¹•ÍÌ€¡5}%9IIe€©Õµ•É•Í­¥¸¤è¨¨€¬Ä¸Ô”MA€˜€¬Ä¸Ô”5½Ù•µ•¹ĞMÁ••Á•È±•Ù•°™½ÈQ¡¥•˜µ±¥¹”±…ÍÍ•Ì€¡ÍÉŒ½µ…À½ÍÑ…ÑÕÌ¹ÁÁ€¤¸(Ì¸€¨©I…Á¥MÑÉ¥­•Ì€¡	M}I91%9€©Õµ•É•Í­¥¸°M}IMQI%-M€¤è¨¨ÑÑ…¬MÁ••‰½½ÍĞ€˜-…Ñ…È…ÕÑ¼µ…ÑÑ…¬ÍÑÕ¸Íå¹•Éä¸(Ğ¸€¨©A¡…¹Ñ½´1•…À€¡}I-%11UM%=9€°¥¹…Ñ¥Ù”¥¸ÑÉ•”¤è¨¨I•µ½Ù•™É½´ÍÍ…ÍÍ¥¸Í­¥±°ÑÉ•”ì…Ñ¥Ù”‰Õ™˜½‘”É•Ñ…¥¹•€ ¬Ì”Q,€˜€¬Ì”5½Ù•µ•¹ĞMÁ••½Á±È¤¸(Ô¸€¨©M½Õ°	É•…­•È€¡M}	I-I€¤è¨¨I•µ½Ù•™É½´ÍÍ…ÍÍ¥¸Í­¥±°ÑÉ•”¸6. **Sonic Blow (`AS_SONICBLOW`):** Passive +3% CRIT Rate (`+30`) and +6% CRIT DMG per level (`src/map/status.cpp`).
7. **Critical Acceleration (`AS_SONICACCEL`):** Passive (Max Lv 5, Req: Katar Mastery Lv 5). Crits grant uncapped stacks (+1 Base ATK, +1% CRIT DMG per stack) with independent durations of 4 / 5 / 7 / 8 / 10s.
8. **Twin Needle (`AS_VENOMKNIFE`):** Active (Max Lv 5, Req: Envenom Lv 5). Range 7, 2s CD, 0 delay, Poison element, consumes 1 Venom Knife. Deals `75% * Lv` ATK + `150% * Lv` MATK with 68% chance for Deadly Poison (`SC_DPOISON`, 6s).
9. **Toxicology (`GC_RESEARCHNEWPOISON`):** Passive (Max Lv 5). +2 INT/lv, +10% Poison trigger rate/lv, upgrades `SC_POISON` to `SC_DPOISON` (6s), bonus tick damage `0.10 * INT * ATK * (2 * UserLv / (UserLv + TargetLv))`.
10. **Poison React (`AS_POISONREACT`):** Passively doubles Enchant Poison ATK and boosts all damaging skills by +250% against Poison/Deadly Poison targets (`src/map/battle.cpp`).
11. **Venom Splasher (`AS_SPLASHER`):** Active (Max Lv 10, Req: Poison React Lv 5, Venom Dust Lv 5). Range 9, 3s CD, 0 cast time, 30 SP, no gemstones. Requires Poison/Deadly Poison target; instant 9x9 AoE dealing `75% * Lv` ATK + `75% * Lv` MATK and spreading Deadly Poison (6s).

## Quality-of-Life Additions
- **DoT Damage Channels (`src/map/status.cpp`):** Poison & Deadly Poison use `spdamage = true` (blue digits); Bleed uses `spdamage = false` (white digits).
- **Shops (`npc/pre-re/merchants/shops.txt`, `npc/merchants/shops.txt`):** All Gemstones (`715, 716, 717, 7300, 7710`) added to all Jewellers & Geffen Magic Shops; Venom Knife (`1771`) added to all Tool Dealers.
