#include "global.h"

#if DEBUG
#include "gflib.h"
#include "debug.h"
#include "event_object_lock.h"
#include "menu.h"
#include "new_menu_helpers.h"
#include "roamer.h"
#include "script.h"
#include "task.h"

static void Task_HandleRoamerInput(u8 taskId);

static const u8 sText_Add[] = _("ADD");
static const u8 sText_Delete[] = _("DEL");
static const u8 sText_Exit[] = _("EXIT");

static const struct MenuAction sRoamerMenuItems[] =
{
    { sText_Add,    {.void_void = Debug_CreateRoamer} },
    { sText_Delete, {.void_void = ClearRoamerData} },
    { sText_Exit,   {.void_void = NULL} },
};

static const struct WindowTemplate sRoamerWindow = { 0, 1, 1, 9, 8, 15, 8 };

#define tWindowId data[0]

void Task_DebugRoamerMenu(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    tWindowId = AddWindow(&sRoamerWindow);
    SetStdWindowBorderStyle(tWindowId, TRUE);
    PrintMenuTable(tWindowId, FONT_NORMAL_COPY_1, 16, ARRAY_COUNT(sRoamerMenuItems), sRoamerMenuItems);
    InitMenuDefaultCursorHeight(tWindowId, FONT_NORMAL_COPY_1, 0, 0, ARRAY_COUNT(sRoamerMenuItems), 0);
    Debug_GetRoamerMapName(gStringVar1);
    AddTextPrinterParameterized(tWindowId, FONT_NORMAL_COPY_1, gStringVar1, 0, 50, TEXT_SPEED_INSTANT, NULL);
    gTasks[taskId].func = Task_HandleRoamerInput;
}

static void Task_HandleRoamerInput(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    s8 input = Menu_ProcessInput_other();

    switch (input)
    {
    case MENU_NOTHING_CHOSEN:
        break;
    case 0:
    case 1:
        sRoamerMenuItems[input].func.void_void();
        // fall through
    case 2:
    case MENU_B_PRESSED:
        ClearStdWindowAndFrameToTransparent(tWindowId, TRUE);
        RemoveWindow(tWindowId);
        ClearPlayerHeldMovementAndUnfreezeObjectEvents();
        UnlockPlayerFieldControls();
        DestroyTask(taskId);
        break;
    }
}
#endif
