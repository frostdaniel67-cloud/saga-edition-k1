// The parts of the interface between kjk and a mod that this mod uses. The layouts
// are those of the crate mod_abi in kjk's source code (`kjk mod guide hooks`).
#pragma once
typedef unsigned char u8; typedef signed char i8; typedef unsigned short u16; typedef short i16;
typedef unsigned int u32; typedef int i32; typedef unsigned long long u64;
#define EXPORT(name) __attribute__((export_name(#name), used))
#define SIM(name) __attribute__((import_module("kjk_sim"), import_name(#name)))
#define VIEW(name) __attribute__((import_module("kjk_view"), import_name(#name)))
#define NO_ID 0xFFFFFFFFu

// What the mod remembers about each character. 32 bytes, the most that kjk sends.
typedef struct {
    u8 step;        // the place on the condition track: 0 is normal, 5 is helpless
    u8 flags;       // SG_*
    u16 threshold;  // the damage threshold, in points
    i8 ac, attack, save, damage;  // the changes that run now
    u32 until;      // when those changes end
    u32 recover;    // when the character gets one step better
    u32 wind_at;    // when the second wind is ready again
    u16 heal;       // vitality that still has to come back, in tenths
    i16 fp;         // Force points that still have to come back, in tenths
    u32 hold;       // until when it stands still, because it does a move
    u16 sum;        // the damage of the attack that lands now, in tenths of a point
    u16 sum_at;     // when that attack began (ms, the low 16 bits)
} Saga;
_Static_assert(sizeof(Saga) == 32, "Saga");
enum { SG_PARTY = 1, SG_KNOWN = 2, SG_FLOORED = 4, SG_HIT = 8, SG_SURGE = 16, SG_TALENT = 32, SG_FEAT = 64, SG_POWER = 128 };

// What the talents need to remember. Only the host has it.
#include "feats.h"
enum { BUFFS = 10, FLARES = 4, WAITS = 16, QUEUE = 8 };
typedef struct { u32 until; i8 ac, attack, save, damage; } Buff;
// An ability that a character is about to do, or a blow of it that is about to land.
// `kept` has nothing to do with the move: see keep_force in src/force.h.
typedef struct { u32 at, target; u8 act, stage, left, kept; } Move;
typedef struct {
    u32 has[HAS32];       // a bit for each thing of this mod in feats.h
    u16 learns[QUEUE];    // what the player chose while the game was paused: its number plus 1
    Buff buff[BUFFS];     // changes that end after some time
    u8 buff_of[BUFFS];    // the ability of each of them plus 1
    u8 level, read_at;    // the level at which `has` was read, and how often it was not read since
    u32 wait[WAITS];      // abilities that are not ready: the ability plus 1 (high byte) and the second
    u32 still;       // since when the character has not moved
    u32 ran;         // when the character last moved
    u32 open_until;  // the character cannot defend itself well
    u32 hold_until;  // Lingering Debilitation
    u32 asked;       // when the question of the start of the game comes next
    u32 aimed_at;    // when Debilitating Shot last moved the character
    u32 fight_at;    // when the fight of the character began
    u32 stun_until;  // Demand Surrender
    u32 soak_until;  // Damage Reduction 10
    u32 mark_until;  // everybody in the party deals more damage to the character
    u32 block_at, deflect_at, fortify_at;  // when these are ready again
    u32 speed_at;    // when the change of speed has to be made again
    u32 extra_until; // an extra attack in every round
    u32 order_by;    // who used an ability on the character
    u32 owed_to;     // an attacker who gets something back for the last hit
    u8 order;        // that ability plus 1
    u8 owed;         // OW_*
    u8 mark, soaked;
    u8 bits;         // TL_*
    u8 reasons;      // why the attack that lands now has moved the character already
    i8 charisma;
    u8 more;         // TM_*
    u16 flare[FLARES]; // talents that did something to the character: the talent plus 1
    u16 pool;        // small hits that add up to the damage threshold, or the attack that lands now, in tenths of a point
    u32 pool_until;  // when they are forgotten, or whose attack it is (from_one_source in src/rules.c)
    u8 window;       // for how many seconds, from the player's setting, or ONE_HIT
    u8 soak;         // how much less damage each attack does until soak_until
    u8 name;         // the number of its name in NAMES plus 1
    u8 asked_name;   // how often the rules asked for it, and from WORN_ONE on the Defense of the armor on the body plus 1
    Move moves[3];
    u32 page_of;     // whom the menus of this player are about
    u32 viewed;      // whom the game's own pages are about
    u32 foe;         // Familiar Foe
    u32 busy_until;  // a move is running
    u32 moved;       // when it last moved down the condition track
    u32 next_alone;  // when a companion may use the next ability
} Talents;
// A character that the player does not lead has its classes here, in place of `learns`: the rules give
// it some when they see it for the first time (build in src/rules.c), and it keeps them.
typedef struct {
    u8 state, hint;         // BUILD_*, and what the script says about it plus 1
    u8 kind[3], levels[3];  // KIND_*, or 255
    u8 boss, heroic;        // the levels that count, without those of a minion
    u8 version;             // BUILD_VERSION of the rules that made it, and BUILD_EXACT
    i8 shift;               // how many levels the player's setting adds, or takes away
    u32 at;                 // until when the rules wait for the script
} Build;
_Static_assert(sizeof(Build) == QUEUE * 2, "Build");
// KNOWN: the script has answered, but there are no classes. EXACT: its level never changes, because it
// comes from the spawn menu or was in the party.
enum { BUILD_NONE, BUILD_ASKED, BUILD_READY, BUILD_KNOWN, BUILD_VERSION = 1, BUILD_EXACT = 128, MOST_SHIFT = 10 };
enum { SG_BUILT = SG_TALENT };  // only the party has something to choose
enum { TL_OPEN = 1, TL_DARK = 2, TL_FELL = 4, TL_SPARED = 8, TL_FAITH = 16, TL_ZEAL = 32, TL_DROID = 64, TL_ASKED = 128 };
enum { TM_SABER = 1, TM_SLOW = 2, TM_RUNS = 4, TM_EXTRA = 8, TM_PARTY = 16, TM_MELEE_HIT = 32, TM_FIGHTS = 64, TM_HEARD = 128 };
enum { WORN_ONE = 8, MOST_WORN = 30, WORN_FROM = 30000 };  // WORN_FROM: how a script says that Defense, see GEAR_FROM
enum { OW_FAVOR = 1, OW_REDIRECT = 2, OW_WARRIOR = 4 };

