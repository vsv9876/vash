/*
**      +----------+    БИБЛИОТЕКА ВВОДА-ВЫВОДА
**     (c) linlib  !    ДЛЯ АЛФАВИТНО-ЦИФРОВЫХ
**      +----------+    ВИДЕОТЕРМИНАЛОВ
**/

/*
 *  New version for POSIX termios.h.
 */

/*#define _POSIX_C_SOURCE 200809L*/
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>

#include "line.h"
#include "line0.h"

#ifdef USE_TERMIOS
#include <signal.h>
#include <sys/types.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <stdlib.h>
#include <errno.h>

/* #ifndef UW_20 */
/* #include <sys/filio.h> */
/* #endif */

#if VISI_DEBUG
static int debug = 0; /* env VISI_IO= */
static int debug_vt = 1;
#endif /*VISI_DEBUG*/

/* do not wait of input;
 * if no input cycle asinc jobs - call nxt_job();
 */
static int kb_nwt = 0; /* wait input by default */
static int vt_off(void);
static int vt_on(void);
static void vt_ini(void);

 int gtty_sz()
{
	int ret;
	struct winsize wsz;

	ret = ioctl(vtti, TIOCGWINSZ, &wsz);
	if (ret == 0) {
		hwframe.maxli = /*tty_li =*/ wsz.ws_row;
		hwframe.maxco = /*tty_co =*/ wsz.ws_col;
	}
	return ret;
}

/*
 *  internal state of terminal i/o
 */

static struct termios t_vton;  /* terminal i/o status */
static struct termios t_vtoff;
static int s_vton = 0;	/* saved */
static int s_vtoff = 0;

/*static int l_vton = -1;
static int l_vtoff = -1;*/

/* int osgflg = 0;         /* NotUsed! ФЛАГИ ДРАЙВЕРА (old.sg_flags)???????? */

static void onintr(int);

static   void     (*fsig)(int);
/*TODO
static struct sigaction act_def = { onintr, NULL, 0, 0, NULL };
static struct sigaction osig;
*/
/*
 * signal disposition for VIDEO mode
 */
void vsig_on(void) {
#if VISI_SIG_POSIX
	struct sigaction  sa = {0};
	sa.sa_handler = onintr;
	sa.sa_flags = SA_RESTART;

	sigemptyset(&sa.sa_mask);

	sigaction(SIGHUP, &sa, NULL);
	sigaction(SIGINT, &sa, NULL);
/*	sigaction(SIGTERM, &sa, NULL);*/
/*	sa.sa_handler = SIG_IGN;*/
/*	sigaction(SIGQUIT, &sa, NULL);*/

#else
	signal(SIGHUP, &onintr);
	fsig = signal(SIGINT, SIG_IGN);
	if( fsig == SIG_DFL )   {
		fsig = &onintr;
		signal( SIGINT, fsig );
	}
#endif
}

/* for TTY mode */
void vsig_off(void) {
#if VISI_SIG_POSIX
	struct sigaction sa;
	sa.sa_handler = SIG_DFL/*onintr*/;
	sa.sa_flags = 0;

	sigemptyset(&sa.sa_mask);

	sigaction(SIGHUP,  &sa, NULL);
	sigaction(SIGINT,  &sa, NULL);
/*	sigaction(SIGTERM, &sa, NULL);*/
/*	sigaction(SIGQUIT, &sa, NULL);*/
#else
	/* backing LINLIB default reaction on signals */
	signal(SIGHUP, &onintr);
	fsig = signal(SIGINT,SIG_IGN);
	if( fsig == &onintr ) {
		fsig = SIG_DFL;
	}
	signal( SIGINT, fsig );
#endif
}

/*
 *  default library handler for SIG_INT, SIG_QUIT and used on exit
 *  */
static void onintr(sig)
int sig;
{
#if VISI_SIG_POSIX
	/*signal(SIGINT,SIG_IGN);*/
#else
	signal(SIGHUP, &onintr);
	signal(SIGINT, &onintr);
#endif
	vt_off();
/*	printf("-------- exited via onintr(%-d) --------\n", sig);*/
	fflush(stdout);
	exit(0);
}

/*------------------------------*/
/* ТЕЛЕТАЙПНЫЙ РЕЖИМ - СТАНДАРТ */
/*------------------------------*/
static int vt_off()
{
#if VISI_DEBUG
	if (debug)
		printf(" ~vt_off~ ");
/*	fflush(vttout);         /* СНАЧАЛА ЗАКОНЧИТЬ ВЫВОД */
#endif /*VISI_DEBUG*/
	vsignal(0);

	/*ioctl(vtti, TCSETS, &old);*/
	/* tcsetattr(vtti, TCSADRAIN, &old); */
	fflush(stdout);
	return (tcsetattr(vtti/*STDIN_FILENO*/, TCSADRAIN/*TCSANOW*/, &t_vtoff));
}

