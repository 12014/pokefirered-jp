#include "global.h"

#if DEBUG
#include "gflib.h"
#include "coins.h"
#include "debug.h"
#include "event_data.h"
#include "event_object_lock.h"
#include "fame_checker.h"
#include "field_fadetransition.h"
#include "field_message_box.h"
#include "field_specials.h"
#include "menu.h"
#include "new_menu_helpers.h"
#include "overworld.h"
#include "pokedex.h"
#include "script.h"
#include "task.h"
#include "constants/fame_checker.h"
#include "constants/game_stat.h"
#include "constants/maps.h"
#include "constants/pokedex.h"
#include "constants/songs.h"

EWRAM_DATA bool8 gDebugUseNormalTextColor = FALSE;
static EWRAM_DATA u8 sStatId = 0;
static EWRAM_DATA u8 sStickerId = 0;

static u8 sMenuWindowId;
static u8 sValueWindowId;

static void Task_HandleMain(u8 taskId);
static void RemoveMenuWindow(u8 windowId);
static void ExitMenu(u8 taskId);
static void Task_Rematch(u8 taskId);
static void Task_HandleRematch(u8 taskId);
static void Task_MaxBattery(u8 taskId);
static void Task_MaxCharge(u8 taskId);
static void Task_CloseMenu(u8 taskId);
static void Task_GiveBadge(u8 taskId);
static void Task_WaitForBadgeMessage(u8 taskId);
static void Task_AddCoins(u8 taskId);
static void Task_WaitForCoinMessage(u8 taskId);
static void Task_Fans(u8 taskId);
static void Task_HandleFans(u8 taskId);
static void Task_GainFan(u8 taskId);
static void Task_LoseFan(u8 taskId);
static void Task_WaitForFanMessage(u8 taskId);
static void Task_StartFans(u8 taskId);
static void Task_AdvanceTime(u8 taskId);
static void Task_Records(u8 taskId);
static void Task_HandleRecords(u8 taskId);
static void PrintGameStat(u8 statId);
static void Task_Islands(u8 taskId);
static void Task_HandleIslands(u8 taskId);
static void Task_Warehouse(u8 taskId);
static void Task_RainbowPass(u8 taskId);
static void Task_DottedHole(u8 taskId);
static void Task_MtEmber(u8 taskId);
static void Task_Credits(u8 taskId);
static void Task_CompleteDex(u8 taskId);
static void Task_SixIsland(u8 taskId);
static void Task_Warp(u8 taskId);
static void Task_Stickers(u8 taskId);
static void Task_HandleStickers(u8 taskId);
static void PrintStickerStat(u8 unused);
static void Task_FameChecker(u8 taskId);
static void Task_HandleFameChecker(u8 taskId);
static void Task_OpenFameChecker(u8 taskId);
static void Task_UnlockFameChecker(u8 taskId);
static void Task_ClearFameChecker(u8 taskId);
static void Task_SetBrock(u8 taskId);
static void Task_Other(u8 taskId);
static void Task_HandleOther(u8 taskId);
static void Task_Massage(u8 taskId);
static void Task_WarpLance(u8 taskId);
static void Task_WarpBerryForest(u8 taskId);
static void Task_Resort(u8 taskId);
static void Task_Friendship(u8 taskId);
static void Task_SetHP(u8 taskId);
static void Task_RenewableItems(u8 taskId);
static void Task_ToggleTextColor(u8 taskId);
static void Task_RevealMap(u8 taskId);

static const struct WindowTemplate sMenuWindow = { 0, 1, 1, 11, 18, 15, 8 };
static const struct WindowTemplate sValueWindow = { 0, 14, 1, 5, 4, 15, 206 };

const u8 gDebugText_TooManyObjectEvents[] = _("16たい OBJが そんざいします\nはいち へんこう または しせんを\pへんこう してください！");
static const u8 sText_Unused[] = _("アイウエオカキ");
static const u8 sText_Rematch[] = _("さいせん");
static const u8 sText_GiveBadge[] = _("バッチセット");
static const u8 sText_AddCoins[] = _("コインふやす");
static const u8 sText_Fans[] = _("ファン");
static const u8 sText_Records[] = _("レコード");
static const u8 sText_Islands[] = _("ナナシマ");
static const u8 sText_Stickers[] = _("じまんシール");
static const u8 sText_FameChecker[] = _("Vチェッカー");
static const u8 sText_Other[] = _("そのた");

