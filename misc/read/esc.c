#include <stdio.h>
#include <stdlib.h>
#include <termios.h>
#include <unistd.h>

enum Key {
    KEY_NONE = 0,
    KEY_ESC = 27,
    KEY_UP = 1000,
    KEY_DOWN,
    KEY_RIGHT,
    KEY_LEFT
};

static struct termios orig_termios;

void disable_raw_mode(void) {
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig_termios);
}

void enable_raw_mode(void) {
    tcgetattr(STDIN_FILENO, &orig_termios);
    atexit(disable_raw_mode); // Автоматический возврат настроек при выходе

    struct termios raw = orig_termios;
    raw.c_lflag &= ~(ICANON | ECHO); // Без построчной буферизации и эха
    raw.c_cc[VMIN] = 1;              // Ждать 1 байт
    raw.c_cc[VTIME] = 0;             // Без таймаута

    tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);
}

// Вспомогательное чтение с коротким таймаутом (0.1 с) для хвоста escape-последовательности
int read_byte_timeout(char *c) {
    struct termios tmp;
    tcgetattr(STDIN_FILENO, &tmp);
    tmp.c_cc[VMIN] = 0;
    tmp.c_cc[VTIME] = 1; // 100 мс
    tcsetattr(STDIN_FILENO, TCSANOW, &tmp);

    ssize_t n = read(STDIN_FILENO, c, 1);

    // Возвращаем блокирующий режим
    tmp.c_cc[VMIN] = 1;
    tmp.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSANOW, &tmp);

    return n == 1;
}

int read_key(void) {
    char c;
    if (read(STDIN_FILENO, &c, 1) != 1) return KEY_NONE;

    if (c == '\x1b') {
        char seq[2];
        // Если после Esc в течение 100 мс ничего не пришло — это одиночный Esc
        if (!read_byte_timeout(&seq[0])) return KEY_ESC;
        if (!read_byte_timeout(&seq[1])) return KEY_ESC;

        if (seq[0] == '[') {
            switch (seq[1]) {
                case 'A': return KEY_UP;
                case 'B': return KEY_DOWN;
                case 'C': return KEY_RIGHT;
                case 'D': return KEY_LEFT;
            }
        }
        return KEY_ESC;
    }
    return (unsigned char)c;
}

int main(void) {
    enable_raw_mode();
    printf("Нажимайте клавиши (стрелки, Esc, буквы). 'q' — выход:\r\n");

    while (1) {
        int key = read_key();
        if (key == 'q') break;

        switch (key) {
            case KEY_UP:    printf("Вверх\r\n"); break;
            case KEY_DOWN:  printf("Вниз\r\n"); break;
            case KEY_LEFT:  printf("Влево\r\n"); break;
            case KEY_RIGHT: printf("Вправо\r\n"); break;
            case KEY_ESC:   printf("Esc\r\n"); break;
            default:        printf("Символ: '%c' (код %d)\r\n", key, key); break;
        }
    }
    return 0;
}
