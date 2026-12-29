// The class menu opens. The rules cast it like a power, when the player presses the key and
// once at the start of a new game. Then the first number of the place is 1.
#include "sge_new"

void main()
{
    object oWho = GetPartyMemberByIndex(0);
    vector vAt = GetPositionFromLocation(GetSpellTargetLocation());
    if (vAt.x > 0.5)
    {
        if (GetGlobalNumber("SGE_BEGUN")) return;
        SetGlobalNumber("SGE_BEGUN", 1);
        SetGlobalNumber("SGE_START", 1);
    }
    else SetGlobalNumber("SGE_START", 0);
    NoteJedi(oWho);
    if (Dropped(oWho)) PutInOrder(oWho);
    if (CanDo(20)) Tell();
    OpenMenu(oWho);
}
