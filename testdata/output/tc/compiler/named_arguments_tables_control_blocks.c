#include "named_arguments_tables_parser.h"
struct p4tc_filter_fields p4tc_filter_fields;

struct internal_metadata {
    __u16 pkt_ether_type;
} __attribute__((aligned(4)));

struct skb_aggregate {
    struct p4tc_skb_meta_get get;
    struct p4tc_skb_meta_set set;
};

struct __attribute__((__packed__)) Ingress_add_on_miss_args_key {
    u32 keysz;
    u32 maskid;
    u8 field0[6]; /* hdr.ethernet.src */
} __attribute__((aligned(8)));
#define INGRESS_ADD_ON_MISS_ARGS_ACT_INGRESS_HIT 2
#define INGRESS_ADD_ON_MISS_ARGS_ACT_INGRESS_MISS 3
#define INGRESS_ADD_ON_MISS_ARGS_ACT_NOACTION 0
struct __attribute__((__packed__)) Ingress_add_on_miss_args_value {
    unsigned int action;
    u32 hit:1,
    is_default_miss_act:1,
    is_default_hit_act:1;
    union {
        struct {
        } _NoAction;
        struct __attribute__((__packed__)) {
            u32 p;
            u32 q;
        } Ingress_hit;
        struct {
        } Ingress_miss;
    } u;
};
struct __attribute__((__packed__)) Ingress_default_args_key {
    u32 keysz;
    u32 maskid;
    u16 field0; /* hdr.ethernet.kind */
} __attribute__((aligned(8)));
#define INGRESS_DEFAULT_ARGS_ACT_INGRESS_SUB 1
#define INGRESS_DEFAULT_ARGS_ACT_NOACTION 0
struct __attribute__((__packed__)) Ingress_default_args_value {
    unsigned int action;
    u32 hit:1,
    is_default_miss_act:1,
    is_default_hit_act:1;
    union {
        struct {
        } _NoAction;
        struct __attribute__((__packed__)) {
            u16 x;
            u16 y;
        } Ingress_sub;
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
        u8 hit_0;
        {
/* default_args_0.apply() */
            {
                /* construct key */
                struct p4tc_table_entry_act_bpf_params__local params = {
                    .pipeid = p4tc_filter_fields.pipeid,
                    .tblid = 1
                };
                struct Ingress_default_args_key key;
                __builtin_memset(&key, 0, sizeof(key));
                key.keysz = 16;
                key.field0 = hdr->ethernet.kind;
                struct p4tc_table_entry_act_bpf *act_bpf;
                /* value */
                struct Ingress_default_args_value *value = NULL;
                /* perform lookup */
                act_bpf = bpf_p4tc_tbl_read(skb, &params, sizeof(params), &key, sizeof(key));
                value = (struct Ingress_default_args_value *)act_bpf;
                if (value == NULL) {
                    /* miss; find default action */
                    hit_0 = 0;
                } else {
                    hit_0 = value->hit;
                }
                if (value != NULL) {
                    /* run action */
                    switch (value->action) {
                        case INGRESS_DEFAULT_ARGS_ACT_INGRESS_SUB: 
                            {
                                hdr->ethernet.kind = (((u64)(value->u.Ingress_sub.x) - (u64)(value->u.Ingress_sub.y)) & 65535ULL);
                            }
                            break;
                        case INGRESS_DEFAULT_ARGS_ACT_NOACTION: 
                            {
                            }
                            break;
                    }
                } else {
                }
            }
;
            /* add_on_miss_args_0.apply() */
            {
                /* construct key */
                struct p4tc_table_entry_act_bpf_params__local params = {
                    .pipeid = p4tc_filter_fields.pipeid,
                    .tblid = 2
                };
                struct Ingress_add_on_miss_args_key key;
                __builtin_memset(&key, 0, sizeof(key));
                key.keysz = 48;
                __builtin_memcpy(&(key.field0), &(hdr->ethernet.src), 6);
                struct p4tc_table_entry_act_bpf *act_bpf;
                /* value */
                struct Ingress_add_on_miss_args_value *value = NULL;
                /* perform lookup */
                act_bpf = bpf_p4tc_tbl_read(skb, &params, sizeof(params), &key, sizeof(key));
                value = (struct Ingress_add_on_miss_args_value *)act_bpf;
                if (value == NULL) {
                    /* miss; find default action */
                    hit_0 = 0;
                } else {
                    hit_0 = value->hit;
                }
                if (value != NULL) {
                    /* run action */
                    switch (value->action) {
                        case INGRESS_ADD_ON_MISS_ARGS_ACT_INGRESS_HIT: 
                            {
                                hdr->fields.a = value->u.Ingress_hit.p;
                                                                hdr->fields.b = value->u.Ingress_hit.q;
                            }
                            break;
                        case INGRESS_ADD_ON_MISS_ARGS_ACT_INGRESS_MISS: 
                            {
/* add_entry(""hit"", {5, 6}, 2) */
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
                                    update_params->tblid = 2;
                                    update_params->profile_id = 2;
                                    struct Ingress_add_on_miss_args_value *update_act_bpf_val = (struct Ingress_add_on_miss_args_value*) &update_params->act_bpf;
                                    update_act_bpf_val->u.Ingress_hit.p = 5;
                                    update_act_bpf_val->u.Ingress_hit.q = 6;
                                    update_act_bpf_val->action = INGRESS_ADD_ON_MISS_ARGS_ACT_INGRESS_HIT;
                                    bpf_p4tc_entry_create_on_miss(skb, update_params, sizeof(*update_params), &key, sizeof(key));
                                }

                            }
                            break;
                        case INGRESS_ADD_ON_MISS_ARGS_ACT_NOACTION: 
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
            ;
        }

        if (compiler_meta__->drop) {
            return TC_ACT_SHOT;
        }
        int outHeaderLength = 0;
        if (hdr->ethernet.ebpf_valid) outHeaderLength += 112;
        if (hdr->fields.ebpf_valid) outHeaderLength += 64;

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
            
            storePrimitive64((u8 *)&hdr->ethernet.dst, 48, (htonll(getPrimitive64(hdr->ethernet.dst, 48) << 16)));
            ebpf_byte = ((char*)(&hdr->ethernet.dst))[5];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 5, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->ethernet.dst))[4];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 4, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->ethernet.dst))[3];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 3, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->ethernet.dst))[2];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 2, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->ethernet.dst))[1];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 1, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->ethernet.dst))[0];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 0, (ebpf_byte));
            ebpf_packetOffsetInBits += 48;

            storePrimitive64((u8 *)&hdr->ethernet.src, 48, (htonll(getPrimitive64(hdr->ethernet.src, 48) << 16)));
            ebpf_byte = ((char*)(&hdr->ethernet.src))[5];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 5, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->ethernet.src))[4];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 4, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->ethernet.src))[3];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 3, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->ethernet.src))[2];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 2, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->ethernet.src))[1];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 1, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->ethernet.src))[0];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 0, (ebpf_byte));
            ebpf_packetOffsetInBits += 48;

            hdr->ethernet.kind = bpf_htons(hdr->ethernet.kind);
            ebpf_byte = ((char*)(&hdr->ethernet.kind))[1];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 1, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->ethernet.kind))[0];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 0, (ebpf_byte));
            ebpf_packetOffsetInBits += 16;

        }
;// emitting header fields_t
        if (hdr->fields.ebpf_valid) {
            if (ebpf_packetEnd < pkt + BYTES(ebpf_packetOffsetInBits + 64)) {
                return TC_ACT_SHOT;
            }
            
            hdr->fields.a = htonl(hdr->fields.a);
            ebpf_byte = ((char*)(&hdr->fields.a))[3];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 3, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->fields.a))[2];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 2, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->fields.a))[1];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 1, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->fields.a))[0];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 0, (ebpf_byte));
            ebpf_packetOffsetInBits += 32;

            hdr->fields.b = htonl(hdr->fields.b);
            ebpf_byte = ((char*)(&hdr->fields.b))[3];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 3, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->fields.b))[2];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 2, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->fields.b))[1];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 1, (ebpf_byte));
            ebpf_byte = ((char*)(&hdr->fields.b))[0];
            write_byte(pkt, BYTES(ebpf_packetOffsetInBits) + 0, (ebpf_byte));
            ebpf_packetOffsetInBits += 32;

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
