// SPDX-FileCopyrightText: 2026 AnisHon
// SPDX-License-Identifier: Apache-2.0

extern E {
    E();
    abstract void a();
}

E() e = {
    void a() {
        this.a();
    }
};

void __() {
    e.a();
}