static const struct MenuAction sMainItems[] =
{
    { sText_Rematch,             {.void_u8 = Task_Rematch} },
    { sText_GiveBadge,           {.void_u8 = Task_GiveBadge} },
    { sText_AddCoins,            {.void_u8 = Task_AddCoins} },
    { sText_Fans,                {.void_u8 = Task_Fans} },
    { sText_Records,             {.void_u8 = Task_Records} },
    { sText_Islands,             {.void_u8 = Task_Islands} },
    { sText_Stickers,            {.void_u8 = Task_Stickers} },
    { sText_FameChecker,         {.void_u8 = Task_FameChecker} },
    { sText_Other,               {.void_u8 = Task_Other} },
};

static const u8 sText_MaxBattery[] = _("バッテリーMAX");
static const u8 sText_MaxCharge[] = _("クリアーMAX");
static const u8 sText_ShowCurrentBattery[] = _("いまバッテリー");
static const u8 sText_ShowCurrentCharge[] = _("いまクリアー ");

static const struct MenuAction sRematchItems[] =
{
    { sText_MaxBattery,          {.void_u8 = Task_MaxBattery} },
    { sText_MaxCharge,           {.void_u8 = Task_MaxCharge} },
    { sText_ShowCurrentBattery,  {.void_u8 = Task_CloseMenu} },
    { sText_ShowCurrentCharge,   {.void_u8 = Task_CloseMenu} },
};

static const u8 sText_Badge[] = _("{STR_VAR_1}つめの バッチを\nセットしました");
static const u8 sText_Coins[] = _("コインを 1000まい\nついか しました");
static const u8 sText_Fan1[] = _("1ばんの GIRL");
static const u8 sText_Fan2[] = _("2ばんの BOY");
static const u8 sText_Fan3[] = _("3ばんの GENTL");
static const u8 sText_Fan4[] = _("4ばんの OJYOU");
static const u8 sText_Fan5[] = _("5ばんの YOUNG");
static const u8 sText_Fan6[] = _("6ばんの MIDDL");
static const u8 sText_Fan7[] = _("7ばんの WOMAN");
static const u8 sText_Fan8[] = _("8ばんの FIGHT");

static const u8 *const sFanNames[] =
{
    sText_Fan1,
    sText_Fan2,
    sText_Fan3,
    sText_Fan4,
    sText_Fan5,
    sText_Fan6,
    sText_Fan7,
    sText_Fan8,
};

static const u8 sText_GainFan[] = _("ファン ふやす");
static const u8 sText_LoseFan[] = _("ファン へらす");
static const u8 sText_GainedFan[] = _("{STR_VAR_1}が {PLAYER}の\nファンに なりました！");
static const u8 sText_LostFan[] = _("{STR_VAR_1}が {PLAYER}の\nファンを やめました！");
static const u8 sText_StartFans[] = _("ファン スタート");
static const u8 sText_AdvanceTime[] = _("ゲームじかんプラス");

static const struct MenuAction sFansItems[] =
{
    { sText_GainFan,             {.void_u8 = Task_GainFan} },
    { sText_LoseFan,             {.void_u8 = Task_LoseFan} },
    { sText_StartFans,           {.void_u8 = Task_StartFans} },
    { sText_AdvanceTime,         {.void_u8 = Task_AdvanceTime} },
};

static const u8 sText_Warehouse[] = _("そうこ");
static const u8 sText_RainbowPass[] = _("レインボーチケット");
static const u8 sText_DottedHole[] = _("てんのあな");
static const u8 sText_MtEmber[] = _("かざん");
static const u8 sText_Credits[] = _("エンディング");
static const u8 sText_CompleteDex[] = _("ずかん かんせい");
static const u8 sText_SixIsland[] = _("T018");

static const struct MenuAction sIslandsItems[] =
{
    { sText_Warehouse,           {.void_u8 = Task_Warehouse} },
    { sText_RainbowPass,         {.void_u8 = Task_RainbowPass} },
    { sText_DottedHole,          {.void_u8 = Task_DottedHole} },
    { sText_MtEmber,             {.void_u8 = Task_MtEmber} },
    { sText_Credits,             {.void_u8 = Task_Credits} },
    { sText_CompleteDex,         {.void_u8 = Task_CompleteDex} },
    { sText_SixIsland,           {.void_u8 = Task_SixIsland} },
};

