// The original Force powers as in Saga Edition: one Use the Force check, d20 + bonus, against a defense
// of each target. This file is the same in both games; sge_fgame has what differs.
//
// The rules (src/force.h) leave the bonus of the check and the Force Resistance of everybody in ten
// bits of the character. Then the check here is the one that the character page shows.
//
// Meeting the defense: what the power says. 5 above it a quarter more, and 10 above it half more:
// more damage, or more time when the power deals none. Below it half the damage, or less, or nothing.
// Powers for oneself and for friends compare with 15 in the same way, and below 15 they do half.
//
// Lines start with FP because kjk's own script for the powers is in the same script.
int FP_REFLEX = 3;      // VS_* in src/kjk.h
int FP_FORT = 2;
int FP_WILL = 1;

int FP_POWER;           // its row in spells.2da
int FP_D20;             // the check of this power
int FP_BONUS;
int FP_NEEDS;           // what the last target needed
int FP_SAYS;            // and how it went, for the report of the last fight
int FP_AMOUNT;          // the damage of this power, before the check
int FP_SUM;             // what it took from everybody

int FpBetter(int a, int b) { if (a > b) return a; return b; }
int FpLess(int a, int b) { if (a < b) return a; return b; }

// A number that the rules left on somebody (keep_force in src/force.h).
int FpBits(object oWho, int nFrom, int nCount)
{
    int n = 0;
    int nBit = 1;
    int i;
    for (i = 0; i < nCount; i++)
    {
        if (GetLocalBoolean(oWho, FP_TOLD + nFrom + i)) n += nBit;
        nBit = nBit * 2;
    }
    return n;
}

int FpBonus()
{
    if (FpBits(OBJECT_SELF, 0, 1)) return FpBits(OBJECT_SELF, 4, 6) + FpFormBonus();
    // Somebody whom the rules have not seen yet.
    int nFocus = 0;
    if (GetHasFeat(90)) nFocus = 5; else if (GetHasFeat(89)) nFocus = 3; else if (GetHasFeat(88)) nFocus = 2;
    return GetHitDice(OBJECT_SELF) / 2 + 5 + nFocus + FpFormBonus()
        + FpBetter(GetAbilityModifier(ABILITY_WISDOM), GetAbilityModifier(ABILITY_CHARISMA));
}

int FpDefense(object oWho, int nAgainst)
{
    int n = 0;
    if (nAgainst == FP_REFLEX) n = GetAC(oWho);
    if (nAgainst == FP_WILL) n = 10 + GetWillSavingThrow(oWho);
    if (nAgainst == FP_FORT)
    {
        n = 10 + GetFortitudeSavingThrow(oWho);
        if (GetCreatureSize(oWho) == CREATURE_SIZE_LARGE) n += 5;
        if (GetCreatureSize(oWho) == CREATURE_SIZE_HUGE) n += 10;
    }
    return n + 5 * FpBits(oWho, 2, 2) + FpFormNeeds(oWho);
}

int FpPercent(int nOver)
{
    if (nOver < 0) return 0;
    if (nOver < 5) return 100;
    if (nOver < 10) return 125;
    return 150;
}

// Something that the power did nothing to: the target shows it, and so does the character.
void FpResisted(object oWho, int nText)
{
    DisplayFeedBackText(oWho, nText);
    ApplyEffectToObject(DURATION_TYPE_INSTANT, EffectForceResisted(OBJECT_SELF), oWho);
}

int FpCompare(object oWho, int nAgainst, int nD20)
{
    int nOver = nD20 + FP_BONUS - FP_NEEDS;
    FP_SAYS = 25000 + nD20 + 32 * nAgainst;
    if (nOver >= 0) FP_SAYS += 256; else FpResisted(oWho, 2);
    return FpPercent(nOver);
}

// The check against one target: 0 below the defense, or 100, 125 or 150. -1 when it is immune to eWhat.
int FpTry(object oWho, int nAgainst, effect eWhat)
{
    SignalEvent(oWho, EventSpellCastAt(OBJECT_SELF, FP_POWER, TRUE));
    if (GetIsLinkImmune(oWho, eWhat)) { FpResisted(oWho, 1); return -1; }
    FP_NEEDS = FpDefense(oWho, nAgainst);
    return FpCompare(oWho, nAgainst, FP_D20);
}

