#include "global.h"

#if DEBUG
#include "gflib.h"
#include "cable_club.h"
#include "debug.h"
#include "event_data.h"
#include "event_object_lock.h"
#include "event_object_movement.h"
#include "field_fadetransition.h"
#include "field_player_avatar.h"
#include "fieldmap.h"
#include "help_system.h"
#include "link.h"
#include "list_menu.h"
#include "menu.h"
#include "new_menu_helpers.h"
#include "overworld.h"
#include "pokedex.h"
#include "save_location.h"
#include "script.h"
#include "task.h"
#include "constants/pokedex.h"
#include "constants/songs.h"
#include "constants/species.h"

extern bool8 gDisableMusic;
extern bool8 EnterHallOfFame(void);
extern void DoCredits(void);

static EWRAM_DATA void (*sCallback)(void) = NULL;
static EWRAM_DATA u8 sWindowId = 0;
static EWRAM_DATA u16 sScroll = 0;
static EWRAM_DATA u16 sRow = 0;

static void Task_HandleInput(u8 taskId);
static void RemoveMenu(u8 taskId);
static void OpenScreen(MainCallback cb, u8 taskId);
static void OpenWindow(void (*callback)(void), u8 taskId);
static void Task_RunCallback(u8 taskId);
static void ShowMessage(const u8 *text, u8 taskId);
static void Task_WaitMessage(u8 taskId);
static void CloseMenu(u8 taskId);
static void PrintMapInfo(u8 windowId);

static void WaitForAButton(void)
{
    if (JOY_NEW(A_BUTTON))
        sCallback = NULL;
}

static void Task_UnusedWindow(u8 taskId)
{
    OpenWindow(WaitForAButton, taskId);
}

static void Task_TownMap(u8 taskId)
{
    OpenScreen(CB2_OpenDebugFlyMap, taskId);
}

static void Task_Teleport(u8 taskId)
{
    SetWarpDestinationToLastHealLocation();
    DoWarp();
    CloseMenu(taskId);
}

static void Task_CreateMon(u8 taskId)
{
    OpenScreen(CB2_DebugCreateMon, taskId);
}

static const u8 sText_KantoSet[] = _("カントーのポケモンずかんフラグを\nセットしました");
static const u8 sText_NationalSet[] = _("ぜんこくポケモンずかんフラグを\nセットしました");
static const u8 sText_SpecialSet[] = _("とくしゅなポケモンずかんフラグを\nセットしました");
static const u8 sText_BadgesSet[] = _("バッジフラグを すべてセットしました");
static const u8 sText_GameClearSet[] = _("クリアフラグを セットしました");
static const u8 sText_NationalEnabled[] = _("ぜんこくずかんフラグを セットしました");
static const u8 sText_PncSet[] = _("PNCオープンフラグを セットしました");
static const u8 sText_DexSet[] = _("ずかんフラグ つうしんができるかどうかフラグ\nセットしました");
static const u8 sText_MusicOn[] = _("BGMを ONにしました\nBGMきりかえのさいに ゆうこうに なります");
static const u8 sText_MusicOff[] = _("BGMを OFFにしました");
static const u8 sText_BadEggCreated[] = _("てもちの せんとうの ポケモンを\nダメタマゴに しました");
static const u8 sText_MysteryEnabled[] = _("ふしぎなできごとが つかえるようになりました\nレポートを かいて リセットしてください");
static const u8 sText_LatiasSet[] = _("ラティアスの ずかんフラグを セットしました");

static void Task_Dex1(u8 taskId)
{
    u16 i;

    for (i = 0; i < NATIONAL_DEX_MEWTWO; i++)
    {
        GetSetPokedexFlag(i + 1, FLAG_SET_CAUGHT);
        GetSetPokedexFlag(i + 1, FLAG_SET_SEEN);
    }
    ShowMessage(sText_KantoSet, taskId);
}

