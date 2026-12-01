int printf(const char *, ...);
void func(int x[5]) { printf("%lu\n", sizeof(x) / sizeof(int *)); x[0] = 42; }
int ssum(_Slice<const, int> s) { int t = 0; for (unsigned long i = 0; i < s.length; i++) t += s.data[i]; return t; }
struct W { int a[3]; int b; };
int main(void) {
	int a[5] = {1, 2, 3, 4, 5}, b[3] = {7, 8, 9}, c[3];
	func(a);
	auto p = a;
	c = b;
	printf("%d %lu %lu %d %d\n", a[0], sizeof(p), _Countof(a), c[2], ssum(a));
	printf("%lu %lu\n", sizeof(1 ? a : a), sizeof((0, a)));
	struct W w = { b, 4 };
	void *ptrs[1] = { a }, *grid[2][1] = { ptrs };
	printf("%d %d %d\n", w.a[1], w.b, grid[0][0] == ptrs);
	char s[4] = "abc", *t = "xyz", u[3] = p"abc";
	int n = 3;
	int vla[n];
	printf("%s %s %c %lu %lu %lu %d\n", s, t, u[2], sizeof("abc"), sizeof(p"abc"), _Countof(vla), _Generic(a, int *: 1, default: 2));
	return 0;
}
