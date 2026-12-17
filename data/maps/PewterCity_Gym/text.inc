PewterCity_Gym_Text_BrockIntro::
	.string "きたな！\n"
	.string "おれは　ニビ　ポケモン　ジム\l"
	.string "リーダーの　タケシ！\p"
	.string "おれの　かたい　いしは\n"
	.string "おれの　ポケモンにも　あらわれる！\l"
	.string "かたくて　がまん　づよい！\p"
	.string "そう！　つかうのは\n"
	.string "いわ　タイプ　ばっかりだ！\p"
	.string "ふはは！\n"
	.string "まけると　わかってて　たたかうか！\l"
	.string "ポケモン　トレーナーの　さがだな\l"
	.string "いいだろう！\l"
	.string "かかって　こい！{PLAY_BGM}{MUS_ENCOUNTER_GYM_LEADER}$"

@ NOTE: This defeat text actually causes a buffer overflow. It's too long for the gDisplayedStringBattle
@ buffer that it's put into, and it stomps all over the gBattleTextBuffs after, as well as the otherwise
@ unused array after that, sFlickerArray. Perhaps that's the reason why said array exists.
PewterCity_Gym_Text_BrockDefeat::
	.string "きみを\n"
	.string "みくびって　いた　ようだ\p"
	.string "ぼくに　かった　あかしに\n"
	.string "ポケモン　リーグ　こうにん\l"
	.string "グレー　バッジを　さずけよう！\p"
	.string "{FONT_NORMAL}{PLAYER}は　タケシから\n"
	.string "グレー　バッジを　もらった！{PAUSE_MUSIC}{PLAY_BGM}{MUS_OBTAIN_BADGE}{PAUSE 0xFE}{PAUSE 0x56}{RESUME_MUSIC}\p"
	.string "{FONT_MALE}グレー　バッジを　つけてると\n"
	.string "それだけで\l"
	.string "きみの　ポケモンは　つよくなる！\p"
	.string "フラッシュ　という　わざを\n"
	.string "もっている　ポケモンは\l"
	.string "たたかって　なくても　フラッシュを\l"
	.string "つかえる　ように　なる！$"

PewterCity_Gym_Text_TakeThisWithYou::
	.string "あと…　そうだ！\n"
	.string "これを　きみに　あげよう！$"

PewterCity_Gym_Text_ReceivedTM39FromBrock::
	.string "{PLAYER}は　タケシから\n"
	.string "わざマシン39を　もらった！$"

PewterCity_Gym_Text_ExplainTM39::
	.string "わざマシンを　つかうと　ポケモンは\n"
	.string "すぐ　その　わざを　おぼえる！\l"
	.string "ただし　マシンは　つかい　すてだ！\l"
	.string "どの　ポケモンに　おぼえさせるか\l"
	.string "よく　かんがえた　ほうが　いい\p"
	.string "ところで…\n"
	.string "わざマシン39には\l"
	.string "がんせきふうじ　が　はいっている！\p"
	.string "いわを　あいてに　なげつけて\n"
	.string "すばやさを　さげて　しまう\l"
	.string "おもしろい　わざだ！$"

PewterCity_Gym_Text_BrockPostBattle::
	.string "この　ひろい　せかいでは\n"
	.string "いろんな　やつが　ポケモンで\l"
	.string "たたかいを　くりひろげてる！\p"
	.string "きみには\n"
	.string "ポケモン　トレーナーの\l"
	.string "さいのうが　ある　ようだ！\p"
	.string "ハナダ　シティの　ジムにも　いき\n"
	.string "きみの　ちからを\l"
	.string "ためして　みると　いい$"

PewterCity_Gym_Text_DontHaveRoomForThis::
	.string "もちものが　いっぱいだ$"

PewterCity_Gym_Text_LiamIntro::
	.string "まちなー！\p"
	.string "こどもが　なんの　ようだ！\n"
	.string "タケシさんに　ちょうせん　なんて\l"
	.string "10000こうねん　はやいんだよ！$"

PewterCity_Gym_Text_LiamDefeat::
	.string "しまった！\p"
	.string "10000こうねんは…　…\n"
	.string "じかん　じゃない！\l"
	.string "…　…　きょり　だ！$"

PewterCity_Gym_Text_LiamPostBattle::
	.string "おまえ　なかなか　やるな！\n"
	.string "タケシさん　ほどじゃ　ないけどな$"

PewterCity_Gym_Text_LetMeTakeYouToTheTop::
	.string "おっす！\n"
	.string "ポケモン　チャンピオンを\l"
	.string "めざして　みないか？\p"
	.string "おれは　トレーナー　じゃない\n"
	.string "しかし　かつ　ために　ばっちり\l"
	.string "アドバイス　できるぜ！\p"
	.string "な…！　いっしょに\n"
	.string "ポケモン　チャンピオン　めざそうぜ$"

PewterCity_Gym_Text_LetsGetHappening::
	.string "よっしゃーッ！\n"
	.string "じゃ　さっそく…！$"

PewterCity_Gym_Text_TryDifferentPartyOrders::
	.string "しょうぶの　さいしょに　とびだす\n"
	.string "ポケモンは…\l"
	.string "ポケモン　リストの\l"
	.string "ひだりがわの　やつだ！\p"
	.string "リストの　じゅんばんを　かえれば\n"
	.string "ゆうりに　なることも　ある！\l"
	.string "ためして　みなよ！$"

PewterCity_Gym_Text_ItsFreeLetsGetHappening::
	.string "えんりょは　いらんぜ！\n"
	.string "じゃ　さっそく…！$"

PewterCity_Gym_Text_YoureChampMaterial::
	.string "さすがだな！\n"
	.string "この　ちょうしで　めざせ！\l"
	.string "ポケモン　チャンピオン！$"

PewterCity_Gym_Text_GymStatue::
	.string "ニビ　ポケモン　ジム\n"
	.string "タケシ　にんてい　トレーナー！\l"
	.string "{RIVAL}$"

PewterCity_Gym_Text_GymStatuePlayerWon::
	.string "ニビ　ポケモン　ジム\n"
	.string "タケシ　にんてい　トレーナー！\l"
	.string "{RIVAL}　{PLAYER}$"

