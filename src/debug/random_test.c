#include "global.h"

#if DEBUG
#include "gflib.h"
#include "debug.h"
#include "event_object_lock.h"
#include "help_system.h"
#include "menu.h"
#include "new_menu_helpers.h"
#include "random.h"
#include "script.h"
#include "task.h"
#include "constants/songs.h"

static const u8 sText_From[] = _("ここから");
static const u8 sText_To[] = _("ここまで");
static const u8 sText_Trials[] = _("かいすう");
static const u8 sText_Result[] = _("けっか");
static const u8 sText_Times[] = _("かい");
static const u8 sText_Zero[] = _("0");
static const u8 sText_Range[] = _("はんい");
static const struct WindowTemplate sRandomTestWindow = { 0, 1, 1, 13, 10, 15, 8 };

#define tWindowId data[0]
#define tFrom     data[1]
#define tTo       data[2]
#define tRange    data[3]
#define tTrials   data[4]
#define tStep     data[5]

static u16 CountRandomHits(u8 taskId)
{
    u16 *data = (u16 *)gTasks[taskId].data;
    u16 hits = 0;
    u16 min, max;
    u32 i;

    if (tFrom <= tTo)
    {
        min = tFrom;
        max = tTo;
    }
    else
    {
        min = tTo;
        max = tFrom;
    }
    for (i = 0; i < tTrials; i++)
    {
        u16 value = Random() % tRange;

        if (value >= min && value <= max)
            hits++;
    }
    return hits;
}

static void PrintRandomTestValue(u8 windowId, u8 row, u16 value)
{
    ConvertIntToDecimalStringN(gStringVar1, value, STR_CONV_MODE_RIGHT_ALIGN, 5);
    AddTextPrinterParameterized(windowId, FONT_NORMAL_COPY_1, gStringVar1, 48, row * 16 + 2, TEXT_SPEED_INSTANT, NULL);
}

static void AdjustRandomTestValue(u8 taskId, s8 direction, u8 row)
{
    u16 *data = (u16 *)gTasks[taskId].data;

    data[row + 1] += tStep * direction;
    PrintRandomTestValue(tWindowId, row, data[row + 1]);
}

static void Task_RandomTest(u8 taskId)
{
    u16 *data = (u16 *)gTasks[taskId].data;

    if (JOY_HELD(R_BUTTON))
        tStep = 100;
    else
        tStep = 1;

    if (JOY_REPT(DPAD_UP))
        Menu_MoveCursor(-1);
    else if (JOY_REPT(DPAD_DOWN))
        Menu_MoveCursor(1);
    else if (JOY_REPT(DPAD_LEFT))
        AdjustRandomTestValue(taskId, -1, Menu_GetCursorPos());
    else if (JOY_REPT(DPAD_RIGHT))
        AdjustRandomTestValue(taskId, 1, Menu_GetCursorPos());
    else if (JOY_NEW(A_BUTTON))
    {
        if (tRange != 0)
        {
            PlaySE(SE_SELECT);
            PrintRandomTestValue(tWindowId, 4, CountRandomHits(taskId));
        }
    }
    else if (JOY_NEW(B_BUTTON))
    {
        PlaySE(SE_SELECT);
        ClearStdWindowAndFrameToTransparent(tWindowId, TRUE);
        RemoveWindow(tWindowId);
        ClearPlayerHeldMovementAndUnfreezeObjectEvents();
        UnlockPlayerFieldControls();
        DestroyTask(taskId);
        gHelpSystemEnabled = TRUE;
    }
}

void DebugMenu_RandomTest(void)
{
    u16 *data;
    u8 i;

    gHelpSystemEnabled = FALSE;
    data = (u16 *)gTasks[CreateTask(Task_RandomTest, 0)].data;
    tWindowId = AddWindow(&sRandomTestWindow);
    tFrom = 0;
    tTo = 0;
    tRange = 0;
    tTrials = 0;
    SetStdWindowBorderStyle(tWindowId, TRUE);
    AddTextPrinterParameterized(tWindowId, FONT_NORMAL_COPY_1, sText_From, 8, 2, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(tWindowId, FONT_NORMAL_COPY_1, sText_To, 8, 18, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(tWindowId, FONT_NORMAL_COPY_1, sText_Range, 8, 34, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(tWindowId, FONT_NORMAL_COPY_1, sText_Trials, 8, 50, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(tWindowId, FONT_NORMAL_COPY_1, sText_Result, 8, 66, TEXT_SKIP_DRAW, NULL);
    for (i = 0; i < 5; i++)
        AddTextPrinterParameterized(tWindowId, FONT_NORMAL_COPY_1, sText_Zero, 80, i * 16 + 2, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(tWindowId, FONT_NORMAL_COPY_1, sText_Times, 88, 50, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(tWindowId, FONT_NORMAL_COPY_1, sText_Times, 88, 66, TEXT_SPEED_INSTANT, NULL);
    Menu_InitCursor(tWindowId, FONT_NORMAL_COPY_1, 0, 2, 16, 4, 0);
}
#endif
