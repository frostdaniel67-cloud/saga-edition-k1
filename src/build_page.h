// The page BUILD of LAST FIGHT: everything that the rules, the game and a script say about somebody, and what
// each defense is made of. The report asks for it while the fight goes on, because somebody who is dead is
// soon gone, and it keeps the last answer. src/fight.h includes this.
#pragma once
enum { PAGE_LINES = 150, PAGE_WIDE = 66, BODY_EVERY = 3000, GEAR_EVERY = 6000, ASK_EVERY = 120 };
static char page[PAGE_LINES][PAGE_WIDE + 14];
static u8 page_color[PAGE_LINES];
static int page_count, page_tint;

enum { D_DEFENSE, D_SAVE, D_THRESHOLD };
static int gives(const Detail *d, int what) { return what == D_DEFENSE ? d->ac : what == D_SAVE ? d->save : d->threshold; }
static int sum_of(const Body *x, int what) { int sum = 0; for (int i = 0; i < x->count && i < MOST_DETAILS; i++) sum += gives(&x->detail[i], what); return sum; }
// The changes of this mod in the sheet are those of a quarter of a second ago, so the new ones take their place.
static int defense_now(const Body *x) { return x->defense - x->own_ac + max(min(x->lift + sum_of(x, D_DEFENSE), 60), -60); }
static void hear_body(const Body *x, int len)
{
    Somebody *b = find_body(x->id);
    if (!b) return;
    memset(&b->body, 0, sizeof b->body), memcpy(&b->body, x, (__SIZE_TYPE__)len);
    // The moment of the highest Defense stays, because many talents only count for a while.
    if (!b->has_body || defense_now(&b->body) > defense_now(&b->peak)) b->peak = b->body;
    b->has_body = 1;
}
static void hear_knows(const Knows *x) { Somebody *b = find_body(x->id); if (b) b->knows = *x, b->has_knows = 1; }
// A piece of the name of an item (Gear in override/sge_do.nss).
static void hear_gear(Somebody *b, const Called *c)
{
    int v[16];
    for (int i = 0; i < 8; i++) { int two = max(c->two[i] - 1, 0); v[2 * i] = two / 70, v[2 * i + 1] = two % 70; }
    if (v[0] == GEAR_END) { b->gear_done = 1; return; }
    int slot = v[0] / 2, half = v[0] & 1, k = 0;
    if (slot >= MOST_GEAR) return;
    while (k < b->gears && b->gear[k].slot != slot) k++;
    Gear *g = &b->gear[k];
    if (k == b->gears) {
        if (half || b->gears == MOST_GEAR) return;
        b->gears++, memset(g, 0, sizeof *g), g->slot = (u8)slot;
    }
    g->defense = (u8)v[1];
    int at = half ? GEAR_LETTERS : 0, end = at + GEAR_LETTERS;
    for (int i = 0; i < GEAR_LETTERS; i++) g->name[at + i] = v[2 + i] < 66 ? LETTERS[v[2 + i]] : ' ';
    // The end of a first half can be the space between two words, and then the second half follows.
    g->name[end] = 0;
    if (half) while (end > 0 && g->name[end - 1] == ' ') g->name[--end] = 0;
}

