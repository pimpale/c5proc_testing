#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include "util.h"
#include "arg.h"
#include "cc.h"

static void
usage(void)
{
	fprintf(stderr, "usage: %s [-E] [-t target] [-o output] [-w] [-W[no-]warning] [-W[no-]error[=warning]] [input]\n", argv0);
	exit(2);
}

int
main(int argc, char *argv[])
{
	bool pponly = false;
	char *output = NULL, *target = NULL;

	argv0 = progname(argv[0], "cproc-qbe");
	ARGBEGIN {
	case 'E':
		pponly = true;
		break;
	case 't':
		target = EARGF(usage());
		break;
	case 'o':
		output = EARGF(usage());
		break;
	case 'W':
		/* the rest of the argument names the warning */
		warnoption(opt_ + 1);
		done_ = 1;
		break;
	case 'w':
		warnnone();
		break;
	default:
		usage();
	} ARGEND

	targinit(target);

	if (output && !freopen(output, "w", stdout))
		fatal("open %s:", output);

	if (argc) {
		while (argc--)
			scanfrom(argv[argc], NULL);
		scanopen();
	} else {
		scanfrom("<stdin>", stdin);
	}

	tokeninit();
	ppinit();
	if (pponly) {
		ppflags |= PPNEWLINE;
		while (tok.kind != TEOF) {
			tokenprint(&tok, stdout);
			next();
		}
	} else {
		scopeinit();
		while (tok.kind != TEOF) {
			if (!decl(&filescope, NULL, NULL)) {
				if (tok.kind == TSEMICOLON)
					error(&tok.loc, "unexpected ';' at top-level");
				typeexpected(&filescope, "expected declaration or function definition");
			}
		}
		/* instances are only checked once the code they are made from is valid */
		if (!nerrors) {
			emitmonoinsts();
			emittentativedefns();
		}
	}
	if (nerrors)
		return 1;

	fflush(stdout);
	if (ferror(stdout))
		fatal("write failed");
	return 0;
}