static void Task_Dex2(u8 taskId)
{
    u16 i;

    for (i = NATIONAL_DEX_MEW; i < NATIONAL_DEX_TYRANITAR; i++)
    {
        GetSetPokedexFlag(i + 1, FLAG_SET_CAUGHT);
        GetSetPokedexFlag(i + 1, FLAG_SET_SEEN);
    }
    for (i = NATIONAL_DEX_CELEBI; i < NATIONAL_DEX_RAYQUAZA; i++)
    {
        GetSetPokedexFlag(i + 1, FLAG_SET_CAUGHT);
        GetSetPokedexFlag(i + 1, FLAG_SET_SEEN);
    }
    ShowMessage(sText_NationalSet, taskId);
}

static void Task_Dex3(u8 taskId)
{
    GetSetPokedexFlag(SpeciesToNationalPokedexNum(SPECIES_MEW), FLAG_SET_CAUGHT);
    GetSetPokedexFlag(SpeciesToNationalPokedexNum(SPECIES_MEW), FLAG_SET_SEEN);
    GetSetPokedexFlag(SpeciesToNationalPokedexNum(SPECIES_LUGIA), FLAG_SET_CAUGHT);
    GetSetPokedexFlag(SpeciesToNationalPokedexNum(SPECIES_LUGIA), FLAG_SET_SEEN);
    GetSetPokedexFlag(SpeciesToNationalPokedexNum(SPECIES_HO_OH), FLAG_SET_CAUGHT);
    GetSetPokedexFlag(SpeciesToNationalPokedexNum(SPECIES_HO_OH), FLAG_SET_SEEN);
    GetSetPokedexFlag(SpeciesToNationalPokedexNum(SPECIES_CELEBI), FLAG_SET_CAUGHT);
    GetSetPokedexFlag(SpeciesToNationalPokedexNum(SPECIES_CELEBI), FLAG_SET_SEEN);
    GetSetPokedexFlag(SpeciesToNationalPokedexNum(SPECIES_JIRACHI), FLAG_SET_CAUGHT);
    GetSetPokedexFlag(SpeciesToNationalPokedexNum(SPECIES_JIRACHI), FLAG_SET_SEEN);
    GetSetPokedexFlag(SpeciesToNationalPokedexNum(SPECIES_DEOXYS), FLAG_SET_CAUGHT);
    GetSetPokedexFlag(SpeciesToNationalPokedexNum(SPECIES_DEOXYS), FLAG_SET_SEEN);
    ShowMessage(sText_SpecialSet, taskId);
}

static void Task_Badges(u8 taskId)
{
    FlagSet(FLAG_BADGE01_GET);
    FlagSet(FLAG_BADGE02_GET);
    FlagSet(FLAG_BADGE03_GET);
    FlagSet(FLAG_BADGE04_GET);
    FlagSet(FLAG_BADGE05_GET);
    FlagSet(FLAG_BADGE06_GET);
    FlagSet(FLAG_BADGE07_GET);
    FlagSet(FLAG_BADGE08_GET);
    ShowMessage(sText_BadgesSet, taskId);
}

static void Task_GameClear(u8 taskId)
{
    FlagSet(FLAG_SYS_GAME_CLEAR);
    ShowMessage(sText_GameClearSet, taskId);
}

static void Task_HallOfFame(u8 taskId)
{
    gSpecialVar_0x8004 = 0x1234;
    gSpecialVar_0x8005 = 0x5678;
    OpenScreen((MainCallback)EnterHallOfFame, taskId);
}

static void Task_NationalDex(u8 taskId)
{
    EnableNationalPokedex();
    ShowMessage(sText_NationalEnabled, taskId);
}

static void Task_Pnc(u8 taskId)
{
    SetPostgameFlags();
    FlagSet(FLAG_SYS_CAN_LINK_WITH_RS);
    ShowMessage(sText_PncSet, taskId);
}

static void Task_Pokedex(u8 taskId)
{
    SetUnlockedPokedexFlags();
    FlagSet(FLAG_SYS_POKEDEX_GET);
    ShowMessage(sText_DexSet, taskId);
}

static void Task_Encounter(u8 taskId)
{
    RemoveMenu(taskId);
    DestroyTask(taskId);
    DebugMenu_ControlEncounter();
}

