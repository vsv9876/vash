/*
 * VASH - visual assistant for shell
 * Copyright (c) 1990-2025 Sergey Vovk <vsv>
 *
 * License: GPL and/or MIT,
 * see files COPYING and LICENSE
 */

#include <sys/types.h>
#include <unistd.h>
#include <string.h>
#include <ctype.h>
#include <stdio.h>
#include "line.h"
#include "assist.h"
#include "astat.h"

#define WSMAX 300

char Cfill_s[U8_STRBUF+4] =
{ hdr_u8sobj(U8_STRBUF), 'X', 'X', 'X', '\0' } ; /*declared by macro*/

char *Cfill = &Cfill_s[3];

/*char *Cfill = NULL;*/
char    dummy0[16];
char    dummy1[16];
char    dummy2[16];
char    dummy3[16];
char    dummy4[16];
char    dummy5[16];
char    dummy6[16];
char    dummy7[16];
char    dummy8[16];
char    dummy9[16];

char    Coutf[STRBUF] = ""; /*not used anymore*/
char    Crepf[STRBUF];/* = "";	/*reference file*/
char    Csubs[STRBUF] = "";	/*substitution rule*/

/*NOXSTR*/
static  char dummy[] = "";
/*YESXSTR*/

struct  keycaps {
	kbcod   kc_key;         /* код клавиши */
	char   *kc_cap;         /* Название действия для панели */
	}
	keys0[11] = {
		{ '1', dummy1 },
		{ '2', dummy2 },
		{ '3', dummy3 },
		{ '4', dummy4 },
		{ '5', dummy5 },
		{ '6', dummy6 },
		{ '7', dummy7 },
		{ '8', dummy8 },
		{ '9', dummy9 },
		{ '0', dummy0 },
		{ 0,   (char *)0 },
	};

struct  keycaps *keyonp = keys0;        /* "горячие" клавиши */

/*
 * replacement for locale-dependent routines
 */
static int is_spce(char c)
{
	if (c == ' ' || c == '\t' || c == '\r' || c == '\n')
		return(1);
	return(0);
}
#define isspace is_spce

void keyshow(yes)
int yes;
{
	register struct keycaps *k;
	char    tmpstr[20];
	int i, base, ofs;
    if (yes) {
		/*ofs = 8;*/
		ofs = lframe->maxco/10;
		if (ofs > 8) ofs = 8;  /* no expanded look, last key label followed with clear_to_end_of_line */
		if ((ofs * 10) > lframe->maxco) ofs -= 1;
		base = 0;

		for (i = 0, k = keyonp;
				i <= 9 && k->kc_key;
					base += ofs, i++, k++) {
			if ( i ) {
				/* right down corner is "dangerouse", so all labels shown shifted left */
				at_set(/*TXT*//*LKEY*/HDR);
				w_chr(' ');
			}
			cp_set(-1, base, /*TXT*/LKEY);
			w_chr(k->kc_key);
			sprintf(tmpstr, "%-6.6s", k->kc_cap);
			at_set(HDR);
			w_str(tmpstr);
		}
		/*er_eol(HDR);*//* does not work for monochrome attributes*/
		/*er_eop(HDR);*//*does not also*/
		for (i=base; i < lframe->maxco; i++) {
			w_chr(' ');
		}
    }
}

/*
 * Основные таблицы.
 * Сделаны статическими, потому что проще реализовать (пока).
 */
PATCMD  pc[PCMAX];      /* образец:действие */
KEYTAB  kt2[KT2MAX];    /* действие:табл(pc):ixbeg:ixend */
KEYTAB  kt1[KT1MAX];    /* клавиша:табл(pc):ixbeg:ixend */
static  char    bufss[BUFSMAX];

/*
 * Переменные для сканирования файла настройки
 * и заполнения таблиц.
 */

	/* первый символ в строке файла:*/
int     xchr;
	/* текущие индексы в таблицах: */
int     kt2_ix;
int     kt1_ix;
int     pc_ix;
	/* текущий указатель на буфер со строками: */
char   *bufsp;

/*
 * skip spaces until next expr; stop on end of string
 */
char *skipsp(p)
char *p;
{
	while(*p != '\0' && *p != '\n' && isspace(*p))
		p++;
	return p;
}

