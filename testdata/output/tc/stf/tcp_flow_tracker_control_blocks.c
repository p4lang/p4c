#include "tcp_flow_tracker_parser.h"
struct p4tc_filter_fields p4tc_filter_fields;

struct internal_metadata {
    __u16 pkt_ether_type;
} __attribute__((aligned(4)));

struct skb_aggregate {
    struct p4tc_skb_meta_get get;
    struct p4tc_skb_meta_set set;
};

struct __attribute__((__packed__)) Ingress_flow_tbl_key {
    u32 keysz;
    u32 maskid;
    u32 field0; /* meta.flow.srcAddr */
    u32 field1; /* meta.flow.dstAddr */
    u16 field2; /* meta.flow.srcPort */
    u16 field3; /* meta.flow.dstPort */
} __attribute__((aligned(8)));
#define INGRESS_FLOW_TBL_ACT_INGRESS_TRACK 1
#define INGRESS_FLOW_TBL_ACT_INGRESS_DEFAULT_ACT 2
#define INGRESS_FLOW_TBL_ACT_NOACTION 0
struct __attribute__((__packed__)) Ingress_flow_tbl_value {
    unsigned int action;
    u32 hit:1,
    is_default_miss_act:1,
    is_default_hit_act:1;
    union {
        struct {
        } _NoAction;
        struct __attribute__((__packed__)) {
            u8 state;
            u8 direction;
        } Ingress_track;
        struct {
        } Ingress_default_act;
    } u;
};

