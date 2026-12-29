#include "global.h"
#include "gflib.h"
#include "battle.h"
#include "battle_records.h"
#include "cable_club.h"
#include "event_data.h"
#include "event_scripts.h"
#include "field_message_box.h"
#include "field_weather.h"
#include "link.h"
#include "load_save.h"
#include "m4a.h"
#include "menu.h"
#include "mystery_gift.h"
#include "new_menu_helpers.h"
#include "overworld.h"
#include "pokemon.h"
#include "quest_log.h"
#include "script.h"
#include "script_pokemon_util.h"
#include "start_menu.h"
#include "strings.h"
#include "task.h"
#include "trade.h"
#include "trainer_card.h"
#include "union_room.h"
#include "constants/songs.h"
#include "constants/cable_club.h"
#include "constants/field_weather.h"
#include "constants/maps.h"

u32 UnusedVarNeededToMatch[1];
#if DEBUG
u16 gDebugLinkTimerFlags;
u32 gDebugLinkTimerCalls;
static EWRAM_DATA u8 sDebugBlockReceivedFlags = 0;
#endif
static EWRAM_DATA u8 sLinkTypeString[24] ALIGNED(4) = {};

static void Task_LinkupStart(u8 taskId);
static void Task_LinkupAwaitConnection(u8 taskId);
static void Task_LinkupConfirmWhenReady(u8 taskId);
static void Task_LinkupAwaitConfirmation(u8 taskId);
static void Task_LinkupTryConfirmation(u8 taskId);
static void Task_LinkupConfirm(u8 taskId);
static void Task_LinkupExchangeDataWithLeader(u8 taskId);
static void Task_LinkupCheckStatusAfterConfirm(u8 taskId);
static void Task_LinkupAwaitTrainerCardData(u8 taskId);
static void Task_StopLinkup(u8 taskId);
static void Task_LinkupFailed(u8 taskId);
static void Task_LinkupConnectionError(u8 taskId);
static bool8 TryLinkTimeout(u8 taskId);
static void Task_ReestablishLink(u8 taskId);
static void Task_ReestablishLinkAwaitConnection(u8 taskId);
static void Task_ReestablishLinkLeader(u8 taskId);
static void Task_ReestablishLinkAwaitConfirmation(u8 taskId);

#define tState      data[0]

// BuildLinkTypeString reads the mode bits of REG_SIOCNT.
struct SioControl
{
    u32 clockSelect : 2;
    u32 serialIn : 1;
    u32 serialOut : 1;
    u32 mode : 2;
    u32 : 26;
};

#define tMinPlayers data[1]
#define tMaxPlayers data[2]
#define tNumPlayers data[3]
#define tTimer      data[4]
#define tWindowId   data[5]

static const struct WindowTemplate sWindowTemplate_LinkPlayerCount = {
    .bg = 0,
    .tilemapLeft = 16,
    .tilemapTop = 11,
    .width = 11,
    .height = 2,
    .paletteNum = 15,
    .baseBlock = 0x125
};

static const u8 sTrainerCardColorNames[][5] = {
    _("ブロンズ"),
    _("カッパー"),
    _("シルバー"),
    _("ゴールド")
};

// Unused
static const u8 sLinkTypeCodes[][3] = {
    _(" A"),
    _(" B"),
    _("SL"),
    _("ST"),
    _("RK"),
    _("LK"),
    _("UK"),
    _("DK"),
    _("RT"),
    _("LT"),
    _("ND")
};

#if DEBUG
static void Task_DebugWaitForLinkupEnd(u8 taskId)
{
    if (!gTasks[gTasks[taskId].data[0]].isActive)
    {
        if (gTasks[taskId].data[1] == 5)
            DestroyTask(taskId);
        gTasks[taskId].data[1]++;
    }
}
#endif

static void CreateLinkupTask(u8 minPlayers, u8 maxPlayers)
{
    u8 taskId;
    if (FindTaskIdByFunc(Task_LinkupStart) == TASK_NONE)
    {
        taskId = CreateTask(Task_LinkupStart, 80);
        gTasks[taskId].tMinPlayers = minPlayers;
        gTasks[taskId].tMaxPlayers = maxPlayers;
#if DEBUG
        gTasks[CreateTask(Task_DebugWaitForLinkupEnd, 80)].data[0] = taskId;
#endif
    }
}

static void PrintNumPlayersInLink(u16 windowId, s32 numPlayers)
{
    ConvertIntToDecimalStringN(gStringVar1, numPlayers, STR_CONV_MODE_LEFT_ALIGN, 1);
    SetStdWindowBorderStyle(windowId, FALSE);
    StringExpandPlaceholders(gStringVar4, gText_NumPlayerLink);
    AddTextPrinterParameterized(windowId, FONT_NORMAL, gStringVar4, 0, 0, TEXT_SKIP_DRAW, NULL);
    CopyWindowToVram(windowId, COPYWIN_FULL);
}

static void ClearLinkPlayerCountWindow(u16 windowId)
{
    ClearStdWindowAndFrame(windowId, FALSE);
    CopyWindowToVram(windowId, COPYWIN_FULL);
}

static void UpdateLinkPlayerCountDisplay(u8 taskId, u8 numPlayers)
{
    s16 *data = gTasks[taskId].data;
    if (numPlayers != tNumPlayers)
    {
        if (numPlayers < 2)
            ClearLinkPlayerCountWindow(tWindowId);
        else
            PrintNumPlayersInLink(tWindowId, numPlayers);
        tNumPlayers = numPlayers;
    }
}

static u16 ExchangeDataAndGetLinkupStatus(u8 minPlayers, u8 maxPlayers)
{
    switch (GetLinkPlayerDataExchangeStatusTimed(minPlayers, maxPlayers))
    {
    case EXCHANGE_COMPLETE:
        return LINKUP_SUCCESS;
    case EXCHANGE_DIFF_SELECTIONS:
        return LINKUP_DIFF_SELECTIONS;
    case EXCHANGE_PLAYER_NOT_READY:
        return LINKUP_PLAYER_NOT_READY;
    case EXCHANGE_PARTNER_NOT_READY:
        return LINKUP_PARTNER_NOT_READY;
    case EXCHANGE_WRONG_NUM_PLAYERS:
        ConvertIntToDecimalStringN(gStringVar1, GetLinkPlayerCount_2(), STR_CONV_MODE_LEFT_ALIGN, 1);
        return LINKUP_WRONG_NUM_PLAYERS;
    default:
        return LINKUP_ONGOING;
    }
}

static bool32 CheckLinkErrored(u8 taskId)
{
    if (HasLinkErrorOccurred() == TRUE)
    {
        gTasks[taskId].func = Task_LinkupConnectionError;
        return TRUE;
    }
    return FALSE;
}

