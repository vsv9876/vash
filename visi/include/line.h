/*
 * VISI(LINLIB)
 * Copyright (c) 1986-1990 Sergey Vovk and the team of RIAR, Dimitrovgrad, USSR
 * Copyright (c) 2017-2025 Sergey Vovk
 *
 * VISI -- a visual interactive simple interface for non-GUI terminals
 * LINLIB -- library for video terminals
 *
 * This is free software, 
 * please keep applied LICENSE file and copyright notice above
 *
 */

#include <unistd.h>
/*#include <sys/types.h>*/
#ifndef line_h_def
#define line_h_def

#include <stdlib.h>
#include <stdio.h>
#include <wchar.h>

#define VISI_SIG_POSIX 0	/* =1 use sigaction() for signals; =0 use signal() */

#if _POSIX_C_SOURCE >= 200112L
/* need for nanosleep() used in place of sleep();
 * not used in productive version of visi/library */

#define VISI_DEBUG 0	/* =1 enable trace messages for VISI internals, see ./vv */

#endif

/*
 * these constants are controlled by Makefile variable CFLAGS_VISI
 */
/* #define USE_TERMIO    // must be enabled on SYSTEM V */
/* #define USE_SGTTYH    // must be enabled on DEMOS 2.x */
/* #define USE_TERMIOS_386BSD  // 386bsd, old versions BSDI,FreeBSD */
/* #define USE_TERMIOS   // POSIX */

/*
 * types for pointer calculations
 */
/*(sizeof(char *) != sizeof(int))*/
#define LINEPTR_H /*disable lineptr stuff TODO rm it*/
#if !defined LINEPTR_H
#define LINEPTR_H

#if defined __LP64__
typedef long int linptr_t;

#elif defined __LP32__
typedef int linptr_t;

#else
typedef unsigned linptr_t;

#endif

#endif /*LINEPTR_H*/

#ifndef NOUSE_STRCHAR
#include <string.h>
#define index strchr
#define rindex strrchr
#endif

#if 0
#define NOUSE_STRCP
#ifndef NOUSE_STRCP
extern char *strcp(char *, char *);
extern char *strncp(char *, char *, size_t);
#define strcpy strcp
#define strncpy strncp
#endif
#endif

/* ancient but required by miscellaneous constants TODO cleanup */
#define DEMOS2
/*#define RT11 /* no support for anymore */

/*---------------------------------------*/
/*---- the end of tunable parameters ----*/
/*---------------------------------------*/

/* linlib SCREEN output stream and KEYBOARD input desciptor */
#if defined(FILE)
#if 0
/* extern  FILE *vttout; very bad idea, macro used as workaround... */
#define vttout stderr
/*#define vttout stdout*/
extern  int   vtti;      /* дескриптор файла для ввода */
#endif
#else           /* temporary for first debug SYSTEM V */
/* remix, so try again /dev/tty opened with vttout stream */
/*extern  FILE *vttout;*/
#define vttout stdout
extern  int   vtti;
#endif

/* typedef unsigned int kbcod; /* код клавиши, например '^M', 'P1', 'k1' */
typedef int   kbcod;  /* keyboard code, after parsing from esc-sequence */

#define KBCOD_SIZEOF 4 /*sizeof(kbcod) does not work, define manually*/

#if KBCOD_SIZEOF == 4
#define KBCOD_UTF8 /* mandatory for modern 32-bit and 64-bit systems */
#endif
#if KBCOD_SIZEOF == 2
#define KBCOD_INT16	/*for ancient 16-bit platform, eg PDP11*/
#endif

#ifdef KBCOD_INT16
/* манипуляции с кодом клавиши (переменная типа kbcod) (sizeof(int)>=16)*/
/* проверено для pdp11, i8086, i80286, m68000 */

#define cod0(c) ((c) & 0xff)            /* выделить первый символ */
#define cod1(c) (((c)>>8) & 0xff)       /* --"---   второй --"--- */
#define tocod0(c) ((c) & 0xff)          /* сформировать первый --"--- */
#define tocod1(c) (((c)<<8) & 0xff00)   /* ---"---- второй --"--- */

