	.section .rodata

gMultiBootProgram_BerryGlitchFix_Start::
	.incbin "data/mb_berry_fix.gba"
gMultiBootProgram_BerryGlitchFix_End::

	.ifdef LEAFGREEN
	.if DEBUG && REVISION == 0
	@ The bytes after the program match the end of the FireRed Debug multiboot area.
	.incbin "data/mb_berry_fix.gba", gMultiBootProgram_BerryGlitchFix_End - gMultiBootProgram_BerryGlitchFix_Start - 0x1AC
	.endif
	.endif
