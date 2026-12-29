#include "global.h"

#if DEBUG
#include "gflib.h"
#include "debug.h"
#include "event_object_lock.h"
#include "pokemon_storage_system.h"
#include "script.h"
#include "task.h"

void Task_DebugFillStorage(u8 taskId)
{
    struct Pokemon *mon = AllocZeroed(sizeof(*mon));
    u16 i, j;

    CreateMon(mon, SPECIES_RATTATA, 1, USE_RANDOM_IVS, FALSE, 0, OT_ID_PLAYER_ID, 0);
    for (i = CalculatePlayerPartyCount(); i < PARTY_SIZE; i++)
        CopyMon(&gPlayerParty[i], mon, sizeof(*mon));
    for (i = 0; i < TOTAL_BOXES_COUNT; i++)
    {
        for (j = 0; j < IN_BOX_COUNT; j++)
        {
            struct BoxPokemon *boxMon = GetBoxedMonPtr(i, j);

            if (!GetBoxMonData(boxMon, MON_DATA_SANITY_HAS_SPECIES))
                CopyMon(boxMon, mon, sizeof(*boxMon));
        }
    }
    Free(mon);
    ClearPlayerHeldMovementAndUnfreezeObjectEvents();
    UnlockPlayerFieldControls();
    DestroyTask(taskId);
}

void Task_DebugClearStorage(u8 taskId)
{
    u16 i, j;

    for (i = 1; i < PARTY_SIZE; i++)
        ZeroMonData(&gPlayerParty[i]);
    for (i = 0; i < TOTAL_BOXES_COUNT; i++)
    {
        for (j = 0; j < IN_BOX_COUNT; j++)
        {
            if (GetBoxMonDataAt(i, j, MON_DATA_SANITY_HAS_SPECIES))
                ZeroBoxMonAt(i, j);
        }
    }
    ClearPlayerHeldMovementAndUnfreezeObjectEvents();
    UnlockPlayerFieldControls();
    DestroyTask(taskId);
}
#endif
