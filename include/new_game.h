#ifndef GUARD_NEW_GAME_H
#define GUARD_NEW_GAME_H

#include "global.h"

extern bool8 gDifferentSaveFile;
#if DEBUG
extern bool8 gIsDebugMode;
extern const s8 gDebugWarpDestinations[11][2];
extern const u8 gText_DebugPlayerName[];
extern const u8 gText_DebugRivalName[];
extern const u8 gText_DebugVenusaurNickname[];

void Debug_SetNextWarpDestination(void);
void Debug_NewGameInit(bool32 setKroteNickname);
#endif

void SetTrainerId(u32 trainerId, u8 *dst);
void CopyTrainerId(u8 *dst, u8 *src);
void NewGameInitData(void);
void ResetMenuAndMonGlobals(void);
void Sav2_ClearSetDefault(void);

#endif // GUARD_NEW_GAME_H
