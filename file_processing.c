#include "file_processing.h"
#include "calculations.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int read_x(double *x)
{
    char buf[64];
    printf("Введите X (давление в барах, 1..6): ");
    if (!fgets(buf, sizeof(buf), stdin)) return -1;
    char *end;
    *x = strtod(buf, &end);
    if (end == buf) return -1;
    return 0;
}

int read_number(const char *prompt, double *val)
{
    char buf[64];
    printf("%s", prompt);
    if (!fgets(buf, sizeof(buf), stdin)) return -1;
    char *end;
    *val = strtod(buf, &end);
    if (end == buf) return -1;
    return 0;
}

void process_stream(const char *filename, double q_low, double q_high, size_t w)
{
    FILE *f = fopen(filename, "r");
    if (!f) {
        fprintf(stderr, "Не удалось открыть файл: %s\n", filename);
        return;
    }

    double *fifo = NULL;
    size_t  fifo_count = 0;
    if (w > 0) {
        fifo = (double *)malloc(w * sizeof(double));
        if (!fifo) { fclose(f); fprintf(stderr, "Ошибка malloc\n"); return; }
    }

    double q_all[MAX_RECORDS];
    int    q_count = 0;
    char   line[256];
    int    line_num = 0;

    printf("\n--- Потоковая обработка файла: %s ---\n", filename);
    printf("Интервал контроля Q: [%.2f, %.2f], FIFO-окно: %zu\n\n",
           q_low, q_high, w);

    while (fgets(line, sizeof(line), f)) {
        line_num++;

        if (line[0] == '\n' || line[0] == '#') continue;

        char *end;
        double x = strtod(line, &end);
        if (end == line) {
            fprintf(stderr, "Строка %d: некорректное значение '%s'\n", line_num, line);
            continue;
        }

        double q;
        if (compute_q(x, &q) != 0) {
            fprintf(stderr, "Строка %d: ошибка вычисления Q при X=%.4f\n", line_num, x);
            continue;
        }

        State s = control(q);
        printf("[%03d]", line_num);
        print_measurement(x, q, s);

        if (q_count < MAX_RECORDS) q_all[q_count++] = q;

        if (w > 0 && fifo) {
            if (fifo_count < w) {
                fifo[fifo_count++] = q;
            } else {
                memmove(fifo, fifo + 1, (w - 1) * sizeof(double));
                fifo[w - 1] = q;
            }

            if (fifo_count == w) {
                int all_in = 1;
                for (size_t i = 0; i < w; i++) {
                    if (fifo[i] < q_low || fifo[i] > q_high) { all_in = 0; break; }
                }
                printf("       FIFO[%zu]: все в [%g,%g] -> %s\n",
                       w, q_low, q_high, all_in ? "ДА" : "НЕТ");
            }
        }
    }

    printf("\n--- Статистический анализ ---\n");
    if (q_count >= 25) {
        double mean, stddev;
        compute_statistics(q_all, 10, 24, &mean, &stddev);
        printf("Q[11..25] (N=15):\n");
        printf("  Среднее:                     %.4f\n", mean);
        printf("  Среднеквадратич. отклонение: %.4f\n", stddev);
    } else {
        printf("Недостаточно данных для Q[11..25] (нужно 25, получено %d)\n", q_count);
    }

    free(fifo);
    fclose(f);
}