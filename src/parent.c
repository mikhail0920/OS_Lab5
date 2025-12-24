#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>

#define BUF 1024

static int read_line(int fd, char *out, int maxlen) {
    char c;
    int pos = 0;
    while (1) {
        ssize_t n = read(fd, &c, 1);
        if (n <= 0) return -1;
        if (c == '\r') continue;
        if (c == '\n') break;
        if (pos < maxlen - 1) out[pos++] = c;
    }
    out[pos] = 0;
    return pos;
}

void spawn_child(int pipe_read_end, const char *filename) {
    pid_t pid = fork();
    if (pid == 0) {
        // Дочерний процесс
        // Перенаправляем pipe_read_end в stdin (0)
        dup2(pipe_read_end, STDIN_FILENO);
        // Закрываем ненужный теперь дескриптор
        close(pipe_read_end);
        
        // Запускаем child.exe (в Linux обычно без .exe, но оставим для совместимости)
        execl("./child", "./child", filename, NULL);
        
        // Если execl вернул управление, значит произошла ошибка
        perror("execl failed");
        exit(1);
    }
}

int main(void) {
    char file1[BUF], file2[BUF], line[BUF];

    printf("File for child1:\n");
    if (read_line(STDIN_FILENO, file1, BUF) < 0) return 1;
    printf("File for child2:\n");
    if (read_line(STDIN_FILENO, file2, BUF) < 0) return 1;

    int p1[2], p2[2]; // [0] - чтение, [1] - запись
    if (pipe(p1) < 0 || pipe(p2) < 0) return 1;

    // Создаем детей
    spawn_child(p1[0], file1);
    spawn_child(p2[0], file2);

    // Родителю не нужны концы для чтения, закрываем их
    close(p1[0]);
    close(p2[0]);

    srand(time(NULL));
    while (1) {
        int r = read_line(STDIN_FILENO, line, BUF);
        if (r < 0) break;

        strcat(line, "\n");
        if ((rand() % 100) < 80) {
            write(p1[1], line, strlen(line));
        } else {
            write(p2[1], line, strlen(line));
        }
    }

    // Закрываем концы для записи, чтобы дети получили EOF
    close(p1[1]);
    close(p2[1]);

    // Ожидаем завершения всех дочерних процессов
    while (wait(NULL) > 0);

    return 0;
}