// What the rules tell the player's screen. The number is the tag of the notice.
// 1: the talent menu, when a button of it was pressed.
// `slots` are the talent points of each class, and `bonus` the bonus feats. `given` are the feats
// of the game that a class gave by itself, which cost nothing.
enum { MOST_KINDS = 8, NOBODY = 255 };
typedef struct {
    u32 has[KNOWN32], given[GAME32], full[2];  // `full`: classes that have no row left for coming back
    u8 kind[MOST_KINDS], levels[MOST_KINDS];   // the classes and the levels in them
    u8 slots[MOST_KINDS], bonus[MOST_KINDS];   // the talent points and the bonus feats of each of them
    u8 kinds, general, level, bab, button, droid, feats, powers;  // points without a class, any feat, and Force powers
    u8 score[6], chosen, last;    // `last`: the place in the menu of the class that the next level goes to, or 255
    u8 party[4];  // who is in the party: 1 the player, 2 somebody without a known name, and from 3 on NAMES; `chosen` is the one of them that the page is about
    u8 good_evil, waiting, last_kind, skill;  // `waiting`: what was chosen and is not learned yet. `skill`: Use the Force plus 101, or 0 for somebody who does not have it
} Info;  // `droid`: 1 for a droid, 2 with Use the Force checks, 4 with the original Force powers
_Static_assert(sizeof(Info) % 4 == 0, "Info");

