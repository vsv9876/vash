/*
 * VASH - visual assistant for shell
 * Copyright (c) 1990-2025 Sergey Vovk <vsv>
 *
 * License: GPL and/or MIT,
 * see files COPYING and LICENSE
 */

#define VASH_JOBS_HACK 1
#define VASH_SIG_POSIX 1

#include "sys/types.h"
#include "line.h"

#ifndef assist_h_def
#define assist_h_def
/*#define VEXDIR "VASH_EXDIR"*/
/*#define VAPATH "VASH_PATH"*

/* Основные константы внутренних таблиц меню */

#ifdef TINYSMALL
	/* pdp11 & xenix286 small model */
#define ITMMAX  400     /* Макс. количество пунктов меню */
#define ITMLEN  16      /* Длина строки пункта меню */
#define ITMBUF  2048    /* Размер буфера текста меню по умолчанию */
#define ITMCNM 255
#else
	/* modern 64/32-bit commputers */
#define ITMMAX  120000     /* Макс. количество пунктов меню */
#define ITMLEN  MAXLICO /*16      // Длина строки пункта меню */
#define ITMBUF  MAXLICO * ITMMAX /* 16384   *//* Размер буфера для главного меню */
				/*NOTE: ITMBUF is controlled via options -b since vash-2.1.0 */
#define ITMCNM 1024
#endif

#define CFILL_MAX STR_OVRSZ

/*#define BEGLI 11        // ПЕРВАЯ СТРОКА МЕНЮ НА ЭКРАНЕ (???) */

#define MONEY '#'       /* знак для подстановок в командах */

/*extern  char *malloc();*/
/*extern  char *calloc();*/
/*extern  char *getenv();*/

/*
 * СТРУКТУРА ДАННЫХ МЕНЮ ИМЕН ФАЙЛОВ И ДР. МЕНЮ.
 *
 */
typedef struct {

char   **_itms;         /* АДРЕС ТАБЛИЦЫ УКАЗАТЕЛЕЙ НА ПУНКТЫ МЕНЮ */
char    *_itmbuf;       /* БУФЕР СТРОК ПУНКТОВ МЕНЮ */
int      _itmbsz;       /* РАЗМЕР БУФЕРА СТРОК */

LINE    *_vf;            /* УКАЗАТЕЛЬ НА СТРАНИЦУ МЕНЮ */
LINE    *_ltmpl;         /* шаблон для построения страницы */
LINE	*_line;         /* current line pointed by cursor */
int     _xx1;            /* начальное количество столбцов (xx1 >= 1) */

int     _itm;            /* индекс указанного курсором пункта меню */
int     _itmofs;         /* смещение окна (индекс) */
/* следующие два параметра определяются при чтении списка пунктов меню */
int     _itmlen;         /* макс. длина строки пункта меню */
int     _itmmax;         /* количество пунктов меню */

int     _yy_max;         /* максимально разрешенное количество строк меню */
int     _yy;    /* количество пунктов меню в столбце */
int     _xx;    /* количество столбцов */
int     _dx;    /* расстояние между первыми позициями соседних столбцов */
int     _x0;             /* позиция первого столбца */
int     _y0;             /* позиция первой строки */
		/* смещение при переходе через кадр: */
int     _ofsx;           /* влево/вправо */
int     _ofsy;           /* вверх/вниз */
} LINEMENU;

extern LINEMENU clm;    /* ТЕКУЩЕЕ МЕНЮ (current lines menu) */

/* flags, see description in main.c -- vflag, pa[] */
typedef struct {
	int	scrolf;
	int	oneitm;
	int	panelf;
	int	whodirf;

	int	xtermf;
	int	histf;
	int	histsn;
	int	histcd;

	int	clockf;
	int	cmailf;
	int	loginf;
	int	jobctl;

	int	jobshow;
	int	exittrap;
	int	novice;
	int	shanyway;

	int	subatrc;
	int	subshow;
	int predef;
} VASHFLAG;

extern int	predump;	/* print on stdout preprocessed profile then exit */
#define RCDUMP 1

/*extern VASHFLAG nu_vashflag; /* defined in main.c */

typedef struct {
	pid_t       ppid;
	pid_t       pid;
	pid_t		pgrp;
	pid_t		sid;
	const char *argv0;
	const char *home;
	const char *shell;
	const char *versn;  /* version */
	const char *rc;		/* profile like std.rc */
/*
	int			jobctl;  able job control in vash
	int			ok_sus;  able suspend
*/
} VASH_PROC;

extern VASH_PROC v;
extern VASHFLAG vflag;

typedef struct {
	int letter;
	int  *flag;
	const char *sdescr;
	const char *ldescr;
} PARSARGS;

