// The report of the last fight. The rules send every hit, every roll of their own and what the bonuses
// of each fighter are made of. The rolls of kjk's Classic combat stay with kjk (its messages screen has
// them), so the report says what was needed to hit. This part keeps them until
// the next fight begins, and shows them on a page of the character screen. src/view.c includes it.
#pragma once
enum { MOST_FIGHTERS = 32, MOST_BLOWS = 500, MOST_STATES = 6, NAME_LONGEST = 33 };
enum { B_FIGHT = 98, B_FIGHTER = 140, B_BLOW = 160, B_REPORT = 170, B_FMORE = 173, B_UP, B_DOWN };
enum { LIST_FIGHTERS = 12, LIST_BLOWS = 6, REPORT_LINES = 5 };
enum { R_ATTACKS, R_TAKEN, R_BONUSES };
typedef struct { u64 at; Fighter f; } State;
typedef struct {
    u32 id, foe;
    char name[NAME_LONGEST];
    u8 party, named, tries, states, next, twin;
    u64 asked, used_at;
    u16 used;  // the last ability plus 1
    State state[MOST_STATES];
} Somebody;
// One attack. In Jedi Academy combat a blade can touch several times in one swing, and that is one attack.
typedef struct {
    u64 at, last;
    u32 by, target;
    i32 base, end;
    u16 feat, spell, threshold;
    i16 bonus, against, points;
    u8 source, delivery, touches, rolled, hurt, d20, dice, will, outcome, flags, was, step;
    Why why[MOST_WHYS];
} Attack;
static Somebody body[MOST_FIGHTERS];
static Attack blow[MOST_BLOWS];
static int classic, bodies, blows, fight_open, fighting, fight_tab, fight_who, fight_blow, fight_page, fight_from, lost;
static u64 began, heard;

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
static void hear_hit(const Hit *h, u64 now)
{
    if (h->by == h->target) return;  // what somebody does to himself is no attack
    heard_of(h->by, h->target, now);
    Attack *a = recent(h->by, h->target, now, 400);
    int same = a && a->hurt && a->source == h->source && a->delivery == h->delivery && now - a->last <= 260 && !a->rolled;
    int waits = a && !a->hurt && a->rolled && a->outcome != ROLL_MISS && !a->will;
    if (!same && !waits) a = new_blow(h->by, h->target, now), a->was = h->was;
    if (!a->hurt) a->was = h->was;
    a->last = now, a->touches++, a->hurt = 1;
    a->base += h->base, a->end += h->end, a->spell = h->spell, a->threshold = h->threshold, a->points = h->points;
    a->source = h->source, a->delivery = h->delivery, a->step = h->step;
    a->flags = (u8)((a->flags & HIT_REACHED) | h->flags);
    if (!a->outcome) a->outcome = ROLL_HIT;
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
    if (h->source == 2 && b && b->used && now - b->used_at < 4000) a->feat = b->used;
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
static void hear_name(const Called *c)
{
    static const char LETTERS[] = " ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789'-.";
    Somebody *b = find_body(c->id);
    if (!b) return;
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
    static const char *const NAMES_[WHY_END - WHY_LEVEL] = {"half the level", "condition", "marked target", "party", "class", "damage reduction", "crowded"};
    if (feat >= WHY_LEVEL) return feat < WHY_END ? NAMES_[feat - WHY_LEVEL] : "";
    if (feat < FEATS) return WORDS[feat].name;
    return feat >= X_OPEN && feat < X_END ? word_of(feat)->name : "a feat";
}
static void add_moment(u64 at) { int s = at > began ? (int)((at - began) / 1000) : 0; add_number(s / 60), add(s % 60 < 10 ? ":0" : ":"), add_number(s % 60); }
static const char *power_name(int spell) { for (u32 i = 0; i < sizeof POWER_NAMES / sizeof *POWER_NAMES; i++) if (POWER_NAMES[i].row == spell) return POWER_NAMES[i].name; return 0; }
static const char *means(const Attack *a)  // what it was done with
{
    if (a->feat) return why_name(a->feat - 1);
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

static void tell_blow(const Attack *a)
{
    const Fighter *f = state_at(a->by, a->at), *g = state_at(a->target, a->at);
    const char *with = means(a);
    add_name(a->by), add(" -> "), add_name(a->target);
    if (with) add(", "), add(with);
    add(a->will ? a->outcome ? ": it worked" : ": resisted" : a->outcome == ROLL_CRITICAL ? ": critical hit" : a->outcome == ROLL_MISS ? ": missed" : a->flags & HIT_STOPPED ? ": stopped" : ": hit");
    if (a->touches > 1) add(" ("), add_number(a->touches), add(" touches)");
    put_e(0);
    if (a->rolled) {
        add(a->will ? "Roll: " : "Attack roll: ");
        add_number(a->d20), add(a->bonus < 0 ? " - " : " + "), add_number(a->bonus < 0 ? -a->bonus : a->bonus), add(" = "), add_number(a->d20 + a->bonus);
        add(a->will ? " against Will " : " against Defense "), add_number(a->against), add(".");
        if (!a->will && a->d20 == 20) add(" A 20 always hits.");
        if (!a->will && a->d20 == 1) add(" A 1 always misses.");
    } else if (a->source) add("Nobody rolls an attack for this.");
    else if (f && g) {
        int attack = attack_of(f), part = max(min((21 + attack - g->defense) * 5, 95), 5);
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
            int own = f->plus_damage - f->damage, sum = own + (f->weapon != 5 ? f->strength : 0) + a->points + a->dice;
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
    if (!a->source && !a->will) add(a->hurt ? "Bonuses to damage: " : "Bonuses to attack: "), add_parts(f, a->hurt), add(".");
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
    int count = 0;
    for (int i = 0; i < blows; i++) if ((fight_tab == R_TAKEN ? blow[i].target : blow[i].by) == id && count++ == n) return i;
    return n < 0 ? count : -1;
}
static int in_order(int n)  // the player, the party and the others
{
    for (int side = 2; side >= 0; side--) for (int i = 0; i < bodies; i++) if ((body[i].id == own_id ? 2 : body[i].party != 0) == side && !n--) return i;
    return -1;
}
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
        if (a->by == id && !a->will) tries++, hits += a->hurt && !(a->flags & HIT_STOPPED), out += a->end, best = max(best, a->end);
        if (a->target == id && a->hurt) taken++, in += a->end, steps += max(a->step - a->was, 0);
    }
    if (bodies) add("Dealt "), add_points_of(out), add(" damage in "), add_number(hits), add(hits == 1 ? " hit. " : " hits. "), hits ? add("Best: "), add_points_of(best), add(". ") : (void)0, tries > hits ? add("Missed or stopped: "), add_number(tries - hits), add(".") : (void)0;
    bus_set_str(KEY("y0"), line, min(line_end, 126)), line_end = 0;
    if (bodies) add("Took "), add_points_of(in), add(" damage in "), add_number(taken), add(taken == 1 ? " hit. " : " hits. "), add_number(steps), add(steps == 1 ? " step down the condition track." : " steps down the condition track.");
    bus_set_str(KEY("y1"), line, min(line_end, 126)), line_end = 0;
    for (int i = 0; i < 3; i++) paint(key_of('u', i, ""), i == fight_tab ? GOLD : GREEN);

    const Fighter *f = fight_tab == R_BONUSES ? state_at(id, heard) : 0;
    int count = fight_tab == R_BONUSES ? f ? f->count : 0 : listed_blow(id, -1);
    if (fight_from > max(count - LIST_BLOWS, 0)) fight_from = max(count - LIST_BLOWS, 0);
    for (int i = 0; i < LIST_BLOWS; i++) {
        int n = key_of('r', i, "_on"), at = fight_from + i, color = WHITE;
        bus_set_bool(key_text, n, at < count);
        if (at >= count) continue;
        if (f) {
            const Part *p = &f->part[at];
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
            if (a->will) add(a->outcome ? ": worked" : ": resisted");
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
    bus_remove(KEY("f_more")), bus_remove(KEY("r_up")), bus_remove(KEY("r_down"));
}
static void press_fight(int b)
{
    if (b == B_FIGHT) { show_fight(1); return; }
    if (!fight_open) return;
    if (b >= B_FIGHTER && b < B_FIGHTER + LIST_FIGHTERS) {
        int w = in_order(fight_page * LIST_FIGHTERS + b - B_FIGHTER);
        if (w >= 0) fight_who = w, fight_blow = -1, fight_from = fight_tab == R_BONUSES ? 0 : MOST_BLOWS;
    }
    if (b >= B_BLOW && b < B_BLOW + LIST_BLOWS && fight_tab != R_BONUSES) { int k = listed_blow(body[fight_who].id, fight_from + b - B_BLOW); if (k >= 0) fight_blow = k; }
    if (b >= B_REPORT && b < B_REPORT + 3) fight_tab = b - B_REPORT, fight_blow = -1, fight_from = fight_tab == R_BONUSES ? 0 : MOST_BLOWS;
    if (b == B_FMORE) fight_page = (fight_page + 1) * LIST_FIGHTERS < bodies ? fight_page + 1 : 0;
    if (b == B_UP) fight_from = max(fight_from - LIST_BLOWS, 0);
    if (b == B_DOWN) fight_from += LIST_BLOWS;
}
