#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/ioctl.h>
#include <errno.h>

// Флаг, безопасный для изменения в обработчике сигналов
volatile sig_atomic_t resized = 0;

void handle_sigwinch(int sig) {
    (void)sig;
    resized = 1;
}

void update_window_size(int *rows, int *cols) {
    struct winsize ws;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == -1) {
        perror("ioctl");
        return;
    }
    *rows = ws.ws_row;
    *cols = ws.ws_col;
}

int main(void) {
    struct sigaction sa;
    sa.sa_handler = handle_sigwinch;
    sigemptyset(&sa.sa_mask);
    // Важно: не ставим SA_RESTART, чтобы read() прерывался при изменении окна
    sa.sa_flags = 0; 

    if (sigaction(SIGWINCH, &sa, NULL) == -1) {
        perror("sigaction");
        return 1;
    }

    int rows = 0, cols = 0;
    update_window_size(&rows, &cols);
    printf("Начальный размер: %d строк, %d столбцов\n", rows, cols);

    char c;
    while (1) {
        if (resized) {
            resized = 0;
            update_window_size(&rows, &cols);
            printf("\rНовый размер: %d строк, %d столбцов\n", rows, cols);
        }

        // Пример чтения (с учетом прерывания сигналом)
        ssize_t n = read(STDIN_FILENO, &c, 1);
        if (n == -1) {
            if (errno == EINTR) {
                continue; // Сигнал прервал read(), идем на новую итерацию проверять флаг
            }
            perror("read");
            break;
        }
        if (n > 0 && c == 'q') {
            break;
        }
    }

    return 0;
}
