// The points of a character, and what they can pay for. Rules and menus share this, so that they
// always agree.
//
// Each class gives points of its own. A talent point only buys talents from the trees of that class,
// and a bonus feat only buys feats from its list. Levels in a class that this mod cannot see (from
// before version 1.0) give points without a name, `general` here. A tree can belong to several
// classes, so a talent does not remember which point paid for it: what counts is whether the points
// can pay for all of the talents together.
#pragma once
#include "feats.h"
#include "classes.h"
typedef struct { u8 slots[MOST_KINDS], general; int n; } Points;

// How many things the class points cannot pay for. By the theorem of Hall that is the worst group of
// classes: the things that only this group can pay for, less the points of the group.
typedef struct { u8 count[1 << MOST_KINDS]; i16 lack[1 << MOST_KINDS]; int used; } Owned;

static int is_talent(int f) { return NEEDS[f].tree < FIRST_GROUP; }
static int is_feat(int f) { return NEEDS[f].tree >= FIRST_GROUP && NEEDS[f].tree < FIRST_LINE; }
static int is_power(int f) { return NEEDS[f].tree >= FIRST_LINE && NEEDS[f].tree < FEATURE_TREE; }
static int is_feature(int f) { return NEEDS[f].tree == FEATURE_TREE; }
static int knows_of(const Info *who, int f) { return f < 0 || (who->has[f >> 5] >> (f & 31) & 1); }
static int level_of(const Info *who, int kind) { for (int i = 0; i < who->kinds; i++) if (who->kind[i] == kind) return who->levels[i]; return 0; }
// Classes for which the Force is the reason for everything.
static int feels(int kind) { return kind == KIND_JEDI || kind == KIND_JEDI_KNIGHT || kind == KIND_JEDI_MASTER || kind == KIND_SITH_APPRENTICE || kind == KIND_SITH_LORD || kind == KIND_IMPERIAL_KNIGHT || kind == KIND_FORCE_ADEPT || kind == KIND_FORCE_DISCIPLE; }
static int sensitive(const Info *who)
{
    for (int i = 0; i < who->kinds; i++) if (feels(who->kind[i])) return 1;
    return knows_of(who, G_FORCE_SENSITIVE);
}
// Whether a class has a tree. Everybody who feels the Force can take the trees of the Force.
static int tree_of(const Info *who, int kind, int tree) { return (TREE_CLASSES[tree] >> kind & 1) || (TREE_FORCE[tree] && sensitive(who)); }
// A feat of the game that came with a class.
static int is_given(const Info *who, int f) { int g = f - FIRST_FEAT; return g >= 0 && f < FIRST_POWER && who->given[g >> 5] >> (g & 31) & 1; }
// Which classes of the character can pay for something: a bit for each of them.
static int mask_of(const Info *who, int f)
{
    int m = 0;
    for (int i = 0; i < who->kinds; i++) if (is_talent(f) ? tree_of(who, who->kind[i], NEEDS[f].tree) : who->kind[i] < BASE_KINDS && NEEDS[f].bonus >> who->kind[i] & 1) m |= 1 << i;
    return m;
}
static void solve(const Points *p, Owned *o)
{
    int all = 1 << p->n;
    for (int g = 0; g < all; g++) o->lack[g] = o->count[g];
    // First the things that a group can pay for, and then its points.
    for (int k = 0; k < p->n; k++) for (int g = 0; g < all; g++) if (g >> k & 1) o->lack[g] = (i16)(o->lack[g] + o->lack[g ^ 1 << k]);
    o->used = 0;
    for (int g = 0; g < all; g++) {
        for (int k = 0; k < p->n; k++) if (g >> k & 1) o->lack[g] = (i16)(o->lack[g] - p->slots[k]);
        o->used = max(o->used, o->lack[g]);
    }
}
static void owned_by(Owned *o, const Points *p, const Info *who, int feats)
{
    memset(o, 0, sizeof *o);
    int masks[FIRST_GROUP], all = (1 << who->kinds) - 1;
    for (int i = 0; i < FIRST_GROUP; i++) masks[i] = -1;
    for (int f = 0; f < ENTRIES; f++) {
        if (!who->has[f >> 5]) { f |= 31; continue; }
        if (!knows_of(who, f)) continue;
        if (feats) { if (is_feat(f) && NEEDS[f].level < 200 && !is_given(who, f)) o->count[mask_of(who, f)]++; continue; }
        if (!is_talent(f)) continue;
        // A talent of a tree that none of the classes has comes from before version 1.0. Any point pays.
        int t = NEEDS[f].tree;
        if (masks[t] < 0) { masks[t] = mask_of(who, f); if (!masks[t]) masks[t] = all; }
        o->count[masks[t]]++;
    }
    solve(p, o);
}
// The points that are left: general ones, and those of a class of the character.
static int general_left(const Points *p, const Owned *o) { return max(p->general - o->used, 0); }
static int class_left(const Points *p, const Owned *o, int k)
{
    int left = p->slots[k];
    for (int g = 1; g < 1 << p->n && left > 0; g++) if (g >> k & 1) left = min(left, o->used - o->lack[g]);
    return max(left, 0);
}
__attribute__((unused)) static int any_left(const Points *p, const Owned *o)
{
    if (general_left(p, o)) return 1;
    for (int k = 0; k < p->n; k++) if (p->slots[k] && class_left(p, o, k)) return 1;
    return 0;
}
__attribute__((unused)) static int can_pay(const Points *p, const Owned *o, int mask, int any)
{
    if (!mask && !any) return 0;
    if (general_left(p, o)) return 1;
    for (int k = 0; k < p->n; k++) if (mask >> k & 1 && class_left(p, o, k)) return 1;
    return 0;
}