/*
 * Добавить строку в буфер,
 * вернуть указатель на конец проч. части строки.
 * Читать не больше n слов, здесь это означает, что
 * пропускать не более n-1 пробелов.
 */
char *
apndstr(s, n)
register char *s;       /* строка, из которой добавлять */
int     n;              /* макс. кол-во слов, разд. пробелами */
{
	register char *p;

	p = bufsp;
	while (*s) {
		if (*s == '\n') break;
		if (isspace(*s) && (--n <= 0)) break;
		*p++ = *s++;
	}
	*p++ = '\0'; bufsp = p;
	return(s);
}

char rcopts[50] = "";
static char pmtbuf[30] = "";
const char *pmtsh;
static void pmtsetup()
{
	if (pmtbuf[0] == '\0') {
		pmtbuf[0] = ' ';
		pmtbuf[1] = '\0';
	}
	if (getuid() == 0) {
		strcat(pmtbuf, "# ");
	} else {
		strcat(pmtbuf, "$ ");
	}
	pmtsh = pmtbuf;
}

/*
 * Установить умолчания.
 */
int
setdef(s)
register char *s;
{
	register int i;
	/*static */ char *p;

	switch(*s) {
	case '0': case '1': case '2': case '3': case '4':
	case '5': case '6': case '7': case '8': case '9':
		/* НАЗВАНИЕ КЛАВИШИ ДЛЯ МЕНЮ */
		i = (int)*s++ - '0'; i--; if (i < 0) i = 9;
		keys0[i].kc_cap = bufsp;
		s = skipsp(s);
		apndstr(s, 1);
		break;
	case ':': case 'p': case 'f': case 'i': case 'o': case '@':
		switch (*s++) {
		case ':': p = rcopts; break;
		case 'p': p = pmtbuf; break;
		case 'f': p = Cfill; break;
		case 'i': p = &Crepf[0]; break;
		case 'o': p = &Coutf[0]; break;
		case '@': p = &Csubs[0]; break;
		}
		s = skipsp(s);

		*p = '\0';
		if (*s) {
			/* trim line, clear last '\n' */
			strcpy(p, s);
			/*p[strlen(s)-1] = '\0';*/
			do {
				if (*p == '\n')
					*p = '\0';
			} while(*p++ != '\0');
		}

		break;
	default:
		return(0);
	}
	return(1);
}

void kt1tune(kt1x)
register int kt1x;
{
	register int i;
	for (i = kt1x - 1; i >= 0; i--, kt1x--) {
		if (kt1[kt1x].kt_ib == kt1[i].kt_ib)
			kt1[i].kt_ie = kt1[kt1x].kt_ie;
	}
}

#define MAXFP 8
/*
 * source vash rc file
 */