static void Task_Music(u8 taskId)
{
    gDisableMusic ^= 1;
    if (gDisableMusic)
    {
        PlayBGM(MUS_DUMMY);
        ShowMessage(sText_MusicOff, taskId);
    }
    else
    {
        ShowMessage(sText_MusicOn, taskId);
    }
}

static void Task_MonGraphics(u8 taskId)
{
    OpenScreen(CB2_DebugMonGraphics, taskId);
}

static void Task_TrainerGraphics(u8 taskId)
{
    OpenScreen(CB2_DebugTrainerGraphics, taskId);
}

static void Task_Party(u8 taskId)
{
    RemoveMenu(taskId);
    DestroyTask(taskId);
    CreateTask(Task_DebugEditParty, 0);
}

static void Task_BadEgg(u8 taskId)
{
    gPlayerParty[0].box.personality++;
    ShowMessage(sText_BadEggCreated, taskId);
}

static void Task_GiveItem(u8 taskId)
{
    RemoveMenu(taskId);
    DestroyTask(taskId);
    DebugMenu_GiveItem();
}

static void Task_FieldMoves(u8 taskId)
{
    RemoveMenu(taskId);
    DestroyTask(taskId);
    DebugMenu_FieldMoves();
}

static void Task_Berries(u8 taskId)
{
    RemoveMenu(taskId);
    DestroyTask(taskId);
    Debug_GiveBerries();
}

static void Task_TMs(u8 taskId)
{
    RemoveMenu(taskId);
    DestroyTask(taskId);
    Debug_GiveTMsAndHMs();
}

static void Task_ItemIcons(u8 taskId)
{
    RemoveMenu(taskId);
    DestroyTask(taskId);
    DebugMenu_ItemIcons();
}

static void Task_MysteryGift(u8 taskId)
{
    EnableMysteryGift();
    ShowMessage(sText_MysteryEnabled, taskId);
}

static void Task_RandomTest(u8 taskId)
{
    RemoveMenu(taskId);
    DestroyTask(taskId);
    DebugMenu_RandomTest();
}

static void Task_Nakamura(u8 taskId)
{
    RemoveMenu(taskId);
    DestroyTask(taskId);
    DebugMenu_Nakamura();
}

static void Task_Taya(u8 taskId)
{
    RemoveMenu(taskId);
    DestroyTask(taskId);
    DebugMenu_Taya();
}

static void Task_Iwasawa(u8 taskId)
{
    RemoveMenu(taskId);
    DestroyTask(taskId);
    DebugMenu_Iwasawa();
}

static void Task_Nohara(u8 taskId)
{
    RemoveMenu(taskId);
    DestroyTask(taskId);
    DebugMenu_Nohara();
}

static void Task_Mori(u8 taskId)
{
    RemoveMenu(taskId);
    DestroyTask(taskId);
    Debug_OpenTestMenu();
}

static void Task_Goto(u8 taskId)
{
    RemoveMenu(taskId);
    DestroyTask(taskId);
    DebugMenu_Goto();
}

static void Task_Watanabe(u8 taskId)
{
    RemoveMenu(taskId);
    DestroyTask(taskId);
    SetMainCallback2(DoCredits);
}

static void Task_Tamada(u8 taskId)
{
    RemoveMenu(taskId);
    DestroyTask(taskId);
    DebugMenu_Tamada();
}

static void Task_Sogabe(u8 taskId)
{
    RemoveMenu(taskId);
    DestroyTask(taskId);
    DebugMenu_Sogabe();
}

static void SetItemColors(u8 windowId, u32 itemId, u8 y)
{
    if (itemId == LIST_HEADER)
        ListMenuOverrideSetColors(5, 2, 4);
    else
        ListMenuOverrideSetColors(1, 2, 3);
}

