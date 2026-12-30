// Force powers as in Saga Edition: one Use the Force check, d20 + half the level + the ability + 5,
// against a defense of each target or a fixed number. rules.c includes this in the middle, and the
// setting "use_the_force" turns it on and off. Without it, land() in rules.c does what it always did.
//
// The numbers follow the pages of https://swse.fandom.com/wiki/Force_Powers. Where the game needs
// something that the book does not have, the line says so.
#pragma once
static int force_checks;  // the player's setting, read at the start of each call

// `dc`: the result that the power needs to do anything, or 0. `dice` are d6 of damage, and `grow` more
// of them for every 5 points above the DC, up to `tiers` steps. For powers that strike with the weapon,
// both are tens of percent of its damage instead. `half`: a target that resists takes half the damage.
enum { F_HALF = 1, F_LIVING = 2, F_BURNS = 4, F_LASTS = 8 };  // only on the living, burns once more, goes on like Corruption
typedef struct { u16 feat; u8 against, dc, dice, grow, tiers, down, flags; } Check;
static const Check CHECKS[] = {
    // Against a defense of the target.
    {F_FORCE_DISARM, VS_REFLEX, 0, 0, 0, 1, 0, 0},
    {F_FORCE_SLAM, VS_FORTITUDE, 0, 4, 0, 1, 0, F_HALF},
    {F_MOVE_OBJECT, VS_WILL, 15, 2, 2, 5, 0, 0},
    {F_FORCE_BLAST, VS_REFLEX, 15, 2, 1, 4, 0, 0},
    {F_REPULSE, VS_STRENGTH, 0, 0, 0, 1, 0, 0},
    {F_COMBUSTION, VS_FORTITUDE, 0, 4, 0, 1, 0, F_BURNS},
    {F_CRYOKINESIS, VS_FORTITUDE, 0, 0, 0, 1, 0, 0},  // the book only has it for objects
    {F_MALACIA, VS_FORTITUDE, 0, 0, 0, 1, 0, F_LIVING},
    {F_OBSCURE, VS_WILL, 0, 0, 0, 1, 0, F_LIVING},
    {F_MORICHRO, VS_FORTITUDE, 0, 0, 0, 1, 0, F_LIVING},
    {F_MEMORY_WALK, VS_WILL, 20, 2, 0, 4, 0, F_LIVING},
    {F_THOUGHT_BOMB, VS_WILL, 0, 5, 0, 1, 0, 0},  // 2d6 in the book, but here it costs 50 Force points
    {F_LIGHTNING_BURST, VS_REFLEX, 0, 3, 0, 1, 1, F_HALF},
    {F_CORRUPTION, VS_FORTITUDE, 15, 2, 1, 4, 0, F_LASTS},
    {F_SARLACC_SWEEP, VS_REFLEX, 15, 2, 1, 4, 0, 0},
    {F_DISARMING_SLASH, VS_REFLEX, 15, 2, 0, 1, 0, 0},
    // Against a fixed number, and nobody can resist.
    {F_SHATTERPOINT, VS_NONE, 25, 0, 0, 4, 0, 0},
    {F_FORCE_LIGHT, VS_NONE, 20, 3, 1, 4, 0, 0},  // half the damage to those who are not on the dark side
    {F_HATRED, VS_NONE, 15, 2, 1, 4, 0, 0},
    // The weapon of the character strikes, and that is an attack roll of its own.
    {F_KINETIC_COMBAT, VS_NONE, 20, 10, 0, 1, 0, 0},
    {F_SABER_SWARM, VS_NONE, 20, 7, 1, 4, 0, 0},
    {F_FALLING_AVALANCHE, VS_NONE, 15, 20, 5, 4, 0, 0},
    // For oneself and for friends: half of what the power says, then all of it, one and a half, and twice.
    {F_BATTLE_STRIKE, VS_NONE, 15, 0, 0, 3, 0, 0},
    {F_DARK_RAGE, VS_NONE, 15, 0, 0, 3, 0, 0},
    {F_CONVECTION, VS_NONE, 15, 0, 0, 4, 0, 0},
    {F_PRESCIENCE, VS_NONE, 15, 0, 0, 3, 0, 0},
    {F_SURGE, VS_NONE, 10, 0, 0, 3, 0, 0},
    {F_CLOAK, VS_NONE, 15, 0, 0, 1, 0, 0},
    {F_CRUCITORN, VS_NONE, 15, 0, 0, 4, 0, 0},
    {F_CIRCLE_OF_SHELTER, VS_NONE, 20, 0, 0, 3, 0, 0},
    {F_INSPIRE, VS_NONE, 20, 0, 0, 4, 0, 0},
    {F_VITAL_TRANSFER, VS_NONE, 15, 0, 0, 3, 0, 0},
    // These have no fixed numbers in the book, so they have those of most other powers.
    {F_NEGATE_ENERGY, VS_NONE, 15, 0, 0, 1, 0, 0},
    {F_FARSEEING, VS_NONE, 15, 0, 0, 3, 0, 0},
    {F_TECHNOMETRY, VS_NONE, 15, 0, 0, 3, 0, 0},
    {F_REBUKE, VS_NONE, 15, 0, 0, 3, 0, 0},
    {F_ENLIGHTEN, VS_NONE, 15, 0, 0, 4, 0, 0},
    {F_BARRIER_OF_BLADES, VS_NONE, 15, 0, 0, 3, 0, 0},
    {F_MAKASHI_RIPOSTE, VS_NONE, 15, 0, 0, 3, 0, 0},
};
// The check of an ability, or nothing when it has none or the setting is off.
static const Check *check_of(int act)
{
    if (!force_checks) return 0;
    for (u32 i = 0; i < sizeof CHECKS / sizeof *CHECKS; i++) if (CHECKS[i].feat == ACT[act].feat) return &CHECKS[i];
    return 0;
}
static int tier_of(const Check *c, int total) { return c->dc ? max(min((total - c->dc) / 5, c->tiers - 1), 0) : 0; }

