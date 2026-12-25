	.section .rodata
	.macro BIN id
	.balign 16
	.globl bin_\id
bin_\id:	.incbin "data/\id\().raw"
	.globl bin_\id\()_end
bin_\id\()_end:
	.endm
	BIN spr
	BIN font
	BIN jp0
	BIN jp1
	BIN bg
	BIN nav
	BIN ok
	BIN back
	BIN boot
	BIN enter
	BIN tab
	BIN music
