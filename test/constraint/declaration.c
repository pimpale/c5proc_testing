//@ tag-redefinition-enum
enum e { A, B };
enum e { A, B = 2 };
//@ tag-redefinition-struct
struct s { int a; };
struct s { long a; };
//@ tag-redefinition-untagged-member
struct s { struct { int a; } x; };
struct s { struct { int a; } x; };
//@ redeclared-object-type
extern int x;
extern long x;
//@ redeclared-parameter-type
int f(const char *op, long n, const int *paths);
int f(const char *op, long n, const long *paths) { return 0; }
//@ redeclared-return-type
int f(int a);
long f(int a);
//@ type-name-is-variable
int y; void f(y);
//@ unknown-type-name-parameter
void f(vec_t *anchors, int n);
//@ unknown-type-name-tag
struct P { int x; }; void f(P *p);
//@ array-return-c-mode
typedef int A[3]; A f(void);
//@ initializer-struct-unbraced
struct { int a, b; } s = 5;
//@ initializer-struct-wrong-type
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
//@ temporary-file-scope
int *p = &5;
