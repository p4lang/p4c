#include "keyed_entry_mac_parser.h"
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
    u32 field0; /* hdr.pkt.key */
} __attribute__((aligned(8)));
#define INGRESS_FLOW_TBL_ACT_INGRESS_LEARN 1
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
            u8 netMac[6];
            u8 plainMac[6];
        } Ingress_learn;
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

    struct meta_t *meta;
    hdrMd = BPF_MAP_LOOKUP_ELEM(hdr_md_cpumap, &ebpf_zero);
    if (!hdrMd)
        return TC_ACT_SHOT;
    unsigned ebpf_packetOffsetInBits = hdrMd->ebpf_packetOffsetInBits;
    hdr_start = pkt + BYTES(ebpf_packetOffsetInBits);
    hdr = &(hdrMd->cpumap_hdr);
    meta = &(hdrMd->cpumap_usermeta);
{
        u8 hit;
        u8 ws_0;
        struct mac_args_t r_0;
        __builtin_memset((void *) &r_0, 0, sizeof(struct mac_args_t ));
        u8 rs_0;
        {
/* flow_tbl_0.apply() */
            {
                /* construct key */
                struct p4tc_table_entry_act_bpf_params__local params = {
                    .pipeid = p4tc_filter_fields.pipeid,
                    .tblid = 1
                };
                struct Ingress_flow_tbl_key key;
                __builtin_memset(&key, 0, sizeof(key));
                key.keysz = 32;
                key.field0 = hdr->pkt.key;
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
                        case INGRESS_FLOW_TBL_ACT_INGRESS_LEARN: 
                            {
                                storePrimitive64((u8 *)&hdr->pkt.srcMac, 48, (getPrimitive64((u8 *)value->u.Ingress_learn.netMac, 48)));
                                                                storePrimitive64((u8 *)&hdr->pkt.dstMac, 48, (getPrimitive64((u8 *)value->u.Ingress_learn.plainMac, 48)));
                            }
                            break;
                        case INGRESS_FLOW_TBL_ACT_INGRESS_DEFAULT_ACT: 
                            {
                                hdr->pkt.tag = 0;
                                if (hdr->pkt.op==1) {
/* add_entry(""learn"", {hdr->pkt.srcMac, hdr->pkt.dstMac}, 2) */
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
                                        update_params->profile_id = 2;
                                        struct Ingress_flow_tbl_value *update_act_bpf_val = (struct Ingress_flow_tbl_value*) &update_params->act_bpf;
                                        storePrimitive64((u8 *)&update_act_bpf_val->u.Ingress_learn.netMac, 48, (getPrimitive64((u8 *)hdr->pkt.srcMac, 48)));
                                        storePrimitive64((u8 *)&update_act_bpf_val->u.Ingress_learn.plainMac, 48, (getPrimitive64((u8 *)hdr->pkt.dstMac, 48)));
                                        update_act_bpf_val->action = INGRESS_FLOW_TBL_ACT_INGRESS_LEARN;
                                        bpf_p4tc_entry_create_on_miss(skb, update_params, sizeof(*update_params), &key, sizeof(key));
                                    }
                                }

                                else {
if (hdr->pkt.op==2) {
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
                                            p4tc_keyed_write_key.keysz = 32;
                                            p4tc_keyed_write_key.field0 = bpf_htonl(10);
                                            struct Ingress_flow_tbl_value *update_act_bpf_val = (struct Ingress_flow_tbl_value*) &update_params->act_bpf;
                                            storePrimitive64((u8 *)&update_act_bpf_val->u.Ingress_learn.netMac, 48, bpf_htonll(0x112233445566) >> 16);
                                            storePrimitive64((u8 *)&update_act_bpf_val->u.Ingress_learn.plainMac, 48, 0xa1b2c3d4e5f6);
                                            update_act_bpf_val->action = INGRESS_FLOW_TBL_ACT_INGRESS_LEARN;
                                            int p4tc_keyed_status = bpf_p4tc_entry_update(skb, update_params, sizeof(*update_params), &p4tc_keyed_write_key, sizeof(p4tc_keyed_write_key));
                                            ws_0 = p4tc_keyed_status == 0 ? P4TC_WRITE_ENTRY_SUCCESS
                                            : p4tc_keyed_status == -ENOENT ? P4TC_WRITE_ENTRY_NOT_FOUND
                                            : p4tc_keyed_status == -EPERM ? P4TC_WRITE_ENTRY_NOT_PERMITTED
                                            : p4tc_keyed_status == -ENOSPC ? P4TC_WRITE_ENTRY_NO_INSTANCE
                                            : P4TC_WRITE_ENTRY_ERROR;
                                        }

                                                                                {
                                            struct p4tc_table_entry_act_bpf_params__local p4tc_keyed_read_params = {
                                                .pipeid = p4tc_filter_fields.pipeid,
                                                .tblid = 1
                                            };
                                            struct Ingress_flow_tbl_key p4tc_keyed_read_key;
                                            __builtin_memset(&p4tc_keyed_read_key, 0, sizeof(p4tc_keyed_read_key));
                                            p4tc_keyed_read_key.keysz = 32;
                                            p4tc_keyed_read_key.field0 = bpf_htonl(10);
                                            struct Ingress_flow_tbl_value *p4tc_keyed_read_value = (struct Ingress_flow_tbl_value *)bpf_p4tc_tbl_read_no_touch(skb, &p4tc_keyed_read_params, sizeof(p4tc_keyed_read_params), &p4tc_keyed_read_key, sizeof(p4tc_keyed_read_key));
                                            rs_0 = P4TC_READ_ENTRY_NOT_FOUND;
                                            if (p4tc_keyed_read_value != NULL) {
                                                if (p4tc_keyed_read_value->action == INGRESS_FLOW_TBL_ACT_INGRESS_LEARN) {
                                                    rs_0 = P4TC_READ_ENTRY_SUCCESS;
                                                    storePrimitive64((u8 *)&r_0.netMac, 48, ntohll((u64)(getPrimitive64((u8 *)p4tc_keyed_read_value->u.Ingress_learn.netMac, 48)) << 16));
                                                    storePrimitive64((u8 *)&r_0.plainMac, 48, getPrimitive64((u8 *)p4tc_keyed_read_value->u.Ingress_learn.plainMac, 48));
                                                }
                                                else {
                                                    rs_0 = P4TC_READ_ENTRY_ACTION_MISMATCH;
                                                }
                                            }
                                        }

                                                                                storePrimitive64((u8 *)&hdr->pkt.srcMac, 48, (bpf_cpu_to_be64((u64)(getPrimitive64((u8 *)r_0.netMac, 48)) << 16)));
                                                                                storePrimitive64((u8 *)&hdr->pkt.dstMac, 48, (getPrimitive64((u8 *)r_0.plainMac, 48)));
                                                                                hdr->pkt.tag = (ws_0 << 2) | 2 | (rs_0 << 4);
                                    }                                }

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
            /* send_to_port(skb->ifindex) */
            compiler_meta__->drop = false;
            send_to_port(skb->ifindex);
        }
    }
    {
{
;
        }

        if (compiler_meta__->drop) {
            return TC_ACT_SHOT;
        }
        int outHeaderLength = 0;
        if (hdr->pkt.ebpf_valid) outHeaderLength += 144;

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
// emitting header test_pkt_t
        if (hdr->pkt.ebpf_valid) {
            if (ebpf_packetEnd < pkt + BYTES(ebpf_packetOffsetInBits + 144)) {
                return TC_ACT_SHOT;
            }
            
            ebpf_byte = ((char*)(&hdr->pkt.op))[0];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 0, (ebpf_byte));
            ebpf_packetOffsetInBits += 8;

            ebpf_byte = ((char*)(&hdr->pkt.key))[3];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 3, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->pkt.key))[2];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 2, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->pkt.key))[1];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 1, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->pkt.key))[0];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 0, (ebpf_byte));
            ebpf_packetOffsetInBits += 32;

            ebpf_byte = ((char*)(&hdr->pkt.tag))[0];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 0, (ebpf_byte));
            ebpf_packetOffsetInBits += 8;

            storePrimitive64((u8 *)&hdr->pkt.dstMac, 48, (htonll(getPrimitive64(hdr->pkt.dstMac, 48) << 16)));
            ebpf_byte = ((char*)(&hdr->pkt.dstMac))[5];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 5, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->pkt.dstMac))[4];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 4, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->pkt.dstMac))[3];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 3, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->pkt.dstMac))[2];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 2, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->pkt.dstMac))[1];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 1, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->pkt.dstMac))[0];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 0, (ebpf_byte));
            ebpf_packetOffsetInBits += 48;

            ebpf_byte = ((char*)(&hdr->pkt.srcMac))[5];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 5, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->pkt.srcMac))[4];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 4, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->pkt.srcMac))[3];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 3, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->pkt.srcMac))[2];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 2, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->pkt.srcMac))[1];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 1, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->pkt.srcMac))[0];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 0, (ebpf_byte));
            ebpf_packetOffsetInBits += 48;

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
