#include "global.h"

#if DEBUG
#include "gflib.h"
#include "debug.h"
#include "script.h"
#include "task.h"
#include "wild_encounter.h"

static void DebugMenu_HandleWildEncounterToggle(u8 taskId);
static void DebugMenu_DrawOnOffToggle(u16 windowId);

static const struct WindowTemplate sEncounterWindow = { 0, 1, 1, 4, 2, 15, 1 };
static const u8 sEncounterOptions[][4] = { _("ON$"), _("OFF") };

#define tState        data[0]
#define tWindowId     data[1]
#define tPrevDisabled data[2]

void DebugMenu_ControlEncounter(void)
{
    CreateTask(DebugMenu_HandleWildEncounterToggle, 0);
}

static void DebugMenu_HandleWildEncounterToggle(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    switch (tState)
    {
    case 0:
        tWindowId = AddWindow(&sEncounterWindow);
        tPrevDisabled = gWildEncountersDisabled;
        PutWindowTilemap(tWindowId);
        DebugMenu_DrawOnOffToggle(tWindowId);
        CopyWindowToVram(tWindowId, COPYWIN_FULL);
        tState++;
        break;
    case 1:
        if (!IsDma3ManagerBusyWithBgCopy())
            tState++;
        break;
    case 2:
        if (JOY_NEW(DPAD_ANY))
        {
            gWildEncountersDisabled ^= 1;
            DebugMenu_DrawOnOffToggle(tWindowId);
            CopyWindowToVram(tWindowId, COPYWIN_GFX);
            tState--;
        }
        else
        {
            if (JOY_NEW(A_BUTTON | START_BUTTON))
                tState++;
            if (JOY_NEW(B_BUTTON))
            {
                gWildEncountersDisabled = tPrevDisabled;
                tState++;
            }
        }
        break;
    case 3:
        ClearWindowTilemap(tWindowId);
        CopyWindowToVram(tWindowId, COPYWIN_MAP);
        tState++;
        break;
    case 4:
        if (!IsDma3ManagerBusyWithBgCopy())
        {
            UnlockPlayerFieldControls();
            RemoveWindow(tWindowId);
            DestroyTask(taskId);
        }
        break;
    }
}

#undef tState
#undef tWindowId
#undef tPrevDisabled

static void DebugMenu_DrawOnOffToggle(u16 windowId)
{
    FillWindowPixelBuffer(windowId, PIXEL_FILL(1));
    AddTextPrinterParameterized(windowId, FONT_SMALL, sEncounterOptions[gWildEncountersDisabled], 1, 2, TEXT_SKIP_DRAW, NULL);
}
#endif
