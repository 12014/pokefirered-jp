#include "global.h"

#if DEBUG
#include "gflib.h"
#include "debug.h"
#include "event_object_lock.h"
#include "item.h"
#include "script.h"
#include "constants/items.h"
#include "constants/songs.h"

void Debug_GiveBerries(void)
{
    u16 i;

    PlaySE(SE_SELECT);
    for (i = 0; i < BAG_BERRIES_COUNT; i++)
        AddBagItem(FIRST_BERRY_INDEX + i, 999);
    ClearPlayerHeldMovementAndUnfreezeObjectEvents();
    UnlockPlayerFieldControls();
}

void Debug_GiveTMsAndHMs(void)
{
    u16 i;

    PlaySE(SE_SELECT);
    for (i = 0; i < NUM_TECHNICAL_MACHINES + NUM_HIDDEN_MACHINES; i++)
        AddBagItem(ITEM_TM01 + i, 999);
    ClearPlayerHeldMovementAndUnfreezeObjectEvents();
    UnlockPlayerFieldControls();
}
#endif