static const u8 sText_IncreaseRecord[] = _("せんたくした レコードを\nふやします");
static const u8 sText_HallOfFame[] = _("でんどう");
static const u8 sText_Eggs[] = _("タマゴ");
static const u8 sText_Wins[] = _("かち");

static const u8 *const sStickerNames[] = { sText_HallOfFame, sText_Eggs, sText_Wins };
static const u8 sStickerStats[] = { GAME_STAT_ENTERED_HOF, GAME_STAT_HATCHED_EGGS, GAME_STAT_LINK_BATTLE_WINS };
static const u16 sStickerThresholds[][4] =
{
    { 1,  40, 100, 200 },
    { 1, 100, 200, 300 },
    { 1,  20,  50, 100 },
};

static const u8 sText_OpenFameChecker[] = _("よびだし");
static const u8 sText_UnlockFameChecker[] = _("ALL SET");
static const u8 sText_ClearFameChecker[] = _("ALL CLR");
static const u8 sText_SetBrock[] = _("タケシ SET");

static const struct MenuAction sFameCheckerItems[] =
{
    { sText_OpenFameChecker,     {.void_u8 = Task_OpenFameChecker} },
    { sText_UnlockFameChecker,   {.void_u8 = Task_UnlockFameChecker} },
    { sText_ClearFameChecker,    {.void_u8 = Task_ClearFameChecker} },
    { sText_SetBrock,            {.void_u8 = Task_SetBrock} },
};

static const u8 sText_Massage[] = _("けづくろいMAX");
static const u8 sText_WarpLance[] = _("ワタルまえワープ");
static const u8 sText_WarpBerryForest[] = _("マヨまえワープ");
static const u8 sText_Resort[] = _("おじょうさまMAX");
static const u8 sText_Friendship[] = _("せんとうなつきMAX");
static const u8 sText_SetHP[] = _("せんとう ひんし");
static const u8 sText_RenewableItems[] = _("ひょうりゅうMAX");
static const u8 sText_ToggleTextColor[] = _("MSGせいべつ");
static const u8 sText_RevealMap[] = _("ナナシマとうちゃく");

static const struct MenuAction sOtherItems[] =
{
    { sText_Massage,             {.void_u8 = Task_Massage} },
    { sText_WarpLance,           {.void_u8 = Task_WarpLance} },
    { sText_WarpBerryForest,     {.void_u8 = Task_WarpBerryForest} },
    { sText_Resort,              {.void_u8 = Task_Resort} },
    { sText_Friendship,          {.void_u8 = Task_Friendship} },
    { sText_SetHP,               {.void_u8 = Task_SetHP} },
    { sText_RenewableItems,      {.void_u8 = Task_RenewableItems} },
    { sText_ToggleTextColor,     {.void_u8 = Task_ToggleTextColor} },
    { sText_RevealMap,           {.void_u8 = Task_RevealMap} },
};

void DebugMenu_Nohara(void)
{
    CreateTask(Task_HandleMain, 8);
    sMenuWindowId = AddWindow(&sMenuWindow);
    SetStdWindowBorderStyle(sMenuWindowId, FALSE);
    PrintMenuTable(sMenuWindowId, FONT_NORMAL_COPY_1, 16, ARRAY_COUNT(sMainItems), sMainItems);
    InitMenuDefaultCursorHeight(sMenuWindowId, FONT_NORMAL_COPY_1, 0, 0, ARRAY_COUNT(sMainItems), 0);
    PutWindowTilemap(sMenuWindowId);
    CopyWindowToVram(sMenuWindowId, COPYWIN_FULL);
}

static void Task_HandleMain(u8 taskId)
{
    s8 input = Menu_ProcessInput();

    switch (input)
    {
    case MENU_NOTHING_CHOSEN:
        break;
    case MENU_B_PRESSED:
        RemoveMenuWindow(sMenuWindowId);
        ExitMenu(taskId);
        break;
    default:
        gTasks[taskId].func = sMainItems[input].func.void_u8;
        break;
    }
}

static void RemoveMenuWindow(u8 windowId)
{
    ClearStdWindowAndFrameToTransparent(windowId, TRUE);
    RemoveWindow(windowId);
}

static void ExitMenu(u8 taskId)
{
    DestroyTask(taskId);
    ClearPlayerHeldMovementAndUnfreezeObjectEvents();
    UnlockPlayerFieldControls();
}

