// The report of the last fight. The rules send every hit, every roll of their own and what the bonuses
// of each fighter are made of. The rolls of kjk's Classic combat stay with kjk (its messages screen has
// them), so the report says what was needed to hit. This part keeps them until
// the next fight begins, and shows them on a page of the character screen. src/view.c includes it.
#pragma once
enum { MOST_FIGHTERS = 32, MOST_BLOWS = 500, MOST_STATES = 6, NAME_LONGEST = 33 };
enum { B_FIGHT = 98, B_FIGHTER = 140, B_BLOW = 160, B_REPORT = 170, B_FMORE = 173, B_UP, B_DOWN, B_BUILD };
enum { LIST_FIGHTERS = 12, LIST_BLOWS = 6, REPORT_LINES = 5 };
enum { R_ATTACKS, R_TAKEN, R_BONUSES, R_BUILD };
enum { MOST_GEAR = 15, GEAR_NAME = 2 * GEAR_LETTERS + 1, BUILD_LINES = 14 };
typedef struct { u8 slot, defense; char name[GEAR_NAME]; } Gear;
typedef struct { u64 at; Fighter f; } State;
typedef struct {
    u32 id, foe;
    char name[NAME_LONGEST];
    u8 party, named, tries, states, next, twin;
    u64 asked, used_at;
    u16 used;  // the last ability plus 1
    State state[MOST_STATES];
    // The whole build (src/build_page.h): what the rules said last, and what the script said about the gear.
    u8 has_body, has_knows, gears, gear_done, gear_tries;
    u64 looked, gear_asked;
    Body body, peak;  // the last one, and the one with the highest Defense
    Knows knows;
    Gear gear[MOST_GEAR];
} Somebody;
// One attack. In Jedi Academy combat a blade can touch several times in one swing, and that is one attack.
typedef struct {
    u64 at, last;
    u32 by, target;
    i32 base, end;
    u16 feat, spell, threshold;
    i16 bonus, against, points;
    u8 source, delivery, style, touches, rolled, hurt, d20, dice, will, outcome, flags, was, step;
    Why why[MOST_WHYS];
} Attack;
static void said_power(const Hit *h, u64 now);  // in src/view.c
static Somebody body[MOST_FIGHTERS];
static Attack blow[MOST_BLOWS];
static int bodies, blows, fight_open, fighting, fight_tab, fight_who, fight_blow, fight_page, fight_from, lost;
static u64 began, heard;

// How somebody holds the blade now: 1 fast, 2 medium, 3 strong, 6 two blades, 7 a double blade, 0 unknown.
static int style_of(u32 id) { Seen e; return !classic && read_entity_ext(id, &e) > 0 ? e.style : 0; }
static int rank_of(const Fighter *f, int line) { return f && line >= 0 ? f->lines >> 2 * line & 3 : 0; }

