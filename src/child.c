#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>

#define BUF 1024

// Функция чтения строки из файлового дескриптора
static int read_line(int fd, char *out, int maxlen) {
    char c;
    int pos = 0;
    while (1) {
        ssize_t n = read(fd, &c, 1);
        if (n <= 0) return -1; // Конец канала или ошибка
        if (c == '\r') continue;
        if (c == '\n') break;
        if (pos < maxlen - 1) out[pos++] = c;
    }
    out[pos] = 0;
    return pos;
}

int main(int argc, char **argv) {
    if (argc < 2) return 1;

    // Открываем файл для записи (аналог CreateFileA)
    // O_WRONLY - только запись, O_CREAT - создать если нет, O_TRUNC - перезаписать
    int fd_file = open(argv[1], O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd_file < 0) return 1;

    char line[BUF];
    // В Linux стандартный ввод всегда имеет дескриптор 0 (STDIN_FILENO)
    while (1) {
        int len = read_line(STDIN_FILENO, line, BUF);
        if (len < 0) break;

        // Инвертируем строку
        for (int i = 0, j = len - 1; i < j; ++i, --j) {
            char t = line[i];
            line[i] = line[j];
            line[j] = t;
        }

        // Добавляем перенос строки для файла
        strcat(line, "\n");
        write(fd_file, line, strlen(line));
    }

    close(fd_file);
    return 0;
}