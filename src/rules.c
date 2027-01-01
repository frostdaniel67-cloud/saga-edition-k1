// The rules of Saga Edition for KOTOR: the damage threshold, the condition track, the
// defenses, half the level as extra damage, the second wind, and the talents and feats.
#include "kjk.h"
#include "talents.h"
#include "classes.h"
#include "points.h"
#include "npc.h"

SIM(list_active_combatants) i32 list_active_combatants(Combatant *out, i32 most);
SIM(read_actor_summary) i32 read_actor_summary(u32 id, Actor *out);
SIM(read_combat_sheet) i32 read_combat_sheet(u32 id, Sheet *out);
SIM(read_component) i32 read_component(u32 id, i32 index, void *out, i32 most);
SIM(write_component) i32 write_component(u32 id, i32 index, const void *bytes, i32 len);
SIM(read_mod_setting) i32 read_mod_setting(const char *key, i32 len, void *out, i32 most);
SIM(has_feat) i32 has_feat(u32 id, i32 row);
SIM(has_power) i32 has_power(u32 id, i32 row);
SIM(rng_next_u32) i32 rng_next_u32(void);
SIM(emit_sim_cmd) i32 emit_sim_cmd(const void *cmd, i32 len);

enum { TAG_PULSE = 1, TAG_BEAT = 2, TAG_CLASS = 3, TAG_SPAWN = 4, TAG_LEARN = 5, TAG_BUTTONS = 10, TAG_STATS = 13, TAG_WHO = 66, TAG_LEVEL = 90, TAG_NEXT = 91, TAG_POLL = 93, TAG_HOME = 94, TAG_PICK = 96, TAG_FIGHT = 98, TAG_NAME = 99, TAG_REPORT = 140 };
enum { TAG_BUILD = 177, TAG_GEAR = 178 };  // the report of the fight asks for the build and the gear of somebody
enum { SOLDIER = 0, SCOUT = 1, SCOUNDREL = 2, WEAPON_MASTER = 11 };  // rows of classes.2da
enum { SIDE_PARTY = 1, SIDE_HOSTILE = 2, SIDE_ALIVE = 8, SIDE_DOWNED = 16, SIDE_FIGHTS = 32, SIDE_PLAYER = 64 };
enum { ROUND_SPELL = 65534, ROUND_MOD = 13, MOD_STUN = 2, MOD_KNOCKDOWN = 4, CAST_POWER = 3, CAST_AT = 1, CAST_FREE = 2, NOTICE = 17, SET_TARGET = 10, BLOW = 1, EXCHANGE = 2, LEAP = 7 };

// ---------------------------------------------------------------- The numbers of the rules
// The penalty of each step of the condition track to attacks, defenses and skills.
static const u8 PENALTY[6] = {0, 1, 2, 5, 10, 10};
// The rows of feat.2da, spells.2da and classes.2da that kjk gave the rows of this mod. They
// follow the names in `rows` of mod.toml.
static u16 row[ROWS];

static void find_uses(void);
EXPORT(init_post_load) void init_post_load(void)
{
    u32 count;
    memcpy(&count, io, 4);
    for (u32 i = 0; i < ROWS; i++) {
        double v = -1;
        if (i < count) memcpy(&v, io + 8 + i * 8, 8);
        row[i] = v >= 0 && v < 65535 ? (u16)v : 65535;
    }
    find_uses();
}

// The class of a row (see classes.h). The rows of this mod follow each other.
static int class_of(int k)
{
#ifdef K1
    enum { GAMES = 9 };  // KOTOR I has nine classes
#else
    enum { GAMES = 17 };
#endif
    if (k < GAMES) return k;
    int n = k - row[ROW_NOBLE];
    return n >= 0 && n < OWN_ROWS ? OWN_CLASS[n] : CLASSES;
}
static int old_row(int k) { return k < row[ROW_NOBLE] + OLD_ROWS; }  // a row from before version 1.0

// Every set of changes ends at a moment with these last three digits (ms).
enum { CHANGES_S = 5, MARK_MS = 777 };
enum { ATTACK_MS = 250, FLOOR_MS = 4000, AIM_MS = 2000, NEXT_AIM_MS = 6000, MOST_STEPS = 3, ONE_HIT = 255 };  // ONE_HIT: Talents.window when damage never adds up
enum { FISTS = 1, SABER = 4, BLASTER = 5 };
enum { MOST_NEAR = 192, MOST_OTHERS = 24 };  // the characters that a call can see, and the enemies that it looks at

static int setting(const char *key, int len, int otherwise)
{
    u8 raw[64];
    Setting s;
    if (read_mod_setting(key, len, raw, sizeof raw) < 8) return otherwise;
    memcpy(&s, raw, sizeof s);
    return s.value;
}
// A setting with a list of choices is a text, which follows the numbers. This one is a number with a sign.
static int signed_setting(const char *key, int len, int otherwise)
{
    u8 raw[64];
    Setting s;
    int got = read_mod_setting(key, len, raw, sizeof raw), n = 0, minus = 0;
    if (got < (int)sizeof s) return otherwise;
    memcpy(&s, raw, sizeof s);
    for (u32 i = sizeof s; i < sizeof s + s.len && i < sizeof raw; i++) {
        if (raw[i] == '-') minus = 1;
        if (raw[i] >= '0' && raw[i] <= '9') n = min(n * 10 + raw[i] - '0', 100);
    }
    return minus ? -n : n;
}
#define SETTING(key, otherwise) setting(key, sizeof(key) - 1, otherwise)

// The level of the others: the player's setting adds levels to everybody outside the party. kjk has no way
// to change a level, so the rules see another one in the sheet, and update() makes up for what the game
// itself counts. The attack bonus in the sheet stays, because the change of it runs as an effect.
static int npc_shift;  // the setting, read at the start of each call
static int limit_shift(int level, int shift) { return shift < 1 - level ? min(1 - level, 0) : shift; }
static void shift_sheet(Sheet *s, int by)
{
    int most = 0;
    s->level = (u8)max(s->level + by, 1);
    if (by > 0) {
        for (int i = 1; i < 3; i++) if (s->classes[i] != 255 && s->levels[i] > s->levels[most]) most = i;
        s->levels[most] = (u8)(s->levels[most] + by);
    }
    // The class that somebody has the most levels of gives them up.
    for (; by < 0; by++) {
        for (int i = 0; i < 3; i++) if (s->levels[i] > s->levels[most]) most = i;
        if (s->levels[most]) s->levels[most]--;
    }
}
static i32 read_sheet(u32 id, Sheet *out)
{
    Talents t;
    Build b;
    i32 got = read_combat_sheet(id, out);
    if (got < 0 || !npc_shift || read_component(id, 1, &t, sizeof t) != sizeof t || t.more & TM_PARTY) return got;
    memcpy(&b, t.learns, sizeof b);
    if (b.shift) shift_sheet(out, b.shift);
    return got;
}
// Whether somebody still has to get the level of the setting.
static int off_level(u32 id)
{
    Talents t;
    Build b;
    if (read_component(id, 1, &t, sizeof t) != sizeof t) return 1;
    memcpy(&b, t.learns, sizeof b);
    if (b.version & BUILD_EXACT) return 0;
    if (b.shift == npc_shift) return npc_shift && b.state < BUILD_READY;
    return !(b.shift > npc_shift && t.level <= 1);
}

// Whether the moment `at` has passed. The times wrap around after 49 days.
static int passed(u32 now, u32 at) { return (i32)(now - at) >= 0; }

static int differs(const void *a, const void *b, int bytes)
{
    const u32 *x = a, *y = b;
    for (int i = 0; i < bytes / 4; i++) if (x[i] != y[i]) return 1;
    return 0;
}

typedef struct { int track, defenses, share, half, recover, wind, wind_companions, enemies, companions, window; } Options;

static int bit(const u32 *set, int f) { return f < 0 || (set[f >> 5] >> (f & 31) & 1); }
static int has(const Talents *t, int feat) { return t->has[feat >> 5] >> (feat & 31) & 1; }
static void put(u32 *set, int f) { set[f >> 5] |= 1u << (f & 31); }

// What the party knows about itself: the talents of others that help or that frighten enemies.
typedef struct {
    int damage, zeal, down, attack_of_others, damage_of_others, ac_of_others, cover;
    u32 cover_by, team_by, fame_by, share_by, lead_by;
    int share, network, standing;  // the features of officers and droid commanders, and how many others stand
    int fears;
    struct { float at[3]; int level, much; } fear[4];
} Party;

// ---------------------------------------------------------------- Who can learn what
static int kind_of(int class) { return class < CLASSES ? CLASS_KIND[class] : NO_KIND; }

// The rows of this mod in feat.2da and spells.2da, counted from the first one. The rules and the
// scripts of kjk use the same numbers in KOTOR II. In KOTOR I they do not: the numbers below `edge`
// are kept for the rows of KOTOR II there, so the rules see such a row after all the others. A
// script sees all of them one after the other, and then the rows that KOTOR II lends.
typedef struct { u16 first, last, rows, edge; } Block;
static Block block(int powers) { return powers ? (Block){row[ROW_MENU], row[ROW_LAST_POWER], MOD_POWERS, 282} : (Block){row[ROW_FEATS], row[ROW_LAST_FEAT], MOD_FEATS, 245}; }
static int moved(Block b) { return b.last - b.first == b.rows - 1 ? 0 : b.edge + b.rows - 1 - b.last; }  // how many of them the rules see at the end
static int rule_row(int powers, int k)
{
    Block b = block(powers);
    int m = moved(b);
    return !m || k < m ? b.first + k : b.edge + k - m;
}
static int script_row(int powers, int k)
{
    Block b = block(powers);
    int m = moved(b);
    return m ? b.edge - m + k : b.first + k;
}
static int place_of(int power)  // the place of a power of this mod, or -1
{
    Block b = block(1);
    int m = moved(b), at = power >= b.first ? power - b.first : m && power >= b.edge ? power - b.edge + m : -1;
    return at < b.rows && (!m || power < b.first || at < m) ? at : -1;
}
enum { ACT_AT = ROW_ACTS - ROW_MENU, TALENTS_AT = FIRST_NEW + 5 };  // the places of the first ability and the first new talent

// The row of something that a character can know, for the rules and for a script.
static int row_of(int f)
{
    const Need *n = &NEEDS[f];
    if (n->kept == 0) return rule_row(0, n->row < FIRST_NEW ? n->row : TALENTS_AT + n->row - FIRST_NEW);
    return n->kept == 1 ? rule_row(1, ACT_AT + n->row) : n->row;
}
static int script_of(int f)
{
    const Need *n = &NEEDS[f];
    if (n->kept == 0) return script_row(0, n->row < FIRST_NEW ? n->row : TALENTS_AT + n->row - FIRST_NEW);
    if (n->kept == 1) return script_row(1, ACT_AT + n->row);
#ifdef K1
    static const u8 LENT[] = {K1_LENT_FEATS}, LENT2[] = {K1_LENT_POWERS};
    int powers = n->kept == 3;
    const u8 *from = powers ? LENT2 : LENT;
    int count = powers ? sizeof LENT2 : sizeof LENT;
    for (int i = 0; i < count; i++) if (from[i] == n->row) return script_row(powers, powers ? MOD_POWERS : MOD_FEATS) + i;
#endif
    return n->row;
}
static int in_spells(int f) { return NEEDS[f].kept & 1; }
static int act_rule(int act) { return rule_row(1, ACT_AT + ACT_PLACE[act]); }
static int act_script(int act) { return script_row(1, ACT_AT + ACT_PLACE[act]); }
static int act_at(int place)  // the ability with a place among the powers of this mod, or -1
{
    if (place >= 0 && place < NUMBERS) return place < ACTS && ACT_PLACE[place] == place ? place : -1;
    for (int i = ACTS - 1; i >= 0 && ACT_PLACE[i] >= NUMBERS; i--) if (ACT_PLACE[i] == place) return i;
    return -1;
}

// ---------------------------------------------------------------- The career of a character
// The classes in their order: up to three that the sheet shows, and then those of the list that the
// party keeps together.
enum { MOST_PATH = 24 };
typedef struct { int count; u8 row[MOST_PATH], levels[MOST_PATH]; } Path;
// How far a feature of a class has grown: 1 at the second level, and up to 5.
#define RANK(kind) min(kinds[kind] / 2, 5)
static int name_of(u32 id)
{
    Talents t;
    return read_component(id, 1, &t, sizeof t) == sizeof t ? t.name : 0;
}
static int read_careers(u32 id, Careers *c)
{
    if (read_component(id, 2, c, sizeof *c) == sizeof *c) return 1;
    memset(c, 0, sizeof *c);
    return 0;
}
static void path_of(u32 id, const Sheet *sheet, int name, Path *p)
{
    Careers c;
    int rest = sheet->level;
    p->count = 0;
    for (int i = 0; i < 3; i++) if (sheet->classes[i] != 255) p->row[p->count] = sheet->classes[i], p->levels[p->count++] = sheet->levels[i], rest -= sheet->levels[i];
    if (sheet->classes[2] != 255 && name && read_careers(id, &c))
        for (int i = 0; i < c.count && p->count < MOST_PATH; i++) if (c.held[i].who == name) p->row[p->count] = c.held[i].row, p->levels[p->count++] = c.held[i].levels, rest -= c.held[i].levels;
    if (rest <= 0 || p->count >= MOST_PATH) return;
    // A companion who came with levels of its own has them in its last class.
    if (sheet->classes[2] == 255 && p->count) p->levels[p->count - 1] = (u8)(p->levels[p->count - 1] + rest);
    else p->row[p->count] = 255, p->levels[p->count++] = (u8)rest;
}
static void level_kinds(const Path *p, u8 *levels)
{
    memset(levels, 0, ALL_KINDS);
    for (int i = 0; i < p->count; i++) { int k = p->row[i] == 255 ? NO_KIND : kind_of(class_of(p->row[i])); if (k < ALL_KINDS) levels[k] = (u8)(levels[k] + p->levels[i]); }
}
// Writes the levels that a character got since the last time into the list. 1: the list has changed.
static int fix_careers(Careers *c, u32 id, int name, const Sheet *sheet)
{
    int hidden = sheet->level - sheet->levels[0] - sheet->levels[1] - sheet->levels[2], last = -1, sum = 0;
    for (int i = 0; i < c->count; i++) if (c->held[i].who == name) last = i, sum += c->held[i].levels;
    if (sheet->classes[2] == 255 || hidden < sum) {
        // Somebody who starts over has fewer levels, and the list starts over for him too.
        if (last < 0) return 0;
        int n = 0;
        for (int i = 0; i < c->count; i++) if (c->held[i].who != name) c->held[n++] = c->held[i];
        c->count = (u8)n;
        if (sheet->classes[2] == 255 || !hidden) return 1;
        last = -1, sum = 0;
    }
    if (hidden == sum) return 0;
    // The story of the games can make somebody a Jedi, and nobody tells this mod. Each of the three
    // classes has a feat that no other class gives.
    static const u8 SIGN[3] = {101, 88, 98};
    for (int k = 0; k < 3 && c->count < MOST_HELD; k++) {
        if (has_feat(id, SIGN[k]) != 1) continue;
        int held = 0;
        for (int i = 0; i < 3; i++) held |= sheet->classes[i] != 255 && class_of(sheet->classes[i]) == 3 + k;
        for (int i = 0; i < c->count; i++) held |= c->held[i].who == name && (c->held[i].row == 255 || class_of(c->held[i].row) == 3 + k);
        if (held) continue;
        Held h = {(u8)name, (u8)(3 + k), (u8)(hidden - sum)};
        c->held[c->count++] = h;
        return 1;
    }
    if (last >= 0) { c->held[last].levels = (u8)(c->held[last].levels + hidden - sum); return 1; }
    if (c->count >= MOST_HELD) return 0;
    Held h = {(u8)name, 255, (u8)(hidden - sum)};
    c->held[c->count++] = h;
    return 1;
}
static void keep_careers(const Careers *c, const Combatant *all, int count)
{
    for (int i = 0; i < count; i++) if (all[i].side & SIDE_PARTY) write_component(all[i].id, 2, c, sizeof *c);
}
// Everybody in the party has a copy of the list, and the newest one counts.
static void share_careers(const Combatant *all, int count)
{
    Careers best, c;
    int found = 0, missing = 0;
    memset(&best, 0, sizeof best);
    for (int i = 0; i < count; i++) {
        if (!(all[i].side & SIDE_PARTY)) continue;
        if (!read_careers(all[i].id, &c)) { missing = 1; continue; }
        if (found && c.change != best.change) missing = 1;
        if (!found || (i16)(c.change - best.change) > 0) best = c;
        found = 1;
    }
    int changed = 0;
    for (int i = 0; i < count; i++) {
        Sheet sheet;
        int name;
        if (!(all[i].side & SIDE_PARTY) || !(name = name_of(all[i].id)) || read_sheet(all[i].id, &sheet) < 0) continue;
        changed |= fix_careers(&best, all[i].id, name, &sheet);
    }
    if (changed) best.change++;
    if (changed || missing) keep_careers(&best, all, count);
}
// Whether a character has a row of classes.2da already. kjk gives nobody the same row twice.
static int holds(const Path *p, int k) { for (int i = 0; i < p->count; i++) if (p->row[i] == k) return 1; return 0; }
// The row for the next level in a class of the menu, or -1. It can be the one that the character has now.
static int row_for(const Path *p, int option)
{
    const Option *o = &OPTION[option];
    int last = p->count ? p->row[p->count - 1] : 255, unknown = holds(p, 255);
    if (last != 255 && option_of(class_of(last)) == option) return last;
#ifndef K1
    if (o->row != 255 && !unknown && !holds(p, o->row)) return o->row;
#else
    if (o->row < 9 && !unknown && !holds(p, o->row)) return o->row;
#endif
    for (int i = 0; i < OPTION_ROWS && o->own[i]; i++) {
        int k = row[ROW_NOBLE] + o->own[i] - 1;
        // Nobody knows which of the older rows the levels from before version 1.0 are in.
        if (!holds(p, k) && !(unknown && old_row(k))) return k;
    }
    return -1;
}

// The classes, their features and the points. A class gives a talent point at its first level and at
// every second level after that. A base class also gives a bonus feat at every second level.
static void talents_of(u32 id, const Sheet *sheet, u32 *known, Info *out)
{
    Path path;
    u8 levels[ALL_KINDS];
    path_of(id, sheet, name_of(id), &path);
    level_kinds(&path, levels);
    memset(out, 0, sizeof *out);
    int unknown = 0, last = path.count ? path.row[path.count - 1] : 255;
    // Everybody has the feats and talents of his classes, also those with no level yet.
    for (int i = 0; i < path.count; i++) {
        int class = path.row[i] == 255 ? CLASSES : class_of(path.row[i]), kind = kind_of(class), at = 0;
        if (kind >= ALL_KINDS) { unknown += path.levels[i]; continue; }
        if (!levels[kind]) continue;
        while (at < out->kinds && out->kind[at] != kind) at++;
        if (at == MOST_KINDS) { unknown += path.levels[i]; continue; }
        if (at == out->kinds) out->kind[at] = (u8)kind, out->levels[at] = levels[kind], out->kinds++;
        // What a row of the game gives by itself. The newer rows of this mod give nothing.
        if (old_row(path.row[i]))
            for (u32 g = 0; g < sizeof GIVEN / sizeof *GIVEN; g++)
                if (GIVEN[g].class == class && GIVEN[g].level <= path.levels[i]) out->given[(GIVEN[g].feat - FIRST_FEAT) >> 5] |= 1u << ((GIVEN[g].feat - FIRST_FEAT) & 31);
    }
    for (int i = 0; i < out->kinds; i++) {
        int k = out->kind[i], n = out->levels[i];
        out->slots[i] = (u8)(k == KIND_CRIME_LORD ? n : (n + 1) / 2);  // Crime Lords learn a talent at every level
        out->bonus[i] = (u8)(k < BASE_KINDS ? n / 2 : 0);
    }
    for (u32 g = 0; g < sizeof GRANTS / sizeof *GRANTS; g++) if (levels[GRANTS[g].kind] >= GRANTS[g].level) put(known, GRANTS[g].feature);
    memcpy(out->has, known, sizeof out->has);
    out->general = (u8)(out->kinds ? (unknown + 1) / 2 : 0), out->level = sheet->level, out->bab = (u8)min(sheet->bab, 255), out->droid = sheet->race == 5;
    memcpy(out->score, sheet->abilities, 6);
    out->good_evil = sheet->good_evil;
    out->last = (u8)(last == 255 ? NOBODY : option_of(class_of(last))), out->last_kind = (u8)(last == 255 ? NO_KIND : kind_of(class_of(last)));

    // Any feat at the first level of the character and at every third. Each Force Training gives one
    // Force power, and one more for each point of the Wisdom modifier.
    int feats = 1 + sheet->level / 3 + unknown / 2, powers = 0;
    for (int f = F_FT1; f <= F_FT6; f++) if (bit(known, f)) powers += 1 + max(sheet->mods[4], 0);
    // What the character had before this mod counted.
    if (row[ROW_ACTS] != 65535)
        for (int i = 0; i < 10; i++)
            if (i != 4 && has_power(id, rule_row(1, ACT_AT + NUMBERS + i)) == 1) { if (i < 5) feats += 1 << i; else powers += 1 << (i - 5); }
    out->feats = (u8)min(feats, 200), out->powers = (u8)min(powers, 200);
}
// Which classes have no row left (the menu needs to know).
static void find_full(u32 id, const Sheet *sheet, Info *out)
{
    Path path;
    path_of(id, sheet, name_of(id), &path);
    for (int i = 0; i < OPTIONS; i++) if (row_for(&path, i) < 0) out->full[i >> 5] |= 1u << (i & 31);
}
// The first time: feats and powers that the character already has beyond what its level gives cost
// nothing. They are kept as the bits of two numbers.
static void start_script(u32 who, u32 target, int power, float x, float y, float z);
static int count_first(u32 id, const Info *who)
{
    if (row[ROW_ACTS] == 65535 || has_power(id, rule_row(1, ACT_AT + NUMBERS + 11)) != 0) return 0;
    Points p = feats_of(who);
    Owned o;
    owned_by(&o, &p, who, 1);
    int feats = min(max(o.used - p.general, 0), 15), powers = -who->powers;
    for (int f = 0; f < ENTRIES; f++) if (is_power(f) && knows_of(who, f)) powers++;
    powers = min(max(powers, 0), 31);
    start_script(id, NO_ID, ROW_DO, 7 /* DO_COUNT */, (float)script_row(1, ACT_AT + NUMBERS), (float)(feats | powers << 5 | 1 << 11));
    return 1;
}
// The forms of the lightsaber that KOTOR II gives a Jedi at the levels 6 to 9 of its own Jedi classes.
// The classes of this mod count here too.
static int next_form(u32 id, const Info *who)
{
#ifndef K1
    static const u16 FORMS[4] = {258, 259, 260, 265};
    int n = 0;
    for (int i = 0; i < who->kinds; i++) if (feels(who->kind[i]) && who->kind[i] != KIND_FORCE_ADEPT && who->kind[i] != KIND_FORCE_DISCIPLE) n += who->levels[i];
    if (level_of(who, KIND_JEDI)) for (int i = 0; i < 4 && n >= 6 + i; i++) if (has_power(id, FORMS[i]) == 0) return FORMS[i];
#endif
    return 0;
}