static const u8 sText_Location[] = _("ばしょいどう");
static const u8 sText_TownMap[] = _("タウンマップ");
static const u8 sText_Teleport[] = _("テレポート");
static const u8 sText_Pokemon[] = _("ポケモンつくる");
static const u8 sText_Party[] = _("てもち");
static const u8 sText_CreateMon[] = _("こまかく");
static const u8 sText_BadEgg[] = _("ダメタマゴ");
static const u8 sText_Items[] = _("どうぐ");
static const u8 sText_GiveItem[] = _("つくる");
static const u8 sText_FieldMoves[] = _("ひでんわざ");
static const u8 sText_Dex1[] = _("ずかんフラグ1");
static const u8 sText_Dex2[] = _("ずかんフラグ2");
static const u8 sText_Dex3[] = _("ずかんフラグ3");
static const u8 sText_Berries[] = _("きのみ");
static const u8 sText_TMs[] = _("わざマシン");
static const u8 sText_ItemIcons[] = _("アイコン");
static const u8 sText_Flags[] = _("イベントフラグ");
static const u8 sText_Badges[] = _("バッジセット");
static const u8 sText_GameClear[] = _("ゲームクリア");
static const u8 sText_Weather[] = _("てんこう");
static const u8 sText_HallOfFame[] = _("でんどういり");
static const u8 sText_NationalDex[] = _("ぜんこくずかん");
static const u8 sText_Pnc[] = _("PNCオープン");
static const u8 sText_Pokedex[] = _("ずかんゲット");
static const u8 sText_System[] = _("システム");
static const u8 sText_Encounter[] = _("エンカウント");
static const u8 sText_ShowBg[] = _("BGひょうじ");
static const u8 sText_Music[] = _("BGM");
static const u8 sText_MysteryGift[] = _("ふしぎフラグ");
static const u8 sText_Rfu[] = _("RFUせつぞく");
static const u8 sText_RandomTest[] = _("らんすうテスト");
static const u8 sText_Staff[] = _("スタッフよう");
static const u8 sText_Nohara[] = _("のはら");
static const u8 sText_Nakamura[] = _("なかむら");
static const u8 sText_Taya[] = _("たや");
static const u8 sText_Iwasawa[] = _("いわさわ");
static const u8 sText_Goto[] = _("ごとう");
static const u8 sText_Watanabe[] = _("わたなべ");
static const u8 sText_Sogabe[] = _("そがべ");
static const u8 sText_Mori[] = _("もり");
static const u8 sText_Tamada[] = _("たまだ");
static const u8 sText_Graphics[] = _("グラフイック");
static const u8 sText_MonGraphics[] = _("ポケモン");
static const u8 sText_TrainerGraphics[] = _("トレーナー");

static const struct ListMenuItem sMenuItems[] =
{
    { sText_Location,         LIST_HEADER },
    { sText_TownMap,          (u32)Task_TownMap },
    { sText_Teleport,         (u32)Task_Teleport },
    { sText_Pokemon,          LIST_HEADER },
    { sText_Party,            (u32)Task_Party },
    { sText_CreateMon,        (u32)Task_CreateMon },
    { sText_BadEgg,           (u32)Task_BadEgg },
    { sText_Items,            LIST_HEADER },
    { sText_GiveItem,         (u32)Task_GiveItem },
    { sText_Berries,          (u32)Task_Berries },
    { sText_TMs,              (u32)Task_TMs },
    { sText_ItemIcons,        (u32)Task_ItemIcons },
    { sText_FieldMoves,       (u32)Task_FieldMoves },
    { sText_Dex1,             (u32)Task_Dex1 },
    { sText_Dex2,             (u32)Task_Dex2 },
    { sText_Dex3,             (u32)Task_Dex3 },
    { sText_Flags,            LIST_HEADER },
    { sText_Badges,           (u32)Task_Badges },
    { sText_GameClear,        (u32)Task_GameClear },
    { sText_HallOfFame,       (u32)Task_HallOfFame },
    { sText_NationalDex,      (u32)Task_NationalDex },
    { sText_Pnc,              (u32)Task_Pnc },
    { sText_Pokedex,          (u32)Task_Pokedex },
    { sText_System,           LIST_HEADER },
    { sText_Encounter,        (u32)Task_Encounter },
    { sText_Music,            (u32)Task_Music },
    { sText_MysteryGift,      (u32)Task_MysteryGift },
    { sText_RandomTest,       (u32)Task_RandomTest },
    { sText_Staff,            LIST_HEADER },
    { sText_Nohara,           (u32)Task_Nohara },
    { sText_Nakamura,         (u32)Task_Nakamura },
    { sText_Taya,             (u32)Task_Taya },
    { sText_Iwasawa,          (u32)Task_Iwasawa },
    { sText_Goto,             (u32)Task_Goto },
    { sText_Watanabe,         (u32)Task_Watanabe },
    { sText_Sogabe,           (u32)Task_Sogabe },
    { sText_Mori,             (u32)Task_Mori },
    { sText_Tamada,           (u32)Task_Tamada },
    { sText_Graphics,         LIST_HEADER },
    { sText_MonGraphics,      (u32)Task_MonGraphics },
    { sText_TrainerGraphics,  (u32)Task_TrainerGraphics },
};

