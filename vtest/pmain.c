/*
**      +----------+    БИБЛИОТЕКА ВВОДА-ВЫВОДА
**     (c) linlib  !    ДЛЯ АЛФАВИТНО-ЦИФРОВЫХ
**      +----------+    ВИДЕОТЕРМИНАЛОВ
**/

/*
 *      $Header$
 *      $Log$
 */

#include <stdlib.h>
#include <locale.h>
#include <stdio.h>
#include <signal.h>
#include "line.h"       /* ФАЙЛ-ЗАГОЛОВОК LINLIB */

#ifdef RT11
/* $$narg = 1 ;            /* НЕ ВЫДАВАТЬ ПОДСКАЗКУ НА ВВОД АРГУМЕНТОВ */
#endif

/* anought to debug in current directory */
const char *vexdir = "../BLD/usr/lib/vhset:/usr/lib/vhset";

extern void vmain();

int main()
/*--------*/
/*  MAIN  */
/*--------*/
{
	int ch;
	if (!setlocale(LC_CTYPE, "")) {
		fprintf(stderr, "Can't set the specified locale! "
			"Check LANG, LC_CTYPE, LC_ALL.\n");
		return 1;
	} else {
		linctl.mb_cur_max = MB_CUR_MAX;
	}
	printf("VTEST>"); fflush(stdout); fscanf(stdin, "%c", &ch);

    if (! visini())
    	return(1);

    hw_set();

/*	signal( SIGINT, SIG_IGN );
	signal( SIGQUIT, SIG_IGN );*/

    io_set(VT_ON);
	signal( SIGQUIT, SIG_DFL );

    vmain();    /* СМ. ФАЙЛ pvmain.cv */

    er_eop(0);
    io_set(VT_OFF);
    printf("\n");
    exit(0);
}


