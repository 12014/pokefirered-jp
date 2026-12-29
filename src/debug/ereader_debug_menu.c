#include "global.h"

#if DEBUG
#include "debug.h"
#include "load_save.h"
#include "mail_data.h"
#include "mystery_event_script.h"
#include "new_game.h"
#include "pokemon.h"
#include "string_util.h"
#include "strings.h"
#include "constants/items.h"
#include "constants/region_map_sections.h"
#include "constants/species.h"

extern u8 gDebugMysteryEventLuvdiscGiftScript[];
extern u8 gDebugMysteryEventEnigmaBerryScript[];
extern u8 gDebugMysteryEventEnigmaBerryData[];
extern u8 gDebugMysteryEventEnigmaBerryScriptEnd[];
extern u8 gDebugMysteryEventMarineRibbonScript[];
extern u8 gDebugMysteryEventMarineRibbonScriptEnd[];
extern u8 gDebugMysteryEventNationalDexScript[];
extern u8 gDebugMysteryEventNationalDexScriptEnd[];
extern u8 gDebugMysteryEventRareWordScript[];
extern u8 gDebugMysteryEventRareWordScriptEnd[];
extern u8 gDebugMysteryEventPokemonGiftScript[];
extern u8 gDebugMysteryEventPokemonGiftData[];
extern u8 gDebugMysteryEventPokemonGiftMailData[];
extern u8 gDebugMysteryEventPokemonGiftScriptEnd[];
extern u8 gDebugMysteryEventEReaderTrainerScript[];
extern u8 gDebugMysteryEventEReaderTrainerData[];
extern u8 gDebugMysteryEventEReaderTrainerScriptEnd[];
extern u8 gDebugMysteryEventResetRtcScript[];
extern u8 gDebugMysteryEventResetRtcScriptEnd[];
extern u8 gDebugMysteryEventGanlonBerryScript[];
extern u8 gDebugMysteryEventGanlonBerryScriptEnd[];
extern u8 gDebugMysteryEventRegisteelDollScript[];
extern u8 gDebugMysteryEventRecordMixingGiftScript[];
extern u8 gDebugMysteryEventRecordMixingGiftData[];
extern u8 gDebugMysteryEventRecordMixingGiftScriptEnd[];

size_t BuildDebugMysteryEventMarineRibbonScript(u8 *dest)
{
    size_t size = gDebugMysteryEventMarineRibbonScriptEnd - gDebugMysteryEventMarineRibbonScript;

    memcpy(dest, gDebugMysteryEventMarineRibbonScript, size);
    TrySetMysteryEventScriptCRC(dest, gDebugMysteryEventMarineRibbonScript);
    return size;
}

size_t BuildDebugMysteryEventRareWordScript(u8 *dest)
{
    size_t size = gDebugMysteryEventRareWordScriptEnd - gDebugMysteryEventRareWordScript;

    memcpy(dest, gDebugMysteryEventRareWordScript, size);
    TrySetMysteryEventScriptCRC(dest, gDebugMysteryEventRareWordScript);
    return size;
}

size_t BuildDebugMysteryEventNationalDexScript(u8 *dest)
{
    size_t size = gDebugMysteryEventNationalDexScriptEnd - gDebugMysteryEventNationalDexScript;

    memcpy(dest, gDebugMysteryEventNationalDexScript, size);
    TrySetMysteryEventScriptCRC(dest, gDebugMysteryEventNationalDexScript);
    return size;
}

size_t BuildDebugMysteryEventResetRtcScript(u8 *dest)
{
    size_t size = gDebugMysteryEventResetRtcScriptEnd - gDebugMysteryEventResetRtcScript;

    memcpy(dest, gDebugMysteryEventResetRtcScript, size);
    return size;
}

