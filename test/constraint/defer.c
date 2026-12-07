//@ break
void f(void) { for (;;) { _Defer break; } }
//@ continue
void f(void) { while (1) { _Defer { continue; } } }
//@ return
int f(void) { _Defer { return 1; } return 0; }
//@ case
void f(int x) { switch (x) { case 0: _Defer (void)0; case 1:; } }
//@ goto-in
void f(void) { goto in; _Defer { in:; } }
//@ goto-out
void f(void) { _Defer { goto out; } out:; }
//@ goto-past
void f(void) { goto l; _Defer (void)0; l:; }
