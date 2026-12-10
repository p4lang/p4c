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
    state stateOutOfBound_0 {
        verify(false, error.StackOutOfBounds);
        transition reject;
    }
    state read_item {
        pkt.extract<Item>(items[32w0]);
        counters_0[0].count();
        transition select(items[32w0].more) {
            8w0: accept;
            8w1: read_item1;
            8w2: stateOutOfBound;
            default: read_item1_0;
        }
    }
    state read_item1_0 {
        pkt.extract<Item>(items[32w1]);
        counters_0[0].count();
        transition select(items[32w1].more) {
            8w0: accept;
            8w1: read_item1;
            8w2: stateOutOfBound;
            default: read_item2;
        }
    }
    state read_item2 {
        transition stateOutOfBound_0;
    }
    state read_item1 {
        counters_0[1].count();
        transition stateOutOfBound;
    }
    state start {
        transition read_item;
    }
    state stateOutOfBound {
        counters_0[0].count();
        transition accept;
    }
}

parser P(packet_in pkt, out Item[2] items);
package Top(P p);
Top(Parse()) main;
