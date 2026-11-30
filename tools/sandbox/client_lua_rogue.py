#!/usr/bin/env python3
"""
[RO Sandbox] Phase 6 Rogue: apply the Rogue rework's client lua edits.

Client lua lives in the client's custom.grf, not in this repo, so this script makes the
edits reproducible. Extract the files first, run this, then put the edited files back into
custom.grf with GRF Editor (client closed):

    python3 tools/sandbox/grf.py "<client>/custom.grf" extract skillinfoz <work>/original
    python3 tools/sandbox/client_lua_rogue.py \\
        "<work>/original/data/luafiles514/lua files/skillinfoz" \\
        "<work>/data/luafiles514/lua files/skillinfoz"

Run it on the ORIGINAL files only (it rewrites whole skill blocks).
"""
import os, re, sys

if len(sys.argv) != 3:
    raise SystemExit(__doc__)
SRC, DST = sys.argv[1], sys.argv[2]
os.makedirs(DST, exist_ok=True)
log = []

def load(name):
    raw = open(os.path.join(SRC, name), "rb").read().decode("latin-1")
    nl = "\r\n" if "\r\n" in raw else "\n"
    return raw.split(nl), nl

def save(name, lines, nl):
    open(os.path.join(DST, name), "wb").write(nl.join(lines).encode("latin-1"))

def find_block(lines, skid):
    key = "[SKID.%s] = {" % skid
    for i, l in enumerate(lines):
        if l.strip().startswith(key):
            for j in range(i + 1, len(lines)):
                if re.fullmatch(r"\t},?", lines[j]):
                    return i, j
    raise SystemExit("block not found: " + skid)

def replace_block(lines, skid, body):
    i, j = find_block(lines, skid)
    comma = "," if lines[j].endswith(",") else ""
    lines[i:j + 1] = ["\t[SKID.%s] = {" % skid] + ["\t\t" + b for b in body[:-1]] + ["\t\t" + body[-1]] + ["\t}" + comma]
    log.append("replaced " + skid)

def q(s):
    return '"' + s + '"'

def lst(vals):
    return "{ " + ", ".join(str(v) for v in vals) + " }"

# ---------------- skillinfolist.lub ----------------
L, nl = load("skillinfolist.lub")

def info(skid, name, maxlv, sp, sep, rng, needs=None, needs_raw=None):
    body = [q(skid) + ",", "SkillName = %s," % q(name), "MaxLv = %d," % maxlv,
            "SpAmount = %s," % lst(sp), "bSeperateLv = %s," % ("true" if sep else "false"),
            "AttackRange = %s" % lst(rng)]
    if needs_raw:
        body[-1] += ","
        body += needs_raw
    elif needs:
        body[-1] += ","
        body += ["_NeedSkillList = {"] + ["\t{ SKID.%s, %d }%s" % (s, l, "," if k < len(needs) - 1 else "") for k, (s, l) in enumerate(needs)] + ["}"]
    replace_block(L, skid, body)

info("AC_DOUBLE", "Binding Shot", 10, [12] * 10, False, [9] * 10,
     needs_raw=["NeedSkillList = { [JOBID.JT_ROGUE] = {", "\t\t{ SKID.AC_VULTURE, 10 }", "\t}", "}"])
info("RG_BACKSTAP", "Back Stab", 10, [0] * 10, False, [1] * 10, [("RG_STEALCOIN", 4)])
info("RG_COMPULSION", "Haggle", 5, [0] * 5, False, [1] * 5, [("RG_GANGSTER", 1)])
info("RG_PLAGIARISM", "Mimicry", 10, [0] * 10, False, [1] * 10, [("RG_FLAGGRAFFITI", 5)])
info("RG_STRIPHELM", "Divest Strikes", 10, [10 + 2 * l for l in range(1, 11)], True, [1] * 10, [("RG_STEALCOIN", 2)])
info("RG_FLAGGRAFFITI", "Domain Set", 10, [20 + 2 * l for l in range(1, 11)], True, [9] * 10, [("RG_BACKSTAP", 4), ("RG_RAID", 5)])
info("RG_GANGSTER", "Slyness", 1, [0], False, [1], [("RG_STEALCOIN", 2)])
info("RG_CLEANER", "Remover", 1, [5], False, [1], [("RG_FLAGGRAFFITI", 1)])
info("RG_GRAFFITI", "Scribble", 1, [15], False, [1], [("RG_FLAGGRAFFITI", 1)])
info("RA_RANGERMAIN", "Martial Prowess", 1, [0], False, [1], [("TF_DOUBLE", 10), ("MC_INCCARRY", 10)])
save("skillinfolist.lub", L, nl)

