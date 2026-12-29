#include "global.h"

#if DEBUG
#include "gflib.h"
#include "debug.h"
#include "event_data.h"
#include "menu.h"
#include "naming_screen.h"
#include "new_menu_helpers.h"
#include "overworld.h"
#include "region_map.h"
#include "script.h"
#include "task.h"
#include "trainer_card.h"
#include "constants/songs.h"

struct GotoDebugMenu
{
    u8 windowId;
    u8 unk1;
    u8 taskId;
    u8 unk3;
    u8 state;
    u8 selection;
    u8 unk6[0x402];
};

static EWRAM_DATA struct GotoDebugMenu *sGotoDebugMenu = NULL;

static void ShowTrainerCardFRLG(void);
static void ShowTrainerCardRS(void);
static void ShowTownMap(void);
static void ShowFlyMap(void);
static void ResetBerryPickingResults(void);
static void SetMapFlags(void);
static void ClearMapFlags(void);
static void ClearEventMapFlags(void);
static void Task_RunGotoMenuAction(u8 taskId);
static void Task_GotoMenuInput(u8 taskId);
static void CloseGotoMenu(u8 taskId);

ALIGNED(4) static const u8 sText_ChangeName[] = _("なまえへんこう");
ALIGNED(4) static const u8 sText_TrainerCardFRLG[] = _("ともだちカード FRLG");
ALIGNED(4) static const u8 sText_TrainerCardRS[] = _("ともだちカード ルビサファ");
ALIGNED(4) static const u8 sText_TownMap[] = _("タウンMAP");
ALIGNED(4) static const u8 sText_FlyMap[] = _("こうしきそらをとぶ");
ALIGNED(4) static const u8 sText_ResetBerryPicking[] = _("きのみどり スコア 0くりあ");
ALIGNED(4) static const u8 sText_SetMapFlags[] = _("MAPフラグ ぜんぶON");
ALIGNED(4) static const u8 sText_ClearMapFlags[] = _("MAPフラグ しょきか");
ALIGNED(4) static const u8 sText_ClearEventMapFlags[] = _("イベントMAPわすれ");

static const struct MenuAction sGotoMenuItems[] =
{
    { sText_TownMap,            {.void_void = ShowTownMap} },
    { sText_FlyMap,             {.void_void = ShowFlyMap} },
    { sText_TrainerCardFRLG,    {.void_void = ShowTrainerCardFRLG} },
    { sText_TrainerCardRS,      {.void_void = ShowTrainerCardRS} },
    { sText_ChangeName,         {.void_void = Debug_NamingScreenPlayer} },
    { sText_ResetBerryPicking,  {.void_void = ResetBerryPickingResults} },
    { sText_SetMapFlags,        {.void_void = SetMapFlags} },
    { sText_ClearMapFlags,      {.void_void = ClearMapFlags} },
    { sText_ClearEventMapFlags, {.void_void = ClearEventMapFlags} },
};

static const bool8 sGotoMenuNeedsFade[] =
{
    TRUE, TRUE, TRUE, TRUE, TRUE, FALSE, FALSE, FALSE, FALSE
};

static const struct WindowTemplate sGotoMenuWindows[] =
{
    { 0, 1, 1, 15, 18, 15, 1 },
    DUMMY_WIN_TEMPLATE
};

static const u8 sWindowPadding[4] = {0x70, 0x00, 0x00, 0x00};

static void ShowTrainerCardFRLG(void)
{
    Debug_ShowLinkTrainerCardFRLG(CB2_ReturnToFieldWithOpenMenu);
}

static void ShowTrainerCardRS(void)
{
    Debug_ShowLinkTrainerCardRS(CB2_ReturnToFieldWithOpenMenu);
}

static void ShowTownMap(void)
{
    InitRegionMapWithExitCB(REGIONMAP_TYPE_NORMAL, CB2_ReturnToField);
}

static void ShowFlyMap(void)
{
    CB2_OpenFlyMap();
}

