@ These are event scripts. They should not be moved to C.

#include "constants/global.h"
#include "constants/flags.h"
#include "constants/moves.h"
#include "constants/songs.h"
#include "constants/species.h"
#include "constants/vars.h"
#include "constants/items.h"
#include "constants/region_map_sections.h"
	.include "asm/macros.inc"
	.include "asm/macros/event.inc"
	.include "constants/constants.inc"

	.set STR_VAR_1, 0
	.set STR_VAR_2, 1
	.set STR_VAR_3, 2

	.section .rodata
	.align 2
MysteryEventScript_StampCard::
	setvaddress MysteryEventScript_StampCard
	setorcopyvar VAR_RESULT, 0x1
	specialvar VAR_0x8008, GetMysteryGiftCardStat
	setorcopyvar VAR_RESULT, 0x0
	specialvar VAR_0x8009, GetMysteryGiftCardStat
	subvar VAR_0x8008, VAR_0x8009
	buffernumberstring STR_VAR_1, VAR_0x8008
	lock
	faceplayer
	vmessage sText_MysteryGiftStampCard
	waitmessage
	waitbuttonpress
	release
	end
sText_MysteryGiftStampCard:
	.string "スタンプカードの　ごりよう\n"
	.string "ありがとう　ございます\p"
	.string "のこり　あと　{STR_VAR_1}つ\n"
	.string "がんばって　あつめて　ください！$"
MysteryEventScript_SurfPichu::
	setvaddress MysteryEventScript_SurfPichu
	vgoto_if_unset FLAG_MYSTERY_GIFT_DONE, SurfPichu_GiveIfPossible
	returnram
SurfPichu_GiveIfPossible:
	specialvar VAR_EVENT_PICHU_SLOT, CalculatePlayerPartyCount
	vgoto_if_eq VAR_EVENT_PICHU_SLOT, 6, SurfPichu_FullParty
	setflag FLAG_MYSTERY_GIFT_DONE
	vcall SurfPichu_GiveEgg
	lock
	faceplayer
	vmessage sText_MysteryGiftEgg
	waitmessage
	waitbuttonpress
	playfanfare MUS_OBTAIN_ITEM
	waitfanfare
	release
	end
SurfPichu_FullParty:
	lock
	faceplayer
	vmessage sText_FullParty
	waitmessage
	waitbuttonpress
	release
	end
SurfPichu_GiveEgg:
	giveegg SPECIES_PICHU
	setmonmodernfatefulencounter VAR_EVENT_PICHU_SLOT
	setmonmetlocation VAR_EVENT_PICHU_SLOT, METLOC_FATEFUL_ENCOUNTER
	vgoto_if_eq VAR_EVENT_PICHU_SLOT, 1, SurfPichu_Slot1
	vgoto_if_eq VAR_EVENT_PICHU_SLOT, 2, SurfPichu_Slot2
	vgoto_if_eq VAR_EVENT_PICHU_SLOT, 3, SurfPichu_Slot3
	vgoto_if_eq VAR_EVENT_PICHU_SLOT, 4, SurfPichu_Slot4
	vgoto_if_eq VAR_EVENT_PICHU_SLOT, 5, SurfPichu_Slot5
	return
SurfPichu_Slot1:
	setmonmove 1, 2, MOVE_SURF
	return
SurfPichu_Slot2:
	setmonmove 2, 2, MOVE_SURF
	return
SurfPichu_Slot3:
	setmonmove 3, 2, MOVE_SURF
	return
SurfPichu_Slot4:
	setmonmove 4, 2, MOVE_SURF
	return
SurfPichu_Slot5:
	setmonmove 5, 2, MOVE_SURF
	return
sText_MysteryGiftEgg:
	.string "ふしぎなおくりもの　を　ごりよう\n"
	.string "いただき　ありがとう　ございます！\p"
	.string "どうぞ　ポケモンセンター　から\n"
	.string "この　ポケモンの　たまごを\l"
	.string "プレゼント　いたします！\p"
	.string "だいじに　そだてて\n"
	.string "ください！$"
sText_FullParty:
	.string "おや　てもちが\n"
	.string "いっぱいの　ようですね\p"
	.string "ポケモンを　パソコンに　あずけてから\n"
	.string "もういちど　おこしください$"
MysteryEventScript_VisitingTrainer::
	setvaddress MysteryEventScript_VisitingTrainer
	special ValidateEReaderTrainer
	vgoto_if_eq VAR_RESULT, 0, MysteryEventScript_VisitingTrainerArrived
	lock
	faceplayer
	vmessage sText_MysteryGiftVisitingTrainer
	waitmessage
	waitbuttonpress
	release
	end