static bool32 CheckLinkCanceledBeforeConnection(u8 taskId)
{
    if (JOY_NEW(B_BUTTON) && !IsLinkConnectionEstablished())
    {
        gLinkType = 0;
        gTasks[taskId].func = Task_LinkupFailed;
        return TRUE;
    }
    return FALSE;
}

static bool32 CheckLinkCanceled(u8 taskId)
{
    if (IsLinkConnectionEstablished())
        SetSuppressLinkErrorMessage(TRUE);

    if (JOY_NEW(B_BUTTON))
    {
        gLinkType = 0;
        gTasks[taskId].func = Task_LinkupFailed;
        return TRUE;
    }
    return FALSE;
}

static bool32 CheckSioErrored(u8 taskId)
{
    if (GetSioMultiSI() == TRUE)
    {
        gTasks[taskId].func = Task_LinkupConnectionError;
        return TRUE;
    }
    return FALSE;
}

// Unused
static void Task_DelayedBlockRequest(u8 taskId)
{
    gTasks[taskId].data[0]++;
    if (gTasks[taskId].data[0] == 10)
    {
        SendBlockRequest(BLOCK_REQ_SIZE_100);
        DestroyTask(taskId);
    }
}

static void Task_LinkupStart(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    if (data[0] == 0)
    {
        OpenLinkTimed();
        ResetLinkPlayerCount();
        ResetLinkPlayers();
        tWindowId = AddWindow(&sWindowTemplate_LinkPlayerCount);
    }
    else if (data[0] > 9)
    {
        gTasks[taskId].func = Task_LinkupAwaitConnection;
    }
    data[0]++;
}

static void Task_LinkupAwaitConnection(u8 taskId)
{
    u8 playerCount = GetLinkPlayerCount_2();
    if (CheckLinkCanceledBeforeConnection(taskId) == TRUE
     || CheckLinkCanceled(taskId) == TRUE
     || playerCount < 2)
        return;

    SetSuppressLinkErrorMessage(TRUE);
    gTasks[taskId].data[3] = 0;
    if (IsLinkMaster() == TRUE)
    {
        PlaySE(SE_PIN);
        ShowFieldAutoScrollMessage(CableClub_Text_WhenAllPlayersReadyAConfirmBCancel);
        gTasks[taskId].func = Task_LinkupConfirmWhenReady;
    }
    else
    {
        PlaySE(SE_BOO);
        ShowFieldAutoScrollMessage(CableClub_Text_AwaitingLinkupBCancel);
        gTasks[taskId].func = Task_LinkupExchangeDataWithLeader;
    }
}

static void Task_LinkupConfirmWhenReady(u8 taskId)
{
    if (CheckLinkCanceledBeforeConnection(taskId) == TRUE
     || CheckSioErrored(taskId) == TRUE
     || CheckLinkErrored(taskId) == TRUE)
        return;

    if (GetFieldMessageBoxType() == FIELD_MESSAGE_BOX_HIDDEN)
    {
        gTasks[taskId].tNumPlayers = 0;
        gTasks[taskId].func = Task_LinkupAwaitConfirmation;
    }
}

static void Task_LinkupAwaitConfirmation(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    s32 linkPlayerCount = GetLinkPlayerCount_2();

    if (CheckLinkCanceledBeforeConnection(taskId) == TRUE
     || CheckSioErrored(taskId) == TRUE
     || CheckLinkErrored(taskId) == TRUE)
        return;

    UpdateLinkPlayerCountDisplay(taskId, linkPlayerCount);
    if (JOY_NEW(A_BUTTON) && linkPlayerCount >= tMinPlayers)
    {
        SaveLinkPlayers(linkPlayerCount);
        ClearLinkPlayerCountWindow(tWindowId);
        ConvertIntToDecimalStringN(gStringVar1, linkPlayerCount, STR_CONV_MODE_LEFT_ALIGN, 1);
        ShowFieldAutoScrollMessage(CableClub_Text_StartLinkWithXPlayersAConfirmBCancel);
        gTasks[taskId].func = Task_LinkupTryConfirmation;
    }

}

static void Task_LinkupTryConfirmation(u8 taskId)
{
    if (CheckLinkCanceledBeforeConnection(taskId) == TRUE
     || CheckSioErrored(taskId) == TRUE
     || CheckLinkErrored(taskId) == TRUE)
        return;

    if (GetFieldMessageBoxType() == FIELD_MESSAGE_BOX_HIDDEN)
    {
        if (GetSavedPlayerCount() != GetLinkPlayerCount_2())
        {
            ShowFieldAutoScrollMessage(CableClub_Text_WhenAllPlayersReadyAConfirmBCancel);
            gTasks[taskId].func = Task_LinkupConfirmWhenReady;
        }
        else if (JOY_HELD(B_BUTTON))
        {
            ShowFieldAutoScrollMessage(CableClub_Text_WhenAllPlayersReadyAConfirmBCancel);
            gTasks[taskId].func = Task_LinkupConfirmWhenReady;
        }
        else if (JOY_HELD(A_BUTTON))
        {
            PlaySE(SE_SELECT);
            CheckShouldAdvanceLinkState();
            gTasks[taskId].func = Task_LinkupConfirm;
        }
    }
}

static void Task_LinkupConfirm(u8 taskId)
{
    u8 minPlayers = gTasks[taskId].tMinPlayers;
    u8 maxPlayers = gTasks[taskId].tMaxPlayers;

    if (CheckLinkErrored(taskId) == TRUE
     || TryLinkTimeout(taskId) == TRUE)
        return;

    if (GetLinkPlayerCount_2() != GetSavedPlayerCount())
    {
        gTasks[taskId].func = Task_LinkupConnectionError;
    }
    else
    {
        u16 *result = &gSpecialVar_Result;
        *result = ExchangeDataAndGetLinkupStatus(minPlayers, maxPlayers);
        if (*result)
            gTasks[taskId].func = Task_LinkupCheckStatusAfterConfirm;
    }
}

static void Task_LinkupExchangeDataWithLeader(u8 taskId)
{
    u8 minPlayers = gTasks[taskId].tMinPlayers;
    u8 maxPlayers = gTasks[taskId].tMaxPlayers;
    u16 *result;

    if (CheckLinkCanceledBeforeConnection(taskId) == TRUE
     || CheckLinkErrored(taskId) == TRUE)
        return;

    result = &gSpecialVar_Result;
    *result = ExchangeDataAndGetLinkupStatus(minPlayers, maxPlayers);
    if (*result == LINKUP_ONGOING)
        return;
    if (*result == LINKUP_DIFF_SELECTIONS
     || *result == LINKUP_WRONG_NUM_PLAYERS)
    {
        SetCloseLinkCallback();
        HideFieldMessageBox();
        gTasks[taskId].func = Task_StopLinkup;
    }
    else if (*result == LINKUP_PLAYER_NOT_READY
          || *result == LINKUP_PARTNER_NOT_READY)
    {
        CloseLink();
        HideFieldMessageBox();
        gTasks[taskId].func = Task_StopLinkup;
    }
    else
    {
        gFieldLinkPlayerCount = GetLinkPlayerCount_2();
        gLocalLinkPlayerId = GetMultiplayerId();
        SaveLinkPlayers(gFieldLinkPlayerCount);
        TrainerCard_GenerateCardForLinkPlayer((void *)gBlockSendBuffer);
        gTasks[taskId].func = Task_LinkupAwaitTrainerCardData;
    }
}

