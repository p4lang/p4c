#include <core.p4>

header Item {
    bit<8> more;
}

extern Counter<T> {
    Counter(T initial);
    void count();
}

parser Parse(packet_in pkt, out Item[2] items) {
    @name("Parse.counters") Counter<bit<8>>[2](8w0) counters_0;
    state start {
        transition read_item;
    }
    state read_item {
        pkt.extract<Item>(items.next);
        counters_0[0].count();
        transition select(items.last.more) {
            8w0: accept;
            8w1: read_item1;
            8w2: stateOutOfBound;
            default: read_item;
        }
    }
    state read_item1 {
        counters_0[1].count();
        transition stateOutOfBound;
    }
    state stateOutOfBound {
        counters_0[0].count();
        transition accept;
    }
}

parser P(packet_in pkt, out Item[2] items);
package Top(P p);
Top(Parse()) main;
