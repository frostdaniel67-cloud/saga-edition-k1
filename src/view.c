// What the player sees: the condition track, and when the second wind is ready. This part also
// asks the rules four times a second to bring everybody up to date. The talent menu is here, too.
#define BUILD_NAMES
#include "kjk.h"
#include "feats.h"
#include "points.h"
#include "words.h"
#include "powers.h"
#include "talents.h"
#include "looks.h"
#include "picks.h"

typedef struct { float x, y, nx, ny, depth; u32 flags; } ScreenPoint;
VIEW(read_frame_info) i32 read_frame_info(Frame *out);
VIEW(read_component_batch) i32 read_component_batch(i32 index, i32 start, void *out, i32 most);
VIEW(read_entity_by_id) i32 read_entity_by_id(u32 id, Entity *out);
typedef struct { u32 id; float aim[3], speed[3]; u8 style, lit, grounded, p0; u32 flags, p1; } Seen;
_Static_assert(sizeof(Seen) == 40, "Seen");
VIEW(read_entity_ext) i32 read_entity_ext(u32 id, Seen *out);
VIEW(bus_set_bool) i32 bus_set_bool(const char *key, i32 len, i32 on);
VIEW(bus_set_str) i32 bus_set_str(const char *key, i32 len, const char *text, i32 n);
VIEW(bus_set_i64) i32 bus_set_i64(const char *key, i32 len, long long n);
VIEW(bus_remove) i32 bus_remove(const char *key, i32 len);
VIEW(bus_set_ratio) i32 bus_set_ratio(const char *key, i32 len, float now, float most);
VIEW(send_mod_input) i32 send_mod_input(i32 target, const char *id, i32 len, const void *bytes, i32 n);
VIEW(read_notices_batch) i32 read_notices_batch(i32 start, void *out, i32 most);
VIEW(bus_set_icon) i32 bus_set_icon(const char *key, i32 len, const char *icon, i32 n);
VIEW(bus_set_color) i32 bus_set_color(const char *key, i32 len, float r, float g, float b);
VIEW(bus_set_pos) i32 bus_set_pos(const char *key, i32 len, float x, float y, i32 on);
VIEW(project_world_to_screen) i32 project_world_to_screen(float x, float y, float z, ScreenPoint *out);
VIEW(read_reticle_point) i32 read_reticle_point(u32 id, float *out);
VIEW(has_los) i32 has_los(float ax, float ay, float az, float bx, float by, float bz);
typedef struct { u32 size, id, who, style, flags; float pos[3], color[4], pixels; u32 r[3]; } WorldMarker;
_Static_assert(sizeof(WorldMarker) == 64, "WorldMarker");
VIEW(set_world_marker) i32 set_world_marker(const WorldMarker *);
VIEW(emit_visual) i32 emit_visual(i32 row, i32 id, float x, float y, float z);
VIEW(emit_light_pulse) i32 emit_light_pulse(float x, float y, float z, float r, float g, float b, float strength, float radius, i32 ms);
VIEW(emit_entity_glow) i32 emit_entity_glow(u32 id, float r, float g, float b, float strength, i32 ms);
#define KEY(k) k, sizeof(k) - 1

static const Words *word_of(int id) { return &WORDS[id < FEATS ? id : id - X_OPEN + FEATS]; }
static const Look *look_of(int id) { return &LOOKS[id < FEATS ? id : id - X_OPEN + FEATS]; }

enum { PAUSED = 1, TALKING = 2, UI_OPEN = 8, MINIGAME = 64, IN_COMBAT = 512 };
static u64 pulsed, beaten;
static u32 own_id;
static int own_lines, own_weapon, classic;  // the player's feat attacks and weapon, and whether this is Classic combat
static u8 rows[8192] __attribute__((aligned(8)));
static const char *const STATE[6] = {"", "CONDITION -1", "CONDITION -2", "CONDITION -5", "CONDITION -10", "HELPLESS"};
static int differs(const void *a, const void *b, int bytes) { const u8 *x = a, *y = b; for (int i = 0; i < bytes; i++) if (x[i] != y[i]) return 1; return 0; }
static int length(const char *s) { int n = 0; while (s[n]) n++; return n; }

// ---------------------------------------------------------------- The talent menu
enum { SLOTS = 12 };
enum { TALENTS, FEATS_MENU, POWERS };  // and LEVEL, the page after a new level
enum { B_LEARNED = 5, B_OPEN = 10, B_CLOSE, B_LEARN, B_STATS, B_FEATS, B_POWERS, B_TAB = 20, B_SLOT = 30, B_TREE = 50, B_WHO = 66, B_LEVEL = 90, B_POLL = 93, B_TAKE = 95, B_PICK, B_KEEP, B_CLASS = 100 };
static int open, picking, option, watch, watch_level, stats_open, mode, tab, tree, chosen;
static u64 said_at;
static int polled, soon;
static Info info;

// "s7_on": the name of a value of one of the places in the list.
static char key_text[16];
static int key_of(char what, int n, const char *end)
{
    int k = 0;
    key_text[k++] = what;
    if (n >= 10) key_text[k++] = (char)('0' + n / 10);
    key_text[k++] = (char)('0' + n % 10);
    while (*end) key_text[k++] = *end++;
    return k;
}
static void say(const char *key, int len, const char *text) { bus_set_str(key, len, text, length(text)); }

// Puts words together, one after the other.
static char line[160];
static int line_end;
static void add(const char *s) { while (*s && line_end < 158) line[line_end++] = *s++; }
static void add_number(int n)
{
    if (n < 0) line[line_end++] = '-', n = -n;
    for (int d = 100000; d >= 1000; d /= 10) if (n >= d) line[line_end++] = (char)('0' + n / d % 10);
    if (n >= 100) line[line_end++] = (char)('0' + n / 100 % 10);
    if (n >= 10) line[line_end++] = (char)('0' + n / 10 % 10);
    line[line_end++] = (char)('0' + n % 10);
}

static void add_signed(int n) { if (n >= 0) add("+"); add_number(n); }

static int knows(int f) { return knows_of(&info, f); }