static Somebody *find_body(u32 id) { for (int i = 0; i < bodies; i++) if (body[i].id == id) return &body[i]; return 0; }
static Somebody *somebody(u32 id)
{
    Somebody *b = find_body(id);
    if (b || id == NO_ID || bodies >= MOST_FIGHTERS) return b;
    b = &body[bodies++];
    memset(b, 0, sizeof *b);
    b->id = id;
    Entity e;
    // Whether it is an enemy, until the rules say more.
    b->party = id == own_id || (read_entity_by_id(id, &e) >= 0 && !(e.flags & 8));
    return b;
}
// Something happened between two characters. The first thing after a quiet time begins a new report.
static void heard_of(u32 by, u32 target, u64 now)
{
    if (!fighting) bodies = blows = fight_who = fight_from = fight_page = lost = 0, fight_blow = -1, began = now, fighting = 1;
    heard = now;
    Somebody *b = somebody(target);
    if (b) b->foe = by;
    b = somebody(by);
    if (b) b->foe = target;
}
// The newest attack of somebody on somebody that is not older than `ms`.
static Attack *recent(u32 by, u32 target, u64 now, int ms)
{
    for (int i = blows - 1; i >= 0 && i >= blows - 60; i--) if (blow[i].by == by && blow[i].target == target) return now - blow[i].last <= (u64)ms ? &blow[i] : 0;
    return 0;
}
static Attack *new_blow(u32 by, u32 target, u64 now)
{
    if (blows == MOST_BLOWS) {
        // A very long fight: the oldest attacks go.
        for (int i = 0; i + 100 < MOST_BLOWS; i++) blow[i] = blow[i + 100];
        blows -= 100, lost += 100, fight_blow = -1;
    }
    Attack *a = &blow[blows++];
    memset(a, 0, sizeof *a);
    a->at = a->last = now, a->by = by, a->target = target;
    return a;
}
// The check of a power of the game comes with its damage. All damage of one check belongs together.
static Attack *checked(const Hit *h, u64 now)
{
    for (int i = blows - 1; i >= 0 && i >= blows - 60; i--) {
        Attack *a = &blow[i];
        if (a->by == h->by && a->target == h->target && a->rolled && a->d20 == h->d20 && a->spell == h->spell && a->bonus == h->bonus && now - a->last <= 2600) return a;
    }
    Attack *a = new_blow(h->by, h->target, now);
    a->rolled = 1, a->will = h->will, a->d20 = h->d20, a->bonus = h->bonus, a->against = h->needs, a->outcome = h->worked ? ROLL_HIT : ROLL_MISS;
    a->spell = h->spell, a->source = h->source, a->was = a->step = h->was;
    if (h->by == own_id) said_power(h, now);
    return a;
}
static void hear_hit(const Hit *h, u64 now)
{
    if (h->by == h->target) return;  // what somebody does to himself is no attack
    heard_of(h->by, h->target, now);
    if (h->told) { checked(h, now)->last = now; return; }
    Attack *a = h->d20 ? checked(h, now) : recent(h->by, h->target, now, 400);
    int same = h->d20 || (a && a->hurt && a->source == h->source && a->delivery == h->delivery && now - a->last <= 260 && !a->rolled);
    int waits = a && !a->hurt && a->rolled && (a->will ? h->source == 2 : a->outcome != ROLL_MISS);  // a script deals the damage of a Force power, also of one that is resisted
    if (!same && !waits) a = new_blow(h->by, h->target, now), a->was = h->was;
    if (!a->hurt) a->was = h->was, a->style = !h->source && (h->delivery == 3 || h->delivery == 4) ? (u8)style_of(h->by) : 0;
    a->last = now, a->touches++, a->hurt = 1;
    a->base += h->base, a->end += h->end, a->spell = h->spell, a->threshold = h->threshold, a->points = h->points;
    a->source = h->source, a->delivery = h->delivery, a->step = h->step;
    a->flags = (u8)((a->flags & HIT_REACHED) | h->flags);
    if (!a->outcome && !a->will) a->outcome = ROLL_HIT;
    for (int i = 0; i < MOST_WHYS; i++) {
        if (!h->why[i].feat) continue;
        int k = 0;
        while (k < MOST_WHYS && a->why[k].feat && a->why[k].feat != h->why[i].feat) k++;
        if (k == MOST_WHYS) continue;
        if (a->why[k].feat && h->why[i].how == BY_SOAK) a->why[k].amount = (i8)min(a->why[k].amount + h->why[i].amount, 127);
        else a->why[k] = h->why[i];
    }
    // A script that deals damage belongs to the ability that was used last.
    Somebody *b = find_body(h->by);
    if (h->source == 2 && !h->d20 && b && b->used && now - b->used_at < 4000) a->feat = b->used;
}
static void hear_roll(u32 by, u32 target, int feat, int will, int d20, int bonus, int against, int outcome, int dice, u64 now)
{
    heard_of(by, target, now);
    Attack *a = recent(by, target, now, 300);
    if (!a || a->rolled || will || outcome == ROLL_MISS || a->source) a = new_blow(by, target, now);
    a->rolled = 1, a->will = (u8)will, a->d20 = (u8)d20, a->dice = (u8)dice, a->bonus = (i16)bonus, a->against = (i16)against, a->outcome = (u8)outcome;
    if (feat) a->feat = (u16)feat;
}
static void hear_fighter(const Fighter *f, u64 now)
{
    Somebody *b = fighting ? somebody(f->id) : 0;
    if (!b) return;
    b->party = f->flags & FIGHTER_PARTY;
    int last = (b->next + MOST_STATES - 1) % MOST_STATES;
    if (b->states && !differs(&b->state[last].f, f, sizeof *f)) return;
    b->state[b->next].at = now, b->state[b->next].f = *f;
    b->next = (u8)((b->next + 1) % MOST_STATES), b->states = (u8)min(b->states + 1, MOST_STATES);
}
static const char LETTERS[] = " ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789'-.";
static void hear_gear(Somebody *b, const Called *c);  // in src/build_page.h
static void hear_name(const Called *c)
{
    Somebody *b = find_body(c->id);
    if (!b) return;
    if (c->part == GEAR_PART) { hear_gear(b, c); return; }
    int at = c->part ? 16 : 0;
    for (int i = 0; i < 8; i++) {
        int v = max(c->two[i] - 1, 0), one = v / 70, two = v % 70;
        b->name[at++] = one < 66 ? LETTERS[one] : ' ', b->name[at++] = two < 66 ? LETTERS[two] : ' ';
    }
    int end = at;
    while (end > 0 && (b->name[end - 1] == ' ' || !b->name[end - 1])) end--;
    b->name[end] = 0;
    if (!c->part) b->named = 1;
    // Several with the same name get a number.
    b->twin = 0;
    for (int i = 0; i < bodies; i++) if (&body[i] != b && body[i].named) {
        int k = 0;
        while (b->name[k] && b->name[k] == body[i].name[k]) k++;
        if (b->name[k] == body[i].name[k]) { if (!body[i].twin) body[i].twin = 1; b->twin = (u8)max(b->twin, body[i].twin + 1); }
    }
}
static void hear_used(u32 who, int feat, u64 now) { Somebody *b = find_body(who); if (b) b->used = (u16)(feat + 1), b->used_at = now; }

