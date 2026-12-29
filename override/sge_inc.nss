// What the class menu knows about a character.
//
// The places of the classes in the menu: 0 soldier, 1 scout, 2 scoundrel, 3 noble,
// 4 technician, 5 to 7 the three Jedi. 14 to 18 are soldier to technician for somebody who comes back to that class,
// and 19 to 23 the same for the second time. 24 to 29 are that for the three Jedi.
//
// Scripts only see the first two classes of a character, so the menu writes down the rest:
// SGE_A, SGE_B, SGE_C and SGE_D have a bit for each place, SGE_LAST is the place of the newest
// class plus 1, and SGE_AT is the level at which it was chosen. Each has a number at the
// end that says who it belongs to.

object Who() { return GetPartyMemberByIndex(0); }

string Slot(object oWho)
{
    string sTag = GetStringLowerCase(GetTag(oWho));
    if (sTag == "bastila") return "0";
    if (sTag == "cand") return "1";
    if (sTag == "carth") return "2";
    if (sTag == "hk47") return "3";
    if (sTag == "jolee") return "4";
    if (sTag == "juhani") return "5";
    if (sTag == "mission") return "6";
    if (sTag == "t3m4") return "7";
    if (sTag == "zaalbar") return "8";
    return "12";
}

int IsExile(object oWho) { return FALSE; }

int Bit(int n)
{
    int nBit = 1;
    while (n > 0) { nBit = nBit * 2; n = n - 1; }
    return nBit;
}

string Byte(int nPlace)
{
    if (nPlace < 8) return "SGE_A_";
    if (nPlace < 16) return "SGE_B_";
    if (nPlace < 24) return "SGE_C_";
    return "SGE_D_";
}

// The place of a row of classes.2da from the original game, or -1.
int Place(int nRow)
{
    if (nRow >= 0 && nRow <= 2) return nRow;
    if (nRow >= 3 && nRow <= 5) return nRow + 2;
    return -1;
}

// The place of a class of this mod that somebody can start with, or -1.
int NewPlace(int nRow)
{
    if (nRow == ROW_CLASSES_SGE_NOBLE) return 3;
    if (nRow == ROW_CLASSES_SGE_TECH) return 4;
    return -1;
}

int Noted(object oWho, int nPlace) { return (GetGlobalNumber(Byte(nPlace) + Slot(oWho)) & Bit(nPlace % 8)) != 0; }

int Held(object oWho, int nPlace)
{
    // The story of KOTOR can make somebody a Jedi in the third class, which a script does not see.
    // Each of the three has a feat of its own.
    if (nPlace == 5 && GetFeatAcquired(101, oWho)) return TRUE;
    if (nPlace == 6 && GetFeatAcquired(88, oWho)) return TRUE;
    if (nPlace == 7 && GetFeatAcquired(98, oWho)) return TRUE;
    if (Place(GetClassByPosition(1, oWho)) == nPlace) return TRUE;
    if (Place(GetClassByPosition(2, oWho)) == nPlace) return TRUE;
    return (GetGlobalNumber(Byte(nPlace) + Slot(oWho)) & Bit(nPlace % 8)) != 0;
}

int HeldOf(object oWho, int nFrom, int nTo)
{
    int n;
    for (n = nFrom; n <= nTo; n++) if (Held(oWho, n)) return TRUE;
    return FALSE;
}

// The place of the class that the next level belongs to.
int Newest(object oWho)
{
    // A class of the Jedi that this menu did not write down came from the story, and later.
    int n;
    for (n = 5; n <= 7; n++) if (Held(oWho, n) && !Noted(oWho, n)) return n;
    n = GetGlobalNumber("SGE_LAST_" + Slot(oWho));
    if (n > 0) return n - 1;
    n = Place(GetClassByPosition(2, oWho));
    if (n >= 0) return n;
    return Place(GetClassByPosition(1, oWho));
}

// Writes down a class that the character takes now.
void Note(object oWho, int nPlace)
{
    string sWho = Slot(oWho);
    string sByte = Byte(nPlace) + sWho;
    int n;
    for (n = 5; n <= 7; n++) if (Held(oWho, n) && !Noted(oWho, n)) SetGlobalNumber("SGE_A_" + sWho, GetGlobalNumber("SGE_A_" + sWho) | Bit(n));
    SetGlobalNumber(sByte, GetGlobalNumber(sByte) | Bit(nPlace % 8));
    SetGlobalNumber("SGE_LAST_" + sWho, nPlace + 1);
    SetGlobalNumber("SGE_AT_" + sWho, GetHitDice(oWho));
}

// Whether the next level is already in a class that has no level yet.
int Waiting(object oWho)
{
    if (GetGlobalNumber("SGE_AT_" + Slot(oWho)) == GetHitDice(oWho)) return TRUE;
    int nRow = GetClassByPosition(2, oWho);
    return Place(nRow) >= 0 && GetLevelByClass(nRow, oWho) == 0;
}