static void Task_LinkupCheckStatusAfterConfirm(u8 taskId)
{
    if (CheckLinkErrored(taskId) == TRUE)
        return;

    if (gSpecialVar_Result == LINKUP_DIFF_SELECTIONS
     || gSpecialVar_Result == LINKUP_WRONG_NUM_PLAYERS)
    {
        SetCloseLinkCallback();
        HideFieldMessageBox();
        gTasks[taskId].func = Task_StopLinkup;
    }
    else if (gSpecialVar_Result == LINKUP_PLAYER_NOT_READY
          || gSpecialVar_Result == LINKUP_PARTNER_NOT_READY)
    {
        CloseLink();
        HideFieldMessageBox();
        gTasks[taskId].func = Task_StopLinkup;
    }
    else
    {
        gFieldLinkPlayerCount = GetLinkPlayerCount_2();
        gLocalLinkPlayerId = GetMultiplayerId();
        SaveLinkPlayers(gFieldLinkPlayerCount);
        TrainerCard_GenerateCardForLinkPlayer((void *)gBlockSendBuffer);
        gTasks[taskId].func = Task_LinkupAwaitTrainerCardData;
        SendBlockRequest(BLOCK_REQ_SIZE_100);
    }
}

static void Task_LinkupAwaitTrainerCardData(u8 taskId)
{
    u8 i;
    u16 version;
    u8 * dest;

    if (CheckLinkErrored(taskId) == TRUE)
        return;

    if (GetBlockReceivedStatus() != GetSavedLinkPlayerCountAsBitFlags())
        return;

    for (i = 0; i < GetLinkPlayerCount(); i++)
    {
        version = gLinkPlayers[i].version & 0xFF;
        if (version != VERSION_FIRE_RED && version != VERSION_LEAF_GREEN)
        {
            const struct TrainerCardRSE * src = (const struct TrainerCardRSE *)gBlockRecvBuffer[i];
            gTrainerCards[i].rse = *src;
            gTrainerCards[i].version = gLinkPlayers[i].version;
        }
        else
        {
            const struct TrainerCard * src = (const struct TrainerCard *)gBlockRecvBuffer[i];
            gTrainerCards[i] = *src;
        }
    }
    SetSuppressLinkErrorMessage(FALSE);
    ResetBlockReceivedFlags();
    HideFieldMessageBox();
    if (gSpecialVar_Result == LINKUP_SUCCESS)
    {
        // Dumb trick required to match
        if (gLinkType == LINKTYPE_BERRY_BLENDER_SETUP)
            *UnusedVarNeededToMatch += 0;
        ClearLinkPlayerCountWindow(gTasks[taskId].tWindowId);
        ScriptContext_Enable();
        DestroyTask(taskId);
    }
    else
    {
        SetCloseLinkCallback();
        gTasks[taskId].func = Task_StopLinkup;
    }
}

static void Task_StopLinkup(u8 taskId)
{
    if (!gReceivedRemoteLinkPlayers)
    {
        ClearLinkPlayerCountWindow(gTasks[taskId].tWindowId);
        ScriptContext_Enable();
        RemoveWindow(gTasks[taskId].tWindowId);
        DestroyTask(taskId);
    }
}

static void Task_LinkupFailed(u8 taskId)
{
    gSpecialVar_Result = LINKUP_FAILED;
    ClearLinkPlayerCountWindow(gTasks[taskId].tWindowId);
    HideFieldMessageBox();
    ScriptContext_Enable();
    DestroyTask(taskId);
}

static void Task_LinkupConnectionError(u8 taskId)
{
    gSpecialVar_Result = LINKUP_CONNECTION_ERROR;
    ClearLinkPlayerCountWindow(gTasks[taskId].tWindowId);
    HideFieldMessageBox();
    ScriptContext_Enable();
    DestroyTask(taskId);
}

static bool8 TryLinkTimeout(u8 taskId)
{
    if (++gTasks[taskId].tTimer > 600)
    {
        gTasks[taskId].func = Task_LinkupConnectionError;
        return TRUE;
    }
    return FALSE;
}

void TryBattleLinkup(void)
{
    u8 minPlayers = 2;
    u8 maxPlayers = 2;

    switch (gSpecialVar_0x8004)
    {
    case USING_SINGLE_BATTLE:
        minPlayers = 2;
        maxPlayers = 2;
        gLinkType = LINKTYPE_SINGLE_BATTLE;
        break;
    case USING_DOUBLE_BATTLE:
        minPlayers = 2;
        maxPlayers = 2;
        gLinkType = LINKTYPE_DOUBLE_BATTLE;
        break;
    case USING_MULTI_BATTLE:
        minPlayers = 4;
        maxPlayers = 4;
        gLinkType = LINKTYPE_MULTI_BATTLE;
        break;
    }
    CreateLinkupTask(minPlayers, maxPlayers);
}

#undef tMinPlayers
#undef tMaxPlayers
#undef tNumPlayers
#undef tTimer
#undef tWindowId

void TryTradeLinkup(void)
{
    gLinkType = LINKTYPE_TRADE_SETUP;
    gBattleTypeFlags = 0;
    CreateLinkupTask(2, 2);
}

void TryRecordMixLinkup(void)
{
    gSpecialVar_Result = LINKUP_ONGOING;
    gLinkType = LINKTYPE_RECORD_MIX_BEFORE;
    gBattleTypeFlags = 0;
    CreateLinkupTask(2, 4);
}

void TryContestLinkup(void)
{
    gLinkType = LINKTYPE_CONTEST_GMODE;
    gBattleTypeFlags = 0;
    CreateLinkupTask(4, 4);
}

u8 CreateTask_ReestablishCableClubLink(void)
{
    if (FuncIsActiveTask(Task_ReestablishLink))
        return TASK_NONE;

    switch (gSpecialVar_0x8004)
    {
    case USING_SINGLE_BATTLE:
        gLinkType = LINKTYPE_SINGLE_BATTLE;
        break;
    case USING_DOUBLE_BATTLE:
        gLinkType = LINKTYPE_DOUBLE_BATTLE;
        break;
    case USING_MULTI_BATTLE:
        gLinkType = LINKTYPE_MULTI_BATTLE;
        break;
    case USING_TRADE_CENTER:
        gLinkType = LINKTYPE_TRADE;
        break;
    case USING_RECORD_CORNER:
        gLinkType = LINKTYPE_RECORD_MIX_AFTER;
        break;
    }
    return CreateTask(Task_ReestablishLink, 80);
}