// The points, counted again when the rules tell something new.
static u8 left[MOST_KINDS], general, bonus[MOST_KINDS], feats, powers;
static void count_points(void)
{
    static Owned o;
    Points p = points_of(&info);
    owned_by(&o, &p, &info, 0);
    general = (u8)general_left(&p, &o);
    for (int k = 0; k < MOST_KINDS; k++) left[k] = k < info.kinds ? (u8)class_left(&p, &o, k) : 0;
    p = feats_of(&info);
    owned_by(&o, &p, &info, 1);
    feats = (u8)general_left(&p, &o);
    for (int k = 0; k < MOST_KINDS; k++) bonus[k] = k < info.kinds ? (u8)class_left(&p, &o, k) : 0;
    powers = (u8)powers_left(&info);
}
// Whether the points can pay for something of these classes. A talent or a
// bonus feat takes a point of one of its classes.
static int pays(int f)
{
    if (is_power(f)) return powers > 0;
    if (is_feat(f) && feats) return 1;
    int mask = mask_of(&info, f);
    if (is_talent(f) && general && mask) return 1;
    for (int k = 0; k < info.kinds; k++) if (mask >> k & 1 && (is_feat(f) ? bonus : left)[k]) return 1;
    return 0;
}
static int place_of_kind(int kind) { for (int i = 0; i < info.kinds; i++) if (info.kind[i] == kind) return i; return -1; }
static void add_points(const char *name, int n) { if (line_end) add("   "); add(name); add(" "); add_number(n); }
static int open_to(int f) { return may_learn(&info, f) && pays(f); }

// The trees of the page that is open. The talents have a page for each class of the character. The page
// after a new level has the trees of that class, the feats on its list, all other feats and the powers.
enum { L_TALENTS, L_BONUS, L_BONUS2, L_MELEE, L_RANGED, L_DEFENSE, L_TRAINING, L_POWERS };
static const char *const LEVEL_TABS[MOST_TABS] = {"TALENTS", "BONUS I", "BONUS II", "MELEE", "RANGED", "DEFENSE", "TRAINING", "POWERS"};
static u8 trees[MOST_TREES];
static int tree_count;
static int only_bonus(void) { return mode == LEVEL && (tab == L_BONUS || tab == L_BONUS2); }
static int on_list(int f) { return info.last_kind < BASE_KINDS && NEEDS[f].bonus >> info.last_kind & 1 && NEEDS[f].level < 200; }
static void add_trees(int page)
{
    for (int i = 0; i < MOST_TREES && TAB_TREES[page][i] != 255; i++) {
        int t = TAB_TREES[page][i], wanted = !only_bonus();
        for (int f = 0; f < ENTRIES && !wanted; f++) if (NEEDS[f].tree == t && on_list(f)) wanted = 1;
        if (wanted && tree_count < MOST_TREES) trees[tree_count++] = (u8)t;
    }
}
static void find_trees(void)
{
    tree_count = 0;
    if (mode == TALENTS || (mode == LEVEL && tab == L_TALENTS)) {
        int kind = mode == LEVEL ? info.last_kind : tab < info.kinds ? info.kind[tab] : NO_KIND;
        // First the trees of the class itself, and then those that everybody has who feels the Force.
        for (int force = 0; force < 2; force++)
            for (int t = 0; t < FIRST_GROUP && kind < ALL_KINDS; t++) if ((TREE_FORCE[t] != 0) == force && tree_of(&info, kind, t) && tree_count < MOST_TREES) trees[tree_count++] = (u8)t;
    } else if (mode != LEVEL) add_trees(MODE_AT[mode] + tab);
    else {
        static const u8 FROM[MOST_TABS + 1] = {0, 0, 2, 0, 1, 2, 4, 7, 7}, TO[MOST_TABS] = {0, 2, 7, 1, 2, 4, 7, 7};
        for (int i = FROM[tab]; i < TO[tab]; i++) add_trees(MODE_AT[FEATS_MENU] + i);
    }
    if (tree >= tree_count) tree = 0;
}

// The talent in a place of the list, or -1.
static int talent_at(int slot)
{
    // The words about a power are long, so the powers stand in three lines and not four.
    if (mode == POWERS) { if ((slot & 3) == 3) return -1; slot = (slot >> 2) * 3 + (slot & 3); }
    if (!tree_count) return -1;
    for (int f = 0; f < ENTRIES; f++) if (NEEDS[f].tree == trees[tree] && (!only_bonus() || on_list(f)) && !slot--) return f;
    return -1;
}

enum { GOLD, GREEN, WHITE, GRAY, DIM, RED };
static void paint(int n, int color)
{
    static const float RGB[6][3] = {{1.0f, 0.82f, 0.29f}, {0.2f, 0.85f, 0.7f}, {1.0f, 1.0f, 1.0f}, {0.35f, 0.4f, 0.4f}, {0.45f, 0.3f, 0.3f}, {1.0f, 0.5f, 0.4f}};
    bus_set_color(key_text, n, RGB[color][0], RGB[color][1], RGB[color][2]);
}

// The words of something: ours, or the number of a string that the game has.
static void say_name(char what, int slot, int f)
{
    int n = key_of(what, slot, "_r");
    bus_set_i64(key_text, n, f >= FEATS ? GAME[f - FEATS].name : 0);
    n = key_of(what, slot, "");
    say(key_text, n, f >= FEATS ? "" : WORDS[f].name);
}
static const char *icon_of(int f) { return f >= FEATS ? GAME[f - FEATS].icon : WORDS[f].icon; }

