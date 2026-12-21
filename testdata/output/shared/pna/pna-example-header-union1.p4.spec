
struct S {
	bit<8> t
}

struct O1 {
	bit<8> data
}

struct O2 {
	bit<16> data
}

header base instanceof S
header u_byte instanceof O1
header u_short instanceof O2
header MainControlT_hdr_1_base instanceof S
header MainControlT_hdr_1_u_byte instanceof O1
header MainControlT_hdr_1_u_short instanceof O2
header MainControlT_tmp instanceof O1
header MainControlT_tmp_0 instanceof O2

struct metadata {
	bit<32> pna_main_input_metadata_input_port
	bit<32> pna_main_output_metadata_output_port
	bit<8> ingress_debug_hdr_0_base_t
	bit<8> ingress_debug_hdr_0_u_short_isValid
	bit<8> ingress_debug_hdr_0_u_byte_isValid
	bit<8> MainControlT_retval
}
metadata instanceof metadata

regarray direction size 0x100 initval 0
action NoAction args none {
	return
}

table debug_hdr_0 {
	key {
		m.ingress_debug_hdr_0_base_t exact
		m.ingress_debug_hdr_0_u_short_isValid exact
		m.ingress_debug_hdr_0_u_byte_isValid exact
	}
	actions {
		NoAction
	}
	default_action NoAction args none const
	size 0x10000
}


apply {
	rx m.pna_main_input_metadata_input_port
	extract h.base
	jmpeq PARSERIMPL_PARSEO1 h.base.t 0x0
	jmpeq PARSERIMPL_PARSEO2 h.base.t 0x1
	jmp PARSERIMPL_ACCEPT
	PARSERIMPL_PARSEO2 :	extract h.u_short
	invalidate h.u_byte
	jmp PARSERIMPL_ACCEPT
	PARSERIMPL_PARSEO1 :	extract h.u_byte
	invalidate h.u_short
	PARSERIMPL_ACCEPT :	mov m.ingress_debug_hdr_0_base_t h.base.t
	mov m.ingress_debug_hdr_0_u_short_isValid 1
	jmpv LABEL_END h.u_short
	mov m.ingress_debug_hdr_0_u_short_isValid 0
	LABEL_END :	mov m.ingress_debug_hdr_0_u_byte_isValid 1
	jmpv LABEL_END_0 h.u_byte
	mov m.ingress_debug_hdr_0_u_byte_isValid 0
	LABEL_END_0 :	table debug_hdr_0
	jmpnv LABEL_FALSE h.base
	validate h.MainControlT_hdr_1_base
	jmp LABEL_END_1
	LABEL_FALSE :	invalidate h.MainControlT_hdr_1_base
	LABEL_END_1 :	mov h.MainControlT_hdr_1_base.t h.base.t
	jmpnv LABEL_FALSE_0 h.u_byte
	validate h.MainControlT_tmp
	jmp LABEL_END_2
	LABEL_FALSE_0 :	invalidate h.MainControlT_tmp
	LABEL_END_2 :	mov h.MainControlT_tmp.data h.u_byte.data
	jmpnv LABEL_FALSE_1 h.u_short
	validate h.MainControlT_tmp_0
	jmp LABEL_END_3
	LABEL_FALSE_1 :	invalidate h.MainControlT_tmp_0
	LABEL_END_3 :	mov h.MainControlT_tmp_0.data h.u_short.data
	invalidate h.MainControlT_hdr_1_u_byte
	invalidate h.MainControlT_hdr_1_u_short
	jmpnv LABEL_END_4 h.MainControlT_tmp
	jmpnv LABEL_FALSE_3 h.MainControlT_tmp
	validate h.MainControlT_hdr_1_u_byte
	jmp LABEL_END_5
	LABEL_FALSE_3 :	invalidate h.MainControlT_hdr_1_u_byte
	LABEL_END_5 :	mov h.MainControlT_hdr_1_u_byte.data h.MainControlT_tmp.data
	LABEL_END_4 :	jmpnv LABEL_END_6 h.MainControlT_tmp_0
	jmpnv LABEL_FALSE_5 h.MainControlT_tmp_0
	validate h.MainControlT_hdr_1_u_short
	jmp LABEL_END_7
	LABEL_FALSE_5 :	invalidate h.MainControlT_hdr_1_u_short
	LABEL_END_7 :	mov h.MainControlT_hdr_1_u_short.data h.MainControlT_tmp_0.data
	LABEL_END_6 :	jmpnv LABEL_FALSE_6 h.MainControlT_hdr_1_base
	jmpnv LABEL_FALSE_6 h.MainControlT_hdr_1_u_short
	mov m.MainControlT_retval 1
	jmp LABEL_END_8
	LABEL_FALSE_6 :	mov m.MainControlT_retval 0
	LABEL_END_8 :	jmpneq LABEL_END_9 m.MainControlT_retval 0x1
	mov h.base.t 0x3
	LABEL_END_9 :	jmpnv LABEL_FALSE_8 h.u_short
	mov h.u_short.data 0xFFFF
	jmp LABEL_END_10
	LABEL_FALSE_8 :	jmpnv LABEL_END_10 h.u_byte
	mov h.u_byte.data 0xFF
	LABEL_END_10 :	emit h.base
	emit h.u_byte
	emit h.u_short
	tx m.pna_main_output_metadata_output_port
}