static void ask_body(Somebody *b, u64 now) { b->looked = now, send_mod_input(0, KEY("build"), &b->id, 4); }
// One question at a time, first about those of whom nothing is known.
static u64 asked_at;
static void ask_builds(u64 now)
{
    if (!fighting || (now >= asked_at && now - asked_at < ASK_EVERY)) return;
    Somebody *next = 0;
    for (int i = 0; i < bodies; i++) {
        Somebody *b = &body[i];
        Entity e;
        if (b->looked && now >= b->looked && now - b->looked < (b->has_body ? BODY_EVERY : 600)) continue;
        if (next && (next->looked < b->looked || (next->looked == b->looked && !next->has_body))) continue;
        if (read_entity_by_id(b->id, &e) < 0 || e.hp <= 0) continue;
        next = b;
    }
    if (next) { asked_at = now, ask_body(next, now); return; }
    for (int i = 0; i < bodies; i++) {
        Somebody *b = &body[i];
        Entity e;
        // After the name, because both come the same way.
        if (b->gear_done || b->gear_tries >= 4 || !(b->named || b->tries >= 4) || now - b->asked < 1200 || (b->gear_tries && now - b->gear_asked < GEAR_EVERY)) continue;
        if (read_entity_by_id(b->id, &e) < 0 || e.hp <= 0 || read_entity_by_id(b->foe, &e) < 0 || e.hp <= 0) continue;
        b->gear_tries++, b->gear_asked = asked_at = now;
        send_mod_input(0, KEY("gear"), &b->id, 8);  // with the opponent, who asks
        return;
    }
}

// ---------------------------------------------------------------- Writing the page
static void end_line(void)
{
    if (page_count < PAGE_LINES) {
        int n = min(line_end, (int)sizeof page[0] - 1);
        memcpy(page[page_count], line, (__SIZE_TYPE__)n), page[page_count][n] = 0;
        page_color[page_count++] = (u8)page_tint;
    }
    line_end = 0, page_tint = WHITE;
}
static void heading(void) { page_tint = GOLD, end_line(); }
// The next word of a list. When there is no room for it, a new line begins.
static int listed;
static void list_word(const char *s)
{
    if (listed) add(",");
    if (line_end + 1 + length(s) > PAGE_WIDE) end_line(), add("   ");
    else add(listed ? " " : "   ");
    add(s), listed++;
}
static void end_list(void) { if (!listed) add("   none"); listed = 0, end_line(); }
static void add_kind(int kind)  // "Elite Trooper": KIND_NAMES has capitals only
{
    const char *s = KIND_NAMES[kind];
    for (int k = 0; s[k] && line_end < 110; k++) line[line_end++] = (char)(k && s[k - 1] != ' ' && s[k] >= 'A' && s[k] <= 'Z' ? s[k] + 32 : s[k]);
}
static void part_line(int n, const char *why) { if (!n) return; add("   "), add_signed(n), add("  "), add(why), end_line(); }
// What this mod adds, a line for each thing.
static void detail_lines(const Body *x, int what) { for (int i = 0; i < x->count && i < MOST_DETAILS; i++) part_line(gives(&x->detail[i], what), why_name(x->detail[i].feat)); }
static int bit_of(const u32 *set, int i) { return (int)(set[i >> 5] >> (i & 31) & 1); }