int
cmdset(file)
const char *file;
{
    FILE *fp[MAXFP];	/* opened included files */
    int fpix;			/* current opened FILE pointer index*/
    char incfile[256];
    char *fname;

    char ws[WSMAX];     /* рабочая строка для чтения из файла */
    register char *p;
    register char *p1;
    
    int predef;         /* 1 if BSD, 0 if other */
    int noskip = 1;
    int isroot = 0;
    /*extern FILE *afopen();*/
    int wslen;

    isroot = getuid() == 0 ? 1 : 0;
    for (fpix=0; fpix<MAXFP; fpix++)
    	fp[fpix] = NULL;

    fpix = 0;
    fname = file;

    pmtbuf[0] = '\0';

    predef = vflag.predef;

	/* инициализация переменных сканирования */
	pc_ix = 0;
	kt2_ix = kt1_ix = -1;
	bufsp = bufss;
	xchr = '\0';

    while(fpix >= 0) {
open_include:
		if (fp[fpix] == NULL) {
			if((fp[fpix]=dafopen(fname, vexdir, "r")) == NULL) {
				sprintf(ws, "can't read '%s' in vexdir='%s'", fname, vexdir);
				w_msg(ERR, ws);
				return(0);
			}
#ifdef RCDUMP
			if (predump) {
				printf("# >>> '%s' [%d]\n", fname, fpix);
			}
#endif
		}
skip:
		while (fgets(ws, WSMAX, fp[fpix]) != NULL) {
			p = ws;

			if(*p == '|') {
				/* preprocessing a block of strings */
				p1 = skipsp(p + 1);
				if (*p1 == '+') {
					noskip = (predef == 1 ? 1 : 0);
				} else
				if (*p1 == '|') {
					noskip = (predef == 0 ? 1 : 0);
				} else
				if (*p1 == '-') {
					noskip = 1;
					p1++;
				}
				/* preprocessing single line of config */
				if (*p1 == '#') {
					if ( ! isroot)
						continue;
				}
				if (*p1 == '$') {
					if (isroot)
						continue;
				}
				/*if (*p1 == '#' || *p1 == '$')*/
				p1++; /*+*/
				p = skipsp(p1);
				if(*p == '|') p++; /* keep leading spaces if required */
			}
			if (noskip == 0) {
				continue;
			}
#ifdef RCDUMP
			if (predump && *p != '\0') {
#if RCDUMP == 1
				printf("%s", p);
#else
				printf("%s|%s", fname, p);
#endif
			}
#endif
			/* 1st symbol determins processing of rest of the string */
			switch (*p) {
			case '#':
			case '\n':
				/* skip any comments and dummy strings */
				continue;
			case '@':
				p = skipsp(p+1);
				/* trim trailing EOL char or space for file name */
				wslen = strlen(p);
				while (wslen > 0) {
					wslen--;
					if (p[wslen] == '\n' || isspace(p[wslen])) {
						p[wslen] = '\0';
					}
				}
				strcpy(incfile, p);

				fname = &incfile[0]; /* new file included */
				fpix++;
				goto open_include;
				continue;
			case '-':
				/* strings like '-i', '-o',... */
				p++;
				setdef(p);
				continue;
			case ' ':
			case '\t':
				/* строки таблиц (с отступом) */
				while (isspace(*p)) p++;
				pc[ pc_ix].pc_pat = bufsp;
				switch (xchr) {
				case ':':       /* kt1 */
					p = apndstr(p, 2);
					kt1[ kt1_ix].kt_ie  = pc_ix;
					break;
				case '+':       /* kt2 */
					p = apndstr(p, 3);
					kt2[ kt2_ix].kt_ie  = pc_ix;
					break;
				default:
					/* отбросить такую строку */
					continue;
				}
				while (isspace(*p)) p++;
				pc[ pc_ix].pc_cmd = bufsp;
				p = apndstr(p, 999);
				pc_ix++;
				continue;
			case '+':       /* начало таблицы действия */
				xchr = *p++; kt2_ix++;
				kt2[ kt2_ix].kt_tab = pc;
				kt2[ kt2_ix].kt_ib  = pc_ix;
				kt2[ kt2_ix].kt_ie  = pc_ix;
				kt2[ kt2_ix].kt_key = bufsp;
				p = apndstr(p, 999);    /* всю строку до конца */
				continue;
			case ':':       /* начало таблицы клавиши */
				xchr = *p++; kt1_ix++;
				kt1[ kt1_ix].kt_tab = pc;
				kt1[ kt1_ix].kt_ib  = pc_ix;
				kt1[ kt1_ix].kt_ie  = pc_ix;
				kt1[ kt1_ix].kt_key = bufsp;
				p = apndstr(p, 999);    /* всю строку до конца */
				continue;
			}
			/* TODO здесь мог быть анализ ошибок... */
		}
#ifdef RCDUMP
		if (predump) {
			if (fname)
				printf("# <<< '%s' [%d]\n", fname, fpix);
			else
				printf("# <<< EOF [%d]\n", fpix);
		}
#endif
		fclose(fp[fpix]); fp[fpix] = NULL; fname = NULL;
		fpix--;
    }
	kt2_ix++; kt1_ix++; /* ЗАКРЫТЬ ТАБЛИЦЫ: */
	kt2[ kt2_ix].kt_key = (char *)0;
	kt1[ kt1_ix].kt_key = (char *)0;
	/* Настроить индексы для таблицы клавиш, после чего
	 * правильно отрабатываются синонимы */
	kt1tune(kt1_ix);

	parsopt(rcopts);

	pmtsetup();

    return(1);
}
