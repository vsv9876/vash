/*
**      +----------+    БИБЛИОТЕКА ВВОДА-ВЫВОДА
**     (c) linlib  !    ДЛЯ АЛФАВИТНО-ЦИФРОВЫХ
**      +----------+    ВИДЕОТЕРМИНАЛОВ
**/

/*
 *  winsize()
 *  it is free to redefine it - tune lframe, called from winresize()
 */

#include <unistd.h>
#include <stdio.h>
#include "line.h"
#include "line0.h"

/*#define _POSIX_C_SOURCE*/
#include <signal.h>

#ifdef USE_TERMIOS
#include <signal.h>
#include <sys/types.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <stdlib.h>
#include <errno.h>

 void winsize()
{
 	if (0 != gtty_sz()) {
 		return;
 	}

 	/* ancient restriction to use 24 lines on hardware VDT
 	 * NOTE: columns not restricted by code & design
 	 *
 	 * TODO clear for terminal emulators
 	 */
 	lfmain.maxli  =  24;
 	/*lfmain.maxli  =  hwframe.maxli; TODO complete hacking a limit 24 lines*/
 	lfmain.baseli = hwframe.maxli - lfmain.maxli;
 	if (lfmain.baseli < 0) {
 		lfmain.maxli = hwframe.maxli;
 		lfmain.baseli = 0;
 	}
 	lfmain.maxco  = hwframe.maxco;

 	/*lframe = &lfmain;*/
}

#endif