static void write_build(const Somebody *b)
{
    static const char *const ABILITY[6] = {"Strength", "Dexterity", "Constitution", "Intelligence", "Wisdom", "Charisma"};
    static const char *const PLACES[MOST_GEAR] = {"Main hand", "Off hand", "Armor", "Head", "Gloves", "Belt", "Implant", "Left arm", "Right arm", "Hide", "Claw", "Claw", "Bite", "Second set", "Second set"};
    const Body *x = &b->body;
    page_count = line_end = listed = 0, page_tint = WHITE;
    if (!b->has_body) {
        add("Nothing is known about this one. The build comes while somebody"), end_line();
        add("fights, a moment after the first blow."), end_line();
        return;
    }
    add_name(b->id), add(", level "), add_number(x->level);
    if (x->flags & FIGHTER_BOSS) add(", boss");
    if (x->race == 5) add(", droid");
    heading();
    for (int i = 0; i < 5; i++) if (x->kind[i] < ALL_KINDS && x->levels[i]) {
        // A class and its levels as one word of the list.
        char word[40];
        int from = line_end, n;
        add_kind(x->kind[i]), add(" "), add_number(x->levels[i]);
        n = min(line_end - from, 39), memcpy(word, line + from, (__SIZE_TYPE__)n), word[n] = 0, line_end = from;
        list_word(word);
    }
    if (!listed) list_word("no class of Saga Edition");
    end_list();
    if (x->level != x->own_level) add("   The game says level "), add_number(x->own_level), add(". Your setting NPC level does the rest."), end_line();
    if (x->counts < x->level) add("   "), add_number(x->counts), add(" levels count for the defenses, the rest are minion levels."), end_line();
    add("   Vitality "), add_number(x->hp), add(" of "), add_number(x->max_hp);
    if (x->max_fp > 0) add(", Force points "), add_number(x->fp), add(" of "), add_number(x->max_fp);
    end_line();
    add("   Base attack bonus "), add_signed(x->bab), add(", alignment "), add_number(x->good_evil), add(" (0 dark, 100 light)"), end_line();

    add("ATTRIBUTES"), heading();
    for (int i = 0; i < 6; i++) { add(i % 3 ? ", " : "   "), add(ABILITY[i]), add(" "), add_number(x->abilities[i]), add(" ("), add_signed(x->mods[i]), add(")"); if (i % 3 == 2) end_line(); }

    // Defense at its highest, with what made it so high.
    int last = defense_now(x);
    x = &b->peak;
    add("DEFENSE "), add_number(defense_now(x));
    if (last < defense_now(x)) add(", the highest in this fight. Last: "), add_number(last);
    heading();
    part_line(10, "for everybody");
#ifdef K1
    part_line(x->base - 10, "armor, natural armor and class of the game");
#else
    part_line(x->base - 10, "armor, natural armor, class and level scaling of the game");
#endif
    part_line(x->dex, "Dexterity, as far as the armor allows");
    if (x->flags & BODY_NO_LEVEL) add("   The level does not count: the setting is off."), end_line();
    else if (x->cut && x->lift == -x->cut) add("   "), add_signed(x->lift), add("  because only "), add_number(x->share), add(" percent of the level counts"), end_line();
    else if (x->lift) {
        add("   "), add_signed(x->lift), add("  level "), add_number(x->counts);
        if (x->share < 100) add(" at "), add_number(x->share), add(" percent");
        if (x->lift != (x->counts * x->share + 50) / 100 + x->reflex - x->armor) add(", class and armor talents");
        else { add(" and class "), add_number(x->reflex); if (x->armor) add(", less the "), add_number(x->armor), add(" above"); }
        end_line();
    }
    detail_lines(x, D_DEFENSE);
    part_line(x->defense - x->base - x->dex - x->own_ac, "items, Force powers and all else of the game");
    x = &b->body;

    static const struct { const char *name; u8 save, ability; } OTHERS[3] = {{"FORTITUDE DEFENSE ", 0, 2}, {"WILL DEFENSE ", 2, 4}, {"REFLEX SAVE ", 1, 1}};
    for (int i = 0; i < 3; i++) {
        int own = max(min(sum_of(x, D_SAVE), 60), -60), rest = x->saves[OTHERS[i].save] - x->own_save, save = rest + own, mod = x->mods[OTHERS[i].ability], bulk = i ? 0 : x->size;
        if (i < 2) add(OTHERS[i].name), add_number(10 + save + bulk + x->resist); else add(OTHERS[i].name), add_signed(save);
        heading();
        if (i < 2) part_line(10, "for everybody");
        part_line(mod, ABILITY[OTHERS[i].ability]);
        detail_lines(x, D_SAVE);
        part_line(rest - mod, "level, class, feats and items of the game");
        part_line(bulk, "size");
        if (i < 2) part_line(x->resist, "Force Resistance or Immunity, only against the Force");
    }

    add("DAMAGE THRESHOLD "), add_number(x->threshold), heading();
    part_line(10, "for everybody");
    part_line(x->counts, "level"), part_line(x->fortitude, "class"), part_line(x->mods[2], "Constitution");
    part_line(x->size, "size"), part_line(x->tough, "Improved Damage Threshold");
    detail_lines(x, D_THRESHOLD);

    add("GEAR"), heading();
    for (int i = 0; i < MOST_GEAR; i++) for (int k = 0; k < b->gears; k++) {
        const Gear *g = &b->gear[k];
        if (g->slot != i) continue;
        add("   "), add(PLACES[i]), add(": "), add(g->name[0] && g->name[0] != ' ' ? g->name : "without a name");
        while (line_end && line[line_end - 1] == ' ') line_end--;
        if (g->defense) add(" (Defense "), add_signed(g->defense), add(")");
        end_line();
    }
    if (!b->gears) add(b->gear_done ? "   none" : "   not known: the fight was over too soon"), end_line();
    else if (!b->gear_done) add("   There may be more: the fight was over too soon."), end_line();

    if (!b->has_knows) return;
    static const char *const TITLE[4] = {"TALENTS ", "CLASS FEATURES ", "FEATS OF THIS MOD ", "FORCE POWERS OF THIS MOD "};
    for (int k = 0; k < 4; k++) {
        int n = 0;
        for (int pass = 0; pass < 2; pass++) {
            for (int f = 0; f < FEATS; f++) {
                if (!bit_of(b->knows.has, f) || (k == 0 ? !is_talent(f) : k == 1 ? !is_feature(f) : k == 2 ? !is_feat(f) : !is_power(f))) continue;
                if (pass) list_word(WORDS[f].name); else n++;
            }
            if (!pass) { if (k == 1 && !n) break; add(TITLE[k]), add_number(n), heading(); } else end_list();
        }
    }
    int n = 0;
    for (int i = 0; i < ASKED_FEATS; i++) n += bit_of(b->knows.feats, i);
    add("FEATS OF THE GAME "), add_number(n), heading();
    for (int i = 0; i < ASKED_FEATS; i++) if (bit_of(b->knows.feats, i)) list_word(ASKED_NAME[i]);
    end_list(), n = 0;
    for (int i = 0; i < ASKED_POWERS; i++) n += bit_of(b->knows.powers, i);
    add("FORCE POWERS OF THE GAME "), add_number(n), heading();
    for (int i = 0; i < ASKED_POWERS; i++) if (bit_of(b->knows.powers, i)) { const char *s = power_name(ASKED_POWER[i]); if (s) list_word(s); }
    end_list();
}

