
struct eth_h {
	bit<48> dst_addr
	bit<48> src_addr
	bit<16> ether_type
}

struct forward_arg_t {
	bit<32> port
}

header eth instanceof eth_h

struct metadata_t {
	bit<32> pna_main_input_metadata_input_port
	bit<32> pna_main_output_metadata_output_port
}
metadata instanceof metadata_t

regarray direction size 0x100 initval 0
action forward args instanceof forward_arg_t {
	mov m.pna_main_output_metadata_output_port t.port
	return
}

action drop args none {
	drop
	return
}

table forwarding_0 {
	key {
		h.eth.dst_addr exact
	}
	actions {
		forward
		drop
	}
	default_action drop args none const
	size 0x10000
}


apply {
	rx m.pna_main_input_metadata_input_port
	extract h.eth
	table forwarding_0
	emit h.eth
	tx m.pna_main_output_metadata_output_port
}