static const u8 sWindowPositions[][4] =
{
    {  0, 1, 0, 17 },
    { 20, 4, 0,  0 },
};

static const struct WindowTemplate sMenuWindow = { 0, 0, 1, 10, 15, 15, 8 };
static const struct WindowTemplate sInfoWindow = { 0, 0, 17, 30, 3, 15, 158 };
static const struct WindowTemplate sMessageWindow = { 0, 0, 16, 30, 4, 15, 8 };
static const struct WindowTemplate sCallbackWindow = { 0, 5, 1, 20, 16, 15, 8 };

static const struct ListMenuTemplate sListTemplate =
{
    .items = sMenuItems,
    .itemPrintFunc = SetItemColors,
    .totalItems = ARRAY_COUNT(sMenuItems),
    .maxShowed = 8,
    .header_X = 2,
    .item_X = 8,
    .cursor_X = 1,
    .upText_Y = 8,
    .cursorPal = 1,
    .fillValue = 2,
    .cursorShadowPal = 3,
    .itemVerticalPadding = 1,
    .scrollMultiple = LIST_MULTIPLE_SCROLL_DPAD,
    .fontId = FONT_NORMAL,
};

static void InitMenuPosition(void)
{
    if (sScroll == 0 && sRow == 0)
    {
        sScroll = 0;
        sRow = 1;
    }
}

#define tSide       data[0]
#define tWindowId   data[1]
#define tListTaskId data[2]
#define tInfoId     data[3]

void DebugMenu_OpenMainMenu(void)
{
    u8 taskId, windowId, infoId, listTaskId;
    struct ListMenuTemplate list;

    InitMenuPosition();
    LoadStdWindowFrameGfx();
    taskId = CreateTask(Task_HandleInput, 0);
    windowId = AddWindow(&sMenuWindow);
    infoId = AddWindow(&sInfoWindow);
    list = sListTemplate;
    list.windowId = windowId;
    listTaskId = ListMenuInit(&list, sScroll, sRow);
    FillWindowPixelBuffer(infoId, PIXEL_FILL(2));
    PrintMapInfo(infoId);
    CopyWindowToVram(infoId, COPYWIN_GFX);
    PutWindowTilemap(infoId);
    CopyBgTilemapBufferToVram(0);
    gTasks[taskId].tSide = 0;
    gTasks[taskId].tWindowId = windowId;
    gTasks[taskId].tListTaskId = listTaskId;
    gTasks[taskId].tInfoId = infoId;
    FreezeObjectEvents();
    LockPlayerFieldControls();
    gHelpSystemEnabled = FALSE;
}