static void known_feats(u32 id, u32 *into)
{
    for (int i = 0; i < KNOWN32; i++) into[i] = 0;
    if (row[ROW_FEATS] == 65535 || row[ROW_LAST_FEAT] == 65535 || row[ROW_MENU] == 65535 || row[ROW_LAST_POWER] == 65535) return;
    for (int f = 0; f < ENTRIES; f++) if (!is_feature(f) && (in_spells(f) ? has_power(id, row_of(f)) : has_feat(id, row_of(f))) == 1) put(into, f);
}

// ---------------------------------------------------------------- Scripts
// Starts a script of this mod: a power that costs nothing, at a place that carries numbers.
enum { DO_SPEED = 1, DO_HIDE, DO_SKILLS, DO_SLOW, DO_HURT, DO_DARK, DO_COUNT, DO_HURT_ALL, DO_ROOT, DO_NAME, DO_CLASS, DO_TELL, DO_WHO, DO_GROW, DO_SPAWN, DO_FORCE, DO_LEVEL, DO_GEAR, DO_WORN };
static void start_script(u32 who, u32 target, int power, float x, float y, float z)
{
    CastPower p;
    if (row[power] == 65535) return;
    memset(&p, 0, sizeof p);
    p.kind = CAST_POWER, p.flags = CAST_FREE | CAST_AT;
    p.caster = who, p.target = target, p.spell = row[power];
    p.at[0] = x, p.at[1] = y, p.at[2] = z;
    emit_sim_cmd(&p, sizeof p);
}

// Vitality for a number of levels more or less than the game gave. The script remembers on the character
// what it did, in six booleans, so doing it again changes nothing.
#ifdef K1
enum { LEVEL_BITS = 80 };   // before those of keep_force in src/force.h
#else
enum { LEVEL_BITS = 144 };
#endif
static void shift_vitality(u32 id, int level, int shift) { start_script(id, NO_ID, ROW_DO, DO_LEVEL, (float)level, (float)(LEVEL_BITS * 100 + 50 + shift)); }
static int part_of(int a, int b) { return (a < 0 ? a - b / 2 : a + b / 2) / b; }  // rounded

static float square(float a) { return a * a; }
static float apart(const float *a, const float *b) { return square(a[0] - b[0]) + square(a[1] - b[1]) + square(a[2] - b[2]); }
// The sine, well enough to tell what is in front.
static float sin_of(float x)
{
    while (x > 3.14159265f) x -= 6.2831853f;
    while (x < -3.14159265f) x += 6.2831853f;
    float y = 1.27323954f * x - 0.405284735f * x * (x < 0 ? -x : x);
    return 0.225f * (y * (y < 0 ? -y : y) - y) + y;
}
static float cos_of(float x) { return sin_of(x + 1.5707963f); }
static int near(const float *a, const float *b, float meters) { return apart(a, b) <= square(meters); }

// ---------------------------------------------------------------- The classes of the others
// Everybody whom the player does not lead gets classes, talents, feats and powers when the rules see
// them for the first time. Nothing depends on the files of the character, so this also works for
// characters of other mods. override/sge_do.nss says what the tag and the name tell (HINT_*).
enum { HINT_BEAST = 62, HINT_THING = 63, HINT_KIND = 63, HINT_BOSS = 64 };
enum { FITS_MELEE = 1, FITS_RANGED = 2 };
static int strikes(int move) { return move >= MV_CRIT && move <= MV_LEAP; }
static u32 mix(u32 x) { x ^= x >> 15, x *= 2246822519u, x ^= x >> 13, x *= 3266489917u; return x ^ x >> 16; }

// Whether something is of use with a weapon: 0 for no.
static int fits(int f, int weapon)
{
    int tree = NEEDS[f].tree, melee = weapon != BLASTER;
    switch (f) {
    case F_GUN_CLUB: case F_KEEN_SHOT: case F_SNIPING_ASSASSIN: return !melee;
    case F_MELEE_SMASH: case F_STUNNING_STRIKE: return melee;
    case F_EXPERT_GRAPPLER: return weapon == FISTS;
    case F_NOBLE_FENCING: case F_DEMORALIZING_DEFENSE: case F_PERSONAL_AFFRONT: return melee;
    case F_WEAPON_SPECIALIZATION: return weapon != SABER;
    }
    if (tree == NEEDS[F_DEBILITATING_SHOT].tree) return !melee;
    if (NEEDS[f].act != 255) {
        const Act *k = &ACT[NEEDS[f].act];
        if (k->saber && weapon != SABER) return 0;
        if (k->move == MV_SHOT || k->move == MV_SHOT2 || k->move == MV_BURST) return !melee;
        if (is_talent(f) && strikes(k->move)) return melee;
    }
    for (u32 i = 0; i < sizeof PASSIVES / sizeof *PASSIVES; i++) {
        if (PASSIVES[i].feat != f) continue;
        if (PASSIVES[i].when == C_RANGED) return !melee;
        if (PASSIVES[i].when == C_MELEE) return melee;
        if (PASSIVES[i].when == C_FISTS) return weapon == FISTS;
        if (PASSIVES[i].when == C_SABER || PASSIVES[i].when == C_ONE_SABER) return weapon == SABER;
    }
    return 1;
}
// Takes some things from a list. The first look leaves out every third thing, so that two
// characters of the same class are not the same.
static void choose(Talents *t, const u16 *list, int n, int want, int weapon, int level, u32 *seed, int *acts)
{
    for (int look = 0; look < 2 && want > 0; look++)
        for (int i = 0; i < n && want > 0; i++) {
            const Need *need = &NEEDS[list[i]];
            *seed = mix(*seed + 1);
            if (has(t, list[i]) || need->level > level || (!look && *seed % 3 == 0)) continue;
            // What the game itself gives is not asked for: the game has its own way to equip its people.
            if ((need->first >= 0 && need->first < FEATS && !has(t, need->first)) || (need->second >= 0 && need->second < FEATS && !has(t, need->second))) continue;
            if ((need->act != 255 && *acts <= 0) || !fits(list[i], weapon)) continue;
            if (need->act != 255) --*acts;
            put(t->has, list[i]), want--;
        }
}
#define CHOOSE(list, want) choose(t, list, (int)(sizeof list / sizeof *list), want, weapon, b->heroic, &seed, &acts)

// The lists of npc.h are short, so whoever learns as much as the player goes on with everything else
// that is of use in a fight. kjk keeps the memory from after init_post_load, so this is found only once.
enum { USE_MELEE = 1, USE_RANGED = 2, USE_FISTS = 4, USE_SABER = 8, USE_TWO = 16, USE_FORCE = 32, USE_DARK = 64, USE_LIGHT = 128 };
static u8 uses[FEATS];
static void find_uses(void)
{
    // What only helps with skills, travel or somebody of the party, or belongs to one army.
    static const u16 NOT[] = {F_CLEAR_MIND, F_MASTER_NEGOTIATOR, F_FORCE_PERSUASION, F_LONG_STRIDE, F_SUREFOOTED, F_INSPIRE_ZEAL, F_COVER_FIRE, F_DISTANT_COMMAND, F_HEALING_BOOST, F_FLEET_FOOTED, F_EXPERT_TRACKER,
        F_FORCE_OF_PERSONALITY, F_FORCE_BOON, F_FT1, F_FT2, F_FT3, F_FT4, F_FT5, F_FT6, F_REBEL_TRAINING, F_REPUBLIC_TRAINING, F_SITH_TRAINING, F_MANDALORIAN_TRAINING, F_SEPARATIST_TRAINING, F_OFFICER_TRAINING, F_LEADER_OF_DROIDS};
    static const struct { u16 feat; u8 only; } GROUPS[] = {  // the whole tree or group of a talent, feat or power
        {F_BLOCK, USE_SABER}, {F_GREATER_FOCUS_SABER, USE_SABER}, {F_JUYO, USE_SABER}, {F_SABER_SWARM, USE_SABER}, {F_BARRIER_OF_BLADES, USE_SABER},
        {F_CLEAVE, USE_MELEE}, {F_RAPID_STRIKE, USE_MELEE}, {F_MELEE_DEFENSE, USE_MELEE}, {F_HOBBLING_STRIKE, USE_MELEE}, {F_POWERFUL_CHARGE, USE_MELEE}, {F_MARTIAL_ARTS_1, USE_FISTS}, {F_PIN, USE_FISTS},
        {F_QUICK_DRAW, USE_RANGED}, {F_SNIPER, USE_RANGED}, {F_POINT_BLANK_SHOT, USE_RANGED}, {F_BURST_FIRE, USE_RANGED}, {F_DEBILITATING_SHOT, USE_RANGED},
        {F_POWER_DARK_SIDE, USE_DARK}, {F_CHANNEL_ANGER, USE_DARK}, {F_DARK_HEALING, USE_DARK}, {F_HATRED, USE_DARK}, {F_LIGHTNING_BURST, USE_DARK}, {F_CORRUPTION, USE_DARK}, {F_DARK_RAGE, USE_DARK},
        {F_DARK_SIDE_SCOURGE, USE_LIGHT}, {F_FOCUSED_ATTACK, USE_LIGHT}, {F_GUARDIAN_SPIRIT, USE_LIGHT}, {F_ENLIGHTEN, USE_LIGHT}, {F_STRONG_IN_THE_FORCE, USE_FORCE},
    };
    u8 only[TREES];
    memset(only, 0, sizeof only), memset(uses, 0, sizeof uses);
    for (u32 i = 0; i < sizeof GROUPS / sizeof *GROUPS; i++) only[NEEDS[GROUPS[i].feat].tree] = GROUPS[i].only;
    for (int f = 0; f < FEATS; f++) {
        int o = only[NEEDS[f].tree], weapon = o & 15 ? o & 15 : 15;
        if (o == USE_MELEE) weapon = USE_MELEE | USE_FISTS | USE_SABER;
        uses[f] = (u8)(weapon | (o & ~15));
    }
    // A skill or some money is of no use here, except when the talent does something else, too.
    for (u32 i = 0; i < sizeof ONCES / sizeof *ONCES; i++) uses[ONCES[i].feat] |= USE_TWO;
    for (u32 i = 0; i < sizeof PASSIVES / sizeof *PASSIVES; i++) uses[PASSIVES[i].feat] &= (u8)~USE_TWO;
    for (int f = 0; f < FEATS; f++) if (uses[f] & USE_TWO) uses[f] = 0;
    for (u32 i = 0; i < sizeof PASSIVES / sizeof *PASSIVES; i++) {
        int w = PASSIVES[i].when, f = PASSIVES[i].feat;
        int with = w == C_RANGED ? USE_RANGED : w == C_MELEE ? USE_MELEE | USE_FISTS | USE_SABER : w == C_FISTS ? USE_FISTS : w == C_SABER || w == C_ONE_SABER ? USE_SABER : 15;
        uses[f] = (u8)((uses[f] & (with | ~15)) | (w == C_TWO_WEAPONS ? USE_TWO : 0));
    }
    for (int n = 0; n < ACTS; n++) {
        const Act *k = &ACT[n];
        if (k->feat >= FEATS) continue;
        // The same abilities that act_alone leaves out for an enemy.
        if (k->kind == K_ALLY || (k->kind == K_SELF && !k->blows && !k->alone && (k->special == S_SKILLS || k->special == S_CALM || k->special == S_FORCE))) uses[k->feat] = 0;
        else if (k->saber) uses[k->feat] &= (u8)~(USE_MELEE | USE_RANGED | USE_FISTS);
        else if (k->move == MV_SHOT || k->move == MV_SHOT2 || k->move == MV_BURST) uses[k->feat] &= (u8)~(USE_MELEE | USE_FISTS | USE_SABER);
        else if (strikes(k->move)) uses[k->feat] &= (u8)~USE_RANGED;
    }
    for (u32 i = 0; i < sizeof NOT / sizeof *NOT; i++) uses[NOT[i]] = 0;
}
// Fills up from everything: the talents of a class, or any feat (POOL_FEATS) or power (POOL_POWERS).
enum { POOL_FEATS = 100, POOL_POWERS };
static void choose_more(Talents *t, int pool, int want, int able, int level, u32 *seed, int *acts)
{
    // Another look finds what needs something that the last one has taken.
    for (int before = want + 1; want > 0 && want < before;) {
        before = want;
        *seed = mix(*seed + 1);
        for (int i = 0, f = (int)(*seed % FEATS); i < FEATS && want > 0; i++, f = f + 1 < FEATS ? f + 1 : 0) {
            int u = uses[f];
            if (!(u & able & 15) || (u & ~able & ~15)) continue;
            const Need *need = &NEEDS[f];
            if (pool == POOL_FEATS ? !is_feat(f) : pool == POOL_POWERS ? !is_power(f) : !is_talent(f) || !((TREE_CLASSES[need->tree] >> pool & 1) || (TREE_FORCE[need->tree] && able & USE_FORCE))) continue;
            if (has(t, f) || need->level > level || (need->act != 255 && *acts <= 0)) continue;
            if ((need->first >= 0 && need->first < FEATS && !has(t, need->first)) || (need->second >= 0 && need->second < FEATS && !has(t, need->second))) continue;
            if (need->act != 255) --*acts;
            put(t->has, f), want--;
        }
    }
}
static int count_of(const Talents *t, int pool)
{
    int n = 0;
    for (int f = 0; f < FEATS; f++) {
        if (!t->has[f >> 5]) { f |= 31; continue; }
        if (has(t, f) && (pool == POOL_FEATS ? is_feat(f) : pool == POOL_POWERS ? is_power(f) : is_talent(f))) n++;
    }
    return n;
}

// The class before a prestige class.
static int base_of(int kind)
{
    switch (kind) {
    case KIND_BOUNTY_HUNTER: case KIND_INFILTRATOR: case KIND_PATHFINDER: case KIND_ENFORCER: case KIND_VANGUARD: return KIND_SCOUT;
    case KIND_CRIME_LORD: case KIND_GUNSLINGER: case KIND_ASSASSIN: case KIND_OUTLAW: case KIND_MASTER_PRIVATEER: case KIND_CHARLATAN: return KIND_SCOUNDREL;
    case KIND_OFFICER: case KIND_CORPORATE_AGENT: case KIND_MELEE_DUELIST: case KIND_MEDIC: return KIND_NOBLE;
    case KIND_SABOTEUR: case KIND_MILITARY_ENGINEER: case KIND_IMPROVISER: case KIND_INDEPENDENT_DROID: case KIND_DROID_COMMANDER: return KIND_TECH;
    }
    return feels(kind) ? KIND_JEDI : KIND_SOLDIER;
}
// Somebody with such a class is more than one of many, also as a minion of the game.
static int is_special(int kind)
{
    return kind != NO_KIND && kind != KIND_ELITE_TROOPER && kind != KIND_VANGUARD && kind != KIND_OUTLAW && kind != KIND_ENFORCER && kind != KIND_PATHFINDER && kind != KIND_MILITARY_ENGINEER;
}
static void build(Talents *t, Build *b, const Combatant *c, const Actor *a, const Sheet *sheet, int hard)
{
    int weapon = sheet->weapons[0].flags & 1 ? sheet->weapons[0].delivery : FISTS, first = NO_KIND, minion = 0, most = 0;
    u32 seed = mix(c->id * 2654435761u + sheet->level - b->shift);  // the same choices at another level, as far as it allows them
    for (int i = 0; i < 3; i++) {
        int class = sheet->classes[i] == 255 ? CLASSES : class_of(sheet->classes[i]);
        if (class == MINION) minion += sheet->levels[i];
        else if (class < CLASSES && sheet->levels[i] > most) first = CLASS_KIND[class], most = sheet->levels[i];
    }
    int hint = b->hint ? b->hint - 1 & HINT_KIND : 0, next = hint && hint <= ALL_KINDS ? hint - 1 : NO_KIND;
    b->boss = b->hint && b->hint - 1 & HINT_BOSS ? 1 : 0;
    b->state = BUILD_READY, b->version = (u8)(BUILD_VERSION | (b->version & BUILD_EXACT));
    memset(b->kind, 255, sizeof b->kind), memset(b->levels, 0, sizeof b->levels);
    memset(t->has, 0, sizeof t->has);
    b->heroic = (u8)max(sheet->level - minion, 0);
    // Animals, turrets and mines keep the general rules and have no class.
    if (hint >= HINT_BEAST) return;
    // A minion is somebody without a name. A third of its levels count, or all of them if it is something special.
    if (minion) b->heroic = (u8)(sheet->level - (b->boss || is_special(next) ? 0 : minion - minion / (hard ? 2 : 3)));
    int level = max(b->heroic, 1), droid = sheet->race == 5, dark = sheet->good_evil < 40 || (c->side & SIDE_HOSTILE && sheet->good_evil <= 60);
    b->heroic = (u8)level;
    // KOTOR I also makes some of its thugs Jedi, so without a lightsaber the Force has to show.
    int force = !droid && (weapon == SABER || (first != NO_KIND && feels(first) && (a->max_fp > 0 || next == NO_KIND) && (weapon == FISTS || a->max_fp > 0)));
    if (next != NO_KIND && !feels(next) && weapon != SABER) force = 0;
    // Bosses learn as much as a player of their level, and elites a little less: those with the Force,
    // with a class that is not for common people, or whom the game itself does not call minions. All others
    // are common people, and have half the talents if all of their levels count.
    int rank = b->boss ? 2 : force || is_special(next) || (!minion && next == NO_KIND) ? 1 : 0;
    int last = NO_KIND;  // a third class, from level 13 on
    if (force || (next != NO_KIND && feels(next) && !droid)) {
        int highest = next == KIND_JEDI_MASTER || next == KIND_SITH_LORD || b->boss || seed >> 8 & 1 || first == KIND_JEDI_MASTER || first == KIND_SITH_LORD;
        if (next != KIND_FORCE_ADEPT) next = dark ? KIND_SITH_APPRENTICE : KIND_JEDI_KNIGHT, last = highest ? dark ? KIND_SITH_LORD : KIND_JEDI_MASTER : NO_KIND;
        first = KIND_JEDI, force = 1;
    } else if (next < BASE_KINDS) first = next, next = NO_KIND;
    else if (next != NO_KIND && (first == NO_KIND || first >= BASE_KINDS || feels(first))) first = base_of(next);
    if (first == NO_KIND || first >= BASE_KINDS || (first == KIND_JEDI && !force)) first = droid ? KIND_TECH : seed >> 4 & 3 ? KIND_SOLDIER : KIND_SCOUNDREL;
    if (next == NO_KIND) {
        static const u8 NEXT[6][4] = {
            {KIND_ELITE_TROOPER, KIND_VANGUARD, KIND_ELITE_TROOPER, KIND_BOUNTY_HUNTER}, {KIND_GLADIATOR, KIND_ELITE_TROOPER, KIND_GLADIATOR, KIND_MARTIAL_ARTS_MASTER},
            {KIND_BOUNTY_HUNTER, KIND_GUNSLINGER, KIND_PATHFINDER, KIND_VANGUARD}, {KIND_ASSASSIN, KIND_ENFORCER, KIND_INFILTRATOR, KIND_BOUNTY_HUNTER},
            {KIND_GUNSLINGER, KIND_OUTLAW, KIND_MASTER_PRIVATEER, KIND_GUNSLINGER}, {KIND_ASSASSIN, KIND_OUTLAW, KIND_MELEE_DUELIST, KIND_ASSASSIN},
        };
        int melee = weapon != BLASTER, r = seed >> 12 & 3;
        if (droid) next = KIND_INDEPENDENT_DROID;
        else if (first == KIND_NOBLE) next = r ? KIND_OFFICER : KIND_CRIME_LORD;
        else if (first == KIND_TECH) next = r & 1 ? KIND_SABOTEUR : KIND_MILITARY_ENGINEER;
        else if (weapon == FISTS && first == KIND_SOLDIER) next = KIND_MARTIAL_ARTS_MASTER;
        else next = NEXT[(first == KIND_SCOUT ? 2 : first == KIND_SCOUNDREL ? 4 : 0) + melee][r];
    }
    // Seven levels come before a prestige class, and twelve before the highest classes of the Force.
    b->kind[0] = (u8)first, b->levels[0] = (u8)level;
    if (level > 7) {
        int second = min(level - 7, last != NO_KIND ? 5 : 10), third = last != NO_KIND ? min(level - 7 - second, 10) : 0;
        b->kind[1] = (u8)next, b->levels[1] = (u8)second;
        if (third) b->kind[2] = (u8)last, b->levels[2] = (u8)third;
        b->levels[0] = (u8)(level - second - third);
    }
    static const u8 MOST_ACTS[3] = {3, 6, 10};
    int acts = MOST_ACTS[rank] + (hard ? 2 : 0), talents = 0;
    int able = (weapon == BLASTER ? USE_RANGED : weapon == FISTS ? USE_FISTS : weapon == SABER ? USE_SABER : USE_MELEE) | (sheet->weapons[1].flags & 1 ? USE_TWO : 0) | (force ? USE_FORCE : 0) | (dark ? USE_DARK : USE_LIGHT);
    // The last class first, because it is what the character is about.
    for (int i = 2; i >= 0; i--) {
        int k = b->kind[i];
        if (k == NO_KIND) continue;
        for (u32 g = 0; g < sizeof GRANTS / sizeof *GRANTS; g++) if (GRANTS[g].kind == k && GRANTS[g].level <= b->levels[i]) put(t->has, GRANTS[g].feature);
        // As in talents_of: a talent at every other level of a class.
        int want = k == KIND_CRIME_LORD && rank ? b->levels[i] : (b->levels[i] + 1) / 2;
        if (!rank && !minion) want = (want + 1) / 2;
        talents += want;
        if (rank == 1 && !i) want = max(want - talents / 6, 0), talents -= talents / 6;
        choose(t, NPC_TALENTS + NPC_AT[k], NPC_COUNT[k], want, weapon, level, &seed, &acts);
    }
    // What the short lists did not have: first from the class that the character is about.
    for (int i = 2; i >= 0 && rank; i--) if (b->kind[i] != NO_KIND) choose_more(t, b->kind[i], talents - count_of(t, 0), able, level, &seed, &acts);
    // A player has a feat at the first level and every third, and one for every two levels in the first class.
    // Each Force Training costs one of them and gives a power, and one more for each point of the Wisdom modifier.
    int feats = 1 + level / 4, powers = min(1 + level / 5, 4);
    if (rank) {
        int trained = force && a->max_fp > 0 ? min(1 + level / 5, 6) : 0, all = 1 + level / 3 + b->levels[0] / 2 - trained, learned = min(trained * (1 + max(sheet->mods[4], 0)), 10);
        if (rank == 1) all -= all / 5, learned -= learned / 4;
        // Technicians have few talents for a fight, so more feats take the place of the others.
        feats = max(all, feats) + max(talents - count_of(t, 0), 0), powers = max(learned, powers);
    }
    feats += hard;
    if (weapon == BLASTER) CHOOSE(NPC_RANGED_FEATS, feats);
    else if (weapon == SABER) CHOOSE(NPC_SABER_FEATS, feats);
    else if (weapon == FISTS) CHOOSE(NPC_FIST_FEATS, feats);
    else CHOOSE(NPC_MELEE_FEATS, feats);
    if (rank) choose_more(t, POOL_FEATS, feats - count_of(t, POOL_FEATS), able, level, &seed, &acts);
    if (force && a->max_fp > 0) {
        acts = max(acts, powers);
        if (dark) CHOOSE(NPC_DARK_POWERS, powers); else CHOOSE(NPC_LIGHT_POWERS, powers);
        if (rank) choose_more(t, POOL_POWERS, powers - count_of(t, POOL_POWERS), able, level, &seed, &acts);
    }
}
// How much vitality the classes add. The game gave some for the class that the character had before.
static int more_vitality(const Build *b, const Actor *a, int hard)
{
    if (b->kind[0] == NO_KIND) return 0;
    int more = 0;
    for (int i = 1; i < 3; i++) if (b->kind[i] != NO_KIND) more += b->levels[i] * max(KIND_VITALITY[b->kind[i]] - KIND_VITALITY[b->kind[0]], 0);
    int percent = (b->levels[1] ? hard ? 25 : 10 : hard ? 10 : 0) + (b->boss ? hard ? 30 : 15 : 0);
    return min(more + a->max_hp / 100 * percent / 100, 400);
}

