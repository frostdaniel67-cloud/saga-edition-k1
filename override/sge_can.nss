// Whether the class menu offers a class: its place in the menu.
// 100 asks whether a class is waiting for its first level, and 101 whether a new game starts.
#include "sge_inc"

int Can(int n)
{
    object oWho = Who();
    if (n == 100) return Waiting(oWho);
    if (n == 101) return GetGlobalNumber("SGE_START");
    if (Held(oWho, n)) return FALSE;

    // Coming back to a class: it is held, and the newest one is another.
    if (n >= 14)
    {
        int nBefore = n - 5;
        if (n < 19) nBefore = n - 14;
        if (n >= 24) nBefore = n - 19;
        if (n >= 27) nBefore = n - 3;
        return Held(oWho, nBefore) && Newest(oWho) != nBefore;
    }
    if (n < 5) return TRUE;

    // Only a Jedi can take the classes of the Jedi and the Sith.
    if (!HeldOf(oWho, 5, 13) && !GetGlobalBoolean("SGE_JEDI_" + Slot(oWho)) && !IsExile(oWho)) return FALSE;
    return n < 8;
}