static void draw_menu(void)
{
    find_trees();
    int at = place_of_kind(info.last_kind), low = mode != POWERS && tree_count > 8;
    line_end = 0;
    if (mode == TALENTS) {
        if (tab < info.kinds) add(KIND_NAMES[info.kind[tab]]), add_points("TALENTS TO CHOOSE", left[tab]);
        if (general) add_points("OTHER", general);
    } else if (mode == FEATS_MENU) {
        add_points("ANY FEAT", feats);
        for (int k = 0; k < info.kinds; k++) if (info.bonus[k]) add_points(KIND_SHORT[info.kind[k]], bonus[k]);
    } else if (mode == LEVEL) {
        if (info.last_kind < ALL_KINDS) add(KIND_SHORT[info.last_kind]), add(" "), add_number(level_of(&info, info.last_kind)), add(":");
        add_points("TALENT", at >= 0 ? left[at] : 0);
        if (general) add_points("OTHER", general);
        add_points("BONUS", at >= 0 ? bonus[at] : 0);
        add_points("FEAT", feats);
        if (powers) add_points("POWER", powers);
    } else add_points("POWERS TO CHOOSE", powers);
    bus_set_str(KEY("points"), line, min(line_end, 126));
    bus_set_bool(KEY("m_low"), low);
    bus_set_bool(KEY("m_mid"), mode != POWERS && !low);
    bus_set_bool(KEY("m_top"), mode == POWERS);
    for (int i = 0; i < MOST_TABS; i++) {
        const char *name = "";
        if (mode == TALENTS) { if (i < info.kinds) name = KIND_SHORT[info.kind[i]]; }
        else if (mode == LEVEL) name = LEVEL_TABS[i];
        else if (MODE_AT[mode] + i < MODE_AT[mode + 1]) name = TAB_NAMES[MODE_AT[mode] + i];
        int n = key_of('b', i, "");
        say(key_text, n, name);
        n = key_of('b', i, "_on"), bus_set_bool(key_text, n, *name != 0);
        int empty = mode == LEVEL && ((i == L_POWERS && !powers) || ((i == L_BONUS || i == L_BONUS2) && info.last_kind >= BASE_KINDS));
        paint(key_of('c', i, ""), i == tab ? GOLD : empty ? GRAY : GREEN);
    }
    for (int i = 0; i < MOST_TREES; i++) {
        int n = key_of('t', i, "_on");
        bus_set_bool(key_text, n, i < tree_count);
        if (i >= tree_count) continue;
        n = key_of('t', i, ""), say(key_text, n, TREE_NAMES[trees[i]]);
        paint(key_of('t', i, "_c"), i == tree ? GOLD : GREEN);
    }
    for (int i = 0; i < SLOTS; i++) {
        int f = talent_at(i), n = key_of('s', i, "_on");
        bus_set_bool(key_text, n, f >= 0 && low);
        n = key_of('s', i, "_up"), bus_set_bool(key_text, n, f >= 0 && !low);
        if (f < 0) continue;
        say_name('s', i, f);
        n = key_of('s', i, "_i"), bus_set_icon(key_text, n, icon_of(f), length(icon_of(f)));
        paint(key_of('s', i, "_c"), f == chosen ? GOLD : knows(f) ? WHITE : open_to(f) ? GREEN : DIM);
    }
    // The line above the words: what kind of thing it is, and whether it is there already.
    const Words *w = chosen >= 0 && chosen < FEATS ? &WORDS[chosen] : 0;
    const Game *g = chosen >= FEATS ? &GAME[chosen - FEATS] : 0;
    line_end = 0;
    if (chosen >= 0) {
        if (w) add(w->name);
        if (is_feat(chosen)) {
            int mask = NEEDS[chosen].bonus, more = 0;
            if (w) add("  -  ");
            add(mask ? "BONUS FEAT: " : "GENERAL FEAT");
            for (int k = 0; k < BASE_KINDS; k++) if (mask >> k & 1) { if (more++) add(", "); add(KIND_SHORT[k]); }
        }
        if (is_power(chosen)) add(w ? "  -  FORCE POWER" : "FORCE POWER");
        if (is_talent(chosen) && NEEDS[chosen].act != 255) add("  -  ABILITY");
        if (knows(chosen)) add("  -  LEARNED");
    }
    bus_set_str(KEY("name"), line, min(line_end, 126));
    static const char *const START[3] = {"Choose a talent to read about it. A point of a class only buys talents from the trees of that class.",
        "A bonus feat of a class has to be on the list of that class. Any other feat takes a point for any feat.",
        "The feat Force Training gives Force powers to choose. Anybody but a droid can learn it, after Force Sensitive."};
    const char *start = mode == LEVEL ? tab == L_TALENTS ? START[0] : START[1] : START[mode];
    if (only_bonus() && info.last_kind >= BASE_KINDS) start = "A prestige class gives no bonus feats. It gives talents and its class features.";
    if (mode == TALENTS && !info.kinds) start = "You have no class with talents yet.";
    // Powers have words of their own about their check, in smaller letters. Without the check the old ones are right.
    const char *const *check = 0;
    if (chosen >= F_FORCE_DISARM && chosen < F_FORCE_DISARM + OWN_POWERS && info.droid & 2) check = POWER_WORDS[chosen - F_FORCE_DISARM];
    if (chosen >= FIRST_POWER && info.droid & 2 && (!(info.droid & 4) || NO_CHECK[chosen - FIRST_POWER])) check = POWER_WORDS[OWN_POWERS + chosen - FIRST_POWER];
    for (int i = 0; i < POWER_LINES; i++) { int m = key_of('p', i, ""); say(key_text, m, check ? check[i] : ""); }
    bus_set_i64(KEY("about"), g && !check ? g->about : 0);
    for (int i = 0; i < 5; i++) {
        int m = key_of('d', i, "");
        say(key_text, m, check && i < 4 ? "" : w ? w->line[i] : g ? i == 4 ? g->needs : "" : i ? "" : start);
    }
    if (chosen >= 0 && knows(chosen)) {
        // kjk puts a new feat attack on the action bar only for a character without any power, and the
        // abilities of this mod are powers. So say where it is.
        int m = key_of('d', 4, ""), line = -1;
        for (int i = 0; i < LINES_ALL; i++) for (int k = 0; k < 3; k++) if (NEEDS[chosen].kept == 2 && NEEDS[chosen].row == LINE_ROWS[i][k]) line = i;
        say(key_text, m, line >= 0 ? "To use it, put it on the action bar: Abilities page, button Action bar." : "");
    }
    // Why not: the points come last, because everything else has its own line already.
    if (chosen >= 0 && !knows(chosen) && (no_force(&info, chosen) || (may_learn(&info, chosen) && !open_to(chosen)))) {
        line_end = 0;
        int more = 0;
        if (no_force(&info, chosen)) add("A droid has no part in the Force.");
        else if (is_power(chosen)) add("Needs the feat Force Training once more.");
        else {
            add(is_feat(chosen) ? "Needs a point: ANY FEAT" : "Needs a talent point: ");
            if (is_feat(chosen)) more = 1;
            int mask = mask_of(&info, chosen);
            for (int k = 0; k < info.kinds; k++) if (mask >> k & 1) { if (more++) add(" or "); add(KIND_SHORT[info.kind[k]]); }
        }
        int m = key_of('d', 4, "");
        bus_set_str(key_text, m, line, min(line_end, 126));
    }
    bus_set_bool(KEY("can"), chosen >= 0 && open_to(chosen));
}