static void Task_Rematch(u8 taskId)
{
    FillWindowPixelRect(sMenuWindowId, PIXEL_FILL(1), 0, 0, 88, 144);
    PrintMenuTable(sMenuWindowId, FONT_NORMAL_COPY_1, 16, ARRAY_COUNT(sRematchItems), sRematchItems);
    InitMenuDefaultCursorHeight(sMenuWindowId, FONT_NORMAL_COPY_1, 0, 0, ARRAY_COUNT(sRematchItems), 0);
    TV_PrintIntToStringVar(0, gSaveBlock1Ptr->trainerRematchStepCounter & 0xFF);
    AddTextPrinterParameterized(sMenuWindowId, FONT_NORMAL_COPY_1, gStringVar1, 64, 32, 0, NULL);
    TV_PrintIntToStringVar(1, gSaveBlock1Ptr->trainerRematchStepCounter >> 8);
    AddTextPrinterParameterized(sMenuWindowId, FONT_NORMAL_COPY_1, gStringVar2, 64, 48, 0, NULL);
    gTasks[taskId].func = Task_HandleRematch;
}

static void Task_HandleRematch(u8 taskId)
{
    s8 input = Menu_ProcessInput();

    switch (input)
    {
    case MENU_NOTHING_CHOSEN:
        break;
    case MENU_B_PRESSED:
        RemoveMenuWindow(sMenuWindowId);
        ExitMenu(taskId);
        break;
    default:
        gTasks[taskId].func = sRematchItems[input].func.void_u8;
        break;
    }
}

static void Task_MaxBattery(u8 taskId)
{
    VsSeekerSetStepCounterInBagFull();
    RemoveMenuWindow(sMenuWindowId);
    ExitMenu(taskId);
}

static void Task_MaxCharge(u8 taskId)
{
    VsSeekerSetStepCounterFullyCharged();
    RemoveMenuWindow(sMenuWindowId);
    ExitMenu(taskId);
}

static void Task_CloseMenu(u8 taskId)
{
    RemoveMenuWindow(sMenuWindowId);
    ExitMenu(taskId);
}

static void Task_GiveBadge(u8 taskId)
{
    u8 badge = 0;

    if (!FlagGet(FLAG_BADGE01_GET))
    {
        badge = 1;
        FlagSet(FLAG_BADGE01_GET);
    }
    else if (!FlagGet(FLAG_BADGE02_GET))
    {
        badge = 2;
        FlagSet(FLAG_BADGE02_GET);
    }
    else if (!FlagGet(FLAG_BADGE03_GET))
    {
        badge = 3;
        FlagSet(FLAG_BADGE03_GET);
    }
    else if (!FlagGet(FLAG_BADGE04_GET))
    {
        badge = 4;
        FlagSet(FLAG_BADGE04_GET);
    }
    else if (!FlagGet(FLAG_BADGE05_GET))
    {
        badge = 5;
        FlagSet(FLAG_BADGE05_GET);
    }
    else if (!FlagGet(FLAG_BADGE06_GET))
    {
        badge = 6;
        FlagSet(FLAG_BADGE06_GET);
    }
    else if (!FlagGet(FLAG_BADGE07_GET))
    {
        badge = 7;
        FlagSet(FLAG_BADGE07_GET);
    }
    else if (!FlagGet(FLAG_BADGE08_GET))
    {
        badge = 8;
        FlagSet(FLAG_BADGE08_GET);
    }
    RemoveMenuWindow(sMenuWindowId);
    TV_PrintIntToStringVar(0, badge);
    ShowFieldMessage(sText_Badge);
    gTasks[taskId].func = Task_WaitForBadgeMessage;
}

static void Task_WaitForBadgeMessage(u8 taskId)
{
    if (JOY_NEW(A_BUTTON) || JOY_NEW(B_BUTTON))
    {
        HideFieldMessageBox();
        ExitMenu(taskId);
    }
}

static void Task_AddCoins(u8 taskId)
{
    RemoveMenuWindow(sMenuWindowId);
    ShowFieldMessage(sText_Coins);
    AddCoins(1000);
    gTasks[taskId].func = Task_WaitForCoinMessage;
}

static void Task_WaitForCoinMessage(u8 taskId)
{
    if (JOY_NEW(A_BUTTON) || JOY_NEW(B_BUTTON))
    {
        HideFieldMessageBox();
        ExitMenu(taskId);
    }
}

