#include "global.h"

#if DEBUG
#include "gflib.h"
#include "battle.h"
#include "debug.h"
#include "event_object_lock.h"
#include "item_menu.h"
#include "menu.h"
#include "new_menu_helpers.h"
#include "overworld.h"
#include "party_menu.h"
#include "quest_log.h"
#include "script.h"
#include "task.h"
#include "constants/item_menu.h"
#include "constants/quest_log.h"

static void DrawMenu(u8 taskId);
static void Task_HandleMenuInput(u8 taskId);
static void Task_ShowMessages(u8 taskId);
static void Task_StartRecording(u8 taskId);
static void Task_PlayQuestLog(u8 taskId);
static void Task_ResetQuestLog(u8 taskId);
static void Task_ChooseMons(u8 taskId);

static const u8 sText_PokemonList[] = _("ポケモンリスト");
static const u8 sText_Roamer[] = _("いどうポケモン");
static const u8 sText_MemMsg[] = _("MemMsg");
static const u8 sText_MemSave[] = _("MemSave");
static const u8 sText_MemLoad[] = _("MemLoad");
static const u8 sText_MemInit[] = _("MemInit");
static const u8 sText_FillBag[] = _("どうぐMAX");
static const u8 sText_FillStorage[] = _("ポケMAX");
static const u8 sText_ClearStorage[] = _("ポケDel");

static const struct MenuAction sMenuItems[] =
{
    { sText_MemMsg,       {.void_u8 = Task_ShowMessages} },
    { sText_MemSave,      {.void_u8 = Task_StartRecording} },
    { sText_MemLoad,      {.void_u8 = Task_PlayQuestLog} },
    { sText_MemInit,      {.void_u8 = Task_ResetQuestLog} },
    { sText_PokemonList,  {.void_u8 = Task_ChooseMons} },
    { sText_FillBag,      {.void_u8 = Task_DebugFillBag} },
    { sText_Roamer,       {.void_u8 = Task_DebugRoamerMenu} },
    { sText_FillStorage,  {.void_u8 = Task_DebugFillStorage} },
    { sText_ClearStorage, {.void_u8 = Task_DebugClearStorage} },
};

static const struct WindowTemplate sMenuWindow = { 0, 1, 1, 9, 18, 15, 8 };

#define tWindowId data[0]

void DebugMenu_Nakamura(void)
{
    u8 taskId = CreateTask(Task_HandleMenuInput, 0);

    gTasks[taskId].tWindowId = AddWindow(&sMenuWindow);
    DrawMenu(taskId);
}

static void DrawMenu(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    SetStdWindowBorderStyle(tWindowId, TRUE);
    PrintMenuTable(tWindowId, FONT_NORMAL_COPY_1, 16, ARRAY_COUNT(sMenuItems), sMenuItems);
    InitMenuDefaultCursorHeight(tWindowId, FONT_NORMAL_COPY_1, 0, 0, ARRAY_COUNT(sMenuItems), 0);
}

static void Task_HandleMenuInput(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    s8 input = Menu_ProcessInput_other();

    switch (input)
    {
    case MENU_NOTHING_CHOSEN:
        break;
    case MENU_B_PRESSED:
        ClearStdWindowAndFrameToTransparent(tWindowId, TRUE);
        RemoveWindow(tWindowId);
        ClearPlayerHeldMovementAndUnfreezeObjectEvents();
        UnlockPlayerFieldControls();
        DestroyTask(taskId);
        break;
    default:
        ClearStdWindowAndFrameToTransparent(tWindowId, TRUE);
        RemoveWindow(tWindowId);
        gTasks[taskId].func = sMenuItems[input].func.void_u8;
        break;
    }
}

#undef tWindowId

static void Task_WaitForBagFade(u8 taskId)
{
    if (!gPaletteFade.active)
    {
        CleanupOverworldWindowsAndTilemaps();
        InitPokedudeBag(ITEMMENULOCATION_TTVSCR_STATUS);
        DestroyTask(taskId);
    }
}

static void UNUSED Task_OpenPokedudeBag(u8 taskId)
{
    BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
    gTasks[taskId].func = Task_WaitForBagFade;
}

static void Task_ShowMessages(u8 taskId)
{
    DebugMenu_QuestLog();
    DestroyTask(taskId);
}

static void Task_StartRecording(u8 taskId)
{
    QL_StartRecordingAction(QL_EVENT_INPUT);
    ClearPlayerHeldMovementAndUnfreezeObjectEvents();
    UnlockPlayerFieldControls();
    DestroyTask(taskId);
}

static void Task_PlayQuestLog(u8 taskId)
{
    Debug_PlayQuestLog();
    ClearPlayerHeldMovementAndUnfreezeObjectEvents();
    UnlockPlayerFieldControls();
    DestroyTask(taskId);
}

static void Task_ResetQuestLog(u8 taskId)
{
    ResetQuestLog();
    ClearPlayerHeldMovementAndUnfreezeObjectEvents();
    UnlockPlayerFieldControls();
    DestroyTask(taskId);
}

static void Task_WaitForPartyFade(u8 taskId)
{
    if (!gPaletteFade.active)
    {
        CleanupOverworldWindowsAndTilemaps();
        InitChooseMonsForBattle(CHOOSE_MONS_FOR_CABLE_CLUB_BATTLE);
        DestroyTask(taskId);
    }
}

static void Task_ChooseMons(u8 taskId)
{
    BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
    gTasks[taskId].func = Task_WaitForPartyFade;
}

static void UNUSED CopyMultiPartnerParty(void)
{
    u8 i;

    memset(gMultiPartnerParty, 0, sizeof(gMultiPartnerParty));
    for (i = 0; i < ARRAY_COUNT(gMultiPartnerParty); i++)
    {
        struct Pokemon *mon = &gPlayerParty[i + 3];

        gMultiPartnerParty[i].species = GetMonData(mon, MON_DATA_SPECIES_OR_EGG);
        if (gMultiPartnerParty[i].species != SPECIES_NONE)
        {
            gMultiPartnerParty[i].level = GetMonData(mon, MON_DATA_LEVEL);
            gMultiPartnerParty[i].hp = GetMonData(mon, MON_DATA_HP);
            gMultiPartnerParty[i].maxhp = GetMonData(mon, MON_DATA_MAX_HP);
            gMultiPartnerParty[i].status = GetMonData(mon, MON_DATA_STATUS);
            gMultiPartnerParty[i].heldItem = GetMonData(mon, MON_DATA_HELD_ITEM);
            gMultiPartnerParty[i].personality = GetMonData(mon, MON_DATA_PERSONALITY);
            gMultiPartnerParty[i].gender = GetMonGender(mon);
            GetMonData(mon, MON_DATA_NICKNAME, gMultiPartnerParty[i].nickname);
        }
    }
}
#endif
