
struct H {
	bit<8> a
	bit<8> b
}

header h instanceof H
header g instanceof H
header MainParserT_parser_p_0 instanceof H
header MainParserT_parser_p_1 instanceof H

header MainControlT_s_0 instanceof H
header MainControlT_s_1 instanceof H


struct Metadata {
	bit<32> pna_main_input_metadata_input_port
	bit<32> pna_main_output_metadata_output_port
}
metadata instanceof Metadata

regarray direction size 0x100 initval 0
apply {
	rx m.pna_main_input_metadata_input_port
	invalidate h.MainParserT_parser_p_0
	invalidate h.MainParserT_parser_p_1
	extract h.MainParserT_parser_p_0
	extract h.MainParserT_parser_p_1
	jmpnv LABEL_FALSE h.MainParserT_parser_p_0
	validate h.h
	jmp LABEL_END
	LABEL_FALSE :	invalidate h.h
	LABEL_END :	mov h.h.a h.MainParserT_parser_p_0.a
	mov h.h.b h.MainParserT_parser_p_0.b
	jmpnv LABEL_FALSE_0 h.MainParserT_parser_p_1
	validate h.g
	jmp LABEL_END_0
	LABEL_FALSE_0 :	invalidate h.g
	LABEL_END_0 :	mov h.g.a h.MainParserT_parser_p_1.a
	mov h.g.b h.MainParserT_parser_p_1.b
	invalidate h.MainControlT_s_0
	invalidate h.MainControlT_s_1
	jmpnv LABEL_FALSE_1 h.h
	validate h.MainControlT_s_0
	jmp LABEL_END_1
	LABEL_FALSE_1 :	invalidate h.MainControlT_s_0
	LABEL_END_1 :	mov h.MainControlT_s_0.a h.h.a
	mov h.MainControlT_s_0.b h.h.b
	jmpnv LABEL_FALSE_2 h.g
	validate h.MainControlT_s_1
	jmp LABEL_END_2
	LABEL_FALSE_2 :	invalidate h.MainControlT_s_1
	LABEL_END_2 :	mov h.MainControlT_s_1.a h.g.a
	mov h.MainControlT_s_1.b h.g.b
	add h.MainControlT_s_0.a 0x1
	jmpnv LABEL_FALSE_3 h.MainControlT_s_0
	validate h.g
	jmp LABEL_END_3
	LABEL_FALSE_3 :	invalidate h.g
	LABEL_END_3 :	mov h.g.a h.MainControlT_s_0.a
	mov h.g.b h.MainControlT_s_0.b
	jmpnv LABEL_FALSE_4 h.MainControlT_s_1
	validate h.h
	jmp LABEL_END_4
	LABEL_FALSE_4 :	invalidate h.h
	LABEL_END_4 :	mov h.h.a h.MainControlT_s_1.a
	mov h.h.b h.MainControlT_s_1.b
	mov m.pna_main_output_metadata_output_port 0x1
	emit h.h
	emit h.g
	tx m.pna_main_output_metadata_output_port
}