size_t BuildDebugMysteryEventGanlonBerryScript(u8 *dest)
{
    size_t size = gDebugMysteryEventGanlonBerryScriptEnd - gDebugMysteryEventGanlonBerryScript;

    memcpy(dest, gDebugMysteryEventGanlonBerryScript, size);
    TrySetMysteryEventScriptChecksum(dest, gDebugMysteryEventGanlonBerryScript);
    return size;
}

size_t BuildDebugMysteryEventRegisteelDollScript(u8 *dest)
{
    // The original builder uses the script start for both boundaries.
    size_t size = 0;

    memcpy(dest, gDebugMysteryEventRegisteelDollScript, size);
    TrySetMysteryEventScriptCRC(dest, gDebugMysteryEventRegisteelDollScript);
    return size;
}

size_t BuildDebugMysteryEventRecordMixingGiftScript(u8 *dest, u16 itemId)
{
    u8 *giftData;
    size_t size = gDebugMysteryEventRecordMixingGiftScriptEnd - gDebugMysteryEventRecordMixingGiftScript;

    memcpy(dest, gDebugMysteryEventRecordMixingGiftScript, size);
    giftData = gDebugMysteryEventRecordMixingGiftData - gDebugMysteryEventRecordMixingGiftScript + dest;
    giftData += 3; // Skip the command byte, gift marker and quantity.
    giftData[0] = itemId;
    giftData[1] = itemId >> 8;
    TrySetMysteryEventScriptCRC(dest, gDebugMysteryEventRecordMixingGiftScript);
    return size;
}

size_t BuildDebugMysteryEventPotionGiftScript(u8 *dest)
{
    return BuildDebugMysteryEventRecordMixingGiftScript(dest, ITEM_POTION);
}

size_t BuildDebugMysteryEventPokeBallGiftScript(u8 *dest)
{
    return BuildDebugMysteryEventRecordMixingGiftScript(dest, ITEM_POKE_BALL);
}

size_t BuildDebugMysteryEventCheriBerryGiftScript(u8 *dest)
{
    return BuildDebugMysteryEventRecordMixingGiftScript(dest, ITEM_CHERI_BERRY);
}

size_t BuildDebugMysteryEventFocusPunchGiftScript(u8 *dest)
{
    return BuildDebugMysteryEventRecordMixingGiftScript(dest, ITEM_TM01_FOCUS_PUNCH);
}

const u8 gText_DebugMysteryEventExternal[] = _("ガイブ");

size_t BuildDebugMysteryEventEnigmaBerryScript(u8 *dest)
{
    u8 *berry = (u8 *)((gDebugMysteryEventEnigmaBerryData - gDebugMysteryEventEnigmaBerryScript) + (u32)dest);
    size_t size = gDebugMysteryEventEnigmaBerryScriptEnd - gDebugMysteryEventEnigmaBerryScript;
    int i;

    for (i = 0; i < 0x1000; i++)
        dest[i] = 0;

    for (i = 0; i < size; i++)
        dest[i] = gDebugMysteryEventEnigmaBerryScript[i];

    Debug_CreateEnigmaBerry((struct ReceivedEnigmaBerry *)berry, gText_DebugMysteryEventExternal, 0, 0);
    TrySetMysteryEventScriptChecksum(dest, gDebugMysteryEventEnigmaBerryScript);
    return size;
}

#define DEBUG_TRAINER_ID 9999

const u8 gText_DebugMysteryEventOtName[] = _("ENGLISH");
const u8 gText_DebugMysteryEventNickname[] = _("TOURNAMENT");
const u32 gDebugMysteryEventTrainerId = DEBUG_TRAINER_ID;

void CreateDebugMysteryEventPokemon(struct Pokemon *mon, u16 species, u8 level, u16 itemId)
{
    u32 heldItem;

    ZeroMonData(mon);
    CreateMon(mon, species, level, USE_RANDOM_IVS, FALSE, 0, OT_ID_PRESET, DEBUG_TRAINER_ID);
    SetMonData(mon, MON_DATA_OT_NAME, gText_DebugMysteryEventOtName);
    SetMonData(mon, MON_DATA_NICKNAME, gText_DebugMysteryEventNickname);
    heldItem = itemId;
    SetMonData(mon, MON_DATA_HELD_ITEM, &heldItem);
}

