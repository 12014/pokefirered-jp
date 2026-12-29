#ifndef GUARD_DEBUG_H
#define GUARD_DEBUG_H

#if DEBUG
struct TrainerFanClub;
struct ReceivedEnigmaBerry;

struct MysteryGiftServerCmd;

enum {
    MES_TYPE_FRIEND_CARD,
    MES_TYPE_FRIEND_NEWS,
    MES_TYPE_STAMP_1,
    MES_TYPE_STAMP_2,
    MES_TYPE_STAMP_3,
    MES_TYPE_STAMP_4,
    MES_TYPE_STAMP_5,
    MES_TYPE_STAMP_6,
    MES_TYPE_STAMP_7,
    MES_TYPE_STAMP_8,
    MES_TYPE_STAMP_9,
    MES_TYPE_STAMP_10,
    MES_TYPE_BATTLE_CARD,
    MES_TYPE_TRAINER,
    MES_TYPE_STAMP_NEWS,
    MES_TYPE_TRAINER_NEWS,
    MES_TYPE_BATTLE_NEWS,
    MES_TYPE_AURORA_TICKET,
    MES_TYPE_MYSTIC_TICKET,
    MES_TYPE_ALTERING_CAVE,
    MES_TYPE_RECORD_NEWS,
    MES_TYPE_INVALID_DATA,
    MES_TYPE_MAX
};

const struct MysteryGiftServerCmd *Debug_GetMysteryGiftServerScript(u32 type);
const u8 *Debug_GetMysteryGiftServerName(u32 type);
bool32 Debug_IsWonderCardServer(u32 type);
bool32 Debug_HasMysteryGiftServerScript(u32 type);

extern const u8 gDebugText_TooManyObjectEvents[];
extern bool8 gDebugUseNormalTextColor;

void Debug_Assert(const char *file, u32 line, const char *expression);
void Debug_SaveWonderCard(u32 index);
void Debug_SaveWonderNews(u32 index);
bool32 Debug_TrySaveStamp(u32 index);
bool32 Debug_TestMysteryGiftTrainerIds(void);
bool32 Debug_SaveTrainerTower(void);
void Debug_SetEnigmaBerry(const u8 *name, u8 holdEffect, u8 holdEffectParam);
void Debug_CreateEnigmaBerry(struct ReceivedEnigmaBerry *berry, const u8 *name, u8 holdEffect, u8 holdEffectParam);
void Debug_SetEnigmaBerryFlavors(u8 spicy, u8 dry, u8 sweet, u8 bitter, u8 sour, u8 smoothness);
void DebugMenu_Nohara(void);
u8 SendMonToPC(struct Pokemon *mon);
void GiveMonInitialMoveset(struct Pokemon *mon);
void CB2_OpenDebugFlyMap(void);
void DebugMenu_Iwasawa(void);
void DebugMenu_OpenMainMenu(void);
void CB2_DebugCreateMon(void);
void CB2_DebugMonGraphics(void);
void CB2_DebugTrainerGraphics(void);
void DebugMenu_Tamada(void);
void VsSeekerSetStepCounterInBagFull(void);
void VsSeekerSetStepCounterFullyCharged(void);
void SetWarpsToRollCredits(void);
void Script_UpdateTrainerFanClubGameClear(void);
u8 PlayerGainRandomTrainerFan(struct TrainerFanClub *fanClub);
u8 PlayerLoseRandomTrainerFan(struct TrainerFanClub *fanClub);
void DebugMenu_Sogabe(void);
void StartPokedudeBattle(void);
void SetEReaderTrainerChecksum(struct BattleTowerEReaderTrainer *ereaderTrainer);
void Debug_CreateEReaderTrainer(struct BattleTowerEReaderTrainer *trainer, const u8 *name, u32 trainerId);
void DebugMenu_Taya(void);
void CB2_DebugLayout(void);
void Debug_ApplyGameBoyTint(void);
void Debug_TestLevelUp(void);
void Debug_TestHealHP(void);
void Debug_TestForgetMove(void);
void Debug_TestChat(void);
void Debug_TestSlotMachine(void);
void Debug_TestDigitObj(void);
void Debug_ResetJumpRecords(void);
void DebugMenu_RandomTest(void);
void Task_DebugEditParty(u8 taskId);
void DebugMenu_GiveItem(void);
void Task_DebugFillBag(u8 taskId);
void DebugMenu_ItemIcons(void);
void Debug_UseCut(void);
void Debug_UseRockSmash(void);
void Debug_UseStrength(void);
void Debug_UseFlash(void);
void Debug_UseSweetScent(void);
void DebugMenu_FieldMoves(void);
void Debug_GiveBerries(void);
void Debug_GiveTMsAndHMs(void);
void Debug_CreateRoamer(void);
void Debug_GetRoamerMapName(u8 *dest);
void Task_DebugRoamerMenu(u8 taskId);
void Task_DebugFillStorage(u8 taskId);
void Task_DebugClearStorage(u8 taskId);
void DebugMenu_Nakamura(void);
void DebugMenu_QuestLog(void);
void Debug_PreviewQuestLogEvent(u16 eventId, u16 *dest, const void *data);
void Debug_PreviewWildBattle(u16 *dest, const void *data, u8 caught, u8 defeated);
void Debug_PreviewChampionBattle(u8 counter, u16 *dest, const void *data);
void Debug_PlayQuestLog(void);
void DebugMenu_Goto(void);
void DebugMenu_ControlEncounter(void);
#endif

#endif // GUARD_DEBUG_H