/*----------------------------*/
/* УСТАНОВКА ЭКРАННОГО РЕЖИМА */
/*----------------------------*/
static int vt_on()
{
#if VISI_DEBUG
	if (debug)
		printf(" ~vt_on~ ");
	fflush(stdout);
/*	fflush(vttout);         /* СНАЧАЛА ЗАКОНЧИТЬ ВЫВОД */
#endif /*VTTOUT_DEBUG*/

	vsignal(1);

	/*ioctl(vtti, TCSETS, &old);*/
	/* tcsetattr(vtti, TCSADRAIN, &old); */
	fflush(stdout);
	return (tcsetattr(vtti/*STDIN_FILENO*/, TCSADRAIN/*TCSANOW*/, &t_vton));
}

static void vt_ini()
{
	static   void       (*fsig)();
	cc_t i;

#if VISI_DEBUG
	if (debug)
		printf(" ~vt_ini ");
	fflush(stdout);
#endif /*VISI_DEBUG*/

	/* get prev tty modes if ...
	 * it is intended for old code with first call io_set(IO_VIDEO);
	 * modern code have to use io_set(IO_SAVE) first;
	 */
	if (s_vtoff == 0) {
		tcgetattr(vtti, &t_vtoff);
		/* get copy of common flags from settings prepared for vt_on */
		memcpy(&t_vton, &t_vtoff, sizeof(t_vton));
		s_vton = s_vtoff = 1;
	}

	t_vton.c_iflag = (t_vton.c_iflag & (~(ICRNL|IGNCR)));
	t_vton.c_lflag = t_vtoff.c_lflag;
	t_vton.c_lflag = (t_vton.c_lflag & (~(ISIG|ICANON|ECHO)));
	t_vton.c_lflag |= (t_vtoff.c_lflag & TOSTOP);
#ifndef CNUL
#define CNUL '\0'
#endif
	/* special character processing */
/*        new.c_cc[VINTR  ] = CNUL; */
/*        new.c_cc[VQUIT  ] = CNUL; */
/*
	for ( i = 0; i <= NCCS; i++)
		t_vton.c_cc[i] = CNUL;
	t_vton.c_cc[VSTART] = t_vtoff.c_cc[VSTART];
	t_vton.c_cc[VSTOP]  = t_vtoff.c_cc[VSTOP];
*/
	t_vton.c_cc[VMIN ]  = 0; /* read a byte immediately or return 0 */
	t_vton.c_cc[VTIME]  = 1; /* after 100ms timeout calling ttyinp() */
#if 0
	t_vton.c_cc[VLNEXT]   = CNUL;
	t_vton.c_cc[VDISCARD] = CNUL;
#endif

#if 0
	vsignal(0);

#if 0
	ioctl(vtti, TCSETS, &new);
#endif
	/* tcsetattr(vtti, TCSADRAIN, &new); */
	fflush(vttout);
	/*return(tcsetattr(vtti, TCSANOW, &t_vton));*/
	return(tcsetattr(vtti, TCSADRAIN, &t_vton));
#endif
}

/*-----------------------------------------------------*/
/* ПРОВЕРКА НА ОТСУТСТВИЕ СИМВОЛОВ В БУФЕРЕ КЛАВИАТУРЫ */
/*-----------------------------------------------------*/
int ttytst()
{
	static long num_r;
#ifdef FIONREAD
	ioctl(vtti, FIONREAD, &num_r);
#else
#ifndef FIORDCHK
#define FIORDCHK        (('f'<<8)|3)            /* V7 */
#endif
	ioctl(vtti, FIORDCHK, &num_r);
#endif
	return( num_r == 0l );
}

/*--------------*/
/* ВВОД СИМВОЛА */
/*--------------*/
/* Для драйвера ДЕМОС требуется отслеживать ввод,
 * и если принят символ русского регистра, то
 * на тех терминалах, где режим клавиатуры управляется
 * выводом символа на экран терминала (рус/лат или ^N/^O),
 * требуется скорректировать состояние клавиатуры
 * до ввода следующего символа.
 *      P.S.
 *      Поскольку такие терминалы сами по себе продукт
 *      еще тот, то и их поддержка того же уровня -
 *  e    Здесь результат освоения документации без отладки.
 */

int     cyrflg = 0;     /* последний символ пришел латинский */

static  void cyrkbd()
{
/* оставлена заглушка для совместимости */
}

/*
 * Вернуть принятый символ, без символа
 * асинхронные задания выполняются в фоне, если нужно
 */
#ifdef DEMOS_CYR
ttyinp()
{
	char         cc;
	register int c;

	next_j();       /* один раз перед вводом каждого символа */
	cyrkbd();
	fflush(vttout);

	if(kb_nwt) {
		while( ttytst() ) { /* пока очередь пустая */
			next_j();       /* прокрутить асинхронщину */
			cyrkbd();
			fflush(vttout);
		}
		if (read(vtti, &cc, 1) < 0) exit(2);
		c = cc;
		goto ret_c;     /* вернуть код */
	} else {

		if (read(vtti, &cc, 1) < 0) exit(1);
		c = cc;
		goto ret_c;
ret_c:
		c &= 0377;
		if(c > 0177)    cyrflg = 1;
		else            cyrflg = 0;
		return( c );
	}
}
#else