// The levels that the game does not show to a mod: those in the fourth class of a character and in all
// after it. The whole party keeps one list together, because a companion who leaves forgets everything.
// `who` is the name of the character (Talents.name), and `row` is the row of classes.2da, or 255 for
// levels from before version 1.0.
typedef struct { u8 who, row, levels; } Held;
enum { MOST_HELD = 40, TALENTS_SIZE = 384 };
typedef struct { u16 change; u8 count, pad; Held held[MOST_HELD]; } Careers;
_Static_assert(sizeof(Careers) == 124, "Careers");
_Static_assert(sizeof(Talents) == TALENTS_SIZE && TALENTS_SIZE + sizeof(Careers) <= 512, "Talents");
// 2: what became of an ability of the player.
typedef struct { u16 feat, what, seconds, force; } Said;  // `force`: the result of a Use the Force check, or 0
enum { SAY_NOT_READY = 1, SAY_FAILED, SAY_WORKED, SAY_NOBODY, SAY_HEALTHY, SAY_NO_SABER };
// 3: what runs on whom, four times a second. A talent, or one of X_*.
typedef struct { u32 who; u16 feat; u8 seconds, bad; } Runs;
enum { MOST_RUNS = 24 };
typedef struct { u32 count; Runs runs[MOST_RUNS]; } Live;
// 4: something just happened to somebody, and it has to be seen.
typedef struct { u32 who, by; u16 feat; u8 what, pad; } Flash;
enum { FLASH_USED = 1, FLASH_ON, FLASH_SAVED, FLASH_PASSIVE };
enum { MOST_FLASHES = 14 };
typedef struct { u32 count; Flash flash[MOST_FLASHES]; } Flashes;
// 5: the page of numbers.
typedef struct { u16 feat; u8 seconds, pad; i8 ac, attack, save, damage; } Effect;
enum { MOST_EFFECTS = 12, ALWAYS = 255 };
typedef struct {
    i16 threshold, defense, saves[3], heal;
    u16 wind;  // seconds until the second wind is ready
    i8 ac, attack, save, damage, words, half;
    u8 step, recover, level, bab, talents, count, feats, powers;
    Effect effect[MOST_EFFECTS];
    i8 force, more[3];  // the bonus of a Use the Force check, or 0 when the setting is off
} Stats;
_Static_assert(sizeof(Stats) == 128, "Stats");

// The report of the last fight (src/fight.h). 6: a hit, and what this mod did to its damage.
typedef struct { u16 feat; i8 amount; u8 how; } Why;  // a talent or one of WHY_*, and BY_*
enum { BY_POINTS, BY_MORE, BY_LESS, BY_SOAK };  // points, percent more, percent less, and points less
enum { MOST_WHYS = 6, HIT_STOPPED = 1, HIT_REACHED = 2 };
typedef struct {
    u32 by, target;
    i32 base, end;        // the damage before and after this mod, in hundredths of a point
    u16 spell;
    u8 source, delivery, type, was, step, flags;  // `was` and `step`: the condition track before and after
    u16 threshold;
    i16 points;           // what the attacker adds to every hit
    Why why[MOST_WHYS];
    i16 bonus, needs;     // the Use the Force check of a power of the game (override/sge_fpow.nss), or
    u8 d20, will, worked, told;  // 0 on the die for nothing. `told`: the power deals no damage, and this only tells the check
} Hit;
_Static_assert(sizeof(Hit) == 60, "Hit");
// 7: rolls that this mod makes itself: a blow of an ability, or words and the Force against the Will.
typedef struct { u32 by, target; u16 feat; i16 bonus, against, damage; u8 d20, will, outcome, dice; } Roll;  // `will`: 0 for an attack, or one of VS_*
enum { VS_NONE, VS_WILL, VS_FORTITUDE, VS_REFLEX, VS_STRENGTH, VS_DC };
enum { MOST_ROLLS = 6, ROLL_MISS = 0, ROLL_HIT, ROLL_CRITICAL };
typedef struct { u32 count; Roll roll[MOST_ROLLS]; } Rolls;
// 8: somebody in the fight: the weapon, and what the bonuses to attack and damage are made of.
typedef struct { u16 feat; i8 attack, damage; } Part;
enum { MOST_PARTS = 22, FIGHTER_PARTY = 1, FIGHTER_BOSS = 2, MOST_KNOWS = 9 };
typedef struct {
    u32 id;
    u8 level, class, flags, count, weapon, dice, die, bonus_dice, bonus_die, threat, times, bab;
    i16 defense, effects;  // all changes to the attack that run on the character
    i8 strength, dexterity, plus_damage, plus_attack, attack, damage;
    u16 counts, spare;  // how many talents (5 bits), feats (6) and powers (5) of this mod it knows, if the player does not lead it
    u16 lines;  // the ranks of the game's feat attacks (LINE_*), two bits for each
    u8 kind[3], levels[3];   // the classes, KIND_* or 255
    u16 knows[MOST_KNOWS];   // talents, feats and powers of this mod plus 1
    Part part[MOST_PARTS];
} Fighter;
_Static_assert(sizeof(Fighter) == 56 + 4 * MOST_PARTS, "Fighter");
// 9: a name, two letters in each number (override/sge_do.nss).
typedef struct { u32 id; u16 part, pad, two[8]; } Called;
// 10 and 11: the whole build of somebody, when the report asks for it. A `Detail` is one thing of this mod that
// changes the defenses, and what it gives to Defense, the saving throws and the damage threshold.
#include "builds.h"
typedef struct { u16 feat; i8 ac, save, threshold, pad; } Detail;
enum { MOST_DETAILS = 24, BODY_NO_LEVEL = 4 };  // the flag: the player turned off that the level counts as armor
typedef struct {
    u32 id;
    i16 hp, max_hp, fp, max_fp;  // in points
    i16 defense, base, dex; u8 share, cut; i16 saves[3], resist;  // the sheet: `base` is 10 with armor, natural armor and class
    // `share`: how much of the level counts for Defense, in percent. `cut`: what this takes from the level scaling of the game
    i16 own_ac, own_save;    // what this mod adds to Defense and the saving throws at this moment
    u16 threshold, bab;
    u8 kind[5], levels[5];   // KIND_* or 255
    u8 abilities[6];
    i8 mods[6];
    u8 level, own_level, counts, flags;  // `own_level` is what the game says, and `counts` are the levels that count for the defenses
    u8 reflex, fortitude, armor, size;   // the bonuses of the classes, and what armor, natural armor and class of the game add
    u8 step, good_evil, race, count;
    i8 lift;                 // how much this mod adds because the level is better than the armor, or takes away (`cut`)
    u8 tough;                // Improved Damage Threshold
    Detail detail[MOST_DETAILS];
} Body;
_Static_assert(sizeof(Body) == 72 + 6 * MOST_DETAILS && sizeof(Body) <= 256, "Body");
typedef struct { u32 id, has[HAS32], feats[ASKED32], powers[CAST32]; } Knows;
_Static_assert(sizeof(Knows) + sizeof(Body) <= 512, "Knows");
enum { GEAR_FROM = 25000, GEAR_PART = 2, GEAR_LETTERS = 14, GEAR_END = 60 };  // Called.part for a piece of the name of an item