static void Task_HandleInput(u8 taskId)
{
    u8 side = gTasks[taskId].tSide;
    u8 windowId = gTasks[taskId].tWindowId;
    u8 listTaskId = gTasks[taskId].tListTaskId;
    u8 infoId = gTasks[taskId].tInfoId;
    TaskFunc action = (TaskFunc)ListMenu_ProcessInput(listTaskId);

    if (JOY_NEW(A_BUTTON))
    {
        if (action != NULL)
            action(taskId);
    }
    else if (JOY_NEW(B_BUTTON))
    {
        CloseMenu(taskId);
    }
    else if (JOY_NEW(L_BUTTON | R_BUTTON))
    {
        side ^= 1;
        gTasks[taskId].tSide = side;
        ClearWindowTilemap(windowId);
        ClearWindowTilemap(infoId);
        SetWindowAttribute(windowId, WINDOW_TILEMAP_LEFT, sWindowPositions[side][0]);
        SetWindowAttribute(windowId, WINDOW_TILEMAP_TOP, sWindowPositions[side][1]);
        SetWindowAttribute(infoId, WINDOW_TILEMAP_LEFT, sWindowPositions[side][2]);
        SetWindowAttribute(infoId, WINDOW_TILEMAP_TOP, sWindowPositions[side][3]);
        PutWindowTilemap(windowId);
        PutWindowTilemap(infoId);
        CopyBgTilemapBufferToVram(0);
    }
}

static void Task_Exit(u8 taskId)
{
    DestroyTask(taskId);
    ClearPlayerHeldMovementAndUnfreezeObjectEvents();
    UnlockPlayerFieldControls();
}

static void PrintText(u8 windowId, u8 fontId, const u8 *text, u8 x, u8 y)
{
    struct TextPrinterTemplate printer;

    printer.currentChar = text;
    printer.windowId = windowId;
    printer.fontId = fontId;
    printer.x = x;
    printer.y = y;
    printer.currentX = printer.x;
    printer.currentY = printer.y;
    printer.letterSpacing = 0;
    printer.lineSpacing = 0;
    printer.unk = 0;
    printer.fgColor = 1;
    printer.bgColor = 2;
    printer.shadowColor = 2;
    AddTextPrinter(&printer, TEXT_SKIP_DRAW, NULL);
}

static void RemoveMenu(u8 taskId)
{
    u8 windowId = gTasks[taskId].tWindowId;
    u8 listTaskId = gTasks[taskId].tListTaskId;
    u8 infoId = gTasks[taskId].tInfoId;

    ClearWindowTilemap(windowId);
    ClearWindowTilemap(infoId);
    CopyBgTilemapBufferToVram(0);
    DestroyListMenuTask(listTaskId, &sScroll, &sRow);
    RemoveWindow(windowId);
    RemoveWindow(infoId);
    if (!InUnionRoom())
        gHelpSystemEnabled = TRUE;
}

static void OpenScreen(MainCallback cb, u8 taskId)
{
    RemoveMenu(taskId);
    CleanupOverworldWindowsAndTilemaps();
    DestroyTask(taskId);
    SetMainCallback2(cb);
}

static void OpenWindow(void (*callback)(void), u8 taskId)
{
    RemoveMenu(taskId);
    sWindowId = AddWindow(&sCallbackWindow);
    FillWindowPixelBuffer(sWindowId, PIXEL_FILL(2));
    PutWindowTilemap(sWindowId);
    CopyWindowToVram(sWindowId, COPYWIN_FULL);
    sCallback = callback;
    gTasks[taskId].func = Task_RunCallback;
}

static void Task_RunCallback(u8 taskId)
{
    if (sCallback == NULL)
    {
        ClearWindowTilemap(sWindowId);
        CopyBgTilemapBufferToVram(0);
        RemoveWindow(sWindowId);
        gTasks[taskId].func = Task_Exit;
    }
    else
    {
        sCallback();
    }
}

static void ShowMessageWithFont(u8 fontId, const u8 *text, u8 taskId)
{
    u8 windowId;

    RemoveMenu(taskId);
    windowId = AddWindow(&sMessageWindow);
    gTasks[taskId].tWindowId = windowId;
    FillWindowPixelBuffer(windowId, PIXEL_FILL(2));
    PrintText(windowId, fontId, text, 2, 2);
    PutWindowTilemap(windowId);
    CopyWindowToVram(windowId, COPYWIN_FULL);
    gTasks[taskId].func = Task_WaitMessage;
}

static void ShowMessage(const u8 *text, u8 taskId)
{
    u8 windowId;

    RemoveMenu(taskId);
    windowId = AddWindow(&sMessageWindow);
    gTasks[taskId].tWindowId = windowId;
    FillWindowPixelBuffer(windowId, PIXEL_FILL(2));
    PrintText(windowId, FONT_NORMAL, text, 2, 2);
    PutWindowTilemap(windowId);
    CopyWindowToVram(windowId, COPYWIN_FULL);
    gTasks[taskId].func = Task_WaitMessage;
}