static int half_max(const Actor *a) { return a->hp * 2 <= a->max_hp; }

static int catch_wind(Saga *s, const Talents *t, const Actor *a, const Sheet *sheet, u32 now, int minutes)
{
    if (!(half_max(a) || (has(t, F_VITALITY_SURGE) && a->hp < a->max_hp)) || a->hp <= 0 || !passed(now, s->wind_at)) return 0;
    int points = max(a->max_hp / 100 / 4, sheet->abilities[2]);
    points += points * (50 * has(t, F_FORCE_RECOVERY) + 25 * has(t, F_FAST_SURGE) + 50 * has(t, F_IMPETUOUS_MOVE)) / 100;
    s->heal = (u16)min(points * 10, 60000);
    s->wind_at = now + (u32)minutes * 60000 / (u32)(1 + has(t, F_EXTRA_SECOND_WIND) + has(t, F_TOUGH_AS_NAILS) + has(t, F_UNSTOPPABLE_COMBATANT));
    if (has(t, F_RECOVERING_SURGE) && s->step) s->step--;
    return 1;
}

// ---------------------------------------------------------------- What the player gets to see
static u32 seat_of;
static struct { Notice n; Flashes f; } flashes;
static struct { Notice n; Live l; } live;
static struct { Notice n; Rolls r; } rolls;
static struct { Notice n; Fighter f; } noted;
static u32 note_id = NO_ID;  // whom this pulse tells about
static void send(Notice *n, int tag, int len)
{
    n->kind = NOTICE, n->seat = (u8)seat_of, n->tag = (u16)tag, n->len = (u16)len;
    emit_sim_cmd(n, (int)sizeof *n + len);
}
// Something happened to somebody: a talent did it, or one of X_*.
static void flash(u32 who, u32 by, int feat, int what)
{
    for (u32 i = 0; i < flashes.f.count; i++) if (flashes.f.flash[i].who == who && flashes.f.flash[i].feat == feat) return;
    if (flashes.f.count >= MOST_FLASHES) return;
    Flash x = {who, by, (u16)feat, (u8)what, 0};
    flashes.f.flash[flashes.f.count++] = x;
}
// A roll of this mod, for the report of the fight.
static void rolled(u32 by, u32 target, int feat, int will, int d20, int bonus, int against, int outcome, int damage, int dice)
{
    if (rolls.r.count >= MOST_ROLLS) return;
    Roll x = {by, target, (u16)feat, (i16)bonus, (i16)against, (i16)damage, (u8)d20, (u8)will, (u8)outcome, (u8)min(dice, 255)};
    rolls.r.roll[rolls.r.count++] = x;
}
// Remembers what changed the attack and the damage since the last call, for the same report.
static struct { int on, attack, damage; } noting;
static void note(int feat, int attack, int damage)
{
    int a = attack - noting.attack, d = damage - noting.damage;
    noting.attack = attack, noting.damage = damage;
    if ((!a && !d) || noted.f.count >= MOST_PARTS) return;
    Part x = {(u16)feat, (i8)max(min(a, 100), -100), (i8)max(min(d, 100), -100)};
    noted.f.part[noted.f.count++] = x;
}
#define NOTE(feat) do { if (noting.on) note(feat, attack, damage); } while (0)
// The same for the defenses, only while the report asks for the build of somebody (TAG_BUILD).
static struct { int on, ac, save, tougher; } looking;
static struct { Notice n; Body b; } shape;
static void look(int feat, int ac, int save, int tougher)
{
    int d = ac - looking.ac, v = save - looking.save, m = tougher - looking.tougher;
    looking.ac = ac, looking.save = save, looking.tougher = tougher;
    if (!d && !v && !m) return;
    Detail *x = 0;
    for (int i = 0; i < shape.b.count; i++) if (shape.b.detail[i].feat == feat) x = &shape.b.detail[i];
    if (!x) {
        // More than there is room for: the last line is for all the rest.
        if (shape.b.count == MOST_DETAILS) x = &shape.b.detail[MOST_DETAILS - 1], x->feat = WHY_REST;
        else x = &shape.b.detail[shape.b.count++], x->feat = (u16)feat;
    }
    x->ac = (i8)(x->ac + d), x->save = (i8)(x->save + v), x->threshold = (i8)(x->threshold + m);
}
#define LOOK(feat) do { if (looking.on) look(feat, ac, save, tougher); } while (0)
// The same in the middle of a hit, where nobody can be told. The next pulse does it.
static void flare(Talents *t, int feat)
{
    for (int i = 0; i < FLARES; i++) {
        if (t->flare[i] == feat + 1) return;
        if (!t->flare[i]) { t->flare[i] = (u16)(feat + 1); return; }
    }
}

// ---------------------------------------------------------------- Changes that end after some time
static void add_buff(Talents *t, int act, u32 now, int seconds, int ac, int attack, int save, int damage)
{
    int slot = -1;
    for (int i = 0; i < BUFFS; i++) if (t->buff_of[i] == act + 1) slot = i;
    for (int i = 0; i < BUFFS && slot < 0; i++) if (!t->buff_of[i]) slot = i;
    if (slot < 0) {
        slot = 0;
        for (int i = 1; i < BUFFS; i++) if (!passed(t->buff[i].until, t->buff[slot].until)) slot = i;
    }
    Buff b = {now + (u32)seconds * 1000, (i8)ac, (i8)attack, (i8)save, (i8)damage};
    t->buff[slot] = b;
    t->buff_of[slot] = (u8)(act + 1);
}
enum { BY_FAVOR = 200, BY_SHIEN, BY_DJEM_SO, BY_WARRIOR, BY_FEAR, BY_SLOW, BY_HOLD, BY_COVER, BY_SURGE };
static int feat_of(int buff_of)
{
    static const u16 OTHERS[9] = {F_FORTUNES_FAVOR, F_SHIEN, F_DJEM_SO, F_STELLAR_WARRIOR, F_WEAKEN_RESOLVE, F_CRIPPLING_STRIKE, F_LINGERING_DEBILITATION, F_FORTIFYING_RECOVERY, F_AGGRESSIVE_SURGE};
    return buff_of > BY_FAVOR ? OTHERS[buff_of - 1 - BY_FAVOR] : ACT[buff_of - 1].feat;
}
static int seconds_to(u32 now, u32 until) { return passed(now, until) ? 0 : min((int)((until - now + 999) / 1000), 254); }

// Whether something that runs hurts the one who has it.
static int is_bad(const Buff *b, int feat, int act)
{
    if (b->ac + b->attack + b->save + b->damage < 0) return 1;
    if (act < ACTS) return ACT[act].kind == K_ENEMY || (ACT[act].kind == K_ENEMIES && ACT[act].special != S_DRAW);
    return feat == F_CRIPPLING_STRIKE || feat == F_LINGERING_DEBILITATION || feat == F_WEAKEN_RESOLVE;
}
static void show(u32 who, int feat, int seconds, int bad)
{
    if (live.l.count >= MOST_RUNS || !seconds) return;
    Runs x = {who, (u16)feat, (u8)seconds, (u8)bad};
    live.l.runs[live.l.count++] = x;
}
static void show_all(u32 who, const Talents *t, const Saga *s, u32 now)
{
    for (int i = 0; i < BUFFS; i++)
        if (t->buff_of[i]) show(who, feat_of(t->buff_of[i]), seconds_to(now, t->buff[i].until), is_bad(&t->buff[i], feat_of(t->buff_of[i]), t->buff_of[i] - 1));
    show(who, X_OPEN, seconds_to(now, t->open_until), 1);
    if (s->heal > 50) show(who, X_WIND, 1, 0);
}

// ---------------------------------------------------------------- Abilities
// How many seconds an ability still needs, 0 when it is ready.
static int waits(const Talents *t, int act, u32 now)
{
    for (int i = 0; i < WAITS; i++)
        if (t->wait[i] >> 24 == (u32)act + 1) return max((int)(t->wait[i] & 0xFFFFFF) - (int)(now / 1000), 0);
    return 0;
}
static void set_wait(Talents *t, int act, u32 now, int seconds)
{
    int slot = 0;
    for (int i = 0; i < WAITS; i++) {
        if (t->wait[i] >> 24 == (u32)act + 1) { slot = i; break; }
        if ((t->wait[i] & 0xFFFFFF) < (t->wait[slot] & 0xFFFFFF)) slot = i;
    }
    t->wait[slot] = (u32)(act + 1) << 24 | ((now / 1000 + (u32)seconds) & 0xFFFFFF);
}

static int check_total;  // the last Use the Force check, which the next message shows
static void say_feat(u32 who, const Combatant *all, int count, int feat, int what, int seconds)
{
    struct { Notice n; Said said; } tell;
    for (int i = 0; i < count; i++) if (all[i].id == who && !(all[i].side & SIDE_PLAYER)) return;
    memset(&tell, 0, sizeof tell);
    tell.n.kind = NOTICE, tell.n.seat = (u8)seat_of, tell.n.tag = 2, tell.n.len = sizeof(Said);
    tell.said.force = (u16)max(check_total, 0);
    tell.said.feat = (u16)feat, tell.said.what = (u16)what, tell.said.seconds = (u16)min(seconds, 60000);
    emit_sim_cmd(&tell, sizeof tell);
}
static void say(u32 who, const Combatant *all, int count, int act, int what, int seconds) { say_feat(who, all, count, ACT[act].feat, what, seconds); }

// `percent`: how strong the good effects are. `points` is what it heals, if not 0, and `soak` what it takes
// off. `down` are more steps down the track. Only a Use the Force check changes these (src/force.h).
typedef struct { u32 id; const Act *act; int n, level, seconds, more, heals, foe, percent, points, soak, down; } Use;
static int share_of(const Use *u, int v) { return v > 0 && u->percent ? (v * u->percent + 99) / 100 : v; }

static int fearless(const Talents *t) { return has(t, F_FEARLESS) || has(t, F_MIND_OF_STONE) || has(t, F_INDEPENDENT_SPIRIT); }

// What an ability does to one character.
static void give(const Use *u, u32 id, u32 now)
{
    Saga s;
    Talents t;
    const Act *k = u->act;
    if (read_component(id, 0, &s, sizeof s) != sizeof s || read_component(id, 1, &t, sizeof t) != sizeof t) return;
    int steps = share_of(u, k->steps) - u->down;
    if (steps > 0 && s.step) s.step = (u8)max(s.step - steps, 0), s.flags &= ~SG_FLOORED;
    if (steps < 0) {
        if (k->feat == F_ADEPT_NEGOTIATOR) steps -= u->more;
        s.step = (u8)min(s.step - steps, 5), t.moved = now, s.flags |= SG_HIT;
    }
    int ac = share_of(u, k->ac);
    if (k->feat == F_SHIFT_DEFENSE_1) ac += u->more;
    int attack = k->feat == F_HYPERDRIVEN ? min(u->level / 2, 10) : share_of(u, k->attack);
    // Everything that lasts has a place here, so that the player can see it.
    if (u->seconds) add_buff(&t, u->n, now, u->seconds, ac, attack, share_of(u, k->save), share_of(u, k->damage));
    flash(id, u->id, k->feat, FLASH_ON);
    u32 until = now + (u32)u->seconds * 1000;
    switch (k->special) {
    case S_OPEN: if (!has(&t, F_UNCANNY_DODGE_1)) t.open_until = until; break;
    // An enemy takes the control away from the player only for a moment.
    case S_STUN: if (!fearless(&t)) t.stun_until = t.more & TM_PARTY && u->foe ? now + (u32)min(u->seconds, 2) * 1000 : until; break;
    case S_HEAL: s.heal = (u16)min(s.heal + (u->points ? u->points : k->value ? k->value + u->level : u->level / 2) * 10 + u->heals * 10, 60000); break;
    case S_FORCE: s.fp = (i16)min(s.fp + k->value * 10, 30000); break;
    case S_SPEED: start_script(id, NO_ID, ROW_DO, DO_SPEED, (float)share_of(u, k->value), (float)u->seconds); break;
    case S_CONCEAL: start_script(id, NO_ID, ROW_DO, DO_HIDE, k->value, (float)u->seconds); break;
    case S_SKILLS: start_script(id, NO_ID, ROW_DO, DO_SKILLS, (float)share_of(u, k->value), (float)u->seconds); break;
    case S_SOAK: t.soak_until = until, t.soak = (u8)(u->soak ? u->soak : k->value); break;
    case S_FELL: t.bits |= TL_FELL; break;
    case S_SLOW: start_script(id, NO_ID, ROW_DO, DO_SLOW, k->value, (float)u->seconds); break;
    case S_ATTACKS: t.extra_until = until; break;
    case S_MARK: t.mark = (u8)max(passed(now, t.mark_until) ? 0 : t.mark, k->value + (k->feat == F_TARGETED_SUSPECT ? u->more : 0)), t.mark_until = until; break;
    case S_CALM: for (int i = 0; i < BUFFS; i++) if (t.buff[i].ac + t.buff[i].attack + t.buff[i].save + t.buff[i].damage < 0) t.buff_of[i] = 0; break;
    case S_DRAW: {
        struct { u16 kind, flags; u32 actor, target; } aim = {SET_TARGET, 0, id, u->id};
        emit_sim_cmd(&aim, sizeof aim);
        break;
    }
    }
    if (k->feat == F_POWER_DARK_SIDE) start_script(id, NO_ID, ROW_DO, DO_DARK, 1, 0);
    write_component(id, 0, &s, sizeof s);
    write_component(id, 1, &t, sizeof t);
}

// ---------------------------------------------------------------- Moves
// What the body does with an ability. The clips are rows of animations.2da, which the sim plays
// over whatever the body does. A body that walks breaks them off, so a move holds the character in
// its place for `root` ms. Each move has up to three clips and up to four blows.
typedef struct { u16 root, clip_at[3], blow_at[4]; u8 reach, blows; } Timing;  // `reach` in meters
enum { NEAR = 3, STAY = 0 };
static const Timing TIMING[MOVES] = {
    [MV_CRIT] = {1000, {0}, {650}, NEAR, 1},
    [MV_SPIN] = {1000, {0}, {550}, NEAR, 1},
    [MV_POWER] = {1100, {0}, {700}, NEAR, 1},
    [MV_FLIP] = {1200, {0}, {800}, NEAR, 1},
    [MV_KICK] = {900, {0}, {500}, NEAR, 1},
    [MV_DOUBLE] = {1100, {0}, {400, 850}, NEAR, 2},
    [MV_TRIPLE] = {2000, {0, 1000}, {400, 850, 1650}, NEAR, 3},
    [MV_STORM] = {3000, {0, 1000, 2000}, {400, 850, 1500, 2600}, NEAR, 4},
    [MV_LEAP] = {900, {0}, {550}, NEAR, 1},
    [MV_SHOT] = {700, {0}, {300}, 25, 1},
    [MV_SHOT2] = {800, {0}, {250, 550}, 25, 2},
    [MV_BURST] = {1000, {0}, {400}, 25, 1},
    [MV_THROW] = {700, {0}, {450}, 25, 1},
    [MV_HAND] = {500, {0}, {300}, 30, 1},
    [MV_HAND2] = {700, {0}, {350, 800}, 10, 2},
    [MV_DARK] = {600, {0}, {350}, 30, 1},
    [MV_UP] = {700, {0}, {400}, 30, 1},
};

// The clip of a move for a weapon: 2 one blade, 3 a double blade or two hands, 4 two blades, 5 to 9
// guns, 8 and 10 bare hands. The number of the clip counts up in a move with several.
static int clip_of(int move, int wield, int part)
{
#ifdef K1
    enum { MORE = 0 };
#else
    enum { MORE = 1 };  // KOTOR II has three clips for each of the great attacks
#endif
    if (move == MV_THROW) return 69;
    if (move == MV_HAND || move == MV_HAND2) return 62;
    if (move == MV_DARK) return 64;
    if (move == MV_UP) return 66;
    if (wield >= 5 && wield != 8 && wield != 10) {
        int first = wield == 5 ? 217 : wield == 6 ? 231 : wield == 7 ? 239 : 352;
        return first + (move == MV_BURST || move == MV_SHOT2 || move == MV_DOUBLE || move == MV_TRIPLE || move == MV_STORM ? 1 : 2);
    }
    if (wield < 2 || wield > 4) {
        // Bare hands, or a stun baton.
        if (wield == 1) return 87 + (part & 1);
        if (!MORE) return 247 + (part & 1);
        return move == MV_KICK ? 481 : move == MV_CRIT ? 494 : move == MV_POWER || move == MV_FLIP || move == MV_LEAP ? 500 : 497 + part % 3;
    }
    int k = wield - 2, first = 113 + 41 * k, more = 392 + (k ? 21 * k : 0);
    switch (move) {
    case MV_CRIT: return first;
    case MV_SPIN: return first + 1;
    case MV_POWER: return first + 2;
    case MV_FLIP: return MORE ? more + 4 : first + 2;
    case MV_KICK: return 98 + 41 * k;
    case MV_LEAP: return 386 + k;
    case MV_DOUBLE: return MORE ? more + 2 : first + 1;
    case MV_TRIPLE: case MV_STORM: return part == 0 ? first + 1 : part == 1 ? (MORE ? more + 3 : first) : (MORE ? more + 5 : first + 2);
    }
    return first;
}

// The character stands still until then (kjk_move_tick).
static void hold(u32 id, u32 until)
{
    Saga s;
    if (read_component(id, 0, &s, sizeof s) == sizeof s) s.hold = until, write_component(id, 0, &s, sizeof s);
}

