struct S<T> {
    T t;
}

header H<T> {
    T t;
}

package Inner<T>(S<T> s, H<T>[2] st);
package Top<A, B>(Inner<A> i, S<B> s, B b);
Top<bit<8>, bool>(Inner<bit<8>>({ 8w1 }, { { 8w2 }, { 8w3 } }), { true }, false) main;
