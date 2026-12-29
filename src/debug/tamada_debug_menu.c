#include "global.h"

#if DEBUG
#include "gflib.h"
#include "berry.h"
#include "cereader_tool.h"
#include "debug.h"
#include "event_data.h"
#include "field_message_box.h"
#include "field_player_avatar.h"
#include "item.h"
#include "list_menu.h"
#include "load_save.h"
#include "menu.h"
#include "mystery_gift.h"
#include "new_menu_helpers.h"
#include "script.h"
#include "script_pokemon_util.h"
#include "task.h"
#include "constants/items.h"
#include "constants/songs.h"
#include "constants/species.h"

struct TamadaDebugMenu
{
    u8 unused[3];
    u8 taskId;
    u8 windowIds[4];
    u8 unused8[5];
    u8 listTaskId;
    u16 scroll;
    u16 row;
    struct ListMenuTemplate list;
};

static EWRAM_DATA struct TamadaDebugMenu *sMenu = NULL;

static void SetItemColors(u8 windowId, u32 itemId, u8 y);
static void Task_HandleMenuInput(u8 taskId);
static void Task_AuroraTicket(u8 taskId);
static void Task_MysticTicket(u8 taskId);
static void Task_EggCard(u8 taskId);
static void Task_ClearCard(u8 taskId);
static void Task_News1(u8 taskId);
static void Task_News2(u8 taskId);
static void Task_ClearNews(u8 taskId);
static void Task_Stamp1(u8 taskId);
static void Task_Stamp2(u8 taskId);
static void Task_Stamp3(u8 taskId);
static void Task_StrongTrainer(u8 taskId);
static void Task_WeakTrainer(u8 taskId);
static void Task_CheckTower(u8 taskId);
static void Task_WriteTower(u8 taskId);
static void Task_TestTrainerIds(u8 taskId);
static void Task_MonitorPosition(u8 taskId);
static void Task_GiveEnigmaBerry(u8 taskId);

static const struct WindowTemplate sWindows[] =
{
    { 0, 1, 1, 14, 18, 15, 1 },
    DUMMY_WIN_TEMPLATE
};

ALIGNED(4) static const u8 sText_WonderCard[] = _("ふしぎカード");
ALIGNED(4) static const u8 sText_WonderNews[] = _("ふしぎニュース");
ALIGNED(4) static const u8 sText_WonderStamp[] = _("ふしぎスタンプ");
ALIGNED(4) static const u8 sText_Trainer[] = _("トレーナー");
ALIGNED(4) static const u8 sText_Other[] = _("このさきについか");
static const u8 sText_EventCard[] = _("イベントカードついか");
static const u8 sText_StampCard[] = _("スタンプカードついか");
static const u8 sText_LinkCard[] = _("つうしんカードついか");
static const u8 sText_ClearCard[] = _("カードをけす");
static const u8 sText_AuroraTicket[] = _("オーロラカードついか");
static const u8 sText_MysticTicket[] = _("しんぴカードついか");
static const u8 sText_EggCard[] = _("タマゴカードついか");
static const u8 sText_News1[] = _("ニュース1ついか");
static const u8 sText_News2[] = _("ニュース2ついか");
static const u8 sText_ClearNews[] = _("ニュースけす");
static const u8 sText_Stamp1[] = _("スタンプ1セット");
static const u8 sText_Stamp2[] = _("スタンプ2セット");
static const u8 sText_Stamp3[] = _("スタンプ3セット");
static const u8 sText_StrongTrainer[] = _("つよいトレーナー");
static const u8 sText_WeakTrainer[] = _("よわいトレーナー");
static const u8 sText_CheckTower[] = _("カードe チェック");
static const u8 sText_WriteTower[] = _("カードe かきこみ");
static const u8 sText_TestTrainerIds[] = _("IDカウント デバッグ");
static const u8 sText_MonitorPosition[] = _("じきかんしテスト");
static const u8 sText_GiveEnigmaBerry[] = _("ナゾのみ ついか");
static const u8 sText_AddMenuItem[] = _("メニューついかエリア");

