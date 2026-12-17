/*
**      +----------+    БИБЛИОТЕКА ВВОДА-ВЫВОДА
**     (c) linlib  !    ДЛЯ АЛФАВИТНО-ЦИФРОВЫХ
**      +----------+    ВИДЕОТЕРМИНАЛОВ
**/

/*
 *      $Header: lin145.c,v 1.1 90/12/27 16:28:43 vsv Rel $
 *      $Log:	lin145.c,v $
 * Revision 1.1  90/12/27  16:28:43  vsv
 * ВЕРСИЯ LINLIB_3
 * 
 */

#include <sys/types.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <locale.h>
#include "line.h"

#ifdef VTTOUT
static  char    devtty[] = "/dev/tty";
#endif

/*FILE *vttout;*/

#ifdef DEMOS2
int     vtti;
#endif

int
visini() {
	int ok = 1;

	if (!setlocale(LC_CTYPE, "")) {
			fprintf(stderr, "Can't set the specified locale! "
					"Check LANG, LC_CTYPE, LC_ALL.\n");
			ok = 0;
	}
	if (ok)
		setlocale(LC_COLLATE, "");
#ifdef VTTOUT
	if (ok && (vttout = fopen(devtty, "w")) == NULL) {
		fprintf(stderr, "%s: no write access\n", devtty);
		ok = 1;
	}
#else
/*	vttout = stdout;*/

#if 0
	if((vttout = fdopen(dup(2), "w")) == NULL) {
		fprintf(stderr, "%s: no write access\n", "fd[1]");
		exit(1);
	}
#endif
#endif

    int     vtti = STDIN_FILENO;

    if (linctl.argv0 == NULL)
    	linctl.argv0 = "linlib";
#if VASH_JC
	if (linctl.sid == 0)
		linctl.sid = getsid( 0 /*getpid()*/);

	if (linctl.pgrp == 0)
		linctl.pgrp = tcgetpgrp(vtti);
#endif
	linctl.edshow =
			linctl.edinff =
					linctl.edinsm =
							linctl.allcod = 1;

	linctl.mb_cur_max = MB_CUR_MAX;

	return(ok);
}