static void Task_ReestablishLink(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    if (data[0] == 0)
    {
        OpenLink();
        ResetLinkPlayers();
        CreateTask(Task_WaitForLinkPlayerConnection, 80);
    }
    else if (data[0] > 9)
    {
        gTasks[taskId].func = Task_ReestablishLinkAwaitConnection;
    }
    data[0]++;
}

static void Task_ReestablishLinkAwaitConnection(u8 taskId)
{
    if (GetLinkPlayerCount_2() >= 2)
    {
        if (IsLinkMaster() == TRUE)
            gTasks[taskId].func = Task_ReestablishLinkLeader;
        else
            gTasks[taskId].func = Task_ReestablishLinkAwaitConfirmation;
    }
}

static void Task_ReestablishLinkLeader(u8 taskId)
{
    if (GetSavedPlayerCount() == GetLinkPlayerCount_2())
    {
        CheckShouldAdvanceLinkState();
        gTasks[taskId].func = Task_ReestablishLinkAwaitConfirmation;
    }
}

static void Task_ReestablishLinkAwaitConfirmation(u8 taskId)
{
    if (gReceivedRemoteLinkPlayers == TRUE && IsLinkPlayerDataExchangeComplete() == TRUE)
    {
        CheckLinkPlayersMatchSaved();
        StartSendingKeysToLink();
        DestroyTask(taskId);
    }
}

// Unused
void CableClub_AskSaveTheGame(void)
{
    Field_AskSaveTheGame();
}

#define tTimer data[1]

static void Task_StartWiredCableClubBattle(u8 taskId)
{
    struct Task *task = &gTasks[taskId];

    switch (task->tState)
    {
    case 0:
        FadeScreen(FADE_TO_BLACK, 0);
        gLinkType = LINKTYPE_BATTLE;
        ClearLinkCallback_2();
        task->tState++;
        break;
    case 1:
        if (!gPaletteFade.active)
            task->tState++;
        break;
    case 2:
        if (++task->tTimer > 20)
            task->tState++;
        break;
    case 3:
        SetCloseLinkCallback();
        task->tState++;
        break;
    case 4:
        if (!gReceivedRemoteLinkPlayers)
            task->tState++;
        break;
    case 5:
        if (gLinkPlayers[0].trainerId & 1)
            PlayMapChosenOrBattleBGM(MUS_RS_VS_GYM_LEADER);
        else
            PlayMapChosenOrBattleBGM(MUS_RS_VS_TRAINER);
        switch (gSpecialVar_0x8004)
        {
        case USING_SINGLE_BATTLE:
            gBattleTypeFlags = BATTLE_TYPE_TRAINER | BATTLE_TYPE_LINK;
            break;
        case USING_DOUBLE_BATTLE:
            gBattleTypeFlags = BATTLE_TYPE_TRAINER | BATTLE_TYPE_LINK | BATTLE_TYPE_DOUBLE;
            break;
        case USING_MULTI_BATTLE:
            ReducePlayerPartyToThree();
            gBattleTypeFlags = BATTLE_TYPE_TRAINER | BATTLE_TYPE_LINK | BATTLE_TYPE_DOUBLE | BATTLE_TYPE_MULTI;
            break;
        }
        CleanupOverworldWindowsAndTilemaps();
        gTrainerBattleOpponent_A = TRAINER_LINK_OPPONENT;
        SetMainCallback2(CB2_InitBattle);
        gMain.savedCallback = CB2_ReturnFromCableClubBattle;
        DestroyTask(taskId);
        break;
    }
}

static void Task_StartWirelessCableClubBattle(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    int i;

    switch (tState)
    {
    case 0:
        FadeScreen(FADE_TO_BLACK, 0);
        gLinkType = LINKTYPE_BATTLE;
        ClearLinkCallback_2();
        tState = 1;
        break;
    case 1:
        if (!gPaletteFade.active)
            tState = 2;
        break;
    case 2:
        SendBlock(0, &gLocalLinkPlayer, sizeof(gLocalLinkPlayer));
        tState = 3;
        break;
    case 3:
        if (GetBlockReceivedStatus() == GetLinkPlayerCountAsBitFlags())
        {
            for (i = 0; i < GetLinkPlayerCount(); i++)
            {
                gLinkPlayers[i] = *(struct LinkPlayer *)gBlockRecvBuffer[i];
                ResetBlockReceivedFlag(i);
            }
            tState = 4;
        }
        break;
    case 4:
        if (++tTimer > 20)
            tState = 5;
        break;
    case 5:
#if REVISION >= 0xA
        if (!IsLinkTaskFinished()) break;
#endif
        SetLinkStandbyCallback();
        tState = 6;
        break;
    case 6:
        if (IsLinkTaskFinished())
            tState = 7;
        break;
    case 7:
        if (gLinkPlayers[0].trainerId & 1)
            PlayMapChosenOrBattleBGM(MUS_RS_VS_GYM_LEADER);
        else
            PlayMapChosenOrBattleBGM(MUS_RS_VS_TRAINER);
        gLinkPlayers[0].linkType = LINKTYPE_BATTLE;
        switch (gSpecialVar_0x8004)
        {
        case USING_SINGLE_BATTLE:
            gBattleTypeFlags = BATTLE_TYPE_TRAINER | BATTLE_TYPE_LINK;
            break;
        case USING_DOUBLE_BATTLE:
            gBattleTypeFlags = BATTLE_TYPE_TRAINER | BATTLE_TYPE_LINK | BATTLE_TYPE_DOUBLE;
            break;
        case USING_MULTI_BATTLE:
            ReducePlayerPartyToThree();
            gBattleTypeFlags = BATTLE_TYPE_TRAINER | BATTLE_TYPE_LINK | BATTLE_TYPE_DOUBLE | BATTLE_TYPE_MULTI;
            break;
        }
        CleanupOverworldWindowsAndTilemaps();
        gTrainerBattleOpponent_A = TRAINER_LINK_OPPONENT;
        SetMainCallback2(CB2_InitBattle);
        gMain.savedCallback = CB2_ReturnFromCableClubBattle;
        DestroyTask(taskId);
        break;
    }
}

#undef tTimer

static void CB2_ReturnFromUnionRoomBattle(void)
{
    switch (gMain.state)
    {
    case 0:
        SetCloseLinkCallback();
        gMain.state++;
        break;
    case 1:
        if (IsLinkTaskFinished())
            SetMainCallback2(CB2_ReturnToField);
        break;
    }
}

