struct B { int v; };
struct A { struct B b; int x; };
struct O { struct A a; };
struct S { unsigned char *data; unsigned long len; };
struct D { struct S uri; int ok; };
void f(_Slice<const, unsigned char> s, struct B bv) {
	struct O o = { bv };
	struct A a = { bv, 2 };
	struct D d = { .ok = 1, .uri = s };
}
