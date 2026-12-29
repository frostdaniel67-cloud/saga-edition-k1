// Written by saga_gen.py from classes10.py: the classes. A kind is what the points of a level count for:
// the three Jedi classes of the game are one class in Saga Edition.
#pragma once
#include "feats.h"
enum {
    KIND_JEDI,
    KIND_SOLDIER,
    KIND_SCOUT,
    KIND_SCOUNDREL,
    KIND_NOBLE,
    KIND_TECH,
    KIND_ACE_PILOT,
    KIND_BOUNTY_HUNTER,
    KIND_CRIME_LORD,
    KIND_ELITE_TROOPER,
    KIND_FORCE_ADEPT,
    KIND_FORCE_DISCIPLE,
    KIND_GUNSLINGER,
    KIND_JEDI_KNIGHT,
    KIND_JEDI_MASTER,
    KIND_OFFICER,
    KIND_SITH_APPRENTICE,
    KIND_SITH_LORD,
    KIND_ASSASSIN,
    KIND_CHARLATAN,
    KIND_CORPORATE_AGENT,
    KIND_DROID_COMMANDER,
    KIND_ENFORCER,
    KIND_GLADIATOR,
    KIND_IMPERIAL_KNIGHT,
    KIND_IMPROVISER,
    KIND_INDEPENDENT_DROID,
    KIND_INFILTRATOR,
    KIND_MARTIAL_ARTS_MASTER,
    KIND_MASTER_PRIVATEER,
    KIND_MEDIC,
    KIND_MELEE_DUELIST,
    KIND_MILITARY_ENGINEER,
    KIND_OUTLAW,
    KIND_PATHFINDER,
    KIND_SABOTEUR,
    KIND_VANGUARD,
    ALL_KINDS, NO_KIND = 255, BASE_KINDS = 6
};
// The numbers of the classes: a row of the game, the noble, and then the prestige classes.
enum { MINION = 8, NOBLE = 17, CLASSES = 49, OWN_ROWS = 237, OLD_ROWS = 18, OPTIONS = 39, OPTION_ROWS = 11 };
static const u8 CLASS_KIND[CLASSES] = {1, 2, 3, 0, 0, 0, 1, 5, 255, 5, 1, 13, 14, 13, 16, 17, 16, 4, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36};
static const u8 REFLEX[CLASSES] = {1, 2, 2, 1, 1, 1, 1, 1, 0, 1, 1, 2, 3, 2, 2, 3, 4, 1, 4, 4, 2, 2, 2, 3, 4, 2, 3, 2, 2, 3, 4, 2, 2, 2, 4, 4, 2, 2, 2, 4, 2, 2, 0, 4, 2, 4, 2, 2, 2};
static const u8 FORTITUDE[CLASSES] = {2, 1, 0, 1, 1, 1, 2, 0, 0, 0, 2, 2, 3, 2, 4, 3, 2, 0, 2, 2, 0, 4, 2, 3, 0, 2, 3, 0, 2, 3, 2, 0, 0, 2, 0, 2, 2, 0, 0, 0, 4, 0, 4, 0, 0, 2, 4, 0, 4};
// Which class each row of this mod in classes.2da is, and which place in the menu a class has.
static const u8 OWN_CLASS[OWN_ROWS] = {17, 9, 0, 1, 2, 17, 9, 0, 1, 2, 17, 9, 3, 4, 5, 3, 4, 5, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 17, 17, 17, 17, 17, 17, 17, 17, 9, 9, 9, 9, 9, 9, 9, 9, 3, 3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5, 5, 5, 5, 5, 18, 18, 18, 18, 18, 19, 19, 19, 19, 19, 20, 20, 20, 20, 20, 21, 21, 21, 21, 21, 22, 22, 22, 22, 22, 23, 23, 23, 23, 23, 24, 24, 24, 24, 24, 25, 25, 25, 25, 25, 26, 26, 26, 26, 26, 27, 27, 27, 27, 27, 28, 28, 28, 28, 28, 29, 29, 29, 29, 29, 30, 30, 30, 30, 30, 31, 31, 31, 31, 31, 32, 32, 32, 32, 32, 33, 33, 33, 33, 33, 34, 34, 34, 34, 34, 35, 35, 35, 35, 35, 36, 36, 36, 36, 36, 37, 37, 37, 37, 37, 38, 38, 38, 38, 38, 39, 39, 39, 39, 39, 40, 40, 40, 40, 40, 41, 41, 41, 41, 41, 42, 42, 42, 42, 42, 43, 43, 43, 43, 43, 44, 44, 44, 44, 44, 45, 45, 45, 45, 45, 46, 46, 46, 46, 46, 47, 47, 47, 47, 47, 48, 48, 48, 48, 48};
static const u8 CLASS_OPTION[CLASSES] = {0, 1, 2, 5, 6, 7, 255, 255, 255, 4, 255, 255, 255, 255, 255, 255, 255, 3, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38};
// The menu: the row of the game or 255, and the rows of this mod plus 1, for every time that somebody comes back.
typedef struct { u8 kind, row, own[OPTION_ROWS]; } Option;
static const Option OPTION[OPTIONS] = {
    {1, 0, {3, 8, 19, 20, 21, 22, 23, 24, 25, 26, 0}},  // Soldier
    {2, 1, {4, 9, 27, 28, 29, 30, 31, 32, 33, 34, 0}},  // Scout
    {3, 2, {5, 10, 35, 36, 37, 38, 39, 40, 41, 42, 0}},  // Scoundrel
    {4, 255, {1, 6, 11, 43, 44, 45, 46, 47, 48, 49, 50}},  // Noble
    {5, 255, {2, 7, 12, 51, 52, 53, 54, 55, 56, 57, 58}},  // Technician
    {0, 3, {13, 16, 59, 60, 61, 62, 63, 64, 65, 66, 0}},  // Jedi Guardian
    {0, 4, {14, 17, 67, 68, 69, 70, 71, 72, 73, 74, 0}},  // Jedi Consular
    {0, 5, {15, 18, 75, 76, 77, 78, 79, 80, 81, 82, 0}},  // Jedi Sentinel
    {6, 255, {83, 84, 85, 86, 87, 0, 0, 0, 0, 0, 0}},  // Ace Pilot
    {7, 255, {88, 89, 90, 91, 92, 0, 0, 0, 0, 0, 0}},  // Bounty Hunter
    {8, 255, {93, 94, 95, 96, 97, 0, 0, 0, 0, 0, 0}},  // Crime Lord
    {9, 255, {98, 99, 100, 101, 102, 0, 0, 0, 0, 0, 0}},  // Elite Trooper
    {10, 255, {103, 104, 105, 106, 107, 0, 0, 0, 0, 0, 0}},  // Force Adept
    {11, 255, {108, 109, 110, 111, 112, 0, 0, 0, 0, 0, 0}},  // Force Disciple
    {12, 255, {113, 114, 115, 116, 117, 0, 0, 0, 0, 0, 0}},  // Gunslinger
    {13, 255, {118, 119, 120, 121, 122, 0, 0, 0, 0, 0, 0}},  // Jedi Knight
    {14, 255, {123, 124, 125, 126, 127, 0, 0, 0, 0, 0, 0}},  // Jedi Master
    {15, 255, {128, 129, 130, 131, 132, 0, 0, 0, 0, 0, 0}},  // Officer
    {16, 255, {133, 134, 135, 136, 137, 0, 0, 0, 0, 0, 0}},  // Sith Apprentice
    {17, 255, {138, 139, 140, 141, 142, 0, 0, 0, 0, 0, 0}},  // Sith Lord
    {18, 255, {143, 144, 145, 146, 147, 0, 0, 0, 0, 0, 0}},  // Assassin
    {19, 255, {148, 149, 150, 151, 152, 0, 0, 0, 0, 0, 0}},  // Charlatan
    {20, 255, {153, 154, 155, 156, 157, 0, 0, 0, 0, 0, 0}},  // Corporate Agent
    {21, 255, {158, 159, 160, 161, 162, 0, 0, 0, 0, 0, 0}},  // Droid Commander
    {22, 255, {163, 164, 165, 166, 167, 0, 0, 0, 0, 0, 0}},  // Enforcer
    {23, 255, {168, 169, 170, 171, 172, 0, 0, 0, 0, 0, 0}},  // Gladiator
    {24, 255, {173, 174, 175, 176, 177, 0, 0, 0, 0, 0, 0}},  // Imperial Knight
    {25, 255, {178, 179, 180, 181, 182, 0, 0, 0, 0, 0, 0}},  // Improviser
    {26, 255, {183, 184, 185, 186, 187, 0, 0, 0, 0, 0, 0}},  // Independent Droid
    {27, 255, {188, 189, 190, 191, 192, 0, 0, 0, 0, 0, 0}},  // Infiltrator
    {28, 255, {193, 194, 195, 196, 197, 0, 0, 0, 0, 0, 0}},  // Martial Arts Master
    {29, 255, {198, 199, 200, 201, 202, 0, 0, 0, 0, 0, 0}},  // Master Privateer
    {30, 255, {203, 204, 205, 206, 207, 0, 0, 0, 0, 0, 0}},  // Medic
    {31, 255, {208, 209, 210, 211, 212, 0, 0, 0, 0, 0, 0}},  // Melee Duelist
    {32, 255, {213, 214, 215, 216, 217, 0, 0, 0, 0, 0, 0}},  // Military Engineer
    {33, 255, {218, 219, 220, 221, 222, 0, 0, 0, 0, 0, 0}},  // Outlaw
    {34, 255, {223, 224, 225, 226, 227, 0, 0, 0, 0, 0, 0}},  // Pathfinder
    {35, 255, {228, 229, 230, 231, 232, 0, 0, 0, 0, 0, 0}},  // Saboteur
    {36, 255, {233, 234, 235, 236, 237, 0, 0, 0, 0, 0, 0}},  // Vanguard
};
// What a prestige class needs: the level, the attack bonus, the side of the Force (1 light, 2 dark), a droid,
// feats, and how many talents of some trees.
typedef struct { u8 level, bab, side, droid, count; i16 feat[3]; u64 trees; } Wants;
static const Wants WANTS[ALL_KINDS - BASE_KINDS] = {
    {7, 0, 0, 0, 0, {-1, -1, -1}, 0x0ull},
    {7, 0, 0, 0, 2, {-1, -1, -1}, 0x80000ull},
    {7, 0, 0, 0, 1, {-1, -1, -1}, 0x41800000ull},
    {7, 7, 0, 0, 1, {9, 7, -1}, 0x40000034000ull},
    {7, 0, 0, 0, 3, {501, -1, -1}, 0x18000003fc0ull},
    {12, 0, 0, 0, 2, {501, -1, -1}, 0x1c00ull},
    {7, 7, 0, 0, 0, {7, 526, 227}, 0x0ull},
    {7, 7, 0, 0, 0, {501, 481, -1}, 0x0ull},
    {12, 0, 1, 0, 0, {481, 418, -1}, 0x0ull},
    {7, 0, 0, 0, 1, {-1, -1, -1}, 0x20010000ull},
    {7, 0, 2, 0, 0, {501, 481, -1}, 0x0ull},
    {12, 0, 2, 0, 0, {481, 418, -1}, 0x0ull},
    {7, 0, 0, 0, 0, {35, -1, -1}, 0x0ull},
    {7, 0, 0, 0, 1, {-1, -1, -1}, 0x48000000ull},
    {7, 0, 0, 0, 1, {-1, -1, -1}, 0x48000000ull},
    {7, 0, 0, 1, 1, {-1, -1, -1}, 0xa2030000ull},
    {7, 0, 0, 0, 1, {-1, -1, -1}, 0x8090000ull},
    {7, 7, 0, 0, 0, {1, -1, -1}, 0x0ull},
    {7, 7, 0, 0, 0, {501, 481, -1}, 0x0ull},
    {7, 0, 0, 0, 1, {-1, -1, -1}, 0x82a00000ull},
    {7, 0, 0, 1, 0, {-1, -1, -1}, 0x0ull},
    {7, 0, 0, 0, 2, {-1, -1, -1}, 0x100000ull},
    {7, 7, 0, 0, 0, {9, 10, -1}, 0x0ull},
    {7, 5, 0, 0, 1, {-1, -1, -1}, 0x40005800000ull},
    {7, 0, 0, 0, 0, {306, -1, -1}, 0x0ull},
    {7, 7, 0, 0, 0, {477, -1, -1}, 0x0ull},
    {7, 0, 0, 0, 1, {-1, -1, -1}, 0x82010000ull},
    {7, 0, 0, 0, 1, {-1, -1, -1}, 0x1200000ull},
    {7, 0, 0, 0, 2, {-1, -1, -1}, 0x780000ull},
    {7, 0, 0, 0, 1, {-1, -1, -1}, 0x83010000ull},
    {7, 0, 0, 0, 2, {-1, -1, -1}, 0x110000ull},
};
// Which level of which class gives a feature.
typedef struct { u16 feature; u8 kind, level; } Grant;
static const Grant GRANTS[] = {
    {F_VEHICLE_DODGE, 6, 2},
    {F_FAMILIAR_FOE, 7, 2},
    {F_COMMAND_COVER, 8, 2},
    {F_COMMAND_COVER, 15, 2},
    {F_DELAY_DAMAGE, 9, 2},
    {F_FORCE_TECHNIQUE, 10, 2},
    {F_FORCE_TECHNIQUE, 13, 2},
    {F_FORCE_TECHNIQUE, 16, 2},
    {F_FORCE_TECHNIQUE, 24, 2},
    {F_FORCE_SECRET, 11, 2},
    {F_FORCE_SECRET, 14, 2},
    {F_FORCE_SECRET, 17, 2},
    {F_MIND_OF_STONE, 11, 1},
    {F_PROPHET, 11, 1},
    {F_TRUSTY_SIDEARM, 12, 2},
    {F_FEARLESS, 14, 1},
    {F_FEARLESS, 17, 1},
    {F_SERENITY, 14, 1},
    {F_TEMPTATION, 17, 1},
    {F_SHARE_TALENT, 15, 2},
    {F_DEADLY_AIM, 18, 2},
    {F_SWINDLE, 19, 2},
    {F_EXECUTIVE_LEADERSHIP, 20, 2},
    {F_NETWORKED_MIND, 21, 2},
    {F_TARGETED_SUSPECT, 22, 2},
    {F_UNFLINCHING, 23, 2},
    {F_NO_TOOLS_REQUIRED, 25, 2},
    {F_INDEPENDENT_SPIRIT, 26, 2},
    {F_UNARMED_STUN, 27, 2},
    {F_LEAD_INFILTRATOR, 27, 4},
    {F_TOUGH_AS_DURASTEEL, 28, 2},
    {F_VETERAN_PRIVATEER, 29, 2},
    {F_MEDICAL_SECRET, 30, 2},
    {F_MASTER_OF_MOVEMENT, 31, 2},
    {F_FIELD_ENGINEER, 32, 2},
    {F_FUGITIVE, 33, 2},
    {F_CREATE_COVER, 34, 2},
    {F_DESTRUCTIVE, 35, 2},
    {F_SURPRISE_ATTACK, 36, 2},
};
