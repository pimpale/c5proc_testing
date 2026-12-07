# C5 Programming Language

C5 is an attempt to make "C with templates" in a well thought-through way.
We want to have a small compiler, simple semantics, and to iron out many of the warts of C.

There are many "modern" C like languages to draw from. To name a few:
* C3 (of course)
* Zig
* Odin
* Jai

C5 occupies a much closer spot to C than any of the above.
1. No name mangling (unless explicitly opted into)
2. Separate TU compilation and build steps.
3. Classic C-like syntax (very high source compatibility, with some limited exceptions).

It is more of a "C dialect" than a separate language. That being said, some changes will likely need to be made to code being ported (although this can be done programmatically).
It is based off of the C23 standard, but adopts some features from C29.

## Features

### Named Arguments

The first feature is that we permit naming arguments. Named arguments must come after all positional arguments. For example:
```C5
int foo(int a, int b, int c, int d);

int main() {
    foo(1, 2, .d=4, .c=3);
}
```

It is an error to give an argument both positionally and by name, or name a parameter twice, or leave a non-implicit parameter unfilled.

The parameter names that are used come from the declaration that is visible at the call site (usually the one in the header). 
Named arguments cannot be used for parameters that don't have names.

### Structured Polymorphism based on Typeclasses

We introduce the following keywords for structured polymorphism: `forall`, `exists`, `mono`, `erased`.

Forall and exists introduce type parameters:
* `forall`: The equivalent of `template` in C++, introducing type parameters.
* `exists`: Introduces a type parameter which is consistent within the struct, but can be omitted elsewhere.

Mono and erased control monomorphization:
* `erased`: fully type erased polymorphism, equivalent to a C function using void pointers. No name mangling is applied.
* `mono`: monomorphizes, generating many copies of the struct or function.

The key thing to note is that these are not duck typed. C5 requires passing vtables to both monomorphized and type erased functions to make use of the type parameters.
This enables type checking to be much simpler than C++.

| Context | erased | mono | 
|---|---|---|
| struct| the struct cannot change layout no matter what arguments are passed. | the struct may change layout depending on what arguments are passed |
| function| one function body will be emitted. The function cannot change behavior based on the type, and has no knowledge of the type's internal structure, or even its size. The object name does not contain any angle brackets | the function implicitly has access to the size, alignment, etc of the type. Many function bodies are generated. |
|constant| One object is generated | Many copies of the object are generated |


We'll give a demo, starting with `forall`:

In C++, you could do:
```C++
template<typename T>
T add(T a, T b) {
    return a + b;
}
```

Instead, in C5 you must use vtables:
```C5
forall<type T>
typedef struct {
    T (*add)(T, T);
} Add;

mono forall<type T>
T add(T a, T b, Add<T> add_vtable) {
    return add_vtable.add(a, b);
}
```

Observe that the struct can be merely `forall` since it only contains pointers, and thus its layout is independent of the type variables.

However, we needed to use `mono forall` on `add` here since its function body will depend on its argument (returning a struct works differently than returning an int).

We can do:
```C5
forall<type T>
T* add(T* a, T* b, Add<T*> add_vtable) {
    return add_vtable.add(a, b);
}
```

This generates only one body, one that is not name mangled, and can be called from C trivially.
This C code is equivalent:
```C
typedef struct {
	void* (*add)(void* a, void* b);
} Add;

void* add(void* a, void* b, Add add_vtable) {
	return add_vtable.add(a, b);
}
```

In `erased` code, you cannot use the variables to instantiate a mono body, since instantiation requires information that doesn't exist at this point, like the size and alignment of the type.
You can however instantiate mono structs behind pointers. Eg, declaring a variable like `Vec<T>*` is fine in erased code, as long as you don't try to access it. 

In both mono and erased contexts, a captured type lacks all of its qualifiers. Therefore, `T` can never be a `const int`, for example. This is useful, because otherwise you would never be able to write to a value T because it could be const.
Constness can be captured separately (discussed later).


We'll get to `exists` in [a later section](#existential-types).

### Implicit Arguments

Obviously, passing around many vtables will get noisy. Thus, we need a way to reduce noise associated with them.
Our solution is implicit arguments. 

```C5
mono forall<type T>
T add(T a, T b, implicit Add<T> add_vtable) {
    return add_vtable.add(a, b);
}
```

Note that implicit parameters are just regular parameters in the ABI. Their main use is simply ergonomics, in order to reduce noise from repeatedly passing lists of vtables.
The variadic arguments always come last, and can never be implicit.
Naming a function without calling it gives a function pointer where the implicit parameters are converted to normal parameters.

The rule is that positional parameters fill only the parameters that are not implicit, in order. Implicit parameters must be either inferred or provided by named arguments.

Then:
```C5

int addInt(int a, int b) {
	return a + b;
}

int main() {
    given Add<int> add_int = { .add = addInt };

    // here, add is the monomorphized function in the prior code block
    add<int>(1, 2);
}
```

