# c5lang.md: spec TODOs

Places where `c5lang.md` still leaves a choice open or needs a sentence or more of new
text. Each item says what the compiler currently does, so the spec can either adopt that
or the compiler can be changed. Items are located by section, since line numbers drift.

Resolved since the first version of this list (in the spec or by a small edit): given
priority order, the Paterson rule wording, pointer premises, temporaries not being givens,
the positional call in the derived-instance desugaring, slice operators, the
`slice<T>` to `slice<const T>` conversion, slicing a plain pointer without an upper bound,
the slice member names, C arrays replacing `array<T, N>`, where arrays convert, the array
ABI, array arguments in inference, the string prefix list, the type of `p"…"` in C-compatible mode,
destructuring only in blocks, the reason existentials need destructuring, tag hiding,
parenthesized size arguments, what `c5.h` defines, step 3 only binding unknown parameters,
and `sizeof` parentheses being required only in C-incompatible mode.

## Givens and implicit arguments

- [ ] **Derived Instances — address-of rule.** Say what happens when a given `T*` and a
  given `T` could both satisfy a `T*` parameter. *Implemented:* ambiguous if they are in
  the same scope.
- [ ] **Derived Instances — static initializers.** State that a derived instance cannot
  appear in a static initializer (it needs a call).
- [ ] **Derived Instances — qualifiers.** Say that taking the address of a `const` given
  only satisfies a pointer-to-const parameter, and that top-level qualifiers are ignored
  for by-value parameters. *Implemented:* as described.
- [ ] **Derived Instances — Paterson measure.** "More complex" is not defined.
  *Implemented:* count type constructors and variables, after stripping one pointer level
  from the premise; additionally no type variable may occur more often in a premise than
  in the result.
- [ ] **Inference step 4 — givens can bind type arguments.** Say that matching a given may
  determine type arguments still unknown after step 3. *Implemented:* yes, so `first(&x);`
  works as a plain statement with no expected type.
- [ ] **Implicit Arguments — `forall` givens.** State that every type parameter of a
  `forall` given must appear in its type (for a given function, in its result type).
  *Implemented:* an error at the declaration otherwise.
- [ ] **Named Arguments — function pointers.** *Implemented:* named arguments are allowed
  through a function pointer, using the parameter names of the pointer's type; implicit
  resolution applies only to direct calls of a declared function.

## Type inference

- [ ] **Step 3 — "the call is the whole expression".** Define it. *Implemented:* the
  expression must start with the name of the polymorphic function, and the call's closing
  parenthesis must be followed by `;`, `,`, `)` or `}`.

## Arrays, slices, strings

- [ ] **Arrays — assignment and initialization.** The spec no longer says that `x = y`
  copies an array. *Implemented:* it does, in both modes, as does `int a[3] = b;`. In a
  brace-enclosed list an array initializes an array member as a whole, except in a `.c`
  file when the first element is a pointer or `bool`, where it is still a pointer as in C.
- [ ] **Arrays — comma and conditional in C5 files.** The spec lists them as places that
  decay in C-compatible mode. *Implemented:* in a `.c5` file the result is the array
  (so `auto v = c ? x : y;` copies, and `sizeof` gives the array size).
- [ ] **Arrays — parameters of unknown length.** *Implemented:* `void f(int a[])`, and so
  `char *argv[]`, is an error in a `.c5` file, since it cannot be passed by value. A
  `va_list` parameter is still adjusted to a pointer.
- [ ] **Arrays — returning.** *Implemented:* a function returning an array can only be
  declared in a `.c5`/`.h5` file (for example with `typeof(int[3]) f(void)`), but can be
  called from either mode.
- [ ] **Slices — no pointer decay.** *Implemented:* a slice is never converted to a
  pointer, including by a cast; `.data` must be written. `s[i]` and `s[a ... b]` still
  index the slice directly.
- [ ] **Slices — from arrays.** *Implemented:* only an lvalue array of known length
  converts. A string literal is one, and its elements are not const, so
  `slice<mut, unsigned char> s = "text";` is accepted.
- [ ] **Slicing — details.** Say that bounds are not checked, and that slicing a `const T*`
  gives `slice<const, T>`.
- [ ] **String Literals — remaining type questions.** State that an empty string is a
  zero-length array, whether elements are `const` (*implemented:* not const, as in C), and
  that adjacent literals must agree on both the terminator and encoding prefix where they
  specify them. *Implemented:* in a `.c5` file a string literal longer than the array it
  initializes is an error; in a `.c` file it is truncated as before.
- [ ] **String Literals — the zero byte after a Pascal string.** Say that it belongs to
  the literal's own storage only. *Implemented:* an array initialized from a Pascal string
  (`unsigned char a[] = "abc";`) has exactly the string's length and no zero byte after it.
- [ ] **`countof`.** *Implemented:* arrays only (not slices), as `_Countof` in every file
  and `countof` in `.c5` files, where it requires parentheses like `sizeof`.

- [ ] **Auto-temporaries — details.** *Implemented:* any non-lvalue operand of `&` gets a
  temporary, including struct and array values; each evaluation of the `&` initializes it
  again. A `void` operand and a bit-field are still errors, and the result is not a
  constant expression, so it cannot initialize a `static` local.

