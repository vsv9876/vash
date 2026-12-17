#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <termios.h>
#include <unistd.h>

// Макрос для получения кода Ctrl + буква (работает для 'a'-'z' и 'A'-'Z')
#define CTRL_KEY(k) ((k) & 0x1f)

enum Key {
    KEY_NONE = 0,
    KEY_ESC = 27,
    KEY_UP = 1000,
    KEY_DOWN,
    KEY_RIGHT,
    KEY_LEFT,
    KEY_CTRL_UP,
    KEY_CTRL_DOWN,
    KEY_CTRL_RIGHT,
    KEY_CTRL_LEFT,
    KEY_ALT_OFFSET = 2000 // Смещение для комбинаций Alt + символ
};

static struct termios orig_termios;

void disable_raw_mode(void) {
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig_termios);
}

void enable_raw_mode(void) {
    tcgetattr(STDIN_FILENO, &orig_termios);
    atexit(disable_raw_mode);

    struct termios raw = orig_termios;
    // IXON отключает Ctrl+S / Ctrl+Q; ICRNL отключает замену Ctrl+M на \n
    raw.c_iflag &= ~(IXON | ICRNL);
    // ISIG отключает сигналы от Ctrl+C / Ctrl+Z; IEXTEN отключает Ctrl+V
    raw.c_lflag &= ~(ICANON | ECHO | ISIG | IEXTEN);

    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 5;

    tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);
}

int read_byte_timeout(char *c) {
/*
    struct termios tmp;
    tcgetattr(STDIN_FILENO, &tmp);
    tmp.c_cc[VMIN] = 0;
    tmp.c_cc[VTIME] = 1; // x100 мс
    tcsetattr(STDIN_FILENO, TCSANOW, &tmp);
*/

    ssize_t n = read(STDIN_FILENO, c, 1);
/*
    tmp.c_cc[VMIN] = 1;
    tmp.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSANOW, &tmp);

    return n == 1;
*/
}

int read_key(void) {
    char c = 0;
    char c1, c2;
    int ok;
    //if (read(STDIN_FILENO, &c, 1) != 1) return KEY_NONE;
    ok = read_byte_timeout(&c);
    if (c == 0)
    	return KEY_NONE;
    if (c != '\x1b')
	    return (unsigned char) c;
    else {
        //char seq[5];

        ok = read_byte_timeout(&c1);
        // 1. Ничего не пришло за 100 мс -> одиночный Esc
        if (!ok)
        	return KEY_ESC;
		else
	        // 2. Если второй байт НЕ '[' и НЕ 'O' -> это Alt + клавиша (например, Alt+a)
			if (c1 != '[' && c1 != 'O') {
				return KEY_ALT_OFFSET + (unsigned char) c1;
			}

        ok = read_byte_timeout(&c2);
        if (!ok) return KEY_ESC;

        // 3. Обычные стрелки: \x1b[A .. \x1b[D
        if (c1 == '[') {
            if (c2 >= 'A' && c2 <= 'D') {
                switch (c2) {
                    case 'A': return KEY_UP;
                    case 'B': return KEY_DOWN;
                    case 'C': return KEY_RIGHT;
                    case 'D': return KEY_LEFT;
                }
            }
            // 4. Модифицированные стрелки: \x1b[1;5A (Ctrl + стрелка)
 /*           if (seq[1] == '1') {
                if (read_byte_timeout(&seq[2]) && seq[2] == ';' &&
                    read_byte_timeout(&seq[3]) && read_byte_timeout(&seq[4])) {
                    if (seq[3] == '5') { // 5 = Ctrl
                        switch (seq[4]) {
                            case 'A': return KEY_CTRL_UP;
                            case 'B': return KEY_CTRL_DOWN;
                            case 'C': return KEY_CTRL_RIGHT;
                            case 'D': return KEY_CTRL_LEFT;
                        }
                    }
                }
            }
*/
        }
    }
}

int main(void) {
    enable_raw_mode();
    printf("Тест клавиш (Ctrl+Q — выход):\r\n");

    while (1) {
        int key = read_key();
        if (key == 0) {
        	write(STDOUT_FILENO, ".", 1);
        	continue;
        }
        if (key == CTRL_KEY('q')) break;

        if (key >= KEY_ALT_OFFSET) {
            int base = key - KEY_ALT_OFFSET;
            if (base >= 1 && base <= 26) {
                printf("Ctrl+Alt+%c\r\n", base + 'a' - 1);
            } else {
                printf("Alt+'%c' (код %d)\r\n", base, base);
            }
        } else if (key == KEY_CTRL_UP) {
            printf("Ctrl+Вверх\r\n");
        } else if (key == KEY_CTRL_DOWN) {
            printf("Ctrl+Вниз\r\n");
        } else if (key == KEY_CTRL_LEFT) {
            printf("Ctrl+Влево\r\n");
        } else if (key == KEY_CTRL_RIGHT) {
            printf("Ctrl+Вправо\r\n");
        } else if (key == KEY_UP) {
            printf("Вверх\r\n");
        } else if (key == KEY_DOWN) {
            printf("Вниз\r\n");
        } else if (key == KEY_LEFT) {
            printf("Влево\r\n");
        } else if (key == KEY_RIGHT) {
            printf("Вправо\r\n");
        } else if (key == KEY_ESC) {
            printf("Esc\r\n");
        } else if (key < 32) {
            // Управляющие коды Ctrl (кроме Enter=13, Tab=9, Esc=27)
            printf("Ctrl+%c (код %d)\r\n", key + 'a' - 1, key);
        } else {
            printf("Символ: '%c' (код %d)\r\n", key, key);
        }
    }

    return 0;
}
