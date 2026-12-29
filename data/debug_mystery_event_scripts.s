	.if DEBUG
#include "constants/easy_chat.h"
#include "constants/global.h"
#include "constants/decorations.h"
#include "constants/items.h"
#include "constants/species.h"
#include "constants/vars.h"
	.include "asm/macros.inc"
	.include "constants/constants.inc"
	.include "asm/macros/event.inc"
	.include "asm/macros/mystery_event_script.inc"

	.set STR_VAR_1, 0
	.set MEVENT_STATUS_SUCCESS, 2
	.set MEVENT_STATUS_FAILURE, 3
	.set MEVENT_STATUS_FF, 0xff
	.ifdef FIRERED
	.set VERSION_MASK, 1
	.else
	.set VERSION_MASK, 2
	.endif

	.section .rodata

gDebugMysteryEventEnigmaBerryScript::
	me_checkcompat gDebugMysteryEventEnigmaBerryScript, 1, 1, 1, VERSION_MASK
	me_checksum 0x0, sDebugMysteryEventEnigmaBerryPayload, sDebugMysteryEventEnigmaBerryPayloadEnd
sDebugMysteryEventEnigmaBerryPayload:
	me_setenigmaberry gDebugMysteryEventEnigmaBerryData
	me_end

gDebugMysteryEventEnigmaBerryData::
	.space 0x530
sDebugMysteryEventEnigmaBerryPayloadEnd:
	.size sDebugMysteryEventEnigmaBerryPayload, sDebugMysteryEventEnigmaBerryPayloadEnd - sDebugMysteryEventEnigmaBerryPayload
gDebugMysteryEventEnigmaBerryScriptEnd::

gDebugMysteryEventLuvdiscGiftScript::
	me_checkcompat gDebugMysteryEventLuvdiscGiftScript, 1, 1, 1, VERSION_MASK
	me_runscript sDebugMysteryEventLuvdiscGiftResultScript
	me_setmsg MEVENT_STATUS_SUCCESS, sText_DebugMysteryEventLuvdiscGiftReceived
	me_setmsg MEVENT_STATUS_FAILURE, sText_DebugMysteryEventLuvdiscGiftPartyFull
	me_end

sDebugMysteryEventLuvdiscGiftResultScript:
	setvaddress sDebugMysteryEventLuvdiscGiftResultScript
	getpartysize
	compare VAR_RESULT, PARTY_SIZE
	vgoto_if_eq sDebugMysteryEventLuvdiscGiftPartyFull
	givemon SPECIES_LUVDISC, 15, ITEM_BERRY_JUICE
	setmysteryeventstatus MEVENT_STATUS_SUCCESS
	end

sDebugMysteryEventLuvdiscGiftPartyFull:
	setmysteryeventstatus MEVENT_STATUS_FAILURE
	end

sText_DebugMysteryEventLuvdiscGiftReceived:
	.string "てもちに ポケモンが\n"
	.string "いっぴき くわわった！$"

sText_DebugMysteryEventLuvdiscGiftPartyFull:
	.string "てもちが いっぱい です\n"
	.string "ポケモンを もらえませんでした$"

gDebugMysteryEventMarineRibbonScript::
	me_checkcompat gDebugMysteryEventMarineRibbonScript, 1, 1, 1, VERSION_MASK
	me_crc 0x0, sDebugMysteryEventMarineRibbonPayload, sDebugMysteryEventMarineRibbonPayloadEnd
sDebugMysteryEventMarineRibbonPayload:
	me_giveribbon 0, 0x1
	me_end
sDebugMysteryEventMarineRibbonPayloadEnd:
	.size sDebugMysteryEventMarineRibbonPayload, sDebugMysteryEventMarineRibbonPayloadEnd - sDebugMysteryEventMarineRibbonPayload
gDebugMysteryEventMarineRibbonScriptEnd::