/* сформировать код клавиши (kbcod из двух типа char) */
#define KBCOD(c0, c1)   tocod0(c0)|tocod1(c1)
#define KBUSR( c )      (tocod0( 'U' )|tocod1(c))
#define KBCTL( c )      (tocod0( '^' )|tocod1(c))
#define ISCTL( c )      (cod1(c) != 0 ? 1 : 0)
#endif /*KBCOD_INT16*/

#ifdef KBCOD_UTF8
/* Unicode support on 32/64 bit architectures (sizeof(int)>=32)
 * kbcod contains mixed value:
 * mask for control logical code does not cover byte 0 (is printable ASCII);
 * control logical code is outside of Unicode/utf8 space in upper byte 3,
 * so Unicode character is not masked/confused by control code mask.
 */

/*
 * kbcod control prefix, outside the Unicode space (upper then 0x10ffffff)
 */
#define KBPRE 0x1f000000
/* extract 1st than 2nd char symbol from a kbcod */
#define cod0(c)       ((c)  & 0xff)
#define cod1(c)   (((c)>>8) & 0xff)
/* prepare 1st than 2nd symbol of a kbcod  */
#define tocod0(c)  (c       & 0xff)
#define tocod1(c) ((c << 8) & 0xff00)

/* compose a keyboard code from 2 chars */
#define KBCOD( c1 , c2 )     ((tocod0 (c1) | tocod1 (c2)) | KBPRE)
#define KBUSR( c )      KBCOD('U',c)
#define KBCTL( c )      KBCOD('^',c)

/*#define  KB_EMPTY  KBCTL( 0 )/*((kbcod)0)*/
#define KB_EMPTY		(kbcod)0

/* check if kbcod is linlib control code */
#define ISCTL( c )      (((c) & KBPRE) == KBPRE)
#define ISKBPRE( c )    (((c) & KBPRE) == KBPRE)

#endif /*KBCOD_INT32*/

/*
 * parsed single-key commands
 */
/* arrow: up, down, left, right */
#define KB_AU     KBCOD('A','U')
#define KB_AD     KBCOD('A','D')
#define KB_AL     KBCOD('A','L')
#define KB_AR     KBCOD('A','R')
/* exit, help, keypad on/off, print, newline/Enter */
#define KB_EX     KBCOD('E','X')
#define KB_CA     KBCOD('C','A')
#define KB_HE     KBCOD('H','E')
#define KB_KP     KBCOD('K','P')
#define KB_PR     KBCOD('P','R')
#define KB_NL     KBCOD('N','L')
/* delete(backspace), refresh, tab */
#define KB_DE     KBCOD('D','E')
#define KB_RE     KBCOD('R','E')
#define KB_TA     KBCOD('T','A')
/* linlib 4 since 2017-05 */
/* insert, delete(forward), home, end, PageUp, PageDown */
#define KB_KI     KBCOD('K','I')
#define KB_KD     KBCOD('K','D')
#define KB_KH     KBCOD('K','H')
#define KB_KE     KBCOD('K','E')
#define KB_PU     KBCOD('P','U')
#define KB_PD     KBCOD('P','D')
/*below macro are not defined via kbf[] */
#define KB_SP     KBCOD('S','P') /* never detected, used in help pages */
/* linlib 4 since 2026-12*/
#define KB__E     KBCOD('_','E') /* single ESC detected*/
#define KB_ESC  KB__E
#define KB__W     KBCOD('_','W') /* SIGWINCH detected, need refresh */
#define KB_WINCH KB__W

 extern void  winsize(void); /*get NEW size of terminal window, internal default*/
extern  void (*winch_size)();

#ifndef FALSE
#define TRUE    1
#define FALSE   0
#endif

/*
#if !defined(bool)
typedef short int bool;
#endif
*/

	/*
	 * unified line (field) description
	 */