// Use the Force is a skill, and Force Sensitive gives it: the feat, or a class that is about the Force.
// Skills have no ranks in the book: who has one adds 5 to half the level. Somebody of the party can have
// powers without it, from a script or another mod. The powers still work, but without the 5. Nobody chose
// the feats of the others, so all of them who have powers have the skill, too.
static int trained(u32 id, const Sheet *sheet, const Talents *t)
{
    if (!(t->more & TM_PARTY)) return 1;
    for (int i = 0; i < 3; i++) if (sheet->classes[i] != 255 && feels(kind_of(class_of(sheet->classes[i])))) return 1;
    if (has_feat(id, row_of(G_FORCE_SENSITIVE)) == 1) return 1;
    // Classes after the third are only in the list of the party.
    Path path;
    path_of(id, sheet, t->name, &path);
    for (int i = 3; i < path.count; i++) if (path.row[i] != 255 && feels(kind_of(class_of(path.row[i])))) return 1;
    return 0;
}
// The feat Force Focus is the Skill Focus of this skill, in three ranks.
// Wisdom counts in place of Charisma when it is better, like for the other rolls of this mod.
static int force_bonus(u32 id, const Sheet *sheet, const Talents *t, int step)
{
    int focus = has_feat(id, 90) == 1 ? 5 : has_feat(id, 89) == 1 ? 3 : has_feat(id, 88) == 1 ? 2 : 0;
    return 5 * trained(id, sheet, t) + sheet->level / 2 + max(sheet->mods[4], sheet->mods[5]) + focus + 2 * has(t, F_STRONG_IN_THE_FORCE) - PENALTY[min(step, 5)];
}
typedef struct { int d20, bonus, total; } Try;
static Try try_force(u32 id, const Sheet *sheet, const Talents *t)
{
    Saga s;
    Try y;
    y.d20 = (int)random(20) + 1, y.bonus = force_bonus(id, sheet, t, read_component(id, 0, &s, sizeof s) == sizeof s ? s.step : 0);
    y.total = check_total = y.d20 + y.bonus;
    return y;
}

