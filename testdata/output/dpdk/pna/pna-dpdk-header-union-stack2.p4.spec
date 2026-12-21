
struct Header1 {
	bit<32> data
}

struct Header2 {
	bit<16> data
}

header h1 instanceof Header1
header u0_h1 instanceof Header1
header u0_h2 instanceof Header2
header u0_h3 instanceof Header1
header u1_h1 instanceof Header1
header u1_h2 instanceof Header2
header u1_h3 instanceof Header1
header MainParserT_parser_tmp_0 instanceof Header1
header MainControlT_u_1_h1 instanceof Header1
header MainControlT_u_1_h2 instanceof Header2
header MainControlT_u_1_h3 instanceof Header1
header MainControlT_u_2_h1 instanceof Header1
header MainControlT_u_2_h2 instanceof Header2
header MainControlT_u_2_h3 instanceof Header1
header MainControlT_tmp instanceof Header1
header MainControlT_tmp_0 instanceof Header2
header MainControlT_tmp_1 instanceof Header1

struct M {
	bit<32> pna_main_input_metadata_input_port
	bit<32> pna_main_output_metadata_output_port
	bit<8> MainParserT_parser_tmp
}
metadata instanceof M

regarray direction size 0x100 initval 0
apply {
	rx m.pna_main_input_metadata_input_port
	validate h.u0_h1
	invalidate h.u0_h2
	invalidate h.u0_h3
	extract h.u0_h3
	invalidate h.u0_h1
	invalidate h.u0_h2
	mov h.u0_h3.data 0x1
	jmpnv LABEL_FALSE h.u0_h3
	validate h.MainParserT_parser_tmp_0
	jmp LABEL_END
	LABEL_FALSE :	invalidate h.MainParserT_parser_tmp_0
	LABEL_END :	mov h.MainParserT_parser_tmp_0.data h.u0_h3.data
	mov m.MainParserT_parser_tmp 1
	jmpv LABEL_END_0 h.MainParserT_parser_tmp_0
	mov m.MainParserT_parser_tmp 0
	LABEL_END_0 :	jmpeq PARSERIMPL_START_TRUE m.MainParserT_parser_tmp 1
	invalidate h.u0_h1
	invalidate h.u0_h2
	invalidate h.u0_h3
	jmp PARSERIMPL_START_JOIN
	PARSERIMPL_START_TRUE :	validate h.u0_h1
	jmpnv LABEL_FALSE_0 h.MainParserT_parser_tmp_0
	validate h.u0_h1
	jmp LABEL_END_1
	LABEL_FALSE_0 :	invalidate h.u0_h1
	LABEL_END_1 :	mov h.u0_h1.data h.MainParserT_parser_tmp_0.data
	invalidate h.u0_h2
	invalidate h.u0_h3
	PARSERIMPL_START_JOIN :	mov h.u0_h1.data 0x1
	mov h.u0_h1.data 0x1
	mov h.u0_h2.data 0x1
	mov h.u0_h3.data 0x1
	invalidate h.MainControlT_u_1_h1
	invalidate h.MainControlT_u_1_h2
	invalidate h.MainControlT_u_1_h3
	invalidate h.MainControlT_u_1_h2
	invalidate h.MainControlT_u_1_h1
	invalidate h.MainControlT_u_1_h3
	invalidate h.MainControlT_u_1_h3
	invalidate h.MainControlT_u_1_h1
	invalidate h.MainControlT_u_1_h2
	invalidate h.MainControlT_u_2_h1
	invalidate h.MainControlT_u_2_h2
	invalidate h.MainControlT_u_2_h3
	invalidate h.MainControlT_u_2_h2
	invalidate h.MainControlT_u_2_h1
	invalidate h.MainControlT_u_2_h3
	invalidate h.MainControlT_u_2_h3
	invalidate h.MainControlT_u_2_h1
	invalidate h.MainControlT_u_2_h2
	validate h.MainControlT_u_1_h1
	invalidate h.MainControlT_u_1_h2
	invalidate h.MainControlT_u_1_h3
	mov h.MainControlT_u_1_h1.data 0x1
	validate h.MainControlT_u_1_h2
	invalidate h.MainControlT_u_1_h1
	invalidate h.MainControlT_u_1_h3
	jmpnv LABEL_FALSE_1 h.MainControlT_u_1_h1
	validate h.MainControlT_tmp
	jmp LABEL_END_2
	LABEL_FALSE_1 :	invalidate h.MainControlT_tmp
	LABEL_END_2 :	mov h.MainControlT_tmp.data h.MainControlT_u_1_h1.data
	jmpnv LABEL_FALSE_2 h.MainControlT_u_1_h2
	validate h.MainControlT_tmp_0
	jmp LABEL_END_3
	LABEL_FALSE_2 :	invalidate h.MainControlT_tmp_0
	LABEL_END_3 :	mov h.MainControlT_tmp_0.data h.MainControlT_u_1_h2.data
	jmpnv LABEL_FALSE_3 h.MainControlT_u_1_h3
	validate h.MainControlT_tmp_1
	jmp LABEL_END_4
	LABEL_FALSE_3 :	invalidate h.MainControlT_tmp_1
	LABEL_END_4 :	mov h.MainControlT_tmp_1.data h.MainControlT_u_1_h3.data
	invalidate h.MainControlT_u_2_h1
	invalidate h.MainControlT_u_2_h2
	invalidate h.MainControlT_u_2_h3
	jmpnv LABEL_END_5 h.MainControlT_tmp
	jmpnv LABEL_FALSE_5 h.MainControlT_tmp
	validate h.MainControlT_u_2_h1
	jmp LABEL_END_6
	LABEL_FALSE_5 :	invalidate h.MainControlT_u_2_h1
	LABEL_END_6 :	mov h.MainControlT_u_2_h1.data h.MainControlT_tmp.data
	LABEL_END_5 :	jmpnv LABEL_END_7 h.MainControlT_tmp_0
	jmpnv LABEL_FALSE_7 h.MainControlT_tmp_0
	validate h.MainControlT_u_2_h2
	jmp LABEL_END_8
	LABEL_FALSE_7 :	invalidate h.MainControlT_u_2_h2
	LABEL_END_8 :	mov h.MainControlT_u_2_h2.data h.MainControlT_tmp_0.data
	LABEL_END_7 :	jmpnv LABEL_END_9 h.MainControlT_tmp_1
	jmpnv LABEL_FALSE_9 h.MainControlT_tmp_1
	validate h.MainControlT_u_2_h3
	jmp LABEL_END_10
	LABEL_FALSE_9 :	invalidate h.MainControlT_u_2_h3
	LABEL_END_10 :	mov h.MainControlT_u_2_h3.data h.MainControlT_tmp_1.data
	LABEL_END_9 :	mov h.MainControlT_u_2_h2.data 0x1
	validate h.MainControlT_u_1_h2
	invalidate h.MainControlT_u_1_h1
	invalidate h.MainControlT_u_1_h3
	invalidate h.MainControlT_u_1_h3
	invalidate h.MainControlT_u_1_h1
	invalidate h.MainControlT_u_1_h2
	tx m.pna_main_output_metadata_output_port
}