typedef struct line_ LINE;
struct line_ {
	short/*bool*/    size;           /* size occupied on screen, incl. prompter */
	short/*bool*/    line;           /* line number (row) on a screen */
	short/*bool*/    colu;           /* column number on screen (prompter position) */
	short/*bool*/    flag;           /* suspension flags */
	int     attr;                    /* attributes word */
	void   *cvts;    /* string of format conversion (sprintf) */
	int   (*cvtf)                    /* function of format conversion () */
			(LINE *, kbcod, char *, char*);
	int   (*test)                    /* input check function */
			(LINE *, kbcod);
	void   *varl;    /* address of a variable linked with a line */
};

	/*
	 * attributes of word bits
	 */
/*---- basic logical types of video attributes */
#define LTYPE 0xf	/* logical type mask, for ex. (line->attr == (LTYPE & ATT)) */
#define CMD 0x0     /* command line mode outside visi program*/
#define TXT 01      /* comment text */
#define HDR 02      /* header */
#define VAR 03      /* variable */
#define ALT 04      /* alterator */
#define MSE 05      /* menu selector */
#define ERR 06      /* an error message */
/*#define ATT 07      /* an "attention", marked line for further motion */
#define SEL 07      /* selected (marked) line for further motion */

#define VIDEO  07  /* space 0177 was reserved for future use since epoch */

/*---- common generic masks -- общие битовые маски атрибутов ----*/
#define PMT  0100000    /* line with prompter in 1st position */
#define PAD   040000    /* the text is padded with spaces on the right */
#define MID   020000    /* the text is centered and filled with spaces */
#define INP   010000    /* the line accessible for input (unprotected) */
#define NED    04000    /* do not edit the string of line */
#define EDT    02000    /* input check function connected during editing */
#define FLO    06000    /* format conversion and editor are blocked */
#define VEXT   01000    /* on output use a video attribute for input */
#define LFASTR  0400    /* only the 1st symbol of a line is changed on input */

#define VIDEOM (VIDEO|INP|VEXT)       /* visual attributes mask */

/*---- mostly used logical (composite) attributes: */
#define LTXT TXT
#define LHDR (HDR|MID|PAD)
#define LVAR (VAR|PAD)
#define LALT (ALT|MID|PAD|NED)
#define LMSE (MSE|FLO)
#define LKEY (VEXT|LHDR)

	/*
	 * jump suspension flags
	 */
#define SUSNL   0001    /* next line */
#define SUSU    0002    /* on KB_AU, up    */
#define SUSD    0004    /* on KB_AD, down  */
#define SUSL    0010    /* on KB_AL, left  */
#define SUSR    0020    /* on KB_AR, right */
	/* base of table signature */
#define SUST    0040    /* table cell to be cloned - search by SUSU or SUSL */
	/* oversize string object signature (no room in line->flag) */
#define U8SOBJ  0100    /* line->varl points to u8sobj_t */
#define WCSOBJ  0200    /* line->varl points to wcsobj_t */


/*
 * io_set flags
 */
#define IO_VIDEO  0000001       /* no echo, output in terminal codes */
#define IO_TTYPE  0000002       /* usual cooked tty mode (shell) */
#define IO_WAIT   0000004       /* next_j() waiting keyboard input */
#define IO_NOWAIT 0000010       /* next_j() cycling not waiting keyboard input */
/*#define IO_TTYSANE 000040		/* do not save old tty state which probably broken */
#define IO_SAVE   0000100		/* save cooked tty mode stage */

#define VT_ON    IO_VIDEO		/* aliases for readability */
#define VT_OFF   IO_TTYPE

extern void next_j(void);		/* undocumented entry to asinc jobs */
/*
 * hardware and logical data for cursor addressing
 */
#ifdef MAXLI_OBSOLETED
extern  int    maxli;   /* размер экрана по горизонтали */
extern  int    maxco;   /* размер по вертикали */
#endif
/*
 * cursor position frame, in logical coordinates of screen:
 * for whole screen = { 0, maxli, 0, maxco };
 * ofsli,ofsco values may be negative - means distance from (frame) border
 */
typedef struct {
	int baseli; /* offset to 1st line */
	int maxli; /* last line */
	int baseco; /* offset to 1st column */
	int maxco; /* last column */
} LFRAME;