gDebugMysteryEventNationalDexScript::
	me_checkcompat gDebugMysteryEventNationalDexScript, 1, 1, 1, VERSION_MASK
	me_crc 0x0, sDebugMysteryEventNationalDexPayload, sDebugMysteryEventNationalDexPayloadEnd
sDebugMysteryEventNationalDexPayload:
	me_givenationaldex
	me_end
sDebugMysteryEventNationalDexPayloadEnd:
	.size sDebugMysteryEventNationalDexPayload, sDebugMysteryEventNationalDexPayloadEnd - sDebugMysteryEventNationalDexPayload
gDebugMysteryEventNationalDexScriptEnd::

gDebugMysteryEventRareWordScript::
	me_checkcompat gDebugMysteryEventRareWordScript, 1, 1, 1, VERSION_MASK
	me_crc 0x0, sDebugMysteryEventRareWordPayload, sDebugMysteryEventRareWordPayloadEnd
sDebugMysteryEventRareWordPayload:
	me_addrareword EC_INDEX(EC_WORD_YES_SIR_EXCL)
	me_end
sDebugMysteryEventRareWordPayloadEnd:
	.size sDebugMysteryEventRareWordPayload, sDebugMysteryEventRareWordPayloadEnd - sDebugMysteryEventRareWordPayload
gDebugMysteryEventRareWordScriptEnd::

gDebugMysteryEventPokemonGiftScript::
	me_checkcompat gDebugMysteryEventPokemonGiftScript, 1, 1, 1, VERSION_MASK
	me_crc 0x0, sDebugMysteryEventPokemonGiftPayload, sDebugMysteryEventPokemonGiftPayloadEnd
sDebugMysteryEventPokemonGiftPayload:
	me_givepokemon gDebugMysteryEventPokemonGiftData
	me_end

gDebugMysteryEventPokemonGiftData::
	.space 100

gDebugMysteryEventPokemonGiftMailData::
	.space 36
sDebugMysteryEventPokemonGiftPayloadEnd:
	.size sDebugMysteryEventPokemonGiftPayload, sDebugMysteryEventPokemonGiftPayloadEnd - sDebugMysteryEventPokemonGiftPayload
gDebugMysteryEventPokemonGiftScriptEnd::

gDebugMysteryEventEReaderTrainerScript::
	me_checkcompat gDebugMysteryEventEReaderTrainerScript, 1, 1, 1, VERSION_MASK
	me_addtrainer gDebugMysteryEventEReaderTrainerData
	me_end

gDebugMysteryEventEReaderTrainerData::
	.space 256
gDebugMysteryEventEReaderTrainerScriptEnd::

gDebugMysteryEventResetRtcScript::
	me_checkcompat gDebugMysteryEventResetRtcScript, 1, 1, 1, VERSION_MASK
	me_enableresetrtc
	me_end
gDebugMysteryEventResetRtcScriptEnd::

gDebugMysteryEventGanlonBerryScript::
	me_checkcompat gDebugMysteryEventGanlonBerryScript, 1, 1, 1, VERSION_MASK
	me_checksum 0x0, sDebugMysteryEventGanlonBerryPayload, sDebugMysteryEventGanlonBerryPayloadEnd
sDebugMysteryEventGanlonBerryPayload:
	@ Only the RAM script pointers are present in this template.
	.4byte sDebugMysteryEventGanlonBerryRamScript, sDebugMysteryEventGanlonBerryRamScriptEnd
	me_setmsg MEVENT_STATUS_FF, sText_DebugMysteryEventGanlonBerryCollect
	me_setstatus MEVENT_STATUS_SUCCESS
	me_end

sText_DebugMysteryEventGanlonBerryCollect:
	.string "トウカジムの パパに\n"
	.string "あいに いってね$"