static int plan(Talents *t, u32 at, u32 target, int act, int stage, int left)
{
    for (int i = 0; i < 3; i++)
        if (!t->moves[i].at) { Move m = {at ? at : 1, target, (u8)act, (u8)stage, (u8)left, t->moves[i].kept}; t->moves[i] = m; return 1; }
    return 0;
}

// The rank of a feat attack of the game (LINE_*), 0 to 3.
static int line_rank(u32 id, int line)
{
    for (int k = 2; k >= 0; k--) if (has_feat(id, LINE_ROWS[line][k]) > 0) return k + 1;
    return 0;
}
// The style of the blade of the character that the player controls. Only the screen can see it, and tells it
// with each pulse. What two blades, a double blade or a gun carry is not told to a mod.
static struct { u32 who; int style; } blade = {NO_ID, 0};

static void drop_moves(Talents *t) { for (int i = 0; i < 3; i++) t->moves[i].at = 0; }

static u32 random(u32 sides) { return sides ? (u32)rng_next_u32() % sides : 0; }

// One blow with the weapon in hand, by the rules of the game: a roll against the Defense, then the
// dice of the weapon. kjk takes off what the target resists, and kjk_on_damage does the rest.
static void strike(u32 by, u32 target, int feat, int percent, int second)
{
    struct { u16 kind, flags; u32 attacker, target; i32 damage; i16 bonus, dc; u8 type, outcome, delivery, d20; u16 drain, pad; u32 r[3]; } b;
    Sheet me, his;
    if (read_sheet(by, &me) < 0 || read_sheet(target, &his) < 0) return;
    const Weapon *w = &me.weapons[second && me.weapons[1].flags & 1 ? 1 : 0];
    int armed = w->flags & 1, ranged = armed && w->delivery == BLASTER, mod = ranged ? me.mods[1] : me.mods[0];
    if (!ranged && me.mods[1] > mod && armed && w->delivery == SABER) mod = me.mods[1];
    memset(&b, 0, sizeof b);
    int roll = (int)random(20) + 1, bonus = me.bab + mod + (armed ? (i8)w->a[10] : 0) + me.attack_effects;
    // The blow carries Power Attack, Critical Strike or Flurry like every other swing in this style.
    int line = by == blade.who && armed && (w->delivery == SABER || w->delivery == 3) && !(me.weapons[1].flags & 1) && !(w->flags & 4) ? line_of_style(blade.style) : -1;
    int rank = line < 0 ? 0 : line_rank(by, line), threat = max(w->a[12], 1);
    if (rank && line == LINE_POWER) bonus -= POWER_COSTS;
    if (rank && line == LINE_CRITICAL) threat *= rank + 1;
    if (rank && line == LINE_FLURRY) bonus -= FLURRY_COSTS[rank], percent = percent * FLURRY_PERCENT / 100;
    int lands = roll == 20 || (roll > 1 && roll + bonus >= his.defense), critical = lands && armed && roll > 20 - threat && (int)random(20) + 1 + bonus >= his.defense;
    int damage = (ranged ? 0 : me.mods[0]) + (armed ? (i8)w->a[9] : me.damage_effects);
    if (rank && line == LINE_POWER) damage += POWER_DAMAGE[rank];
    int dice = armed ? w->a[5] : 1, die = armed ? w->a[6] : 4 + 2 * (me.level > 6);
    int shown = 0;
    for (int i = 0; i < dice && i < 12; i++) shown += (int)random(die) + 1;
    damage += shown;
    if (critical) damage *= max(w->a[13], 2);
    b.kind = BLOW, b.flags = 1 | 2 | 4 | 8;  // like a weapon, against shields, a death that shows, and by the difficulty
    b.attacker = by, b.target = target;
    b.damage = max(damage * percent / 100, 1);
    b.bonus = (i16)bonus, b.dc = his.defense, b.d20 = (u8)roll;
    b.outcome = critical ? 2 : lands ? 1 : his.weapons[0].flags & 1 && his.weapons[0].delivery != BLASTER && !ranged ? 4 : 8;
    b.delivery = armed ? w->delivery : FISTS;
    b.type = 255;
    for (int i = 0; i < 16 && armed; i++) if (w->types >> i & 1) { b.type = (u8)i; break; }
    if (critical) b.flags |= 16;
    if (w == &me.weapons[1]) b.flags |= 256;
    emit_sim_cmd(&b, sizeof b);
    rolled(by, target, feat, 0, roll, bonus, his.defense, critical ? ROLL_CRITICAL : lands ? ROLL_HIT : ROLL_MISS, b.damage, shown);
}

static void play(u32 by, u32 target, int row_, int ms, int hit, int ranged)
{
    struct { u16 kind, flags; u32 attacker, target; u16 swing, answer, hit, ms; u8 style, color; u16 pad; } x = {EXCHANGE, (u16)(ranged ? 1 : 0), by, target, (u16)row_, 65535, (u16)hit, (u16)ms, 0, 0, 0};
    emit_sim_cmd(&x, sizeof x);
}

// The enemy for a move: the one that was aimed at, or the nearest one, and rather one in front.
static u32 pick(const Actor *me, u32 wanted, float reach, const Combatant *all, int count)
{
    Actor a;
    u32 best = NO_ID;
    float least = 1e9f;
    if (wanted != NO_ID && wanted != me->id && read_actor_summary(wanted, &a) >= 0 && a.hp > 0 && near(me->pos, a.pos, reach)) return wanted;
    float turn = me->yaw * 0.01745329f, x = cos_of(turn), y = sin_of(turn);
    int side = 0;
    for (int i = 0; i < count; i++) if (all[i].id == me->id) side = all[i].side & SIDE_PARTY;
    for (int i = 0; i < count; i++) {
        const Combatant *c = &all[i];
        if (!(c->side & SIDE_ALIVE) || c->side & SIDE_DOWNED || (c->side & SIDE_PARTY) == side || !(c->side & (side ? SIDE_HOSTILE : SIDE_PARTY)) || read_actor_summary(c->id, &a) < 0) continue;
        float d = apart(me->pos, a.pos), dx = a.pos[0] - me->pos[0], dy = a.pos[1] - me->pos[1];
        if (d > reach * reach) continue;
        if (dx * x + dy * y < 0) d = d * 4 + 4;
        if (d < least) least = d, best = c->id;
    }
    return best;
}

// How far an ability for all enemies around reaches, in meters.
static float spread(const Act *k) { return strikes(k->move) && k->feat != F_SARLACC_SWEEP ? 5 : 10; }
// Whether it reaches this one. The party can begin a fight with it, so an enemy does not have to fight yet.
static int within(const Act *k, const Actor *me, int side, const Combatant *c)
{
    Actor a;
    if (!(c->side & SIDE_ALIVE) || c->side & SIDE_DOWNED || (c->side & SIDE_PARTY) == side || !(c->side & (side ? SIDE_HOSTILE : SIDE_FIGHTS))) return 0;
    return read_actor_summary(c->id, &a) >= 0 && near(me->pos, a.pos, spread(k));
}

// Somebody uses an ability. `by_self` is a companion who does it alone and still has to pay. An
// ability with a move starts it here, and `beat` does the rest when its moment comes.
static int land(int n, u32 by, u32 target, u32 now, const Combatant *all, int count);
#include "force.h"
// kjk took the Force points before this mod knew that it cannot be done.
static int refuse(int n, u32 by, const Combatant *all, int count, int what, int left, int by_self)
{
    Saga s;
    if (!by_self && ACT[n].force && read_component(by, 0, &s, sizeof s) == sizeof s) s.fp = (i16)min(s.fp + ACT[n].force * 10, 30000), write_component(by, 0, &s, sizeof s);
    if (!by_self) say(by, all, count, n, what, left);
    return 0;
}
static int perform(int n, u32 by, u32 target, u32 now, const Combatant *all, int count, int by_self)
{
    const Act *k = &ACT[n];
    const Timing *m = &TIMING[k->move];
    check_total = 0;
    Actor me, foe;
    Sheet sheet;
    Talents t;
    if (read_actor_summary(by, &me) < 0 || read_sheet(by, &sheet) < 0 || read_component(by, 1, &t, sizeof t) != sizeof t || !has(&t, k->feat)) return 0;
    int left = waits(&t, n, now);
    if (left) return refuse(n, by, all, count, SAY_NOT_READY, left, by_self);
    if (k->move && !passed(now, t.busy_until)) return refuse(n, by, all, count, SAY_NOT_READY, 1, by_self);
    if (by_self && k->force * 100 > me.fp) return 0;
    if (k->saber && sheet.weapons[0].delivery != SABER && sheet.weapons[1].delivery != SABER) return refuse(n, by, all, count, SAY_NO_SABER, 0, by_self);
    // Whom it is for. A blow finds the nearest enemy when nobody was aimed at.
    int ranged = sheet.weapons[0].flags & 1 && sheet.weapons[0].delivery == BLASTER, blows = k->blows, aims = k->kind == K_ENEMY || (k->kind == K_SELF && blows), jumps = 0;
    if (aims) {
        int melee = strikes(k->move) && !ranged;
        float reach = melee ? (k->move == MV_LEAP ? 10 : 6) : strikes(k->move) ? 25 : m->reach ? m->reach : 40;
        u32 wanted = target != NO_ID && target != by ? target : me.target;
        target = pick(&me, wanted, reach, all, count);
        if (target == NO_ID || read_actor_summary(target, &foe) < 0) return refuse(n, by, all, count, SAY_NOBODY, 0, by_self);
        if ((k->roll == 2 || k->roll == 4) && !half_max(&foe)) return refuse(n, by, all, count, SAY_HEALTHY, 0, by_self);
        jumps = melee && !near(me.pos, foe.pos, NEAR);
    }
    if (k->kind == K_ENEMIES) {
        int side = 0, someone = 0;
        for (int i = 0; i < count; i++) if (all[i].id == by) side = all[i].side & SIDE_PARTY;
        for (int i = 0; i < count && !someone; i++) someone = within(k, &me, side, &all[i]);
        if (!someone) return refuse(n, by, all, count, SAY_NOBODY, 0, by_self);
    }

    int wait = k->wait;
    if (has(&t, F_TACTICAL_EDGE) && (k->feat == F_ASSAULT_TACTICS || k->feat == F_DEPLOYMENT_TACTICS || k->feat == F_FIELD_TACTICS)) wait /= 2;
    set_wait(&t, n, now, wait);
    if (by_self && k->force) {
        Saga s;
        if (read_component(by, 0, &s, sizeof s) == sizeof s) s.fp = (i16)(s.fp - k->force * 10), write_component(by, 0, &s, sizeof s);
    }
    flash(by, by, k->feat, FLASH_USED);
    if (!k->move) {
        write_component(by, 1, &t, sizeof t);
        int worked = land(n, by, target, now, all, count);
        if (worked < 2) say(by, all, count, n, worked ? SAY_WORKED : SAY_NOBODY, 0);
        return worked != 0;
    }
    u32 start = now;
    if (jumps) {
        struct { u16 kind, flags; u32 actor, target; float range; } leap = {LEAP, 0, by, target, 12};
        emit_sim_cmd(&leap, sizeof leap);
        float d = apart(me.pos, foe.pos);
        start += d > 64 ? 650 : d > 25 ? 450 : 330;
    }
    // First the body turns to the enemy and stops. A clip that begins while it still moves is not shown.
    else start += square(me.vel[0]) + square(me.vel[1]) > 0.25f ? 120 : 80;
    start_script(by, aims ? target : NO_ID, ROW_DO, DO_ROOT, (float)(start - now + m->root) / 1000.0f, (float)jumps);
    t.busy_until = start + m->root;
    plan(&t, start, target, n, 0, 0);
    write_component(by, 1, &t, sizeof t);
    hold(by, t.busy_until);
    say(by, all, count, n, SAY_WORKED, 0);
    return 1;
}

// The moments of the moves that are due: the next clip (stages 0 to 2), or the next blow (10 to 13).
enum { LATE_MS = 1500 };
static void beat(u32 id, u32 now, const Combatant *all, int count)
{
    Talents t;
    Actor me;
    Sheet sheet;
    if (read_component(id, 1, &t, sizeof t) != sizeof t) return;
    int due = 0;
    for (int i = 0; i < 3; i++) {
        if (!t.moves[i].at || !passed(now, t.moves[i].at)) continue;
        // A moment that went by long ago, such as in an old save, does not come any more.
        if (passed(now, t.moves[i].at + LATE_MS)) t.moves[i].at = 0;
        due = 1;
    }
    if (!due) return;
    for (int i = 0; i < 3; i++) {
        Move v = t.moves[i];
        if (!v.at || !passed(now, v.at) || v.act >= ACTS) continue;
        t.moves[i].at = 0;
        const Act *k = &ACT[v.act];
        const Timing *m = &TIMING[k->move];
        // Somebody who fell, or who cannot move, does not go on.
        if (read_actor_summary(id, &me) < 0 || me.hp <= 0 || me.cc & 1 || read_sheet(id, &sheet) < 0) { drop_moves(&t), t.busy_until = now, hold(id, now); break; }
        int ranged = sheet.weapons[0].flags & 1 && sheet.weapons[0].delivery == BLASTER;
        if (v.stage >= STAGE_BURN) {
            burn_on(&t, id, &v);
        } else if (v.stage < 10) {
            int part = v.stage, next = part < 2 ? m->clip_at[part + 1] : 0;
            play(id, v.target, clip_of(k->move, sheet.weapons[0].flags & 1 ? sheet.weapons[0].wield : 8, part), next ? next - m->clip_at[part] : max(m->root - m->clip_at[part], 700), 300, ranged && strikes(k->move));
            if (next) plan(&t, v.at + next - m->clip_at[part], v.target, v.act, part + 1, 0);
            if (!part) plan(&t, v.at + m->blow_at[0], v.target, v.act, 10, 0);
        } else if (k->kind == K_ALLY && v.stage > 10) {
            // An ally who strikes because somebody told him to (land).
            int first = v.stage == 11, wield = sheet.weapons[0].flags & 1 ? sheet.weapons[0].wield : 8;
            if (first) play(id, v.target, clip_of(MV_CRIT, wield, 0), 800, 300, ranged), plan(&t, v.at + 400, v.target, v.act, 12, 0);
            strike(id, v.target, k->feat, 100, !first);
        } else {
            int hit = v.stage - 10, blows = max(k->blows, 1), percent = k->percent * 10;
            check_total = 0;
            // Force powers that strike with the weapon: one check before the first blow, and all blows share it.
            const Check *c = k->kind == K_SELF && k->blows ? check_of(v.act) : 0;
            if (c) {
                if (!hit) {
                    Try y = try_force(id, &sheet, &t);
                    if (y.total < c->dc) { rolled(id, v.target, k->feat, VS_DC, y.d20, y.bonus, c->dc, ROLL_MISS, 0, 0), say(id, all, count, v.act, SAY_FAILED, 0); continue; }
                    v.left = (u8)(tier_of(c, y.total) + 1);
                    say(id, all, count, v.act, SAY_WORKED, 0);
                }
                if (v.left) percent = (c->dice + c->grow * (v.left - 1)) * 10;
            }
            if (hit + 1 < blows && hit < 3) plan(&t, v.at + m->blow_at[hit + 1] - m->blow_at[hit], v.target, v.act, v.stage + 1, v.left);
            write_component(id, 1, &t, sizeof t);
            Actor foe;
            int melee = strikes(k->move) && !ranged, there = v.target != NO_ID && v.target != id && read_actor_summary(v.target, &foe) >= 0 && foe.hp > 0 && (!melee || near(me.pos, foe.pos, 4.5f));
            if (k->blows && there) strike(id, v.target, k->feat, percent, hit & 1);
            // What the ability does besides comes with the first blow.
            if (!hit && (there || (k->kind != K_ENEMY && !k->blows))) {
                int worked = k->kind == K_SELF && k->blows ? 1 : land(v.act, id, v.target, now, all, count);
                if (!worked) say(id, all, count, v.act, SAY_NOBODY, 0);
            }
            if (read_component(id, 1, &t, sizeof t) != sizeof t) return;
        }
    }
    write_component(id, 1, &t, sizeof t);
}

// What an ability does, when it lands. 0: there was nobody, 1: it worked, 2: the target was stronger.
static int land(int n, u32 by, u32 target, u32 now, const Combatant *all, int count)
{
    const Act *k = &ACT[n];
    Actor me, foe;
    Sheet sheet;
    Talents t;
    int side = 0, worked = 0, swindle = 0;
    if (read_actor_summary(by, &me) < 0 || read_sheet(by, &sheet) < 0 || read_component(by, 1, &t, sizeof t) != sizeof t) return 0;
    for (int i = 0; i < count; i++) if (all[i].id == by) side = all[i].side & SIDE_PARTY;
    Use u = {by, k, n, sheet.level, k->seconds, 0, sheet.level / 2 * has(&t, F_HEALING_BOOST)};
    if (k->feat == F_ADEPT_NEGOTIATOR) u.more = has(&t, F_MASTER_NEGOTIATOR);
    if (k->feat == F_SHIFT_DEFENSE_1) u.more = has(&t, F_SHIFT_DEFENSE_2) + 2 * has(&t, F_SHIFT_DEFENSE_3);
    if (k->feat == F_TARGETED_SUSPECT || has(&t, F_SWINDLE)) {
        Path path;
        u8 kinds[ALL_KINDS];
        path_of(by, &sheet, t.name, &path), level_kinds(&path, kinds);
        if (k->feat == F_TARGETED_SUSPECT) u.more = RANK(KIND_ENFORCER);
        swindle = RANK(KIND_CHARLATAN);
    }
    u.foe = !side;
    // With the setting on, a Force power is a Use the Force check.
    const Check *c = check_of(n);
    if (c) {
        Try y = try_force(by, &sheet, &t);
        if (k->kind == K_ENEMY || k->kind == K_ENEMIES) return force_on(c, &u, y, &me, side, target, now, all, count);
        if (y.total < c->dc) { say(by, all, count, n, SAY_FAILED, 0); return 2; }
        grow(c, &u, y.total);
        if (k->move) say(by, all, count, n, SAY_WORKED, 0);
    }
    int leads = NEEDS[k->feat].tree == NEEDS[F_BORN_LEADER].tree || NEEDS[k->feat].tree == NEEDS[F_INSPIRE_CONFIDENCE].tree;
    if (leads && has(&t, F_DISTANT_COMMAND)) u.seconds = min(u.seconds * 2, 240);
    if (k->kind == K_SELF) give(&u, by, now), worked = 1;
    if (k->kind == K_ENEMY) {
        Sheet his;
        Talents its;
        if (target == by || target == NO_ID || read_actor_summary(target, &foe) < 0 || read_sheet(target, &his) < 0) return 0;
        if (k->roll) {
            int words = 5 + sheet.mods[5] + (has(&t, F_FORCE_PERSUASION) ? max(sheet.mods[4], 0) : 0) + 2 * has(&t, F_NOTORIOUS) + 2 * has(&t, F_FORCE_OF_PERSONALITY) + swindle;
            if (k->roll > 2) words = 5 + max(sheet.mods[4], sheet.mods[5]) + 2 * has(&t, F_STRONG_IN_THE_FORCE);
            int roll = (int)random(20) + 1, will = 10 + his.saves[2] - his.level;
            int deaf = k->roll < 3 && read_component(target, 1, &its, sizeof its) == sizeof its && its.bits & TL_DROID;
            rolled(by, target, k->feat, 1, roll, words, will, !deaf && roll + words >= will, 0, 0);
            if (deaf || roll + words < will) { say(by, all, count, n, SAY_FAILED, 0); flash(target, by, k->feat, FLASH_SAVED); return 2; }
        }
        if (k->special == S_DRAIN || k->special == S_THROW) {
            int hurt = k->value + sheet.level;
            if (k->special == S_DRAIN && has(&t, F_IMPROVED_DARK_HEALING)) hurt += hurt / 2;
            start_script(by, target, ROW_DO, DO_HURT, (float)hurt, 0);
            flash(target, by, k->feat, FLASH_ON);
            if (k->special == S_DRAIN) {
                Saga s;
                if (read_component(by, 0, &s, sizeof s) == sizeof s) s.heal = (u16)min(s.heal + hurt * 10, 60000), write_component(by, 0, &s, sizeof s);
            }
        } else {
            if (k->special == S_HURT || k->special == S_FELL || k->special == S_DROIDHURT) {
                int hurt = k->value + sheet.level;
                if (k->special == S_DROIDHURT && his.race != 5) hurt /= 2;
                if (k->value) start_script(by, target, ROW_DO, DO_HURT, (float)hurt, 0);
            }
            give(&u, target, now);
            if (k->feat == F_FAMILIAR_FOE && read_component(by, 1, &t, sizeof t) == sizeof t) t.foe = target, write_component(by, 1, &t, sizeof t);
        }
        worked = 1;
    }
    // The member of the party who needs help most: down the condition track, or hurt.
    u32 best = NO_ID;
    int need = -1;
    for (int i = 0; i < count; i++) {
        const Combatant *c = &all[i];
        Actor a;
        Saga s;
        if (!(c->side & SIDE_ALIVE) || c->side & SIDE_DOWNED || read_actor_summary(c->id, &a) < 0) continue;
        int friend = (c->side & SIDE_PARTY) == side;
        if (k->kind == K_PARTY && friend && (side || c->id == by || (c->side & SIDE_HOSTILE && c->side & SIDE_FIGHTS && near(me.pos, a.pos, 12))) && (k->feat != F_RALLY || half_max(&a))) give(&u, c->id, now), worked = 1;
        if (k->kind == K_ENEMIES && within(k, &me, side, c)) give(&u, c->id, now), worked = 1;
        if (k->kind == K_ALLY && friend && side && (c->id != by || k->feat == F_MEDICAL_SECRET)) {
            int step = read_component(c->id, 0, &s, sizeof s) == sizeof s ? s.step : 0;
            int needs = k->steps || k->ac ? step * 100 + 100 - a.hp / max(a.max_hp / 100, 1) : 1000 - (int)min((int)apart(me.pos, a.pos), 900);
            if (needs > need) need = needs, best = c->id;
        }
    }
    if (best != NO_ID) give(&u, best, now), worked = 1;
    // The ally strikes twice at once.
    if (best != NO_ID && k->special == S_ATTACKS) {
        Actor a;
        Talents its;
        u32 foe_ = read_actor_summary(best, &a) >= 0 ? pick(&a, a.target, 25, all, count) : NO_ID;
        if (foe_ != NO_ID && read_component(best, 1, &its, sizeof its) == sizeof its && passed(now, its.busy_until)) {
            its.busy_until = now + 800;
            plan(&its, now, foe_, n, 11, 0);
            write_component(best, 1, &its, sizeof its);
        }
    }
    if (k->kind == K_ENEMIES && worked && k->value && (k->special == S_HURT || k->special == S_FELL)) start_script(by, NO_ID, ROW_DO, DO_HURT_ALL, (float)(k->value + sheet.level), spread(k));
    if (k->special == S_DRAW && read_component(by, 1, &t, sizeof t) == sizeof t) add_buff(&t, n, now, k->seconds, 1, 0, 0, 0), write_component(by, 1, &t, sizeof t);
    return worked;
}