extern LFRAME hwframe; /* hardware frame, initialized in hw_ini() */
extern LFRAME lfmain;  /* logincal frame, tuned by winsize()*/
extern LFRAME *lfptr; /* logical current frame, by default is &hwframe */

/*
 * string object limited itself
 * can be represented as wchar_t[],
 * where [0] and [1] elements initialised before usage
 *
  union wco {
	wchar_t s[];
	struct o {
		wchar_t wco_sig;
		wchar_t wco_size;
		wchar_t wcs[];
	};
  };
*/
/*
 */

#define WCO_SIG ((wchar_t)-1)
/*#define WCO_SIG ((wchar_t)0xffffffff)*/
/*#define WCO_SIG ((wchar_t)0x8)*/
typedef struct {
	wchar_t wco_sig;    /* allways (wchar_t)-1 */
	wchar_t wco_size;   /* size of string container */
	wchar_t wcs[];      /* string container */
} wcsobj_t;
#define const_wcsobj(z,s) { WCO_SIG,z,s }

typedef char u8char_t; /*TODO rm a stuff with u8char_t usage*/

/* DLE Data Link Escape - any which not used in 1st position of text */
/*#define U8O_SIG (0x10)*/
#define U8O_SIG (0x1)
/*#define U8O_SIG 0xFF*/ /*not legal for UTF-8*/


typedef struct {
	u8char_t u8o_sig;	/* allways (u8char_t)0xFF */
	u8char_t u8o_sizeh;	/* size of string container */
	u8char_t u8o_sizel;	/* size of string container */
	u8char_t u8s[];		/* string container */
} u8sobj_t;

#define const_u8sobj(z,s) { U8O_SIG, z/256, z%256, s }
#define const_u8sobj_n(z,s) { U8O_SIG, z/256, z%256, s[z] }
#define hdr_u8sobj(z) U8O_SIG, z/256, z%256

 u8sobj_t *u8o_init(void *, int);

/*extern int cvt_u8o();*/

 int wco_size(wcsobj_t *); /*extern int wcsobj();*/
 int u8o_size(const u8sobj_t *); /*extern int u8sobj();*/
/* convert string objects couple functions */
 int u8owco(wcsobj_t *, u8sobj_t *);
 int wcou8o(u8sobj_t *, wcsobj_t *);

 int wcsu8s(u8char_t *, const wchar_t *); /*TODO WTF opposite parameters!!!*/
 int wcsnu8s(u8char_t *, const wchar_t *, int); /*TODO check above */

 int vsize(wchar_t *);
 int vsizec(wchar_t);

/*
#define wcswidth(s) vsize((s))
#define wcwidth(c)  vsizec((c))
*/

 int u8vsize(char *);
/* unicode utf-8 limited support */
/* extern  int mb_cur_max; /* moved to linctl */
extern  int u8nopass;
  int u8slen(char *);
  int u8swcs(wchar_t *, char *);
  int u8snwcs(wchar_t *, const char *, int);
  int u8snu8s(char *, char *, size_t);
 u8char_t *u8pxx(u8char_t *, wchar_t *);

  void w_wchr(wchar_t c);
  void w_wcstrn(wchar_t *s, int n);
  void w_wcstrv(wchar_t *s, int n);
  void w_wcstr(wchar_t *s);

/*
 * current state of screen, point on screen before output of printable char(s)
 */
typedef struct {
	short/*bool*/    sc_li;  /* line */
	short/*bool*/    sc_co;  /* column */
	int              sc_at;  /* attributes */
/*	char            *sc_ac;  /* w_sgr() arg - ANSI color */
} SCRN;

extern int		sgrmode; /* runtime attributes setup mode */

	/*
	 * library functions
	 */
/* lin1xx - terminal and operating system support */
  int     io_set(int);
  int     io_get(int);

 void     vsig_on(void);
 void     vsig_off(void);
 void     vsignal(int); /*dispatch for both above, may be redeclared*/
  int     sigwch_set();  /* sigwinch_setup */

 int	  ttyinp(void); /*lowest (system) routine for keyboard read */
 int      escseq(int);

 void     w_chr(char);
 void     w_raw(const char *);
 void     w_str(const char *);
 void     w_strn(const char *, int);
  int     w_putc(int);
 void     k_pad(int);     /* refer to lin215.c */

