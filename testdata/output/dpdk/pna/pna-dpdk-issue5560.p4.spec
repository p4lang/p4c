
struct H {
	bit<8> a
	bit<8> b
}

header g instanceof H
header h instanceof H
header k instanceof H

struct Metadata {
	bit<32> pna_main_input_metadata_input_port
	bit<32> pna_main_output_metadata_output_port
	bit<8> MainControlT_tmp
	bit<8> MainControlT_tmp_0
	bit<8> MainControlT_tmp_1
}
metadata instanceof Metadata

regarray direction size 0x100 initval 0
apply {
	rx m.pna_main_input_metadata_input_port
	extract h.h
	validate h.g
	mov m.MainControlT_tmp h.h.b
	mov h.g.a m.MainControlT_tmp
	mov h.g.b 0x1
	validate h.k
	mov h.k.a h.h.a
	mov h.k.b 0x7
	validate h.h
	mov m.MainControlT_tmp_0 h.h.b
	mov m.MainControlT_tmp_1 h.h.a
	mov h.h.a m.MainControlT_tmp_0
	mov h.h.b m.MainControlT_tmp_1
	mov m.pna_main_output_metadata_output_port 0x0
	emit h.g
	emit h.h
	emit h.k
	tx m.pna_main_output_metadata_output_port
}