void CreateDebugMysteryEventMail(struct Pokemon *mon, struct Mail *mail)
{
    u16 itemId;

    ClearMailStruct(mail);
    itemId = GetMonData(mon, MON_DATA_HELD_ITEM);
    if (ItemIsMail(itemId))
    {
        u8 *playerName = mail->playerName;
        u8 *trainerId = mail->trainerId;
        u8 nameBuf[PLAYER_NAME_LENGTH + 1];
        int i;

        for (i = 0; i < MAIL_WORDS_COUNT; i++)
            mail->words[i] = i + 1;

        GetMonData(mon, MON_DATA_OT_NAME, nameBuf);
        StringCopyN(playerName, nameBuf, PLAYER_NAME_LENGTH + 1);

        SetTrainerId(GetMonData(mon, MON_DATA_OT_ID), trainerId);

        mail->species = SpeciesToMailSpecies(GetMonData(mon, MON_DATA_SPECIES), GetMonData(mon, MON_DATA_PERSONALITY));
        mail->itemId = itemId;
    }
}

size_t BuildDebugMysteryEventEggScript(u8 *dest)
{
    struct Mail mail;
    u8 *src = gDebugMysteryEventPokemonGiftScript;
    u8 *end = gDebugMysteryEventPokemonGiftScriptEnd;
    struct Pokemon *mon = gEnemyParty;
    size_t size = end - src;
    u8 dataBuffer[POKEMON_NAME_LENGTH + 1];

    memcpy(dest, src, size);
    CreateDebugMysteryEventPokemon(mon, SPECIES_PIKACHU, 5, ITEM_NONE);
    dataBuffer[0] = TRUE;
    SetMonData(mon, MON_DATA_IS_EGG, dataBuffer);
    dataBuffer[0] = 3;
    SetMonData(mon, MON_DATA_FRIENDSHIP, dataBuffer);
    dataBuffer[0] = METLOC_FATEFUL_ENCOUNTER;
    SetMonData(mon, MON_DATA_MET_LOCATION, dataBuffer);

    StringCopyN(dataBuffer, gText_EggNickname, POKEMON_NAME_LENGTH + 1);
    SetMonData(mon, MON_DATA_NICKNAME, dataBuffer);

    memcpy(gDebugMysteryEventPokemonGiftData - src + dest, mon, sizeof(struct Pokemon));

    memcpy(gDebugMysteryEventPokemonGiftMailData - src + dest, &mail, sizeof(struct Mail));

    return size;
}

size_t BuildDebugMysteryEventUnownScript(u8 *dest)
{
    struct Mail mail;
    u8 *src = gDebugMysteryEventPokemonGiftScript;
    u8 *end = gDebugMysteryEventPokemonGiftScriptEnd;
    struct Pokemon *mon = gEnemyParty;
    size_t size = end - src;

    memcpy(dest, src, size);
    CreateDebugMysteryEventPokemon(mon, SPECIES_UNOWN, 21, ITEM_DREAM_MAIL);
    CreateDebugMysteryEventMail(mon, &mail);

    memcpy(gDebugMysteryEventPokemonGiftData - src + dest, mon, sizeof(struct Pokemon));

    memcpy(gDebugMysteryEventPokemonGiftMailData - src + dest, &mail, sizeof(struct Mail));

    TrySetMysteryEventScriptCRC(dest, src);

    return size;
}

void CreateDebugMysteryEventTrainerParty(void)
{
    CreateDebugMysteryEventPokemon(gPlayerParty + 0, SPECIES_CHARMELEON, 50, ITEM_QUICK_CLAW);
    CreateDebugMysteryEventPokemon(gPlayerParty + 1, SPECIES_WARTORTLE, 50, ITEM_FOCUS_BAND);
    CreateDebugMysteryEventPokemon(gPlayerParty + 2, SPECIES_IVYSAUR, 50, ITEM_LUM_BERRY);
}

