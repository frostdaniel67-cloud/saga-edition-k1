// An ability is used. All of them have this script. It only tells the rules (src/rules.c) who
// used what on whom, and the rules do the rest.
//
// On an enemy it is one point of damage, which the rules take away again. On the character
// itself it is a short immunity to things that do not exist: the numbers 36 to 44 stand for the
// bits of the row in spells.2da, and 45 says that there is something to read.
void main()
{
    object oTarget = GetSpellTargetObject();
    if (GetIsObjectValid(oTarget) && oTarget != OBJECT_SELF)
    {
        ApplyEffectToObject(DURATION_TYPE_INSTANT, EffectDamage(1, DAMAGE_TYPE_UNIVERSAL), oTarget);
        return;
    }
    int nRow = GetSpellId();
    int nBit;
    ApplyEffectToObject(DURATION_TYPE_TEMPORARY, EffectImmunity(45), OBJECT_SELF, 0.5);
    for (nBit = 0; nBit < 9; nBit++)
    {
        if (nRow % 2 == 1) ApplyEffectToObject(DURATION_TYPE_TEMPORARY, EffectImmunity(36 + nBit), OBJECT_SELF, 0.5);
        nRow = nRow / 2;
    }
}
