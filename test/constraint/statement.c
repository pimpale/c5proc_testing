//@ assign-to-const
void f(void) { const int x = 1; x = 2; }
//@ duplicate-label
void f(void) { l:; l:; }
//@ goto-undefined-label
void f(void) { goto nowhere; }
//@ case-range-duplicate
int f(int x) { switch (x) { case 1 ... 3: return 1; case 2: return 2; } return 0; }
//@ case-range-empty
int f(int x) { switch (x) { case 3 ... 1: return 1; } return 0; }
//@ conditional-invalid-operands
struct { int x; } p; void f(int c) { c ? p : 1; }
//@ conditional-pointer-incompatible
int *p; long *q; void f(int c) { c ? p : q; }
//@ member-access-missing-continue
struct S { unsigned char *data; unsigned long length; int count; };
struct T { int a; };
int g(const char *p);
int f(struct S *s, struct T *t) {
	unsigned long n = s->len;
	unsigned char *p = s->dat;
	int a = t->len + s->cuont;
	char *q = t->zzz;
	s->len = 3;
	int bad = t->nope.inner;
	int *r = n;
	return g(s->data);
}
int h(struct T *t) { return t->b; }
//@ address-of-void
void v(void); void f(void) { &v(); }
