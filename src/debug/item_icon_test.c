#include "global.h"

#if DEBUG
#include "gflib.h"
#include "debug.h"
#include "help_system.h"
#include "item.h"
#include "item_menu_icons.h"
#include "menu_helpers.h"
#include "new_menu_helpers.h"
#include "overworld.h"
#include "scanline_effect.h"
#include "task.h"
#include "text_window.h"
#include "constants/items.h"
#include "constants/songs.h"

#define ITEMS_PER_COLUMN 6
#define ITEMS_PER_PAGE (2 * ITEMS_PER_COLUMN)
#define LAST_PAGE (ITEMS_COUNT - ITEMS_PER_PAGE)
#define ICON_TAG(i) (0x100 | (i))

static void Task_WaitForFadeInField(u8 taskId);
static void CB2_InitItemIconTest(void);
static void CB2_ItemIconTest(void);
static void VBlankCB_ItemIconTest(void);
static void DrawItemPage(u8 taskId);
static void Task_ItemIconTest(u8 taskId);
static u8 GetItemGroup(u8 taskId);
static void ExitItemIconTest(u8 taskId);
static void Task_ReturnToField(u8 taskId);

static const struct BgTemplate sBgTemplates[] =
{
    { .bg = 0, .mapBaseIndex = 31 },
};

static const struct WindowTemplate sWindowTemplates[] =
{
    { 0, 0, 0, 30, 20, 0, 1 },
    DUMMY_WIN_TEMPLATE
};

#define tFirstItem data[0]
#define tSpriteId(i) data[(i) + 1]

void DebugMenu_ItemIcons(void)
{
    BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
    CreateTask(Task_WaitForFadeInField, 0);
}

static void Task_WaitForFadeInField(u8 taskId)
{
    if (!gPaletteFade.active)
    {
        SetMainCallback2(CB2_InitItemIconTest);
        DestroyTask(taskId);
    }
}

static void CB2_InitItemIconTest(void)
{
    u8 taskId;

    gHelpSystemEnabled = FALSE;
    SetVBlankHBlankCallbacksToNull();
    ClearScheduledBgCopiesToVram();
    ScanlineEffect_Stop();
    FreeAllSpritePalettes();
    ResetPaletteFade();
    ResetSpriteData();
    ResetTasks();
    ResetAllBgsCoordinatesAndBgCntRegs();
    ResetBgsAndClearDma3BusyFlags(0);
    InitBgsFromTemplates(0, sBgTemplates, ARRAY_COUNT(sBgTemplates));
    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_OBJ_1D_MAP | DISPCNT_OBJ_ON);
    ShowBg(0);
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    InitWindows(sWindowTemplates);
    DeactivateAllTextPrinters();
    LoadPalette(GetTextWindowPalette(0), BG_PLTT_ID(0), PLTT_SIZE_4BPP);
    FillWindowPixelBuffer(0, PIXEL_FILL(1));
    PutWindowTilemap(0);
    taskId = CreateTask(Task_ItemIconTest, 0);
    gTasks[taskId].tFirstItem = ITEM_MASTER_BALL;
    DrawItemPage(taskId);
    ScheduleBgCopyTilemapToVram(0);
    BlendPalettes(PALETTES_ALL, 16, RGB_BLACK);
    BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);
    SetVBlankCallback(VBlankCB_ItemIconTest);
    SetMainCallback2(CB2_ItemIconTest);
}

static void CB2_ItemIconTest(void)
{
    RunTasks();
    AnimateSprites();
    BuildOamBuffer();
    DoScheduledBgTilemapCopiesToVram();
    UpdatePaletteFade();
}

static void VBlankCB_ItemIconTest(void)
{
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
}

static void CreateItemIcons(u8 taskId, u16 firstItem)
{
    s16 *data = gTasks[taskId].data;
    u8 i;

    for (i = 0; i < ITEMS_PER_PAGE; i++)
    {
        tSpriteId(i) = AddItemIconObject(ICON_TAG(i), ICON_TAG(i), firstItem + i);
        gSprites[tSpriteId(i)].oam.priority = 0;
        gSprites[tSpriteId(i)].x2 = (u8)(i / ITEMS_PER_COLUMN) * 120 + 16;
        gSprites[tSpriteId(i)].y2 = (u8)(i % ITEMS_PER_COLUMN) * 24 + 24;
    }
}

static void DestroyItemIcons(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    u8 i;

    for (i = 0; i < ITEMS_PER_PAGE; i++)
    {
        DestroySpriteAndFreeResources(&gSprites[tSpriteId(i)]);
        FreeSpriteTilesByTag(ICON_TAG(i));
        FreeSpritePaletteByTag(ICON_TAG(i));
    }
}