#include "fight.h"

// ---------------------------------------------------------------- The class of the next level
static void draw_pick(void)
{
    line_end = 0;
    int who = info.party[info.chosen & 3];
    add("LEVEL "), add_number(info.level + 1), add(": ");
    add(who >= 3 && who - 3 < MOST_NAMES ? NAMES[who - 3] : who == 1 ? "YOUR CLASS" : "COMPANION");
    bus_set_str(KEY("p_title"), line, line_end);
    for (int i = 0; i < OPTIONS; i++) {
        int kind = OPTION[i].kind;
        paint(key_of('o', i, ""), i == option ? GOLD : may_take(&info, i) != TAKE_OK ? DIM : i == info.last || (kind >= BASE_KINDS && level_of(&info, kind)) ? WHITE : GREEN);
    }
    const Pick *p = &PICKS[option];
    int kind = OPTION[option].kind, levels = level_of(&info, kind), can = may_take(&info, option);
    line_end = 0;
    add(KIND_NAMES[kind]);
    if (kind == KIND_JEDI) line_end = 0, add(p->name);
    if (levels) add("  -  YOU HAVE "), add_number(levels), add(levels == 1 ? " LEVEL" : " LEVELS");
    if (option == info.last) add("  -  YOUR CLASS NOW");
    bus_set_str(KEY("p_name"), line, line_end);
    for (int i = 0; i < PICK_LINES; i++) {
        int n = key_of('k', i, "");
        const char *s = p->line[i];
        if (i == PICK_NEEDS && can == TAKE_FULL) s = "You have come back to this class too often. Go on with it when it is your last class, or start over.";
        if (i == PICK_NEEDS + 1 && can == TAKE_FULL) s = "";
        say(key_text, n, s);
    }
    bus_set_color(KEY("p_need"), can == TAKE_OK ? 0.2f : 1.0f, can == TAKE_OK ? 0.85f : 0.45f, can == TAKE_OK ? 0.7f : 0.2f);
    bus_set_bool(KEY("p_can"), can == TAKE_OK);
    bus_set_str(KEY("p_back"), KEY("TAKE THIS CLASS"));
    line_end = 0;
    if (info.last < OPTIONS) add("GO ON AS "), add(PICKS[info.last].name);
    else add("GO ON AS BEFORE");
    bus_set_str(KEY("p_keep"), line, line_end);
}
static void show_pick(int on)
{
    if (on == picking) return;
    picking = on;
    if (on) return;
    for (int i = 0; i < OPTIONS; i++) { int n = key_of('o', i, ""); bus_remove(key_text, n); }
    for (int i = 0; i < PICK_LINES; i++) { int n = key_of('k', i, ""); bus_remove(key_text, n); }
    bus_set_bool(KEY("p_can"), 1);
    bus_set_str(KEY("p_back"), KEY("Back"));
    if (!open && !stats_open) for (int i = 0; i < 3; i++) { int n = key_of('w', i, "_on"); bus_set_bool(key_text, n, 0); }
}

// ---------------------------------------------------------------- The page of numbers
enum { LINES = 14, LISTED = MOST_EFFECTS };
static Stats stats;
static void put_line(int n) { int m = key_of('v', n, ""); bus_set_str(key_text, m, line, min(line_end, 126)); line_end = 0; }
static void add_time(int seconds)
{
    if (seconds >= 60) add_number(seconds / 60), add(seconds % 60 < 10 ? ":0" : ":"), add_number(seconds % 60);
    else add_number(seconds), add(" s");
}
static const char *const DOES[] = {"", "open", "stunned", "healing", "", "faster", "hard to hit", "better skills", "less damage", "extra attack", "draws fire", "", "", "marked", "", "", ""};
static void draw_stats(void)
{
    static const char *const STEP[6] = {"Normal", "-1", "-2", "-5", "-10", "Helpless"};
    const Stats *x = &stats;
    line_end = 0;
    add(STEP[min(x->step, 5)]);
    if (x->step) add("   (better in "), add_time(x->recover), add(")");
    put_line(0);
    add_number(x->threshold), put_line(1);
    add_number(x->defense), add("   (talents and level "), add_signed(x->ac), add(")"), put_line(2);
    for (int i = 0; i < 3; i++) {
        if (i == 1) add_signed(x->saves[i]);
        else add_number(10 + x->saves[i]), add("   (save "), add_signed(x->saves[i]), add(")");
        put_line(3 + i);
    }
    add_signed(x->bab), put_line(6);
    add_signed(x->attack), put_line(7);
    add_signed(x->damage), add("   (half your level "), add_signed(x->half), add(")"), put_line(8);
    add_signed(x->words);
    add("   (on a d20, against Will)");
    put_line(9);
    if (x->wind) add("Ready in "), add_time(x->wind); else add("Ready");
    add("   (heals "), add_number(x->heal), add(")"), put_line(10);
    add_number(x->talents), add("   (feats "), add_number(x->feats), add(", Force powers "), add_number(x->powers), add(")"), put_line(11);
    for (int k = 0; k < info.kinds; k++) add_points(KIND_SHORT[info.kind[k]], left[k]);
    if (general || !line_end) add_points("OTHER", general);
    int n_feats = feats;
    for (int k = 0; k < info.kinds; k++) n_feats += bonus[k];
    if (n_feats) add_points("FEATS", n_feats);
    if (powers) add_points("POWERS", powers);
    put_line(12);
    // Only somebody who has the skill sees its line.
    if (info.skill) add_signed(x->force), add("   (trained)");
    put_line(13), bus_set_bool(KEY("skill_line"), info.skill != 0);
    for (int i = 0; i < LISTED; i++) {
        int n = key_of('x', i, "_on");
        bus_set_bool(key_text, n, i < x->count);
        if (i >= x->count) continue;
        const Effect *e = &x->effect[i];
        n = key_of('x', i, "_i"), bus_set_icon(key_text, n, word_of(e->feat)->icon, length(word_of(e->feat)->icon));
        add(word_of(e->feat)->name);
        add(": ");
        int start = line_end, act = e->feat < FEATS ? NEEDS[e->feat].act : 255;
        const struct { int n; const char *what; } PART[4] = {{e->ac, " Defense"}, {e->attack, " attack"}, {e->save, " saves"}, {e->damage, " damage"}};
        for (int k = 0; k < 4; k++) if (PART[k].n) { if (line_end > start) add(", "); add_signed(PART[k].n), add(PART[k].what); }
        if (act != 255 && DOES[ACT[act].special][0]) { if (line_end > start) add(", "); add(DOES[ACT[act].special]); }
        if (e->feat == F_CRIPPLING_STRIKE) add("half speed");
        if (e->feat == F_LINGERING_DEBILITATION) add("no recovery");
        if (e->feat == F_INSPIRE_ZEAL) add("hits push harder");
        if (e->seconds != ALWAYS) add("   "), add_time(e->seconds);
        n = key_of('x', i, ""), bus_set_str(key_text, n, line, min(line_end, 126)), line_end = 0;
    }
    bus_set_color(KEY("white"), 1, 1, 1);
    bus_set_bool(KEY("quiet"), !x->count);
}
static void show_stats(int on)
{
    stats_open = on;
    bus_set_bool(KEY("stats"), on);
    bus_set_bool(KEY("any"), on || open || fight_open);
    if (on) return;
    bus_set_bool(KEY("skill_line"), 0);
    if (!open) for (int i = 0; i < 3; i++) { int n = key_of('w', i, "_on"); bus_set_bool(key_text, n, 0); }
    bus_set_bool(KEY("quiet"), 0);
    static const char *const ENDS[3] = {"_on", "", "_i"};
    for (int k = 0; k < 3; k++) for (int i = 0; i < LISTED; i++) { int n = key_of('x', i, ENDS[k]); bus_remove(key_text, n); }
    for (int i = 0; i < LINES; i++) { int n = key_of('v', i, ""); bus_remove(key_text, n); }
}

