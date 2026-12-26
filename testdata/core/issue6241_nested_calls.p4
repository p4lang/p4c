// SPDX-FileCopyrightText: 2026 Prashant Sengar
// SPDX-License-Identifier: Apache-2.0

extern E {
    E();
    abstract void a();
    abstract void b();
}

E() e = {
    void a() {
        this.b();
    }

    void b() {
    }
};

void __() {
    e.a();
}