static void PrintItemNames(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    u8 i;

    FillWindowPixelBuffer(0, PIXEL_FILL(1));
    for (i = 0; i < ITEMS_PER_PAGE; i++)
    {
        ConvertIntToDecimalStringN(gStringVar1, tFirstItem + i, STR_CONV_MODE_LEADING_ZEROS, 3);
        StringExpandPlaceholders(gStringVar4, gStringVar1);
        StringAppend(gStringVar4, ItemId_GetName(tFirstItem + i));
        AddTextPrinterParameterized(0, FONT_SMALL, gStringVar4, (u8)(i / ITEMS_PER_COLUMN) * 120 + 24,
                                    (u8)(i % ITEMS_PER_COLUMN) * 24 + 16, TEXT_SKIP_DRAW, NULL);
    }
    CopyWindowToVram(0, COPYWIN_GFX);
}

static void DrawItemPage(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    DestroyItemIcons(taskId);
    CreateItemIcons(taskId, tFirstItem);
    PrintItemNames(taskId);
}

static void Task_ItemIconTest(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    if (gPaletteFade.active)
        return;

    if (JOY_REPT(DPAD_UP))
    {
        if (tFirstItem == ITEM_MASTER_BALL)
            return;
        tFirstItem -= ITEMS_PER_PAGE;
        if (tFirstItem < ITEM_MASTER_BALL)
            tFirstItem = ITEM_MASTER_BALL;
        PlaySE(SE_SELECT);
        DrawItemPage(taskId);
    }
    else if (JOY_REPT(DPAD_DOWN))
    {
        if (tFirstItem == LAST_PAGE)
            return;
        tFirstItem += ITEMS_PER_PAGE;
        if (tFirstItem > LAST_PAGE)
            tFirstItem = LAST_PAGE;
        PlaySE(SE_SELECT);
        DrawItemPage(taskId);
    }
    else if (JOY_REPT(DPAD_LEFT))
    {
        if (tFirstItem == ITEM_MASTER_BALL)
            return;
        tFirstItem -= 5 * ITEMS_PER_PAGE;
        if (tFirstItem < ITEM_MASTER_BALL)
            tFirstItem = ITEM_MASTER_BALL;
        PlaySE(SE_SELECT);
        DrawItemPage(taskId);
    }
    else if (JOY_REPT(DPAD_RIGHT))
    {
        if (tFirstItem == LAST_PAGE)
            return;
        tFirstItem += 5 * ITEMS_PER_PAGE;
        if (tFirstItem > LAST_PAGE)
            tFirstItem = LAST_PAGE;
        PlaySE(SE_SELECT);
        DrawItemPage(taskId);
    }
    else if (JOY_REPT(L_BUTTON))
    {
        switch (GetItemGroup(taskId))
        {
        case 1:
            tFirstItem = ITEM_MASTER_BALL;
            break;
        case 2:
            tFirstItem = ITEM_POTION;
            break;
        case 3:
            tFirstItem = ITEM_CHERI_BERRY;
            break;
        case 4:
            tFirstItem = ITEM_BRIGHT_POWDER;
            break;
        case 5:
            tFirstItem = ITEM_MACH_BIKE;
            break;
        case 6:
            tFirstItem = ITEM_TM01;
            break;
        default:
            return;
        }
        PlaySE(SE_SELECT);
        DrawItemPage(taskId);
    }
    else if (JOY_REPT(R_BUTTON))
    {
        switch (GetItemGroup(taskId))
        {
        case 0:
            tFirstItem = ITEM_POTION;
            break;
        case 1:
            tFirstItem = ITEM_CHERI_BERRY;
            break;
        case 2:
            tFirstItem = ITEM_BRIGHT_POWDER;
            break;
        case 3:
            tFirstItem = ITEM_MACH_BIKE;
            break;
        case 4:
            tFirstItem = ITEM_TM01;
            break;
        case 5:
            tFirstItem = ITEM_OAKS_PARCEL;
            break;
        default:
            return;
        }
        PlaySE(SE_SELECT);
        DrawItemPage(taskId);
    }
    else if (JOY_NEW(B_BUTTON))
    {
        PlaySE(SE_SELECT);
        ExitItemIconTest(taskId);
    }
}

static u8 GetItemGroup(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    if (tFirstItem >= ITEM_MASTER_BALL && tFirstItem < ITEM_POTION)
        return 0;
    if (tFirstItem >= ITEM_POTION && tFirstItem < ITEM_CHERI_BERRY)
        return 1;
    if (tFirstItem >= ITEM_CHERI_BERRY && tFirstItem < ITEM_BRIGHT_POWDER)
        return 2;
    if (tFirstItem >= ITEM_BRIGHT_POWDER && tFirstItem < ITEM_MACH_BIKE)
        return 3;
    if (tFirstItem >= ITEM_MACH_BIKE && tFirstItem < ITEM_TM01)
        return 4;
    if (tFirstItem >= ITEM_TM01 && tFirstItem < ITEM_OAKS_PARCEL)
        return 5;
    return 6;
}

static void ExitItemIconTest(u8 taskId)
{
    BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
    gTasks[taskId].func = Task_ReturnToField;
}

static void Task_ReturnToField(u8 taskId)
{
    if (!gPaletteFade.active)
    {
        gHelpSystemEnabled = TRUE;
        SetMainCallback2(CB2_ReturnToField);
        DestroyTask(taskId);
    }
}
#endif
