#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <locale.h>
#include <string.h>
#include "calculations.h"
#include "file_processing.h"

int main(void)
{
    char    choice[32];
    char    filename[256];
    double  x, q, q_low, q_high;
    long    w;
    State   s;

    setlocale(LC_ALL, "");

    for (;;) {
        puts("\n=== Система мониторинга давления в реакторе ===");
        puts("1 - одиночный расчёт Q и контроль состояния");
        puts("2 - потоковая обработка файла + статистика интервала");
        puts("0 - выход");
        printf("Выберите режим: ");

        if (!fgets(choice, sizeof choice, stdin)) break;

        if (choice[0] == '0') break;

        if (choice[0] == '1') {
            if (read_x(&x) == 0 && compute_q(x, &q) == 0) {
                s = control(q);
                print_measurement(x, q, s);
            }
        }
        else if (choice[0] == '2') {
            printf("Имя файла (например %s): ", DEFAULT_FILE);
            if (!fgets(filename, sizeof filename, stdin)) continue;
            filename[strcspn(filename, "\r\n")] = 0;
            if (filename[0] == '\0') {
                puts("Имя файла пустое.");
                continue;
            }

            if (!read_number("Нижняя граница интервала Q: ", &q_low) ||
                !read_number("Верхняя граница интервала Q: ", &q_high) ||
                q_high < q_low) {
                puts("Интервал некорректен: требуется lower <= upper.");
                continue;
            }

            printf("Размер FIFO-окна (0 - отключить, 1..%d): ", MAX_WINDOW);
            if (!fgets(choice, sizeof choice, stdin)) continue;
            w = strtol(choice, NULL, 10);
            if (w < 0 || w > MAX_WINDOW) {
                puts("Недопустимый размер FIFO.");
                continue;
            }

            process_stream(filename, q_low, q_high, (size_t)w);
        }
        else {
            puts("Неизвестный режим. Выберите 0, 1 или 2.");
        }
    }

    puts("Работа завершена.");
    return 0;
}