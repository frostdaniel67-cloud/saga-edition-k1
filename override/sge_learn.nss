// A character learns a talent. The rules checked it already, and they cast this like a power
// at a place: the first number is the row of the talent in feat.2da, the second is the row of
// its ability in spells.2da or 0, and the third is what it gives once: 1000 times a skill plus
// ranks (skill 8 is all of them), 9000 plus hundreds of credits, or 10000 plus Force points.
void main()
{
    vector vAt = GetPositionFromLocation(GetSpellTargetLocation());
    int nFeat = FloatToInt(vAt.x + 0.5);
    int nPower = FloatToInt(vAt.y + 0.5);
    int nMark = nPower / 4096;  // a power that nobody sees: a point for any feat paid
    nPower = nPower % 4096;
    int nOnce = FloatToInt(vAt.z + 0.5);
    int bNew = FALSE;
    if (nFeat > 0 && !GetFeatAcquired(nFeat, OBJECT_SELF))
    {
        GrantFeat(nFeat, OBJECT_SELF);
        bNew = TRUE;
    }
    if (nPower > 0 && !GetSpellAcquired(nPower, OBJECT_SELF))
    {
        GrantSpell(nPower, OBJECT_SELF);
        if (nFeat <= 0) bNew = TRUE;
    }
    if (!bNew) return;
    if (nMark > 0) GrantSpell(nMark, OBJECT_SELF);
    int nSkill = nOnce / 1000;
    int nMuch = nOnce % 1000;
    if (nMuch == 0) return;
    if (nSkill == 10) AddBonusForcePoints(OBJECT_SELF, nMuch);
    else if (nSkill == 9) GiveGoldToCreature(GetFirstPC(), nMuch * 100);
    else if (nSkill < 8) AdjustCreatureSkills(OBJECT_SELF, nSkill, nMuch);
    else for (nSkill = 0; nSkill < 8; nSkill++) AdjustCreatureSkills(OBJECT_SELF, nSkill, nMuch);
}