## Constness and variance

- [ ] **Opaque structs.** The spec says an opaque struct's parameters are invariant unless
  marked. *Implemented:* a `forall` struct cannot be instantiated before its definition is
  complete, even behind a pointer, so markers on an opaque declaration have no effect yet.
- [ ] **C-compatible mode.** Say whether the new conversions (function pointers, and
  pointers to pointers such as `int **` to `const int *const *`) apply in `.c` files.
  *Implemented:* they apply in both modes.
- [ ] **Conditional operator.** Say what `c ? a : b` is when the operands are const
  variants. *Implemented:* the operands must have compatible types, as before.
- [ ] **Uncaptured qualifiers other than const.** *Implemented:* a type parameter never
  captures any qualifier; a `volatile` pointee passed for a plain `T*` is rejected when
  the argument is converted.
- [ ] **Explicit type arguments.** *Implemented:* a const-qualified argument for a type
  parameter, as in `Vec<const int>`, is an error.
- [ ] **Mono instances.** *Implemented:* const variants of a type argument share one
  instance, so `f<Foo<mut>>` and `f<Foo<const>>` are the same function.
- [ ] **Unfinished sentence.** The bullet "If the parameter is declared covariant(G) or
  contravariant(G) ..." in the position rules stops mid-word.
- [ ] **`covariant(C)` — which instance's `C`.** When `C` itself changes in the same
  conversion, say whose `C` must be const. *Implemented:* the result's, or the source's if
  `C` is contravariant, so `Vec2<mut, Foo<mut>>` converts to `Vec2<const, Foo<const>>`.
- [ ] **`covariant(C)` — other forms.** *Implemented:* `contravariant(C)` and a list,
  `covariant(C, D)` (all must be const), are accepted. A constness parameter may be used
  where the position depends on itself, including under its own pointer (`C Foo<C>* p`).
  A pointer qualified with two constness parameters is treated as a pointer to mut.
- [ ] **Old markers.** *Implemented:* `+` and `-` are no longer accepted.
- [ ] **Given specificity.** A `forall<constness C>` given and a given for one constness
  are not ordered by either tie-break. *Implemented:* ambiguous if both match.

- [ ] **Existential constness.** The spec only shows `exists` with type parameters.
  *Implemented:* `exists<constness C>` is allowed. In an initializer, `C` is const if any
  member's initializer supplies const to it (ignoring negative positions, as in calls);
  a member that makes it const must come before the other members that mention it.
  When a value is destructured its `C` is unknown: what it qualifies cannot be written,
  and converts only to const or to the same value's `C`.

## Destructuring and switch

- [ ] **Bindings — types.** Say whether a typed binding must match the member's type.
  *Implemented:* it must be compatible; qualifiers on the binding are added.
- [ ] **"Limited lookahead".** `{int x, int y} = f();` is told apart from a compound
  statement by looking for `=` after the matching `}`, which is unbounded lookahead.
  Either accept that or change the syntax (for example a leading keyword).
- [ ] **Positional and designated elements.** Say that positional elements follow the
  members in order, that a positional element after a designated one continues from the
  member after it (as in initializer lists), and whether arrays can be destructured
  (*implemented:* no).
- [ ] **Case patterns.** Say which constants are allowed (*implemented:* any constant
  expression against a scalar member, and inclusive ranges `lo ... hi`), that fallthrough
  between cases works as in C (*implemented:* yes), that a case with no bindings does not
  need a block, and that `default` is allowed.
- [ ] **Case ranges on integers.** Say that ranges are tested in order before the
  single-value cases, and whether overlapping ranges are an error (*implemented:* overlap
  is diagnosed only for ranges of up to 1024 values).
- [ ] **Aliases.** State that the destructured value is copied once, so writes through a
  binding do not affect the original.

## Existentials

- [ ] **Opening.** Add that bindings from two destructurings of the same value do not mix,
  and that the opened types can be named with `typeof`.
- [ ] **`mono exists`.** *Implemented:* `mono exists<…>` alone is an error;
  `mono forall<…> exists<…>` is accepted with the existential parameters erased. Say
  whether the second form is intended for v1.

## Linking and modes

- [ ] **Static locals of mono functions.** They are per translation unit even when the
  function itself is comdat, so two translation units see different objects. Either
  specify that or require them to be merged too. The same question applies to instances
  of `static` mono declarations (*implemented:* local to each translation unit).
- [ ] **Canonical names.** Give the spelling of named structs, unions and enums
  (*implemented:* the tag alone), and of unnamed enums (*implemented:* `enum {A, B}`,
  names only). "No spaces elsewhere" cannot be literal: `unsigned long` and the space
  between a member's type and name are kept.
- [ ] **Inference — arrays for a type parameter.** *Implemented:* an array argument for a
  parameter of type `T` binds `T` to the array type in both modes, so `size("hey")` is
  `size<unsigned char[3]>`.
- [ ] **Toolchain note.** The Linking section depends on a QBE with `comdat` support (the
  `qbe-comdat` fork). Worth a sentence somewhere, since stock QBE 1.3 rejects the output.
