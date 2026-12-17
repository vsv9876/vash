/*
**      +----------+    БИБЛИОТЕКА ВВОДА-ВЫВОДА
**     (c) linlib  !    ДЛЯ АЛФАВИТНО-ЦИФРОВЫХ
**      +----------+    ВИДЕОТЕРМИНАЛОВ
**/

#include "line.h"

/*
 * this pointer in separate library unit
 * allows static redeclaration in your program
 */
void (*winch_size)() = winsize;
