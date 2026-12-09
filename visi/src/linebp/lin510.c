/*
**      +----------+    БИБЛИОТЕКА ВВОДА-ВЫВОДА
**     (c) linlib  !    ДЛЯ АЛФАВИТНО-ЦИФРОВЫХ
**      +----------+    ВИДЕОТЕРМИНАЛОВ
**/

/*
 *      $Header: lin510.c,v 1.1 90/12/27 16:25:31 vsv Rel $
 *
 *      $Log:	lin510.c,v $
 * Revision 1.1  90/12/27  16:25:31  vsv
 * ВЕРСИЯ V3_3
 * 
 * Revision 3.5  90/01/10  16:06:39  vsv
 * ВЕРСИЯ V3_3
 * 
 * Revision 3.4  89/08/29  14:50:05  vsv
 * ВЕРСИЯ LINLIB_3
 * 
 * Revision 3.3  88/12/28  12:04:35  vsv
 * ОЧЕНЬ ПЕРЕДЕЛАННАЯ ВЕРСИЯ.
 * РАБОТАЕТ, КАК БЫЛО ЗАДУМАНО.
 * 
 * Revision 3.2  88/12/25  13:48:30  vsv
 * НЕМНОГО ВЫЛЕЧЕНА БОЛЕЗНЬ ОТНОСИТЕЛЬНО
 * malloc() & free() ИЖЕ С НИМИ fopen() & fclose(),
 * НО МОЖНО СДЕЛАТЬ И ЛУЧШЕ, НАДО СДЕЛАТЬ НОВУЮ ВЕРСИЮ
 * lbp & b_page().
 * 
 * Revision 3.1  88/06/27  15:30:39  vsv
 * РЕВИЗИЯ АРХИВА RCS
 * 
 * Revision 3.0  87/12/21  12:22:20  vsv
 * ПРЕДВАРИТЕЛЬНЫЙ ВЫПУСК.
 * 
 */

/*
 * РАБОТА С ВНЕШНИМИ ОПИСАНИЯМИ СТРАНИЦ
 */

#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "line.h"
#include "linebp.h"

LINE_H  lhd = {0};    /* МЕСТО ДЛЯ СЧИТЫВАНИЯ ЗАГОЛОВКА */

/*static  char **atabp = NULL;   /* ТАБЛИЦА АДРЕСОВ ДЛЯ НАСТРОЙКИ line[] */
static  void   **lhname = NULL;
static  LINE    *bpage = NULL;     /* УКАЗАТЕЛЬ НА СТРАНИЦУ, РЕЗ-ТАТ РАБОТЫ */
static  char     exname[LH_NAMELEN/*8*/]        /* ИМЯ ИЗ ВНЕШНЕГО ОПИСАНИЯ */
						= { 0 };
static  int maxid = 0;     /* МАКС. НОМЕР ИМЕНИ ДЛЯ ПОДСТАНОВКИ */

static int errflg = 0;     /* ФЛАГ ОШИБКИ НАСТРОЙКИ АДРЕСА */

static void err_l(LINE *);

static void err_l(line)
LINE *line;
{
	if( errflg ) {
		line->flag = 0;
		line->attr = LHDR;
		line->cvts = 0;
		line->cvtf = 0;
		line->test = 0;
		line->varl = "#!#";
	}
}

void
d_page(pg)
/*---------------------*/
/* УНИЧТОЖИТЬ СТРАНИЦУ */
/*---------------------*/
LINE *pg;
{
	free( pg );
}

static void *adj_ptr(char *);
static void *adj_ptr( s )
/*---------------------*/
/* НАСТРОИТЬ УКАЗАТЕЛЬ */
/*---------------------*/
char  *s;
{
	size_t u;
	void   *rets;

	u = (size_t)s;

	if(u == 0)
		return( NULL );
	if(u<maxid) {
		if( lhname[u] == (/*char*/ptrdiff_t *)(~0) ) {
			errflg = 1;
		} else {
			/* АДРЕС ПОДСТАВЛЯЕТСЯ ИЗ ТАБЛИЦЫ */
			rets = lhname[u];
		}
	} else {
		/* АДРЕС СТРОКИ ИЗ ВНЕШНЕГО ОПИСАНИЯ */
		u -= IN_HEAP_OFSET/*2048*/;             /* УБРАТЬ КОМПЕНСАЦИЮ */
		u += (lhd.lh_lines);   /* СМЕЩ. ОТ line */
		u += (size_t/*void **/)(bpage); /* БАЗА */ /*may be integer constant, example 1 */
		rets = (void *)u;
	}
	return( rets );
}

/*---------------------------------------*/
/* НАСТРОЙКА УКАЗАТЕЛЕЙ В ПРЕДЕЛАХ ЛИНИИ */
/*---------------------------------------*/
static void
adj_lin(line)
LINE *line;
{
	/*char    *adj_ptr();*/

	line->cvts =             adj_ptr( (char *)line->cvts );
	line->varl =             adj_ptr( (char *)line->varl );
#if 0
	line->cvtf = (void *)    adj_ptr( (char (*)())line->cvtf );
	line->test = (void *)    adj_ptr( (char (*)())line->test );
#else
	line->cvtf =     adj_ptr( (char *)line->cvtf );
	line->test =     adj_ptr( (char *)line->test );
#endif
}