void CB2_ReturnFromCableClubBattle(void)
{
    gBattleTypeFlags &= (u16)~BATTLE_TYPE_LINK_IN_BATTLE;
    Overworld_ResetMapMusic();
    LoadPlayerParty();
    SavePlayerBag();
    Special_UpdateTrainerFansAfterLinkBattle();

    if (gSpecialVar_0x8004 != USING_MULTI_BATTLE)
    {
        UpdatePlayerLinkBattleRecords(gLocalLinkPlayerId ^ 1);
        if (gWirelessCommType != 0)
        {
            switch (gBattleOutcome)
            {
            case B_OUTCOME_WON:
                MysteryGift_TryIncrementStat(CARD_STAT_BATTLES_WON, gLinkPlayers[GetMultiplayerId() ^ 1].trainerId);
                break;
            case B_OUTCOME_LOST:
                MysteryGift_TryIncrementStat(CARD_STAT_BATTLES_LOST, gLinkPlayers[GetMultiplayerId() ^ 1].trainerId);
                break;
            }
        }
    }

    if (InUnionRoom() == TRUE)
        gMain.savedCallback = CB2_ReturnFromUnionRoomBattle;
    else
        gMain.savedCallback = CB2_ReturnToFieldFromMultiplayer;

    SetMainCallback2(CB2_SetUpSaveAfterLinkBattle);
}

void CleanupLinkRoomState(void)
{
    if (gSpecialVar_0x8004 == USING_SINGLE_BATTLE
     || gSpecialVar_0x8004 == USING_DOUBLE_BATTLE
     || gSpecialVar_0x8004 == USING_MULTI_BATTLE)
    {
        LoadPlayerParty();
        SavePlayerBag();
    }
    SetWarpDestinationToDynamicWarp(WARP_ID_DYNAMIC);
}

void ExitLinkRoom(void)
{
    QueueExitLinkRoomKey();
}

// Note: gSpecialVar_0x8005 contains the id of the seat the player entered
static void Task_EnterCableClubSeat(u8 taskId)
{
    struct Task *task = &gTasks[taskId];
    switch (task->tState)
    {
    case 0:
        ShowFieldMessage(CableClub_Text_PleaseWaitBCancel);
        task->tState = 1;
        break;
    case 1:
        if (IsFieldMessageBoxHidden())
        {
            SetInCableClubSeat();
            SetLocalLinkPlayerId(gSpecialVar_0x8005);
            task->tState = 2;
        }
        break;
    case 2:
        switch (GetCableClubPartnersReady())
        {
        case CABLE_SEAT_WAITING:
            break;
        case CABLE_SEAT_SUCCESS:
            // Partners linked and ready, switch to relevant link function
            HideFieldMessageBox();
            task->tState = 0;
            SetStartedCableClubActivity();
            SwitchTaskToFollowupFunc(taskId);
            break;
        case CABLE_SEAT_FAILED:
            task->tState = 3;
            break;
        }
        break;
    case 3:
        // Exit, failure
        SetLinkWaitingForScript();
        EraseFieldMessageBox(TRUE);
        DestroyTask(taskId);
        ScriptContext_Enable();
        break;
    }
}

static void CreateTask_EnterCableClubSeat(TaskFunc followUpFunc)
{
    u8 taskId = CreateTask(Task_EnterCableClubSeat, 80);
    SetTaskFuncWithFollowupFunc(taskId, Task_EnterCableClubSeat, followUpFunc);
    ScriptContext_Stop();
}

static void Task_StartWiredTrade(u8 taskId)
{
    struct Task *task = &gTasks[taskId];
    switch (task->tState)
    {
    case 0:
        LockPlayerFieldControls();
        FadeScreen(FADE_TO_BLACK, 0);
        ClearLinkCallback_2();
        task->tState++;
        break;
    case 1:
        if (!gPaletteFade.active)
            task->tState++;
        break;
    case 2:
        gSelectedTradeMonPositions[TRADE_PLAYER] = 0;
        gSelectedTradeMonPositions[TRADE_PARTNER] = 0;
        m4aMPlayAllStop();
        SetCloseLinkCallback();
        task->tState++;
        break;
    case 3:
        if (!gReceivedRemoteLinkPlayers)
        {
            SetMainCallback2(CB2_StartCreateTradeMenu);
            DestroyTask(taskId);
        }
        break;
    }
}

static void Task_StartWirelessTrade(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    switch (tState)
    {
    case 0:
        LockPlayerFieldControls();
        FadeScreen(FADE_TO_BLACK, 0);
        ClearLinkRfuCallback();
        tState++;
        break;
    case 1:
        if (!gPaletteFade.active)
            tState++;
        break;
    case 2:
#if REVISION >= 0xA
        if (!IsLinkTaskFinished()) break;
#endif
        gSelectedTradeMonPositions[TRADE_PLAYER] = 0;
        gSelectedTradeMonPositions[TRADE_PARTNER] = 0;
        m4aMPlayAllStop();
        SetLinkStandbyCallback();
        tState++;
        break;
    case 3:
        if (IsLinkTaskFinished())
        {
            CreateTask_CreateTradeMenu();
            DestroyTask(taskId);
        }
        break;
    }
}

void EnterTradeSeat(void)
{
    if (gWirelessCommType)
        CreateTask_EnterCableClubSeat(Task_StartWirelessTrade);
    else
        CreateTask_EnterCableClubSeat(Task_StartWiredTrade);
}

static void CreateTask_StartWiredTrade(void)
{
    CreateTask(Task_StartWiredTrade, 80);
}

void StartWiredCableClubTrade(void)
{
    CreateTask_StartWiredTrade();
    ScriptContext_Stop();
}

void EnterColosseumPlayerSpot(void)
{
    gLinkType = LINKTYPE_BATTLE;
    if (gWirelessCommType)
        CreateTask_EnterCableClubSeat(Task_StartWirelessCableClubBattle);
    else
        CreateTask_EnterCableClubSeat(Task_StartWiredCableClubBattle);
}

// Unused
static void CreateTask_EnterCableClubSeatNoFollowup(void)
{
    CreateTask(Task_EnterCableClubSeat, 80);
    ScriptContext_Stop();
}

void Script_ShowLinkTrainerCard(void)
{
    ShowTrainerCardInLink(gSpecialVar_0x8006, CB2_ReturnToFieldContinueScriptPlayMapMusic);
}

bool32 GetSeeingLinkPlayerCardMsg(u8 linkPlayerIndex)
{
    u8 numStars;

    gSpecialVar_0x8006 = linkPlayerIndex;
    StringCopy(gStringVar1, gLinkPlayers[linkPlayerIndex].name);

    numStars = GetTrainerCardStars(linkPlayerIndex);
    if (numStars == 0)
        return FALSE;

    StringCopy(gStringVar2, sTrainerCardColorNames[numStars - 1]);
    return TRUE;
}