static void ask_builds(u64 now);  // in src/build_page.h
// Every picture: the end of the fight, and the names that are still missing.
static void watch_fight(const Frame *f)
{
    u64 now = f->view_ms;
    if (now < heard) fighting = bodies = blows = 0, heard = now;  // another save
    if (fighting && !(f->flags & (IN_COMBAT | UI_OPEN)) && now - heard > 4000) fighting = 0;
    if (f->flags & UI_OPEN) return;
    for (int i = 0; i < bodies; i++) {
        Somebody *b = &body[i];
        if (b->named || b->tries >= 4 || (b->tries && now - b->asked < 1500)) continue;
        b->tries++, b->asked = now;
        send_mod_input(0, KEY("name"), &b->id, 8);  // with the opponent, who asks
        return;
    }
    ask_builds(now);
}

// ---------------------------------------------------------------- The page
static void add_name(u32 id)
{
    Somebody *b = find_body(id);
    if (!b) { add("somebody"); return; }
    if (b->named && b->name[0]) add(b->name); else add(id == own_id ? "You" : b->party ? "Companion" : "Enemy");
    if (b->twin) add(" "), add_number(b->twin);
}
static void add_points_of(int centi)  // hundredths of a point, with one digit after the point
{
    if (centi < 0) add("-"), centi = -centi;
    int tenths = (centi + 5) / 10;
    if (tenths > 9999999) tenths = 9999999;
    add_number(tenths / 10);
    if (tenths % 10) add("."), add_number(tenths % 10);
}
static const char *why_name(int feat)
{
    static const char *const NAMES_[WHY_END - WHY_LEVEL] = {"half the level", "condition", "marked target", "party", "class", "damage reduction", "crowded", "Use the Force", "NPC level setting", "caught off guard", "other talents and feats"};
    if (feat >= WHY_LEVEL) return feat < WHY_END ? NAMES_[feat - WHY_LEVEL] : "";
    if (feat < FEATS) return WORDS[feat].name;
    return feat >= X_OPEN && feat < X_END ? word_of(feat)->name : "a feat";
}
static void add_moment(u64 at) { int s = at > began ? (int)((at - began) / 1000) : 0; add_number(s / 60), add(s % 60 < 10 ? ":0" : ":"), add_number(s % 60); }
static const char *power_name(int spell) { for (u32 i = 0; i < sizeof POWER_NAMES / sizeof *POWER_NAMES; i++) if (POWER_NAMES[i].row == spell) return POWER_NAMES[i].name; return 0; }
static const char *line_name(int line, int rank)
{
    static const char *const NAME[LINES_ALL][3] = {{"Power Attack", "Improved Power Attack", "Master Power Attack"}, {"Critical Strike", "Improved Critical Strike", "Master Critical Strike"},
        {"Flurry", "Improved Flurry", "Master Flurry"}, {"Power Blast", "Improved Power Blast", "Master Power Blast"}, {"Rapid Shot", "Improved Rapid Shot", "Master Rapid Shot"}, {"Sniper Shot", "Improved Sniper Shot", "Master Sniper Shot"}};
    return NAME[line][rank - 1];
}
// What a feat attack does, in kjk's Jedi Academy and Advanced combat.
static void add_line(int line, int rank)
{
    static const u8 RAPID[4] = {0, 4, 2, 1};
    if (line == LINE_POWER || line == LINE_BLAST) add("+"), add_number(POWER_DAMAGE[rank]), add(" damage, -3 attack");
    if (line == LINE_CRITICAL) add("threat range x"), add_number(rank + 1);
    if (line == LINE_FLURRY) { add("140% damage"); if (FLURRY_COSTS[rank]) add(", -"), add_number(FLURRY_COSTS[rank]), add(" attack"); }
    if (line == LINE_RAPID) add(rank > 2 ? "4 shots, -" : "3 shots, -"), add_number(RAPID[rank]), add(" attack");
    if (line == LINE_SNIPER) add("threat range x"), add_number(rank + 1), add(", +"), add_number(2 + 2 * rank), add(" attack");
}
static const Fighter *state_at(u32 id, u64 at);
// The feat attack that a blow of a single blade carried, or -1. An ability carries it for the player only.
static int carried(const Attack *a)
{
    int line = !a->rolled || a->by == own_id ? line_of_style(a->style) : -1;
    return rank_of(state_at(a->by, a->at), line) ? line : -1;
}
static const char *means(const Attack *a)  // what it was done with
{
    if (a->feat) return why_name(a->feat - 1);
    int line = carried(a);
    if (line >= 0) return line_name(line, rank_of(state_at(a->by, a->at), line));
    if (a->source == 3) return "an explosive";
    if (a->source) { const char *p = power_name(a->spell); return p ? p : a->source == 1 ? "a Force power" : "an effect"; }
    return 0;
}
// What the bonuses of somebody were made of at a moment: the last news before it, or the first after it.
static const Fighter *state_at(u32 id, u64 at)
{
    const Somebody *b = find_body(id);
    const State *before = 0, *after = 0;
    for (int i = 0; b && i < b->states; i++) {
        const State *s = &b->state[i];
        if (s->at <= at) { if (!before || s->at >= before->at) before = s; }
        else if (!after || s->at < after->at) after = s;
    }
    return before ? &before->f : after ? &after->f : 0;
}
static void put_e(int n) { int m = key_of('e', n, ""); bus_set_str(key_text, m, line, min(line_end, 126)); line_end = 0; }
static void add_parts(const Fighter *f, int damage)
{
    int n = 0;
    for (int i = 0; f && i < f->count && i < MOST_PARTS; i++) {
        int v = damage ? f->part[i].damage : f->part[i].attack;
        if (!v || line_end > 100) continue;
        if (n++) add(", ");
        add(why_name(f->part[i].feat)), add(" "), add_signed(v);
    }
    if (!n) add("none");
}
// "Soldier 7, Elite Trooper 4": KIND_NAMES has capitals only.
static void add_classes(const Fighter *f)
{
    int n = 0;
    for (int i = 0; i < 3; i++) {
        if (f->kind[i] >= ALL_KINDS || !f->levels[i]) continue;
        if (n++) add(", ");
        const char *s = KIND_NAMES[f->kind[i]];
        for (int k = 0; s[k] && line_end < 110; k++) line[line_end++] = (char)(k && s[k - 1] != ' ' && s[k] >= 'A' && s[k] <= 'Z' ? s[k] + 32 : s[k]);
        add(" "), add_number(f->levels[i]);
    }
    if (n) add(f->flags & FIGHTER_BOSS ? " (boss). " : ". ");
}
// How good the attack of somebody is, as kjk counts it in Jedi Academy combat, without a few rare feats.
static int attack_of(const Fighter *f) { return f->bab + (f->weapon == 5 ? f->dexterity : max(f->strength, f->weapon == 4 ? f->dexterity : -9)) + f->plus_attack + f->effects; }

