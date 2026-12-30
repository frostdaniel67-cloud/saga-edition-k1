// The spawn menu: fighters of any level, alone or as a group. The fighters are the files
// sgs_<who>_<level>, and sge_sp_list has their names. Both come from src/saga_spawn.py.
//
// The menu remembers who (W), the level (L) and how many (N), six booleans each, because KOTOR II
// has hardly any room for more global numbers (see sge_new).
#include "sge_sp_list"

int SpBit(int n)
{
    int nBit = 1;
    while (n > 0) { nBit = nBit * 2; n = n - 1; }
    return nBit;
}
int SpGet(string s)
{
    int n;
    int nIs = 0;
    for (n = 0; n < 6; n++) if (GetGlobalBoolean("SGE_SP_" + s + "_" + IntToString(n))) nIs = nIs + SpBit(n);
    return nIs;
}
void SpPut(string s, int nTo)
{
    int n;
    for (n = 0; n < 6; n++) SetGlobalBoolean("SGE_SP_" + s + "_" + IntToString(n), (nTo & SpBit(n)) != 0);
}
int SpLevel(int n)
{
    if (n < 1) return 1;
    if (n > MOST_LEVEL) return MOST_LEVEL;
    return n;
}

// What the menu says. The first time, everything is still 0.
void SpTell()
{
    if (SpGet("L") == 0) SpPut("L", SpLevel(GetHitDice(GetPartyMemberByIndex(0))));
    if (SpGet("N") == 0) SpPut("N", 1);
    SetCustomToken(4720, NameOf(SpGet("W")));
    SetCustomToken(4721, IntToString(SpGet("L")));
    SetCustomToken(4722, IntToString(SpGet("N")));
}

string SpTwo(int n)
{
    if (n < 10) return "0" + IntToString(n);
    return IntToString(n);
}

// A place in front of the player for number i of n: rows of five, two meters apart. In a small room the
// rows come closer, so that nobody appears behind a wall.
location SpPlace(object oMe, int i, int n)
{
    vector vMe = GetPosition(oMe);
    float fFace = GetFacing(oMe);
    int nRow = i / 5;
    int nInRow = n - 5 * nRow;
    if (nInRow > 5) nInRow = 5;
    float fSide = 2.0 * IntToFloat(i % 5) - IntToFloat(nInRow - 1);
    float fAhead = 9.0 + 2.0 * IntToFloat(nRow);
    vector vEye = Vector(vMe.x, vMe.y, vMe.z + 1.2);
    while (fAhead > 2.0)
    {
        vector vAt = Vector(vMe.x + fAhead * cos(fFace) - fSide * sin(fFace), vMe.y + fAhead * sin(fFace) + fSide * cos(fFace), vMe.z);
        if (SpSees(oMe, vEye, Vector(vAt.x, vAt.y, vAt.z + 1.2))) return Location(vAt, fFace + 180.0);
        fAhead = fAhead - 1.5;
        fSide = fSide * 0.8;
    }
    return Location(Vector(vMe.x + 1.5 * cos(fFace), vMe.y + 1.5 * sin(fFace), vMe.z), fFace + 180.0);
}

void SpFight(object oFoe)
{
    if (!GetIsObjectValid(oFoe)) return;
    // Nobody fights during a conversation, and an attack that starts there is forgotten.
    if (GetIsConversationActive()) { DelayCommand(1.0, SpFight(oFoe)); return; }
    ChangeToStandardFaction(oFoe, STANDARD_FACTION_HOSTILE_1);
    AssignCommand(oFoe, DelayCommand(0.5, ActionAttack(GetPartyMemberByIndex(0))));
}

// They stand there for two seconds before they attack, so the rules can give them their classes first.
void SpSpawn(int nWho, int nLevel, int nMany)
{
    object oMe = GetPartyMemberByIndex(0);
    int i;
    for (i = 0; i < nMany; i++)
    {
        object oFoe = CreateObject(OBJECT_TYPE_CREATURE, "sgs_" + SpTwo(MemberOf(nWho, i)) + "_" + SpTwo(nLevel), SpPlace(oMe, i, nMany));
        DelayCommand(2.0, SpFight(oFoe));
    }
}

void SpClear()
{
    int n;
    for (n = 0; n < FIGHTERS; n++)
    {
        int i = 0;
        object oFoe = GetObjectByTag(TagOf(n), i);
        while (GetIsObjectValid(oFoe))
        {
            AssignCommand(oFoe, SetIsDestroyable(TRUE, FALSE, FALSE));
            DestroyObject(oFoe, 0.1);
            i++;
            oFoe = GetObjectByTag(TagOf(n), i);
        }
    }
}

// The lines of the menu: up to 99 who, 100 the player's own level, 101 to 199 a level, 200 to 203 a
// step up or down, 221 to 239 how many, 240 go, 241 send everybody away.
void Press(int n)
{
    if (n < 100) SpPut("W", n);
    else if (n == 100) SpPut("L", SpLevel(GetHitDice(GetPartyMemberByIndex(0))));
    else if (n < 200) SpPut("L", SpLevel(n - 100));
    else if (n == 200) SpPut("L", SpLevel(SpGet("L") + 1));
    else if (n == 201) SpPut("L", SpLevel(SpGet("L") - 1));
    else if (n == 202) SpPut("L", SpLevel(SpGet("L") + 5));
    else if (n == 203) SpPut("L", SpLevel(SpGet("L") - 5));
    else if (n < 240) SpPut("N", n - 220);
    else if (n == 241) SpClear();
    else
    {
        SpTell();
        SpSpawn(SpGet("W"), SpGet("L"), SpGet("N"));
        return;
    }
    SpTell();
}
