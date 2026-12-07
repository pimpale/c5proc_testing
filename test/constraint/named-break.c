//@ unknown-label
void f(void) { a: for (;;) { break b; } }
//@ not-enclosing
void f(void) { a: for (;;) { } for (;;) { break a; } }
//@ label-inside-loop
void f(void) { for (;;) { a: ; break a; } }
//@ label-on-other-statement
void f(int x) { a: x = 1; for (;;) { break a; } }
//@ out-of-defer
void f(void) { a: for (;;) { _Defer { break a; } } }
//@ named-continue-unknown-label
void f(void) { a: for (;;) { continue b; } }
//@ named-continue-switch
void f(int x) { for (;;) { a: switch (x) { default: continue a; } } }
