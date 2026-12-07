//@ tag-from-c-header
# 1 "x.h5"
struct P { int x; };
# 1 "x.h"
struct C { int x; };
# 5 "c5-tag-from-c-header.c"
P p;
C c;
//@ tag-hidden-in-c
# 1 "x.h5"
struct P { int x; };
# 3 "c5-tag-hidden-in-c.c"
int P;
P p;
//@ mono-dependent-unknown-size-array
_Mono _Forall<type T> void f(T x) { T arr[] = { x, x }; }
