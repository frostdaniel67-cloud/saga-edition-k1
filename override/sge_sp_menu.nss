// The spawn menu opens. The rules start this through sge_do when the player presses the key.
#include "sge_sp_inc"
void main()
{
    object oWho = GetPartyMemberByIndex(0);
    SpTell();
    AssignCommand(oWho, ClearAllActions());
    AssignCommand(oWho, ActionStartConversation(oWho, "sge_spawn", TRUE, CONVERSATION_TYPE_CINEMATIC, TRUE));
}