static const struct ListMenuItem sMenuItems[] =
{
    { sText_WonderCard,       LIST_HEADER },
    { sText_AuroraTicket,     (u32)Task_AuroraTicket },
    { sText_MysticTicket,     (u32)Task_MysticTicket },
    { sText_EggCard,          (u32)Task_EggCard },
    { sText_ClearCard,        (u32)Task_ClearCard },
    { sText_WonderNews,       LIST_HEADER },
    { sText_News1,            (u32)Task_News1 },
    { sText_News2,            (u32)Task_News2 },
    { sText_ClearNews,        (u32)Task_ClearNews },
    { sText_WonderStamp,      LIST_HEADER },
    { sText_Stamp1,           (u32)Task_Stamp1 },
    { sText_Stamp2,           (u32)Task_Stamp2 },
    { sText_Stamp3,           (u32)Task_Stamp3 },
    { sText_Trainer,          LIST_HEADER },
    { sText_StrongTrainer,    (u32)Task_StrongTrainer },
    { sText_WeakTrainer,      (u32)Task_WeakTrainer },
    { sText_CheckTower,       (u32)Task_CheckTower },
    { sText_WriteTower,       (u32)Task_WriteTower },
    { sText_Other,            LIST_HEADER },
    { sText_TestTrainerIds,   (u32)Task_TestTrainerIds },
    { sText_MonitorPosition,  (u32)Task_MonitorPosition },
    { sText_GiveEnigmaBerry,  (u32)Task_GiveEnigmaBerry },
    { sText_AddMenuItem,      0 },
    { sText_AddMenuItem,      0 },
    { sText_AddMenuItem,      0 },
};

static const struct ListMenuTemplate sListTemplate =
{
    .items = sMenuItems,
    .itemPrintFunc = SetItemColors,
    .totalItems = ARRAY_COUNT(sMenuItems),
    .maxShowed = 11,
    .header_X = 2,
    .item_X = 8,
    .cursor_X = 1,
    .upText_Y = 1,
    .cursorPal = 1,
    .fillValue = 2,
    .cursorShadowPal = 3,
    .itemVerticalPadding = 1,
    .scrollMultiple = LIST_MULTIPLE_SCROLL_DPAD,
    .fontId = FONT_NORMAL,
};

static void SetItemColors(u8 windowId, u32 itemId, u8 y)
{
    if (itemId == LIST_HEADER)
        ListMenuOverrideSetColors(9, 2, 8);
    else
        ListMenuOverrideSetColors(1, 2, 3);
}

void DebugMenu_Tamada(void)
{
    u8 i = 0;

    LoadStdWindowFrameGfx();
    sMenu = AllocZeroed(sizeof(*sMenu));
    for (; i < ARRAY_COUNT(sMenu->windowIds); i++)
        sMenu->windowIds[i] |= WINDOW_NONE;
    sMenu->list = sListTemplate;
    gSpecialVar_0x8004 = 0;
    gSpecialVar_0x8005 = 0;
    gSpecialVar_0x8006 = 0;
    gSpecialVar_0x8007 = 0;
    gSpecialVar_Result = 0;
    sMenu->taskId = CreateTask(Task_HandleMenuInput, 0xFF);
    sMenu->windowIds[0] = AddWindow(&sWindows[0]);
    sMenu->list.windowId = sMenu->windowIds[0];
    sMenu->row = 1;
    SetStdWindowBorderStyle(sMenu->windowIds[0], FALSE);
    sMenu->listTaskId = ListMenuInit(&sMenu->list, sMenu->scroll, sMenu->row);
    PutWindowTilemap(sMenu->windowIds[0]);
    CopyWindowToVram(sMenu->windowIds[0], COPYWIN_FULL);
}

static void RemoveMenuWindows(void)
{
    u8 i = 0;

    DestroyListMenuTask(sMenu->listTaskId, &sMenu->scroll, &sMenu->row);
    for (; i < ARRAY_COUNT(sMenu->windowIds); i++)
    {
        if (sMenu->windowIds[i] != WINDOW_NONE)
        {
            ClearStdWindowAndFrameToTransparent(sMenu->windowIds[i], TRUE);
            ClearWindowTilemap(sMenu->windowIds[i]);
            RemoveWindow(sMenu->windowIds[i]);
        }
    }
}

