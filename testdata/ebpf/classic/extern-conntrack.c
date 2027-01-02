#include "test.h"

/*
 * This file implements sample C extern function. It contains definition of the following C extern function:
 *
 * bool tcp_conntrack(in Headers_t hdrs)
 *
 * The implementation shows how to use BPF maps in the C extern function to perform stateful packet processing.
 */

#define MAX_ENTRIES 10000

struct connection_id_struct {
    u32 saddr;
    u32 daddr;
    u16 source;
    u16 dest;
};

enum state {
    SYNSENT = 1,
    SYNACKED,
    ESTABLISHED
};

struct connInfo {
    enum state state;
    u32 server;
};

/* Both directions of a connection use the same key, so order the two (address, port) pairs.
 * The addresses and the ports must not be ordered separately. Otherwise, A:1 -> B:2 and
 * A:2 -> B:1 would share a key. */
static inline void set_connection_id(struct connection_id_struct *conn, u32 saddr, u16 sport,
                                     u32 daddr, u16 dport)
{
    if (saddr < daddr || (saddr == daddr && sport < dport)) {
        conn->saddr = saddr;
        conn->source = sport;
        conn->daddr = daddr;
        conn->dest = dport;
    } else {
        conn->saddr = daddr;
        conn->source = dport;
        conn->daddr = saddr;
        conn->dest = sport;
    }
}

#ifdef CONTROL_PLANE

/* The arguments of the "extern tcp_conntrack(...)" command in an STF file. */
struct tcp_conntrack_init_args {
    u32 srcAddr;
    u32 dstAddr;
    u16 srcPort;
    u16 dstPort;
    enum state state;
    u32 server;
};

/* Adds an existing connection before the first packet is sent. */
static inline void tcp_conntrack_init(struct tcp_conntrack_init_args args)
{
    struct connection_id_struct conn;
    set_connection_id(&conn, args.srcAddr, args.srcPort, args.dstAddr, args.dstPort);
    struct connInfo info = {args.state, args.server};

    int map = BPF_OBJ_GET(MAP_PATH "/tcp_reg");
    if (map < 0) {
        fprintf(stderr, "map tcp_reg not loaded\n");
        exit(1);
    }
    if (BPF_USER_MAP_UPDATE_ELEM(map, &conn, &info, BPF_ANY) != 0) {
        perror("Could not write in tcp_reg");
        exit(1);
    }
}

#else

REGISTER_START()
REGISTER_TABLE(tcp_reg, BPF_MAP_TYPE_HASH, struct connection_id_struct, struct connInfo, MAX_ENTRIES)
REGISTER_END()

static inline u8 tcp_conntrack(struct Headers_t hdrs)
{
    struct connection_id_struct conn;
    set_connection_id(&conn, hdrs.ipv4.srcAddr, hdrs.tcp.srcPort, hdrs.ipv4.dstAddr,
                      hdrs.tcp.dstPort);

    struct connInfo *info = BPF_MAP_LOOKUP_ELEM(tcp_reg, &conn);
    if(!info) {
        if (hdrs.tcp.syn == 1 && hdrs.tcp.ack == 0) {
            // It's a SYN
            struct connInfo new_info = {0};
            new_info.state = SYNSENT;
            new_info.server = hdrs.ipv4.dstAddr;
            BPF_MAP_UPDATE_ELEM(tcp_reg, &conn, &new_info, 0);
            return 1;
        }
        return 0;
    } else if (hdrs.ipv4.srcAddr == info->server) {
        switch (info->state) {
            case SYNSENT: // SYN Sent Awaiting SYN+ACK
                if (hdrs.tcp.syn == 1 && hdrs.tcp.ack == 1) {
                    // It's a SYN+ACK
                    info->state = SYNACKED;
                    return 1;
                }
                return 0;
            case SYNACKED: // SYN+ACK Sent Awaiting ACK
                return 0;
            case ESTABLISHED: // Connection established, awaiting FIN
                return 1;
        }
    } else {
        switch (info->state) {
            case SYNSENT: // SYN Sent Awaiting SYN+ACK
                return 0;
            case SYNACKED: // SYN+ACK Sent Awaiting ACK
                if (hdrs.tcp.syn == 0 && hdrs.tcp.ack == 1) {
                    // It's a ACK
                    info->state = ESTABLISHED;
                    return 1;
                }
                return 0;
            case ESTABLISHED: // Connection established, awaiting FIN
                if (hdrs.tcp.syn == 1 && hdrs.tcp.ack == 0) {
                    // Connection already established, rejecting
                    return 0;
                }
                if (hdrs.tcp.fin == 1 && hdrs.tcp.ack == 1) {
                    // It's a FIN+ACK
                    BPF_MAP_DELETE_ELEM(tcp_reg, &conn);
                }
                return 1;
        }
    }
    return 0;
}

#endif  // CONTROL_PLANE
