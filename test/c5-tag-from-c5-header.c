# 1 "c5-tag-from-c5-header.h5"
struct P { int x; };
enum E { A, B };
union U { int i; float f; };
forall<type T>
struct Box { T *p; };
struct Fwd;
# 1 "c5-tag-from-c5-header.h"
struct C { int x; };
struct Later;
# 1 "c5-tag-from-c5-header-2.h5"
struct Later { int y; };
# 13 "c5-tag-from-c5-header.c"
P p;
E e = B;
U u;
Box<int> b;
Fwd *fwd;
Later l;
struct C c;
int f(P *q, Box<P> *r) {
	int C = sizeof(P) + sizeof(Later);
	return q->x + r->p->x + C;
}
