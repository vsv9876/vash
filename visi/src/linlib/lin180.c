/*
**      +----------+    БИБЛИОТЕКА ВВОДА-ВЫВОДА
**     (c) linlib  !    ДЛЯ АЛФАВИТНО-ЦИФРОВЫХ
**      +----------+    ВИДЕОТЕРМИНАЛОВ
**/

/*
 *      $Header$
 *
 *      $Log$
 */


#define _XOPEN_SOURCE
#include <wchar.h>

#include <stdlib.h>

#ifndef NO_ALLOCA_H
#include <alloca.h>
#endif

#include <stdio.h>

#include "line.h"


/*#define wcwidth(c)  __builtin_wcwidth ((c))*/


/*
 * visible size of wide char string
 */
int
vsize(wchar_t *s)
{
	wchar_t *sp;
	wchar_t c;
	int v_size;
	int w;

	sp = s;
	v_size = 0;
#if 0
	for (v_size = 0; *sp != 0; sp++) {
		c = *sp;
		w = vsizec(c);/*wcwidth(c);*/
		v_size += w;
	}
#else
	v_size = wcswidth(s, wcslen(s));
#endif
	return v_size;
}

/*
 * visible size of single wide char
 */
int vsizec(wchar_t c)
{
	wchar_t str[2];
	int v_size;

	str[0] = c;
	str[1] = L'\0';
	v_size = wcswidth(str, 1);
	return(v_size);
}

/*
 * visible size of utf-8 string
 */
int u8vsize(char *s)
{
	char *sp;
	wchar_t c;
	int vsize, w;

	sp = s;
	for (vsize = 0;
			*sp != 0;
			sp = u8pxx(sp, NULL)) {
		w = u8snwcs(&c, sp, 1);/*WTF*/
		w = /*wcwidth*/vsizec(c);
		vsize += w;
	}
	return vsize;
}

/*
 * поддержка UTF8
 */

/* копировать n символов UTF-8 в строку wchar_t */
int u8snwcs(dst, s, n)
wchar_t *dst;
const char    *s;
int      n;
{
	int len = 0;
	mbstate_t ps = { 0 };

	if (mbsinit(&ps))
		len = mbsrtowcs(dst, &s, n, &ps);

	return len;
}

/* копировать строку UTF-8 в строку wchar_t */
int u8swcs(dst, src)
wchar_t *dst;
char    *src;
{
	return(u8snwcs(dst, src, STRBUF*4));
}

/* копировать n символов в строку UTF-8 из строки wchar_t */
int wcsnu8s(dst, s, n)
u8char_t *dst;
const wchar_t    *s;
int      n;
{
	int len = 0;
	mbstate_t ps = { 0 };
	if (mbsinit(&ps))
		len = wcsrtombs(dst, (const wchar_t **)&s, n, &ps);
    		/*mbsrtowcs(dst, &s, n, &ps);*/

	return len;
}

/* копировать строку wchar_t в строку UTF-8 */
int wcsu8s(dst, src)
u8char_t *dst;
const wchar_t *src;
{
	return(wcsnu8s(dst, (wchar_t *)src, STRBUF*4));
}

/* вернуть количество символов (не байт) в строке UTF-8 */
int u8slen(str)
char *str;	/* multibyte string */
{
	int len;

    len = u8swcs(NULL, str);

    return len;
}

/* копировать n символов UTF-8, из строки в строку, завершить нулем */
int u8snu8s(dst, s, n)
char *dst;
char *s;
size_t n;
{
	wchar_t *tmp = alloca((n+1)*sizeof(wchar_t));;
	const wchar_t *from = tmp;
	size_t len;

	u8snwcs(tmp, s, n);
	tmp[n] = L'\0';
	len = wcstombs(dst, from, 4*STRBUF);
	if (len < 0) *dst = '\0'; /* all string to be dropped */
	return(len);
}


/* convert string objects couple functions */
int u8owco(dst, s)
wcsobj_t *dst;
u8sobj_t *s;
{
	int size;
	size = u8o_size(s);
	dst->wco_sig = WCO_SIG;
	dst->wco_size = size;
	return (u8snwcs(dst->wcs, s->u8s, size));
}

int wcou8o(dst, so)
u8sobj_t *dst;
wcsobj_t *so;
{
	int size;
	size = wco_size(so);
	dst->u8o_sig = U8O_SIG;
	dst->u8o_sizeh = size / 256;
	dst->u8o_sizel = size % 256;
	/*return (wcsnu8s(&(dst->u8s), &(so->wcs), size));*/
	return (wcsnu8s(dst->u8s, so->wcs, size));
}

/* cannot be implemented as a macro */
int u8o_size(u8o)
const u8sobj_t *u8o;
{
	int ret = 0;

	if (u8o != NULL && u8o->u8o_sig != U8O_SIG)
		return 0; /* -1 */
	ret = (256 * (u8o->u8o_sizeh)) + (u8o->u8o_sizel);
	return (ret);
}

int wco_size(wco)
wcsobj_t *wco;
{
	int ret = 0;

	if (wco != NULL && wco->wco_sig != WCO_SIG)
		return 0; /* -1 */
	ret = wco->wco_size;
	return(ret);
}

/* initialize pre-allocated memory for UTF-8 string object */
/* */
u8sobj_t *u8o_init(ptr, size)
void *ptr;
int size;
{
	u8sobj_t *p;
	u8char_t *u8;
	u8 = (u8char_t *)ptr;
	p = ptr;

/*	p = (u8sobj_t *)malloc(sizeof(u8sobj_t) + size);*/
	/*p->u8o_sig*/   u8[0] = (u8char_t)(U8O_SIG);
	/*p->u8o_sizeh*/ u8[1] = (u8char_t)(size/256);
	/*p->u8o_sizel*/ u8[2] = (u8char_t)(size%256);

	/*p->u8s = u8;*//*not touched*/
	return p;
}

/* p++ -- указатель на следующий UTF-8 символ в строке, вернуть NULL если указывает на '\0' */
u8char_t *u8pxx(p, wc)
u8char_t *p;
wchar_t *wc;
{
	char stmp[8];
	char *s;
	unsigned int cod;

	unsigned int cc;      /* current byte from input string */
	unsigned int cbytes;  /* bytes count in codepoint */
	unsigned int cbits;   /* bits encoded */
	unsigned int cmask;   /* significant bits in current byte */

	cod = *p++;
	if (cod == '\0') {
		p = NULL;
	} else {
		if (cod <= 0b01111111)
			goto on_return;/*return p; *//* ASCII - 1 byte plus*/

		cc = cod;
		if         ((0b11111000 & cc) == 0b11110000) {
			cmask = 0b00000111; cbits = 3; cbytes = 4;
		} else if  ((0b11110000 & cc) == 0b11100000) {
			cmask = 0b00001111; cbits = 4; cbytes = 3;
		} else if  ((0b11100000 & cc) == 0b11000000) {
			cmask = 0b00011111; cbits = 5; cbytes = 2;
		}
		cod = (cc & cmask);/* << cbits;*/
		while (cbytes > 1) {
			cbytes -= 1;
			cc = *p++;
			if ((0b11000000 & cc) != 0b10000000) {
				/* Error: premature end of multibyte sequence */
				return (NULL); /*(0xffffffff);*/
			}
			cod = cod << 6;
			cod |= (cc & 0b00111111);
		}
	}

on_return:
	if (wc != (wchar_t *)NULL) *wc = cod;
	return p;
}
