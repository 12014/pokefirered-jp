#ifndef GUARD_CABLE_CLUB_H
#define GUARD_CABLE_CLUB_H

void Task_WaitForLinkPlayerConnection(u8 taskId);
u8 CreateTask_ReestablishCableClubLink(void);
void CB2_ReturnFromCableClubBattle(void);
bool32 GetSeeingLinkPlayerCardMsg(u8 who);

#if DEBUG
void Debug_OpenTestMenu(void);
void Debug_ResetBlockReceivedFlags(void);
void Debug_SetBlockReceivedFlag(u8 playerId);
u8 Debug_GetBlockReceivedFlags(void);
#endif

#endif //GUARD_CABLE_CLUB_H
