@ Note: ROM header data is empty space here.
@       It's populated by gbafix using data provided in the Makefile. 

.global Start
Start:
	b start_vector

	.global RomHeaderNintendoLogo
RomHeaderNintendoLogo:
	.space 156      @ gbafix will input Logo

RomHeaderGameTitle:
	.space 12       @ gbafix will input "POKEMON FIRE"

	.global RomHeaderGameCode
RomHeaderGameCode:
	.space 4        @ gbafix will input "BPRJ"

RomHeaderMakerCode:
	.space 2        @ gbafix will input "01"

RomHeaderMagic:
	.byte 0         @ gbafix will input 0x96

RomHeaderMainUnitCode:
	.byte 0

RomHeaderDeviceType:
	.byte 0

RomHeaderReserved1:
	.space 7

	.global RomHeaderSoftwareVersion
RomHeaderSoftwareVersion:
	.byte 0

RomHeaderChecksum:
	.byte 0         @ gbafix will input Checksum

RomHeaderReserved2:
	.space 2

@ 80000C0h - 80000CFh: Dummy Data of RTC
RomHeaderDummyRTC:
	.space 16, 0x00

@ 80000D0h - 80000FFh: Alignment Padding (Must Be 0xFF)
	.space 48, 0xFF
