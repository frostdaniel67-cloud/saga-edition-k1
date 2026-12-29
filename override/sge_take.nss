// The character takes a class. The first number is its place in the menu, and the second is
// its row in classes.2da. The third is the feat that says that the character has the class.
#include "sge_inc"

void Take(int nPlace, int nRow, int nFeat)
{
    object oWho = Who();
    int nXP = GetXP(GetFirstPC());
    AddMultiClass(nRow, oWho);
    Note(oWho, nPlace);
    if (nFeat > 0) GrantFeat(nFeat, oWho);

    // At the start of a new game the free level stays: one as a Jedi and one in the new class.
    if (GetGlobalNumber("SGE_START")) { SetGlobalNumber("SGE_START", 0); return; }
    // The original game gives the party a free level with a new class. Here it has to wait.
    DelayCommand(0.1, SetXP(GetFirstPC(), nXP));
}