# ---------------- skilldescript.lub ----------------
D, nl = load("skilldescript.lub")

def desc(skid, lines_):
    body = [q(x) + "," for x in lines_[:-1]] + [q(lines_[-1])]
    replace_block(D, skid, body)

C = "^777777"; E = "^000000"
desc("RG_BACKSTAP", ["Back Stab", "Max Level: 10", "^CC3399Requirement: Steal Coin 4^000000",
    "Skill Form: ^6666CCPassive^000000",
    "Description: " + C + "Attacks and skills used from behind",
    "the target deal more damage and cannot miss",
    "(ignores ^CC6600Flee^777777 and Lucky Dodge). Items that",
    "boost ^0000FFBack Stab^777777 also apply to hits from behind." + E]
    + ["[Lv %d]: %sDamage +%d%% from behind%s" % (l, C, 3 * l, E) for l in range(1, 11)])

desc("AC_DOUBLE", ["Binding Shot", "Max Level: 10", "^CC3399Requirement: Vulture's Eye 10^000000",
    "Skill Form: ^3F0099Active^000000", "Type: ^FF0000Physical Ranged^000000", "Target: ^6666CC1 Character^000000",
    "Description: " + C + "Requires a ^990099Bow^777777. Shoots the target twice.",
    "If another enemy stands within 3x3 of the",
    "target, the arrow binds them: hits each once",
    "and ^0000FFStuns^777777 both (not Bosses). The bind",
    "triggers at most once every 8 seconds.",
    "Other jobs: Double Strafe (2 hits)." + E]
    + ["[Lv %d]: %sATK %d%% per hit, Stun %.1fs%s" % (l, C, 100 + 9 * l, 0.5 + 0.1 * l, E) for l in range(1, 11)])

desc("RG_COMPULSION", ["Haggle", "Max Level: 5", "^CC3399Requirement: Slyness 1^000000",
    "Skill Form: ^6666CCPassive^000000",
    "Description: " + C + "A hidden gamble on ^CC6600LUK^777777. Shop prices",
    "don't change, but after each NPC purchase part",
    "of the price is refunded, and after each NPC",
    "sale you are paid extra. The roll is between",
    "LUK / 10 % and the maximum below." + E]
    + ["[Lv %d]: %sUp to %d%%%s" % (l, C, 6 * l, E) for l in range(1, 6)])

desc("RG_PLAGIARISM", ["Mimicry", "Max Level: 10", "^CC3399Requirement: Domain Set 5^000000",
    "Skill Form: ^6666CCPassive^000000",
    "Description: " + C + "Copies the last skill that damaged",
    "you (character skills only). The copy is",
    "learned at Mimicry's level, up to the skill's",
    "max level. Skills that cost spirit spheres",
    "or coins cannot be copied." + E]
    + ["[Lv %d]: %sCopy at Lv %d%s" % (l, C, l, E) for l in range(1, 11)])

def band(l):
    return "Helm" if l < 4 else "Helm, Weapon" if l < 7 else "Helm, Shield, Weapon" if l < 9 else "Helm, Armor, Shield, Weapon"
desc("RG_STRIPHELM", ["Divest Strikes", "Max Level: 10", "^CC3399Requirement: Steal Coin 2^000000",
    "Skill Form: ^3F0099Active^000000", "Type: ^FF0000Physical Melee^000000", "Target: ^6666CC1 Character^000000",
    "Description: " + C + "A powerful strike that always divests",
    "the target's gear on hit. You gain the stats",
    "each divest cuts: ^990099Helm^777777 -40% ^CC6600INT^777777, ^990099Weapon^777777",
    "-25% ^CC6600ATK^777777, ^990099Shield^777777 -15% ^CC6600DEF^777777, ^990099Armor^777777",
    "-40% ^CC6600VIT^777777. Players and MVPs take half;",
    "players also lose the gear." + E]
    + ["[Lv %d]: %sATK %d%%, %s, %ds%s" % (l, C, 50 * l, band(l), 60 + 15 * l, E) for l in range(1, 11)])