static __always_inline int process(struct __sk_buff *skb, struct headers_t *hdr, struct pna_global_metadata *compiler_meta__, struct skb_aggregate *sa)
{
    struct hdr_md *hdrMd;

    unsigned ebpf_packetOffsetInBits_save = 0;
    ParserError_t ebpf_errorCode = NoError;
    void* pkt = ((void*)(long)skb->data);
    u8* hdr_start = pkt;
    void* ebpf_packetEnd = ((void*)(long)skb->data_end);
    u32 ebpf_zero = 0;
    u32 ebpf_one = 1;
    unsigned char ebpf_byte;
    unsigned int adv;
    u32 pkt_len = skb->len;

    struct metadata_t *meta;
    hdrMd = BPF_MAP_LOOKUP_ELEM(hdr_md_cpumap, &ebpf_zero);
    if (!hdrMd)
        return TC_ACT_SHOT;
    unsigned ebpf_packetOffsetInBits = hdrMd->ebpf_packetOffsetInBits;
    hdr_start = pkt + BYTES(ebpf_packetOffsetInBits);
    hdr = &(hdrMd->cpumap_hdr);
    meta = &(hdrMd->cpumap_usermeta);
{
        u8 hit;
        struct track_params_t params_0;
        __builtin_memset((void *) &params_0, 0, sizeof(struct track_params_t ));
        u8 rs_0;
        u8 ws_0;
        u8 es_0;
        {
if (((hdrMd->parser_error) != (NoError) || !/* hdr->ipv4.isValid() */
            hdr->ipv4.ebpf_valid) || !/* hdr->tcp.isValid() */
            hdr->tcp.ebpf_valid) {
/* drop_packet() */
                drop_packet();            }

            else {
if (hdr->ipv4.srcAddr<hdr->ipv4.dstAddr || (hdr->ipv4.srcAddr==hdr->ipv4.dstAddr && hdr->tcp.srcPort<hdr->tcp.dstPort)) {
                    meta->flow.srcAddr = hdr->ipv4.srcAddr;
                                        meta->flow.dstAddr = hdr->ipv4.dstAddr;
                                        meta->flow.srcPort = hdr->tcp.srcPort;
                                        meta->flow.dstPort = hdr->tcp.dstPort;
                                        meta->direction = 0;
                }
                else {
                    meta->flow.srcAddr = hdr->ipv4.dstAddr;
                                        meta->flow.dstAddr = hdr->ipv4.srcAddr;
                                        meta->flow.srcPort = hdr->tcp.dstPort;
                                        meta->flow.dstPort = hdr->tcp.srcPort;
                                        meta->direction = 1;
                }
                /* flow_tbl_0.apply() */
                {
                    /* construct key */
                    struct p4tc_table_entry_act_bpf_params__local params = {
                        .pipeid = p4tc_filter_fields.pipeid,
                        .tblid = 1
                    };
                    struct Ingress_flow_tbl_key key;
                    __builtin_memset(&key, 0, sizeof(key));
                    key.keysz = 96;
                    key.field0 = meta->flow.srcAddr;
                    key.field1 = meta->flow.dstAddr;
                    key.field2 = meta->flow.srcPort;
                    key.field3 = meta->flow.dstPort;
                    struct p4tc_table_entry_act_bpf *act_bpf;
                    /* value */
                    struct Ingress_flow_tbl_value *value = NULL;
                    /* perform lookup */
                    act_bpf = bpf_p4tc_tbl_read(skb, &params, sizeof(params), &key, sizeof(key));
                    value = (struct Ingress_flow_tbl_value *)act_bpf;
                    if (value == NULL) {
                        /* miss; find default action */
                        hit = 0;
                    } else {
                        hit = value->hit;
                    }
                    if (value != NULL) {
                        /* run action */
                        switch (value->action) {
                            case INGRESS_FLOW_TBL_ACT_INGRESS_TRACK: 
                                {
                                    meta->state = value->u.Ingress_track.state;
                                    if ((value->u.Ingress_track.state==1 && value->u.Ingress_track.direction!=meta->direction) && hdr->tcp.flags==0x12) {
                                        {
                                            struct p4tc_table_entry_act_bpf_params__local p4tc_keyed_read_params = {
                                                .pipeid = p4tc_filter_fields.pipeid,
                                                .tblid = 1
                                            };
                                            struct Ingress_flow_tbl_key p4tc_keyed_read_key;
                                            __builtin_memset(&p4tc_keyed_read_key, 0, sizeof(p4tc_keyed_read_key));
                                            p4tc_keyed_read_key.keysz = 96;
                                            p4tc_keyed_read_key.field0 = meta->flow.srcAddr;
                                            p4tc_keyed_read_key.field1 = meta->flow.dstAddr;
                                            p4tc_keyed_read_key.field2 = meta->flow.srcPort;
                                            p4tc_keyed_read_key.field3 = meta->flow.dstPort;
                                            struct Ingress_flow_tbl_value *p4tc_keyed_read_value = (struct Ingress_flow_tbl_value *)bpf_p4tc_tbl_read_no_touch(skb, &p4tc_keyed_read_params, sizeof(p4tc_keyed_read_params), &p4tc_keyed_read_key, sizeof(p4tc_keyed_read_key));
                                            rs_0 = P4TC_READ_ENTRY_NOT_FOUND;
                                            if (p4tc_keyed_read_value != NULL) {
                                                if (p4tc_keyed_read_value->action == INGRESS_FLOW_TBL_ACT_INGRESS_TRACK) {
                                                    rs_0 = P4TC_READ_ENTRY_SUCCESS;
                                                    params_0.state = p4tc_keyed_read_value->u.Ingress_track.state;
                                                    params_0.direction = p4tc_keyed_read_value->u.Ingress_track.direction;
                                                }
                                                else {
                                                    rs_0 = P4TC_READ_ENTRY_ACTION_MISMATCH;
                                                }
                                            }
                                        }

                                                                                meta->read_status = rs_0;
                                        if (rs_0==0) {
                                            params_0.state = 2;
                                                                                        {
                                                struct p4tc_table_entry_create_bpf_params__local *update_params = &hdrMd->p4tc_create_params;
                                                __builtin_memset(&update_params->act_bpf, 0, sizeof(update_params->act_bpf));
                                                update_params->pipeid = p4tc_filter_fields.pipeid;
                                                update_params->handle = p4tc_filter_fields.handle;
                                                update_params->classid = p4tc_filter_fields.classid;
                                                update_params->chain = p4tc_filter_fields.chain;
                                                update_params->proto = p4tc_filter_fields.proto;
                                                update_params->prio = p4tc_filter_fields.prio;
                                                update_params->tblid = 1;
                                                update_params->profile_id = 2;
                                                struct Ingress_flow_tbl_key p4tc_keyed_write_key;
                                                __builtin_memset(&p4tc_keyed_write_key, 0, sizeof(p4tc_keyed_write_key));
                                                p4tc_keyed_write_key.keysz = 96;
                                                p4tc_keyed_write_key.field0 = meta->flow.srcAddr;
                                                p4tc_keyed_write_key.field1 = meta->flow.dstAddr;
                                                p4tc_keyed_write_key.field2 = meta->flow.srcPort;
                                                p4tc_keyed_write_key.field3 = meta->flow.dstPort;
                                                struct Ingress_flow_tbl_value *update_act_bpf_val = (struct Ingress_flow_tbl_value*) &update_params->act_bpf;
                                                update_act_bpf_val->u.Ingress_track.state = params_0.state;
                                                update_act_bpf_val->u.Ingress_track.direction = params_0.direction;
                                                update_act_bpf_val->action = INGRESS_FLOW_TBL_ACT_INGRESS_TRACK;
                                                int p4tc_keyed_status = bpf_p4tc_entry_update(skb, update_params, sizeof(*update_params), &p4tc_keyed_write_key, sizeof(p4tc_keyed_write_key));
                                                ws_0 = p4tc_keyed_status == 0 ? P4TC_WRITE_ENTRY_SUCCESS
                                                : p4tc_keyed_status == -ENOENT ? P4TC_WRITE_ENTRY_NOT_FOUND
                                                : p4tc_keyed_status == -EPERM ? P4TC_WRITE_ENTRY_NOT_PERMITTED
                                                : p4tc_keyed_status == -ENOSPC ? P4TC_WRITE_ENTRY_NO_INSTANCE
                                                : P4TC_WRITE_ENTRY_ERROR;
                                            }

                                                                                        meta->write_status = ws_0;
                                            if (ws_0==0) {
                                                {
                                                    struct p4tc_table_entry_create_bpf_params__local *update_params = &hdrMd->p4tc_create_params;
                                                    __builtin_memset(&update_params->act_bpf, 0, sizeof(update_params->act_bpf));
                                                    update_params->pipeid = p4tc_filter_fields.pipeid;
                                                    update_params->handle = p4tc_filter_fields.handle;
                                                    update_params->classid = p4tc_filter_fields.classid;
                                                    update_params->chain = p4tc_filter_fields.chain;
                                                    update_params->proto = p4tc_filter_fields.proto;
                                                    update_params->prio = p4tc_filter_fields.prio;
                                                    update_params->tblid = 1;
                                                    update_params->profile_id = 2;
                                                    struct Ingress_flow_tbl_key p4tc_keyed_update_key;
                                                    __builtin_memset(&p4tc_keyed_update_key, 0, sizeof(p4tc_keyed_update_key));
                                                    p4tc_keyed_update_key.keysz = 96;
                                                    p4tc_keyed_update_key.field0 = meta->flow.srcAddr;
                                                    p4tc_keyed_update_key.field1 = meta->flow.dstAddr;
                                                    p4tc_keyed_update_key.field2 = meta->flow.srcPort;
                                                    p4tc_keyed_update_key.field3 = meta->flow.dstPort;
                                                    int p4tc_keyed_status = bpf_p4tc_entry_update(skb, update_params, sizeof(*update_params), &p4tc_keyed_update_key, sizeof(p4tc_keyed_update_key));
                                                    es_0 = p4tc_keyed_status == 0 ? P4TC_SET_ENTRY_EXPIRE_SUCCESS
                                                    : p4tc_keyed_status == -ENOENT ? P4TC_SET_ENTRY_EXPIRE_NOT_FOUND
                                                    : p4tc_keyed_status == -EINVAL ? P4TC_SET_ENTRY_EXPIRE_NOT_DYNAMIC
                                                    : p4tc_keyed_status == -EPERM ? P4TC_SET_ENTRY_EXPIRE_NOT_PERMITTED
                                                    : P4TC_SET_ENTRY_EXPIRE_ERROR;
                                                }

                                                                                                meta->expire_status = es_0;
                                                                                                meta->state = 2;
                                            }
                                        }
                                    }
                                }
                                break;
                            case INGRESS_FLOW_TBL_ACT_INGRESS_DEFAULT_ACT: 
                                {
                                    meta->state = 0;
                                                                        meta->add_status = 1;
                                    if (hdr->tcp.flags==0x2) {
                                        {
                                            /* construct key */
                                            struct p4tc_table_entry_create_bpf_params__local *update_params = &hdrMd->p4tc_create_params;
                                            __builtin_memset(&update_params->act_bpf, 0, sizeof(update_params->act_bpf));
                                            update_params->pipeid = p4tc_filter_fields.pipeid;
                                            update_params->handle = p4tc_filter_fields.handle;
                                            update_params->classid = p4tc_filter_fields.classid;
                                            update_params->chain = p4tc_filter_fields.chain;
                                            update_params->proto = p4tc_filter_fields.proto;
                                            update_params->prio = p4tc_filter_fields.prio;
                                            update_params->tblid = 1;
                                            update_params->profile_id = 1;
                                            struct Ingress_flow_tbl_value *update_act_bpf_val = (struct Ingress_flow_tbl_value*) &update_params->act_bpf;
                                            update_act_bpf_val->u.Ingress_track.state = 1;
                                            update_act_bpf_val->u.Ingress_track.direction = meta->direction;
                                            update_act_bpf_val->action = INGRESS_FLOW_TBL_ACT_INGRESS_TRACK;
                                            int p4tc_create_status = bpf_p4tc_entry_create_on_miss(skb, update_params, sizeof(*update_params), &key, sizeof(key));
                                            meta->add_status = p4tc_create_status == 0 ? P4TC_ADD_ENTRY_SUCCESS
                                                : p4tc_create_status == -EEXIST ? P4TC_ADD_ENTRY_EXISTS
                                                : p4tc_create_status == -ENOSPC ? P4TC_ADD_ENTRY_NO_SPACE
                                                : P4TC_ADD_ENTRY_NOT_DONE;
                                        }

                                                                                meta->state = 1;
                                    }
                                }
                                break;
                            case INGRESS_FLOW_TBL_ACT_NOACTION: 
                                {
                                }
                                break;
                        }
                    } else {
                    }
                }
;
                                hdr->ipv4.diffserv = meta->state;
                /* send_to_port(skb->ifindex) */
                compiler_meta__->drop = false;
                send_to_port(skb->ifindex);
            }
        }
    }
    {
{
;
            ;
            ;
        }

        if (compiler_meta__->drop) {
            return TC_ACT_SHOT;
        }
        int outHeaderLength = 0;
        if (hdr->ethernet.ebpf_valid) outHeaderLength += 112;
        if (hdr->ipv4.ebpf_valid) outHeaderLength += 160;
        if (hdr->tcp.ebpf_valid) outHeaderLength += 160;

        __u16 saved_proto = 0;
        bool have_saved_proto = false;
        // bpf_skb_adjust_room works only when protocol is IPv4 or IPv6
        // 0x0800 = IPv4, 0x86dd = IPv6
        if ((skb->protocol != bpf_htons(0x0800)) && (skb->protocol != bpf_htons(0x86dd))) {
            saved_proto = skb->protocol;
            have_saved_proto = true;
            bpf_p4tc_skb_set_protocol(skb, &sa->set, bpf_htons(0x0800));
            bpf_p4tc_skb_meta_set(skb, &sa->set, sizeof(sa->set));
        }
        ;

        long outHeaderOffset = BYTES(outHeaderLength) - (hdr_start - (u8*)pkt);
        if (outHeaderOffset != 0) {
            int returnCode = 0;
            returnCode = bpf_skb_adjust_room(skb, outHeaderOffset, 1, 0);
            if (returnCode) {
                return TC_ACT_SHOT;
            }
        }

        if (have_saved_proto) {
            bpf_p4tc_skb_set_protocol(skb, &sa->set, saved_proto);
            bpf_p4tc_skb_meta_set(skb, &sa->set, sizeof(sa->set));
        }

        pkt = ((void*)(long)skb->data);
        ebpf_packetEnd = ((void*)(long)skb->data_end);
        ebpf_packetOffsetInBits = 0;
// emitting header ethernet_t
        if (hdr->ethernet.ebpf_valid) {
            if (ebpf_packetEnd < pkt + BYTES(ebpf_packetOffsetInBits + 112)) {
                return TC_ACT_SHOT;
            }
            
            storePrimitive64((u8 *)&hdr->ethernet.dstAddr, 48, (htonll(getPrimitive64(hdr->ethernet.dstAddr, 48) << 16)));
            ebpf_byte = ((char*)(&hdr->ethernet.dstAddr))[5];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 5, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->ethernet.dstAddr))[4];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 4, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->ethernet.dstAddr))[3];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 3, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->ethernet.dstAddr))[2];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 2, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->ethernet.dstAddr))[1];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 1, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->ethernet.dstAddr))[0];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 0, (ebpf_byte));
            ebpf_packetOffsetInBits += 48;

            storePrimitive64((u8 *)&hdr->ethernet.srcAddr, 48, (htonll(getPrimitive64(hdr->ethernet.srcAddr, 48) << 16)));
            ebpf_byte = ((char*)(&hdr->ethernet.srcAddr))[5];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 5, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->ethernet.srcAddr))[4];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 4, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->ethernet.srcAddr))[3];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 3, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->ethernet.srcAddr))[2];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 2, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->ethernet.srcAddr))[1];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 1, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->ethernet.srcAddr))[0];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 0, (ebpf_byte));
            ebpf_packetOffsetInBits += 48;

            hdr->ethernet.etherType = bpf_htons(hdr->ethernet.etherType);
            ebpf_byte = ((char*)(&hdr->ethernet.etherType))[1];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 1, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->ethernet.etherType))[0];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 0, (ebpf_byte));
            ebpf_packetOffsetInBits += 16;

        }