static void CloseMenu(u8 taskId)
{
    RemoveMenuWindows();
    Free(sMenu);
    sMenu = NULL;
    DestroyTask(taskId);
    if (!gTasks[taskId].data[15])
        UnlockPlayerFieldControls();
}

static void Task_HandleMenuInput(u8 taskId)
{
    TaskFunc action = (TaskFunc)ListMenu_ProcessInput(sMenu->listTaskId);

    if (JOY_NEW(A_BUTTON))
    {
        if (action != NULL)
            action(taskId);
    }
    else if (JOY_NEW(B_BUTTON))
    {
        CloseMenu(taskId);
    }
}

static void Task_WaitForMessage(u8 taskId)
{
    if (JOY_NEW(A_BUTTON | B_BUTTON))
    {
        HideFieldMessageBox();
        Free(sMenu);
        sMenu = NULL;
        DestroyTask(taskId);
        if (!gTasks[taskId].data[15])
            UnlockPlayerFieldControls();
    }
}

static void ShowMessage(u8 taskId, const u8 *message)
{
    RemoveMenuWindows();
    gTasks[taskId].func = Task_WaitForMessage;
    ShowFieldMessage(message);
}

static void Task_ClearCard(u8 taskId)
{
    CloseMenu(taskId);
    if (ValidateSavedWonderCard() == TRUE)
    {
        ClearSavedWonderCardAndRelated();
        PlaySE(SE_DING_DONG);
    }
    else
    {
        PlaySE(SE_BOO);
    }
}

static void Task_AuroraTicket(u8 taskId)
{
    CloseMenu(taskId);
    Debug_SaveWonderCard(3);
    PlaySE(SE_DING_DONG);
}

static void Task_MysticTicket(u8 taskId)
{
    CloseMenu(taskId);
    Debug_SaveWonderCard(4);
    PlaySE(SE_DING_DONG);
}

static void Task_EggCard(u8 taskId)
{
    CloseMenu(taskId);
    Debug_SaveWonderCard(6);
    PlaySE(SE_DING_DONG);
}

static void Task_News1(u8 taskId)
{
    CloseMenu(taskId);
    Debug_SaveWonderNews(0);
    PlaySE(SE_DING_DONG);
}

static void Task_News2(u8 taskId)
{
    CloseMenu(taskId);
    Debug_SaveWonderNews(1);
    PlaySE(SE_DING_DONG);
}

static void Task_ClearNews(u8 taskId)
{
    CloseMenu(taskId);
    if (ValidateSavedWonderNews() == TRUE)
    {
        ClearSavedWonderNewsAndRelated();
        PlaySE(SE_DING_DONG);
    }
    else
    {
        PlaySE(SE_BOO);
    }
}

static void Task_Stamp1(u8 taskId)
{
    CloseMenu(taskId);
    if (Debug_TrySaveStamp(0))
        PlaySE(SE_DING_DONG);
    else
        PlaySE(SE_BOO);
}

static void Task_Stamp2(u8 taskId)
{
    CloseMenu(taskId);
    if (Debug_TrySaveStamp(1))
        PlaySE(SE_DING_DONG);
    else
        PlaySE(SE_BOO);
}

static void Task_Stamp3(u8 taskId)
{
    CloseMenu(taskId);
    if (Debug_TrySaveStamp(2))
        PlaySE(SE_DING_DONG);
    else
        PlaySE(SE_BOO);
}

static void Task_StrongTrainer(u8 taskId)
{
    u8 name[] = _("ツヨシ");
    struct BattleTowerEReaderTrainer *trainer = AllocZeroed(sizeof(*trainer));

    SavePlayerParty();
    ZeroPlayerPartyMons();
    ScriptGiveMon(SPECIES_CHARIZARD, 80, ITEM_NONE, 0, 0, 0);
    ScriptGiveMon(SPECIES_VENUSAUR, 80, ITEM_NONE, 0, 0, 0);
    ScriptGiveMon(SPECIES_BLASTOISE, 80, ITEM_NONE, 0, 0, 0);
    Debug_CreateEReaderTrainer(trainer, name, 0x1226);
    LoadPlayerParty();
    Free(trainer);
    CloseMenu(taskId);
}

