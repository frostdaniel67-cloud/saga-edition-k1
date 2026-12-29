// Who somebody is, as far as the tag and the name tell. Written by saga_npcs.py.
// The rules (src/rules.c, build) read the answer: a class plus 1, 62 for an animal, 63 for a thing
// that cannot walk, and 64 more for somebody who has to be a match for the whole party.
int Says(string sWho, string sWord) { return FindSubString(sWho, sWord) >= 0; }
int Who(object oWho)
{
    string sWho = "_" + GetStringLowerCase(GetTag(oWho)) + "_" + GetStringLowerCase(GetName(oWho)) + "_";
    int nBoss = 0;
    if (GetMinOneHP(oWho)) nBoss = 64;
    if (Says(sWho, "malak") ||
        Says(sWho, "nihilus") ||
        Says(sWho, "sion_") ||
        Says(sWho, "kreia") ||
        Says(sWho, "traya") ||
        Says(sWho, "bandon") ||
        Says(sWho, "atris") ||
        Says(sWho, "kavar") ||
        Says(sWho, "vrook") ||
        Says(sWho, "zezkai") ||
        Says(sWho, "nord") ||
        Says(sWho, "visquis") ||
        Says(sWho, "slusk") ||
        Says(sWho, "bendak") ||
        Says(sWho, "davik") ||
        Says(sWho, "gangboss") ||
        Says(sWho, "tobin") ||
        Says(sWho, "saul") ||
        Says(sWho, "mandalor2") ||
        Says(sWho, "azkul") ||
        Says(sWho, "bossk") ||
        Says(sWho, "boss_") ||
        Says(sWho, "_boss")) nBoss = 64;
    if (GetSubRace(oWho) == 2) return 62 + nBoss;
    if (Says(sWho, "turret") ||
        Says(sWho, "trttel") ||
        Says(sWho, "trtbl") ||
        Says(sWho, "_mine") ||
        Says(sWho, "floatingmine") ||
        Says(sWho, "shielddrd") ||
        Says(sWho, "forcefield") ||
        Says(sWho, "saberfloat") ||
        Says(sWho, "training_dummy")) return 63 + nBoss;
    if (Says(sWho, "kath") ||
        Says(sWho, "khound") ||
        Says(sWho, "inssel") ||
        Says(sWho, "kinrath") ||
        Says(sWho, "rancor") ||
        Says(sWho, "tukata") ||
        Says(sWho, "shyrack") ||
        Says(sWho, "laigrek") ||
        Says(sWho, "boma_") ||
        Says(sWho, "cannok") ||
        Says(sWho, "maalraas") ||
        Says(sWho, "zakkeg") ||
        Says(sWho, "drexl") ||
        Says(sWho, "firixa") ||
        Says(sWho, "firaxa") ||
        Says(sWho, "wraid") ||
        Says(sWho, "bantha") ||
        Says(sWho, "ronto") ||
        Says(sWho, "dewback") ||
        Says(sWho, "gizka") ||
        Says(sWho, "katarn") ||
        Says(sWho, "terentatek") ||
        Says(sWho, "ghoul") ||
        Says(sWho, "iriaz") ||
        Says(sWho, "brith") ||
        Says(sWho, "hssiss") ||
        Says(sWho, "stormbeast") ||
        Says(sWho, "terantatek") ||
        Says(sWho, "mykal") ||
        Says(sWho, "tach_") ||
        Says(sWho, "beast")) return 62 + nBoss;
    if (Says(sWho, "darkmalak") ||
        Says(sWho, "malak") ||
        Says(sWho, "nihilus") ||
        Says(sWho, "sion_") ||
        Says(sWho, "darthsion") ||
        Says(sWho, "kreia") ||
        Says(sWho, "traya") ||
        Says(sWho, "bandon") ||
        Says(sWho, "sithlord") ||
        Says(sWho, "sith_lord") ||
        Says(sWho, "darthlord")) return 18 + nBoss;  // Sith lord
    if (Says(sWho, "atris") ||
        Says(sWho, "kavar") ||
        Says(sWho, "vrook") ||
        Says(sWho, "zezkai") ||
        Says(sWho, "lonna") ||
        Says(sWho, "vash") ||
        Says(sWho, "jedimaster") ||
        Says(sWho, "jedi_master") ||
        Says(sWho, "zhar") ||
        Says(sWho, "vandar") ||
        Says(sWho, "dorak")) return 15 + nBoss;  // Jedi master
    if (Says(sWho, "si_jedi") ||
        Says(sWho, "darkjedi") ||
        Says(sWho, "dark_jedi") ||
        Says(sWho, "apprentice") ||
        Says(sWho, "sithappr") ||
        Says(sWho, "sith_app") ||
        Says(sWho, "sith_mar") ||
        Says(sWho, "marauder")) return 17 + nBoss;  // Sith apprentice
    if (Says(sWho, "sith_ass") ||
        Says(sWho, "sithass") ||
        Says(sWho, "assassin") ||
        Says(sWho, "hk50") ||
        Says(sWho, "hk51") ||
        Says(sWho, "hk47") ||
        Says(sWho, "hk_") ||
        Says(sWho, "gand_") ||
        Says(sWho, "genoharadan") ||
        Says(sWho, "geno_")) return 19 + nBoss;  // Assassin
    if (Says(sWho, "bounty") ||
        Says(sWho, "bnty") ||
        Says(sWho, "hunter") ||
        Says(sWho, "nord") ||
        Says(sWho, "calo")) return 8 + nBoss;  // Bounty hunter
    if (Says(sWho, "visquis") ||
        Says(sWho, "slusk") ||
        Says(sWho, "goto") ||
        Says(sWho, "g0t0_") ||
        Says(sWho, "gangboss") ||
        Says(sWho, "davik") ||
        Says(sWho, "exchangeboss") ||
        Says(sWho, "crimelord")) return 9 + nBoss;  // Crime lord
    if (Says(sWho, "medic_") ||
        Says(sWho, "meddroid") ||
        Says(sWho, "med_droid") ||
        Says(sWho, "medicaldrd") ||
        Says(sWho, "doctor") ||
        Says(sWho, "surgeon")) return 31 + nBoss;  // Medic
    if (Says(sWho, "sithcomm") ||
        Says(sWho, "sithcap") ||
        Says(sWho, "captain") ||
        Says(sWho, "officer") ||
        Says(sWho, "commander") ||
        Says(sWho, "colonel") ||
        Says(sWho, "general") ||
        Says(sWho, "admiral") ||
        Says(sWho, "lieut") ||
        Says(sWho, "sergeant") ||
        Says(sWho, "sarge") ||
        Says(sWho, "vaklu") ||
        Says(sWho, "tobin") ||
        Says(sWho, "saul") ||
        Says(sWho, "sithgov")) return 16 + nBoss;  // Officer
    if (Says(sWho, "handmaid") ||
        Says(sWho, "echani") ||
        Says(sWho, "sister")) return 29 + nBoss;  // Martial arts master
    if (Says(sWho, "duelist") ||
        Says(sWho, "duel_") ||
        Says(sWho, "ice_") ||
        Says(sWho, "twitch") ||
        Says(sWho, "deadeye") ||
        Says(sWho, "gerlon") ||
        Says(sWho, "marl") ||
        Says(sWho, "bendak") ||
        Says(sWho, "gladiat") ||
        Says(sWho, "gamor") ||
        Says(sWho, "gammor") ||
        Says(sWho, "arena") ||
        Says(sWho, "pit_")) return 24 + nBoss;  // Gladiator
    if (Says(sWho, "pirate") ||
        Says(sWho, "smuggl") ||
        Says(sWho, "privateer")) return 30 + nBoss;  // Master privateer
    if (Says(sWho, "sniper") ||
        Says(sWho, "sharpsh") ||
        Says(sWho, "gunman") ||
        Says(sWho, "gunsl")) return 13 + nBoss;  // Gunslinger
    if (Says(sWho, "demol") ||
        Says(sWho, "sapper") ||
        Says(sWho, "saboteur") ||
        Says(sWho, "_demo")) return 36 + nBoss;  // Saboteur
    if (Says(sWho, "engineer") ||
        Says(sWho, "techn") ||
        Says(sWho, "mechanic") ||
        Says(sWho, "_mech")) return 33 + nBoss;  // Military engineer
    if (Says(sWho, "tusken") ||
        Says(sWho, "sandpeople") ||
        Says(sWho, "scoutm") ||
        Says(sWho, "wookiee") ||
        Says(sWho, "wook_") ||
        Says(sWho, "czerkahunt") ||
        Says(sWho, "ranger")) return 35 + nBoss;  // Pathfinder
    if (Says(sWho, "mandalor") ||
        Says(sWho, "mand0") ||
        Says(sWho, "mand1") ||
        Says(sWho, "mand_") ||
        Says(sWho, "_mand") ||
        Says(sWho, "trooper") ||
        Says(sWho, "sithtroop") ||
        Says(sWho, "sithsold") ||
        Says(sWho, "soldier") ||
        Says(sWho, "elite") ||
        Says(sWho, "commando") ||
        Says(sWho, "sithguard") ||
        Says(sWho, "royalguard") ||
        Says(sWho, "ro_sold") ||
        Says(sWho, "va_sold")) return 10 + nBoss;  // Elite trooper
    if (Says(sWho, "merc") ||
        Says(sWho, "wardro")) return 37 + nBoss;  // Vanguard
    if (Says(sWho, "thug") ||
        Says(sWho, "gang") ||
        Says(sWho, "vulkar") ||
        Says(sWho, "bek_") ||
        Says(sWho, "exchange") ||
        Says(sWho, "swoop") ||
        Says(sWho, "raider") ||
        Says(sWho, "rodian_")) return 34 + nBoss;  // Outlaw
    if (Says(sWho, "guard") ||
        Says(sWho, "bouncer") ||
        Says(sWho, "enforc") ||
        Says(sWho, "cop_") ||
        Says(sWho, "tsf_")) return 23 + nBoss;  // Enforcer
    if (Says(sWho, "witch") ||
        Says(sWho, "shaman")) return 11 + nBoss;  // Force adept
    return nBoss;
}
