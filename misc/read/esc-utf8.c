#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>

#define CTRL_KEY(k) ((k) & 0x1f)

enum KeyCode {
    KEY_NONE = 0,
    KEY_CHAR,       // Обычный символ (ASCII или UTF-8 в поле utf8)
    KEY_CTRL,       // Ctrl + буква (код в поле code, например 'c')
    KEY_ESC,
    KEY_UP,
    KEY_DOWN,
    KEY_RIGHT,
    KEY_LEFT,
    KEY_CTRL_UP,
    KEY_CTRL_DOWN,
    KEY_CTRL_RIGHT,
    KEY_CTRL_LEFT
};

typedef struct {
    enum KeyCode type;
    char utf8[5];   // Буфер под UTF-8 символ (до 4 байт + '\0')
    int code;       // Код для управляющих клавиш или Ctrl-буквы
    bool alt;       // true, если зажат Alt
} KeyEvent;

static struct termios orig_termios;

void disable_raw_mode(void) {
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig_termios);
}

void enable_raw_mode(void) {
    tcgetattr(STDIN_FILENO, &orig_termios);
    atexit(disable_raw_mode);

    struct termios raw = orig_termios;
    raw.c_iflag &= ~(IXON | ICRNL);
    raw.c_lflag &= ~(ICANON | ECHO | ISIG | IEXTEN);
    // Убеждаемся, что включён 8-битный режим ввода (нужно для UTF-8)
    raw.c_cflag |= CS8;

    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 1;

    tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);
}

int read_byte_timeout(unsigned char *c) {
    struct termios tmp;
    tcgetattr(STDIN_FILENO, &tmp);
    tmp.c_cc[VMIN] = 0;
    tmp.c_cc[VTIME] = 0; //1: 100 мс
    tcsetattr(STDIN_FILENO, TCSANOW, &tmp);

    ssize_t n = read(STDIN_FILENO, c, 1);

    tmp.c_cc[VMIN] = 0;
    tmp.c_cc[VTIME] = 1;
    tcsetattr(STDIN_FILENO, TCSANOW, &tmp);

    return n == 1;
}

// Определяем длину UTF-8 символа по первому байту
int utf8_char_len(unsigned char first_byte) {
    if ((first_byte & 0x80) == 0x00) return 1; // 0xxxxxxx
    if ((first_byte & 0xE0) == 0xC0) return 2; // 110xxxxx (кириллица)
    if ((first_byte & 0xF0) == 0xE0) return 3; // 1110xxxx
    if ((first_byte & 0xF8) == 0xF0) return 4; // 11110xxx
    return 1; // Некорректный байт (fallback)
}

// Разбор обычного байта или многобайтового UTF-8 символа
KeyEvent parse_char_or_ctrl(unsigned char first_byte, bool alt) {
    KeyEvent ev = {0};
    ev.alt = alt;

    // Управляющие символы (Ctrl+A .. Ctrl+Z и др.)
    if (first_byte < 32 || first_byte == 127) {
        if (first_byte == 127) {
            ev.type = KEY_CHAR;
            strcpy(ev.utf8, "\x7f"); // Backspace
            ev.code = 127;
        } else {
            ev.type = KEY_CTRL;
            ev.code = first_byte + 'a' - 1;
        }
        return ev;
    }

    // Обычный ASCII или многобайтовый UTF-8
    int len = utf8_char_len(first_byte);
    ev.type = KEY_CHAR;
    ev.utf8[0] = (char)first_byte;

    // Дочитываем оставшиеся байты UTF-8 (для кириллицы это 1 байт)
    for (int i = 1; i < len; i++) {
        unsigned char next_byte;
        if (read(STDIN_FILENO, &next_byte, 1) == 1) {
            ev.utf8[i] = (char)next_byte;
        } else {
            break;
        }
    }
    ev.utf8[len] = '\0';
    return ev;
}

KeyEvent read_key(void) {
    KeyEvent ev = {0};
    unsigned char c;

    if (read(STDIN_FILENO, &c, 1) != 1) {
        ev.type = KEY_NONE;
        return ev;
    }

    if (c == '\x1b') {
        unsigned char seq[5];
        // Ничего не пришло -> одиночный Esc
        if (!read_byte_timeout(&seq[0])) {
            ev.type = KEY_ESC;
            return ev;
        }

        // Alt + символ (в том числе Alt + кириллица)
        if (seq[0] != '[' && seq[0] != 'O') {
            return parse_char_or_ctrl(seq[0], true);
        }

        if (!read_byte_timeout(&seq[1])) {
            ev.type = KEY_ESC;
            return ev;
        }

        if (seq[0] == '[') {
            if (seq[1] >= 'A' && seq[1] <= 'D') {
                switch (seq[1]) {
                    case 'A': ev.type = KEY_UP; break;
                    case 'B': ev.type = KEY_DOWN; break;
                    case 'C': ev.type = KEY_RIGHT; break;
                    case 'D': ev.type = KEY_LEFT; break;
                }
                return ev;
            }
            if (seq[1] == '1') {
                if (read_byte_timeout(&seq[2]) && seq[2] == ';' &&
                    read_byte_timeout(&seq[3]) && read_byte_timeout(&seq[4])) {
                    if (seq[3] == '5') {
                        switch (seq[4]) {
                            case 'A': ev.type = KEY_CTRL_UP; return ev;
                            case 'B': ev.type = KEY_CTRL_DOWN; return ev;
                            case 'C': ev.type = KEY_CTRL_RIGHT; return ev;
                            case 'D': ev.type = KEY_CTRL_LEFT; return ev;
                        }
                    }
                }
            }
        }
        ev.type = KEY_ESC;
        return ev;
    }

    return parse_char_or_ctrl(c, false);
}

int main(void) {
    enable_raw_mode();
    printf("Вводите кириллицу, латиницу, Alt+буква, стрелки (Ctrl+Q — выход):\r\n");

    while (1) {
        KeyEvent ev = read_key();

        if (ev.type == KEY_CTRL && ev.code == 'q') break;

        if (ev.type == KEY_CHAR) {
            printf("%sСимвол: '%s' (байт: %zu)\r\n",
                   ev.alt ? "Alt + " : "",
                   ev.utf8,
                   strlen(ev.utf8));
        } else if (ev.type == KEY_CTRL) {
            printf("%sCtrl + %c\r\n", ev.alt ? "Alt + " : "", ev.code);
        } else {
            switch (ev.type) {
                case KEY_UP:         printf("Вверх\r\n"); break;
                case KEY_DOWN:       printf("Вниз\r\n"); break;
                case KEY_LEFT:       printf("Влево\r\n"); break;
                case KEY_RIGHT:      printf("Вправо\r\n"); break;
                case KEY_CTRL_UP:    printf("Ctrl + Вверх\r\n"); break;
                case KEY_CTRL_DOWN:  printf("Ctrl + Вниз\r\n"); break;
                case KEY_CTRL_LEFT:  printf("Ctrl + Влево\r\n"); break;
                case KEY_CTRL_RIGHT: printf("Ctrl + Вправо\r\n"); break;
                case KEY_ESC:        printf("Esc\r\n"); break;
                default: break;
            }
        }
    }

    return 0;
}