// A defense as the character page shows it: 10 and the saving throw, and Defense itself for Reflex.
static int bulk(const Sheet *his) { return his->size == 4 ? 5 : his->size >= 5 ? 10 : 0; }
static int defense_of(int against, const Sheet *his)
{
    int v = against == VS_REFLEX ? his->defense : against == VS_WILL ? 10 + his->saves[2] : against == VS_FORTITUDE ? 10 + his->saves[0] + bulk(his) : 0;
    if (against == VS_STRENGTH) v = (int)random(20) + 1 + his->mods[0] + his->bab + bulk(his);
    // Force Resistance and Force Immunity: 5 for each rank. kjk counts 5 and the level to that.
    if (his->force_resistance) v += max(min(his->force_resistance - his->level - 5, 15), 0);
    return v;
}

// What a power for oneself or for friends gets out of the check.
static void grow(const Check *c, Use *u, int total)
{
    int tier = tier_of(c, total);
    if (c->tiers > 1) u->percent = 50 + 50 * tier;
    if (c->feat == F_VITAL_TRANSFER) u->points = 10 + (2 + tier) * u->level;
    if (c->feat == F_NEGATE_ENERGY) u->soak = min(total / 2, 30);  // the book: attacks up to the result, but only one
}

// Damage that comes again after a round: the moves of the character remember it, one at a time.
enum { STAGE_BURN = 20, ROUND_MS = 3000 };
static void burn(u32 by, u32 target, int act, int points, int again, u32 now)
{
    Talents t;
    if (points <= 0 || read_component(by, 1, &t, sizeof t) != sizeof t) return;
    for (int i = 0; i < 3; i++) if (t.moves[i].at && t.moves[i].stage >= STAGE_BURN) t.moves[i].at = 0;
    if (plan(&t, now + ROUND_MS, target, act, STAGE_BURN + again, min(points, 255))) write_component(by, 1, &t, sizeof t);
}
static void burn_on(Talents *t, u32 by, const Move *v)
{
    Actor foe;
    if (read_actor_summary(v->target, &foe) < 0 || foe.hp <= 0 || !v->left) return;
    start_script(by, v->target, ROW_DO, DO_HURT, v->left, 0);
    if (v->stage > STAGE_BURN && v->left > 1) plan(t, v->at + ROUND_MS, v->target, v->act, STAGE_BURN, v->left / 2);
}

// A power against enemies. One check and one roll of damage, and each target compares its own defense.
// The answer is that of land(): 0 for nobody, 1 when it worked, 2 when it did not.
static int force_on(const Check *c, Use *u, Try y, const Actor *me, int side, u32 target, u32 now, const Combatant *all, int count)
{
    const Act *k = u->act;
    u32 by = u->id;
    int tier = tier_of(c, y.total), dice = 0, met = 0, worked = 0;
    for (int i = 0; i < c->dice + c->grow * tier; i++) dice += (int)random(6) + 1;
    int points = c->dice ? dice + u->level : 0;
    if (c->feat == F_MEMORY_WALK) u->seconds = 2 + 2 * tier;
    if (c->feat == F_SHATTERPOINT) u->seconds += 2 * tier;
    if (k->kind == K_ENEMY && (target == by || target == NO_ID)) return 0;
    for (int i = 0; i < (k->kind == K_ENEMY ? 1 : count); i++) {
        u32 id = k->kind == K_ENEMY ? target : all[i].id;
        Actor foe;
        Sheet his;
        if (k->kind == K_ENEMIES && !within(k, me, side, &all[i])) continue;
        if (read_actor_summary(id, &foe) < 0 || foe.hp <= 0 || read_sheet(id, &his) < 0) continue;
        met = 1;
        int fizzles = y.total < c->dc, needs = c->against ? defense_of(c->against, &his) : c->dc, against = c->against ? c->against : VS_DC;
        // The higher of the two numbers is the one that counts.
        if (c->dc > needs) needs = c->dc, against = VS_DC;
        int lands = y.total >= needs && !(c->flags & F_LIVING && his.race == 5), hurt = lands ? points : !fizzles && c->flags & F_HALF ? points / 2 : 0;
        if (c->feat == F_FORCE_LIGHT && his.good_evil >= 50) hurt /= 2;
        if (lands) {
            u->down = c->down;
            give(u, id, now), worked = 1;
        } else flash(id, by, k->feat, FLASH_SAVED);
        if (hurt > 0) {
            start_script(by, id, ROW_DO, DO_HURT, (float)hurt, 0);
            if (lands && c->flags & (F_BURNS | F_LASTS)) burn(by, id, u->n, hurt / 2, c->flags & F_LASTS && y.total >= needs + 5, now);
        }
        rolled(by, id, k->feat, against, y.d20, y.bonus, needs, lands ? ROLL_HIT : ROLL_MISS, hurt, hurt ? dice : 0);
    }
    if (!met) return 0;
    if (k->move || !worked) say(by, all, count, u->n, worked ? SAY_WORKED : SAY_FAILED, 0);
    return worked ? 1 : 2;
}