MysteryEventScript_VisitingTrainerArrived:
	lock
	faceplayer
	vmessage sText_MysteryGiftVisitingTrainer_2
	waitmessage
	waitbuttonpress
	release
	end
sText_MysteryGiftVisitingTrainer:
	.string "ふしぎなおくりもの　を　ごりよう\n"
	.string "いただき　ありがとう　ございます\p"
	.string "この　ふしぎなカードを　もっていると\n"
	.string "フレンドリーショップの　アンケートで\p"
	.string "いろいろな　トレーナーを　ナナシマに\n"
	.string "よぶことが　できますよ！\p"
	.string "‥‥ないしょで　ひとつ　アンケートの\n"
	.string "あいことばを　おしえて　あげましょう\p"
	.string "「すごい　トレーナー\n"
	.string "　くれ　くれ」\p"
	.string "このことばを　アンケートに　かいて\n"
	.string "ぜひ　ジョイスポットと\l"
	.string "つうしんして　みてください！$"
sText_MysteryGiftVisitingTrainer_2:
	.string "ふしぎなおくりもの　を　ごりよう\n"
	.string "いただき　ありがとう　ございます\p"
	.string "ナナシマに　トレーナーが\n"
	.string "きている　ようですよ\p"
	.string "ぜひ　たいせんを\n"
	.string "たのしんで　くださいませ！\p"
	.string "ほかの　あいことば　でも\n"
	.string "べつの　トレーナーが　よべますので\p"
	.string "あいことばを　いろいろと\n"
	.string "さがして　みて　ください$"
MysteryEventScript_BattleCard::
	setvaddress MysteryEventScript_BattleCard
	vgoto_if_set FLAG_MYSTERY_GIFT_DONE, MysteryEventScript_BattleCardInfo
	setorcopyvar VAR_RESULT, 0x2
	specialvar VAR_0x8008, GetMysteryGiftCardStat
	vgoto_if_ne VAR_0x8008, 3, MysteryEventScript_BattleCardInfo
	lock
	faceplayer
	vmessage sText_MysteryGiftBattleCountCard_2
	waitmessage
	waitbuttonpress
	giveitem ITEM_POTION, 1
	release
	setflag FLAG_MYSTERY_GIFT_DONE
	end
MysteryEventScript_BattleCardInfo:
	lock
	faceplayer
	vmessage sText_MysteryGiftBattleCountCard
	waitmessage
	waitbuttonpress
	release
	end
sText_MysteryGiftBattleCountCard:
	.string "ふしぎなおくりもの　を　ごりよう\n"
	.string "いただき　ありがとう　ございます\p"
	.string "あなたの　もっている\n"
	.string "たいせん　カウント　カード　は\p"
	.string "おなじ　カードを　もっている\n"
	.string "トレーナーと　たいせん　することで\l"
	.string "せいせきが　きろくされて　いきます\p"
	.string "ぜひ　おなじ　カードをもつ\n"
	.string "トレーナーと　たいせん　してください\p"
	.string "また　ニュースを　よみこむことで\n"
	.string "ランキングを　みれますので\l"
	.string "ぜひ　ごりよう　ください！$"
sText_MysteryGiftBattleCountCard_2:
	.string "ふしぎなおくりもの　を　ごりよう\n"
	.string "いただき　ありがとう　ございます\p"
	.string "おめでとう　ございます！\p"
	.string "ただいま　たいせんで　3しょうした\n"
	.string "トレーナーには　プレゼントを\l"
	.string "さしあげて　います！\p"
	.string "これからも　どんどん\n"
	.string "たいせんを　たのしんで　ください！$"
MysteryEventScript_AuroraTicket::
	setvaddress MysteryEventScript_AuroraTicket
	lock
	faceplayer
	vgoto_if_set FLAG_RECEIVED_AURORA_TICKET, AuroraTicket_Obtained
	vgoto_if_set FLAG_FOUGHT_DEOXYS, AuroraTicket_Obtained
	checkitem ITEM_AURORA_TICKET, 1
	vgoto_if_eq VAR_RESULT, 1, AuroraTicket_Obtained
	vmessage sText_AuroraTicket1
	waitmessage
	waitbuttonpress
	checkitemspace ITEM_AURORA_TICKET, 1
	vgoto_if_eq VAR_RESULT, 0, AuroraTicket_NoBagSpace
	giveitem ITEM_AURORA_TICKET, 1
	setflag FLAG_ENABLE_SHIP_BIRTH_ISLAND
	setflag FLAG_RECEIVED_AURORA_TICKET
	vmessage sText_AuroraTicket2
	waitmessage
	waitbuttonpress
	release
	end