static const char *versus(int will)
{
    static const char *const WORD[] = {" against Defense ", " against Will ", " against Fortitude ", " against Reflex ", " against a Strength check of ", " and needed "};
    return WORD[min(will, VS_DC)];
}
static void tell_blow(const Attack *a)
{
    const Fighter *f = state_at(a->by, a->at), *g = state_at(a->target, a->at);
    const char *with = means(a);
    int line_ = carried(a), rank = rank_of(f, line_);
    int cost = !rank ? 0 : line_ == LINE_POWER ? POWER_COSTS : line_ == LINE_FLURRY ? FLURRY_COSTS[rank] : 0;
    add_name(a->by), add(" -> "), add_name(a->target);
    if (with) add(", "), add(with);
    add(a->will ? a->outcome ? ": it worked" : ": resisted" : a->outcome == ROLL_CRITICAL ? ": critical hit" : a->outcome == ROLL_MISS ? ": missed" : a->flags & HIT_STOPPED ? ": stopped" : ": hit");
    if (a->touches > 1) add(" ("), add_number(a->touches), add(" touches)");
    put_e(0);
    if (a->rolled) {
        add(a->will ? "Roll: " : "Attack roll: ");
        add_number(a->d20), add(a->bonus < 0 ? " - " : " + "), add_number(a->bonus < 0 ? -a->bonus : a->bonus), add(" = "), add_number(a->d20 + a->bonus);
        add(versus(a->will)), add_number(a->against), add(".");
        if (!a->will && a->d20 == 20) add(" A 20 always hits.");
        if (!a->will && a->d20 == 1) add(" A 1 always misses.");
    } else if (a->source) add("Nobody rolls an attack for this.");
    else if (f && g) {
        int attack = attack_of(f) - cost, part = max(min((21 + attack - g->defense) * 5, 95), 5);
        if (classic) {
            add("Attack "), add_signed(attack), add(" against Defense "), add_number(g->defense), add(": a roll of "), add_number(max(min(g->defense - attack, 20), 2)), add(" or more was needed. The roll is under Messages, Combat.");
        } else
        add("No attack roll: it touched. Attack "), add_signed(attack), add(" against Defense "), add_number(g->defense), add(" lets about "), add_number(part), add(" percent of the damage through.");
    } else if (!classic) add("No attack roll: the weapon touched its target.");
    put_e(1);
    if (a->hurt) {
        add("Damage: "), add_points_of(a->end);
        if (a->end != a->base) add(" (the game "), add_points_of(a->base), add(")");
        add(". ");
        if (a->dice) add("Dice "), add_number(a->dice), add(". ");
        else if (!a->source && f && f->dice) {
            add("Weapon "), add_number(f->dice), add("d"), add_number(f->die);
            if (f->bonus_dice) add(" + "), add_number(f->bonus_dice), add("d"), add_number(f->bonus_die);
            add(". ");
        }
        if (!a->source && f) {
            // kjk counts the bonuses of this mod to the weapon's own.
            int own = f->plus_damage - f->damage, sum = own + (f->weapon != 5 ? f->strength : 0) + a->points + a->dice + (rank && line_ == LINE_POWER ? POWER_DAMAGE[rank] : 0);
            if (own) add(a->dice || !f->dice ? "Weapon " : "Its bonus "), add_signed(own), add(". ");
            if (f->weapon != 5 && f->strength) add("Strength "), add_signed(f->strength), add(". ");
            add("Bonuses "), add_signed(a->points), add(".");
            // An attack that does more or less than the sum, such as a critical hit or a second attack.
            if (a->dice && sum > 0) {
                int percent = a->base / sum;
                if (percent < 95 || percent > 105) add(" All of it times "), add_points_of(percent), add(".");
            }
        }
    } else add(a->will ? "" : a->outcome == ROLL_MISS ? "No damage." : "");
    put_e(2);
    if (!a->source && !a->will) {
        if (rank) add(line_name(line_, rank)), add(": "), add_line(line_, rank), add(". ");
        add(a->hurt ? "Bonuses to damage: " : "Bonuses to attack: "), add_parts(f, a->hurt), add(".");
    }
    put_e(3);
    int n = 0;
    for (int i = 0; i < MOST_WHYS; i++) {
        const Why *w = &a->why[i];
        if (!w->feat || line_end > 90) continue;
        add(n++ ? ", " : "On this hit: ");
        add(why_name(w->feat - 1)), add(w->how == BY_POINTS || w->how == BY_MORE ? " +" : " -"), add_number(w->amount);
        if (w->how == BY_MORE || w->how == BY_LESS) add("%");
    }
    if (n) add(". ");
    if (a->hurt && a->step > a->was) add_number(a->step - a->was), add(a->step - a->was == 1 ? " step" : " steps"), add(" down the condition track"), add(a->flags & HIT_REACHED ? " (reached the threshold of " : ""), a->flags & HIT_REACHED ? add_number(a->threshold) : (void)0, add(a->flags & HIT_REACHED ? ")." : ".");
    put_e(4);
}

