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