static void Task_Fans(u8 taskId)
{
    FillWindowPixelRect(sMenuWindowId, PIXEL_FILL(1), 0, 0, 88, 144);
    PrintMenuTable(sMenuWindowId, FONT_NORMAL_COPY_1, 16, ARRAY_COUNT(sFansItems), sFansItems);
    InitMenuDefaultCursorHeight(sMenuWindowId, FONT_NORMAL_COPY_1, 0, 0, ARRAY_COUNT(sFansItems), 0);
    gTasks[taskId].func = Task_HandleFans;
}

static void Task_HandleFans(u8 taskId)
{
    s8 input = Menu_ProcessInput();

    switch (input)
    {
    case MENU_NOTHING_CHOSEN:
        break;
    case MENU_B_PRESSED:
        RemoveMenuWindow(sMenuWindowId);
        ExitMenu(taskId);
        break;
    default:
        gTasks[taskId].func = sFansItems[input].func.void_u8;
        break;
    }
}

static void Task_GainFan(u8 taskId)
{
    u8 fan = PlayerGainRandomTrainerFan((struct TrainerFanClub *)GetVarPointer(VAR_FANCLUB_FAN_COUNTER));

    StringCopy(gStringVar1, sFanNames[fan]);
    ShowFieldMessage(sText_GainedFan);
    RemoveMenuWindow(sMenuWindowId);
    gTasks[taskId].func = Task_WaitForFanMessage;
}

static void Task_LoseFan(u8 taskId)
{
    u8 fan = PlayerLoseRandomTrainerFan((struct TrainerFanClub *)GetVarPointer(VAR_FANCLUB_FAN_COUNTER));

    StringCopy(gStringVar1, sFanNames[fan]);
    ShowFieldMessage(sText_LostFan);
    RemoveMenuWindow(sMenuWindowId);
    gTasks[taskId].func = Task_WaitForFanMessage;
}

static void Task_WaitForFanMessage(u8 taskId)
{
    if (JOY_NEW(A_BUTTON) || JOY_NEW(B_BUTTON))
    {
        HideFieldMessageBox();
        ExitMenu(taskId);
    }
}

static void Task_StartFans(u8 taskId)
{
    Script_UpdateTrainerFanClubGameClear();
    RemoveMenuWindow(sMenuWindowId);
    ExitMenu(taskId);
}

static void Task_AdvanceTime(u8 taskId)
{
    gSaveBlock2Ptr->playTimeHours += 12;
    RemoveMenuWindow(sMenuWindowId);
    ExitMenu(taskId);
}

static void Task_Records(u8 taskId)
{
    sStatId = 0;
    sValueWindowId = AddWindow(&sValueWindow);
    SetStdWindowBorderStyle(sValueWindowId, FALSE);
    TV_PrintIntToStringVar(0, 0);
    AddTextPrinterParameterized(sValueWindowId, FONT_NORMAL_COPY_1, gStringVar1, 0, 0, TEXT_SKIP_DRAW, NULL);
    PrintGameStat(0);
    PutWindowTilemap(sValueWindowId);
    CopyWindowToVram(sValueWindowId, COPYWIN_FULL);
    gTasks[taskId].func = Task_HandleRecords;
}

static void Task_HandleRecords(u8 taskId)
{
    bool8 redraw = FALSE;

    if (JOY_REPT(DPAD_UP | DPAD_RIGHT))
    {
        if (++sStatId == NUM_USED_GAME_STATS)
            sStatId = 0;
        PlaySE(SE_SELECT);
        redraw = TRUE;
    }
    if (JOY_REPT(DPAD_DOWN | DPAD_LEFT))
    {
        if (sStatId == 0)
            sStatId = NUM_USED_GAME_STATS;
        sStatId--;
        PlaySE(SE_SELECT);
        redraw = TRUE;
    }
    if (JOY_REPT(A_BUTTON))
    {
        IncrementGameStat(sStatId);
        PlaySE(SE_SELECT);
        redraw = TRUE;
    }
    if (redraw)
    {
        FillWindowPixelRect(sValueWindowId, PIXEL_FILL(1), 0, 0, 40, 32);
        TV_PrintIntToStringVar(0, sStatId);
        AddTextPrinterParameterized(sValueWindowId, FONT_NORMAL_COPY_1, gStringVar1, 0, 0, 0, NULL);
        PrintGameStat(sStatId);
    }
    if (JOY_NEW(B_BUTTON))
    {
        RemoveMenuWindow(sMenuWindowId);
        RemoveMenuWindow(sValueWindowId);
        HideFieldMessageBox();
        ExitMenu(taskId);
    }
}

