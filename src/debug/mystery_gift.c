#include "global.h"

#if DEBUG
#include "debug.h"
#include "mystery_gift.h"
#include "script.h"
#include "constants/easy_chat.h"
#include "constants/moves.h"
#include "constants/mystery_gift.h"
#include "constants/trainers.h"

extern u8 MysteryEventScript_AuroraTicket[];
extern u8 MysteryEventScript_MysticTicket[];
extern u8 MysteryEventScript_AlteringCave[];
extern u8 MysteryEventScript_SurfPichu[];

extern const struct WonderCard gDebugCard_Debug;
extern const struct WonderCard gDebugCard_Stamp;
extern const struct WonderCard gDebugCard_Battle;
extern const struct WonderCard gDebugCard_AuroraTicket;
extern const struct WonderCard gDebugCard_MysticTicket;
extern const struct WonderCard gDebugCard_AlteringCave;
extern const struct WonderCard gDebugCard_SurfPichu;
extern const struct WonderNews gDebugNews_Sample;
extern const struct WonderNews gDebugNews_Tokyo;
extern const u16 gDebugStamps[][2];

static const struct
{
    const struct WonderCard *card;
    u8 *script;
} sCards[] =
{
    { &gDebugCard_Debug,        NULL },
    { &gDebugCard_Stamp,        NULL },
    { &gDebugCard_Battle,       NULL },
    { &gDebugCard_AuroraTicket, MysteryEventScript_AuroraTicket },
    { &gDebugCard_MysticTicket, MysteryEventScript_MysticTicket },
    { &gDebugCard_AlteringCave, MysteryEventScript_AlteringCave },
    { &gDebugCard_SurfPichu,    MysteryEventScript_SurfPichu },
};

static const struct WonderNews *const sNews[] =
{
    &gDebugNews_Sample,
    &gDebugNews_Tokyo,
};

static const u16 *const sStamps[] =
{
    gDebugStamps[0],
    gDebugStamps[1],
    gDebugStamps[2],
    gDebugStamps[3],
    gDebugStamps[4],
    gDebugStamps[5],
    gDebugStamps[6],
};

#include "../data/debug/mystery_gift.h"

void Debug_SaveWonderCard(u32 index)
{
    if (index >= ARRAY_COUNT(sCards))
        index = 0;
    SaveWonderCard(sCards[index].card);
    InitRamScript_NoObjectEvent(sCards[index].script, 1000);
}

void Debug_SaveWonderNews(u32 index)
{
    if (index >= ARRAY_COUNT(sNews))
        index = 0;
    SaveWonderNews(sNews[index]);
}

bool32 Debug_TrySaveStamp(u32 index)
{
    if (GetSavedWonderCard()->type != CARD_TYPE_STAMP || index >= ARRAY_COUNT(sStamps)
     || MysteryGift_TrySaveStamp(sStamps[index]) != TRUE)
        return FALSE;
    return TRUE;
}
#endif
