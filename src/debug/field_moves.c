#include "global.h"

#if DEBUG
#include "gflib.h"
#include "data.h"
#include "debug.h"
#include "event_object_lock.h"
#include "menu.h"
#include "new_menu_helpers.h"
#include "script.h"
#include "task.h"
#include "constants/moves.h"

#define NUM_SELECTABLE_MOVES 5

static void Task_ChooseFieldMove(u8 taskId);

static const struct WindowTemplate sFieldMoveWindow = { 0, 1, 1, 7, 10, 15, 8 };
static const struct MenuAction sFieldMoves[] =
{
    { gMoveNames[MOVE_CUT],         {.void_void = Debug_UseCut} },
    { gMoveNames[MOVE_STRENGTH],    {.void_void = Debug_UseStrength} },
    { gMoveNames[MOVE_ROCK_SMASH],  {.void_void = Debug_UseRockSmash} },
    { gMoveNames[MOVE_FLASH],       {.void_void = Debug_UseFlash} },
    { gMoveNames[MOVE_SWEET_SCENT], {.void_void = Debug_UseSweetScent} },
    { gMoveNames[MOVE_WATERFALL],   {.void_void = NULL} },
    { gMoveNames[MOVE_SURF],        {.void_void = NULL} },
};

#define tWindowId data[0]

void DebugMenu_FieldMoves(void)
{
    s16 *data = gTasks[CreateTask(Task_ChooseFieldMove, 0)].data;

    tWindowId = AddWindow(&sFieldMoveWindow);
    SetStdWindowBorderStyle(tWindowId, TRUE);
    PrintMenuTable(tWindowId, FONT_NORMAL_COPY_1, 16, NUM_SELECTABLE_MOVES, sFieldMoves);
    InitMenuDefaultCursorHeight(tWindowId, FONT_NORMAL_COPY_1, 0, 0, NUM_SELECTABLE_MOVES, 0);
}

static void Task_ChooseFieldMove(u8 taskId)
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
        DestroyTask(taskId);
        if (sFieldMoves[input].func.void_void != NULL)
            sFieldMoves[input].func.void_void();
        break;
    }
}
#endif