;// emitting header ipv4_t
        if (hdr->ipv4.ebpf_valid) {
            if (ebpf_packetEnd < pkt + BYTES(ebpf_packetOffsetInBits + 160)) {
                return TC_ACT_SHOT;
            }
            
            ebpf_byte = ((char*)(&hdr->ipv4.version))[0];
            write_partial_ex(pkt + BYTES(ebpf_packetOffsetInBits) + 0, 4, 4, (ebpf_byte >> 0));
            ebpf_packetOffsetInBits += 4;

            ebpf_byte = ((char*)(&hdr->ipv4.ihl))[0];
            write_partial_ex(pkt + BYTES(ebpf_packetOffsetInBits) + 0, 4, 0, (ebpf_byte >> 0));
            ebpf_packetOffsetInBits += 4;

            ebpf_byte = ((char*)(&hdr->ipv4.diffserv))[0];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 0, (ebpf_byte));
            ebpf_packetOffsetInBits += 8;

            hdr->ipv4.totalLen = bpf_htons(hdr->ipv4.totalLen);
            ebpf_byte = ((char*)(&hdr->ipv4.totalLen))[1];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 1, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->ipv4.totalLen))[0];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 0, (ebpf_byte));
            ebpf_packetOffsetInBits += 16;

            hdr->ipv4.identification = bpf_htons(hdr->ipv4.identification);
            ebpf_byte = ((char*)(&hdr->ipv4.identification))[1];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 1, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->ipv4.identification))[0];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 0, (ebpf_byte));
            ebpf_packetOffsetInBits += 16;

            ebpf_byte = ((char*)(&hdr->ipv4.flags))[0];
            write_partial_ex(pkt + BYTES(ebpf_packetOffsetInBits) + 0, 3, 5, (ebpf_byte >> 0));
            ebpf_packetOffsetInBits += 3;

            hdr->ipv4.fragOffset = bpf_htons(hdr->ipv4.fragOffset << 3);
            ebpf_byte = ((char*)(&hdr->ipv4.fragOffset))[1];
            write_partial_ex(pkt + BYTES(ebpf_packetOffsetInBits) + 1, 5, 0, (ebpf_byte >> 3));
            ebpf_byte = ((char*)(&hdr->ipv4.fragOffset))[0];
            write_partial_ex(pkt + BYTES(ebpf_packetOffsetInBits) + 0, 5, 0, (ebpf_byte >> 3));
            write_partial_ex(pkt + BYTES(ebpf_packetOffsetInBits) + 0 + 1, 3, 5, (ebpf_byte >> 0));
            ebpf_packetOffsetInBits += 13;

            ebpf_byte = ((char*)(&hdr->ipv4.ttl))[0];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 0, (ebpf_byte));
            ebpf_packetOffsetInBits += 8;

            ebpf_byte = ((char*)(&hdr->ipv4.protocol))[0];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 0, (ebpf_byte));
            ebpf_packetOffsetInBits += 8;

            hdr->ipv4.hdrChecksum = bpf_htons(hdr->ipv4.hdrChecksum);
            ebpf_byte = ((char*)(&hdr->ipv4.hdrChecksum))[1];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 1, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->ipv4.hdrChecksum))[0];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 0, (ebpf_byte));
            ebpf_packetOffsetInBits += 16;

            hdr->ipv4.srcAddr = htonl(hdr->ipv4.srcAddr);
            ebpf_byte = ((char*)(&hdr->ipv4.srcAddr))[3];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 3, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->ipv4.srcAddr))[2];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 2, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->ipv4.srcAddr))[1];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 1, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->ipv4.srcAddr))[0];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 0, (ebpf_byte));
            ebpf_packetOffsetInBits += 32;

            hdr->ipv4.dstAddr = htonl(hdr->ipv4.dstAddr);
            ebpf_byte = ((char*)(&hdr->ipv4.dstAddr))[3];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 3, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->ipv4.dstAddr))[2];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 2, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->ipv4.dstAddr))[1];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 1, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->ipv4.dstAddr))[0];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 0, (ebpf_byte));
            ebpf_packetOffsetInBits += 32;

        }