// What feats add to a second wind.
static void wind_extras(u32 id, Saga *s, Talents *t, u32 now)
{
    if (has(t, F_RESURGENCE)) start_script(id, NO_ID, ROW_DO, DO_SPEED, 40, 8);
    if (has(t, F_FORTIFYING_RECOVERY)) add_buff(t, BY_COVER, now, 10, 3, 0, 0, 0);
    if (has(t, F_AGGRESSIVE_SURGE)) add_buff(t, BY_SURGE, now, 8, 0, 3, 0, 3);
    if (has(t, F_FORCEFUL_RECOVERY)) s->fp = (i16)min(s->fp + 300, 30000);
}

// The second wind. Everybody in the party has it, and its power is the one after the abilities.
enum { WIND = 56 };
static void use_wind(u32 id, u32 now, int minutes, const Combatant *all, int count)
{
    Actor a;
    Sheet sheet;
    Saga s;
    Talents t;
    if (read_component(id, 0, &s, sizeof s) != sizeof s || read_component(id, 1, &t, sizeof t) != sizeof t) return;
    if (read_actor_summary(id, &a) < 0 || read_sheet(id, &sheet) < 0) return;
    if (catch_wind(&s, &t, &a, &sheet, now, minutes)) {
        wind_extras(id, &s, &t, now);
        write_component(id, 0, &s, sizeof s);
        write_component(id, 1, &t, sizeof t);
        flash(id, id, X_WIND, FLASH_USED);
        check_total = 0;
        say_feat(id, all, count, X_WIND, SAY_WORKED, 0);
    } else if (!passed(now, s.wind_at)) say_feat(id, all, count, X_WIND, SAY_NOT_READY, (int)((s.wind_at - now + 999) / 1000));
    else say_feat(id, all, count, X_WIND, SAY_HEALTHY, has(&t, F_VITALITY_SURGE));
}

// Companions use their abilities on their own in a fight, one at a time: first what helps the
// party, and then what hurts the enemy they fight. They keep a third of their Force points.
// Enemies do it as well. They take longer, and even longer when there are many of them.
static void act_alone(const Combatant *c, u32 now, const Combatant *all, int count, int pause)
{
    int ours = c->side & SIDE_PARTY;
    Talents t;
    Actor a, foe;
    if (read_component(c->id, 1, &t, sizeof t) != sizeof t || !passed(now, t.busy_until) || read_actor_summary(c->id, &a) < 0) return;
    if (!ours && (a.cc & 1 || !passed(now, t.fight_at + 2000 + (mix(c->id) & 2047)) || (t.next_alone && !passed(now, t.next_alone)))) return;
    for (int n = 0; n < ACTS; n++) {
        if (n == WIND || !ACT[n].alone || !has(&t, ACT[n].feat) || waits(&t, n, now)) continue;
        if (!ours && (ACT[n].kind == K_ALLY || ACT[n].force * 100 > a.fp)) continue;
        if (ACT[n].kind == K_ALLY) {
            int hurt = 0;
            Saga s;
            for (int i = 0; i < count; i++) if (all[i].side & SIDE_PARTY && all[i].id != c->id && read_component(all[i].id, 0, &s, sizeof s) == sizeof s && s.step) hurt = 1;
            if (!hurt) continue;
        }
        if (perform(n, c->id, NO_ID, now, all, count, 1)) {
            if (!ours && read_component(c->id, 1, &t, sizeof t) == sizeof t) t.next_alone = now + (u32)pause / 2 + random(3000), write_component(c->id, 1, &t, sizeof t);
            return;
        }
    }
    if (t.next_alone && !passed(now, t.next_alone)) return;
    u32 enemy = pick(&a, a.target, 12, all, count);
    if (enemy == NO_ID || read_actor_summary(enemy, &foe) < 0) return;
    // Which one comes first changes every time, so that they do not always do the same.
    int from = (int)random(ACTS), around = 0;
    for (int i = 0; i < count; i++) {
        Actor him;
        if ((all[i].side & SIDE_PARTY) != ours && all[i].side & SIDE_FIGHTS && all[i].side & SIDE_ALIVE && read_actor_summary(all[i].id, &him) >= 0 && near(a.pos, him.pos, 5)) around++;
    }
    for (int i = 0; i < ACTS; i++) {
        int n = (from + i) % ACTS;
        const Act *k = &ACT[n];
        if (n == WIND || !has(&t, k->feat) || waits(&t, n, now)) continue;
        int blows = k->kind == K_SELF && k->blows, group = k->kind == K_ENEMIES && k->special != S_DRAW;
        // Nobody presses the keys of an enemy, so it also decides about what helps itself.
        int helps = !ours && ((k->kind == K_SELF && !blows) || k->kind == K_PARTY) && k->special != S_SKILLS && k->special != S_CALM && k->special != S_FORCE && (k->special != S_HEAL || half_max(&a)) && (k->special != S_SPEED || !near(a.pos, foe.pos, 5));
        if (!(k->kind == K_ENEMY || blows || group || helps) || (group && around < 2)) continue;
        if (k->force && a.fp - k->force * 100 < a.max_fp / 3) continue;
        if ((k->roll == 2 || k->roll == 4) && !half_max(&foe)) continue;
        Sheet sheet;
        if (strikes(k->move) && read_sheet(c->id, &sheet) >= 0) {
            int ranged = sheet.weapons[0].flags & 1 && sheet.weapons[0].delivery == BLASTER;
            if (!ranged && !near(a.pos, foe.pos, k->move == MV_LEAP ? 9 : 4)) continue;
            if (ranged && !blows && ours) continue;
        }
        if (perform(n, c->id, enemy, now, all, count, 1)) {
            if (read_component(c->id, 1, &t, sizeof t) == sizeof t) t.next_alone = now + (ours ? 4000 : (u32)pause) + random(3000), write_component(c->id, 1, &t, sizeof t);
            return;
        }
    }
}

static int is_foe(const Combatant *c) { return c->side & SIDE_HOSTILE && c->side & SIDE_FIGHTS && c->side & SIDE_ALIVE && !(c->side & (SIDE_PARTY | SIDE_DOWNED)); }

// ---------------------------------------------------------------- Learning
// The next thing that a character learns: what the player chose, or an ability or a form that belongs
// to something it has. A script does it, and only one at a time. 0: there is nothing.
static int learn_next(u32 id, Talents *t, const u32 *known, const Info *info)
{
    while (t->learns[0] && bit(known, t->learns[0] - 1)) {
        for (int i = 0; i + 1 < QUEUE; i++) t->learns[i] = t->learns[i + 1];
        t->learns[QUEUE - 1] = 0;
    }
    int learn = t->learns[0] ? t->learns[0] - 1 : -1;
    if (row[ROW_ACTS] == 65535) return 0;
    for (int f = 0; f < FEATS && learn < 0; f++) {
        if (!known[f >> 5]) { f |= 31; continue; }
        if (bit(known, f) && NEEDS[f].act != 255 && NEEDS[f].kept != 1 && has_power(id, act_rule(NEEDS[f].act)) == 0) learn = f;
    }
    if (learn >= 0) {
        float once = 0, power = in_spells(learn) ? (float)script_of(learn) : NEEDS[learn].act != 255 ? (float)act_script(NEEDS[learn].act) : 0;
        for (u32 i = 0; i < sizeof ONCES / sizeof *ONCES; i++) if (ONCES[i].feat == learn) once = ONCES[i].skill * 1000.0f + ONCES[i].amount;
        start_script(id, NO_ID, ROW_LEARN, in_spells(learn) || is_feature(learn) ? 0 : (float)script_of(learn), power, once);
        return 1;
    }
    int form = next_form(id, info);
    if (!form && has_power(id, rule_row(1, ACT_AT + WIND)) == 0) form = script_row(1, ACT_AT + WIND);
    if (form) start_script(id, NO_ID, ROW_LEARN, 0, (float)form, 0);
    return form != 0;
}

// ---------------------------------------------------------------- One character
// How damage adds up, from the player's settings. `pool` and `pool_until` mean something else in each
// of the two ways, so a change begins at nothing.
static void read_window(Talents *t, int window)
{
    u8 next = (u8)(window == ONE_HIT ? ONE_HIT : max(min(window, 60), 0));
    if ((next == ONE_HIT) != (t->window == ONE_HIT)) t->pool = 0, t->pool_until = 0;
    t->window = next;
}

