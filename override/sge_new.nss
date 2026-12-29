// Starting over from level 1. A script of kjk cannot take levels away, but the console can: the
// line "level scout 1" makes a character of level 1 and leaves the experience as it is. So the
// class menu writes down what the story gave to the character, says which line to type, waits
// until the level drops, and puts everything in order.
//
// The console changes the character that the player controls. SGE_RS is the number of that
// character plus 1 while the menu waits, and SGE_RS_AT the level before. SGE_R0 to SGE_R49 are
// the feats and powers of the story. SGE_ST is the number of the character plus 1 while its attributes can be chosen, SGE_ST_MAX
// how many points they may cost, and SGE_S0 to SGE_S5 the attributes that are chosen.
#include "sge_inc"

// The feats and powers that come from the story and not from a level.
int StoryFeat(int n)
{
    if (n == 0) return 94;
    if (n == 1) return 95;
    return -1;
}
int StoryPower(int n)
{
    return -1;
}

// KOTOR II has room for 1000 global numbers, and its restored content already takes 900 of them.
// There is plenty of room for booleans, so each number here is six of those.
int Is(string s)
{
    int n;
    int nIs = 0;
    for (n = 0; n < 6; n++) if (GetGlobalBoolean("SGE_" + s + "_" + IntToString(n))) nIs = nIs + Bit(n);
    return nIs;
}
int Number(object oWho) { return StringToInt(Slot(oWho)) + 1; }
void Put(string s, int nTo)
{
    int n;
    for (n = 0; n < 6; n++) SetGlobalBoolean("SGE_" + s + "_" + IntToString(n), (nTo & Bit(n)) != 0);
}
void Write(string s, int nTo) { SetGlobalNumber("SGE_" + s, nTo); }

// What raising an attribute by 1 costs, as in the screen that makes a character.
int Cost(int nScore)
{
    if (nScore < 14) return 1;
    if (nScore < 16) return 2;
    return 3;
}
int CostOf(int nScore)
{
    int n;
    int nCost = 0;
    for (n = 8; n < nScore; n++) nCost = nCost + Cost(n);
    return nCost;
}
int Left()
{
    int n;
    int nLeft = Is("ST_MAX");
    for (n = 0; n < 6; n++) nLeft = nLeft - CostOf(Is("S" + IntToString(n)));
    return nLeft;
}
void Tell()
{
    int n;
    for (n = 0; n < 6; n++) SetCustomToken(4710 + n, IntToString(Is("S" + IntToString(n))));
    SetCustomToken(4716, IntToString(Left()));
}

void Remember(object oWho)
{
    int n;
    for (n = 0; n < 32; n++) SetGlobalBoolean("SGE_R" + IntToString(n), StoryFeat(n) >= 0 && GetFeatAcquired(StoryFeat(n), oWho));
    for (n = 0; n < 18; n++) SetGlobalBoolean("SGE_R" + IntToString(32 + n), StoryPower(n) >= 0 && GetSpellAcquired(StoryPower(n), oWho));
    Put("RS_AT", GetHitDice(oWho));
    Put("RS", Number(oWho));
}

// Somebody who was a Jedi once can become one again.
void NoteJedi(object oWho) { if (HeldOf(oWho, 5, 13)) SetGlobalBoolean("SGE_JEDI_" + Slot(oWho), TRUE); }

// Whether the level has dropped since the menu wrote something down.
int Dropped(object oWho)
{
    if (Is("RS") == Number(oWho)) return GetHitDice(oWho) < Is("RS_AT");
    return GetGlobalNumber("SGE_AT_" + Slot(oWho)) > GetHitDice(oWho);
}

void PutInOrder(object oWho)
{
    int n;
    string sWho = Slot(oWho);
    if (Is("RS") == Number(oWho))
    {
        for (n = 0; n < 32; n++) if (GetGlobalBoolean("SGE_R" + IntToString(n))) if (!GetFeatAcquired(StoryFeat(n), oWho)) GrantFeat(StoryFeat(n), oWho);
        for (n = 0; n < 18; n++) if (GetGlobalBoolean("SGE_R" + IntToString(32 + n))) if (!GetSpellAcquired(StoryPower(n), oWho)) GrantSpell(StoryPower(n), oWho);
        Put("RS", 0);
    }
    Write("A_" + sWho, 0);
    Write("B_" + sWho, 0);
    Write("C_" + sWho, 0);
    Write("D_" + sWho, 0);
    Write("LAST_" + sWho, 0);
    Write("AT_" + sWho, 0);
    Write("START", 0);
    if (oWho == GetFirstPC()) Write("BEGUN", 1);

    // The first class can be one of this mod, and only these notes know its place.
    n = NewPlace(GetClassByPosition(1, oWho));
    if (n >= 0) { Write("A_" + sWho, Bit(n)); Write("LAST_" + sWho, n + 1); }

    for (n = 0; n < 6; n++) Put("S" + IntToString(n), GetAbilityScore(oWho, n));
    Put("ST_MAX", 0);
    n = 0 - Left();
    if (n < 30) n = 30;
    Put("ST_MAX", n);
    Put("ST", Number(oWho));
    Tell();
}

void OpenMenu(object oWho)
{
    AssignCommand(oWho, ClearAllActions());
    AssignCommand(oWho, ActionStartConversation(oWho, "sge_class", TRUE, CONVERSATION_TYPE_CINEMATIC, TRUE));
}

// After the menu said what to type: looks every second for ten minutes.
void Wait(int n)
{
    object oWho = Who();
    if (!Is("RS") || n <= 0) return;
    if (Dropped(oWho)) { PutInOrder(oWho); DelayCommand(1.0, OpenMenu(oWho)); return; }
    DelayCommand(1.0, Wait(n - 1));
}

// The places: twice the attribute, plus 1 to lower it. 12 sets all to 8, 13 is done, 14 starts to wait.
int CanDo(int n)
{
    if (n == 20) return Is("ST") == Number(Who());
    if (n == 21) return GetHitDice(Who()) > 1;
    if (n == 22) return HeldOf(Who(), 5, 13) || GetGlobalBoolean("SGE_JEDI_" + Slot(Who())) || IsExile(Who());
    int nScore = Is("S" + IntToString(n / 2));
    if (n % 2) return nScore > 8;
    return nScore < 18 && Left() >= Cost(nScore);
}
void Do(int n)
{
    object oWho = Who();
    int k;
    if (n == 14)
    {
        Remember(oWho);
        DelayCommand(1.0, Wait(600));
        return;
    }
    if (n == 13)
    {
        for (k = 0; k < 6; k++)
        {
            int nBy = Is("S" + IntToString(k)) - GetAbilityScore(oWho, k);
            if (nBy != 0) AdjustCreatureAttributes(oWho, k, nBy);
        }
        Put("ST", 0);
        DelayCommand(0.5, ApplyEffectToObject(DURATION_TYPE_INSTANT, EffectHeal(500), oWho));
        return;
    }
    if (n == 12) for (k = 0; k < 6; k++) Put("S" + IntToString(k), 8);
    else if (n % 2) Put("S" + IntToString(n / 2), Is("S" + IntToString(n / 2)) - 1);
    else Put("S" + IntToString(n / 2), Is("S" + IntToString(n / 2)) + 1);
    Tell();
}
