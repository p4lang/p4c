



struct ethernet_t {
	bit<48> dstAddr
	bit<48> srcAddr
	bit<16> etherType
	bit<8> code
}

struct psa_ingress_output_metadata_t {
	bit<8> class_of_service
	bit<8> clone
	bit<16> clone_session_id
	bit<8> drop
	bit<8> resubmit
	bit<32> multicast_group
	bit<32> egress_port
}

struct psa_egress_output_metadata_t {
	bit<8> clone
	bit<16> clone_session_id
	bit<8> drop
}

struct psa_egress_deparser_input_metadata_t {
	bit<32> egress_port
}

struct EMPTY {
	bit<32> psa_ingress_input_metadata_ingress_port
	bit<8> psa_ingress_output_metadata_drop
	bit<32> psa_ingress_output_metadata_egress_port
	bit<8> tmpMask
	bit<8> tmpMask_0
	bit<8> tmpMask_1
}
metadata instanceof EMPTY

header ethernet instanceof ethernet_t

apply {
	rx m.psa_ingress_input_metadata_ingress_port
	mov m.psa_ingress_output_metadata_drop 0x1
	extract h.ethernet
	mov m.tmpMask h.ethernet.code
	and m.tmpMask 0xFE
	jmpeq MYIP_RANGE_HIT m.tmpMask 0xFC
	mov m.tmpMask_0 h.ethernet.code
	and m.tmpMask_0 0xFF
	jmpeq MYIP_RANGE_HIT m.tmpMask_0 0xFE
	jmpeq MYIP_EXACT_HIT h.ethernet.code 0xFF
	mov m.tmpMask_1 h.ethernet.code
	and m.tmpMask_1 0xFE
	jmpeq MYIP_MASK_HIT m.tmpMask_1 0x2
	jmp MYIP_ACCEPT
	MYIP_RANGE_HIT :	mov h.ethernet.code 0x1
	jmp MYIP_ACCEPT
	MYIP_MASK_HIT :	mov h.ethernet.code 0x3
	jmp MYIP_ACCEPT
	MYIP_EXACT_HIT :	mov h.ethernet.code 0x2
	MYIP_ACCEPT :	mov h.ethernet.etherType 0xFF
	mov m.psa_ingress_output_metadata_drop 0
	mov m.psa_ingress_output_metadata_egress_port 0x1
	jmpneq LABEL_DROP m.psa_ingress_output_metadata_drop 0x0
	emit h.ethernet
	tx m.psa_ingress_output_metadata_egress_port
	LABEL_DROP :	drop
}


