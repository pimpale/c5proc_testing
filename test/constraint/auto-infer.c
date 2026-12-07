//@ inferred-derived-declarator
void f(void) { int a[2]; auto *p = a; }
//@ inferred-void
void g(void); void f(void) { auto x = g(); }
//@ inferred-without-initializer
void f(void) { auto x; }
//@ auto-typedef
typedef auto T = 1;
//@ auto-storage-without-inference
void f(void) { static auto int x = 1; (void)x; }