// Whether a character can learn something now. A droid has no part in the Force.
static int no_force(const Info *who, int f)
{
    if (!(who->droid & 1)) return 0;
    if (is_talent(f)) return TREE_FORCE[NEEDS[f].tree] || !(TREE_CLASSES[NEEDS[f].tree] & ~1ull);
    return is_power(f) || f == G_FORCE_SENSITIVE;
}
// A Jedi always feels the Force, also before the game gives the feat for it.
static int has_need(const Info *who, int f) { return knows_of(who, f) || (f == G_FORCE_SENSITIVE && sensitive(who)); }
static int may_learn(const Info *who, int f)
{
    const Need *n = &NEEDS[f];
    return !is_feature(f) && !knows_of(who, f) && who->level >= n->level && who->bab >= n->bab && (n->ability > 5 || who->score[n->ability] >= n->score) && has_need(who, n->first) && has_need(who, n->second) && !no_force(who, f);
}
static Points points_of(const Info *who)
{
    Points p;
    memcpy(p.slots, who->slots, MOST_KINDS);
    p.general = who->general, p.n = who->kinds;
    return p;
}
static Points feats_of(const Info *who)
{
    Points p;
    memcpy(p.slots, who->bonus, MOST_KINDS);
    p.general = who->feats, p.n = who->kinds;
    return p;
}
static int powers_left(const Info *who)
{
    int n = who->powers;
    for (int f = FIRST_NEW; f < ENTRIES; f++) if (is_power(f) && knows_of(who, f)) n--;
    return max(n, 0);
}

// ---------------------------------------------------------------- The classes of the next level
enum { TAKE_OK, TAKE_DROID, TAKE_NEEDS, TAKE_FULL };
__attribute__((unused)) static int option_of(int class) { return class < CLASSES ? CLASS_OPTION[class] : 255; }
// Whether a character can take its next level in a class of the menu.
static int may_take(const Info *who, int option)
{
    int kind = OPTION[option].kind;
    if (who->last == option) return TAKE_OK;
    if (who->droid & 1 && feels(kind)) return TAKE_DROID;
    if (kind == KIND_JEDI && !sensitive(who)) return TAKE_NEEDS;
    if (kind >= BASE_KINDS && !level_of(who, kind)) {
        const Wants *w = &WANTS[kind - BASE_KINDS];
        if (who->level < w->level || who->bab < w->bab || (w->droid && !(who->droid & 1))) return TAKE_NEEDS;
        if ((w->side == 1 && who->good_evil <= 60) || (w->side == 2 && who->good_evil >= 40)) return TAKE_NEEDS;
        for (int i = 0; i < 3; i++) if (w->feat[i] >= 0 && !has_need(who, w->feat[i])) return TAKE_NEEDS;
        int n = 0;
        for (int f = 0; f < FEATS && n < w->count; f++) if (is_talent(f) && w->trees >> NEEDS[f].tree & 1 && knows_of(who, f)) n++;
        if (n < w->count) return TAKE_NEEDS;
    }
    return who->full[option >> 5] >> (option & 31) & 1 ? TAKE_FULL : TAKE_OK;
}