// Brings one character up to date: the threshold, the defenses, the track and the wind.
static int asked_now, built_now;  // kjk clears these before each call
static void update(const Combatant *c, u32 now, u64 now64, const Options *o, const Party *party)
{
    Talents t, t_old;
    Actor a;
    Sheet sheet;
    Saga s, old;
    if (read_actor_summary(c->id, &a) < 0 || read_combat_sheet(c->id, &sheet) < 0) return;
    int own_level = max(sheet.level, 1);  // what the game gave
    memset(&s, 0, sizeof s);
    int jedi_only = 0;
    int had = read_component(c->id, 0, &s, sizeof s) == sizeof s, ours = c->side & SIDE_PARTY, fights = c->side & SIDE_FIGHTS;
    old = s;
    if (!had) s.wind_at = now, s.until = now;
    memset(&t, 0, sizeof t);
    int knew = read_component(c->id, 1, &t, sizeof t) == sizeof t;
    t_old = t;
    if (!knew) t.still = t.ran = t.open_until = t.hold_until = t.speed_at = t.fight_at = t.stun_until = t.soak_until = t.mark_until = t.extra_until = t.busy_until = now;

    Build b;
    memset(&b, 0, sizeof b);
    if (ours) {
        // Somebody who was an enemy a moment ago: the player chooses from now on.
        if (had && knew && !(old.flags & SG_PARTY)) {
            memcpy(&b, t.learns, sizeof b);
            if (b.shift) shift_vitality(c->id, own_level, 0);
            memset(&b, 0, sizeof b);
            memset(t.learns, 0, sizeof t.learns), t.next_alone = now, t.read_at = 8;
        }
    } else {
        int hard = o->enemies > 2, was = 0;
        memcpy(&b, t.learns, sizeof b);
        if (had && old.flags & SG_PARTY) {
            // Somebody who left the party keeps what the player chose.
            Path path;
            path_of(c->id, &sheet, t.name, &path);
            memset(&b, 0, sizeof b), memset(b.kind, 255, sizeof b.kind);
            for (int i = 0, n = 0; i < path.count && n < 3; i++) if (path.row[i] != 255 && kind_of(class_of(path.row[i])) < ALL_KINDS) b.kind[n] = (u8)kind_of(class_of(path.row[i])), b.levels[n++] = path.levels[i];
            b.state = BUILD_READY, b.heroic = sheet.level, b.version = BUILD_VERSION | BUILD_EXACT;
        } else if (b.state == BUILD_NONE && (o->enemies || npc_shift) && asked_now < 4) {
            asked_now++;
            start_script(c->id, NO_ID, ROW_DO, DO_WHO, 0, 0);
            b.state = BUILD_ASKED, b.at = now + 1500;
        } else if (b.state == BUILD_ASKED) {
            int speaks = (int)(sheet.immunity >> 45) & 1;
            if (speaks) b.hint = (u8)((sheet.immunity >> 36 & 127) + 1), b.version = sheet.immunity >> 43 & 1 ? BUILD_EXACT : 0;
            if (speaks || passed(now, b.at)) b.state = BUILD_KNOWN;
        }
        was = b.state;
        // A save of an older version does not say who was in the party, but only they have no version and no hint.
        int exact = b.version & BUILD_EXACT || (was == BUILD_READY && !b.version && !b.hint);
        int want = exact || was < BUILD_READY ? 0 : limit_shift(sheet.level, npc_shift), moves = b.shift != want && built_now < 2;
        // Somebody from a save of an older version learns what is new. The hint is still there.
        int builds = o->enemies && built_now < 2 && (was == BUILD_KNOWN || (was == BUILD_READY && (moves || ((b.version & ~BUILD_EXACT) != BUILD_VERSION && b.hint))));
        if (moves) b.shift = (i8)want;
        shift_sheet(&sheet, b.shift);
        if (moves || builds) built_now++;
        if (builds) {
            build(&t, &b, c, &a, &sheet, hard);
            // More vitality, once: a power that nobody sees remembers it, and a save keeps both.
            int more = was == BUILD_KNOWN ? more_vitality(&b, &a, hard) : 0;
            if (more > 0 && a.hp == a.max_hp && row[ROW_ACTS] != 65535 && !has_power(c->id, rule_row(1, ACT_AT + NUMBERS))) start_script(c->id, NO_ID, ROW_DO, DO_GROW, (float)more, (float)script_row(1, ACT_AT + NUMBERS));
        }
        if (moves) shift_vitality(c->id, own_level, want);
        memcpy(t.learns, &b, sizeof b);
    }
    int built = b.state == BUILD_READY && o->enemies;

    // Reading all the feats takes long, so it happens every two seconds.
    if (built) t.read_at = 0;
    else if (!knew || (ours && t.learns[0]) || t.level != sheet.level || t.read_at >= 8) {
        u32 known[KNOWN32];
        for (int i = 0; i < KNOWN32; i++) known[i] = 0;
        // Only the party can have them. The enemies get theirs below.
        Info info;
        if (ours) known_feats(c->id, known), talents_of(c->id, &sheet, known, &info);
        for (int i = 0; i < HAS32; i++) t.has[i] = known[i];
        t.has[HAS32 - 1] &= FEATS & 31 ? (1u << (FEATS & 31)) - 1 : ~0u;
        t.read_at = knew ? 0 : (u8)(c->id & 7);
        if (ours) {
            if (!fights && !looking.on) {
                if (!t.name && t.asked_name % WORN_ONE < 5) start_script(c->id, NO_ID, ROW_DO, DO_NAME, 0, 0), t.asked_name++;
                else if (count_first(c->id, &info) || learn_next(c->id, &t, known, &info)) t.read_at = 8;
            }
            // What there is to choose.
            Points points = points_of(&info);
            Owned owned;
            owned_by(&owned, &points, &info, 0);
            int flags = any_left(&points, &owned) ? SG_TALENT : 0;
            points = feats_of(&info), owned_by(&owned, &points, &info, 1);
            flags |= (any_left(&points, &owned) ? SG_FEAT : 0) | (powers_left(&info) ? SG_POWER : 0);
            s.flags = (u8)((s.flags & ~(SG_TALENT | SG_FEAT | SG_POWER)) | (t.learns[0] ? 0 : flags));
            jedi_only = info.kinds == 1 && info.kind[0] == KIND_JEDI;
        }
    } else t.read_at++;

    int reflex = 0, fortitude = 0, nonheroic = 0;
    Path path;
    u8 kinds[ALL_KINDS];
    if (ours) path_of(c->id, &sheet, t.name, &path); else { path.count = 0; for (int i = 0; i < 3; i++) if (sheet.classes[i] != 255) path.row[path.count] = sheet.classes[i], path.levels[path.count++] = sheet.levels[i]; }
    if (ours) level_kinds(&path, kinds);
    else {
        memset(kinds, 0, sizeof kinds);
        for (int i = 0; i < 3 && built; i++) if (b.kind[i] < ALL_KINDS) kinds[b.kind[i]] = b.levels[i], reflex = max(reflex, KIND_REFLEX[b.kind[i]]), fortitude = max(fortitude, KIND_FORTITUDE[b.kind[i]]);
    }
    for (int i = 0; i < path.count; i++) {
        int k = path.levels[i] && path.row[i] != 255 ? class_of(path.row[i]) : CLASSES;
        if (k >= CLASSES) continue;
        reflex = max(reflex, REFLEX[k]);
        fortitude = max(fortitude, FORTITUDE[k]);
        if (k == MINION) nonheroic += path.levels[i];
    }
    int level = built ? b.heroic : max(sheet.level - nonheroic, 0);
    int size = sheet.size == 4 ? 5 : sheet.size >= 5 ? 10 : 0;
    s.threshold = (u16)max(10 + level + fortitude + sheet.mods[2] + size + 5 * has(&t, F_IMPROVED_THRESHOLD), 1);
    int tougher = 0;
    s.flags = (u8)((s.flags & ~(SG_PARTY | SG_SURGE)) | SG_KNOWN | (ours ? SG_PARTY : 0) | (has(&t, F_VITALITY_SURGE) ? SG_SURGE : 0));
    if (!ours) s.flags = (u8)((s.flags & ~(SG_TALENT | SG_FEAT | SG_POWER)) | (built || (!o->enemies && (!npc_shift || b.state >= BUILD_READY)) ? SG_BUILT : 0));

    // A new game: the player is a Jedi of the first level, and says what he became after that.
    // The script asks only once. Another try follows in case a scene was in the way.
    if (c->side & SIDE_PLAYER && sheet.level == 1 && jedi_only && !fights && !looking.on && !(t.bits & TL_ASKED)) {
        if (!t.asked) t.asked = now + 3000;
        else if (passed(now, t.asked)) start_script(c->id, NO_ID, ROW_MENU, 1, 0, 0), t.asked = now + 20000;
    }
    if (sheet.level > 1) t.bits |= TL_ASKED;

    // What the hits of others and of the character itself need to know.
    int weapon = sheet.weapons[0].flags & 1 ? sheet.weapons[0].delivery : FISTS, two = sheet.weapons[1].flags & 1;
    if (square(a.vel[0]) + square(a.vel[1]) > 0.25f) t.still = t.ran = now;
    int runs = !passed(now, t.ran + 2000);
    t.charisma = sheet.mods[5], t.level = sheet.level, read_window(&t, o->window);
    t.bits &= (u8)~(TL_OPEN | TL_DARK | TL_FAITH | TL_ZEAL | TL_DROID);
    u32 cc = has(&t, F_ACROBATIC_RECOVERY) ? a.cc & ~64u : a.cc;
    if (cc || s.step >= 5 || !passed(now, t.open_until) || !passed(now, t.stun_until)) t.bits |= TL_OPEN;
    if (sheet.good_evil < 40) t.bits |= TL_DARK;
    if (sheet.good_evil > 60) t.bits |= TL_FAITH;
    if (sheet.race == 5) t.bits |= TL_DROID;
    if (party->zeal && ours) t.bits |= TL_ZEAL;
    t.more = (u8)((t.more & ~(TM_SABER | TM_RUNS | TM_PARTY)) | (weapon == SABER ? TM_SABER : 0) | (runs ? TM_RUNS : 0) | (ours ? TM_PARTY : 0));
    if (fights && !(t.more & TM_FIGHTS)) t.fight_at = now, t.more |= TM_FIGHTS;
    if (!fights) {
        t.more &= (u8)~TM_FIGHTS;
        t.bits &= (u8)~TL_SPARED;
        // What works once in every fight is ready again.
        for (int i = 0; i < WAITS; i++) if (t.wait[i] && ACT[(t.wait[i] >> 24) - 1].fight) t.wait[i] = 0;
    }
    for (int i = 0; i < WAITS; i++) if (t.wait[i] && (t.wait[i] & 0xFFFFFF) <= now / 1000) t.wait[i] = 0;
    int first = fights && !passed(now, t.fight_at + 10000);

    // The way back up the track.
    u32 wait = (u32)o->recover * (has(&t, F_SHAKE_IT_OFF) ? 500 : 1000);
    if (!o->track) s.step = 0;
    if (s.flags & SG_HIT) {
        s.recover = t.moved + wait, s.flags &= ~SG_HIT;
        if (!passed(s.recover, t.hold_until)) s.recover = t.hold_until;
    }
    if (s.step && passed(now, s.recover)) {
        s.step--;
        s.recover = now + wait;
        s.flags &= ~SG_FLOORED;
    }

    int penalty = PENALTY[min(s.step, 5)];
    int ac = -penalty, attack = -penalty, save = -penalty;
    if (looking.on) shape.b.count = 0, looking.ac = looking.save = looking.tougher = 0;
    LOOK(WHY_TRACK);
    // Reflex Defense counts the level or the armor, whichever is higher.
    int armor = max(sheet.defense_base - 10, 0), counts = (level * o->share + 50) / 100, body = o->defenses ? counts + reflex : 0, cut = 0;
    // The talents count only what somebody wears. `armor` also has the natural armor, the class bonus of
    // the game and, in KOTOR II, a part of the player's level. With those the level would count twice.
    int worn = min(max(t.asked_name / WORN_ONE - 1, 0), armor);
#ifndef K1
    // KOTOR II adds a part of the player's level to the Defense of its enemies, which is about as much as their
    // own level. The setting takes the same share from it. Nobody can read which part of the number that is, but
    // the fighters of the spawn menu and those who were in the party have none.
    if (!ours && o->defenses && !(b.version & BUILD_EXACT)) cut = min(own_level - (own_level * o->share + 50) / 100, armor - worn);
#endif
    int best = max(armor - cut, body);
    if (has(&t, F_ARMORED_DEFENSE)) best = max(best, worn + counts / 2);
    if (has(&t, F_IMPROVED_ARMORED_DEFENSE)) best = max(best, body + worn / 2);
    // Only a script can read it, and an opponent has to ask (TAG_NAME). The party can change its armor, so it is asked again.
    u32 beat_of = now / 250 + c->id;
    if (fights && !looking.on && has(&t, F_ARMORED_DEFENSE) && a.target != NO_ID && a.target != c->id && asked_now < 4 && beat_of % (t.asked_name < WORN_ONE ? 16 : 128) == 0 && (ours || t.asked_name < WORN_ONE))
        asked_now++, start_script(a.target, c->id, ROW_DO, DO_WORN, 0, 0);
    int lift = min(best - armor, 30);
    ac += lift, looking.ac += lift;  // the report has a line of its own for this
    int damage = 0;
    noting.on = c->id == note_id, noting.attack = noting.damage = 0;
    if (noting.on) {
        const Weapon *w = &sheet.weapons[0];
        int class = path.count && path.row[path.count - 1] != 255 ? class_of(path.row[path.count - 1]) : CLASSES;
        memset(&noted, 0, sizeof noted);
        Fighter *n = &noted.f;
        n->id = c->id, n->level = sheet.level, n->class = (u8)class, n->flags = ours ? FIGHTER_PARTY : 0, n->weapon = (u8)weapon, n->bab = (u8)min(sheet.bab, 255);
        if (w->flags & 1) n->dice = w->a[5], n->die = w->a[6], n->bonus_dice = w->a[7], n->bonus_die = w->a[8], n->plus_damage = (i8)w->a[9], n->plus_attack = (i8)w->a[10], n->threat = w->a[12], n->times = w->a[13];
        for (int i = 0; i < LINES_ALL; i++) n->lines |= (u16)(line_rank(c->id, i) << 2 * i);
        memset(n->kind, 255, sizeof n->kind);
        if (ours) for (int i = 0, k = 0; i < path.count && k < 3; i++) { int kind = path.row[i] == 255 ? NO_KIND : kind_of(class_of(path.row[i])); if (kind < ALL_KINDS) n->kind[k] = (u8)kind, n->levels[k++] = path.levels[i]; }
        else if (built) memcpy(n->kind, b.kind, 3), memcpy(n->levels, b.levels, 3), n->flags |= b.boss ? FIGHTER_BOSS : 0, n->counts = (u16)(min(count_of(&t, 0), 31) | min(count_of(&t, POOL_FEATS), 63) << 5 | min(count_of(&t, POOL_POWERS), 31) << 11);
        // Abilities first, and then the talents, because they say more than the feats.
        for (int look = 0, k = 0; look < 3; look++)
            for (int f = 0; f < FEATS && k < MOST_KNOWS; f++) {
                if (!t.has[f >> 5]) { f |= 31; continue; }
                if (has(&t, f) && (NEEDS[f].act != 255 ? 0 : is_talent(f) || is_feature(f) ? 1 : 2) == look) n->knows[k++] = (u16)(f + 1);
            }
        n->defense = sheet.defense, n->effects = sheet.attack_effects, n->strength = sheet.mods[0], n->dexterity = sheet.mods[1];
    }
    NOTE(WHY_TRACK);
    damage = o->half ? level / 2 : 0;
    NOTE(WHY_LEVEL);
    // The attack bonus of the game grows with the class, and its saving throws by a third or a half of the level.
    if (b.shift) attack += part_of(sheet.bab * b.shift, own_level), save += part_of(b.shift * 5, 12);
    NOTE(WHY_SHIFT);
    LOOK(WHY_SHIFT);

    // The talents and feats that only change a number.
    int arts = has(&t, F_MARTIAL_ARTS_1) + has(&t, F_MARTIAL_ARTS_2) + has(&t, F_MARTIAL_ARTS_3);
    int saber = has(&t, F_LIGHTSABER_DEFENSE_1) + has(&t, F_LIGHTSABER_DEFENSE_2) + has(&t, F_LIGHTSABER_DEFENSE_3);
    ac += has(&t, F_IMPROVED_DEFENSES), save += has(&t, F_IMPROVED_DEFENSES);
    LOOK(F_IMPROVED_DEFENSES);
    ac += has(&t, F_DODGE);
    LOOK(F_DODGE);
    ac += has(&t, F_SECOND_SKIN);
    LOOK(F_SECOND_SKIN);
    ac += arts;
    LOOK(F_MARTIAL_ARTS_1);
    save += 2 * has(&t, F_RESIST_DARK_SIDE);
    LOOK(F_RESIST_DARK_SIDE);
    if (weapon == SABER) ac += two && has(&t, F_JARKAI) ? 2 * saber : saber;
    else damage += 2 * has(&t, F_WEAPON_SPECIALIZATION);
    LOOK(F_LIGHTSABER_DEFENSE_1);
    NOTE(F_WEAPON_SPECIALIZATION);
    if (weapon == FISTS) damage += arts;
    NOTE(F_MARTIAL_ARTS_1);
    if (weapon != BLASTER) damage += has(&t, F_MELEE_SMASH);
    NOTE(F_MELEE_SMASH);
    if (weapon == BLASTER) {
        Actor foe;
        attack += has(&t, F_TRIGGER_WORK);
        NOTE(F_TRIGGER_WORK);
        if (has(&t, F_POINT_BLANK_SHOT) && a.target != NO_ID && read_actor_summary(a.target, &foe) >= 0 && near(a.pos, foe.pos, 10))
            attack++, damage++;
        NOTE(F_POINT_BLANK_SHOT);
        if (sheet.threat) damage += 2 * has(&t, F_GUN_CLUB);
        NOTE(F_GUN_CLUB);
    }
    if (has(&t, F_SKIRMISHER) && runs) attack++;
    NOTE(F_SKIRMISHER);
    for (u32 i = 0; i < sizeof PASSIVES / sizeof *PASSIVES; i++) {
        const Passive *p = &PASSIVES[i];
        if (!has(&t, p->feat)) continue;
        int counts = 0;
        switch (p->when) {
        case C_ALWAYS: counts = 1; break;
        case C_SABER: counts = weapon == SABER; break;
        case C_ONE_SABER: counts = weapon == SABER && !two; break;
        case C_TWO_WEAPONS: counts = two; break;
        case C_MELEE: counts = weapon != BLASTER; break;
        case C_FISTS: counts = weapon == FISTS; break;
        case C_RANGED: counts = weapon == BLASTER; break;
        case C_CROWDED: counts = sheet.threat > 0; break;
        case C_MOVING: counts = runs; break;
        case C_FIRST: counts = first; break;
        case C_ALLY_DOWN: counts = ours && party->down; break;
        case C_HURT: counts = half_max(&a); break;
        case C_STILL: counts = passed(now, t.still + AIM_MS); break;
        case C_DARK: counts = (t.bits & TL_DARK) != 0; break;
        case C_LIGHT: counts = (t.bits & TL_FAITH) != 0; break;
        case C_ARMOR: counts = worn > 0; break;
        case C_DOWN: counts = s.step > 0; break;
        case C_DEXTERITY: if (weapon == SABER) damage += max(sheet.mods[1] - sheet.mods[0], 0); break;
        }
        if (counts) ac += p->ac, attack += p->attack, save += p->save, damage += p->damage, tougher += p->threshold;
        NOTE(p->feat);
        LOOK(p->feat);
    }
    // The features of the classes that grow with the levels: 1 at the second level, and up to 5.
    if (ours || built) {
        if (runs) ac += RANK(KIND_ACE_PILOT);
        LOOK(F_VEHICLE_DODGE);
        if (half_max(&a)) ac += RANK(KIND_OUTLAW);
        LOOK(F_FUGITIVE);
        ac += min(ours ? party->standing - 1 : 1, max(RANK(KIND_CRIME_LORD), RANK(KIND_OFFICER)));
        LOOK(F_COMMAND_COVER);
        if (weapon == BLASTER && (sheet.weapons[0].wield == 5 || sheet.weapons[0].wield == 6)) damage += RANK(KIND_GUNSLINGER);
        NOTE(F_TRUSTY_SIDEARM);
        if (first) damage += RANK(KIND_ASSASSIN);
        NOTE(F_DEADLY_AIM);
        if (first) damage += RANK(KIND_VANGUARD), attack += RANK(KIND_VANGUARD);
        NOTE(F_SURPRISE_ATTACK);
        save += RANK(KIND_INDEPENDENT_DROID);
        LOOK(F_INDEPENDENT_SPIRIT);
        tougher += 2 * RANK(KIND_MARTIAL_ARTS_MASTER);
        LOOK(F_TOUGH_AS_DURASTEEL);
        if (ours && party->share_by != NO_ID && party->share_by != c->id) attack += party->share, damage += party->share;
        NOTE(F_SHARE_TALENT);
        if (ours && party->lead_by != NO_ID) ac += 2;
        LOOK(F_LEAD_INFILTRATOR);
        if (ours && sheet.race == 5) attack += party->network, damage += party->network, ac += party->network;
        NOTE(F_NETWORKED_MIND);
        LOOK(F_NETWORKED_MIND);
        if (t.foe && a.target == t.foe) attack += max(RANK(KIND_BOUNTY_HUNTER), 1), ac += max(RANK(KIND_BOUNTY_HUNTER), 1);
        NOTE(F_FAMILIAR_FOE);
        LOOK(F_FAMILIAR_FOE);
    }
    s.threshold = (u16)(s.threshold + tougher);
    for (int i = 0; i < BUFFS; i++) {
        if (!t.buff_of[i]) continue;
        if (passed(now, t.buff[i].until)) { t.buff_of[i] = 0; continue; }
        ac += t.buff[i].ac, attack += t.buff[i].attack, save += t.buff[i].save, damage += t.buff[i].damage;
        NOTE(feat_of(t.buff_of[i]));
        LOOK(feat_of(t.buff_of[i]));
    }
    if (!passed(now, t.open_until)) ac -= 2;
    LOOK(WHY_OPEN);
    if (ours) {
        damage += party->damage;
        NOTE(F_IGNITE_FERVOR);
        if (party->cover_by != NO_ID && party->cover_by != c->id) ac++;
        LOOK(F_COVER_FIRE);
        if (party->team_by != NO_ID && party->team_by != c->id) ac++;
        LOOK(F_ONE_FOR_THE_TEAM);
        if (party->fame_by != NO_ID && party->fame_by != c->id) damage++;
        NOTE(F_SHARED_NOTORIETY);
    } else {
        int fear = 0;
        for (int i = 0; i < party->fears; i++) if (party->fear[i].level >= sheet.level && near(a.pos, party->fear[i].at, 10)) fear = max(fear, party->fear[i].much);
        attack -= fear;
        NOTE(F_INSPIRE_FEAR_1);
    }
    // Only the report wanted to know. Nothing changes.
    if (looking.on) {
        Body *x = &shape.b;
        memset(x->kind, 255, sizeof x->kind);
        if (ours) for (int i = 0, k = 0; i < path.count; i++) {
            // The same class can come back, and then its levels belong together.
            int kind = path.row[i] == 255 ? NO_KIND : kind_of(class_of(path.row[i])), at = 0;
            if (kind >= ALL_KINDS) continue;
            while (at < k && x->kind[at] != kind) at++;
            if (at == k) { if (k == 5) continue; k++; }
            x->kind[at] = (u8)kind, x->levels[at] = (u8)(x->levels[at] + path.levels[i]);
        }
        else if (built) memcpy(x->kind, b.kind, 3), memcpy(x->levels, b.levels, 3);
        x->id = c->id;
        x->hp = (i16)min(a.hp / 100, 32000), x->max_hp = (i16)min(a.max_hp / 100, 32000), x->fp = (i16)min(a.fp / 100, 32000), x->max_fp = (i16)min(a.max_fp / 100, 32000);
        x->defense = sheet.defense, x->base = sheet.defense_base, x->dex = sheet.defense_dex, x->share = (u8)o->share, x->cut = (u8)cut;
        memcpy(x->saves, sheet.saves, sizeof x->saves);
        x->resist = (i16)(sheet.force_resistance ? max(min(sheet.force_resistance - sheet.level - 5, 15), 0) : 0);
        x->own_ac = old.ac, x->own_save = old.save;
        x->threshold = s.threshold, x->bab = sheet.bab;
        memcpy(x->abilities, sheet.abilities, 6), memcpy(x->mods, sheet.mods, 6);
        x->level = sheet.level, x->own_level = (u8)own_level, x->counts = (u8)level;
        x->flags = (u8)((ours ? FIGHTER_PARTY : 0) | (built && b.boss ? FIGHTER_BOSS : 0) | (o->defenses ? 0 : BODY_NO_LEVEL));
        x->reflex = (u8)reflex, x->fortitude = (u8)fortitude, x->armor = (u8)min(armor, 255), x->size = (u8)size;
        x->step = s.step, x->good_evil = sheet.good_evil, x->race = sheet.race, x->lift = (i8)lift;
        x->tough = (u8)(5 * has(&t, F_IMPROVED_THRESHOLD));
        send(&shape.n, 10, 72 + x->count * (int)sizeof(Detail));
        struct { Notice n; Knows k; } knows;
        memset(&knows, 0, sizeof knows);
        knows.k.id = c->id, memcpy(knows.k.has, t.has, sizeof t.has);
        for (int i = 0; i < ASKED_FEATS; i++) if (has_feat(c->id, ASKED_FEAT[i]) == 1) put(knows.k.feats, i);
        for (int i = 0; i < ASKED_POWERS; i++) if (has_power(c->id, ASKED_POWER[i]) == 1) put(knows.k.powers, i);
        send(&knows.n, 11, sizeof(Knows));
        return;
    }
    if (t.more & TM_MELEE_HIT) {
        t.more &= (u8)~TM_MELEE_HIT;
        if (has(&t, F_DJEM_SO)) add_buff(&t, BY_DJEM_SO, now, 4, 0, 2, 0, 2), flash(c->id, c->id, F_DJEM_SO, FLASH_PASSIVE);
    }

    // kjk does not always add up two changes of the same kind. So each set of changes is whole,
    // and kjk_tick ends the set before it, which it knows by its earlier end.
    RoundMod m;
    memset(&m, 0, sizeof m);
    m.kind = ROUND_MOD;
    m.actor = c->id;
    int extra = !passed(now, t.extra_until), was_extra = (t.more & TM_EXTRA) != 0;
    ac = max(min(ac, 60), -60), attack = max(min(attack, 60), -60), save = max(min(save, 60), -60), damage = max(min(damage, 60), -60);
    keep_force(c->id, &sheet, &t, &s, a.max_fp, now);
    if (noting.on) noted.f.attack = (i8)attack, noted.f.damage = (i8)damage;
    noting.on = 0;
    if (ac != s.ac || attack != s.attack || save != s.save || damage != s.damage || extra != was_extra || passed(now + 1500, s.until)) {
        u64 end = (now64 / 1000 + CHANGES_S) * 1000 + MARK_MS;
        if (!passed((u32)end, s.until + 1000)) end += (s.until + 1000) - (u32)end;
        m.expires = end;
        m.ac = (i16)ac, m.attack = (i16)attack, m.save = (i16)save, m.damage = (i16)damage, m.attacks = (i16)extra;
        if (ac || attack || save || damage || extra) emit_sim_cmd(&m, sizeof m);
        s.until = (u32)end;
        s.ac = (i8)ac, s.attack = (i8)attack, s.save = (i8)save, s.damage = (i8)damage;
        t.more = (u8)((t.more & ~TM_EXTRA) | (extra ? TM_EXTRA : 0));
    }

    // Knocked down, or so frightened that the character does nothing.
    int fell = t.bits & TL_FELL && s.step < 5 && !has(&t, F_ACROBATIC_RECOVERY);  // not when helpless, see below
    t.bits &= (u8)~TL_FELL;
    if (fell || !passed(now, t.stun_until)) {
        memset(&m, 0, sizeof m);
        m.kind = ROUND_MOD;
        m.flags = fell ? MOD_KNOCKDOWN : MOD_STUN;
        m.actor = c->id;
        m.expires = now64 + (fell ? 2000 : 600);
        emit_sim_cmd(&m, sizeof m);
    }

    // Helpless: the character stands there stunned. A step above that, it moves at half speed.
    // It must not lie on the floor: kjk begins every death from a standing pose, and pulls a body that
    // dies lying down upright in one frame, which throws the ragdoll into the air.
    if (s.step >= 5 && !(s.flags & SG_FLOORED)) {
        memset(&m, 0, sizeof m);
        m.kind = ROUND_MOD;
        m.flags = MOD_STUN;
        m.actor = c->id;
        m.expires = now64 + FLOOR_MS;
        emit_sim_cmd(&m, sizeof m);
        s.flags |= SG_FLOORED;
        s.recover = now + FLOOR_MS;
    }
    if (s.step == 4 && old.step != 4 && !has(&t, F_SUREFOOTED)) start_script(c->id, NO_ID, ROW_DO, DO_SLOW, 50, (float)max((int)(s.recover - now), 0) / 1000.0f);
    if (t.more & TM_SLOW) t.more &= (u8)~TM_SLOW, start_script(c->id, NO_ID, ROW_DO, DO_SLOW, 50, 6), add_buff(&t, BY_SLOW, now, 6, 0, 0, 0, 0);
    int flow_ = 0;
    if (has(&t, F_FORCE_TECHNIQUE)) for (int i = 0; i < 4; i++) { static const u8 K[4] = {KIND_FORCE_ADEPT, KIND_JEDI_KNIGHT, KIND_SITH_APPRENTICE, KIND_IMPERIAL_KNIGHT}; int n = kinds[K[i]]; flow_ = max(flow_, n < 2 ? 0 : 1 + (n >= 6) + (n >= 10)); }
    int speed = 15 * has(&t, F_LONG_STRIDE) + 10 * has(&t, F_JUGGERNAUT) + 10 * has(&t, F_SOKAN) + 10 * has(&t, F_FLEET_FOOTED);
    int skill = ours ? max(2 * RANK(KIND_IMPROVISER), RANK(KIND_CHARLATAN)) : 0;
    if ((speed || skill) && passed(now, t.speed_at)) {
        if (speed) start_script(c->id, NO_ID, ROW_DO, DO_SPEED, (float)speed, 120);
        if (skill) start_script(c->id, NO_ID, ROW_DO, DO_SKILLS, (float)skill, 120);
        t.speed_at = now + 120000;
    }

    // Force points that come back in a fight: a hundredth for each step of time.
    int flow = flow_ + has(&t, F_TELEKINETIC_POWER) + has(&t, F_FORCE_POWER_ADEPT) + has(&t, F_EMBRACE_DARK_SIDE) + has(&t, F_DARK_SIDE_ADEPT) + has(&t, F_DARK_SIDE_MASTER) + has(&t, F_STRONG_IN_THE_FORCE);
    if (flow && fights && (now / 250) % 12 == 0) s.fp = (i16)min(s.fp + flow * 10, 30000);

    if ((ours ? o->wind_companions && !(c->side & SIDE_PLAYER) : built && b.boss && o->enemies > 1 && c->side & SIDE_HOSTILE) && fights && catch_wind(&s, &t, &a, &sheet, now, o->wind)) wind_extras(c->id, &s, &t, now), flash(c->id, c->id, X_WIND, FLASH_USED);

    if (!had || differs(&s, &old, sizeof s)) write_component(c->id, 0, &s, sizeof s);
    if (!knew || differs(&t, &t_old, sizeof t)) write_component(c->id, 1, &t, sizeof t);
}

