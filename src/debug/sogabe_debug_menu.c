#include "global.h"

#if DEBUG
#include "gflib.h"
#include "battle.h"
#include "debug.h"
#include "event_data.h"
#include "menu.h"
#include "new_menu_helpers.h"
#include "script.h"
#include "task.h"
#include "constants/songs.h"
#include "constants/trainer_tower.h"

struct SogabeDebugMenu
{
    u8 windowId;
    u8 page;
    u8 taskId;
    u8 unused;
};

static EWRAM_DATA struct SogabeDebugMenu *sMenu = NULL;

static void Task_HandleMenuInput(u8 taskId);
static void CloseMenu(u8 taskId);
static void Task_StartPokedudeBattle(u8 taskId);
static void DrawPage(u8 page);
static void Task_ResetTowerTime(u8 taskId);
static void Task_SetTowerTime(u8 taskId);
static void Task_ToggleDeoxysStats(u8 taskId);
static void Task_WriteEReaderTrainer(u8 taskId);

static const u8 sText_Battle[] = _("せんとうデモ");
static const u8 sText_Status[] = _("じょうたいいじょう");
static const u8 sText_Matchup[] = _("あいしょうデモ");
static const u8 sText_Catch[] = _("ほかくデモ");
static const u8 sText_ResetTime[] = _("TTきろくしょきか");
static const u8 sText_SetTime[] = _("TTきろくセット");
static const u8 sText_Deoxys[] = _("デオキシスけいさん");
static const u8 sText_EReader[] = _("カードEデーかきこみ");

static const struct MenuAction sMenuItems[] =
{
    { sText_Battle,    {.void_u8 = Task_StartPokedudeBattle} },
    { sText_Status,    {.void_u8 = Task_StartPokedudeBattle} },
    { sText_Matchup,   {.void_u8 = Task_StartPokedudeBattle} },
    { sText_Catch,     {.void_u8 = Task_StartPokedudeBattle} },
    { sText_ResetTime, {.void_u8 = Task_ResetTowerTime} },
    { sText_SetTime,   {.void_u8 = Task_SetTowerTime} },
    { sText_Deoxys,    {.void_u8 = Task_ToggleDeoxysStats} },
    { sText_EReader,   {.void_u8 = Task_WriteEReaderTrainer} },
};

static const struct MenuAction *const sPages[] = { sMenuItems };
static const u8 sNextPage[] = { 3, 0, 1, 2 };
static const u8 sPrevPage[] = { 0, 0, 0, 0 };
static const u8 sPageSizes[] = { ARRAY_COUNT(sMenuItems) };
static const struct WindowTemplate sWindows[] =
{
    { 0, 1, 2, 12, 16, 15, 1 },
    DUMMY_WIN_TEMPLATE
};

static const u8 sWindowPadding[4] = {0x70, 0x00, 0x00, 0x00};

void DebugMenu_Sogabe(void)
{
    sMenu = Alloc(sizeof(*sMenu));
    sMenu->page = 0;
    sMenu->taskId = CreateTask(Task_HandleMenuInput, 0xFF);
    sMenu->windowId = AddWindow(sWindows);
    SetStdWindowBorderStyle(sMenu->windowId, FALSE);
    PrintMenuTable(sMenu->windowId, FONT_NORMAL_COPY_1, 16, ARRAY_COUNT(sMenuItems), sPages[0]);
    InitMenuDefaultCursorHeight(sMenu->windowId, FONT_NORMAL_COPY_1, 0, 0, ARRAY_COUNT(sMenuItems), 0);
    PutWindowTilemap(sMenu->windowId);
    CopyWindowToVram(sMenu->windowId, COPYWIN_FULL);
}

static void Task_HandleMenuInput(u8 taskId)
{
    s8 input = Menu_ProcessInput();

    switch (input)
    {
    case MENU_NOTHING_CHOSEN:
        break;
    case MENU_B_PRESSED:
        // Both paths close the menu. Keep the page check for matching.
        if (sMenu->page == 0)
            CloseMenu(taskId);
        else
            CloseMenu(taskId);
        break;
    default:
        gTasks[taskId].func = sPages[sMenu->page][input].func.void_u8;
        break;
    }
}

static void CloseMenu(u8 taskId)
{
    ClearStdWindowAndFrameToTransparent(sMenu->windowId, TRUE);
    RemoveWindow(sMenu->windowId);
    UnlockPlayerFieldControls();
    FREE_AND_SET_NULL(sMenu);
    DestroyTask(taskId);
}

static void Task_StartPokedudeBattle(u8 taskId)
{
    gSpecialVar_0x8004 = Menu_GetCursorPos();
    CloseMenu(sMenu->taskId);
    StartPokedudeBattle();
}

static void UNUSED Task_NextPage(u8 taskId)
{
    sMenu->page = sNextPage[Menu_GetCursorPos()];
    DrawPage(sMenu->page);
}

static void UNUSED Task_PrevPage(u8 taskId)
{
    sMenu->page = sPrevPage[sMenu->page];
    DrawPage(sMenu->page);
}

static void DrawPage(u8 page)
{
    SetStdWindowBorderStyle(sMenu->windowId, FALSE);
    PrintMenuTable(sMenu->windowId, FONT_NORMAL_COPY_1, 16, sPageSizes[page], sPages[page]);
    InitMenuDefaultCursorHeight(sMenu->windowId, FONT_NORMAL_COPY_1, 0, 0, sPageSizes[page], 0);
    PutWindowTilemap(sMenu->windowId);
    CopyWindowToVram(sMenu->windowId, COPYWIN_FULL);
    gTasks[sMenu->taskId].func = Task_HandleMenuInput;
}

static void Task_ResetTowerTime(u8 taskId)
{
    gSaveBlock1Ptr->trainerTower.bestTime = TRAINER_TOWER_MAX_TIME;
    CloseMenu(sMenu->taskId);
}

static void Task_SetTowerTime(u8 taskId)
{
    gSaveBlock1Ptr->trainerTower.bestTime = 0;
    CloseMenu(sMenu->taskId);
}

static void Task_ToggleDeoxysStats(u8 taskId)
{
    gDebugBattleFlags ^= BATTLE_DEBUG_NORMAL_DEOXYS_STATS;
    if (gDebugBattleFlags & BATTLE_DEBUG_NORMAL_DEOXYS_STATS)
        PlaySE(SE_DING_DONG);
    else
        PlaySE(SE_BOO);
    CloseMenu(sMenu->taskId);
}

static void Task_WriteEReaderTrainer(u8 taskId)
{
    u32 trainerId = T1_READ_32(gSaveBlock2Ptr->playerTrainerId);

    Debug_CreateEReaderTrainer(&gSaveBlock2Ptr->battleTower.ereaderTrainer, gSaveBlock2Ptr->playerName, trainerId);
    CloseMenu(sMenu->taskId);
}
#endif
