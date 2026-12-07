//@ delimited-escape-bad-digit
char a[] = "\o{18}";
//@ delimited-escape-empty
char a[] = "\x{}";
//@ delimited-escape-out-of-range
int a = '\x{100}';
//@ delimited-escape-surrogate
char a[] = "\u{D800}";
//@ delimited-escape-unterminated
char a[] = "\o{12";
//@ escape-octal-letter-undelimited
char a[] = "\o12";
//@ octal-constant-bad-digit
int a = 0o78;
//@ octal-constant-no-digits
int a = 0o;
//@ preprocess-macro-paste-invalid
#define CAT(a, b) a ## b
CAT(+, /)