const u8 gText_DebugMysteryEventEReaderTrainerName[] = _("カードイー");

size_t BuildDebugMysteryEventEReaderTrainerScript(u8 *dest)
{
    u8 *src = gDebugMysteryEventEReaderTrainerScript;
    size_t size = gDebugMysteryEventEReaderTrainerScriptEnd - src;
    struct BattleTowerEReaderTrainer ereaderTrainer;

    memcpy(dest, src, size);
    SavePlayerParty();
    CreateDebugMysteryEventTrainerParty();
    Debug_CreateEReaderTrainer(&ereaderTrainer, gText_DebugMysteryEventEReaderTrainerName, DEBUG_TRAINER_ID);
    LoadPlayerParty();

    memcpy(gDebugMysteryEventEReaderTrainerData - src + dest, &ereaderTrainer, sizeof(ereaderTrainer));

    return size;
}

static const u8 sText_Pokekokko[] = _("ポケコッコ");
static const u8 sText_Unown[] = _("ポケモン");
static const u8 sText_MarineRibbon[] = _("リボン");
static const u8 sText_NationalDex[] = _("ずかん");
static const u8 sText_RareWord[] = _("かんいかいわ");
static const u8 sText_Egg[] = _("タマゴ");
static const u8 sText_EnigmaBerry[] = _("ナゾのみ");
static const u8 sText_EReaderTrainer[] = _("トレーナー");
static const u8 sText_ResetRtc[] = _("じかんセット");
static const u8 sText_GanlonBerry[] = _("どうぐ");
static const u8 sText_RegisteelDoll[] = _("グッズ");
static const u8 sText_PotionGift[] = _("きずぐすり");
static const u8 sText_PokeBallGift[] = _("Mボール");
static const u8 sText_CheriBerryGift[] = _("クラボ");
static const u8 sText_FocusPunchGift[] = _("マシン01");

static const struct
{
    const u8 *name;
    size_t (*buildScript)(u8 *dest);
} sMysteryEventMenuItems[] =
{
    { sText_Unown, BuildDebugMysteryEventUnownScript },
    { sText_MarineRibbon, BuildDebugMysteryEventMarineRibbonScript },
    { sText_NationalDex, BuildDebugMysteryEventNationalDexScript },
    { sText_RareWord, BuildDebugMysteryEventRareWordScript },
    { sText_Egg, BuildDebugMysteryEventEggScript },
    { sText_EnigmaBerry, BuildDebugMysteryEventEnigmaBerryScript },
    { sText_EReaderTrainer, BuildDebugMysteryEventEReaderTrainerScript },
    { sText_ResetRtc, BuildDebugMysteryEventResetRtcScript },
    { sText_GanlonBerry, BuildDebugMysteryEventGanlonBerryScript },
    { sText_RegisteelDoll, BuildDebugMysteryEventRegisteelDollScript },
    { sText_PotionGift, BuildDebugMysteryEventPotionGiftScript },
    { sText_PokeBallGift, BuildDebugMysteryEventPokeBallGiftScript },
    { sText_CheriBerryGift, BuildDebugMysteryEventCheriBerryGiftScript },
    { sText_FocusPunchGift, BuildDebugMysteryEventFocusPunchGiftScript },
};

static const u32 sMysteryEventMenuItemCount = ARRAY_COUNT(sMysteryEventMenuItems);

static const u8 *const sMysteryEventScripts[] =
{
    gDebugMysteryEventLuvdiscGiftScript,
    gDebugMysteryEventMarineRibbonScript,
    gDebugMysteryEventMarineRibbonScript,
    gDebugMysteryEventNationalDexScript,
    gDebugMysteryEventNationalDexScript,
    gDebugMysteryEventRareWordScript,
    gDebugMysteryEventRareWordScript,
    gDebugMysteryEventPokemonGiftScript,
};
#endif
