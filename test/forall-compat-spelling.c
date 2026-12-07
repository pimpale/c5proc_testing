_Forall<type T> typedef struct { T *p; } Box;
Box<int> b;
int generic, forall;
_Mono _Forall<type T> T ident(T x) { return x; }
int g(void) { return ident(3); }
