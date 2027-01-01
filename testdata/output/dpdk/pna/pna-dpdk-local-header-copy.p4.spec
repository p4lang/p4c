
struct H {
	bit<8> a
	bit<8> b
}

header h instanceof H
header MainControlT_local_0_h instanceof H
header MainControlT_tmp instanceof H

struct Metadata {
	bit<32> pna_main_input_metadata_input_port
	bit<32> pna_main_output_metadata_output_port
}
metadata instanceof Metadata

regarray direction size 0x100 initval 0
apply {
	rx m.pna_main_input_metadata_input_port
	extract h.h
	validate h.MainControlT_tmp
	mov h.MainControlT_tmp.a h.h.a
	add h.MainControlT_tmp.a 0x1
	mov h.MainControlT_tmp.b 0x2
	jmpnv LABEL_FALSE h.MainControlT_tmp
	validate h.MainControlT_local_0_h
	jmp LABEL_END
	LABEL_FALSE :	invalidate h.MainControlT_local_0_h
	LABEL_END :	mov h.MainControlT_local_0_h.a h.MainControlT_tmp.a
	mov h.MainControlT_local_0_h.b h.MainControlT_tmp.b
	mov h.h.a h.MainControlT_local_0_h.b
	mov h.h.b h.MainControlT_local_0_h.a
	mov m.pna_main_output_metadata_output_port 0x1
	emit h.h
	tx m.pna_main_output_metadata_output_port
}