// kjk throws the target of a push by itself: it rolls Force Resistance and a Reflex saving throw, and a
// script gets the same result. So the die shows a number that agrees with what everybody sees.
int FpTryThrow(object oWho, effect eWhat)
{
    SignalEvent(oWho, EventSpellCastAt(OBJECT_SELF, FP_POWER, TRUE));
    if (GetIsLinkImmune(oWho, eWhat)) { FpResisted(oWho, 1); return -1; }
    FP_NEEDS = FpDefense(oWho, FP_REFLEX);
    int bThrown = !ResistForce(OBJECT_SELF, oWho);
    if (bThrown) bThrown = ReflexSave(oWho, GetSpellSaveDC() + FpFormBonus() - FpFormNeeds(oWho)) == 0;
    int nFrom = FP_NEEDS - FP_BONUS;  // the lowest number on the die that is enough
    if (nFrom > 20) nFrom = 20;
    if (nFrom < 2) nFrom = 2;
    int nD20;
    if (bThrown) nD20 = nFrom + Random(21 - nFrom); else nD20 = 1 + Random(nFrom - 1);
    // A target that no number reaches, or that every number reaches.
    if (bThrown && nD20 + FP_BONUS < FP_NEEDS) FP_NEEDS = nD20 + FP_BONUS;
    if (!bThrown && nD20 + FP_BONUS >= FP_NEEDS) FP_NEEDS = nD20 + FP_BONUS + 1;
    return FpCompare(oWho, FP_REFLEX, nD20);
}

// Damage, and the check behind it for the report of the last fight: numbers that run for a moment on the
// target, which the rules read when the damage arrives. Without damage they only tell the check.
void FpHurt(object oWho, int nDamage, int nType, int nSays, int nBonus, int nNeeds, float fTime)
{
    if (!GetIsObjectValid(oWho) || GetIsDead(oWho)) return;
    if (nDamage <= 0) nSays += 512;
    ApplyEffectToObject(DURATION_TYPE_TEMPORARY, EffectSkillIncrease(0, nSays), oWho, fTime);
    ApplyEffectToObject(DURATION_TYPE_TEMPORARY, EffectSkillIncrease(5, 25200 + nBonus), oWho, fTime);
    ApplyEffectToObject(DURATION_TYPE_TEMPORARY, EffectSkillIncrease(6, 25100 + nNeeds), oWho, fTime);
    if (nDamage > 0) ApplyEffectToObject(DURATION_TYPE_INSTANT, EffectDamage(nDamage, nType), oWho);
    else ApplyEffectToObject(DURATION_TYPE_INSTANT, EffectDamage(1, DAMAGE_TYPE_UNIVERSAL), oWho);
}
void FpHurtNow(object oWho, int nDamage, int nType) { FpHurt(oWho, nDamage, nType, FP_SAYS, FP_BONUS, FP_NEEDS, 2.3); }
void FpHurtIn(float fWait, object oWho, int nDamage, int nType)
{
    int nSays = FP_SAYS;
    int nBonus = FP_BONUS;
    int nNeeds = FP_NEEDS;
    DelayCommand(fWait, FpHurt(oWho, nDamage, nType, nSays, nBonus, nNeeds, 0.3));
}
void FpTell(object oWho) { FpHurt(oWho, 0, 0, FP_SAYS, FP_BONUS, FP_NEEDS, 0.1); }

// The same damage again every two seconds, while the target lives and nobody talks.
void FpAgain(object oWho, int nDamage, int nTimes, int nSays, int nBonus, int nNeeds)
{
    if (!GetIsObjectValid(oWho) || GetIsDead(oWho) || GetIsConversationActive()) return;
    FpHurt(oWho, nDamage, DAMAGE_TYPE_BLUDGEONING, nSays, nBonus, nNeeds, 0.3);
    if (nTimes > 1) DelayCommand(2.0, FpAgain(oWho, nDamage, nTimes - 1, nSays, nBonus, nNeeds));
}
void FpStartAgain(object oWho, int nDamage, int nTimes)
{
    int nSays = FP_SAYS;
    int nBonus = FP_BONUS;
    int nNeeds = FP_NEEDS;
    FpTell(oWho);
    DelayCommand(1.0, FpAgain(oWho, nDamage, nTimes, nSays, nBonus, nNeeds));
}