LINE *
b_page(libnam, fnam, ports)
/*-----------------------------------------*/
/* ПОСТРОИТЬ СТРАНИЦУ ПО ВНЕШНЕМУ ОПИСАНИЮ */
/*-----------------------------------------*/
const char  *libnam;          /* ИМЯ БИБЛИОТЕКИ С ОПИСАНИЯМИ */
char  *fnam;            /* ИМЯ ФОРМЫ (ОПИСАНИЯ) */
const IN_PORTS *ports;        /* ТАБЛИЦА ИМЕН УКАЗАТЕЛЕЙ */
{
	register LINE *line;
	int      j;
	int i;
	register char *s;
	int      c;
	int count;
	FILE   *fp;
	IN_PORTS *in_pp;
#ifdef RETRO
	char    b_pgnm[200];
		/* ИМЯ ЗАГРУЗОЧНОГО ФАЙЛА ОПИСАНИЯ СТРАНИЦЫ */
	/* НАЙТИ ФОРМУ В БИБЛИОТЕКЕ */
	if( libnam == NULL )
		strcpy(b_pgnm, "");
	else
/*
		strcpy(b_pgnm, libnam);
	strcat(b_pgnm, fnam);
*/
		sprintf(b_pgnm, "%s/%s", libnam, fnam);

	/* ОТКРЫТЬ ФАЙЛ ОПИСАНИЯ НА ЧТЕНИЕ */
	if((fp=fopen(b_pgnm, "rb")) == NULL) {
		return(NULL);
	}
#endif
	/* 1st open of 'fdata' */
	if ((fp = dafopen(fnam, libnam, "rb")) == NULL) {
		return (NULL);
	} else {
		/* read header only */
		s = (char*) &lhd;
		for (i = 0; i < sizeof(LINE_H); i++) {
			if ((c = fgetc(fp)) == EOF)
				break;
			else
				*s++ = c;
		}
		fclose(fp); /* БУФЕР ОСВОБОЖДАЕТСЯ */
	}
	/*  ТЕПЕРЬ ВСЕ ПО ПОРЯДКУ */
	/*2nd open of file - read all parts in order*/

	/* ЗАПРОСИТЬ ПАМЯТЬ ДЛЯ line[] И heaps */
	count = lhd.lh_lines + lhd.lh_heaps;
	bpage = (LINE *)malloc(count);
	if ( bpage == NULL ) {
		fclose(fp);
		return(NULL);
	}

	/* СНОВА ОТКРЫТЬ ФАЙЛ ОПИСАНИЯ НА ЧТЕНИЕ */
	if((fp = dafopen(fnam, libnam, "rb")) == NULL) {
		free(bpage);
		return(NULL);
	}
	/* ПРОПУСТИТЬ ЗАГОЛОВОК */
	for(i = 0; i < sizeof(LINE_H); i++) {
		if ((c = fgetc(fp)) == EOF)  break;
	}

	/* ПРОЧИТАТЬ line И heaps */
	s = (void *)bpage;
	for(i = 0; i < count; i++) {
		if ((c = fgetc(fp)) == EOF)  break;
		else                      *s++ = c;
	}

	/* ЗАПРОСИТЬ ПАМЯТЬ НА ТАБЛИЦУ АДРЕСОВ */
/*--TODO	atabp = (linptr_t *)malloc( lhd.lh_names); */
	lhname = (void **)malloc( lhd.lh_names);
	if ( lhname == NULL ) {
		fclose(fp);
		free(bpage);
		return(NULL);
	}

	/* ПОСТРОИТЬ ТАБЛИЦУ АДРЕСОВ */
		/* МАГИЧЕСКОЕ 8 - ДЛИНА ИМЕНИ С НУЛЯМИ ВО ВНЕШ. ОПИСАНИИ */
	maxid = (ptrdiff_t)((lhd.lh_names)/LH_NAMELEN/*8*/);
	for(i=0; i < maxid; i++) {

		/* ЧИТАТЬ ОЧЕРЕДНОЕ ИМЯ */
		s = exname;
		for(j = 0; j < LH_NAMELEN/*8*/; j++) {
			if ((c = fgetc(fp)) == EOF)  break;
			else                      *s++ = c;
		}
		/* НАЙТИ ДЛЯ НЕГО АДРЕС ПО ШЛЮЗ-ТАБЛИЦЕ */
		lhname[i] = (char *)(~0);
		for(in_pp = ports; in_pp->in_name; in_pp++) {
			if(strncmp(in_pp->in_name, exname, LH_NAMELEN) == 0) {
				lhname[i] = in_pp->in_addr;
				break;
			}
		}
	}
	/* НАСТРОИТЬ УКАЗАТЕЛИ В ПРЕДЕЛАХ lineb[] */

	for(line=bpage; line->size; line++) {
		errflg = 0;
		adj_lin(line);
		err_l(line);
	}

	/* ВЕРНУТЬ СИСТЕМЕ ПАМЯТЬ ОТ ТАБЛИЦЫ АДРЕСОВ */
	free( lhname );

	/* --- ЗАКРЫТЬ ФАЙЛ --- */
	fclose(fp);

	/* --- ВЕРНУТЬ УКАЗАТЕЛЬ НА СТРАНИЦУ --- */
	return(bpage);
}