// ---------------------------------------------------------------- What runs, and what just happened
static Live live;
static u64 live_at, glowed;
static Flash marks[4];  // talents that just worked on somebody, over the head for a moment
static u64 mark_at[4];
static int mark_next;
enum { OWN = 8, HEADS = 8, MARK_MS = 1600 };
#define PART(c) ((float)(c) / 255.0f)
static float pulse_of(u64 ms) { int at = (int)(ms % 800); return at < 400 ? (float)at / 400.0f : (float)(800 - at) / 400.0f; }

static void tint(int n, const Look *k) { bus_set_color(key_text, n, 0.35f + 0.65f * PART(k->red), 0.35f + 0.65f * PART(k->green), 0.35f + 0.65f * PART(k->blue)); }

// A flash of light and the game's own effect, on the one who did it and on the ones it reached.
static void burn(const Flash *x, u64 now)
{
    if (x->feat >= X_END || (x->feat >= FEATS && x->feat < X_OPEN)) return;
    const Look *k = look_of(x->feat);
    float r = PART(k->red), g = PART(k->green), b = PART(k->blue);
    Entity who;
    if (read_entity_by_id(x->who, &who) < 0) return;
    float px = who.pos[0], py = who.pos[1], pz = who.pos[2];
    int row = x->what == FLASH_USED ? k->user : x->what == FLASH_SAVED ? 4037 : k->target;
    if (row) emit_visual(row, (i32)x->who, px, py, pz);
    if (x->what == FLASH_USED) {
        emit_light_pulse(px, py, pz + 1.2f, r, g, b, 2.5f, 7.0f, 1000);
    } else {
        emit_light_pulse(px, py, pz + 1.3f, r, g, b, 2.0f, 5.0f, 800);
    }
    // The name also stands over the head of a companion who does something alone.
    if (x->what == FLASH_PASSIVE || x->what == FLASH_SAVED || (x->what == FLASH_USED && x->who != own_id)) marks[mark_next] = *x, mark_at[mark_next] = now, mark_next = (mark_next + 1) % 4;
}

// The place on the screen above somebody's head, if the player's character can see him.
static int over_head(const Frame *f, u32 who, float up, ScreenPoint *p)
{
    float head[3];
    Entity me;
    if (read_reticle_point(who, head) < 0 || read_entity_by_id(f->own, &me) < 0) return 0;
    if (project_world_to_screen(head[0], head[1], head[2] + up, p) < 0 || !(p->flags & 1) || p->depth > 40 || p->nx < 0 || p->nx > 1) return 0;
    // A head above or below the screen: the icon stays at the edge.
    if (p->ny < 0.27f || p->ny > 0.85f) {
        float tall = p->ny != 0 ? p->y / p->ny : 0;
        if (tall < 100) return 0;
        p->y = tall * (p->ny < 0.27f ? 0.27f : 0.85f);
    }
    return who == f->own || has_los(me.pos[0], me.pos[1], me.pos[2] + 1.7f, head[0], head[1], head[2]) != 0;
}