AuroraTicket_NoBagSpace:
	vmessage sText_AuroraTicketNoPlace
	waitmessage
	waitbuttonpress
	release
	end
AuroraTicket_Obtained:
	vmessage sText_AuroraTicketGot
	waitmessage
	waitbuttonpress
	release
	end
sText_AuroraTicket1:
	.string "ふしぎなおくりもの　を　ごりよう\n"
	.string "いただき　ありがとう　ございます！\l"
	.string "{PLAYER}さま　ですね\p"
	.string "あなたさま　あてに\n"
	.string "この　チケットが\l"
	.string "おくられて　きました$"
sText_AuroraTicket2:
	.string "クチバシティの　ふなつきば　で\n"
	.string "つかえる　ようですね\p"
	.string "ぜひ　ごりよう　してみては\n"
	.string "いかがでしょうか？$"
sText_AuroraTicketGot:
	.string "ふしぎなおくりもの　を　ごりよう\n"
	.string "いただき　ありがとう　ございました$"
sText_AuroraTicketNoPlace:
	.string "しかし　{PLAYER}さま！\n"
	.string "たいせつなものが　いっぱい　です\p"
	.string "パソコンに　あずけてから\n"
	.string "また　きてください$"
MysteryEventScript_MysticTicket::
	setvaddress MysteryEventScript_MysticTicket
	lock
	faceplayer
	vgoto_if_set FLAG_RECEIVED_MYSTIC_TICKET, MysticTicket_Obtained
	vgoto_if_set FLAG_FOUGHT_LUGIA, MysticTicket_Obtained
	vgoto_if_set FLAG_FOUGHT_HO_OH, MysticTicket_Obtained
	checkitem ITEM_MYSTIC_TICKET, 1
	vgoto_if_eq VAR_RESULT, 1, MysticTicket_Obtained
	vmessage sText_MysticTicket2
	waitmessage
	waitbuttonpress
	checkitemspace ITEM_MYSTIC_TICKET, 1
	vgoto_if_eq VAR_RESULT, 0, MysticTicket_NoBagSpace
	giveitem ITEM_MYSTIC_TICKET, 1
	setflag FLAG_ENABLE_SHIP_NAVEL_ROCK
	setflag FLAG_RECEIVED_MYSTIC_TICKET
	vmessage sText_MysticTicket1
	waitmessage
	waitbuttonpress
	release
	end
MysticTicket_NoBagSpace:
	vmessage sText_MysticTicketNoPlace
	waitmessage
	waitbuttonpress
	release
	end
MysticTicket_Obtained:
	vmessage sText_MysticTicketGot
	waitmessage
	waitbuttonpress
	release
	end
sText_MysticTicket2:
	.string "ふしぎなおくりもの　を　ごりよう\n"
	.string "いただき　ありがとう　ございます！\l"
	.string "{PLAYER}さま　ですね\p"
	.string "あなたさま　あてに\n"
	.string "この　チケットが\l"
	.string "おくられて　きました$"
sText_MysticTicket1:
	.string "クチバシティの　ふなつきば　で\n"
	.string "つかえる　ようですね\p"
	.string "ぜひ　ごりよう　してみては\n"
	.string "いかがでしょうか？$"
sText_MysticTicketGot:
	.string "ふしぎなおくりもの　を　ごりよう\n"
	.string "いただき　ありがとう　ございました$"
sText_MysticTicketNoPlace:
	.string "しかし　{PLAYER}さま！\n"
	.string "たいせつなものが　いっぱい　です\p"
	.string "パソコンに　あずけてから\n"
	.string "また　きてください$"
MysteryEventScript_AlteringCave::
	setvaddress MysteryEventScript_AlteringCave
	addvar VAR_ALTERING_CAVE_WILD_SET, 0x1
	vgoto_if_ne VAR_ALTERING_CAVE_WILD_SET, 10, MysteryEventScript_AlteringCave_
	setvar VAR_ALTERING_CAVE_WILD_SET, 0x0
MysteryEventScript_AlteringCave_:
	lock
	faceplayer
	vmessage sText_MysteryGiftAlteringCave
	waitmessage
	waitbuttonpress
	release
	end
sText_MysteryGiftAlteringCave:
	.string "ふしぎなおくりもの　を　ごりよう\n"
	.string "いただき　ありがとう　ございます！\p"
	.string "さいきん　はずれのしま　にある\n"
	.string "へんげのどうくつ　で\p"
	.string "めずらしい　ポケモンが　でる　という\n"
	.string "うわさが　ながれてる　ようです\p"
	.string "ぜひ　いって　たしかめて　みては\n"
	.string "いかがで　しょうか？$"