#define tTimer data[0]

void Task_WaitForLinkPlayerConnection(u8 taskId)
{
    struct Task *task = &gTasks[taskId];
#if REVISION >= 0xA
    if (++task->tTimer > 480)
#else
    if (++task->tTimer > 300)
#endif
    {
        CloseLink();
        SetMainCallback2(CB2_LinkError);
        DestroyTask(taskId);
    }

    if (gReceivedRemoteLinkPlayers)
        DestroyTask(taskId);
}

#undef tTimer

#if DEBUG
static void Task_DebugLinkTimer(u8 taskId);

static void UNUSED Debug_StartLinkTimer(void)
{
    if (!FuncIsActiveTask(Task_DebugLinkTimer))
        CreateTask(Task_DebugLinkTimer, 80);
    gDebugLinkTimerCalls++;
}

static void Task_DebugLinkTimer(u8 taskId)
{
    if (++gTasks[taskId].data[0] == 30)
    {
        gTasks[taskId].data[0] = 0;
        gDebugLinkTimerFlags |= 1;
    }
}
#endif

static void Task_WaitExitToScript(u8 taskId)
{
    if (!gReceivedRemoteLinkPlayers)
    {
        ScriptContext_Enable();
        DestroyTask(taskId);
    }
}

// Unused
static void ExitLinkToScript(u8 taskId)
{
    SetCloseLinkCallback();
    gTasks[taskId].func = Task_WaitExitToScript;
}

// Unused
static bool32 AnyConnectedPartnersPlayingRS(void)
{
    u8 i;
    u16 version;

    for (i = 0; i < GetLinkPlayerCount(); i++)
    {
        version = gLinkPlayers[i].version & 0xFF;
        if (version != VERSION_FIRE_RED && version != VERSION_LEAF_GREEN)
            return TRUE;
    }
    return FALSE;
}

#if DEBUG
void Debug_ResetBlockReceivedFlags(void)
{
    sDebugBlockReceivedFlags = 0;
}

void Debug_SetBlockReceivedFlag(u8 playerId)
{
    sDebugBlockReceivedFlags |= 1 << playerId;
}

u8 Debug_GetBlockReceivedFlags(void)
{
    return sDebugBlockReceivedFlags;
}
#endif

// Unused
#ifndef NONMATCHING
// agbcc sinks the load of gLinkPartnersHeldKeys below the loop setup, so the
// pool word is loaded after the loop counter and the shift amount are built;
// retail loads it first. The matching build emits the retail instruction
// stream directly; the C translation stays available behind NONMATCHING.
__asm__("	.text\n"
        "	.align	2, 0\n"
        "	.global	BuildLinkTypeString\n"
        "	.type	 BuildLinkTypeString,function\n"
        "	.thumb_func\n"
        "BuildLinkTypeString:\n"
        "	push	{r4, r5, r6, r7, lr}\n"
        "	ldr	r0, .Lp_81290\n"
        "	ldr	r4, [r0, #0]\n"
        "	lsl	r4, r4, #26\n"
        "	lsr	r4, r4, #30\n"
        "	ldr	r0, .Lp_81294\n"
        "	mov	r1, #255\n"
        "	strb	r1, [r0, #0]\n"
        "	ldr	r1, .Lp_81298\n"
        "	bl	StringAppend\n"
        "	mov	r5, #0\n"
        "	ldr	r0, .Lp_8129c\n"
        "	mov	r6, #1\n"
        "	eor	r4, r6\n"
        "	lsl	r4, r4, #1\n"
        "	add	r7, r4, r0\n"
        "	mov	r4, #0\n"
        ".L_8126c:\n"
        "	ldrh	r0, [r7, #0]\n"
        "	asr	r0, r5\n"
        "	and	r0, r6\n"
        "	cmp	r0, #0\n"
        "	beq	.L_81280\n"
        "	ldr	r1, .Lp_812a0\n"
        "	add	r1, r4, r1\n"
        "	ldr	r0, .Lp_81294\n"
        "	bl	StringAppend\n"
        ".L_81280:\n"
        "	add	r4, #3\n"
        "	add	r5, #1\n"
        "	cmp	r5, #9\n"
        "	ble	.L_8126c\n"
        "	pop	{r4, r5, r6, r7}\n"
        "	pop	{r0}\n"
        "	bx	r0\n"
        "	.align	2, 0\n"
        ".Lp_81290:\n"
        "	.word	0x04000128\n"
        ".Lp_81294:\n"
        "	.word	sLinkTypeString\n"
        ".Lp_81298:\n"
        "	.word	.rodata+0x3a\n"
        ".Lp_8129c:\n"
        "	.word	gLinkPartnersHeldKeys\n"
        ".Lp_812a0:\n"
        "	.word	.rodata+0x1c\n"
        "	.size	 BuildLinkTypeString, .-BuildLinkTypeString\n");
#else
 void BuildLinkTypeString(void)
{
    int keyBit, j;
    u16 one; // Held in a register across the loop, matching the Japanese codegen
    u32 mode = ((struct SioControl *)REG_ADDR_SIOCNT)->mode;
    u16 *ptr;

    sLinkTypeString[0] = EOS;
    StringAppend(sLinkTypeString, sLinkTypeCodes[10]);
    keyBit = 0;
    one = 1;
    ptr = gLinkPartnersHeldKeys + (mode ^ one);
    for (j = 0; keyBit < 10; j += 3, keyBit++)
    {
        if ((*ptr >> keyBit) & one)
            StringAppend(sLinkTypeString, &sLinkTypeCodes[0][0] + j);
    }
}
#endif

// Unused
static void Task_WaitLinkDataExchangeSlave(u8 taskId)
{
    if (gReceivedRemoteLinkPlayers == TRUE && IsLinkPlayerDataExchangeComplete() == TRUE)
    {
        PlaySE(SE_BOO);
        StartSendingKeysToLink();
        DestroyTask(taskId);
    }
}

// Unused
static void Task_WaitLinkDataExchangeLeader(u8 taskId)
{
    if (gReceivedRemoteLinkPlayers == TRUE && IsLinkPlayerDataExchangeComplete() == TRUE)
    {
        PlaySE(SE_PIN);
        StartSendingKeysToLink();
        DestroyTask(taskId);
    }
}

// Unused
static void Task_WaitLinkDataExchangeLeaderReady(u8 taskId)
{
    if (GetSavedPlayerCount() == GetLinkPlayerCount_2())
    {
        CheckShouldAdvanceLinkState();
        gTasks[taskId].func = Task_WaitLinkDataExchangeLeader;
    }
}

