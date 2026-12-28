	.section .rodata
	.macro BIN id
	.balign 16
	.globl bin_\id
bin_\id:	.incbin "../data/\id\().raw"
	.endm
	BIN spr
	BIN font
	BIN jp0
	BIN jp1