// The feat attacks of the game: their rows in feat.2da by rank, the same in both games.
enum { LINE_POWER, LINE_CRITICAL, LINE_FLURRY, LINE_BLAST, LINE_RAPID, LINE_SNIPER, LINES_ALL };
static const u8 LINE_ROWS[LINES_ALL][3] = {{28, 17, 83}, {8, 19, 81}, {11, 91, 53}, {29, 18, 82}, {30, 92, 26}, {31, 20, 77}};
// What kjk makes of them in Jedi Academy and Advanced combat (its rulebook, saber_moves.styles). One blade
// carries the feat of its style: 1 is fast, 2 medium and 3 strong.
static const u8 POWER_DAMAGE[4] = {0, 5, 8, 10};
#ifdef K1
static const u8 FLURRY_COSTS[4] = {0, 4, 2, 1};
#else
static const u8 FLURRY_COSTS[4] = {0, 4, 2, 0};
#endif
enum { POWER_COSTS = 3, FLURRY_PERCENT = 140 };
__attribute__((unused)) static int line_of_style(int style) { return style == 1 ? LINE_FLURRY : style == 2 ? LINE_CRITICAL : style == 3 ? LINE_POWER : -1; }
enum { WHY_LEVEL = 3000, WHY_TRACK, WHY_MARK, WHY_PARTY, WHY_RANK, WHY_SOAK, WHY_CROWD, WHY_FORCE, WHY_SHIFT, WHY_OPEN, WHY_REST, WHY_END };

typedef struct { u64 now; u32 attacker, target; i32 damage; u16 spell; u8 source, delivery, type, lasting, comps, r; u32 pad; } DamageCtx;
typedef struct { u32 entity; u16 index, len; } CompHeader;
typedef struct { u32 scale; u32 duration; u16 spell; i16 amount; u8 modifies, of, wanted, pad; } DamageMod;
typedef struct { u16 index, len; u8 op, pad[3]; } CompWrite;
typedef struct { u64 now, inputs; u32 actor, target; u16 tag, len; u32 reserved; } ActionCtx;
typedef struct { u16 kind, flags; u8 seat, r; u16 tag, len, pad; } Notice;
_Static_assert(sizeof(Notice) == 12, "Notice");
typedef struct { u16 mod, tag, len, pad; } NoticeHeader;
typedef struct { u32 who; i32 amount; u32 duration, id; u8 kind, modifies, of, type; } EffectCmd;
typedef struct { u32 len; EffectCmd cmds[8]; } EffectCmds;
typedef struct { u64 now; u32 dt; u16 index, count, stride, r; u32 pad; } ComponentStep;
typedef struct { u64 now; u32 dt, count; } StatusStep;
typedef struct { u64 until; u32 by, id, third; u16 spell; i16 amount; u8 modifies, of, pad[6]; u32 bearer, reserved; } StatusEntry;
_Static_assert(sizeof(StatusEntry) == 40, "StatusEntry");
typedef struct { u32 entity; u16 len, flags; } RowHeader;
typedef struct { i32 vitality, force; } StatDelta;
typedef struct { u32 id; u16 side; u8 faction, pad; } Combatant;
typedef struct { float pos[3], vel[3], yaw, space; u64 combat_until, aware; u32 id, target; i32 hp, max_hp, fp, max_fp;
    u32 flags, cc; float r0, r1; i32 style; u8 b[6]; u16 queue; i32 wait; u64 r; } Actor;
