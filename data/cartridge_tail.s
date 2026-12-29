	.section .rodata
	.global gCartridgeTailData
	.balign 4
gCartridgeTailData:
	.fill 0x1662C0, 1, 0xFF

	.if (REVISION == 0) && !DEBUG
	.section .cartridge_test_pattern, "a"
	.global gCartridgeTestPattern
gCartridgeTestPattern:
	.incbin "data/cartridge_test_pattern.bin"
	.endif