// The attacks of the chosen fighter, the newest last: how many there are, and the n-th of them.
static int listed_blow(u32 id, int n)
{
    if (fight_tab == R_BUILD) return n < 0 ? 0 : -1;
    int count = 0;
    for (int i = 0; i < blows; i++) if ((fight_tab == R_TAKEN ? blow[i].target : blow[i].by) == id && count++ == n) return i;
    return n < 0 ? count : -1;
}
static int in_order(int n)  // the player, the party and the others
{
    for (int side = 2; side >= 0; side--) for (int i = 0; i < bodies; i++) if ((body[i].id == own_id ? 2 : body[i].party != 0) == side && !n--) return i;
    return -1;
}
#include "build_page.h"
static void draw_fight(void)
{
    if (fight_who >= bodies) fight_who = 0;
    line_end = 0;
    if (!bodies) add("THERE WAS NO FIGHT YET");
    else add(fighting ? "THIS FIGHT: " : "LAST FIGHT: "), add_moment(heard);
    bus_set_str(KEY("f_title"), line, line_end), line_end = 0;
    for (int i = 0; i < LIST_FIGHTERS; i++) {
        int n = key_of('f', i, "_on"), w = in_order(fight_page * LIST_FIGHTERS + i);
        bus_set_bool(key_text, n, w >= 0);
        if (w < 0) continue;
        add_name(body[w].id);
        n = key_of('f', i, ""), bus_set_str(key_text, n, line, line_end), line_end = 0;
        paint(key_of('f', i, "_c"), w == fight_who ? GOLD : body[w].party ? GREEN : RED);
    }
    bus_set_bool(KEY("f_more"), bodies > LIST_FIGHTERS);
    u32 id = bodies ? body[fight_who].id : NO_ID;
    int out = 0, in = 0, hits = 0, tries = 0, taken = 0, best = 0, steps = 0;
    for (int i = 0; i < blows; i++) {
        const Attack *a = &blow[i];
        if (a->by == id && (!a->will || a->hurt)) tries++, hits += a->hurt && !(a->flags & HIT_STOPPED), out += a->end, best = max(best, a->end);
        if (a->target == id && a->hurt) taken++, in += a->end, steps += max(a->step - a->was, 0);
    }
    if (bodies) add("Dealt "), add_points_of(out), add(" damage in "), add_number(hits), add(hits == 1 ? " hit. " : " hits. "), hits ? add("Best: "), add_points_of(best), add(". ") : (void)0, tries > hits ? add("Missed or stopped: "), add_number(tries - hits), add(".") : (void)0;
    bus_set_str(KEY("y0"), line, min(line_end, 126)), line_end = 0;
    if (bodies) add("Took "), add_points_of(in), add(" damage in "), add_number(taken), add(taken == 1 ? " hit. " : " hits. "), add_number(steps), add(steps == 1 ? " step down the condition track." : " steps down the condition track.");
    bus_set_str(KEY("y1"), line, min(line_end, 126)), line_end = 0;
    for (int i = 0; i < 4; i++) paint(key_of('u', i, ""), i == fight_tab ? GOLD : GREEN);
    if (fight_tab == R_BUILD) { draw_build(bodies ? &body[fight_who] : 0); return; }

    const Fighter *f = fight_tab == R_BONUSES ? state_at(id, heard) : 0;
    // The feat attacks that fit the weapon come before the bonuses.
    int lines[3], known = 0, style = f ? style_of(id) : 0;
    for (int i = 0; f && i < 3; i++) { int line = f->weapon == 5 ? LINE_BLAST + i : i; if (rank_of(f, line)) lines[known++] = line; }
    int count = fight_tab == R_BONUSES ? f ? f->count + known : 0 : listed_blow(id, -1);
    if (fight_from > max(count - LIST_BLOWS, 0)) fight_from = max(count - LIST_BLOWS, 0);
    for (int i = 0; i < LIST_BLOWS; i++) {
        int n = key_of('r', i, "_on"), at = fight_from + i, color = WHITE;
        bus_set_bool(key_text, n, at < count);
        if (at >= count) continue;
        if (f && at < known) {
            static const char *const HOW[3] = {" (strong style)", " (medium style)", " (fast style)"};
            int line = lines[at], single = f->weapon == 3 || f->weapon == 4 ? style < 6 : 0;
            add(line_name(line, rank_of(f, line))), add(": "), add_line(line, rank_of(f, line));
            add(classic ? " (when used)" : line >= LINE_BLAST ? " (alternate attack)" : single ? HOW[line] : " (when chosen)");
            if (single && line_of_style(style) == line) add(", in use"), color = GOLD;
        } else if (f) {
            const Part *p = &f->part[at - known];
            add(why_name(p->feat)), add(": ");
            if (p->attack) add_signed(p->attack), add(" attack");
            if (p->attack && p->damage) add(", ");
            if (p->damage) add_signed(p->damage), add(" damage");
        } else {
            int k = listed_blow(id, at);
            const Attack *a = &blow[k];
            const char *with = means(a);
            add_moment(a->at), add("  "), add_name(fight_tab == R_TAKEN ? a->by : a->target);
            if (with) add(", "), add(with);
            if (a->will) { add(a->outcome ? ": worked" : ": resisted"); if (a->hurt) add(", "), add_points_of(a->end); }
            else if (a->flags & HIT_STOPPED) add(": stopped");
            else if (a->hurt) add(a->outcome == ROLL_CRITICAL ? ": critical " : ": "), add_points_of(a->end);
            else add(a->outcome == ROLL_MISS ? ": missed" : ": no damage");
            color = k == fight_blow ? GOLD : a->outcome == ROLL_CRITICAL ? RED : a->hurt && !(a->flags & HIT_STOPPED) ? WHITE : GRAY;
        }
        n = key_of('r', i, ""), bus_set_str(key_text, n, line, min(line_end, 126)), line_end = 0;
        paint(key_of('r', i, "_c"), color);
    }
    bus_set_bool(KEY("r_up"), fight_from > 0);
    bus_set_bool(KEY("r_down"), fight_from + LIST_BLOWS < count);
    if (fight_tab == R_BONUSES) {
        for (int i = 0; i < REPORT_LINES; i++) {
            if (f && i == 0) add("Attack "), add_signed(attack_of(f)), add(": base attack bonus "), add_signed(f->bab), add(f->weapon == 5 ? ", Dexterity " : ", Strength or Dexterity "), add_signed(attack_of(f) - f->bab - f->plus_attack - f->effects), add(", weapon "), add_signed(f->plus_attack), add(", everything else "), add_signed(f->effects), add(".");
            if (f && i == 1) {
                add("Damage: ");
                if (f->dice) add("weapon "), add_number(f->dice), add("d"), add_number(f->die), add(" "), add_signed(f->plus_damage - f->damage), add(", ");
                if (f->weapon != 5) add("Strength "), add_signed(f->strength), add(", ");
                add("bonuses of this mod "), add_signed(f->damage), add(".");
            }
            if (f && i == 2 && f->times > 1) add("Critical hit on "), add_number(21 - max(f->threat, 1)), add(f->threat > 1 ? " to 20" : ""), add(", times "), add_number(f->times), add(".");
            if (f && i == 3) add_classes(f), add("Defense "), add_number(f->defense), add(", level "), add_number(f->level), add(".");
            if (f && i == 4 && f->knows[0]) {
                add("Knows ");
                if (f->counts) add_number(f->counts & 31), add(" talents, "), add_number(f->counts >> 5 & 63), add(" feats, "), add_number(f->counts >> 11), add(" powers: ");
                for (int k = 0; k < MOST_KNOWS && f->knows[k] && line_end < 95; k++) { if (k) add(", "); add(why_name(f->knows[k] - 1)); }
                add(".");
            }
            if (!f && i == 0) add("Nothing is known about this one.");
            put_e(i);
        }
    } else if (fight_blow >= 0 && fight_blow < blows && (fight_tab == R_TAKEN ? blow[fight_blow].target : blow[fight_blow].by) == id) tell_blow(&blow[fight_blow]);
    else for (int i = 0; i < REPORT_LINES; i++) {
        if (!i) add(bodies ? "Click on an attack to see its rolls and where the damage came from." : "Come back after a fight.");
        put_e(i);
    }
}
// In a fight, over the action bar: the feat attack that the style of a single blade carries. For all other
// weapons kjk shows it itself, next to the action bar.
static void draw_feat(const Frame *f)
{
    static int shown;
    int style = f->flags & IN_COMBAT && !(f->flags & (UI_OPEN | TALKING | MINIGAME)) && (own_weapon == 3 || own_weapon == 4) && own_lines & 63 ? style_of(f->own) : 0;
    int which = line_of_style(style), rank = which < 0 ? 0 : own_lines >> 2 * which & 3;
    if (which < 0) { if (shown) bus_remove(KEY("fa_on")), bus_remove(KEY("fa")), shown = 0; return; }
    line_end = 0;
    if (rank) add(line_name(which, rank)), add(": "), add_line(which, rank);
    else add("No feat attack in this style");
    bus_set_str(KEY("fa"), line, line_end), bus_set_bool(KEY("fa_on"), 1);
    line_end = 0, shown = 1;
}
static void show_fight(int on)
{
    if (on == fight_open) return;
    fight_open = on;
    bus_set_bool(KEY("fight"), on);
    bus_set_bool(KEY("any"), on || open || stats_open);
    if (on) {
        // The player's own attacks, from the end of the fight.
        fight_tab = R_ATTACKS, fight_blow = -1, fight_page = 0, fight_from = MOST_BLOWS, fight_who = 0;
        for (int i = 0; i < bodies; i++) if (body[i].id == own_id) fight_who = i;
        return;
    }
    static const char *const ENDS[3] = {"_on", "", "_c"};
    for (int k = 0; k < 3; k++) {
        for (int i = 0; i < LIST_FIGHTERS; i++) { int n = key_of('f', i, ENDS[k]); bus_remove(key_text, n); }
        for (int i = 0; i < LIST_BLOWS; i++) { int n = key_of('r', i, ENDS[k]); bus_remove(key_text, n); }
    }
    for (int i = 0; i < REPORT_LINES; i++) { int n = key_of('e', i, ""); bus_remove(key_text, n); }
    clear_build();
    bus_remove(KEY("f_more")), bus_remove(KEY("r_up")), bus_remove(KEY("r_down"));
}
static void press_fight(int b)
{
    if (b == B_FIGHT) { show_fight(1); return; }
    if (!fight_open) return;
    if (b >= B_FIGHTER && b < B_FIGHTER + LIST_FIGHTERS) {
        int w = in_order(fight_page * LIST_FIGHTERS + b - B_FIGHTER);
        if (w >= 0) fight_who = w, fight_blow = -1, fight_from = fight_tab >= R_BONUSES ? 0 : MOST_BLOWS;
        if (fight_tab == R_BUILD) open_build();
    }
    if (b >= B_BLOW && b < B_BLOW + LIST_BLOWS && fight_tab < R_BONUSES) { int k = listed_blow(body[fight_who].id, fight_from + b - B_BLOW); if (k >= 0) fight_blow = k; }
    if (b >= B_REPORT && b < B_REPORT + 3 && fight_tab == R_BUILD) clear_build();
    if (b == B_BUILD && bodies) close_rows(), fight_tab = R_BUILD, fight_from = 0, open_build();
    if (b >= B_REPORT && b < B_REPORT + 3) fight_tab = b - B_REPORT, fight_blow = -1, fight_from = fight_tab == R_BONUSES ? 0 : MOST_BLOWS;
    if (b == B_FMORE) fight_page = (fight_page + 1) * LIST_FIGHTERS < bodies ? fight_page + 1 : 0;
    int by = fight_tab == R_BUILD ? BUILD_LINES - 1 : LIST_BLOWS;
    if (b == B_UP) fight_from = max(fight_from - by, 0);
    if (b == B_DOWN) fight_from += by;
}