static void PrintGameStat(u8 statId)
{
    TV_PrintIntToStringVar(0, GetGameStat(statId));
    AddTextPrinterParameterized(sValueWindowId, FONT_NORMAL_COPY_1, gStringVar1, 0, 16, 0, NULL);
}

static void Task_Islands(u8 taskId)
{
    FillWindowPixelRect(sMenuWindowId, PIXEL_FILL(1), 0, 0, 88, 144);
    PrintMenuTable(sMenuWindowId, FONT_NORMAL_COPY_1, 16, ARRAY_COUNT(sIslandsItems), sIslandsItems);
    InitMenuDefaultCursorHeight(sMenuWindowId, FONT_NORMAL_COPY_1, 0, 0, ARRAY_COUNT(sIslandsItems), 0);
    gTasks[taskId].func = Task_HandleIslands;
}

static void Task_HandleIslands(u8 taskId)
{
    s8 input = Menu_ProcessInput();

    switch (input)
    {
    case MENU_NOTHING_CHOSEN:
        break;
    case MENU_B_PRESSED:
        RemoveMenuWindow(sMenuWindowId);
        ExitMenu(taskId);
        break;
    default:
        gTasks[taskId].func = sIslandsItems[input].func.void_u8;
        break;
    }
}

static void Task_Warehouse(u8 taskId)
{
    gTasks[taskId].data[1] = MAP_GROUP(FIVE_ISLAND_ROCKET_WAREHOUSE);
    gTasks[taskId].data[0] = MAP_NUM(FIVE_ISLAND_ROCKET_WAREHOUSE);
    gTasks[taskId].func = Task_Warp;
}

static void Task_RainbowPass(u8 taskId)
{
    VarSet(VAR_MAP_SCENE_VERMILION_CITY, 3);
    VarSet(VAR_MAP_SCENE_ONE_ISLAND_POKEMON_CENTER_1F, 5);
    VarSet(VAR_MAP_SCENE_CINNABAR_ISLAND, 4);
    RemoveMenuWindow(sMenuWindowId);
    ExitMenu(taskId);
}

static void Task_DottedHole(u8 taskId)
{
    gTasks[taskId].data[1] = MAP_GROUP(SIX_ISLAND_DOTTED_HOLE_1F);
    gTasks[taskId].data[0] = MAP_NUM(SIX_ISLAND_DOTTED_HOLE_1F);
    gTasks[taskId].func = Task_Warp;
}

static void Task_MtEmber(u8 taskId)
{
    gTasks[taskId].data[1] = MAP_GROUP(MT_EMBER_RUBY_PATH_B3F);
    gTasks[taskId].data[0] = MAP_NUM(MT_EMBER_RUBY_PATH_B3F);
    gTasks[taskId].func = Task_Warp;
}

static void Task_Credits(u8 taskId)
{
    SetWarpsToRollCredits();
    RemoveMenuWindow(sMenuWindowId);
    ExitMenu(taskId);
}

static void Task_CompleteDex(u8 taskId)
{
    u16 i;

    for (i = 0; i < JOHTO_DEX_COUNT; i++)
    {
        switch (i + 1)
        {
        case NATIONAL_DEX_MEW:
        case NATIONAL_DEX_LUGIA:
        case NATIONAL_DEX_HO_OH:
        case NATIONAL_DEX_CELEBI:
            break;
        default:
            GetSetPokedexFlag(i + 1, FLAG_SET_CAUGHT);
            break;
        }
        GetSetPokedexFlag(i + 1, FLAG_SET_SEEN);
    }
    for (i = JOHTO_DEX_COUNT; i < NATIONAL_DEX_RAYQUAZA; i++)
    {
        switch (i + 1)
        {
        case SPECIES_JIRACHI:
        case SPECIES_DEOXYS:
            break;
        default:
            GetSetPokedexFlag(i + 1, FLAG_SET_CAUGHT);
            break;
        }
        GetSetPokedexFlag(i + 1, FLAG_SET_SEEN);
    }
    RemoveMenuWindow(sMenuWindowId);
    ExitMenu(taskId);
}