// The damage of the power after the check: half of it when the target resists.
int FpDamage(object oWho, int nPercent)
{
    if (nPercent > 0) return FP_AMOUNT * nPercent / 100;
    if (FpEvades(oWho)) return 0;
    return FP_AMOUNT / 2;
}
float FpTime(int nSeconds, int nPercent) { return FpFormTime(IntToFloat(nSeconds * nPercent) / 100.0); }
void FpFor(object oWho, effect eWhat, float fTime) { ApplyEffectToObject(DURATION_TYPE_TEMPORARY, eWhat, oWho, fTime); }
void FpShow(object oWho, int nVisual) { ApplyEffectToObject(DURATION_TYPE_INSTANT, EffectVisualEffect(nVisual), oWho); }
void FpStunIn(float fWait, object oWho, int nSeconds, int nIcon)
{
    if (GetRacialType(oWho) == RACIAL_TYPE_DROID) return;
    DelayCommand(fWait, FpFor(oWho, SetEffectIcon(EffectStunned(), nIcon), FpFormTime(IntToFloat(nSeconds))));
}

// Powers of one family take each other's place: ten times the family, and the rank in it.
int FpRank(int n)
{
    if (n == 45) return 11; if (n == 7) return 12; if (n == 38) return 13;
    if (n == 22) return 21; if (n == 33) return 22; if (n == 36) return 23;
    if (n == 42) return 31; if (n == 40) return 32; if (n == 133) return 33;
    if (n == 46) return 41; if (n == 29) return 42; if (n == 44) return 43;
    if (n >= 135 && n <= 137) return n - 84;
    if (n >= 138 && n <= 140) return n - 77;
    if (n >= 141 && n <= 143) return n - 70;
    if (n >= 144 && n <= 149) return n - 63;
    if (n >= 150 && n <= 152) return n - 59;
    if (n >= 159 && n <= 161) return n - 58;
    if (n >= 164 && n <= 166) return n - 53;
    if (n >= 167 && n <= 172) return n - 46;
    if (n == 181) return 131; if (n == 200) return 132;
    if (n == 182) return 141; if (n == 184) return 142;
    if (n == 176) return 151; if (n == 270) return 161;
    return 0;
}
// FALSE when the target already has a stronger power of the family. Otherwise the weaker ones end.
int FpReplaces(object oWho, int nPower)
{
    int nRank = FpRank(nPower);
    if (nRank == 0) return TRUE;
    effect e = GetFirstEffect(oWho);
    while (GetIsEffectValid(e))
    {
        int n = FpRank(GetEffectSpellId(e));
        if (n / 10 == nRank / 10 && n > nRank) return FALSE;
        e = GetNextEffect(oWho);
    }
    e = GetFirstEffect(oWho);
    while (GetIsEffectValid(e))
    {
        if (FpRank(GetEffectSpellId(e)) / 10 == nRank / 10) RemoveEffect(oWho, e);
        e = GetNextEffect(oWho);
    }
    return TRUE;
}
void FpCures(object oWho, int nType)
{
    effect e = GetFirstEffect(oWho);
    while (GetIsEffectValid(e))
    {
        if (GetEffectType(e) == nType) RemoveEffect(oWho, e);
        e = GetNextEffect(oWho);
    }
}
// Whether kjk's push, wave and whirlwind move it.
int FpMoves(object oWho)
{
    return GetCreatureSize(oWho) != CREATURE_SIZE_LARGE && GetCreatureSize(oWho) != CREATURE_SIZE_HUGE
        && !FpStands(oWho) && GetCreatureMovmentType(oWho) != MOVEMENT_SPEED_IMMOBILE;
}

// The end of the powers that run on somebody.
void FpEnd(object oWho, int bAll)
{
    effect e = GetFirstEffect(oWho);
    while (GetIsEffectValid(e))
    {
        int n = GetEffectSpellId(e);
        int bEnds = n == 18 || n == 24 || n == 22 || n == 33 || n == 8 || n == 34 || n == 41 || n == 42 || n == 135 || n == 136;
        if (bAll && (n == 17 || n == 36 || n == 37 || n == 40 || n == 20 || n == 133 || n == 137 || n == 180)) bEnds = TRUE;
        if (bEnds) RemoveEffect(oWho, e);
        e = GetNextEffect(oWho);
    }
}

