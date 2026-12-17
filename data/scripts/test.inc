Test_EventScript_NPC::
	msgbox Test_Text_WelcomeToWorldOfPokemon, MSGBOX_NPC
	end

EventScript_TestSignpostMsg::
	msgbox Test_Text_ThisIsASignpost, MSGBOX_SIGN
	end

Test_EventScript_CoordEvent::
	msgbox Test_Text_ThisIsACoordEvent, MSGBOX_SIGN
	end

Test_Text_WelcomeToWorldOfPokemon::
	.string "テストよう　メッセージです！\n"
	.string "ポケモンの　せかいへ　ようこそ！$"

Test_Text_ThisIsASignpost::
	.string "テストよう　メッセージです！\n"
	.string "かんばん　です$"

Test_Text_ThisIsACoordEvent::
	.byte 0x63, 0x5D, 0x64, 0x26, 0x03, 0x00, 0x72, 0xA0, 0x5E, 0xAE, 0x8D, 0x44
	.byte 0x0D, 0xAB, 0xFE, 0x3C, 0x1B, 0x36, 0x03, 0x00, 0x61, 0x82, 0xA0, 0x58
	.byte 0x19, 0x00, 0x52, 0x99, 0x7E, 0x64, 0x44, 0x0D, 0xFF

	.align 2
Test_Text_Empty::
	.string "$"