desc("RG_FLAGGRAFFITI", ["Domain Set", "Max Level: 10", "^CC3399Requirement: Back Stab 4, Sightless Mind 5^000000",
    "Skill Form: ^3F0099Active^000000", "Target: ^6666CCGround (7x7)^000000",
    "Description: " + C + "Paints a Graffiti that claims a 7x7",
    "Domain. You and party members inside recover",
    "^CC6600HP^777777 and ^CC6600SP^777777 faster (doubled while sitting)",
    "and gain ^CC6600DEX^777777 and ^CC6600LUK^777777. With a party member",
    "inside, monsters lose interest in you (not",
    "MVPs). Enemy players inside lose ^CC6600ATK^777777 and",
    "^CC6600DEF^777777. Unlocks Remover and Scribble." + E]
    + ["[Lv %d]: %sRecovery +%d%%, DEX/LUK +%d, Enemy ATK/DEF -%d%%, %ds%s" % (l, C, 10 * l, 2 * l, 2 * l, 60 + 30 * l, E) for l in range(1, 11)])

desc("RA_RANGERMAIN", ["Martial Prowess", "Max Level: 1",
    "^CC3399Requirement: Double Attack 10, Improve Swiftness 10^000000",
    "Skill Form: ^6666CCPassive^000000",
    "Description: " + C + "While wielding a ^990099Bow^777777 or a one-handed",
    "weapon (^990099Dagger^777777, ^990099Sword^777777, ^990099Axe^777777, ^990099Mace^777777, ^990099Rod^777777,",
    "^990099Book^777777, ^990099Knuckle^777777): ^CC6600ASPD^777777 +10%, and ^0000FFDouble Attack^777777",
    "works with that weapon at your Double Attack level." + E,
    "[Lv 1]: " + C + "ASPD +10%, Double Attack with bows and one-handed weapons" + E])

desc("ST_PRESERVE", ["Preserve", "Max Level: 1", "^CC3399Requirement: Mimicry 10 (free)^000000",
    "Skill Form: ^3F0099Active^000000", "Type: ^339900Supportive^000000", "Target: ^6666CCCaster^000000",
    "Description: " + C + "Keeps the skill you copied with",
    "^0000FFMimicry^777777: no new skill can overwrite it for",
    "10 minutes. Unlocked free when Mimicry",
    "reaches Lv 10." + E])

desc("RG_GANGSTER", ["Slyness", "Max Level: 1", "^CC3399Requirement: Steal Coin 2^000000",
    "Skill Form: ^6666CCPassive^000000",
    "Description: " + C + "While sitting, even alone, monsters will",
    "not attack you. While hidden, ^0000FFStalk^777777 moves at",
    "full walking speed and monsters that can",
    "detect hidden players can't find you.",
    "^00A100Boss^777777es are not fooled." + E])

for skid, name, text in [("RG_CLEANER", "Remover", ["Erases Graffiti in an 11x11 area,", "including Domains. Unlocked free with Domain Set."]),
                         ("RG_GRAFFITI", "Scribble", ["Writes your text on the ground for 3", "minutes. Needs 1 ^990099Red Gemstone^777777. Unlocked", "free with Domain Set."])]:
    desc(skid, [name, "Max Level: 1", "^CC3399Requirement: Domain Set 1 (free)^000000",
        "Skill Form: ^3F0099Active^000000",
        "Description: " + C + text[0]] + text[1:-1] + [text[-1] + E])
save("skilldescript.lub", D, nl)

# ---------------- skilltreeview.lub ----------------
T, nl = load("skilltreeview.lub")
removed = [l for l in T if re.search(r"SKID\.(RG_STRIPSHIELD|RG_STRIPARMOR|RG_STRIPWEAPON|RG_INTIMIDATE|ST_FULLSTRIP),", l)]
T = [l for l in T if l not in removed]
log.append("tree removed: " + "; ".join(x.strip() for x in removed))
# Martial Prowess (RA_RANGERMAIN reskin) goes in the Rogue tab, free slot 15
i = next(k for k, l in enumerate(T) if l.strip().startswith("[JOBID.JT_ROGUE] = {"))
j = next(k for k in range(i + 1, len(T)) if T[k].strip().startswith("}"))
if not any("SKID.RA_RANGERMAIN" in T[k] for k in range(i, j)):
    T.insert(i + 1, "\t\t[15] = SKID.RA_RANGERMAIN,")
    log.append("tree added: JT_ROGUE [15] = SKID.RA_RANGERMAIN")
# Preserve (Stalker skill, free at Mimicry 10) goes in the Rogue tab next to Mimicry, free slot 37
j = next(k for k in range(i + 1, len(T)) if T[k].strip().startswith("}"))
if not any("SKID.ST_PRESERVE" in T[k] for k in range(i, j)):
    T.insert(i + 1, "\t\t[37] = SKID.ST_PRESERVE,")
    log.append("tree added: JT_ROGUE [37] = SKID.ST_PRESERVE")
save("skilltreeview.lub", T, nl)
print("\n".join(log))