volatile sig_atomic_t sig_winch = 0; /*special for sigwinch handler*/

void handle_sigwinch(int sig)
{
	(void) sig; /*WTF syntax... (void) */
	sig_winch = 1;
}

int sigwch_set()
{
	struct sigaction sa;

	sa.sa_handler = handle_sigwinch;
	sigemptyset(&sa.sa_mask);
	sa.sa_flags = 0; /*no SA_RESTART ! read() will be interrupted */

	if (sigaction(SIGWINCH, &sa, NULL) < 0) {
		perror("sigaction set_sigwinch()");
				return(1);
	}
	return(0);
}

/* эта функция читает поток мультибайтовых символов,
 * но требует асинхронного режима и работает не с потоком, а с дескриптором файла;
 *
 * чтение выполняется в режиме за одно обращение к этой функции - один байт, а
 * сборка в codepoint (символ UTF-8) выполняется на уровень выше, в вызывающей функции */
int
ttyinp()
{
	extern void next_j();
	int  e_saved;
	char cc[6];
	int  c;

	next_j();       /* один раз перед вводом каждого символа */
	cyrkbd();
	fflush(vttout);

	if(kb_nwt) {
		while( ttytst() ) { /* пока очередь ввода пустая */
			next_j();       /* выполнить другие асинхронные задания */
			/*
			 * в 1986 году мы с коллегами не знали что эта техника называется
			 * multitreads,
			 * а PosixThreads появились позже на несколько лет -- vsv, 2019г.
			 */
			cyrkbd();
			fflush(vttout);
		}
	}
#if 0
	/*TODO block signals before tcsetpgrp*/
	if(tcsetpgrp(vtti, linctl.pgrp)) {
		perror("\r\nttyinp(): tcsetpgrp v.pgrp");
	}
#endif

	cc[0] = '\0';
retry_sigwinch:
	if (read(vtti, cc, 1) < 0) {
#if 0
		io_set(VT_ON);
#endif
		if (errno == EINTR && sig_winch) {
			/*return ( 0 );*/
			return(KB_WINCH); /*return(0); /*goto retry_sigwinch;*/
		}
		if (errno == EIO) { /*pgrp problem*/
			perror("\r\nread(vtti)");
			raise(SIGSTOP/*TTIN*/); /* debug this */
		    /*exit(1);*/
		}
		/*TODO process other errors...*/
	}
	else if (cc[0] == '\0') {
		return 0; /*it's probably EOF*/
	} else {
		c = cc[0] & 0377;
	}
	return (c);
}
#endif

/*------------------------------------------------*/
/* УПРАВЛЕНИЕ РЕЖИМАМИ ТЕРМИНАЛЬНОГО ВВОДА-ВЫВОДА */
/*------------------------------------------------*/

static int oflags = 0;

int io_get(flags)
int flags;
{
	if(flags == 0)
		return(oflags);
	if(oflags & flags)
		return(1);
	return(0);
}

/*
 * main control of tty mode
 */
int io_set(flags)
register int flags;
{
	int ret;
	const char *tmps;

#if VISI_DEBUG
	/* check environment 1st */
	if (debug_vt) {
		if ((tmps = getenv("VISI_DEBUG_IO")) != NULL)
			debug = atoi(tmps);
			debug_vt = 0;
	}
#endif /*VISI_DEBUG*/
	ret = oflags;
	oflags = flags;
	if(flags & IO_SAVE) {
		if (flags & VT_OFF) {
			ret = tcgetattr(vtti, &t_vtoff);
			vt_ini(); /*s_vtoff = 1;*/
		}
		if (flags & VT_ON) {
			ret = tcgetattr(vtti, &t_vton);
			s_vton = 1;
		}
	} else {
		/* переключение keypad приходится делать из-за
		 * повсеместного распространения termcap-описания для vt100, xterm,
		 * в котором клавиши со стрелками правильно работают
		 * только при включении keypad
		 */
		if(flags & VT_ON) { /*IO_VIDEO*/
			fflush(stdout);
			/*fflush(vttout);*/
			if (s_vtoff == 0)
				{ vt_ini(); /*s_vtoff = 1;*/ }
			vt_on();
			k_pad(1);
			if(flags & IO_WAIT)
						kb_nwt = 0;
			if(flags & IO_NOWAIT)
						kb_nwt = 1;
		}
		if(flags & VT_OFF) { /*IO_TTYPE*/
			k_pad(0);
			fflush(vttout);
			/*fflush(stdout);*/
			vt_off();
		}
	}
	return(ret);
}

#endif  /* USE_TERMIOS */