// Slowed instead of held: what is left of Stun and Stasis when the target resists.
void FpSlowed(object oWho, int nSeconds, int nIcon)
{
    effect e = EffectLinkEffects(EffectMovementSpeedDecrease(50), EffectACDecrease(4));
    FpFor(oWho, SetEffectIcon(e, nIcon), FpTime(nSeconds, 100));
}
void FpHold(object oWho, effect eHold, int nPower, int nSeconds, int nIcon)
{
    int n = FpTry(oWho, FP_FORT, eHold);
    if (n < 0) return;
    if (n > 0 && FpReplaces(oWho, nPower)) FpFor(oWho, SetEffectIcon(eHold, nIcon), FpTime(nSeconds, n));
    if (n == 0) FpSlowed(oWho, nSeconds, nIcon);
    FpTell(oWho);
}
void FpFright(object oWho, int nSeconds, int nVisual, int nIcon)
{
    int n = FpTry(oWho, FP_WILL, EffectHorrified());
    if (n < 0) return;
    if (n > 0) FpFor(oWho, SetEffectIcon(EffectLinkEffects(EffectHorrified(), EffectVisualEffect(nVisual)), nIcon), FpTime(nSeconds, n));
    FpTell(oWho);
}
void FpChoke(object oWho, int nIcon)
{
    if (GetRacialType(oWho) == RACIAL_TYPE_DROID) return;
    int nPower = FP_POWER;
    int n = FpTry(oWho, FP_FORT, EffectChoke());
    if (n < 0) return;
    FpShow(oWho, 1004);
    if (n > 0)
    {
        FpFor(oWho, SetEffectIcon(EffectChoke(), nIcon), 6.0);
        if (nPower == 32) FP_AMOUNT = FpFormDamage(GetMaxHitPoints(oWho) / 6);
        if (nPower == 9)
        {
            effect e = EffectLinkEffects(EffectAbilityDecrease(ABILITY_CONSTITUTION, 4), EffectAbilityDecrease(ABILITY_STRENGTH, 4));
            e = EffectLinkEffects(e, EffectAbilityDecrease(ABILITY_DEXTERITY, 4));
            FpFor(oWho, SetEffectIcon(e, 3), FpTime(24, 100));
        }
        FpStartAgain(oWho, FP_AMOUNT * n / 100, 3);
    }
    else if (nPower == 32) FpHurtNow(oWho, FP_AMOUNT, DAMAGE_TYPE_BLUDGEONING);
    else FpTell(oWho);
}
void FpSicken(object oWho, int nPoison, int nPower, int nSeconds, int nIcon)
{
    effect e = EffectLinkEffects(EffectPoison(nPoison), EffectMovementSpeedDecrease(50));
    if (GetIsPoisoned(oWho) || GetRacialType(oWho) == RACIAL_TYPE_DROID) { FpResisted(oWho, 1); return; }
    int n = FpTry(oWho, FP_FORT, e);
    if (n < 0) return;
    if (n > 0 && FpReplaces(oWho, nPower))
    {
        e = SetEffectIcon(e, nIcon);
        if (nSeconds > 0) FpFor(oWho, e, FpTime(nSeconds, n)); else ApplyEffectToObject(DURATION_TYPE_PERMANENT, e, oWho);
    }
    FpTell(oWho);
}
// Droid powers: the beam comes from the character, or from the first droid.
void FpDroid(object oWho, object oFrom, int nBeam, int nVisual, int nLight, int nIcon)
{
    effect eStun = EffectLinkEffects(EffectDroidStun(), EffectVisualEffect(nVisual));
    int nNode = BODY_NODE_HAND;
    if (oFrom != OBJECT_SELF) nNode = BODY_NODE_CHEST;
    FpFor(oWho, EffectLinkEffects(EffectBeam(nBeam, oFrom, nNode), EffectVisualEffect(nLight)), 1.0);
    int n = FpTry(oWho, FP_REFLEX, eStun);
    if (n < 0) return;
    if (n > 0) FpFor(oWho, SetEffectIcon(eStun, nIcon), FpTime(12, 100));
    FpHurtNow(oWho, FpDamage(oWho, n), DAMAGE_TYPE_ELECTRICAL);
}