static void draw_build(const Somebody *b)
{
    if (!b) page_count = 0; else write_build(b);
    if (fight_from > max(page_count - BUILD_LINES, 0)) fight_from = max(page_count - BUILD_LINES, 0);
    bus_set_bool(KEY("bp_on"), 1);
    for (int i = 0; i < BUILD_LINES; i++) {
        int at = fight_from + i, n = key_of('b', 20 + i, "");
        say(key_text, n, at < page_count ? page[at] : "");
        paint(key_of('c', 20 + i, ""), at < page_count ? page_color[at] : WHITE);
    }
    bus_set_bool(KEY("r_up"), fight_from > 0);
    bus_set_bool(KEY("r_down"), fight_from + BUILD_LINES < page_count);
    line_end = 0;
}
// The other pages use the same place, so each of them goes before the other comes.
static void close_rows(void)
{
    for (int i = 0; i < LIST_BLOWS; i++) { int n = key_of('r', i, "_on"); bus_set_bool(key_text, n, 0); }
    for (int i = 0; i < REPORT_LINES; i++) { int n = key_of('e', i, ""); bus_remove(key_text, n); }
}
static void clear_build(void)
{
    bus_remove(KEY("bp_on"));
    for (int i = 0; i < BUILD_LINES; i++) { int n = key_of('b', 20 + i, ""); bus_remove(key_text, n); n = key_of('c', 20 + i, ""), bus_remove(key_text, n); }
}
// Somebody of whom nothing is known yet can be asked now, too, if he is still there.
static void open_build(void)
{
    Somebody *b = &body[fight_who];
    Entity e;
    if (!b->has_body && read_entity_by_id(b->id, &e) >= 0 && e.hp > 0) ask_body(b, heard);
}
