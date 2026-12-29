#include "global.h"

#if DEBUG
#include "gflib.h"
#include "debug.h"
#include "field_weather.h"
#include "menu.h"
#include "script.h"
#include "task.h"

#define ITEMS_PER_PAGE 10
#define LINE_HEIGHT 14

static void Task_TayaMenu(u8 taskId);

static const u8 sText_Layout[] = _("レイアウト");
static const u8 sText_GameBoy[] = _("GBふうみ");
static const u8 sText_LevelUp[] = _("レベルアップ");
static const u8 sText_HealHP[] = _("HPかいふく");
static const u8 sText_Chat[] = _("チャット");
static const u8 sText_ForgetMove[] = _("わざわすれ");
static const u8 sText_Slots[] = _("スロット");
static const u8 sText_DigitObj[] = _("すうじOBJ");
static const u8 sText_JumpRecords[] = _("なわREC");

static const struct MenuAction sTayaMenuItems[] =
{
    { sText_Layout,      {.void_void = CB2_DebugLayout} },
    { sText_GameBoy,     {.void_void = Debug_ApplyGameBoyTint} },
    { sText_Chat,        {.void_void = Debug_TestChat} },
    { sText_LevelUp,     {.void_void = Debug_TestLevelUp} },
    { sText_HealHP,      {.void_void = Debug_TestHealHP} },
    { sText_ForgetMove,  {.void_void = Debug_TestForgetMove} },
    { sText_Slots,       {.void_void = Debug_TestSlotMachine} },
    { sText_DigitObj,    {.void_void = Debug_TestDigitObj} },
    { sText_JumpRecords, {.void_void = Debug_ResetJumpRecords} },
};

static const bool8 sTayaMenuNeedsFade[] =
{
    TRUE, FALSE, TRUE, TRUE, TRUE, TRUE, TRUE, FALSE, FALSE
};

static const struct WindowTemplate sTayaMenuWindow = { 0, 1, 1, 8, 18, 15, 1 };

void DebugMenu_Taya(void)
{
    CreateTask(Task_TayaMenu, 0);
}

#define tState     data[0]
#define tPage      data[1]
#define tWindowId  data[2]
#define tNumItems  data[3]
#define tSelection data[4]

static void Task_TayaMenu(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    switch (tState)
    {
    case 0:
        tWindowId = AddWindow(&sTayaMenuWindow);
        tPage = 0;
        tState++;
        // fallthrough
    case 1:
        FillWindowPixelBuffer(tWindowId, PIXEL_FILL(1));
        if ((tPage + 1) * ITEMS_PER_PAGE <= ARRAY_COUNT(sTayaMenuItems))
            tNumItems = ITEMS_PER_PAGE;
        else
            tNumItems = ARRAY_COUNT(sTayaMenuItems) - tPage * ITEMS_PER_PAGE;
        PrintTextArray(tWindowId, FONT_SMALL, 8, 0, LINE_HEIGHT, tNumItems, &sTayaMenuItems[tPage * ITEMS_PER_PAGE]);
        Menu_InitCursor(tWindowId, FONT_SMALL, 0, 0, LINE_HEIGHT, tNumItems, 0);
        PutWindowTilemap(tWindowId);
        CopyBgTilemapBufferToVram(0);
        tState++;
        break;
    case 2:
        tSelection = Menu_ProcessInput();
        switch (tSelection)
        {
        case MENU_NOTHING_CHOSEN:
            if (JOY_NEW(DPAD_RIGHT))
            {
                if (tPage < ARRAY_COUNT(sTayaMenuItems) / ITEMS_PER_PAGE)
                    tPage++;
                else
                    tPage = 0;
                tState = 1;
            }
            else if (JOY_NEW(DPAD_LEFT))
            {
                if (tPage > 0)
                    tPage--;
                else
                    tPage = ARRAY_COUNT(sTayaMenuItems) / ITEMS_PER_PAGE;
                tState = 1;
            }
            break;
        case MENU_B_PRESSED:
            ClearWindowTilemap(tWindowId);
            CopyWindowToVram(tWindowId, COPYWIN_MAP);
            tState = 7;
            break;
        default:
            tSelection += tPage * ITEMS_PER_PAGE;
            if (sTayaMenuNeedsFade[tSelection])
                tState++;
            else
            {
                ClearWindowTilemap(tWindowId);
                CopyWindowToVram(tWindowId, COPYWIN_MAP);
                tState = 8;
            }
            break;
        }
        break;
    case 3:
        FadeScreen(FADE_TO_BLACK, 0);
        tState++;
        break;
    case 4:
        if (!gPaletteFade.active)
        {
            ClearWindowTilemap(tWindowId);
            tState++;
        }
        break;
    case 5:
        RemoveWindow(tWindowId);
        FreeAllWindowBuffers();
        DestroyTask(taskId);
        SetMainCallback2(sTayaMenuItems[tSelection].func.void_void);
        break;
    case 7:
        if (!IsDma3ManagerBusyWithBgCopy())
        {
            RemoveWindow(tWindowId);
            UnlockPlayerFieldControls();
            DestroyTask(taskId);
        }
        break;
    case 8:
        if (!IsDma3ManagerBusyWithBgCopy())
        {
            RemoveWindow(tWindowId);
            UnlockPlayerFieldControls();
            DestroyTask(taskId);
            sTayaMenuItems[tSelection].func.void_void();
        }
        break;
    }
}
#endif