// What an attack does to one target.
void FpOn(int nPower, object oWho, object oFirst)
{
    int n;
    effect e;
    if (nPower == 46) FpHold(oWho, EffectStunned(), 46, 9, 29);
    if (nPower == 29) FpHold(oWho, EffectLinkEffects(EffectParalyze(), EffectVisualEffect(2008)), 29, 12, 15);
    if (nPower == 44) FpHold(oWho, EffectLinkEffects(EffectParalyze(), EffectVisualEffect(2008)), 44, 12, 27);
    if (nPower == 16) FpFright(oWho, 6, 1041, 6);
    if (nPower == 30) FpFright(oWho, 12, 1042, 16);
    if (nPower == 31) FpFright(oWho, FP_INSANITY, 1043, 17);
    if (nPower == 50) FpChoke(oWho, 31);
    if (nPower == 9) FpChoke(oWho, 3);
    if (nPower == 32) FpChoke(oWho, 18);
    if (nPower == 7) FpSicken(oWho, POISON_ABILITY_SCORE_AVERAGE, 7, FP_BLACKOUT, 1);
    if (nPower == 38) FpSicken(oWho, POISON_ABILITY_SCORE_VIRULENT, 38, FP_PLAGUE, 23);
    if (nPower == 47) FpDroid(oWho, OBJECT_SELF, FP_BEAM_STUN_DROID, 1007, 1028, 30);
    if (nPower == 12) { if (oWho == oFirst) FpDroid(oWho, OBJECT_SELF, 2027, 1008, 1021, 4); else FpDroid(oWho, oFirst, 2028, 1008, 1021, 4); }
    if (nPower == 13) { if (oWho == oFirst) FpDroid(oWho, OBJECT_SELF, 2027, 1008, 1021, 5); else FpDroid(oWho, oFirst, 2028, 1008, 1021, 5); }
    if (nPower == 45)
    {
        e = EffectLinkEffects(EffectMovementSpeedDecrease(50), EffectACDecrease(2));
        e = EffectLinkEffects(e, EffectLinkEffects(EffectAttackDecrease(2), EffectSavingThrowDecrease(SAVING_THROW_REFLEX, 2)));
        n = FpTry(oWho, FP_WILL, e);
        if (n < 0) return;
        if (n > 0 && FpReplaces(oWho, 45))
        {
            FpFor(oWho, SetEffectIcon(e, 28), FpTime(30, n));
            FpFor(oWho, EffectVisualEffect(1003), 1.0);
        }
        FpTell(oWho);
    }
    if (nPower == 48 || nPower == 19)
    {
        e = EffectVisualEffect(1012);
        n = FpTry(oWho, FP_WILL, e);
        if (n < 0) return;
        if (n > 0) { FpEnd(oWho, nPower == 19); ApplyEffectToObject(DURATION_TYPE_INSTANT, e, oWho); }
        FpTell(oWho);
    }
    if (nPower == 43 || nPower == 35 || nPower == 25)
    {
        int nBeam = 2038;
        int nNode = BODY_NODE_HAND;
        int nLight = 1021;
        if (nPower == 43) { nBeam = FP_BEAM_SHOCK; nLight = 1028; }
        if (nPower == 25) { nBeam = FP_BEAM_STORM; nNode = BODY_NODE_HEAD; }
        n = FpTry(oWho, FP_REFLEX, EffectDamage(FP_AMOUNT, DAMAGE_TYPE_ELECTRICAL));
        if (n < 0) return;
        FpFor(oWho, EffectBeam(nBeam, OBJECT_SELF, nNode), 1.0);
        FpShow(oWho, nLight);
        n = FpDamage(oWho, n);
        FpHurtNow(oWho, n, DAMAGE_TYPE_ELECTRICAL);
        if (nPower == 25 && n > 0) ApplyEffectToObject(DURATION_TYPE_INSTANT, EffectDamageForcePoints(n), oWho);
    }
    if (nPower == 15 || nPower == 11)
    {
        if (GetRacialType(oWho) == RACIAL_TYPE_DROID) { FpResisted(oWho, 1); return; }
        n = FpTry(oWho, FP_FORT, EffectDamage(FP_AMOUNT, DAMAGE_TYPE_DARK_SIDE));
        if (n < 0) return;
        if (nPower == 15) { FpFor(oWho, EffectBeam(2029, OBJECT_SELF, BODY_NODE_HAND), 1.0); DelayCommand(0.3, FpShow(oWho, 1009)); }
        else { FpFor(oWho, EffectBeam(2026, OBJECT_SELF, BODY_NODE_HEAD), 1.0); FpShow(oWho, 1006); }
        n = FpDamage(oWho, n);
        FP_SUM += n;
        FpHurtNow(oWho, n, DAMAGE_TYPE_DARK_SIDE);
    }
    if (nPower == 23 || nPower == 26)
    {
        e = EffectForcePushed();
        if (!FpMoves(oWho)) n = FpTry(oWho, FP_REFLEX, EffectDamage(FP_AMOUNT, DAMAGE_TYPE_BLUDGEONING));
        else n = FpTryThrow(oWho, e);
        if (n < 0) return;
        FpShow(oWho, 1014);
        if (n > 0)
        {
            FpHurtIn(0.4, oWho, FpDamage(oWho, n), DAMAGE_TYPE_BLUDGEONING);
            if (FpMoves(oWho))
            {
                if (nPower == 23) { FpFor(oWho, e, 0.1); FpStunIn(2.55, oWho, 2, 11); }
                else { FpFor(oWho, e, 0.2); FpStunIn(2.55, oWho, 6, 13); }
            }
        }
        else FpHurtNow(oWho, FpDamage(oWho, 0), DAMAGE_TYPE_BLUDGEONING);
    }
    if (nPower == 27)
    {
        if (oWho != oFirst)
        {
            // The others are only thrown back.
            if (!FpMoves(oWho)) return;
            e = EffectForcePushTargeted(GetLocation(oFirst));
            n = FpTryThrow(oWho, e);
            if (n > 0) FpFor(oWho, e, 0.2);
            if (n >= 0) FpTell(oWho);
            return;
        }
        if (!FpMoves(oWho)) { FpResisted(oWho, 1); return; }
        n = FpTryThrow(oWho, EffectWhirlWind());
        if (n < 0) return;
        if (n > 0)
        {
            e = EffectLinkEffects(EffectWhirlWind(), EffectLinkEffects(EffectVisualEffect(1018), EffectVisualEffect(2007)));
            FpFor(oWho, SetEffectIcon(e, 14), IntToFloat(FP_WHIRLWIND));
            FpStartAgain(oWho, FP_AMOUNT * n / 100, FP_WHIRLWIND / 2);
        }
        else FpTell(oWho);
    }
}