/*vcnd.c prototypes below*/
  int  fsh(char *);
  int  fshrpt(char *);
  int  fmenu2(char *);

  int  v_susp(const char *);
  int  menu2(char *, char *, char *);


extern char rcopts[];  /* options from profile */
 void  parsopt(char *);

/*extern char   *cwd;*/
extern char   cwdpath[];
  int  t_file(LINE *, kbcod);

extern int     itmbsz_ex; /*exported from vfread()*/
extern int     /*maxli, maxco,*/ y0_top;
extern LFRAME  lfmain;

/*extern int visini();*/
  int  cmdset (const char *);
  int  sup    (const char *);
  int  v_susp (const char *);
  int  ffile  (const char *);
/*extern int w_help (const char *);*/
  int  vashelp(const char *); /*cast of arg to (LINE *) inside function*/
  int  rchelp (const char *);
  int  fmsg   (const char *);
  int  fmsgerr(const char *);
  int  fmsgatt(const char *);
  int  rescan (const char *);
  int  f_ls   (const char *);
  int  f_mark (const char *);
/*extern int itmfnd();*/
  int  itmpos(const char *);
  int  kshow  (const char *);

 void  scrldo();
 void  scrlarea();

 void  cmdhreset();
  int  cmdhput();
  int  cmdhget(int);

  int  fil_vf(int);

 void  scrlst();
 void  scrlnl();
  int  cmdsub(char *, const char *, int, int, int);
 void  fatal();
 void  clritm();

 void  itmshow();

 void  u_menu(LINE */*, char **/);

  int  itmadj(kbcod cod);
 void  itmini();
  int  itmsel(int);
 void  pre_vf(void);
  int  patcmp(const char *, char *);
  int  wldcmp(char *, char *);
  int  cntsel();

  int  vincmd(char *);
  int  vexcmd(char *, char *);
 void  fnsplit(char *, char *, int);
  int  vcmd(kbcod);
 void  w_cmd(wchar_t *);
 void  cwdshow();

  int  on_msg();
 void  off_msg();

  int  gidchk(int);
  int  filetype(char *);
  int  prefix(char *, char *); /*TODO rm: can be replaced with strncmpss*/

  int  try_compl(wchar_t *, int *, int);
  int  hlp_compl();
 void  hlp_clr();
  int  cmdput(u8char_t *);
  int  vsystem(char *, char *);
 void  shprolog(void);
 void  tty_cmd(wchar_t *, u8char_t *);
/*extern void vt_off();*/
/*extern void vt_bak();*/
  int  vreap(int *, int);
 void  onchld(int);
 void  showtime(int);
  int  vin_chk(wchar_t *);
  int  vin_do(wchar_t *, char *);

  int  cvt_vf(LINE *, kbcod, char *, char *);
  int  cvt_s(LINE *, kbcod, char *, char *);
  int  cvt_fd(LINE *, kbcod, char *, char *);

  int  Tpgrp(pid_t, const char *, const char *);

 void  onintr(int);

/*
extern  char Cfill_o[STR_OVRSZ+4];
extern  char *Cfill;
*/
extern char Cfill_s[];

/*extern u8sobj_t Cfill_o;*/
#define Cfill_o Cfill_s

extern  char Crepf[];
extern  char Coutf[];
extern  char Csubs[];

/*extern  char *Cfill;*/
extern  char *Cfill;

extern const char *pmtsh;

kbcod  pmtrstr(const char *, char *, int, const char *);
kbcod  pmtrobj(char *, void *, int);
 void  keyshow(int);

 void  vfread(FILE *);
 void  showitem(int);
  int  cmdview(wchar_t *);
  int  cmdprv(wchar_t *);
 int   cmdnxt(wchar_t *);
 void  onexit(int);
  int  vchdir(const char *);
  int  sh_wcesc(wchar_t *, wchar_t *, int);
  int  sh_esc(char *, char *);
 void  sh_unesc(char *, char *);
 char *nmsubs(char *, char *);
/*char *s;*//*WTF is it*/

int vshcmd(char *, char *);


 void  blk_on(void);
 void  blk_off(void);
 void  blk_new(void);
 void  blk_sigchld(int);
 void  conduit(char *);
 void  binpwd(void);

 void  on_onchld(void);    /*set handler*/
 void  Signal(int, void *);

 void  sigwinch(int sig);
		
  int  reapw(int jn);
		

#define ASH_NOWAIT 001  /* do not wait process just invoked(BG) */
#define ASH_NOFORK 010  /* заменить программу процесса */
#define ASH_NOSH   020  /* не запускать дополнительный процесс sh */

/* job indicator */
#ifdef WSHOW_EDIT
#define WSHOW_ITEM (WSHOW_EDIT  - 8)
#define WSHOW_JOBS (WSHOW_ITEM - 8)
#endif

 char *jobshow();

#endif
/* assist_h_def */
