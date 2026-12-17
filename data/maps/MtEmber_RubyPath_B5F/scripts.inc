MtEmber_RubyPath_B5F_MapScripts::
	.byte 0

MtEmber_RubyPath_B5F_EventScript_BrailleMessage::
	lockall
	setvar VAR_0x8005, 130
	braillemessage_wait Braille_Text_Everything, 7
	braillemessage_wait Braille_Text_HasMeaning1, 7
	braillemessage_wait Braille_Text_Existence, 7
	braillemessage_wait Braille_Text_HasMeaning2, 7
	braillemessage_wait Braille_Text_BeingAlive, 8
	braillemessage_wait Braille_Text_HasMeaning3, 7
	braillemessage_wait Braille_Text_HaveDreams, 6
	braillemessage Braille_Text_UsePower
	waitbuttonpress
	releaseall
	end