// Unused
static void Task_WaitLinkDataExchangeStart(u8 taskId)
{
    if (IsLinkMaster() == TRUE)
        gTasks[taskId].func = Task_WaitLinkDataExchangeLeaderReady;
    else
        gTasks[taskId].func = Task_WaitLinkDataExchangeSlave;
}

// The Japanese retail builds retain the test menu, but only the debug builds open it.
void Debug_AddDaycareSteps(u16 numSteps);
void TriggerPendingDaycareEgg(void);
void TriggerPendingDaycareMaleEgg(void);
u8 GetDaycareCompatibilityScoreFromSave(void);
u8 CountPokemonInDaycare(struct DayCare *daycare);
void ClearPlayerHeldMovementAndUnfreezeObjectEvents(void);
void CB2_MoveRelearner_Init(void);
void SetMainCallback2(MainCallback callback);

#define DEBUG_MENU_ITEM_COUNT 9

static const u8 sDebugText_LongPlayerName[] = _("-------");
static const u8 sDebugText_LongNickname[] = _("ながいなまえぽけもん");
static const u8 sDebugText_Egg[] = _("タマゴ   ");
static const u8 sDebugText_MaleEgg[] = _("オスタマゴ ");
static const u8 sDebugText_1000Steps[] = _("1000ぽ ");
static const u8 sDebugText_10000Steps[] = _("10000ぽ ");
static const u8 sDebugText_EggFlag[] = _("タマゴフラグ");
static const u8 sDebugText_EggBorn[] = _("タマゴうまれ");
static const u8 sDebugText_LongName[] = _("ロングネーム");
static const u8 sDebugText_RfuGroup[] = _("RFUグループけす");
static const u8 sDebugText_TeachMove[] = _("ワザおしえ");
static const u8 sDebugText_ReceiveEgg[] = _("タマゴもらう");
static const u8 sDebugText_SetLongName[] = _("マイネームながく");
static const u8 sDebugText_SetEventFlag[] = _("イベントフラグたて");

static void Debug_TaskTriggerEgg(u8 taskId);
static void Debug_TaskTriggerMaleEgg(u8 taskId);
static void Debug_TaskAdd1000Steps(u8 taskId);
static void Debug_TaskAdd10000Steps(u8 taskId);
static void Debug_TaskTeachMove(u8 taskId);
static void Debug_TaskSetLongPlayerName(u8 taskId);
static void Debug_TaskSetEventFlag(u8 taskId);
static void Debug_TaskGiveEgg(u8 taskId);
static void Debug_TaskClearTrainerNameRecords(u8 taskId);
static void Debug_TaskHatchPartyEggs(u8 taskId);
static void Debug_TaskSetLongNickname(u8 taskId);
void Debug_OpenTestMenu(void);
static void Debug_TaskPrintTestMenu(u8 taskId);
void Debug_TaskTestMenuProcessInput(u8 taskId);

static const struct MenuAction sDebugMenuItems[DEBUG_MENU_ITEM_COUNT] = {
    {sDebugText_Egg,          {.void_u8 = Debug_TaskTriggerEgg}},
    {sDebugText_MaleEgg,      {.void_u8 = Debug_TaskTriggerMaleEgg}},
    {sDebugText_ReceiveEgg,   {.void_u8 = Debug_TaskGiveEgg}},
    {sDebugText_EggBorn,      {.void_u8 = Debug_TaskHatchPartyEggs}},
    {sDebugText_1000Steps,    {.void_u8 = Debug_TaskAdd1000Steps}},
    {sDebugText_10000Steps,   {.void_u8 = Debug_TaskAdd10000Steps}},
    {sDebugText_LongName,     {.void_u8 = Debug_TaskSetLongNickname}},
    {sDebugText_RfuGroup,     {.void_u8 = Debug_TaskClearTrainerNameRecords}},
    {sDebugText_SetEventFlag, {.void_u8 = Debug_TaskSetEventFlag}}
};

static const struct WindowTemplate sDebugMenuWindowTemplate = {
    .bg = 0,
    .tilemapLeft = 1,
    .tilemapTop = 1,
    .width = 10,
    .height = 18,
    .paletteNum = 15,
    .baseBlock = 8
};

// Unused
static void Debug_TaskTriggerEgg(u8 taskId)
{
    if (CountPokemonInDaycare(&gSaveBlock1Ptr->daycare) == 2
     && GetDaycareCompatibilityScoreFromSave() != 0)
        TriggerPendingDaycareEgg();

    ClearPlayerHeldMovementAndUnfreezeObjectEvents();
    UnlockPlayerFieldControls();
    DestroyTask(taskId);
}

// Unused
static void Debug_TaskTriggerMaleEgg(u8 taskId)
{
    if (CountPokemonInDaycare(&gSaveBlock1Ptr->daycare) == 2
     && GetDaycareCompatibilityScoreFromSave() != 0)
        TriggerPendingDaycareMaleEgg();

    ClearPlayerHeldMovementAndUnfreezeObjectEvents();
    UnlockPlayerFieldControls();
    DestroyTask(taskId);
}

// Unused
static void Debug_TaskAdd1000Steps(u8 taskId)
{
    Debug_AddDaycareSteps(1000);

    ClearPlayerHeldMovementAndUnfreezeObjectEvents();
    UnlockPlayerFieldControls();
    DestroyTask(taskId);
}

// Unused
static void Debug_TaskAdd10000Steps(u8 taskId)
{
    Debug_AddDaycareSteps(10000);

    ClearPlayerHeldMovementAndUnfreezeObjectEvents();
    UnlockPlayerFieldControls();
    DestroyTask(taskId);
}

// Unused
static void Debug_TaskTeachMove(u8 taskId)
{
    CleanupOverworldWindowsAndTilemaps();
    gSpecialVar_0x8004 = 0;
    SetMainCallback2(CB2_MoveRelearner_Init);
    DestroyTask(taskId);
}

// Unused
static void Debug_TaskSetLongPlayerName(u8 taskId)
{
    StringCopy(gSaveBlock2Ptr->playerName, sDebugText_LongPlayerName);

    ClearPlayerHeldMovementAndUnfreezeObjectEvents();
    UnlockPlayerFieldControls();
    DestroyTask(taskId);
}

// Unused
static void Debug_TaskSetEventFlag(u8 taskId)
{
    u8 value = TRUE;

    SetMonData(&gPlayerParty[0], MON_DATA_MODERN_FATEFUL_ENCOUNTER, &value);

    ClearPlayerHeldMovementAndUnfreezeObjectEvents();
    UnlockPlayerFieldControls();
    DestroyTask(taskId);
}

// Unused
static void Debug_TaskGiveEgg(u8 taskId)
{
    ScriptGiveEgg(1);

    ClearPlayerHeldMovementAndUnfreezeObjectEvents();
    UnlockPlayerFieldControls();
    DestroyTask(taskId);
}