// Everybody around a place, or the others in front of the character.
void FpAll(int nPower, object oAt, int nShape, float fSize)
{
    int bDroids = nPower == 12 || nPower == 13;
    int bLiving = nPower == 44 || nPower == 30 || nPower == 31 || nPower == 11;
    int nKinds = OBJECT_TYPE_CREATURE;
    if (bDroids) nKinds = OBJECT_TYPE_CREATURE | OBJECT_TYPE_TRIGGER;
    location lAt = GetLocation(oAt);
    object oWho = GetFirstObjectInShape(nShape, fSize, lAt, FALSE, nKinds);
    while (GetIsObjectValid(oWho))
    {
        if (GetObjectType(oWho) == OBJECT_TYPE_TRIGGER) { if (GetIsEnemy(oWho) && FpIsMine(oWho, nPower - 10)) FpBlow(oWho); }
        else if (GetIsEnemy(oWho) && !GetIsDead(oWho) && !((bDroids || nPower == 27) && oWho == oAt))
        {
            int bDroid = GetRacialType(oWho) == RACIAL_TYPE_DROID;
            if (!(bDroids && !bDroid) && !(bLiving && bDroid)) FpOn(nPower, oWho, oAt);
        }
        oWho = GetNextObjectInShape(nShape, fSize, lAt, FALSE, nKinds);
    }
}

// ---------------------------------------------------------------- Powers for oneself and for friends
int FpSelf() { return FpBetter(FpPercent(FP_D20 + FP_BONUS - 15), 50); }