static void Task_WaitMessage(u8 taskId)
{
    if (JOY_NEW(A_BUTTON))
    {
        u8 windowId = gTasks[taskId].tWindowId;

        ClearWindowTilemap(windowId);
        CopyBgTilemapBufferToVram(0);
        RemoveWindow(windowId);
        gTasks[taskId].func = Task_Exit;
    }
}

static void CloseMenu(u8 taskId)
{
    RemoveMenu(taskId);
    gTasks[taskId].func = Task_Exit;
}

#undef tSide
#undef tWindowId
#undef tListTaskId
#undef tInfoId

static const u8 sText_DivId[] = _("DivID");
static const u8 sText_MapId[] = _("：MapID");
static const u8 sText_X[] = _("：X");
static const u8 sText_Y[] = _("：Y");
static const u8 sText_H[] = _("：H");
static const u8 sText_Attr[] = _("セルATTR");
static const u8 sText_Code[] = _("：セルCODE");
static const u8 sText_LabelColor[] = _("{COLOR WHITE}{SHADOW DARK_GRAY}");
static const u8 sText_ValueColor[] = _("{COLOR LIGHT_BLUE}{SHADOW BLUE}");

static void PrintMapInfo(u8 windowId)
{
    s16 x, y;
    u8 elevation;
    u8 *str;

    PlayerGetDestCoords(&x, &y);
    elevation = MapGridGetElevationAt(x, y);
    x -= MAP_OFFSET;
    y -= MAP_OFFSET;
    str = gStringVar4;
    str = StringCopy(str, sText_DivId);
    str = StringAppend(str, sText_ValueColor);
    str = ConvertIntToDecimalStringN(str, gSaveBlock1Ptr->location.mapGroup, STR_CONV_MODE_LEFT_ALIGN, 3);
    str = StringAppend(str, sText_LabelColor);
    str = StringAppend(str, sText_MapId);
    str = StringAppend(str, sText_ValueColor);
    str = ConvertIntToDecimalStringN(str, gSaveBlock1Ptr->location.mapNum, STR_CONV_MODE_LEFT_ALIGN, 3);
    str = StringAppend(str, sText_LabelColor);
    str = StringAppend(str, sText_X);
    str = StringAppend(str, sText_ValueColor);
    str = ConvertIntToDecimalStringN(str, x, STR_CONV_MODE_LEFT_ALIGN, 3);
    str = StringAppend(str, sText_LabelColor);
    str = StringAppend(str, sText_Y);
    str = StringAppend(str, sText_ValueColor);
    str = ConvertIntToDecimalStringN(str, y, STR_CONV_MODE_LEFT_ALIGN, 3);
    str = StringCopy(str, sText_LabelColor);
    str = StringAppend(str, sText_H);
    str = StringCopy(str, sText_ValueColor);
    str = ConvertIntToDecimalStringN(str, elevation, STR_CONV_MODE_LEFT_ALIGN, 2);
    *str = EOS;
    PrintText(windowId, FONT_SMALL, gStringVar4, 4, 0);

    GetXYCoordsOneStepInFrontOfPlayer(&x, &y);
    str = gStringVar4;
    str = StringCopy(str, sText_Attr);
    str = StringAppend(str, sText_ValueColor);
    str = ConvertIntToHexStringN(str, MapGridGetMetatileBehaviorAt(x, y), STR_CONV_MODE_LEFT_ALIGN, 4);
    str = StringAppend(str, sText_LabelColor);
    str = StringAppend(str, sText_Code);
    str = StringAppend(str, sText_ValueColor);
    str = ConvertIntToHexStringN(str, MapGridGetMetatileIdAt(x, y), STR_CONV_MODE_LEFT_ALIGN, 4);
    *str = EOS;
    PrintText(windowId, FONT_SMALL, gStringVar4, 4, 12);
}
#endif