static void ResetBerryPickingResults(void)
{
    gSaveBlock2Ptr->berryPick.bestScore = 0;
    gSaveBlock2Ptr->berryPick.berriesPicked = 0;
    gSaveBlock2Ptr->berryPick.berriesPickedInRow = 0;
    PlaySE(SE_SAVE);
}

static void SetMapFlags(void)
{
    s32 i;

    for (i = FLAG_WORLD_MAP_PALLET_TOWN; i <= FLAG_WORLD_MAP_BIRTH_ISLAND_EXTERIOR; i++)
        FlagSet(i);
    FlagSet(FLAG_SYS_SEVII_MAP_123);
    FlagSet(FLAG_SYS_SEVII_MAP_4567);
    PlaySE(SE_SAVE);
}

static void ClearMapFlags(void)
{
    s32 i;

    for (i = FLAG_WORLD_MAP_PALLET_TOWN; i <= FLAG_WORLD_MAP_BIRTH_ISLAND_EXTERIOR; i++)
        FlagClear(i);
    FlagClear(FLAG_SYS_SEVII_MAP_123);
    FlagClear(FLAG_SYS_SEVII_MAP_4567);
    PlaySE(SE_SAVE);
}

static void ClearEventMapFlags(void)
{
    FlagClear(FLAG_WORLD_MAP_BIRTH_ISLAND_EXTERIOR);
    FlagClear(FLAG_WORLD_MAP_NAVEL_ROCK_EXTERIOR);
    PlaySE(SE_SAVE);
}

void DebugMenu_Goto(void)
{
    sGotoDebugMenu = AllocZeroed(sizeof(*sGotoDebugMenu));
    sGotoDebugMenu->unk1 = 0;
    sGotoDebugMenu->taskId = CreateTask(Task_GotoMenuInput, 0xFF);
    sGotoDebugMenu->windowId = AddWindow(sGotoMenuWindows);
    SetStdWindowBorderStyle(sGotoDebugMenu->windowId, FALSE);
    PrintMenuTable(sGotoDebugMenu->windowId, FONT_SMALL, 12, ARRAY_COUNT(sGotoMenuItems), sGotoMenuItems);
    InitMenuDefaultCursorHeight(sGotoDebugMenu->windowId, FONT_SMALL, 0, 0, ARRAY_COUNT(sGotoMenuItems), 0);
    PutWindowTilemap(sGotoDebugMenu->windowId);
    CopyWindowToVram(sGotoDebugMenu->windowId, COPYWIN_FULL);
}

static void Task_RunGotoMenuAction(u8 taskId)
{
    switch (sGotoDebugMenu->state)
    {
    case 0:
        if (!sGotoMenuNeedsFade[sGotoDebugMenu->selection])
        {
            CloseGotoMenu(taskId);
            sGotoMenuItems[sGotoDebugMenu->selection].func.void_void();
            FREE_AND_SET_NULL(sGotoDebugMenu);
        }
        else
        {
            BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
            sGotoDebugMenu->state++;
        }
        break;
    case 1:
        if (!gPaletteFade.active)
            sGotoDebugMenu->state = 2;
        break;
    case 2:
    default:
        CloseGotoMenu(taskId);
        SetMainCallback2(sGotoMenuItems[sGotoDebugMenu->selection].func.void_void);
        FREE_AND_SET_NULL(sGotoDebugMenu);
        break;
    }
}

static void Task_GotoMenuInput(u8 taskId)
{
    s8 input = Menu_ProcessInput();

    switch (input)
    {
    case MENU_NOTHING_CHOSEN:
        break;
    case MENU_B_PRESSED:
        CloseGotoMenu(taskId);
        FREE_AND_SET_NULL(sGotoDebugMenu);
        break;
    default:
        sGotoDebugMenu->selection = input;
        gTasks[taskId].func = Task_RunGotoMenuAction;
        break;
    }
}

static void CloseGotoMenu(u8 taskId)
{
    ClearStdWindowAndFrameToTransparent(sGotoDebugMenu->windowId, TRUE);
    RemoveWindow(sGotoDebugMenu->windowId);
    UnlockPlayerFieldControls();
    DestroyTask(taskId);
}
#endif