static void Task_SixIsland(u8 taskId)
{
    gTasks[taskId].data[1] = MAP_GROUP(SIX_ISLAND);
    gTasks[taskId].data[0] = MAP_NUM(SIX_ISLAND);
    gTasks[taskId].func = Task_Warp;
}

static void Task_Warp(u8 taskId)
{
    SetWarpDestination(gTasks[taskId].data[1], gTasks[taskId].data[0], -1, -1, -1);
    DoWarp();
    RemoveMenuWindow(sMenuWindowId);
    ExitMenu(taskId);
}

static void Task_Stickers(u8 taskId)
{
    sStickerId = 0;
    sValueWindowId = AddWindow(&sValueWindow);
    SetStdWindowBorderStyle(sValueWindowId, FALSE);
    AddTextPrinterParameterized(sValueWindowId, FONT_NORMAL_COPY_1, sStickerNames[0], 0, 0, TEXT_SKIP_DRAW, NULL);
    PrintStickerStat(sStickerId);
    PutWindowTilemap(sValueWindowId);
    CopyWindowToVram(sValueWindowId, COPYWIN_FULL);
    ShowFieldMessage(sText_IncreaseRecord);
    gTasks[taskId].func = Task_HandleStickers;
}

static void Task_HandleStickers(u8 taskId)
{
    bool8 redraw = FALSE;
    u8 i = 0;

    if (JOY_NEW(DPAD_UP | DPAD_RIGHT))
    {
        if (++sStickerId == ARRAY_COUNT(sStickerStats))
            sStickerId = 0;
        PlaySE(SE_SELECT);
        redraw = TRUE;
    }
    if (JOY_NEW(DPAD_DOWN | DPAD_LEFT))
    {
        if (sStickerId == 0)
            sStickerId = ARRAY_COUNT(sStickerStats);
        sStickerId--;
        PlaySE(SE_SELECT);
        redraw = TRUE;
    }
    if (redraw)
    {
        FillWindowPixelRect(sValueWindowId, PIXEL_FILL(1), 0, 0, 40, 32);
        AddTextPrinterParameterized(sValueWindowId, FONT_NORMAL_COPY_1, sStickerNames[sStickerId], 0, 0, 0, NULL);
        PrintStickerStat(i);
    }
    if (JOY_NEW(A_BUTTON))
    {
        for (i = 0; i < ARRAY_COUNT(sStickerThresholds[0]); i++)
        {
            if (GetGameStat(sStickerStats[sStickerId]) < sStickerThresholds[sStickerId][i])
            {
                SetGameStat(sStickerStats[sStickerId], sStickerThresholds[sStickerId][i]);
                PlaySE(SE_RS_SHOP);
                PrintStickerStat(i);
                break;
            }
        }
    }
    else if (JOY_NEW(B_BUTTON))
    {
        RemoveMenuWindow(sMenuWindowId);
        RemoveMenuWindow(sValueWindowId);
        HideFieldMessageBox();
        ExitMenu(taskId);
    }
}

static void PrintStickerStat(u8 unused)
{
    TV_PrintIntToStringVar(0, GetGameStat(sStickerStats[sStickerId]));
    AddTextPrinterParameterized(sValueWindowId, FONT_NORMAL_COPY_1, gStringVar1, 0, 16, 0, NULL);
}

static void Task_FameChecker(u8 taskId)
{
    FillWindowPixelRect(sMenuWindowId, PIXEL_FILL(1), 0, 0, 88, 144);
    PrintMenuTable(sMenuWindowId, FONT_NORMAL_COPY_1, 16, ARRAY_COUNT(sFameCheckerItems), sFameCheckerItems);
    InitMenuDefaultCursorHeight(sMenuWindowId, FONT_NORMAL_COPY_1, 0, 0, ARRAY_COUNT(sFameCheckerItems), 0);
    gTasks[taskId].func = Task_HandleFameChecker;
}

static void Task_HandleFameChecker(u8 taskId)
{
    s8 input = Menu_ProcessInput();

    switch (input)
    {
    case MENU_NOTHING_CHOSEN:
        break;
    case MENU_B_PRESSED:
        RemoveMenuWindow(sMenuWindowId);
        ExitMenu(taskId);
        break;
    default:
        gTasks[taskId].func = sFameCheckerItems[input].func.void_u8;
        break;
    }
}

static void Task_OpenFameChecker(u8 taskId)
{
    RemoveMenuWindow(sMenuWindowId);
    ExitMenu(taskId);
    UseFameChecker(CB2_ReturnToField);
}