// Icons at the bottom of the screen for what runs on the player, and over the heads of the others.
static void draw_live(const Frame *f)
{
    u64 now = f->view_ms;
    int age = now > live_at ? (int)((now - live_at) / 1000) : 0, own = 0, heads = 0, hide = f->flags & (TALKING | MINIGAME | UI_OPEN);
    float beat = pulse_of(now);
    struct { u32 who; int n, bad; } over[HEADS];
    int others = 0;
    for (u32 i = 0; i < live.count && !hide; i++) {
        const Runs *x = &live.runs[i];
        int seconds = x->seconds - age;
        if (x->feat >= X_END || (x->feat >= FEATS && x->feat < X_OPEN) || seconds <= 0) continue;
        const Look *k = look_of(x->feat);
        if (x->who == f->own) {
            if (own >= OWN) continue;
            int n = key_of('h', own, "_i");
            bus_set_icon(key_text, n, word_of(x->feat)->icon, length(word_of(x->feat)->icon));
            line_end = 0;
            if (x->feat != X_WIND) add_number(seconds);
            n = key_of('h', own, ""), bus_set_str(key_text, n, line, line_end);
            n = key_of('h', own, "_c");
            if (x->bad) bus_set_color(key_text, n, 1.0f, 0.35f, 0.25f); else tint(n, k);
            n = key_of('h', own++, "_on"), bus_set_bool(key_text, n, 1);
            continue;
        }
        // The first thing on somebody lights him up. Up to three icons stand over his head.
        int at = 0;
        while (at < others && over[at].who != x->who) at++;
        if (at == others) {
            if (others == HEADS) continue;
            over[others].who = x->who, over[others].bad = 0, over[others++].n = 0;
            if (now < glowed || now - glowed >= 400) emit_entity_glow(x->who, PART(k->red), PART(k->green), PART(k->blue), x->bad ? 1.6f : 0.8f, 600);
        }
        if (heads >= HEADS || over[at].n >= 3) continue;
        ScreenPoint p;
        if (!over_head(f, x->who, 0.45f, &p)) continue;
        // Red brackets around an enemy who is marked or weakened.
        Entity e;
        if (x->bad && !over[at].bad && read_entity_by_id(x->who, &e) >= 0) {
            WorldMarker m = {sizeof m, x->who, x->who, 2, 0, {e.pos[0], e.pos[1], e.pos[2] + 0.95f}, {1.0f, 0.2f + 0.4f * beat, 0.1f, 0.95f}, 0, {0, 0, 0}};
            m.pixels = 900.0f / (p.depth > 5 ? p.depth : 5);
            set_world_marker(&m);
            over[at].bad = 1;
        }
        float shift = (float)over[at].n * 40;
        int n = key_of('m', heads, "_i");
        bus_set_icon(key_text, n, word_of(x->feat)->icon, length(word_of(x->feat)->icon));
        n = key_of('m', heads, "_c");
        if (x->bad) bus_set_color(key_text, n, 1.0f, 0.25f + 0.45f * beat, 0.15f + 0.3f * beat); else tint(n, k);
        line_end = 0;
        n = key_of('m', heads, ""), bus_set_str(key_text, n, line, 0);
        n = key_of('m', heads, "_q"), bus_set_pos(key_text, n, 0, 0, 0);
        n = key_of('m', heads++, "_p"), bus_set_pos(key_text, n, p.x + shift, p.y - 6, 1);
        over[at].n++;
    }
    if (others && (now < glowed || now - glowed >= 400)) glowed = now;
    // The name of a talent that just worked, over the one it worked on.
    for (int i = 0; i < 4 && !hide; i++) {
        if (!mark_at[i] || now < mark_at[i] || now - mark_at[i] > MARK_MS || heads >= HEADS) { if (now < mark_at[i] || now - mark_at[i] > MARK_MS) mark_at[i] = 0; continue; }
        ScreenPoint p;
        if (!over_head(f, marks[i].who, 0.7f + 0.5f * (float)(now - mark_at[i]) / (float)MARK_MS, &p)) continue;
        const Words *w = word_of(marks[i].feat);
        int n = key_of('m', heads, "_i");
        bus_set_icon(key_text, n, w->icon, length(w->icon));
        n = key_of('m', heads, "_c"), tint(n, look_of(marks[i].feat));
        line_end = 0;
        add(w->name);
        if (marks[i].what == FLASH_SAVED) add(": resisted");
        n = key_of('m', heads, ""), bus_set_str(key_text, n, line, line_end);
        n = key_of('m', heads, "_q"), bus_set_pos(key_text, n, p.x, p.y + 4, 1);
        n = key_of('m', heads++, "_p"), bus_set_pos(key_text, n, p.x, p.y - 22, 1);
    }
    static int own_was, heads_was;
    for (int i = own; i < own_was; i++) { int n = key_of('h', i, "_on"); bus_set_bool(key_text, n, 0); }
    for (int i = heads; i < heads_was; i++) {
        int n = key_of('m', i, "_p");
        bus_set_pos(key_text, n, 0, 0, 0);
        n = key_of('m', i, "_q"), bus_set_pos(key_text, n, 0, 0, 0);
    }
    own_was = own, heads_was = heads;
}

// What happened with an ability, for a few seconds in the middle of the screen.
static void tell(const Said *s, u64 now)
{
    line_end = 0;
    if (s->feat >= X_END || (s->feat >= FEATS && s->feat < X_OPEN)) return;
    add(word_of(s->feat)->name);
    bus_set_icon(KEY("said_i"), word_of(s->feat)->icon, length(word_of(s->feat)->icon));
    if (s->what == SAY_NOT_READY) add(": ready in "), add_time(s->seconds);
    if (s->what == SAY_HEALTHY) add(s->seconds ? ": you are not hurt" : ": not hurt enough");
    if (s->what == SAY_NO_SABER) add(": you need a lightsaber");
    if (s->what == SAY_FAILED) add(": no effect");
    if (s->what == SAY_NOBODY) add(": nobody to use it on");
    if (s->force && (s->what == SAY_FAILED || s->what == SAY_WORKED)) add(" (Use the Force "), add_number(s->force), add(")");
    bus_set_str(KEY("said"), line, line_end);
    bus_set_bool(KEY("said_on"), 1);
    said_at = now;
}

// The check of a power of the game, the same way.
static void said_power(const Hit *h, u64 now)
{
    const char *name = power_name(h->spell);
    if (!name) return;
    line_end = 0;
    add(name), add(" (Use the Force "), add_number(max(h->d20 + h->bonus, 0)), add(")");
    bus_set_icon(KEY("said_i"), word_of(F_FARSEEING)->icon, length(word_of(F_FARSEEING)->icon));
    bus_set_str(KEY("said"), line, line_end);
    bus_set_bool(KEY("said_on"), 1);
    said_at = now;
}

// Whom the menus are about: a button for each member of the party.
static void draw_party(void)
{
    for (int i = 0; i < 3; i++) {
        int who = info.party[i], n = key_of('w', i, "_on");
        bus_set_bool(key_text, n, (open || stats_open || picking) && who);
        n = key_of('w', i, ""), say(key_text, n, who == 1 ? "YOU" : who >= 3 && who - 3 < MOST_NAMES ? NAMES[who - 3] : "COMPANION");
        paint(key_of('w', i, "_c"), i == info.chosen ? GOLD : GREEN);
    }
}