static void Task_WeakTrainer(u8 taskId)
{
    u8 name[] = _("ヤサオ");
    struct BattleTowerEReaderTrainer *trainer = AllocZeroed(sizeof(*trainer));

    SavePlayerParty();
    ZeroPlayerPartyMons();
    ScriptGiveMon(SPECIES_CHARMANDER, 10, ITEM_NONE, 0, 0, 0);
    ScriptGiveMon(SPECIES_BULBASAUR, 10, ITEM_NONE, 0, 0, 0);
    ScriptGiveMon(SPECIES_SQUIRTLE, 10, ITEM_NONE, 0, 0, 0);
    Debug_CreateEReaderTrainer(trainer, name, 0x1226);
    LoadPlayerParty();
    Free(trainer);
    CloseMenu(taskId);
}

static const u8 sText_TowerValid[] = _("セクター30/31の\nカードeデータ OK！");
static const u8 sText_TowerInvalid[] = _("セクター30/31の\nカードeデータ NG！");

static void Task_CheckTower(u8 taskId)
{
    if (ReadTrainerTowerAndValidate() == TRUE)
    {
        ShowMessage(taskId, sText_TowerValid);
        PlaySE(SE_DING_DONG);
    }
    else
    {
        ShowMessage(taskId, sText_TowerInvalid);
        PlaySE(SE_BOO);
    }
}

static const u8 sText_TowerSaved[] = _("バトルカードeデータを\nかきこみました！");
static const u8 sText_TowerFailed[] = _("バトルカードeデータの\nかきこみに しっぱい しました");

static void Task_WriteTower(u8 taskId)
{
    if (Debug_SaveTrainerTower() == TRUE)
    {
        ShowMessage(taskId, sText_TowerSaved);
        PlaySE(SE_DING_DONG);
    }
    else
    {
        ShowMessage(taskId, sText_TowerFailed);
        PlaySE(SE_BOO);
    }
}

static const u8 sText_IdsPassed[] = _("IDカウント テスト OK！");
static const u8 sText_IdsFailed[] = _("IDカウント テスト NG！");

static void Task_TestTrainerIds(u8 taskId)
{
    if (Debug_TestMysteryGiftTrainerIds())
    {
        ShowMessage(taskId, sText_IdsPassed);
        PlaySE(SE_DING_DONG);
    }
    else
    {
        ShowMessage(taskId, sText_IdsFailed);
        PlaySE(SE_BOO);
    }
}

static void Task_CheckPlayerPosition(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    PlayerGetDestCoords(&data[1], &data[2]);
    switch (data[0])
    {
    case 0:
        if (player_get_pos_including_state_based_drift(&data[3], &data[4]) == TRUE)
            data[0]++;
        break;
    case 1:
        if (data[1] == data[3] && data[2] == data[4])
            data[0]--;
        else
            AGB_ASSERT_EX(0, "d_tamada.c", 636);
        break;
    }
}

static const u8 sText_CheckStarted[] = _("チェック かいし");

static void Task_MonitorPosition(u8 taskId)
{
    CreateTask(Task_CheckPlayerPosition, 100);
    ShowMessage(taskId, sText_CheckStarted);
}

static const u8 sText_BerryName[] = _("ガイブ");
static const u8 sText_BerryCreated[] = _("ナゾのみ せいせい！");

static void Task_GiveEnigmaBerry(u8 taskId)
{
    struct ReceivedEnigmaBerry *berry = AllocZeroed(0x530);

    Debug_CreateEnigmaBerry(berry, sText_BerryName, 0, 0);
    SetEnigmaBerry((u8 *)berry);
    AddBagItem(ITEM_ENIGMA_BERRY, 10);
    ShowMessage(taskId, sText_BerryCreated);
}
#endif