// Unused
static void Debug_TaskClearTrainerNameRecords(u8 taskId)
{
    int recordIndex;
    u16 zero;

    for (recordIndex = 0; recordIndex < 20; recordIndex++)
    {
        gSaveBlock1Ptr->trainerNameRecords[recordIndex].trainerId = 0;
        zero = 0;
        CpuSet(&zero, gSaveBlock1Ptr->trainerNameRecords[recordIndex].trainerName, 0x01000004);
    }

    ClearPlayerHeldMovementAndUnfreezeObjectEvents();
    UnlockPlayerFieldControls();
    DestroyTask(taskId);
}

// Unused
static void Debug_TaskHatchPartyEggs(u8 taskId)
{
    u8 partyIndex;
    u8 zero;

    for (partyIndex = 0; partyIndex < PARTY_SIZE; partyIndex++)
    {
        if (GetMonData(&gPlayerParty[partyIndex], MON_DATA_IS_EGG) != 0)
        {
            zero = 0;
            SetMonData(&gPlayerParty[partyIndex], MON_DATA_FRIENDSHIP, &zero);
        }
    }

    gSaveBlock1Ptr->daycare.stepCounter = 0xFD;

    ClearPlayerHeldMovementAndUnfreezeObjectEvents();
    UnlockPlayerFieldControls();
    DestroyTask(taskId);
}

// Unused
static void Debug_TaskSetLongNickname(u8 taskId)
{
    SetMonData(&gPlayerParty[0], MON_DATA_NICKNAME, sDebugText_LongNickname);

    ClearPlayerHeldMovementAndUnfreezeObjectEvents();
    UnlockPlayerFieldControls();
    DestroyTask(taskId);
}

void Debug_OpenTestMenu(void)
{
    u8 taskId = CreateTask(Debug_TaskTestMenuProcessInput, 0);

    gTasks[taskId].data[0] = AddWindow(&sDebugMenuWindowTemplate);
    Debug_TaskPrintTestMenu(taskId);
}

// Unused
static void Debug_TaskPrintTestMenu(u8 taskId)
{
    u8 *windowId = (u8 *)gTasks[taskId].data;

    SetStdWindowBorderStyle(*windowId, TRUE);
    PrintMenuTable(*windowId, 1, 16, DEBUG_MENU_ITEM_COUNT, sDebugMenuItems);
    InitMenuDefaultCursorHeight(*windowId, 1, 0, 0, DEBUG_MENU_ITEM_COUNT, 0);
}

// Unused
#ifndef NONMATCHING
// agbcc calls Menu_ProcessInput_other before materialising gTasks[taskId].data
// and keeps the task base in r1 rather than r0, which shifts six halfwords. The
// matching build emits the retail instruction stream directly; the C
// translation stays available behind NONMATCHING.
__asm__("	.text\n"
        "	.align	2, 0\n"
        "	.global	Debug_TaskTestMenuProcessInput\n"
        "	.type	 Debug_TaskTestMenuProcessInput,function\n"
        "	.thumb_func\n"
        "Debug_TaskTestMenuProcessInput:\n"
        "	push	{r4, r5, r6, r7, lr}\n"
        "	mov	r7, r8\n"
        "	push	{r7}\n"
        "	lsl	r0, r0, #24\n"
        "	lsr	r6, r0, #24\n"
        "	lsl	r0, r6, #2\n"
        "	add	r0, r0, r6\n"
        "	lsl	r7, r0, #3\n"
        "	ldr	r0, .Lp_816e8\n"
        "	mov	r8, r0\n"
        "	add	r4, r7, r0\n"
        "	bl	Menu_ProcessInput_other\n"
        "	lsl	r0, r0, #24\n"
        "	asr	r5, r0, #24\n"
        "	mov	r0, #2\n"
        "	neg	r0, r0\n"
        "	cmp	r5, r0\n"
        "	beq	.L_8170c\n"
        "	add	r0, #1\n"
        "	cmp	r5, r0\n"
        "	bne	.L_816ec\n"
        "	ldrb	r0, [r4, #0]\n"
        "	mov	r1, #1\n"
        "	bl	ClearStdWindowAndFrameToTransparent\n"
        "	ldrb	r0, [r4, #0]\n"
        "	bl	RemoveWindow\n"
        "	bl	ClearPlayerHeldMovementAndUnfreezeObjectEvents\n"
        "	bl	UnlockPlayerFieldControls\n"
        "	add	r0, r6, #0\n"
        "	bl	DestroyTask\n"
        "	b	.L_8170c\n"
        "	.align	2, 0\n"
        ".Lp_816e8:\n"
        "	.word	gTasks+0x8\n"
        ".L_816ec:\n"
        "	ldrb	r0, [r4, #0]\n"
        "	mov	r1, #1\n"
        "	bl	ClearStdWindowAndFrameToTransparent\n"
        "	ldrb	r0, [r4, #0]\n"
        "	bl	RemoveWindow\n"
        "	mov	r2, r8\n"
        "	sub	r2, #8\n"
        "	add	r2, r7, r2\n"
        "	ldr	r0, .Lp_81718\n"
        "	lsl	r1, r5, #3\n"
        "	add	r0, #4\n"
        "	add	r1, r1, r0\n"
        "	ldr	r0, [r1, #0]\n"
        "	str	r0, [r2, #0]\n"
        ".L_8170c:\n"
        "	pop	{r3}\n"
        "	mov	r8, r3\n"
        "	pop	{r4, r5, r6, r7}\n"
        "	pop	{r0}\n"
        "	bx	r0\n"
        "	.align	2, 0\n"
        ".Lp_81718:\n"
        "	.word	.rodata+0xac\n"
        "	.size	 Debug_TaskTestMenuProcessInput, .-Debug_TaskTestMenuProcessInput\n");
#else
 void Debug_TaskTestMenuProcessInput(u8 taskId)
{
    s8 input = Menu_ProcessInput_other();
    u8 *windowId = (u8 *)gTasks[taskId].data;

    if (input == MENU_NOTHING_CHOSEN)
        return;

    if (input == MENU_B_PRESSED)
    {
        ClearStdWindowAndFrameToTransparent(*windowId, TRUE);
        RemoveWindow(*windowId);
        ClearPlayerHeldMovementAndUnfreezeObjectEvents();
        UnlockPlayerFieldControls();
        DestroyTask(taskId);
    }
    else
    {
        ClearStdWindowAndFrameToTransparent(*windowId, TRUE);
        RemoveWindow(*windowId);
        gTasks[taskId].func = sDebugMenuItems[input].func.void_u8;
    }
}
#endif

#undef DEBUG_MENU_ITEM_COUNT