// The members of the party one after the other, or somebody else and its friends nearby.
object FpFriend(int n)
{
    if (IsObjectPartyMember(OBJECT_SELF)) return GetPartyMemberByIndex(n);
    if (n == 0) return OBJECT_SELF;
    return GetNearestCreature(CREATURE_TYPE_REPUTATION, REPUTATION_TYPE_FRIEND, OBJECT_SELF, n);
}
void FpSoothe(int nPoints, int nVisual, int nCures)
{
    int n;
    nPoints = FpBetter(nPoints * FpSelf() / 100, 1);
    for (n = 0; n < 3; n++)
    {
        object oWho = FpFriend(n);
        if (GetIsObjectValid(oWho) && GetRacialType(oWho) != RACIAL_TYPE_DROID && GetDistanceBetween(OBJECT_SELF, oWho) < 15.0)
        {
            SignalEvent(oWho, EventSpellCastAt(OBJECT_SELF, FP_POWER, FALSE));
            if (nCures > 0) FpCures(oWho, EFFECT_TYPE_POISON);
            if (nCures > 1) FpCures(oWho, EFFECT_TYPE_STUNNED);
            FpShow(oWho, nVisual);
            ApplyEffectToObject(DURATION_TYPE_INSTANT, EffectHeal(nPoints), oWho);
        }
    }
}
effect FpAbilities(int n)
{
    effect e = EffectLinkEffects(EffectAbilityIncrease(ABILITY_STRENGTH, n), EffectAbilityIncrease(ABILITY_DEXTERITY, n));
    e = EffectLinkEffects(e, EffectLinkEffects(EffectAbilityIncrease(ABILITY_CONSTITUTION, n), EffectAbilityIncrease(ABILITY_INTELLIGENCE, n)));
    return EffectLinkEffects(e, EffectLinkEffects(EffectAbilityIncrease(ABILITY_WISDOM, n), EffectAbilityIncrease(ABILITY_CHARISMA, n)));
}
void FpValor(int nPower, int nMuch, int nIcon, int nVisual)
{
    effect e = EffectLinkEffects(FpAbilities(nMuch), EffectSavingThrowIncrease(SAVING_THROW_ALL, nMuch));
    if (nMuch > 2) e = EffectLinkEffects(e, EffectImmunity(IMMUNITY_TYPE_POISON));
    e = SetEffectIcon(e, nIcon);
    float fTime = FpTime(20, FpSelf());
    int bParty = IsObjectPartyMember(OBJECT_SELF);
    int n;
    for (n = 0; n < 3; n++)
    {
        object oWho = OBJECT_SELF;
        if (bParty) oWho = GetPartyMemberByIndex(n);
        if (GetIsObjectValid(oWho) && GetDistanceBetween(OBJECT_SELF, oWho) <= 30.0 && FpReplaces(oWho, nPower))
        {
            SignalEvent(oWho, EventSpellCastAt(OBJECT_SELF, FP_POWER, FALSE));
            FpFor(oWho, e, fTime);
            FpShow(oWho, nVisual);
        }
        if (!bParty) return;
    }
}

// A shield against some kinds of damage, for the character, those who share its bond, or the party.
void FpShield(object oWho, int nPower, effect eShield, float fTime, int nVisual, int nVisual2, float fShows)
{
    if (!GetIsObjectValid(oWho) || !FpReplaces(oWho, nPower)) return;
    SignalEvent(oWho, EventSpellCastAt(OBJECT_SELF, FP_POWER, FALSE));
    FpFor(oWho, eShield, fTime);
    FpFor(oWho, EffectVisualEffect(nVisual), fShows);
    if (nVisual2 > 0) FpFor(oWho, EffectVisualEffect(nVisual2), fShows);
}
void FpShields(int nPower, effect eShield, int nSeconds, int bParty, int nVisual, int nVisual2, float fShows)
{
    float fTime = FpTime(nSeconds, FpSelf());
    int n;
    FpShield(OBJECT_SELF, nPower, eShield, fTime, nVisual, nVisual2, fShows);
    if (!IsObjectPartyMember(OBJECT_SELF) || (!bParty && !FpShares(OBJECT_SELF))) return;
    for (n = 0; n < 3; n++)
    {
        object oWho = GetPartyMemberByIndex(n);
        if (GetIsObjectValid(oWho) && oWho != OBJECT_SELF && (bParty || FpShares(oWho))) FpShield(oWho, nPower, eShield, fTime, nVisual, nVisual2, fShows);
    }
}
effect FpAgainstEnergy(int nMuch, int bBlasters)
{
    effect e = EffectLinkEffects(EffectDamageResistance(DAMAGE_TYPE_COLD, nMuch), EffectDamageResistance(DAMAGE_TYPE_FIRE, nMuch));
    e = EffectLinkEffects(e, EffectLinkEffects(EffectDamageResistance(DAMAGE_TYPE_SONIC, nMuch), EffectDamageResistance(DAMAGE_TYPE_ELECTRICAL, nMuch)));
    if (bBlasters) e = EffectLinkEffects(e, EffectDamageResistance(DAMAGE_TYPE_BLASTER, nMuch));
    return e;
}