// The page of numbers.
static void tell_stats(u32 id, const Actor *a, const Sheet *sheet, const Talents *t, const u32 *known, u32 now, const Options *o)
{
    struct { Notice n; Stats x; } tell;
    Stats *x = &tell.x;
    Saga s;
    if (read_component(id, 0, &s, sizeof s) != sizeof s) return;
    memset(&tell, 0, sizeof tell);
    x->threshold = (i16)s.threshold, x->defense = sheet->defense;
    memcpy(x->saves, sheet->saves, sizeof x->saves);
    int points = max(a->max_hp / 100 / 4, sheet->abilities[2]);
    x->heal = (i16)(points + points * (50 * has(t, F_FORCE_RECOVERY) + 25 * has(t, F_FAST_SURGE) + 50 * has(t, F_IMPETUOUS_MOVE)) / 100);
    x->wind = passed(now, s.wind_at) ? 0 : (u16)min((int)((s.wind_at - now + 999) / 1000), 60000);
    x->ac = s.ac, x->attack = s.attack, x->save = s.save, x->damage = s.damage;
    x->force = (i8)(force_checks ? min(force_bonus(id, sheet, t, s.step), 127) : 0);
    Path path;
    u8 kinds[ALL_KINDS];
    path_of(id, sheet, t->name, &path), level_kinds(&path, kinds);
    x->words = (i8)(5 + sheet->mods[5] + (has(t, F_FORCE_PERSUASION) ? max(sheet->mods[4], 0) : 0) + 2 * has(t, F_NOTORIOUS) + 2 * has(t, F_FORCE_OF_PERSONALITY) + (has(t, F_SWINDLE) ? RANK(KIND_CHARLATAN) : 0));
    x->half = (i8)(o->half ? s.threshold ? sheet->level / 2 : 0 : 0);
    x->step = s.step, x->recover = (u8)(s.step ? seconds_to(now, s.recover) : 0), x->level = sheet->level, x->bab = (u8)min(sheet->bab, 255);
    for (int f = 0; f < ENTRIES; f++) if (bit(known, f)) { if (is_talent(f)) x->talents++; else if (is_feat(f)) x->feats++; else x->powers++; }
    for (int i = 0; i < BUFFS && x->count < MOST_EFFECTS; i++) {
        if (!t->buff_of[i] || passed(now, t->buff[i].until)) continue;
        Effect e = {(u16)feat_of(t->buff_of[i]), (u8)seconds_to(now, t->buff[i].until), 0, t->buff[i].ac, t->buff[i].attack, t->buff[i].save, t->buff[i].damage};
        x->effect[x->count++] = e;
    }
    if (!passed(now, t->open_until) && x->count < MOST_EFFECTS) { Effect e = {X_OPEN, (u8)seconds_to(now, t->open_until), 0, -2, 0, 0, 0}; x->effect[x->count++] = e; }
    // What the party gives as long as somebody stands.
    static const struct { u16 feat; u8 others; i8 ac, damage; } GIVES[] = {{F_IGNITE_FERVOR, 0, 0, 2}, {F_INSPIRE_ZEAL, 0, 0, 0}, {F_ONE_FOR_THE_TEAM, 1, 1, 0}, {F_SHARED_NOTORIETY, 1, 0, 1}};
    Combatant all[MOST_NEAR];
    int count = min(list_active_combatants(all, MOST_NEAR), MOST_NEAR);
    for (u32 k = 0; k < sizeof GIVES / sizeof *GIVES; k++)
        for (int i = 0; i < count; i++) {
            Talents his;
            if (!(all[i].side & SIDE_PARTY) || !(all[i].side & SIDE_ALIVE) || all[i].side & SIDE_DOWNED || (GIVES[k].others && all[i].id == id)) continue;
            if (read_component(all[i].id, 1, &his, sizeof his) != sizeof his || !has(&his, GIVES[k].feat) || x->count >= MOST_EFFECTS) continue;
            Effect e = {GIVES[k].feat, ALWAYS, 0, GIVES[k].ac, 0, 0, GIVES[k].damage};
            x->effect[x->count++] = e;
            break;
        }
    send(&tell.n, 5, sizeof(Stats));
}

// The abilities that somebody used, the moves that go on, and what an attacker gets back for his
// last hit. This runs about twelve times a second, so that a move follows the button at once.
static void orders(u32 now, const Options *o, const Combatant *all, int count, u32 actor, u32 aim)
{
    for (int i = 0; i < count; i++) {
        Talents t;
        if (!(all[i].side & SIDE_ALIVE) || read_component(all[i].id, 1, &t, sizeof t) != sizeof t) continue;
        // An ability that a member of the party used on itself (override/sge_act.nss).
        Sheet sheet;
        if (all[i].side & SIDE_PARTY && !(all[i].side & SIDE_DOWNED) && read_sheet(all[i].id, &sheet) >= 0) {
            int speaks = (int)(sheet.immunity >> 45) & 1, heard = (t.more & TM_HEARD) != 0;
            if (speaks != heard) {
                t.more ^= TM_HEARD;
                int said = (int)(sheet.immunity >> 36 & 511), act = said - script_row(1, ACT_AT);
                act = speaks ? act_at(act) : -1;
                if (speaks && said > 0 && said <= NAME_PLAYER) t.name = (u8)said;
                if (speaks && act >= 0 && act < ACTS) t.order = (u8)(act + 1), t.order_by = all[i].id;
                write_component(all[i].id, 1, &t, sizeof t);
            }
        }
        if (t.flare[0]) {
            for (int k = 0; k < FLARES; k++) if (t.flare[k]) flash(all[i].id, all[i].id, t.flare[k] - 1, FLASH_PASSIVE);
            memset(t.flare, 0, sizeof t.flare);
            write_component(all[i].id, 1, &t, sizeof t);
        }
        if (!t.order && !t.owed) continue;
        int n = t.order - 1, owed = t.owed;
        u32 by = t.order_by, to = t.owed_to;
        t.order = 0, t.owed = 0;
        write_component(all[i].id, 1, &t, sizeof t);
        if (n == WIND) use_wind(all[i].id, now, o->wind, all, count);
        else if (n >= 0 && n < ACTS) perform(n, by, by == actor ? aim : NO_ID, now, all, count, 0);
        Talents his;
        if (owed & OW_REDIRECT) start_script(all[i].id, to, ROW_DO, DO_HURT, (float)(8 + t.level / 2), 0), flash(to, all[i].id, F_REDIRECT_SHOT, FLASH_PASSIVE);
        if (owed & (OW_FAVOR | OW_WARRIOR) && read_component(to, 1, &his, sizeof his) == sizeof his) {
            if (owed & OW_FAVOR) add_buff(&his, BY_FAVOR, now, 4, 0, 3, 0, 0), flash(to, to, F_FORTUNES_FAVOR, FLASH_PASSIVE);
            if (owed & OW_WARRIOR) add_buff(&his, BY_WARRIOR, now, 4, 0, 0, 0, 2), flash(to, to, F_STELLAR_WARRIOR, FLASH_PASSIVE);
            write_component(to, 1, &his, sizeof his);
        }
    }
    for (int i = 0; i < count; i++) if (all[i].side & SIDE_PARTY && all[i].side & SIDE_ALIVE) beat(all[i].id, now, all, count);
}

// What each member of the party does for the others.
static void see_party(Party *party, const Combatant *all, int count)
{
    memset(party, 0, sizeof *party);
    party->cover_by = party->team_by = party->fame_by = party->share_by = party->lead_by = NO_ID;
    for (int i = 0; i < count; i++) {
        u16 side = all[i].side;
        Talents t;
        if (!(side & SIDE_PARTY)) continue;
        if (side & SIDE_DOWNED) party->down = 1;
        if (!(side & SIDE_ALIVE) || side & SIDE_DOWNED || read_component(all[i].id, 1, &t, sizeof t) != sizeof t) continue;
        party->damage = max(party->damage, 2 * has(&t, F_IGNITE_FERVOR));
        party->zeal |= has(&t, F_INSPIRE_ZEAL);
        Actor a;
        Sheet sheet;
        if (has(&t, F_COVER_FIRE) && side & SIDE_FIGHTS && read_sheet(all[i].id, &sheet) >= 0 && sheet.weapons[0].delivery == BLASTER) party->cover_by = all[i].id;
        if (has(&t, F_ONE_FOR_THE_TEAM)) party->team_by = all[i].id;
        if (has(&t, F_SHARED_NOTORIETY)) party->fame_by = all[i].id;
        party->standing++;
        if (has(&t, F_LEAD_INFILTRATOR)) party->lead_by = all[i].id;
        if ((has(&t, F_SHARE_TALENT) || has(&t, F_NETWORKED_MIND)) && read_sheet(all[i].id, &sheet) >= 0) {
            Path path;
            u8 kinds[ALL_KINDS];
            path_of(all[i].id, &sheet, t.name, &path), level_kinds(&path, kinds);
            if (has(&t, F_SHARE_TALENT)) party->share_by = all[i].id, party->share = 1 + (kinds[KIND_OFFICER] >= 6);
            if (has(&t, F_NETWORKED_MIND)) party->network = 1 + (kinds[KIND_DROID_COMMANDER] >= 6);
        }
        if (has(&t, F_INSPIRE_FEAR_1) && party->fears < 4 && read_actor_summary(all[i].id, &a) >= 0) {
            memcpy(party->fear[party->fears].at, a.pos, sizeof a.pos);
            party->fear[party->fears].level = t.level;
            party->fear[party->fears++].much = has(&t, F_INSPIRE_FEAR_3) ? 4 : has(&t, F_INSPIRE_FEAR_2) ? 2 : 1;
        }
    }
}

EXPORT(kjk_on_action) i32 kjk_on_action(const ActionCtx *in, u32 in_len, EffectCmds *out, u32 out_len)
{
    u32 now = (u32)in->now, actor = in->actor;
    u64 now64 = in->now;
    Options o;
    seat_of = in->reserved & 255;
    o.track = SETTING("condition_track", 1);
    o.defenses = SETTING("saga_defenses", 1);
    o.share = max(min(signed_setting("defense_share", 13, 75), 100), 0);
    o.half = SETTING("half_level", 1);
    o.recover = max(SETTING("recover_seconds", 6), 1);
    o.wind = max(SETTING("wind_minutes", 10), 1);
    o.wind_companions = SETTING("companions_wind", 1);
    o.enemies = max(min(SETTING("enemy_classes", 2), 3), 0);
    o.companions = SETTING("companions_talents", 1);
    o.window = SETTING("single_hits", 1) ? ONE_HIT : max(min(SETTING("add_up_seconds", 10), 60), 0);
    npc_shift = max(min(signed_setting("npc_level", 9, 0), MOST_SHIFT), -MOST_SHIFT);
    force_checks = SETTING("use_the_force", 1), vanilla_powers = SETTING("vanilla_powers", 0);

    if (in->tag == TAG_NAME && in->len >= 8) {
        // The report of the fight wants to know what somebody is called. An opponent asks, because
        // what a character does to himself never comes to kjk_on_damage.
        u32 who[2];
        memcpy(who, (const u8 *)in + sizeof *in, 8);
        start_script(who[1], who[0], ROW_DO, DO_TELL, 0, 0);
        return 0;
    }
    if (in->tag == TAG_GEAR && in->len >= 8) {
        // What somebody wears and holds. Only a script can read that, and it answers the way of a name.
        u32 who[2];
        memcpy(who, (const u8 *)in + sizeof *in, 8);
        start_script(who[1], who[0], ROW_DO, DO_GEAR, 0, 0);
        return 0;
    }
    if (in->tag == TAG_BUILD) {
        // The whole build of somebody whom the rules know already.
        u32 who;
        if (in->len < 4) return 0;
        memcpy(&who, (const u8 *)in + sizeof *in, 4);
        Combatant all[MOST_NEAR];
        Saga s;
        int count = min(list_active_combatants(all, MOST_NEAR), MOST_NEAR);
        for (int i = 0; i < count; i++) {
            int ours = all[i].side & SIDE_PARTY;
            if (all[i].id != who || read_component(who, 0, &s, sizeof s) != sizeof s || !(s.flags & SG_KNOWN) || !ours != !(s.flags & SG_PARTY)) continue;
            if (!ours && (!(s.flags & SG_BUILT) || off_level(who))) continue;
            Party party;
            see_party(&party, all, count);
            looking.on = 1;
            update(&all[i], now, now64, &o, &party);
            break;
        }
        return 0;
    }
    if (in->tag == TAG_SPAWN) {
        // The spawn menu (sge_sp_menu). It does not open during a fight.
        Actor me;
        if (read_actor_summary(actor, &me) >= 0 && me.hp > 0 && me.combat_until <= now64) start_script(actor, NO_ID, ROW_DO, DO_SPAWN, 0, 0);
        return 0;
    }
    if (in->tag == TAG_CLASS || in->tag >= TAG_LEARN) {
        // The menus. The talent menu works while the game is paused.
        const u8 *said = (const u8 *)in + sizeof *in;
        // The menus can be about anybody in the party. The player's own data remembers whom.
        u32 members[4] = {actor, NO_ID, NO_ID, NO_ID};
        int people = 1, chosen = 0;
        Combatant all[MOST_NEAR];
        int count = in->tag == TAG_CLASS ? 0 : min(list_active_combatants(all, MOST_NEAR), MOST_NEAR);
        for (int i = 0; i < count && people < 3; i++) {
            Talents his;
            if (all[i].side & SIDE_PARTY && all[i].side & SIDE_ALIVE && all[i].id != actor && read_component(all[i].id, 1, &his, sizeof his) == sizeof his) members[people++] = all[i].id;
        }
        if (in->tag != TAG_CLASS) {
            Talents mine;
            if (read_component(actor, 1, &mine, sizeof mine) != sizeof mine) return 0;
            int press = in->tag - TAG_WHO, tag = in->tag;
            // The game's own pages show the player's character first, and a portrait shows another one.
            // Their order is that of the party, beginning with the one that the player controls.
            if (tag == TAG_HOME) { mine.viewed = mine.page_of = 0, write_component(actor, 1, &mine, sizeof mine); return 0; }
            if (tag == TAG_NEXT || tag == TAG_NEXT + 1) {
                u32 row_of_party[3] = {actor, NO_ID, NO_ID};
                int n = 1, own = 0, viewed = 0, k = tag - TAG_NEXT;
                for (int i = 1; i < people; i++) if (name_of(members[i]) == NAME_PLAYER) own = i;
                if (own) {
                    // The party goes round: first those after the controlled one, then the player's own
                    // character, and then those before it.
                    int before = 0;
                    for (int i = 1; i < people; i++) if (i != own && members[i] < actor) before = i;
                    if (!before && people > 2) row_of_party[n++] = members[3 - own];
                    row_of_party[n++] = members[own];
                    if (before) row_of_party[n++] = members[before];
                } else for (int i = 1; i < people; i++) row_of_party[n++] = members[i];
                for (int i = 0; i < n; i++) if (row_of_party[i] == mine.viewed) viewed = i;
                for (int i = 0; i < n; i++) if (i != viewed && !k--) { mine.viewed = row_of_party[i]; break; }
                mine.page_of = mine.viewed;
                write_component(actor, 1, &mine, sizeof mine);
                return 0;
            }
            if ((tag >= TAG_BUTTONS && tag <= TAG_STATS + 2 && tag != TAG_BUTTONS + 1 && tag != TAG_BUTTONS + 2) || tag == TAG_LEVEL) {
                // A menu opens about the character that the page shows.
                mine.page_of = mine.viewed ? mine.viewed : actor, write_component(actor, 1, &mine, sizeof mine);
            }
            if (press >= 0 && press < people) mine.page_of = members[press], write_component(actor, 1, &mine, sizeof mine);
            for (int i = 1; i < people; i++) if (members[i] == mine.page_of) chosen = i;
            actor = members[chosen];
        }
        int wanted = in->len > 1 ? said[0] | said[1] << 8 : ENTRIES;
        Actor a;
        Sheet sheet;
        if (read_actor_summary(actor, &a) < 0 || a.hp <= 0 || read_sheet(actor, &sheet) < 0) return 0;
        if (in->tag == TAG_CLASS) {
            if (a.combat_until <= now64) start_script(actor, NO_ID, ROW_MENU, 0, 0, 0);
            return 0;
        }
        struct { Notice n; Info info; } tell;
        Talents t;
        u32 known[KNOWN32];
        if (read_component(actor, 1, &t, sizeof t) != sizeof t) return 0;
        share_careers(all, count);
        known_feats(actor, known);
        talents_of(actor, &sheet, known, &tell.info);
        // The game goes on by a step for each input while a menu is open, so what was chosen can come now.
        if (t.learns[0] && a.combat_until <= now64) learn_next(actor, &t, known, &tell.info), write_component(actor, 1, &t, sizeof t);
        int waiting = 0;
        while (waiting < QUEUE && t.learns[waiting]) {
            int f = t.learns[waiting++] - 1;
            put(known, f), put(tell.info.has, f);
        }
        if (in->tag == TAG_LEARN && wanted < ENTRIES && waiting < QUEUE && may_learn(&tell.info, wanted)) {
            int pays;
            if (is_power(wanted)) pays = powers_left(&tell.info) > 0;
            else {
                int feats = is_feat(wanted);
                Points points = feats ? feats_of(&tell.info) : points_of(&tell.info);
                Owned owned;
                owned_by(&owned, &points, &tell.info, feats);
                pays = can_pay(&points, &owned, mask_of(&tell.info, wanted), feats);
            }
            if (pays) {
                t.learns[waiting++] = (u16)(wanted + 1), put(known, wanted);
                write_component(actor, 1, &t, sizeof t);
            }
        }
        if (waiting) talents_of(actor, &sheet, known, &tell.info);
        find_full(actor, &sheet, &tell.info);
        if (in->tag == TAG_PICK && wanted < OPTIONS && may_take(&tell.info, wanted) == TAKE_OK) {
            // The next level goes to this class. A script adds its row, which has no level yet.
            Path path;
            path_of(actor, &sheet, t.name, &path);
            int k = row_for(&path, wanted);
            int new_ = !path.count || k != path.row[path.count - 1];
            if (k >= 0) {
                Careers c;
                if (new_ && sheet.classes[2] != 255 && read_careers(actor, &c) && c.count < MOST_HELD) {
                    Held h = {t.name, (u8)k, 0};
                    c.held[c.count++] = h, c.change++;
                    keep_careers(&c, all, count);
                }
                start_script(actor, NO_ID, ROW_DO, DO_CLASS, (float)k, (float)new_);
            }
            tell.info.last = (u8)wanted, tell.info.last_kind = OPTION[wanted].kind;
        }
        tell.info.waiting = (u8)waiting;
        tell.info.droid |= (u8)((force_checks != 0) << 1 | (vanilla_powers != 0) << 2);
        // The skill, for the skill menu of the game (ui/skchrgen.toml) and the page STATS.
        Saga step;
        if (force_checks && sensitive(&tell.info)) tell.info.skill = (u8)(101 + max(min(force_bonus(actor, &sheet, &t, read_component(actor, 0, &step, sizeof step) == sizeof step ? step.step : 0), 100), -100));
        if (in->tag == TAG_STATS || (in->tag >= TAG_WHO && in->tag < TAG_LEVEL)) tell_stats(actor, &a, &sheet, &t, known, now, &o);
        for (int i = 0; i < people; i++) {
            Talents his;
            int known_ = read_component(members[i], 1, &his, sizeof his) == sizeof his;
            tell.info.party[i] = (u8)(!known_ || !his.name ? (i ? 2 : 1) : his.name == NAME_PLAYER ? 1 : his.name + 1);
        }
        tell.info.chosen = (u8)chosen;
        // The menu hears which button it was, and what the character knows now.
        tell.info.button = (u8)in->tag;
        memset(&tell.n, 0, sizeof tell.n);
        tell.n.kind = NOTICE, tell.n.seat = (u8)seat_of, tell.n.tag = 1, tell.n.len = sizeof(Info);
        emit_sim_cmd(&tell, sizeof tell);
        return 0;
    }

    Combatant all[MOST_NEAR];
    int count = min(list_active_combatants(all, MOST_NEAR), MOST_NEAR);
    u32 aim = NO_ID;  // the one under the crosshair of the player
    if (in->len >= 4) memcpy(&aim, (const u8 *)in + sizeof *in, 4);
    blade.who = actor, blade.style = in->len >= 8 ? ((const u8 *)in + sizeof *in)[4] : 0;

    if (in->tag == TAG_BEAT) {
        orders(now, &o, all, count, actor, aim);
        // The moves of everybody else go on here too. Without this an enemy leaps or stops, and never strikes.
        for (int i = 0; i < count; i++) if (!(all[i].side & SIDE_PARTY) && all[i].side & SIDE_ALIVE) beat(all[i].id, now, all, count);
        if (flashes.f.count) send(&flashes.n, 4, 4 + (int)flashes.f.count * (int)sizeof(Flash));
    if (rolls.r.count) send(&rolls.n, 7, 4 + (int)rolls.r.count * (int)sizeof(Roll));
        return 0;
    }

    Party party;
    share_careers(all, count);
    see_party(&party, all, count);
    orders(now, &o, all, count, actor, aim);
    if (o.companions && (now / 250) % 4 == 0)
        for (int i = 0; i < count; i++)
            if (all[i].side & SIDE_PARTY && all[i].side & SIDE_FIGHTS && all[i].side & SIDE_ALIVE && !(all[i].side & (SIDE_PLAYER | SIDE_DOWNED))) act_alone(&all[i], now, all, count, 0);
    // One enemy in each pulse may think about it.
    if (o.enemies > 1) {
        int foes = 0, turn = 0;
        for (int i = 0; i < count; i++) foes += is_foe(&all[i]);
        if (foes) turn = (int)(now / 250 % (u32)foes);
        for (int i = 0; i < count && foes; i++) if (is_foe(&all[i]) && !turn--) { act_alone(&all[i], now, all, count, (o.enemies > 2 ? 4000 : 8000) + min(foes, 12) * (o.enemies > 2 ? 300 : 900)); break; }
    }
    // The party first. kjk throws away everything that a call did when the call takes too long,
    // so in a great battle each call looks at a part of the others, and the next call goes on.
    // One fighter in each pulse says what its bonuses are made of.
    int fighting = 0, turn = 0;
    for (int i = 0; i < count; i++) fighting += all[i].side & SIDE_FIGHTS && all[i].side & SIDE_ALIVE && !(all[i].side & SIDE_DOWNED);
    note_id = NO_ID, noted.f.id = 0;
    if (fighting) turn = (int)(now / 250 % (u32)fighting);
    for (int i = 0; i < count && fighting; i++) if (all[i].side & SIDE_FIGHTS && all[i].side & SIDE_ALIVE && !(all[i].side & SIDE_DOWNED) && !turn--) note_id = all[i].id;
    for (int i = 0; i < count; i++)
        if (all[i].side & SIDE_PARTY && all[i].side & SIDE_ALIVE && !(all[i].side & SIDE_DOWNED)) update(&all[i], now, now64, &o, &party);
    int others = 0, from = (int)((now / 250 * MOST_OTHERS) % (u32)max(count, 1));
    for (int i = 0; i < count && others < MOST_OTHERS; i++) {
        const Combatant *c = &all[count > MOST_OTHERS ? (from + i) % count : i];
        if (c->side & SIDE_PARTY || !(c->side & (SIDE_FIGHTS | SIDE_HOSTILE)) || !(c->side & SIDE_ALIVE) || c->side & SIDE_DOWNED) continue;
        // An enemy who is not in a fight only has to be known before the first hit.
        Saga known;
        if (!(c->side & SIDE_FIGHTS) && read_component(c->id, 0, &known, sizeof known) == sizeof known && known.flags & SG_BUILT && !known.step && !known.heal && passed(now, known.until) && !off_level(c->id)) continue;
        update(c, now, now64, &o, &party), others++;
    }

    // What runs now, the player's own first, and what just happened.
    for (int own = 1; own >= 0; own--)
        for (int i = 0; i < count; i++) {
            Talents t;
            Saga s;
            if ((all[i].id == actor) != own || !(all[i].side & SIDE_ALIVE) || read_component(all[i].id, 1, &t, sizeof t) != sizeof t || read_component(all[i].id, 0, &s, sizeof s) != sizeof s) continue;
            show_all(all[i].id, &t, &s, now);
        }
    send(&live.n, 3, 4 + (int)live.l.count * (int)sizeof(Runs));
    // kjk sends 512 bytes of a mod in a step, and the hits of the step need some of them.
    int bytes = (int)__builtin_offsetof(Fighter, part) + noted.f.count * (int)sizeof(Part);
    if (note_id != NO_ID && noted.f.id == note_id && bytes + (int)live.l.count * (int)sizeof(Runs) + (int)flashes.f.count * (int)sizeof(Flash) <= 340) send(&noted.n, 8, bytes);
    if (flashes.f.count) send(&flashes.n, 4, 4 + (int)flashes.f.count * (int)sizeof(Flash));
    if (rolls.r.count) send(&rolls.n, 7, 4 + (int)rolls.r.count * (int)sizeof(Roll));
    return 0;
}