;// emitting header tcp_t
        if (hdr->tcp.ebpf_valid) {
            if (ebpf_packetEnd < pkt + BYTES(ebpf_packetOffsetInBits + 160)) {
                return TC_ACT_SHOT;
            }
            
            hdr->tcp.srcPort = bpf_htons(hdr->tcp.srcPort);
            ebpf_byte = ((char*)(&hdr->tcp.srcPort))[1];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 1, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->tcp.srcPort))[0];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 0, (ebpf_byte));
            ebpf_packetOffsetInBits += 16;

            hdr->tcp.dstPort = bpf_htons(hdr->tcp.dstPort);
            ebpf_byte = ((char*)(&hdr->tcp.dstPort))[1];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 1, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->tcp.dstPort))[0];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 0, (ebpf_byte));
            ebpf_packetOffsetInBits += 16;

            hdr->tcp.seqNo = htonl(hdr->tcp.seqNo);
            ebpf_byte = ((char*)(&hdr->tcp.seqNo))[3];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 3, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->tcp.seqNo))[2];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 2, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->tcp.seqNo))[1];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 1, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->tcp.seqNo))[0];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 0, (ebpf_byte));
            ebpf_packetOffsetInBits += 32;

            hdr->tcp.ackNo = htonl(hdr->tcp.ackNo);
            ebpf_byte = ((char*)(&hdr->tcp.ackNo))[3];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 3, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->tcp.ackNo))[2];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 2, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->tcp.ackNo))[1];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 1, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->tcp.ackNo))[0];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 0, (ebpf_byte));
            ebpf_packetOffsetInBits += 32;

            ebpf_byte = ((char*)(&hdr->tcp.dataOffset))[0];
            write_partial_ex(pkt + BYTES(ebpf_packetOffsetInBits) + 0, 4, 4, (ebpf_byte >> 0));
            ebpf_packetOffsetInBits += 4;

            ebpf_byte = ((char*)(&hdr->tcp.reserved))[0];
            write_partial_ex(pkt + BYTES(ebpf_packetOffsetInBits) + 0, 4, 0, (ebpf_byte >> 0));
            ebpf_packetOffsetInBits += 4;

            ebpf_byte = ((char*)(&hdr->tcp.flags))[0];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 0, (ebpf_byte));
            ebpf_packetOffsetInBits += 8;

            hdr->tcp.window = bpf_htons(hdr->tcp.window);
            ebpf_byte = ((char*)(&hdr->tcp.window))[1];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 1, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->tcp.window))[0];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 0, (ebpf_byte));
            ebpf_packetOffsetInBits += 16;

            hdr->tcp.checksum = bpf_htons(hdr->tcp.checksum);
            ebpf_byte = ((char*)(&hdr->tcp.checksum))[1];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 1, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->tcp.checksum))[0];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 0, (ebpf_byte));
            ebpf_packetOffsetInBits += 16;

            hdr->tcp.urgentPtr = bpf_htons(hdr->tcp.urgentPtr);
            ebpf_byte = ((char*)(&hdr->tcp.urgentPtr))[1];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 1, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->tcp.urgentPtr))[0];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 0, (ebpf_byte));
            ebpf_packetOffsetInBits += 16;

        }