// ---------------------------------------------------------------- The powers of the game itself
// override/sge_power.nss does these: it makes the same check, or it starts the game's own script when the
// player wants the powers as they were. A script cannot ask the rules for anything, so they leave ten bits
// on the character: 1 (somebody told it), 2 (the powers as they were), 12 (Force Resistance, in fives) and
// the bonus of the check. They come again after a minute, because another save has other bits.
#ifdef K1
enum { FORCE_BITS = 86 };   // the last of the 96 that a character has here
#else
enum { FORCE_BITS = 150 };  // of 160
#endif
static int vanilla_powers;  // the player's setting
static void keep_force(u32 id, const Sheet *sheet, Talents *t, const Saga *s, int max_fp, u32 now)
{
    int resist = sheet->force_resistance ? max(min(sheet->force_resistance - sheet->level - 5, 15), 0) / 5 : 0;
    if (max_fp <= 0 && !resist && !t->moves[1].kept && !(t->more & TM_PARTY)) return;
    int told = 1 | (!force_checks || vanilla_powers) << 1 | resist << 2 | max(min(force_bonus(id, sheet, t, s->step), 63), 0) << 4;
    u8 low = (u8)told, high = (u8)(4 | told >> 8), minute = (u8)(now >> 16);
    if (t->moves[0].kept == low && t->moves[1].kept == high && t->moves[2].kept == minute) return;
    t->moves[0].kept = low, t->moves[1].kept = high, t->moves[2].kept = minute;
    start_script(id, NO_ID, ROW_DO, DO_FORCE, (float)told, FORCE_BITS);
}
// What that script says about its check when the damage arrives: three numbers that run for a moment on the
// target, as skills. A power without damage sends one point, which the hit does not deal.
static void read_check(const DamageCtx *in, Hit *hit)
{
    const u8 *e = (const u8 *)in + sizeof *in;
    int quiet = in->damage <= 200;  // one point, and what the difficulty of the game makes of it
    u64 newest = 0;
    int found[3] = {0, 0, 0};
    for (int i = 0; i < in->lasting; i++) {
        u64 until;
        i16 amount;
        memcpy(&until, e + 32 * i, 8), memcpy(&amount, e + 32 * i + 22, 2);
        if (amount < 25000 || e[32 * i + 25]) continue;
        int tells = (amount - 25000) >> 9 & 1;
        if ((tells && !quiet) || tells < found[0] >> 9 || (tells == found[0] >> 9 && until < newest)) continue;
        newest = until, found[0] = amount - 25000;
    }
    if (!newest) return;
    for (int i = 0; i < in->lasting; i++) {
        u64 until;
        i16 amount;
        int of = e[32 * i + 25];
        memcpy(&until, e + 32 * i, 8), memcpy(&amount, e + 32 * i + 22, 2);
        if (until == newest && amount >= 25000 && (of == 5 || of == 6)) found[of - 4] = amount;
    }
    if (!found[1] || !found[2]) return;
    hit->d20 = (u8)(found[0] & 31), hit->will = (u8)(found[0] >> 5 & 7), hit->worked = (u8)(found[0] >> 8 & 1), hit->told = (u8)(found[0] >> 9 & 1);
    hit->bonus = (i16)(found[1] - 25200), hit->needs = (i16)(found[2] - 25100);
}