As long as there is at least one value of that type in scope declared with `given`, it will be selected during the function call. 
The deepest scoped matching given will be chosen, just like Scala. If there are multiple givens of the same scope, the most specific one will be chosen.
An error will be raised on ambiguity. See [Implicit Argument Priority](#implicit-argument-priority) for details.

Implicit function arguments have `given` automatically.

Another example:

```C5
double addDouble(double a, double b) {
    return a + b;
}

given const Add<double> ADD_DOUBLE = { .add = addDouble };

int main() {
    // uses ADD_DOUBLE 
    add<double>(1.0, 2.0);
}
```

Here's what we mean by more specific gets chosen:
```C5
mono forall<type T>
given const Eq<T> BYTE_EQ = { .eq = byte_eq<T> };

given const Eq<int> INT_LOGICAL_EQ = { .eq = int_eq };

int main() {
   assert_equal<int>(1, 1); // uses INT_LOGICAL_EQ
   assert_equal<double>(1.0, 1.0); // uses BYTE_EQ<double>, since it is the most specific that fits.
}
```

Here's how nesting priority works.
```C5
int addInt(int a, int b) {
	return a + b;
}

int addIntTrapping(int a, int b) {
 int out;
 if(ckd_add( &out, a, b)) {
     exit(1);
 }
 return out;
}

int main() {
    given Add<int> add_int = { .add = addInt };
    given Add<int> add_int_trapping = { .add = addIntTrapping };
    // error: ambiguous
    add<int>(1, 2);

    { 
        // lexically scoped declarations override
        given Add<int> given_add = add_int;

        add<int>(1, 2); // used add_int (through given_add)

        // can directly specify overrides
        add<int>(1, 2, .add_vtable=add_int_trapping);
    }
}
```


Beware of things like these:
```C5
mono forall<type T>
given T x;

add<int>(1, 2); // probably crashes at runtime, but compiles.
```

Another footgun is duplicate implicit arguments of the same type. They will end up resolving to the exact same variable.

### Derived Instances

Givens can also be functions. This allows creating more complex vtables on demand from other vtables. In other languages with these behaviors, the parameters that go into these vtable constructors are often called "premises".
The following example illustrates:

```C5
given int SOME_INT = 1;
given double SOME_DOUBLE = 2.0;


struct Thing {
    int* i;
    double* d;
};

// given functions have all parameters automatically resolved implicitly.
given Thing SOME_THING(int *si, double *sd) {
    return {
        .i=si, 
        .d=sd
    }; 
}
```

On its own this is not particularly useful, since it would be equally easy to directly set the fields to SOME_INT or SOME_DOUBLE.
The main use case for this is when we need to automatically create a `given` based on parameters. 
For example, suppose we have a vector of integers `Vec<int>` and a corresponding implementation of equality for int.
How can we create an implementation of logical equality for a vector of integers?

Givens with premises can be used with `mono forall` to solve this:
```C5

forall<type T>
struct Eq {
    // if we are comparing containers, then inner is a pointer to the implementation of equality for the element
    // this pattern is common for vtables that are to be implemented on data structures
    // This version of Eq doesn't use existentials, which we'll introduce later.
    const void* inner;
    bool (*eq)(const void* inner, T* a, T* b);
};

bool eq_int(const void* inner, int* a, int* b) {
    return *a == *b;
}

given const Eq<int> EQ_INT_LOGICAL = {
    .inner = NULL,
    .eq = eq_int
};

given const Eq<double> EQ_DOUBLE_LOGICAL = { /* ditto */ };

mono forall<type T>
bool eq_vec_logical(const void* inner_raw, Vec<T>* a, Vec<T>* b) {
    const Eq<T>* inner = inner_raw;
    size_t len = vec_len(a);
    if(vec_len(b) != len) {
        return false;
    }
    for(size_t i = 0; i < len; i++) {
        if(!inner->eq(inner->inner, vec_at(a, i), vec_at(b, i))) {
            return false;
        }
    }
    return true;
}

mono forall<type T>
given Eq<Vec<T>> EQ_VEC_LOGICAL(const Eq<T>* elem) { 
    return {
        .inner = elem,
        .eq = eq_vec_logical<T>
    };
}

forall<type T>
bool eq(T* a, T* b, implicit const Eq<T>* e) {
    return e->eq(e->inner, a, b);
}

int main() {
    Vec<int> ints_a = {/*something*/};
    Vec<int> ints_b = {/*something*/};
    eq(&ints_a, &ints_b);
    // desugars to
    // Eq<Vec<int>> t0 = EQ_VEC_LOGICAL(.elem=&EQ_INT_LOGICAL);
    // eq(&ints_a, &ints_b, .e=&t0);
}

```

The given resolution process will resolve a T* if a given of T exists in scope by taking the address of that T.
The given resolution process also applies the Paterson rule: the selected premises will never be more complex than the output of the function. Any resolution loops are defined as errors.
The temporaries created by this process live as long as the block they are enclosed in. (The same as other temporaries in C5).

One limitation of derived instances is that they do not live long enough to store in data structures by default. 

### Const Polymorphism

In C, we have const pointers: 
```c
size_t strlen(const char*);
```
The const is basically just to document permission, and can easily be casted away. Few optimizations can be made on its basis.
However, it has an annoying property that we see in functions like strchr:
```c
// should it accept const char* instead?
char* strchr(char *in, int c);
```
The constness of the output should depend on the constness of the input. `strchr` does not modify its input, but the user may want to. 
Thus, returning a const char* is inappropriate when the input is not const. However, making it a normal char* forbids it from being used with const input.
C fixes it using _Generic:
```c
#define strchr(s, c) _Generic((s), \
    const char *: (const char *)(strchr)((s), (c)), \
    char *:       (strchr)((s), (c)) \
)
```
This is clearly a pretty suboptimal solution.
The alternative syntax is:
```c5
forall<constness C>
C char* strchr(C char* in, int c);
```
This has essentially the same behavior, but is better integrated with the polymorphism system declared earlier.

Constness has another important property: subtyping. Specifically, a mut value can always be treated as a const value (just don't modify it) so mut is a subtype of const.
This is why in C we are allowed to pass a mut pointer to a function that takes a const pointer.

This subtyping relationship shows up in the type system in a few ways:

#### Covariance and Contravariance in Pointers
In C, the following is legal:
```C
int x;
int* p = &x;
const int* q = p;
```

This is because every pointer to mut can be treated as a pointer to const. Going from mut to const is an instance of **covariance**.

However, the following is not legal in C but is still theoretically valid:
```C
int read(const int* v);
int (*f)(int*) = read;
```
This is because a function that accepts a const pointer can also accept a mut pointer.
In C5 though, this is valid. This relationship, going from a const param in a function to a mut param in a function is an instance of **contravariance**.

Note that it is only function parameters that have the contravariance. Return types are covariant:
```C
int* read(int* v);
const int* (*f)(int*) = read;
```
The above is illegal in C but legal in C5.

#### Covariance and Contravariance in Structs
C5 extends both of these relationships to structs.

Suppose we have a vector of potentially const structs.
```C5
forall<constness C>
struct Foo {
    C int* elem;
};

forall<type T>
struct Vec {
    T* data;
    size_t len;
};

Vec<Foo<const>> myvec;
```
It's annoying that if we have a vector of `Foo<const>`, we can't append a mutable foo, even though any given element of myvec can only be treated as a `Foo<const>`.

We can always create a const Foo relying on pointer conversion like so:
```C5
Foo<const> constfoo = { .elem = mutfoo.elem };
```
But as structs get more complex, this quickly gets annoying. We want a way to turn a `Foo<mut>` into a `Foo<const>` cleanly.

In order to facilitate this, we can mark Foo's constness parameter as **covariant**, IE, any value of `Foo<mut>` can be converted to a `Foo<const>`:
```C5
forall<covariant constness C>
struct Foo {
    C int* elem;
};

Foo<mut> m = alloc_foo();
// legal now
Foo<const> c = m;
vec_push(&myvec, m);
```

There is another case though: **contravariance**:
```C5
forall<contravariant constness C>
struct Bar {
    int (*func)(C int* param);
};

Vec<Bar<mut>> myvec2;
```
Here, `Bar<mut>` is actually less strict than `Bar<const>`, in the sense that any `Bar<const>` can be treated as a `Bar<mut>` without causing problems, for the same reason as in the second case in the above section.
So, we should want a way to automatically convert `Bar<const>` to `Bar<mut>`. This is accomplished in C5 with the `contravariant` qualifier.
```C5
forall<contravariant constness C>
struct Bar {
    int (*func)(C int* param);
};

Bar<const> c = { &my_readonly_func };
// legal now
Bar<mut> m = c;
vec_push(&myvec2, c);
```

But it's not just constness parameters that permit subtyping, but also type variables:
```C5
forall<covariant type T>
struct View {
    const T* data;
    size_t len;
};

View<Foo<mut>> ms = ...;
// legal: every mutable element can be treated as a const element
View<Foo<const>> cs = ms;
```

and

```C5
forall<contravariant type T>
struct Show {
    void (*show)(const T* item);
};

Show<Foo<const>> sc = { &show_const_foo };
// legal: a function that can show a Foo<const> can show a Foo<mut>
Show<Foo<mut>> sm = sc;
```

The `covariant` and `contravariant` modifiers are not permitted on `exists` clauses, or in `forall` clauses on variables or functions. They are also not permitted on `size` parameters anywhere.


Pointers to structs can convert too, but only to pointers to const of the converted struct. This prevents soundness issues. A legal conversion can be:
```C5
Foo<mut> *a = &some_foo;
// legal
const Foo<const>* b = a;
// illegal
Foo<const>* b2 = a;
// because then you could do:
b2->elem = &some_const_int;  // allowed through Foo<const>
*a->elem = 5;                // writes a const int through Foo<mut>
```

Finally, we must revisit the Vec struct. One annoying thing with the current structure is that we cannot automatically convert a `Vec<Vec<Foo<mut>>>` to a `Vec<Vec<Foo<const>>>`. 

This is because `Vec` contains a mutable pointer. Thus, T, the type within the vector, cannot be covariant.

We can change that if we structure vec as so:
```C5
forall<covariant constness C, covariant(C) type T>
struct Vec {
    C T* data;
    size_t len;
};
```
Now, T is covariant, but only if C is `const`. The parentheses around C declare that T's covariance depends on C being const. 

Let's sum up the rules:

When a parameter lacks either a `covariant` or `contravariant` modifier, it is regarded as invariant, and cannot be converted one way or another. 

However, both `covariant` and `contravariant` marked type or constness parameters have restrictions on their uses. First we need to define some terminology:
* Positive (covariant) positions are: a struct member's type or qualifier, the pointee of a pointer to const (eg, T is in covariant position in `const T* elem;`), or a function pointer's return type.
* Negative (contravariant) positions are: a function pointer's parameter types.
* Zero (invariant) positions are: the pointee of a pointer to mut (eg T in `T* elem;`).
* An argument to a substruct acts as if it is in the position of that substruct's parameter declaration.
    * Eg, if the substruct parameter is declared with `covariant`, it is in a positive position, and so on for negative and zero.
    * If the parameter is declared covariant(G) or contravariant(G), we must look at the argument supplied to `G`. If `const`, the positio
* We use the term `substruct` for a parameterized struct that is instantiated within the struct. This substruct can appear in any location where a type is valid.

Matching at a high level is like multiplying the signs of the positions. The sign of the parameter you use must match the product of the positions.


An example:
```C5
forall<covariant     constness C> struct Foo { C int* elem; };
forall<contravariant constness C> struct Bar  { int (*func)(C int* param); };

forall<covariant     type T> struct View { const T* data; size_t len; };
forall<contravariant type T> struct Show { void (*show)(const T* item); };
forall<              type T> struct Vec1 { T* data; size_t len; };

forall<covariant constness C>
struct Example {
    // + arg in + position
    View<Foo<C>> items;    // ok
    // - arg in a - position (cancels out)
    Show<Bar<C>> thing;    // ok

    Vec1<Foo<C>>  scratch;  // error: C is in an invariant position
    Show<Foo<C>> printer;  // error: C is in a contravariant position
};
```

A parameter declared with `covariant(C)` means that this parameter may change in a conversion, but only when C is const.

Such a parameter may be used as the pointee of a `C`-qualified pointer, ex: `C T* data;`

When you use a struct that has a `covariant(C)` parameter, the constness value that is provided to C determines the behavior of the slot:
* `const`: the slot is ordinary covariant.
* `mut`: the slot is invariant.
* another constness parameter `P`: the slot is covariant only when `P` is const. Whatever you put in it must have the same constness as `P` itself, or be a type parameter declared `covariant(P)`.

```C5
forall<covariant constness C, covariant(C) type T>
struct Vec2 { C T* data; size_t len; };

forall<covariant constness C>
struct A { Vec2<const, Foo<C>> v; };  // ok: a const pointer, so the slot is ordinary covariant

forall<covariant constness C>
struct B { Vec2<mut, Foo<C>> v; };    // error: a mut pointer, so the slot is invariant

forall<covariant constness C>
struct D { Vec2<C, Foo<C>> v; };      // ok: C only ever changes to const, which is when the slot allows it

forall<covariant constness C, covariant(C) constness E>
struct F { Vec2<C, Foo<E>> v; };      // ok: E says it can only change when C is const

forall<covariant constness C, covariant constness E>
struct G { Vec2<C, Foo<E>> v; };      // error: E claims it can always change, but it cannot when C is mut
```

Just like in C, pointers of any type may be cast to pointers to any other type, even pointers to const values can be cast to pointers to mut values.
In these cases it is the user's responsibility to ensure that const data is not modified. Like in C, it is acceptable to access data through these pointers.
It is possible to write through these pointers too as long as the data was originally mutable.

C doesn't permit any struct casting directly. C5 extends C by permitting struct values to be cast to any const-variant (that is, any struct that differs only in constness arguments at any depth) directly without going through the pointer cast:
```C5
Foo<mut> m = alloc_foo();
Foo<const> c = m; // implicit conversion
//error
Foo<mut> m2 = c;
// permitted with explicit cast
Foo<mut> m3 = (Foo<mut>)c;
```

The conditional operator applies the same conversion between its second and third operands. If one is a const variant of the other and converts to it, it is converted, and the result has the other's type. This mirrors C, where `c ? (int*)p : (const int*)q` is a `const int*`:
```C5
slice<mut, uint8_t> m = ...;
slice<const, uint8_t> k = ...;
auto s = cond ? m : k; // slice<const, uint8_t>
```
If neither operand converts to the other (eg, `X<const, mut>` and `X<mut, const>`), it is an error.

### Auto-Temporaries

C5 also has auto-temporaries, enabling taking the address of R-values. This applies to both modes.

Currently, in C this an error:
```C
foo(&bar())
```

C5 makes this equivalent to:
```C5
auto t0 = bar();
foo(&t0);
```
This behavior has a precedent in C, where you can currently take the address of a compound literal. We generally follow that behavior in that:
* The pointers obtained through this are mutable
* The temporary has block scope (ie it lives till the end of the enclosing lexical block).

This is a minor QoL feature that becomes more important as expressions tend to grow larger in C5. This behavior is disallowed at file scope. 

### The Array and Slice types

C5 has three different kinds of entities that may be indexed with []:
1. Pointers: These work the same way as in C.
2. Arrays: These mostly work the same way as in C, but in C-incompatible mode, these do not undergo parameter type adjustment. Instead, they are passed and returned by value. However, in C-compatible mode, these undergo type adjustment in function parameters.  
3. Slices: C5 has a slice type written as `slice<const, int> x`. Under the hood, it is a two element struct, with a pointer (`data`), followed by a `size_t` length field (`length`). 

#### Arrays in C5

First, we need to discuss a major wart in C:
```C
void func(int x[5]) {
    // sizeof(x) == the size of the pointer
}
```
Basically in C, array parameters are syntactically converted into pointers. This is known as "parameter type adjustment". The `int x[5]` becomes `int* x`. At the same time, arrays also undergo pointer decay when used in a function. 

C5 makes it such that in both modes, arrays no longer undergo pointer decay by default when being passed to a function. Instead, the new rule is that an array converts to a pointer where a pointer is required and to a slice where a slice is required. But, where the destination has array type, it is copied by value.

This preserves backward compatibility for functions defined in C-compatible mode. In this case, we want the function to receive a pointer. 
```C
// in def.h
void func(int x[5]);  // undergoes parameter type adjustment to int* x

// in main.c OR main.c5
int myarr[5] = {};
func(myarr); // myarr decays to int* because the parameter type is int*
``` 

However, if we define the function in c5 mode, we want it to receive a copy of the array:
```C5
// in def.h5
void func(int x[5]); // x is still int[5]

// in main.c OR main.c5
func(myarr) // myarr does not decay to int*
```

There are some places in C-compatible mode where decay MUST occur though (where there is no destination type):
* `auto p = myarr;` (p must be int* in c23)
* `_Generic(arr, ...)`
* operands of the comma and conditional operators

Variadic arguments are decayed to pointers in both modes. 

By-value arrays are passed the same way a struct containing just that array would be passed.

#### C5 Slices
Slices are essentially just structs that are effectively defined as:
```C5
forall<covariant constness C, covariant(C) type T>
struct slice {
    C T* data;
    size_t length;
};
```

Slices are not scalars. You cannot do `if(s)`, `!s` or `s == t`. 

The primary purpose of the slice is to enable syntax sugar around slicing. It is explicitly a view of the data. Thus, passing it by value only passes the underlying array by reference.
The two members (.data and .length) can be accessed manually. There is no pointer decay for slices.

It also can basically replace the null terminated string in most contexts. 
You should use unicode functions where needed though, as chars are not code points.

Slices cannot be initialized via array initializer syntax though, as this conflicts with their struct based nature: 
```C5
slice<mut, int> x = {0}; // not a slice of [0]! Instead, a null slice (null ptr, 0 length)
```

A slice can be created explicitly via struct construction, or through slicing:
The specific slicing syntax that we can use (applies to slices, pointers and arrays) is p[n ... m] and p[... m], when we care about a 0 indexed prefix.
Slice length for p[n ... m] is m - n + 1. Thus, p[0 ... len - 1] is safe even when len is 0.
p[n ...] and p[...] are also permissible when indexing a slice or array (but not a plain pointer), for a slice to the end.
Slice ranges are inclusive. This is the same syntax used in C29 case ranges.

The actual way to get a slice of [0] is:
```C5
int y[] = { 0 };
slice<mut, int> x = y[...];
```

### String Literals

Most C libraries expect a null terminated string, and will otherwise read past the end of the string (which may lead to undefined behavior). However, C5 libraries don't need null terminated strings, since they carry the length of the string elsewhere. Using a string which includes the null terminator as part of it may then produce undesired results, like a concatenatation of two null terminated strings having a null byte in the middle.

C5 string literals aim to make porting easier by:
* Always having the text of the literal (eg, "hello") followed by a zero byte.
* But whether that zero byte is included in the length of the array depends on whether it is a C style string (yes) or a Pascal string (no).

```C
// c string includes the null byte in the length of the array
char x[2] = "a";
// pascal string does not
char x[1] = p"a";
```

This is what Zig, Odin, and C3 do as well.

By default, strings are C-style in C-compatible modes, and Pascal style in C-incompatible modes. If you want to specify the type of the string explicitly, C5 supports two new prefixes before strings:
* `p"`: pascal style 
* `c"`: c style

Both of these can be combined with one of the encoding prefixes (`n`, `L`, `u8`, `u`, `U`), eg `pL`, or `cu8`. The p or c must come before the other encoding flags.

It also supports a new prefix:
* `n"`: native encoding. This is the default in C, unless some prefix is applied.

These prefixes can be used from both C compatible and C incompatible code.

Additionally, in C-incompatible mode, all strings (both pascal and c) are in UTF8 (the equivalent of C23's u8 strings) unless prefixed with `n`. This means strings are of type unsigned char instead of normal char. Both types of string literal are array typed in both modes. To sum up:
```C5
// c compatible mode
char x[2] = "a";
char y[1] = p"a";
// c incompatible mode
unsigned char x[1] = "a";
```

### Destructuring and extending switch
We introduce destructuring syntax for variable assignments and switches.
The syntax broadly mimics ML-family languages, where destructuring appears similar to the designated initializer syntax.
```C5
struct Point {
  int x;
  int y;
};

{.x=int x, .y=int y} = get_point();
// or simply
{auto x, auto y} = get_point();
```
Destructuring is not allowed at the top level, only in blocks.

Each binding is introduced with a type name or auto. This keeps parsing C5 simple with limited lookahead.

To avoid binding certain fields, you can write:
```C5
{int, auto y} = get_point();
```
This mirrors how unnamed parameters work in functions.
Nested destructuring is also possible.

But, the standout use case is in switch. We permit switching on structs as well as numbers. First match wins.
```C5
switch(get_point()) {
  case {1, int y}: {
    return y;
  }
  case {2, int y}: { 
    printf(cn"hello %d", y);
    break;
  }
}
```

The rules are that if you use destructuring in a switch where you bind variables, you must use a block for the case. Your bound variables exit scope at the end.
You can destructure unions in switches. This allows you to emulate tagged unions. However, there are no rules for accessing the wrong case. You must be careful.


The main reason for importing this feature is to get multiple return values. 
Specifically, the greatest ergonomic improvements come from error handling:
```c5

typedef enum {
    ERR_OK = 0,
    ERR_NOT_FOUND = 404
    // ... other errors ...
} FileSystemErr;

Result<char*, FileSystemErr> readFile(char* filename) {
    // ...
}


// ...
{ResultKind kind, char* data, FileSystemErr err} = readFile(cn"foo.txt");
if(kind != RESULT_OK) {
  return err;
}

// or, to use pattern matching:
char* data;
switch(readFile(cn"foo.txt")) {
  case {.kind=RESULT_OK, .data=auto val}: {
    data = val;
    break;
  }
  case {.kind=RESULT_ERR, .err=auto e}: {
    return e;
  }
}

```

These names that are introduced into the scope are actually aliases for the struct members. 
Thus, things like bitfields should still have the same effect.

Destructuring works the following way:
```C5
{int x, int y} = get_point();
dosomething(y);
// desugars to
Point p = get_point();
dosomething(p.y);
```

Thus, bitints and such work as expected.

### Existential Types

While type parameter lists introduced by `forall` are certainly the most useful, `exists` also is a useful construction that allows creating objects that hide their implementation, akin to Rust's `dyn Trait` and `impl Trait`.

#### Erased Types in Structs

This is best illustrated with the example of an abstract "allocator".
Without existential types, a fully typed out allocator could look like this:
```C5
struct Allocator {
    void* data;
    void* (*allocate)(void*, size_t);
};
// or
forall<type AllocatorData>
struct Allocator {
    AllocatorData* data;
    void* (*allocate)(AllocatorData*, size_t);
};
```
The former is the traditional C way of typing this struct. It doesn't have type safety. void* can point to whatever.
The latter has type safety, but the downside is that it has to carry around an extra AllocatorData type argument. 
We can't add two different allocators of the latter to a vector, even if their layouts and use are exactly the same:
```C5
Allocator<LibCAllocator> la = get_libc_allocator();
Allocator<ArenaAllocator> aa = get_arena_allocator();

// can only store one kind of allocator (for no reason)
Vec<Allocator<LibCAllocator>> v = ...;
```

The solution is existential types:
```C5
exists<type AllocatorData>
struct Allocator {
    AllocatorData* data;
    void* (*allocate)(AllocatorData*, size_t);
};

// The existential types are not mentioned
const Allocator la = get_libc_allocator();
const Allocator aa = get_arena_allocator();

// can now store them in containers
Vec<Allocator> v = ...;
```

A key fact about existential types is that the members of two different allocator values have different types: typeof(la.data) != typeof(aa.data). 
Essentially, every value of an existential type gets its own unique type variables that are not interchangeable.
Thus, existential types come with restrictions:
* When you initialize the struct, or create a new value of the struct, the types are checked for consistency. You cannot use one type for the existential parameter in one member, and another in another member.
    * A null pointer constant (`NULL`, `nullptr`, or `0`) may initialize any pointer member, and does not determine or contradict an existential parameter. So `{ .data = NULL, .allocate = NULL }` is valid, as is a null `data` next to a non-null `allocate`.
* Members of the struct that don't mention the existential type can be accessed freely.
* Members of the struct that mention the existential type cannot be accessed through dot notation. They can only be accessed through destructuring, or initialization of the entire struct. The reason why only destructuring is permitted is that it gives the variables consistent and unique types that do not funge with other existential types.

#### Monomorphized Types in Structs

Planned, but not implemented in v1.

#### Existential Types on Functions

Planned, but not implemented in v1.

### Miscellaneous smaller changes and notes:

* typeof requires parentheses around its argument. In C-incompatible mode, so does sizeof.
* return statements take initializer lists in the grammar, enabling using struct initializers in return position. 
* C29's defer is implemented (exactly the way it is in C29).
* Range syntax for cases is identical to the range syntax for slices (described in C29). 

## A closer look at C5 polymorphism

`forall` may precede the following:
* struct declarations
* functions
* variable declarations.

`exists` may precede the following:
* struct declarations 

If `forall` and `exists` are used together, `exists` must always come after `forall`. You cannot repeat forall and exists declarations.

`mono` and `erased` can only come before the first `forall` or `exists` clause. If neither is specified, `erased` behavior is assumed. Mono or erased before a non-polymorphic function is an error.
For `mono` functions and variable declarations, the compiler will generate a family of related values for each instantiation. 
For `erased` functions and variable declarations, the compiler will generate at most one.

Both `forall` and `exists` use the same type-parameter-list. This list is enclosed in angle brackets, and must contain one or more parameters. See the example below:
```
forall<type A, size B, constness C>
```
Each parameter must be one of `type`, `size`, or `constness`.

Note that `constness` will always be erased, even if `mono` is applied. 

A `<` following an identifier opens an argument list only if that identifier names a `forall` entity in the current scope, (or `slice`) otherwise it is the less-than operator.
Inside an argument list, a `>>` token closes two lists. If an argument contains a top-level comparison, bitwise, logical, or conditional operator, it must be parenthesized.
* This also applies to top level `>`, `<`, `>>`, `<<` `==`, `&`, `|`, `&&`, and `?:`.


### Type parameters
Type parameters introduced by `erased` are incomplete. You can have pointers to them, but you cannot know their size or alignment.
Type parameters introduced by `mono` can have their size and alignment known. It is possible to access their bytes directly, permitting byte-level equality comparisons. 
However, their members are unknown, and duck typing C++ style doesn't work. They cannot be treated as integers, for instance, (even if they are).

Even if inside a mono context, and you are trying to initialize a struct, you must treat the initializer of that type variable as a leaf. For example, in this example:
```C5
mono forall<type T>
struct Pair {
    T first;
    T second;
};

// in a mono context function:
mono forall<type T>
void foo(T a) {
    struct Pair<T> p = { a, a };
}
```
In C, you can do brace elision to initialize subobjects. However, we ban this in this context. For example, if T were `struct {int i; int j}`, then initializing it with {1,2,1,2} would work. However, in C5 in this context, you can't do this. Each member that is a type variable must be initialized by a discrete expression (so {{}, {1, 2}} would work).

### Constness parameters
Constness has two values: `const` and `mut`. Mut is the default. It captures the difference between a type having const and not. It does not capture other modifiers like atomic, volatile, or restrict.

### Size parameters
C5 offers a `size` parameter that allows polymorphic constructions to abstract over array sizes.
In `erased` contexts, this value is totally erased. It is not legal to access N or measure the size of the array.
In `mono` functions, this value is accessible as a constexpr of type size_t. 
Specialization failures (eg via _Static_assert), unlike C++, are fatal errors, and will be raised at the place of instantiation, with a note pointing back to the line where the failure happened in the polymorphic body.

Size parameters are never passed as a runtime parameter.

### Example: Collections 

Suppose we have a vector of type T which maintains an allocator.
If we wanted to implement the Collection trait for it, we could do the following:

```c5

// there are no higher kinded types or associated types.
// However, it is relatively simple to list both self and elem in the forall type param list.
forall<type Self, type Elem>
typedef struct {
    size_t (*len)(const Self*);
    Elem*  (*at)(Self*, size_t);
} CollectionVT;

// functions can use Collection while being ignorant about the actual type like:
forall<type C, type E>
E* first(C* c, implicit CollectionVT<C, E> coll_vt) { return coll_vt.at(c, 0); }

// We can implement Collection for vec by defining a global variable.
mono forall<type T, type A>
given const CollectionVT<Vec<T, A>, T> COLL_VEC = { .len = vec_len<T, A>, .at = vec_at<T, A> };

// now if we want to use first for a vec of ints, we can:
int main() {
    Vec<int, LibcAllocator> x = new_vec();
    vec_push(&x, 1);

    // automatically infers type and uses the selected instance
    // the most specific given that matches is used.
    int* f = first(&x);
}
```

### Implicit Argument Priority
We generally follow the lead of Scala in defining the selected instance as the one that is compatible at the deepest scope. 

There are two tiers of tiebreakers:
* Most specific at type variable substitution
* Most general in terms of subtyping

In the first level of tie-breaking, we select the most specific (wrt type variable substitution) compatible type.
Type variable specificity is a partial order on the givens' types. Type A is more specific than type B if A can be obtained from B by substituting for B's type variables, but not vice versa.

Examples:
* `Eq<int>` is more specific than `Eq<T>`.
* `Eq<Vec<int>>` is more specific than `Eq<Vec<T>>`, which is more specific than `Eq<T>`.
* `Eq<Pair<T, T>>` is more specific than `Eq<Pair<A, B>>`.
* `Eq<Pair<int, U>>` and `Eq<Pair<T, int>>` are incomparable.

If there are several remaining candidates at the same type-variable specificity level that are const variants of each other, the most general one is selected. That is, the candidate that the others convert to.
This is a partial order as well, there can be incomparable cases like: `X<const, mut>` and `X<mut, const>`.

Remaining ambiguity is an error.

### Implicit Arguments and Type Inference

Suppose we have a call `f<type_args>(args, .overrides=overrides)`. Then:
1. First, explicit type arguments take precedence. Either the list is omitted, or all arguments must be written, using `auto` for those to be inferred.
2. 
    Second, we infer from arguments. We unify the parameter type with the argument type structurally. The argument type is used after lvalue->rvalue conversion, with top-level qualifiers dropped. For an array passed by value, element qualifiers are dropped as well. Parameter types are used after any parameter adjustment in the C-compatibility mode of where the function was declared. There are two exceptions:
    1. A pointer parameter P* matches an array of E by unifying P with E, including its constness.
    2. A slice parameter slice<C, P> matches an array of E by unifying P with E, and C with the constness of E.

    Other than that, 
    * Implicit type conversions (eg from int to float) are not considered yet at this stage.
    * Const can be captured via a constness qualifier. If const is not captured, then passing a const type to a generic type not marked const is an error.
    * We infer from left to right at the call site. Ordering of named parameters matters for whether resolution succeeds or not.
    * For `type` and `size` parameters, the first occurrence sets the parameter.
    * A constness parameter is `const` if any argument supplies `const` to it, ignoring occurrences in negative positions. Otherwise it is `mut`. 
3. We then unify the return type of the call with the expected type (binding only the parameters that are still unknown), but only in the contexts: 
    * the right side of =
    * the operand of return
    * the whole initializer of a declaration with a concrete type.
    * In other contexts, this is skipped.
4. Then, we attempt conversions:
    * Once all type parameters have been bound, for argument types that do not match the parameter type we check if we can convert it legally by applying the rules for [const conversion](#covariance-and-contravariance-in-structs). If this fails, we raise an error.
    * At this stage, we also apply implicit data type conversions (eg, int to float) if needed. (Note: in a case where we have `forall<type T>T max(T a, T b)`, `max(2, 1.5f)` and `max(1.5f, 2)` bind different types.) 
    * Array-to-pointer and array-to-slice conversions are applied at this stage as well.
5. Finally, we search for givens for the remaining implicit parameters:
    * We collect all givens in scope whose type unifies with the parameter. For given functions, we collect those which have the return type unifying with the parameter. We consider givens that can be implicitly const-converted into those of the correct type.
    * The candidate with the deepest scope that unifies is picked. If there are many candidates at the same scope level, we use the implicit argument priority described above. Remaining ambiguity is an error (see [Implicit Argument Priority](#implicit-argument-priority)).
    * If the candidate is a given function with premises, we resolve those premises.
    * There is no backtracking.

In both `erased` and `mono` contexts, the inference proceeds treating the type parameters as an opaque type. It only happens once per definition, not once per instantiation.

### Linking
Each instantiation of a mono function or variable is a distinct entity that has the linkage rules that are otherwise appropriate for it.
Comdat linkage will be used if external linkage is requested.

It has a canonical name:
* One space after each comma. 
* all typedefs resolved. Structs, Unions, and Enums have a space but no newline between members. The last member has no space between the semicolon and the end bracket.
* No spaces elsewhere.
* size arguments as decimal numbers
* mut and const arguments erased everywhere. They leave an empty slot.
* Pointers and arrays decode as they would be declared.

Eg, if we have:
```C5
mono forall<type T, size N, constness C>
typeof(C T[N])* foo(typeof(C T[N])* in) {
    return in;
}
```
Then a fully qualified instantiation might be 
```
foo<struct {int x; int y;}, 5, >
```

## Controlling C compatibility

Different files have different requirements for classical C compatibility. There are two modes for c5:
1. C compatible
2. C incompatible

In reality, both are slightly incompatible with C. But the former is far more compatible.
Mode applies per file. When the file being parsed or included ends in .c or .h, it is parsed in C compatible mode. If it ends in .c5 or .h5 it is parsed in C incompatible mode.

One important note is that macro definitions expand with the mode where they were defined. That is, if I define a macro in a regular .h file and include it inside a .c5 file, the expanded code uses C-compatible mode.
The same applies to a .h5 file being included in a .c file. The macro argument has the mode at the call site.
The results of `#` and `##` have the mode of the file where the macro using them is defined. 
This facilitates source-level compatibility between c5 and c.

### C5 C-Incompatible Mode

In idiomatic C5, the following are banned:
1. VLAs
2. _Generic

Also, like in C++, struct, union, and enum names are accessible without the prefix "struct", "union", or "enum". This follows C++ rules. Like C++, an ordinary identifier in the same or inner scope can hide the name of the struct/enum/union.
Struct, union, and enum names declared in C-incompatible mode are accessible without the prefix even in C-compatible mode (allowing C files to use the types of `.h5` headers).
Conversely, names declared only in C-compatible mode (eg, a struct in a `.h` header that has no typedef) require the prefix in both modes, just as in C.

The list of reserved keywords in C5 incompatible mode is:
* mono
* erased
* forall
* exists
* given
* implicit
* slice
* defer
* countof

There are also contextual keywords:
* As the first word of a parameter in a forall or exists parameter list
    * type
    * size
    * constness
* Before `type` or `constness` in a forall prameter list
    * covariant
    * contravariant
* As the argument for a constness parameter
    * mut

### C5 C-Compatible Mode

When parsing in C compatible mode, the banned features are kept available. Additionally, in C compatible mode, all novel keywords are of the form _Forall, _Exists, etc.
You can do:
```C
#include <c5.h>
```
to be able to use the reserved keywords. (These keywords work in C-incompatible mode as well, in case you included c5.h in C-compatible mode).

`sizeof` does not require parentheses here.

`defer` and `countof` in C-compatible mode are controlled by the:
```C
#include <stddefer.h>
#include <stdcountof.h>
```
header inclusions.