;
    }
    return -1;
}
SEC("p4tc/main")
int tc_ingress_func(struct __sk_buff *skb) {
    struct skb_aggregate skbstuff;
    struct pna_global_metadata *compiler_meta__ = (struct pna_global_metadata *) skb->cb;
    compiler_meta__->drop = false;
    compiler_meta__->recirculate = false;
    compiler_meta__->egress_port = 0;
    if (!compiler_meta__->recirculated) {
        compiler_meta__->mark = 153;
        struct internal_metadata *md = (struct internal_metadata *)(unsigned long)skb->data_meta;
        if ((void *) ((struct internal_metadata *) md + 1) <= (void *)(long)skb->data) {
            __u16 *ether_type = (__u16 *) ((void *) (long)skb->data + 12);
            if ((void *) ((__u16 *) ether_type + 1) > (void *) (long) skb->data_end) {
                return TC_ACT_SHOT;
            }
            *ether_type = md->pkt_ether_type;
        }
    }
    struct hdr_md *hdrMd;
    struct headers_t *hdr;
    int ret = -1;
    ret = process(skb, (struct headers_t *) hdr, compiler_meta__, &skbstuff);
    if (ret != -1) {
        return ret;
    }
    if (!compiler_meta__->drop && compiler_meta__->recirculate) {
        compiler_meta__->recirculated = true;
        return TC_ACT_UNSPEC;
    }
    if (!compiler_meta__->drop && compiler_meta__->egress_port == 0)
        return TC_ACT_OK;
    return bpf_redirect(compiler_meta__->egress_port, 0);
}
char _license[] SEC("license") = "GPL";