// ---------------------------------------------------------------- The powers that both games have
int FpDice(int nMost) { return FpLess(GetHitDice(OBJECT_SELF), nMost); }
void FpStart(int nPower)
{
    FP_POWER = nPower;
    FP_D20 = d20();
    FP_BONUS = FpBonus();
    FP_AMOUNT = 0;
    FP_SUM = 0;
}
int FpCast(int nPower, object oWho)
{
    int nLevel = GetHitDice(OBJECT_SELF);
    int nPoints = nLevel + GetAbilityModifier(ABILITY_WISDOM) + GetAbilityModifier(ABILITY_CHARISMA);
    FpStart(nPower);
    // For oneself and for friends.
    if (nPower == 10) { FpSoothe(FP_CURE + nPoints, 1005, 0); return TRUE; }
    if (nPower == 28) { FpSoothe(FP_HEAL + nPoints, 1019, 1); return TRUE; }
    if (nPower == 22) { FpValor(22, 2, 10, 1031); return TRUE; }
    if (nPower == 33) { FpValor(33, 3, 19, 1033); return TRUE; }
    if (nPower == 36) { FpValor(36, 5, 21, 1034); return TRUE; }
    // Against enemies: first the damage, one roll for all of them.
    if (nPower == 43 || nPower == 35 || nPower == 25) FP_AMOUNT = d6(FpDice(FP_DICE));
    if (nPower == 13) FP_AMOUNT = d6(nLevel);
    if (nPower == 15 || nPower == 11) FP_AMOUNT = d4(FpDice(10));
    if (nPower == 23 || nPower == 32 || nPower == 47 || nPower == 12) FP_AMOUNT = nLevel;
    if (nPower == 26) FP_AMOUNT = nLevel + nLevel / 2;
    if (nPower == 27) FP_AMOUNT = nLevel / 3;
    if (nPower == 50 || nPower == 9) FP_AMOUNT = nLevel * 2 / 3;
    if (FP_AMOUNT > 0) FP_AMOUNT = FpFormDamage(FP_AMOUNT);
    if (nPower == 26)
    {
        ApplyEffectAtLocation(DURATION_TYPE_INSTANT, EffectVisualEffect(3001), GetLocation(OBJECT_SELF));
        FpAll(26, OBJECT_SELF, SHAPE_SPHERE, 15.0);
        return TRUE;
    }
    if (nPower == 11)
    {
        FpAll(11, OBJECT_SELF, SHAPE_SPHERE, 12.0);
        if (FP_SUM > 0) ApplyEffectToObject(DURATION_TYPE_INSTANT, EffectHeal(FP_SUM), OBJECT_SELF);
        return TRUE;
    }
    if (!GetIsObjectValid(oWho)) return FALSE;
    if (nPower == 44) { FpAll(44, oWho, SHAPE_SPHERE, 10.0); return TRUE; }
    if (nPower == 30) { FpAll(30, oWho, SHAPE_SPHERE, 5.0); return TRUE; }
    if (nPower == 31) { FpAll(31, oWho, SHAPE_SPHERE, 10.0); return TRUE; }
    if (nPower == 25) { FpAll(25, oWho, SHAPE_SPHERE, 12.0); return TRUE; }
    if (nPower == 35) { FpAll(35, oWho, SHAPE_SPELLCYLINDER, 17.0); return TRUE; }
    if (nPower == 47 || nPower == 12 || nPower == 13)
    {
        int nRank = 1;
        if (nPower != 47) nRank = nPower - 10;
        if (GetObjectType(oWho) == OBJECT_TYPE_TRIGGER) { if (!FpIsMine(oWho, nRank)) return TRUE; }
        else FpOn(nPower, oWho, oWho);
        if (nPower == 12) FpAll(12, oWho, SHAPE_SPHERE, 5.0);
        if (nPower == 13) FpAll(13, oWho, SHAPE_SPHERE, 6.0);
        if (GetObjectType(oWho) == OBJECT_TYPE_TRIGGER) FpBlow(oWho);
        return TRUE;
    }
    if (nPower == 27) { FpOn(27, oWho, oWho); FpAll(27, oWho, SHAPE_SPHERE, 5.0); return TRUE; }
    if (nPower == 15)
    {
        FpOn(15, oWho, oWho);
        if (FP_SUM > 0) ApplyEffectToObject(DURATION_TYPE_INSTANT, EffectHeal(FP_SUM), OBJECT_SELF);
        return TRUE;
    }
    if (nPower == 46 || nPower == 29 || nPower == 16 || nPower == 45 || nPower == 43 || nPower == 23 || nPower == 50 || nPower == 9
        || nPower == 32 || nPower == 7 || nPower == 38 || nPower == 48 || nPower == 19) { FpOn(nPower, oWho, oWho); return TRUE; }
    return FALSE;
}

// The player's settings: whether the powers are as they were. Somebody whom the rules have not seen yet
// does what the player's character does.
int FpAsBefore()
{
    object oWho = OBJECT_SELF;
    if (!GetLocalBoolean(oWho, FP_TOLD)) oWho = GetFirstPC();
    return !GetLocalBoolean(oWho, FP_TOLD) || GetLocalBoolean(oWho, FP_TOLD + 1);
}