// ---------------------------------------------------------------- Hits
// With the setting "Only a single hit counts", the damage of one attack is kept apart from all other
// damage. kjk does not number the attacks, and a blade or a power touches its target several times, so
// what the same attacker does in the same way within a quarter of a second is one attack. Each blaster
// bolt is one of its own. `pool_until` says whose attack it is (high half) and when it began (in 16 ms).
// Gives back what the attack did before this touch.
static int from_one_source(Talents *t, const DamageCtx *in)
{
    u32 from = in->attacker * 2654435761u ^ ((u32)in->spell << 11 | (u32)in->source << 5 | in->delivery) * 40503u;
    u32 at = (u32)(in->now >> 4) & 0xFFFF, who = (from ^ from >> 16) & 0xFFFF;
    int bolt = in->source == 0 && in->delivery == BLASTER;
    if (bolt || t->pool_until >> 16 != who || ((at - t->pool_until) & 0xFFFF) > ATTACK_MS / 16) t->pool = 0, t->pool_until = who << 16 | at;
    return t->pool;
}

// Every hit. Damage that reaches the threshold moves the target one step down the track, and
// the talents of the attacker can move it further.
enum { BY_THRESHOLD = 1, BY_AIM = 2, BY_TRICK = 4, STOPPED = 8 };
static struct { u32 magic, count; u8 seat, r; u16 tag, len, pad; union { Hit hit; Called called; }; } told;  // a notice after the output of a hit
static void because(int feat, int amount, int how)
{
    if (!amount) return;
    for (int i = 0; i < MOST_WHYS; i++) if (!told.hit.why[i].feat) { Why w = {(u16)(feat + 1), (i8)max(min(amount, 127), -127), (u8)how}; told.hit.why[i] = w; return; }
}
static void tell_after(u8 *out, u32 out_len, u32 at, int tag, int len)
{
    told.magic = 0x4E4F5443, told.count = 1, told.seat = 255, told.r = 0, told.tag = (u16)tag, told.len = (u16)len, told.pad = 0;
    if (at + 16 + (u32)len <= out_len) memcpy(out + at, &told, 16 + (__SIZE_TYPE__)len);
}
EXPORT(kjk_on_damage) i32 kjk_on_damage(const DamageCtx *in, u32 in_len, u8 *out, u32 out_len)
{
    const u8 *at = (const u8 *)in + sizeof *in + in->lasting * 32, *end = (const u8 *)in + in_len;
    Saga s, his;
    Talents t, by;
    int found = 0;
    memset(&s, 0, sizeof s);
    memset(&his, 0, sizeof his);
    memset(&t, 0, sizeof t);
    memset(&by, 0, sizeof by);
    for (int i = 0; i < in->comps && at + sizeof(CompHeader) <= end; i++) {
        const CompHeader *h = (const CompHeader *)at;
        const u8 *body = at + sizeof *h;
        if (h->entity == in->target && h->index == 0 && h->len == sizeof s) memcpy(&s, body, sizeof s), found |= 1;
        if (h->entity == in->target && h->index == 1 && h->len == sizeof t) memcpy(&t, body, sizeof t), found |= 2;
        if (h->entity == in->attacker && h->index == 1 && h->len == sizeof by) memcpy(&by, body, sizeof by);
        if (h->entity == in->attacker && h->index == 0 && h->len == sizeof his) memcpy(&his, body, sizeof his);
        at += sizeof *h + ((h->len + 3) & ~3);
    }
    if (in->damage <= 0) return 0;
    // A name: a script puts its letters into numbers that run for a moment on the target, and calls for a look at them.
    if (row[ROW_DO] != 65535 && in->spell == row[ROW_DO]) {
        memset(&told.called, 0, sizeof told.called);
        const u8 *e = (const u8 *)in + sizeof *in;
        int letters = 0, pieces = 0;
        u16 gear[8] = {0};
        for (int i = 0; i < in->lasting; i++, e += 32) {
            i16 amount;
            memcpy(&amount, e + 22, 2);
            if (amount > GEAR_FROM && amount < GEAR_FROM + 5000 && e[25] < 8) gear[e[25]] = (u16)(amount - GEAR_FROM), pieces++;
            if (amount > 5000 && amount < 25000 && e[25] < 8) told.called.part = amount > 15000, told.called.two[e[25]] = (u16)(amount - (amount > 15000 ? 15000 : 5000)), letters++;
        }
        if (!letters && pieces) letters = pieces, told.called.part = GEAR_PART, memcpy(told.called.two, gear, sizeof gear);
        if (letters) {
            u32 none = 0;
            told.called.id = in->target;
            memcpy(out, &none, 4);
            tell_after(out, out_len, 16, 9, sizeof(Called));
            return 0;
        }
    }
    // The Defense of the armor that somebody wears (DO_WORN). It stays with the talents that need it.
    if (row[ROW_DO] != 65535 && in->spell == row[ROW_DO] && found & 2) {
        const u8 *e = (const u8 *)in + sizeof *in;
        int worn = 0;
        for (int i = 0; i < in->lasting; i++, e += 32) {
            i16 amount;
            memcpy(&amount, e + 22, 2);
            if (amount > WORN_FROM && amount <= WORN_FROM + 1 + MOST_WORN) worn = amount - WORN_FROM;
        }
        if (worn) {
            CompWrite w = {1, sizeof t, 1, {0}};
            u32 none = 0, one = 1;
            t.asked_name = (u8)(t.asked_name % WORN_ONE + WORN_ONE * worn);
            memcpy(out, &none, 4), memcpy(out + 16, &one, 4), memcpy(out + 20, &w, sizeof w), memcpy(out + 28, &t, sizeof t);
            return 0;
        }
    }
    // Wounds that the setting for the level of NPCs gives back (Vitality in override/sge_do.nss) are no hit.
    if (row[ROW_DO] != 65535 && in->spell == row[ROW_DO] && in->attacker == in->target) return 0;
    memset(&told.hit, 0, sizeof told.hit);
    u32 now = (u32)in->now, scale = 1000;
    int damage = in->damage;

    // An ability (override/sge_act.nss). The next pulse does the rest.
    int used = row[ROW_ACTS] != 65535 ? act_at(place_of(in->spell) - ACT_AT) : -1;
    if (used >= 0 && used < ACTS) {
        t.order = (u8)(used + 1), t.order_by = in->attacker;
        scale = 0;
        goto done;
    }
    told.hit.by = in->attacker, told.hit.target = in->target, told.hit.base = told.hit.end = in->damage, told.hit.spell = in->spell;
    told.hit.source = in->source, told.hit.delivery = in->delivery, told.hit.type = in->type, told.hit.points = in->source ? 0 : his.damage;
    if (in->source && row[ROW_DO] != in->spell) {
        read_check(in, &told.hit);
        if (told.hit.told) {
            u32 none = 0;
            told.hit.base = told.hit.end = 0;
            memcpy(out, &none, 4);
            tell_after(out, out_len, 16, 6, sizeof(Hit));
            return 0;
        }
    }
    if (found != 3 || !(s.flags & SG_KNOWN)) { tell_after(out, out_len, 16, 6, sizeof(Hit)); return 0; }
    int was = s.step;
    int weapon = in->source == 0, ranged = in->delivery == BLASTER, saber = in->delivery == SABER, extra = 0;

    // One swing of a lightsaber can touch its target several times. The touches within a
    // quarter of a second count as one attack.
    if ((u16)((u16)now - s.sum_at) > ATTACK_MS) {
        s.sum = 0, s.sum_at = (u16)now, t.reasons = 0, t.soaked = 0;
        if (weapon && !ranged) t.more |= TM_MELEE_HIT;
        // Block and Deflect stop the whole attack.
        u32 *ready = ranged ? &t.deflect_at : &t.block_at;
        if (weapon && t.more & TM_SABER && !(t.bits & TL_OPEN) && has(&t, ranged ? F_DEFLECT : F_BLOCK) && (!*ready || passed(now, *ready))) {
            t.reasons = STOPPED;
            because(ranged ? F_DEFLECT : F_BLOCK, 100, BY_LESS);
            flare(&t, ranged ? F_DEFLECT : F_BLOCK);
            *ready = now + (has(&t, F_SHII_CHO) ? 5000 : 8000) - (has(&t, F_SORESU) ? 2000 : 0);
            if (ranged && has(&t, F_REDIRECT_SHOT)) t.owed |= OW_REDIRECT, t.owed_to = in->attacker;
            if (ranged && has(&t, F_SHIEN)) add_buff(&t, BY_SHIEN, now, 4, 0, 4, 0, 0), flare(&t, F_SHIEN);
        }
        // Extra damage counts once for each attack.
        if (weapon) {
            int open = t.bits & TL_OPEN;
            if (!ranged && has(&by, F_DARK_SIDE_SCOURGE) && t.bits & TL_DARK) extra += max(by.charisma, 1), because(F_DARK_SIDE_SCOURGE, max(by.charisma, 1), BY_POINTS);
            if (has(&by, F_DARK_SCOURGE) && t.bits & TL_FAITH) extra += 2, because(F_DARK_SCOURGE, 2, BY_POINTS);
            if (open && has(&by, F_SNEAK_ATTACK_1)) flare(&t, F_SNEAK_ATTACK_1);
            int sneak = open ? 3 * (has(&by, F_SNEAK_ATTACK_1) + has(&by, F_SNEAK_ATTACK_2) + has(&by, F_SNEAK_ATTACK_3)) : 0, rage = open && has(&by, F_CHANNEL_AGGRESSION) ? by.level / 2 : 0;
            extra += sneak + rage;
            because(F_SNEAK_ATTACK_1, sneak, BY_POINTS), because(F_CHANNEL_AGGRESSION, rage, BY_POINTS);
            if (by.more & TM_PARTY && t.mark && !passed(now, t.mark_until)) extra += t.mark, because(WHY_MARK, t.mark, BY_POINTS);
            for (u32 i = 0; i < sizeof EXTRAS / sizeof *EXTRAS; i++) {
                const Extra *x = &EXTRAS[i];
                if (has(&by, x->feat) && (x->when == H_OPEN ? open : x->when == H_DOWN ? s.step > 0 : t.bits & (x->when == H_DROID ? TL_DROID : TL_DARK))) extra += x->damage, because(x->feat, x->damage, BY_POINTS);
            }
            if (has(&by, F_EXPERT_TRACKER) && t.more & TM_RUNS) extra += 2, because(F_EXPERT_TRACKER, 2, BY_POINTS);
        }
    }
    if (t.reasons & STOPPED && weapon) { scale = 0; goto done; }
    // Force powers of somebody who knows a secret of the Force, and explosives of a Saboteur.
    if (in->source == 1 && has(&by, F_FORCE_SECRET)) scale = 1250, damage += damage / 4, because(F_FORCE_SECRET, 25, BY_MORE);
    if (in->source == 3 && has(&by, F_DESTRUCTIVE)) scale = 1500, damage += damage / 2, because(F_DESTRUCTIVE, 50, BY_MORE);
    if (extra) {
        scale = 1000 + (u32)(extra * 100000 / damage);
        scale = scale > 4000 ? 4000 : scale;
        damage += extra * 100;
    }
    if (in->source == 3 && has(&t, F_EVASION)) scale /= 2, damage /= 2, flare(&t, F_EVASION), because(F_EVASION, 50, BY_LESS);
    if (!passed(now, t.soak_until) && t.soaked < t.soak) {
        // Damage Reduction: up to so many points of each attack.
        int less = min(t.soak - t.soaked, damage / 100);
        t.soaked = (u8)(t.soaked + less);
        because(WHY_SOAK, less, BY_SOAK);
        scale = (u32)((u64)scale * (u32)max(damage - less * 100, 0) / (u32)damage);
        damage -= less * 100;
    }
    int before = s.sum, one = t.window == ONE_HIT;
    s.sum = (u16)min(before + damage / 10, 60000);
    int sum = s.sum;
    if (one) before = from_one_source(&t, in), sum = t.pool = (u16)min(before + damage / 10, 60000);
    if (has(&t, F_FORCE_FORTIFICATION) && sum >= s.threshold * 20 && (!t.fortify_at || passed(now, t.fortify_at))) scale /= 2, t.fortify_at = now + 60000, flare(&t, F_FORCE_FORTIFICATION), because(F_FORCE_FORTIFICATION, 50, BY_LESS);

    // An attack that reaches the threshold moves the target. Many attacks here are much smaller
    // than at a table, so small ones that follow each other can add up until they reach it. When only
    // a single hit counts, it has to deal more than the threshold.
    int limit = s.threshold * 10, steps = 0;
    if (weapon && has(&by, F_DEVASTATING_ATTACK)) limit = max(limit - (has(&by, F_GREATER_DEVASTATING) ? 100 : 50), 10);
    if (s.step < 5) {
        int single = one ? before <= limit && sum > limit : before < limit && sum >= limit;
        if (!one) {
            if (!t.window || passed(now, t.pool_until)) t.pool = 0;
            t.pool = (u16)(t.reasons & BY_THRESHOLD ? 0 : min(t.pool + damage / 10, 60000)), t.pool_until = now + t.window * 1000u;
        }
        if (single || (!one && t.window && t.pool >= limit)) {
            if (!one) t.pool = 0;
            if (has(&t, F_MILITARY_TRAINING) && !(t.bits & TL_SPARED)) t.bits |= TL_SPARED, flare(&t, F_MILITARY_TRAINING);
            else {
                steps = 1, t.reasons |= BY_THRESHOLD, told.hit.flags |= HIT_REACHED;
                if (single && (one ? sum <= s.threshold * 10 : sum < s.threshold * 10)) flare(&t, F_DEVASTATING_ATTACK);
                if (weapon) {
                    if (!ranged && has(&by, F_STUNNING_STRIKE)) steps++, flare(&t, F_STUNNING_STRIKE);
                    if (saber && has(&by, F_WICKED_STRIKE) && sum * 2 >= limit * 3) steps += 2, flare(&t, F_WICKED_STRIKE);
                    if (saber && has(&by, F_SEVERING_STRIKE)) steps++, scale = scale / 2, flare(&t, F_SEVERING_STRIKE), because(F_SEVERING_STRIKE, 50, BY_LESS);
                    if (ranged && has(&by, F_KNOCKDOWN_SHOT)) t.bits |= TL_FELL, flare(&t, F_KNOCKDOWN_SHOT);
                    if (by.bits & TL_ZEAL) steps++, flare(&t, F_INSPIRE_ZEAL);
                    if (has(&by, F_CRIPPLING_STRIKE)) t.more |= TM_SLOW, flare(&t, F_CRIPPLING_STRIKE);
                    if (has(&by, F_WEAKEN_RESOLVE)) add_buff(&t, BY_FEAR, now, has(&by, F_IMPROVED_WEAKEN_RESOLVE) ? 30 : 10, -2, -2, 0, 0), flare(&t, F_WEAKEN_RESOLVE);
                    if (has(&by, F_FORTUNES_FAVOR)) t.owed |= OW_FAVOR, t.owed_to = in->attacker;
                    if (has(&by, F_STELLAR_WARRIOR)) t.owed |= OW_WARRIOR, t.owed_to = in->attacker;
                }
            }
        }
        int aims = (ranged && has(&by, F_DEBILITATING_SHOT)) || has(&by, F_HUNTERS_MARK);
        if (weapon && aims && passed(now, by.still + AIM_MS) && (!t.aimed_at || passed(now, t.aimed_at + NEXT_AIM_MS))) {
            steps++, t.reasons |= BY_AIM, t.aimed_at = now;
            flare(&t, has(&by, F_HUNTERS_MARK) ? F_HUNTERS_MARK : F_DEBILITATING_SHOT);
            if (has(&by, F_LINGERING_DEBILITATION)) t.hold_until = now + 20000, add_buff(&t, BY_HOLD, now, 20, 0, 0, 0, 0);
        }
        if (weapon && has(&by, F_DASTARDLY_STRIKE) && t.bits & TL_OPEN && !(t.reasons & BY_TRICK)) steps++, t.reasons |= BY_TRICK, flare(&t, F_DASTARDLY_STRIKE);
        if (steps) {
            s.step = (u8)min(s.step + min(steps, has(&t, F_RELENTLESS) ? 1 : MOST_STEPS), 5);
            t.moved = now;
            s.recover = now + 6000;  // until the next pulse, which knows the player's setting
            s.flags |= SG_HIT;
        }
    }
    if (weapon && saber && has(&by, F_EXPOSING_STRIKE) && !has(&t, F_UNCANNY_DODGE_1)) t.open_until = now + 3000, flare(&t, F_EXPOSING_STRIKE);

done:;
    CompWrite w = {0, sizeof s, 1, {0}}, w2 = {1, sizeof t, 1, {0}};
    u32 two = 2;
    memcpy(out, &scale, 4);
    memcpy(out + 16, &two, 4);
    memcpy(out + 20, &w, sizeof w);
    memcpy(out + 28, &s, sizeof s);
    memcpy(out + 28 + sizeof s, &w2, sizeof w2);
    memcpy(out + 36 + sizeof s, &t, sizeof t);
    if (used >= 0 && used < ACTS) return 0;
    told.hit.end = (i32)((long long)in->damage * scale / 1000), told.hit.was = (u8)was, told.hit.step = s.step, told.hit.threshold = s.threshold;
    if (!scale) told.hit.flags |= HIT_STOPPED;
    tell_after(out, out_len, 36 + sizeof s + sizeof t, 6, sizeof(Hit));
    return 0;
}

// Every step: a new set of changes takes the place of the one before it.
EXPORT(kjk_tick) i32 kjk_tick(const StatusStep *in, u32 in_len, StatusEntry *all, u32 out_len)
{
    // The entries of one character follow each other.
    for (u32 i = 0, first = 0; i < in->count; i++) {
        StatusEntry *a = &all[i];
        if (a->bearer != all[first].bearer) first = i;
        if (a->spell != ROUND_SPELL || a->until % 1000 != MARK_MS) continue;
        for (u32 j = first; j < in->count && all[j].bearer == a->bearer; j++) {
            const StatusEntry *b = &all[j];
            if (b->spell == ROUND_SPELL && b->third == a->third && b->until % 1000 == MARK_MS && b->until > a->until) {
                a->until = in->now;
                break;
            }
        }
    }
    return 0;
}

// Every step: vitality and Force points come back over a short time.
EXPORT(kjk_component_tick) i32 kjk_component_tick(const ComponentStep *in, u32 in_len, u8 *out, u32 out_len)
{
    if (in->index != 0) return 0;
    u32 row = sizeof(RowHeader) + in->stride;
    StatDelta *delta = (StatDelta *)(out + in->count * row);
    for (int i = 0; i < in->count; i++) {
        Saga *s = (Saga *)(out + i * row + sizeof(RowHeader));
        if (!s->heal && !s->fp) continue;
        int now = min((int)s->heal, 50), force = max(min((int)s->fp, 50), -50);
        delta[i].vitality = now * 10, delta[i].force = force * 10;
        s->heal = (u16)(s->heal - now), s->fp = (i16)(s->fp - force);
    }
    return 0;
}

// Every step of a body's movement: one who does a move stands where it is. kjk also asks this on
// the machine of a player who joined, so it only knows what all of them know (component 0).
EXPORT(kjk_move_tick) i32 kjk_move_tick(const MoveCtx *in, u32 in_len, MoveOut *out, u32 out_len)
{
    memset(out, 0, sizeof *out);
    out->size = out->writes = sizeof *out;
    out->gravity = out->air = out->speed = 1000;
    const u8 *at = (const u8 *)in + in->comps_at, *end = (const u8 *)in + in_len;
    for (int i = 0; i < in->comps && at + sizeof(CompHeader) <= end; i++) {
        const CompHeader *h = (const CompHeader *)at;
        if (h->index == 0 && h->len == sizeof(Saga)) {
            i32 left = (i32)(((const Saga *)(at + sizeof *h))->hold - (u32)in->now);
            if (left > 0 && left < 6000 && in->grounded) {
                for (int k = 0; k < 2; k++) out->impulse[k] = -in->vel[k];
                out->speed = 250;
            }
        }
        at += sizeof *h + ((h->len + 3) & ~3);
    }
    return 0;
}

EXPORT(kjk_abi_version) u32 kjk_abi_version(void) { return 7; }
EXPORT(io_buffer) u8 *io_buffer(void) { return io; }