static void show_menu(int on)
{
    open = on;
    if (!on && !stats_open) for (int i = 0; i < 3; i++) { int n = key_of('w', i, "_on"); bus_set_bool(key_text, n, 0); }
    bus_set_bool(KEY("open"), on);
    bus_set_bool(KEY("any"), on || stats_open || fight_open);
    if (on) return;
    // A mod can keep 256 values, and the two pages together would need more.
    bus_set_bool(KEY("can"), 0);
    for (int i = 0; i < MOST_TABS; i++) { int n = key_of('b', i, "_on"); bus_remove(key_text, n); n = key_of('b', i, ""), bus_remove(key_text, n); n = key_of('c', i, ""), bus_remove(key_text, n); }
    bus_set_bool(KEY("m_low"), 0), bus_set_bool(KEY("m_mid"), 0), bus_set_bool(KEY("m_top"), 0);
    for (int i = 0; i < POWER_LINES; i++) { int n = key_of('p', i, ""); bus_remove(key_text, n); }
    static const char *const ENDS[6] = {"_on", "", "_c", "_i", "_r", "_up"};
    for (int k = 0; k < 6; k++) {
        for (int i = 0; i < SLOTS; i++) { int n = key_of('s', i, ENDS[k]); bus_remove(key_text, n); }
        for (int i = 0; i < MOST_TREES && k < 3; i++) { int n = key_of('t', i, ENDS[k]); bus_remove(key_text, n); }
    }
}

static void run_menu(const Frame *f)
{
    static u8 told[6144] __attribute__((aligned(8)));
    int count = read_notices_batch(0, told, sizeof told);
    const u8 *at = told;
    for (int i = 0; i < count && at + sizeof(NoticeHeader) <= told + sizeof told; i++) {
        const NoticeHeader *h = (const NoticeHeader *)at;
        if (h->tag == 6 && h->len == sizeof(Hit)) hear_hit((const Hit *)(at + sizeof *h), f->view_ms);
        if (h->tag == 7 && h->len <= sizeof(Rolls)) {
            const Rolls *x = (const Rolls *)(at + sizeof *h);
            for (u32 k = 0; k < x->count && k < MOST_ROLLS && 4 + (k + 1) * sizeof(Roll) <= h->len; k++) { const Roll *y = &x->roll[k]; hear_roll(y->by, y->target, y->feat + 1, y->will, y->d20, y->bonus, y->against, y->outcome, y->dice, f->view_ms); }
        }
        if (h->tag == 8 && h->len <= sizeof(Fighter)) {
            static Fighter x;
            memset(&x, 0, sizeof x), memcpy(&x, at + sizeof *h, h->len);
            hear_fighter(&x, f->view_ms);
            if (x.id == own_id) own_lines = x.lines, own_weapon = x.weapon;
        }
        if (h->tag == 9 && h->len == sizeof(Called)) hear_name((const Called *)(at + sizeof *h));
        if (h->tag == 10 && h->len <= sizeof(Body)) hear_body((const Body *)(at + sizeof *h), h->len);
        if (h->tag == 11 && h->len == sizeof(Knows)) hear_knows((const Knows *)(at + sizeof *h));
        if (h->tag == 1 && h->len == sizeof info) {
            memcpy(&info, at + sizeof *h, sizeof info);
            count_points();
            line_end = 0;
            if (info.skill) add_signed(info.skill - 101);
            bus_set_str(KEY("skill"), line, line_end), bus_set_bool(KEY("skill_on"), info.skill != 0), line_end = 0;
            int b = info.button;
            if (b == B_OPEN || b == B_FEATS || b == B_POWERS) {
                mode = b == B_OPEN ? TALENTS : b == B_FEATS ? FEATS_MENU : POWERS;
                tab = 0, tree = 0, chosen = -1;
                // First the class of the last level.
                if (mode == TALENTS && place_of_kind(info.last_kind) > 0) tab = place_of_kind(info.last_kind);
                show_menu(1);
            }
            if (b >= B_WHO && b < B_WHO + 3) {
                if (mode == TALENTS && tab >= info.kinds) tab = 0;
                chosen = -1, option = info.last < OPTIONS ? info.last : 0;
            }
            // The level-up screen of the game opens, and first the player chooses a class.
            if (b == B_LEVEL) {
                show_pick(1);
                option = info.last < OPTIONS ? info.last : 0, watch = 0;
                bus_set_bool(KEY("chosen"), 0);
            }
            if (b >= B_CLASS && b < B_CLASS + OPTIONS) option = b - B_CLASS;
            if (picking && b == B_TAKE && may_take(&info, option) == TAKE_OK) {
                u16 which = (u16)option;
                send_mod_input(0, KEY("pick"), &which, 2);
            }
            // The same class as before: the screen that is open already knows it.
            if (b == B_KEEP && picking) show_pick(0), watch = 1, watch_level = info.level, bus_set_bool(KEY("chosen"), 1);
            if (b == B_PICK && picking) {
                show_pick(0);
                watch = 1, watch_level = info.level, soon = 90;  // the screen for the level has to open
                bus_set_bool(KEY("chosen"), 1);
            }
            // The level has come. Now there are talents and feats to choose.
            if (watch && info.level > watch_level) {
                watch = 0, mode = LEVEL, tab = 0, tree = 0, chosen = -1;
                bus_set_bool(KEY("chosen"), 0);
                show_menu(1);
            }
            if (b == B_STATS) show_stats(1);
            if (stats_open) draw_stats();
            draw_party();
            if (b == B_CLOSE) show_menu(0), show_stats(0), show_fight(0);
            press_fight(b);
            if (open && b >= B_TAB && b < B_TAB + MOST_TABS) {
                int to = b - B_TAB, most = mode == TALENTS ? info.kinds : mode == LEVEL ? MOST_TABS : MODE_AT[mode + 1] - MODE_AT[mode];
                if (to < most) tab = to, tree = 0, chosen = -1;
                if (mode == LEVEL && tab == L_POWERS) mode = POWERS, tab = 0;
            }
            find_trees();
            if (b >= B_TREE && b < B_TREE + tree_count) tree = b - B_TREE, chosen = -1;
            if (b >= B_SLOT && b < B_SLOT + SLOTS) chosen = talent_at(b - B_SLOT);
            if (b == B_LEARN && chosen >= 0 && open_to(chosen)) {
                u16 which = (u16)chosen;
                send_mod_input(0, KEY("learn"), &which, 2);
            }
        }
        if (h->tag == 2 && h->len == sizeof(Said)) tell((const Said *)(at + sizeof *h), f->view_ms);
        if (h->tag == 3 && h->len <= sizeof live) memset(&live, 0, sizeof live), memcpy(&live, at + sizeof *h, h->len), live_at = f->view_ms;
        if (h->tag == 4 && h->len <= sizeof(Flashes)) {
            Flashes x;
            memset(&x, 0, sizeof x);
            memcpy(&x, at + sizeof *h, h->len);
            for (u32 k = 0; k < x.count && k < MOST_FLASHES; k++) { burn(&x.flash[k], f->view_ms); if (x.flash[k].what == FLASH_USED) hear_used(x.flash[k].who, x.flash[k].feat, f->view_ms); }
        }
        if (h->tag == 5 && h->len == sizeof stats) memcpy(&stats, at + sizeof *h, sizeof stats);
        at += sizeof *h + ((h->len + 3) & ~3);
    }
    if (said_at && (f->view_ms < said_at || f->view_ms - said_at > 2500)) said_at = 0, bus_set_bool(KEY("said_on"), 0);
    // While a menu is open the game goes on by one step for each input. So the menu asks again until the
    // level is there, and until everything that was chosen is learned.
    // The clock stands still in that time, so this counts pictures.
    int busy = watch || ((open || picking) && info.waiting);
    // The skill menus show Use the Force of the character on the page, so they ask now and then.
    static int looked;
    if (!(f->flags & UI_OPEN)) looked = 0;
    else if (looked++ % 30 == 0 && !busy) send_mod_input(0, KEY("ui_poll"), 0, 0);
    if (!busy || !(f->flags & UI_OPEN)) polled = 0;
    else if (polled++ % (soon > 0 ? 1 : 10) == 0) send_mod_input(0, KEY("ui_poll"), 0, 0);
    if (soon) soon--;
    // Between two screens there can be a moment with none, and that is not the end of a menu.
    static u64 shut;
    static int ui_was;
    if (f->flags & UI_OPEN) ui_was = 1, shut = 0;
    else if (ui_was && !shut) shut = f->view_ms;
    else if (ui_was && (f->view_ms < shut || f->view_ms - shut >= 500)) {
        send_mod_input(0, KEY("ui_home"), 0, 0);
        show_pick(0), watch = 0, ui_was = 0, shut = 0;
        bus_set_bool(KEY("chosen"), 0);
        if (open) show_menu(0);
        if (stats_open) show_stats(0);
        show_fight(0);
    }
    // Only kjk's Classic combat keeps something about each fighter for its display.
    if (read_component_batch(1, 0, rows, sizeof rows) > 0) classic = 1; else if (f->flags & IN_COMBAT) classic = 0;
    watch_fight(f);
    draw_live(f);
    if (open) draw_menu();
    if (picking) draw_pick();
    if (fight_open) draw_fight();
}