static void Task_UnlockFameChecker(u8 taskId)
{
    FullyUnlockFameChecker();
    RemoveMenuWindow(sMenuWindowId);
    ExitMenu(taskId);
}

static void Task_ClearFameChecker(u8 taskId)
{
    ResetFameChecker();
    RemoveMenuWindow(sMenuWindowId);
    ExitMenu(taskId);
}

static void Task_SetBrock(u8 taskId)
{
    u8 i;

    gSpecialVar_0x8004 = FAMECHECKER_BROCK;
    for (i = 0; i < 6; i++)
    {
        gSpecialVar_0x8005 = i;
        SetFlavorTextFlagFromSpecialVars();
    }
    gSpecialVar_0x8005 = 2;
    UpdatePickStateFromSpecialVar8005();
    RemoveMenuWindow(sMenuWindowId);
    ExitMenu(taskId);
}

static void Task_Other(u8 taskId)
{
    FillWindowPixelRect(sMenuWindowId, PIXEL_FILL(1), 0, 0, 88, 144);
    PrintMenuTable(sMenuWindowId, FONT_NORMAL_COPY_1, 16, ARRAY_COUNT(sOtherItems), sOtherItems);
    InitMenuDefaultCursorHeight(sMenuWindowId, FONT_NORMAL_COPY_1, 0, 0, ARRAY_COUNT(sOtherItems), 0);
    gTasks[taskId].func = Task_HandleOther;
}

static void Task_HandleOther(u8 taskId)
{
    s8 input = Menu_ProcessInput();

    switch (input)
    {
    case MENU_NOTHING_CHOSEN:
        break;
    case MENU_B_PRESSED:
        RemoveMenuWindow(sMenuWindowId);
        ExitMenu(taskId);
        break;
    default:
        gTasks[taskId].func = sOtherItems[input].func.void_u8;
        break;
    }
}

static void Task_Massage(u8 taskId)
{
    VarSet(VAR_MASSAGE_COOLDOWN_STEP_COUNTER, 500);
    RemoveMenuWindow(sMenuWindowId);
    ExitMenu(taskId);
}

static void Task_WarpLance(u8 taskId)
{
    SetWarpDestination(MAP(POKEMON_LEAGUE_LANCES_ROOM), -1, 7, 3);
    DoWarp();
    RemoveMenuWindow(sMenuWindowId);
    ExitMenu(taskId);
}

static void Task_WarpBerryForest(u8 taskId)
{
    SetWarpDestination(MAP(THREE_ISLAND_BERRY_FOREST), -1, 4, 7);
    DoWarp();
    RemoveMenuWindow(sMenuWindowId);
    ExitMenu(taskId);
}

static void Task_Resort(u8 taskId)
{
    VarSet(VAR_RESORT_GOREGEOUS_STEP_COUNTER, 250);
    RemoveMenuWindow(sMenuWindowId);
    ExitMenu(taskId);
}

static void Task_Friendship(u8 taskId)
{
    u32 friendship = 255;

    SetMonData(&gPlayerParty[GetLeadMonIndex()], MON_DATA_FRIENDSHIP, &friendship);
    RemoveMenuWindow(sMenuWindowId);
    ExitMenu(taskId);
}

static void Task_SetHP(u8 taskId)
{
    u32 hp = 1;

    SetMonData(&gPlayerParty[GetLeadMonIndex()], MON_DATA_HP, &hp);
    RemoveMenuWindow(sMenuWindowId);
    ExitMenu(taskId);
}

static void Task_RenewableItems(u8 taskId)
{
    VarSet(VAR_RENEWABLE_ITEM_STEP_COUNTER, 1500);
    RemoveMenuWindow(sMenuWindowId);
    ExitMenu(taskId);
}

static void Task_ToggleTextColor(u8 taskId)
{
    gDebugUseNormalTextColor ^= 1;
    RemoveMenuWindow(sMenuWindowId);
    ExitMenu(taskId);
}

static void Task_RevealMap(u8 taskId)
{
    u8 i;

    for (i = 0; i <= FLAG_WORLD_MAP_BIRTH_ISLAND_EXTERIOR - FLAG_WORLD_MAP_PALLET_TOWN; i++)
        FlagSet(FLAG_WORLD_MAP_PALLET_TOWN + i);
    RemoveMenuWindow(sMenuWindowId);
    ExitMenu(taskId);
}
#endif
