// The rules ask for something that only a script can do. They cast this like a power at a
// place: the first number says what, the second how much, and the third for how many seconds.
#include "sge_who"

// The number of a companion in the list NAMES of src/kjk.h, or 0.
int Known(string sTag)
{
    if (OBJECT_SELF == GetFirstPC()) return 21;  // the player's own character
    if (sTag == "Atton") return 1;
    if (sTag == "BaoDur") return 2;
    if (sTag == "Mand") return 3;
    if (sTag == "G0T0") return 4;
    if (sTag == "Handmaiden") return 5;
    if (sTag == "HK47") return 6;
    if (sTag == "Kreia") return 7;
    if (sTag == "Mira") return 8;
    if (sTag == "T3M4") return 9;
    if (sTag == "VisasMarr") return 10;
    if (sTag == "Hanharr") return 11;
    if (sTag == "Disciple") return 12;
    if (sTag == "hn_p_nima") return 13;
    if (sTag == "Bastila") return 14;
    if (sTag == "Cand") return 15;
    if (sTag == "Carth") return 16;
    if (sTag == "Jolee") return 17;
    if (sTag == "Juhani") return 18;
    if (sTag == "Mission") return 19;
    if (sTag == "Zaalbar") return 20;
    return 0;
}

// Tells the rules a name: eight pairs of letters from nFrom on, as numbers that run for a moment.
void Spell(object oWho, string sName, int nFrom, int nBase)
{
    string sLetters = " ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789'-.";
    int n;
    for (n = 0; n < 8; n++)
    {
        int nOne = FindSubString(sLetters, GetSubString(sName, nFrom + 2 * n, 1));
        int nTwo = FindSubString(sLetters, GetSubString(sName, nFrom + 2 * n + 1, 1));
        if (nOne < 0 || nFrom + 2 * n >= GetStringLength(sName)) nOne = 0;
        if (nTwo < 0 || nFrom + 2 * n + 1 >= GetStringLength(sName)) nTwo = 0;
        ApplyEffectToObject(DURATION_TYPE_TEMPORARY, EffectSkillIncrease(n, nBase + 1 + 70 * nOne + nTwo), oWho, 0.1);
    }
    ApplyEffectToObject(DURATION_TYPE_INSTANT, EffectDamage(1, DAMAGE_TYPE_UNIVERSAL), oWho);
}

// Says a number to the rules the way of an ability (sge_act): bits as immunities that do not exist.
void Tell(int nRow, float fTime)
{
    int nBit;
    ApplyEffectToObject(DURATION_TYPE_TEMPORARY, EffectImmunity(45), OBJECT_SELF, fTime);
    for (nBit = 0; nBit < 9; nBit++)
    {
        if (nRow % 2 == 1) ApplyEffectToObject(DURATION_TYPE_TEMPORARY, EffectImmunity(36 + nBit), OBJECT_SELF, fTime);
        nRow = nRow / 2;
    }
}

void main()
{
    vector vAt = GetPositionFromLocation(GetSpellTargetLocation());
    int nWhat = FloatToInt(vAt.x + 0.5);
    int nMuch = FloatToInt(vAt.y + 0.5);
    float fTime = vAt.z;
    object oTarget = GetSpellTargetObject();
    if (nWhat == 1) ApplyEffectToObject(DURATION_TYPE_TEMPORARY, EffectMovementSpeedIncrease(nMuch), OBJECT_SELF, fTime);
    if (nWhat == 2) ApplyEffectToObject(DURATION_TYPE_TEMPORARY, EffectConcealment(nMuch), OBJECT_SELF, fTime);
    if (nWhat == 3)
    {
        effect eSkill = EffectSkillIncrease(SKILL_PERSUADE, nMuch);
        eSkill = EffectLinkEffects(eSkill, EffectSkillIncrease(SKILL_SECURITY, nMuch));
        eSkill = EffectLinkEffects(eSkill, EffectSkillIncrease(SKILL_COMPUTER_USE, nMuch));
        eSkill = EffectLinkEffects(eSkill, EffectSkillIncrease(SKILL_REPAIR, nMuch));
        ApplyEffectToObject(DURATION_TYPE_TEMPORARY, eSkill, OBJECT_SELF, fTime);
    }
    if (nWhat == 4) ApplyEffectToObject(DURATION_TYPE_TEMPORARY, EffectMovementSpeedDecrease(nMuch), OBJECT_SELF, fTime);
    if (nWhat == 5 && GetIsObjectValid(oTarget) && oTarget != OBJECT_SELF)
        ApplyEffectToObject(DURATION_TYPE_INSTANT, EffectDamage(nMuch, DAMAGE_TYPE_UNIVERSAL), oTarget);
    if (nWhat == 7)
    {
        // The bits of a number, as powers that nobody sees: the second number is the first of their rows.
        int nBits = FloatToInt(vAt.z + 0.5);
        int nRow = nMuch;
        while (nBits > 0)
        {
            if (nBits % 2 == 1) GrantSpell(nRow, OBJECT_SELF);
            nBits = nBits / 2;
            nRow++;
        }
    }
    if (nWhat == 8)
    {
        // Every enemy around, as far as the third number says.
        object oEnemy = GetFirstObjectInShape(SHAPE_SPHERE, fTime, GetLocation(OBJECT_SELF), FALSE, OBJECT_TYPE_CREATURE);
        while (GetIsObjectValid(oEnemy))
        {
            if (GetIsEnemy(oEnemy, OBJECT_SELF) && !GetIsDead(oEnemy)) ApplyEffectToObject(DURATION_TYPE_INSTANT, EffectDamage(nMuch, DAMAGE_TYPE_UNIVERSAL), oEnemy);
            oEnemy = GetNextObjectInShape(SHAPE_SPHERE, fTime, GetLocation(OBJECT_SELF), FALSE, OBJECT_TYPE_CREATURE);
        }
    }
    if (nWhat == 9)
    {
        // A move: the character turns to the enemy.
        if (GetIsObjectValid(oTarget) && oTarget != OBJECT_SELF) SetFacingPoint(GetPosition(oTarget));
    }
    if (nWhat == 10)
    {
        // Who is this? The answer goes the way of an ability (sge_act), as a number that no ability has.
        Tell(1 + Known(GetTag(OBJECT_SELF)), 0.5);
    }
    if (nWhat == 13) Tell(Who(OBJECT_SELF), 1.2);  // somebody whom the rules see for the first time
    if (nWhat == 14)
    {
        // The classes of somebody give more vitality. The power that nobody sees says that it has it.
        GrantSpell(FloatToInt(fTime + 0.5), OBJECT_SELF);
        SetMaxHitPoints(OBJECT_SELF, GetMaxHitPoints(OBJECT_SELF) + nMuch);
    }
    if (nWhat == 6) AdjustAlignment(OBJECT_SELF, ALIGNMENT_DARK_SIDE, nMuch);
    if (nWhat == 11)
    {
        // The next level is in another class. The original game gives the party the experience for a
        // level with a new class, and here everybody has to earn it.
        // The screen for the level opens after that, because it asks for the class only when it opens.
        int nXP = GetXP(GetFirstPC());
        if (fTime > 0.5)
        {
            AddMultiClass(nMuch, OBJECT_SELF);
            DelayCommand(0.1, SetXP(GetFirstPC(), nXP));
        }
        DelayCommand(0.1, ShowLevelUpGUI());
    }
    if (nWhat == 12)
    {
        string sName = GetName(oTarget);
        Spell(oTarget, sName, 0, 5000);
        if (GetStringLength(sName) > 16) DelayCommand(0.3, Spell(oTarget, sName, 16, 15000));
    }
}