EXPORT(kjk_view_init) void kjk_view_init(void) { pulsed = 0, beaten = 0, open = 0, stats_open = 0, mode = 0, live.count = 0, live_at = 0, glowed = 0, tab = 0, tree = 0, said_at = 0, chosen = -1, picking = 0, watch = 0, option = 0, polled = 0, soon = 0, fight_open = 0, fighting = 0, bodies = 0, blows = 0, heard = 0; }

EXPORT(kjk_view_frame) void kjk_view_frame(void)
{
    Frame f;
    if (read_frame_info(&f) < 0) return;
    own_id = f.own;
    u32 aim[2] = {f.target, (u32)style_of(f.own)};  // the rules cannot see the style
    if (!(f.flags & (PAUSED | TALKING | MINIGAME)) && (f.view_ms < pulsed || f.view_ms - pulsed >= 250)) {
        send_mod_input(0, KEY("saga_pulse"), aim, 8);
        pulsed = beaten = f.view_ms;
    } else if (!(f.flags & (PAUSED | TALKING | MINIGAME)) && (f.view_ms < beaten || f.view_ms - beaten >= 80)) {
        send_mod_input(0, KEY("saga_beat"), aim, 8);
        beaten = f.view_ms;
    }
    int own = 0, target = 0, ready = 0, surge = 0, talent = 0;
    for (int start = 0, count; (count = read_component_batch(0, start, rows, sizeof rows)) > 0; start += count) {
        const u8 *at = rows;
        for (int i = 0; i < count && at + 8 + sizeof(Saga) <= rows + sizeof rows; i++) {
            u32 id = *(const u32 *)at;
            u16 len = *(const u16 *)(at + 4);
            const Saga *s = (const Saga *)(at + 8);
            if (len == sizeof(Saga)) {
                if (id == f.own) own = min(s->step, 5), ready = (i32)((u32)f.view_ms - s->wind_at) >= 0, surge = s->flags & SG_SURGE, talent = s->flags & (SG_TALENT | SG_FEAT | SG_POWER);
                else if (id == f.target) target = min(s->step, 5);
            }
            at += 8 + ((len + 3) & ~3);
        }
    }
    bus_set_bool(KEY("own_on"), own > 0);
    bus_set_str(KEY("own"), STATE[own], length(STATE[own]));
    bus_set_ratio(KEY("own_bar"), (float)(5 - own), 5.0f);
    bus_set_bool(KEY("target_on"), target > 0);
    bus_set_str(KEY("target"), STATE[target], length(STATE[target]));
    // The second wind only helps at half of the vitality or less, unless the player has Vitality Surge.
    Entity e;
    int low = read_entity_by_id(f.own, &e) >= 0 && e.hp > 0 && (surge ? e.hp < e.max_hp : e.hp * 2 <= e.max_hp);
    bus_set_bool(KEY("wind_on"), ready && low);
    run_menu(&f);
    draw_feat(&f);
    static const char *const BUTTON[3][2] = {{"TALENTS", "TALENTS +"}, {"FEATS", "FEATS +"}, {"POWERS", "POWERS +"}};
    static const int FLAG[3] = {SG_TALENT, SG_FEAT, SG_POWER};
    line_end = 0;
    for (int i = 0; i < 3; i++) {
        int n = key_of('z', i, "");
        say(key_text, n, BUTTON[i][(talent & FLAG[i]) != 0]);
        if (talent & FLAG[i]) add(line_end ? ", " : ""), add(i == 0 ? "TALENT" : i == 1 ? "FEAT" : "FORCE POWER");
    }
    add(" TO CHOOSE");
    bus_set_str(KEY("news"), line, line_end);
    bus_set_bool(KEY("new"), talent && !open && !(f.flags & IN_COMBAT));
}

EXPORT(kjk_view_abi_version) i32 kjk_view_abi_version(void) { return 4; }