_Static_assert(sizeof(Actor) == 112, "Actor");
typedef struct { u16 item, types; float range; u8 a[14], delivery, wield, enhancement, flags, b[36]; } Weapon;
_Static_assert(sizeof(Weapon) == 64, "Weapon");
typedef struct { u16 kind, flags; u32 caster, target; float at[3]; u16 spell, pad; } CastPower;
_Static_assert(sizeof(CastPower) == 28, "CastPower");
typedef struct { u64 immunity; Weapon weapons[2]; u8 abilities[6]; i8 mods[6]; i16 saves[3], defense; u16 bab, shield, shield_types, form;
    i16 attack_effects, damage_effects; u16 force_resistance; u8 classes[3], levels[3], resist[13]; i8 immune[13];
    u8 level, size, race, good_evil, extra, dex_cap, sneak, dual, close, twf, sup, duel; u16 sheet_flags; u8 flank, threat, wm, mastery;
    i16 defense_base, defense_dex, defense_effects; u16 s1, s2, s3; u64 s4; u32 r[2]; } Sheet;
_Static_assert(sizeof(Sheet) == 248, "Sheet");
typedef struct { u16 kind, flags; u32 actor; u64 expires; i16 ac, attack, save, shield, damage, attacks; u32 r; } RoundMod;
_Static_assert(sizeof(RoundMod) == 32, "RoundMod");
typedef struct { u8 kind, pad[3]; i32 value; u32 len, r; } Setting;
typedef struct { u64 view_ms; float dt, alpha; u32 own, target, count, flags; } Frame;
typedef struct { u32 id, flags; float pos[3], yaw; i32 hp, max_hp, fp, max_fp; u16 anim; u8 faction, p0; u32 p1; } Entity;
_Static_assert(sizeof(Entity) == 48, "Entity");

typedef struct { u16 size, comps_at, cc, motion; u64 now, inputs, feats; float pos[3], vel[3], view[3], floor[3], takeoff, gravity, run; u32 dt, entity; i32 fp, max_fp;
    u16 buttons; u8 holds, grounded; i8 forward, right, up; u8 comps; u32 pad; } MoveCtx;
_Static_assert(sizeof(MoveCtx) == 120, "MoveCtx");
typedef struct { u16 size, writes, notices; u8 claim, p0; float accel[3], impulse[3]; i32 gravity; u32 air, speed, flags; u16 legs, torso; u32 pad; } MoveOut;
_Static_assert(sizeof(MoveOut) == 56, "MoveOut");

// The companions of both games, by their tags. override/sge_do.nss has the same list.
static const char *const NAMES[] = {"ATTON", "BAO-DUR", "MANDALORE", "G0-T0", "HANDMAIDEN", "HK-47", "KREIA", "MIRA", "T3-M4", "VISAS", "HANHARR", "DISCIPLE", "NIMA",
    "BASTILA", "CANDEROUS", "CARTH", "JOLEE", "JUHANI", "MISSION", "ZAALBAR"};
enum { MOST_NAMES = sizeof NAMES / sizeof *NAMES, NAME_PLAYER = MOST_NAMES + 2 };  // the number of a name counts from 2; 1 is somebody else

static u8 io[4096] __attribute__((aligned(16)));
// Whole words where that is possible, because kjk counts every instruction of a call.
typedef u32 __attribute__((may_alias, aligned(1))) Word;
void *memset(void *d, int c, __SIZE_TYPE__ n)
{
    u8 *p = d;
    u32 four = (u32)(u8)c * 0x01010101u;
    for (; n >= 4; n -= 4, p += 4) *(Word *)p = four;
    while (n--) *p++ = (u8)c;
    return d;
}
void *memcpy(void *d, const void *s, __SIZE_TYPE__ n)
{
    u8 *p = d;
    const u8 *q = s;
    for (; n >= 4; n -= 4, p += 4, q += 4) *(Word *)p = *(const Word *)q;
    while (n--) *p++ = *q++;
    return d;
}
__attribute__((unused)) static int max(int a, int b) { return a > b ? a : b; }
__attribute__((unused)) static int min(int a, int b) { return a < b ? a : b; }
