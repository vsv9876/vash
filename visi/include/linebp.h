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

/*
 * LBP - linlib build pages
 * data structures for external build pages
*/
#include <stddef.h>

/*
 * link between names from page and program internal names (addresses)
 */
typedef struct {
	const char *in_name; /* name in external description */
	const void *in_addr; /* program address */
} IN_PORTS;

/*
 * length of the string constants including terminating '\0'
 * : .in_name, .lh_name
 */
#define LH_NAMELEN 8
/*lh_magic+lh_len+lh_name+lh_free = 32 below*/
#define free_gap_lh 32-(sizeof(int) + sizeof(int) + LH_NAMELEN)

/*
 * header of external description of page
 */
typedef struct {
	int     lh_magic;       /* id of external description */
	int     lh_len;
	char    lh_name[LH_NAMELEN];
	char    lh_free[free_gap_lh];   /* never used yet */
	ptrdiff_t lh_lines;
	ptrdiff_t lh_heaps;
	ptrdiff_t lh_names;
} LINE_H;

#define  LH_MAGIC 000477

extern  const char   *phelp0;         /* file name of common help page */
extern  IN_PORTS in_help[];     /* LINLIB library ports */

extern LINE	   *b_page(const char *, char *, const IN_PORTS *);

#define IN_HEAP_OFSET 8192

LINE *b_page(const char  *, char  *, const IN_PORTS *);