/* lin2xx - phisical level of terminal control */
  void    at_set(int p);
  int     at_get(void);
  kbcod   r_cod(kbcod cod); /* return a parsed LINLIB logical key*/
  void    unr_c(kbcod cod); /* unread back for next r_cod() */
extern  kbcod   last_cod;
  kbcod   r_key(void);		/*get phisical key code called by r_cod() */
  void    hw_set(void);
  int     do_kbl(void);
   int    visini(void);
  void    jkb_re(void);

/* lin3xx - logical level of terminal control */

  kbcod   k_pars(int);

  void    w_bell();

  void    cp_fet(void);
  void    cp_sav(void);
  void    cp_set(int, int, int), cp_abset(int, int, int), cp_cret();
  void    cp_zero(void);
  void    er_eol(int);
  void    er_eop(int);
  void    er_pag(void);
  void    er_scr(int, int, int);

  kbcod   r_line(LINE *, int *);
  kbcod   r_page(LINE *, LINE**, int *);
  void    w_line(LINE */*, int **/);
  void    w_page(LINE */*, kbcod*/);
  kbcod   e_str(wcsobj_t *, int vsize, kbcod (*)(), int *);
  kbcod   re_str(wcsobj_t *, int vsize, kbcod (*)(), int *);
/*extern  int     allcod, edinff; /* moved to linctl */

/* lin4xx - user level functions */
  int     cvt_a(LINE *, kbcod, char *, char *);
  int     cvt_s(LINE *, kbcod, char *, char*);
  int     cvt_sp(LINE *, kbcod, char *, char*);
  int     cvt_lh(LINE *, kbcod, char *, const char *);
  void    get_lh(const char *, const char *);
  void    w_lh_lbl(const char *);
  void    w_lh_msg(const char *);
  int     cvt_hl(LINE *, int, char *, char *);
  int     tst_m(LINE *, kbcod);

/* lin5xx - external pages support functions */
extern  const char   *vexdir; /* visi/linlib extra files directory */

/*extern  char   *argv0; /*TODO remove this declaration*/

   void    w_lbl(int, const char *);
   void    w_msg(int, const char *);
   void    w_emsg(const char *);
   void    w_help(void *);

 void     u_page(LINE *, LINE*), d_page(LINE *);
 FILE    *dafopen(char *, const char*, const char*);

#define er_page er_pag
#define r_str   e_str

	/*
	 * limit screen by linlib+termcap limits
	 */
#define MAXLICO 512		/* 255 max ? */
#define STRBUF (MAXLICO + 2) /*82 // wcschar_t размер строки ввода */
#define U8_STRBUF (4*STRBUF)       /* UTF-8 размер строки */
#define STR_OVRSZ 2048	/* applicable for wcsobj_t */

/* internal function, called from hw_set only */
  int	gtty_sz();
/*extern int tty_li, tty_co;*/
	/*
	 * DEBUG messages constants
	 *
	 * watch/clock and e_str indicator shares common place
	 * on the screen
	 */
#define WSHOW_LI (lfptr->maxli - 2)
#define WSHOW_CO (lfptr->maxco - 9)
#define WSHOW_AT TXT|VEXT
#define WSHOW_EDIT (WSHOW_CO    - 8)

/*#define    DEBUG_R_LINE 1*/
extern char      *vhfile; /* optional vh/hw_set() settings */

typedef struct {
	char *argv0; /* for diagnostic messages */
	pid_t sid;
	pid_t pgrp;
    int edshow; /*editor mode show on display*/
    int edinff; /*editor state show mode*/
    int edinsm; /*editor mode: insert or overwrite*/
    int allcod; /*pass codes outside of ASCII encoding*/
    int mb_cur_max; /* used as multibyte encoding indicator */
} LINCTL ;

#if 0 /*obsoleted*/
    /* MSELINE_FUNCTION */
    int fastmenu;
/*-       vbell/bell */
#endif

extern LINCTL linctl;

#endif /* line_h_def */