sDebugMysteryEventGanlonBerryRamScript:
	setvaddress sDebugMysteryEventGanlonBerryRamScript
	checkitem ITEM_GANLON_BERRY, 0x1
	compare VAR_RESULT, TRUE
	vgoto_if_eq sDebugMysteryEventGanlonBerryAlreadyReceived
	checkpcitem ITEM_GANLON_BERRY, 0x1
	compare VAR_RESULT, TRUE
	vgoto_if_eq sDebugMysteryEventGanlonBerryAlreadyReceived
	lock
	faceplayer
	vmessage sText_DebugMysteryEventGanlonBerryReceived
	waitmessage
	waitbuttonpress
	setorcopyvar VAR_0x8000, ITEM_GANLON_BERRY
	setorcopyvar VAR_0x8001, 0x1
	callstd STD_OBTAIN_ITEM
	release
	endram
sDebugMysteryEventGanlonBerryAlreadyReceived:
	returnram

sText_DebugMysteryEventGanlonBerryReceived:
	.string "パパ『やあ {PLAYER}！\p"
	.string "めずらしい きのみを てに いれたから\n"
	.string "プレゼント するよ！$"

sDebugMysteryEventGanlonBerryPayloadEnd:
	.size sDebugMysteryEventGanlonBerryPayload, sDebugMysteryEventGanlonBerryPayloadEnd - sDebugMysteryEventGanlonBerryPayload
sDebugMysteryEventGanlonBerryRamScriptEnd:
	.size sDebugMysteryEventGanlonBerryRamScript, sDebugMysteryEventGanlonBerryRamScriptEnd - sDebugMysteryEventGanlonBerryRamScript
gDebugMysteryEventGanlonBerryScriptEnd::

gDebugMysteryEventRegisteelDollScript::
	me_checkcompat gDebugMysteryEventRegisteelDollScript, 1, 1, 1, VERSION_MASK
	me_crc 0x0, sDebugMysteryEventRegisteelDollPayload, sDebugMysteryEventRegisteelDollPayloadEnd
sDebugMysteryEventRegisteelDollPayload:
	me_runscript sDebugMysteryEventRegisteelDollResultScript
	me_end

sDebugMysteryEventRegisteelDollResultScript:
	setvaddress sDebugMysteryEventRegisteelDollResultScript
	bufferdecorationname STR_VAR_1, DECOR_REGISTEEL_DOLL
	adddecoration DECOR_REGISTEEL_DOLL
	compare VAR_RESULT, FALSE
	vgoto_if_eq sDebugMysteryEventRegisteelDollNoRoom
	vbuffermessage sText_DebugMysteryEventRegisteelDollReceived
	setmysteryeventstatus MEVENT_STATUS_SUCCESS
	end

sDebugMysteryEventRegisteelDollNoRoom:
	vbuffermessage sText_DebugMysteryEventRegisteelDollNoRoom
	setmysteryeventstatus MEVENT_STATUS_FAILURE
	end

sText_DebugMysteryEventRegisteelDollReceived:
	.string "{STR_VAR_1}が おくられて きた！$"

sText_DebugMysteryEventRegisteelDollNoRoom:
	.string "{STR_VAR_1}を いれる\n"
	.string "ばしょが あいて いなかった‥$"

sDebugMysteryEventRegisteelDollPayloadEnd:
	.size sDebugMysteryEventRegisteelDollPayload, sDebugMysteryEventRegisteelDollPayloadEnd - sDebugMysteryEventRegisteelDollPayload
gDebugMysteryEventRegisteelDollScriptEnd::

gDebugMysteryEventRecordMixingGiftScript::
	me_checkcompat gDebugMysteryEventRecordMixingGiftScript, 1, 1, 1, VERSION_MASK
	me_crc 0x0, gDebugMysteryEventRecordMixingGiftData, gDebugMysteryEventRecordMixingGiftDataEnd
gDebugMysteryEventRecordMixingGiftData::
	me_setrecordmixinggift 0x1, 0x3, ITEM_POTION
	me_end
gDebugMysteryEventRecordMixingGiftDataEnd:
	.size gDebugMysteryEventRecordMixingGiftData, gDebugMysteryEventRecordMixingGiftDataEnd - gDebugMysteryEventRecordMixingGiftData
gDebugMysteryEventRecordMixingGiftScriptEnd::
	.endif
