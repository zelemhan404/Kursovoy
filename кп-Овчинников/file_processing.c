/**
 * @file file_processing.c
 * @brief Реализация ввода с клавиатуры и потоковой обработки данных.
 */
#include "file_processing.h"
#include <math.h>
#include <string.h>

int finish_line(void)
{
    int c;
    int clean = 1;

    while ((c = getchar()) != '\n' && c != EOF)
        if (c != ' ' && c != '\t' && c != '\r') clean = 0;
    return clean;
}

int read_number(const char *prompt, double *val)
{
    int ok;

    printf("%s", prompt);
    fflush(stdout);
    ok = (scanf("%lf", val) == 1);
    if (!finish_line()) ok = 0;   /* лишние символы после числа */
    return ok ? 0 : -1;
}

void read_filename(char name[])
{
    printf("Имя файла (Enter - %s, \"-\" - стандартный ввод): ", DEFAULT_FILE);
    fflush(stdout);
    /* ширина 255 = FILENAME_SIZE - 1 */
    if (scanf("%255[^\n]", name) != 1)
        strcpy(name, DEFAULT_FILE);
    finish_line();
}

void process_record(double x, const ControlParams *p,
                    const WindowParams *wp, StreamState *s)
{
    double        q;
    ControlResult r;

    if (compute_q(x, &q) != 0) return;

    s->records++;
    r = control(q, p);
    printf("[%03ld]", s->records);
    print_measurement(x, q, &r);

    if (s->records >= STAT_FIRST && s->records <= STAT_LAST)
        stats_add(&s->stats, q);

    if (wp->window > 0) {
        /* все W последних значений в интервале <=> серия попаданий не короче W */
        if (q >= wp->q_low && q <= wp->q_high) s->streak++;
        else                                   s->streak = 0;

        if (s->records >= wp->window)
            fprintf(stderr, "       FIFO[%d]: все в [%g, %g] -> %s\n",
                    wp->window, wp->q_low, wp->q_high,
                    s->streak >= wp->window ? "ДА" : "НЕТ");
    }
}

void read_records(FILE *f, const ControlParams *p,
                  const WindowParams *wp, StreamState *s)
{
    double x;
    int    rc, c;

    while ((rc = fscanf(f, "%lf", &x)) != EOF) {
        if (rc == 1) {
            c = fgetc(f);
            if (c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == EOF) {
                process_record(x, p, wp, s);
                continue;
            }
        }
        fprintf(stderr, "Некорректное значение после записи %ld, строка пропущена\n",
                s->records);
        while ((c = fgetc(f)) != '\n' && c != EOF)
            ;
    }
}

void print_statistics(const StreamState *s)
{
    if (s->records < STAT_LAST) {
        fprintf(stderr, "Недостаточно данных для Q[%d..%d] (нужно %d, получено %ld)\n",
                STAT_FIRST, STAT_LAST, STAT_LAST, s->records);
        return;
    }
    fprintf(stderr, "\n--- Статистический анализ ---\n");
    fprintf(stderr, "Q[%d..%d] (N=%ld):\n", STAT_FIRST, STAT_LAST, s->stats.n);
    fprintf(stderr, "  Среднее:                     %.4f\n", s->stats.mean);
    fprintf(stderr, "  Среднеквадратич. отклонение: %.4f\n",
            sqrt(s->stats.m2 / s->stats.n));
}

int process_stream(const char *filename, const ControlParams *p,
                   const WindowParams *wp)
{
    int         use_stdin = (strcmp(filename, "-") == 0);
    FILE       *f = use_stdin ? stdin : fopen(filename, "r");
    StreamState s = { { 0, 0.0, 0.0 }, 0, 0 };

    if (!f) {
        fprintf(stderr, "Не удалось открыть файл: %s\n", filename);
        return -1;
    }
    fprintf(stderr, "\n--- Потоковая обработка: %s ---\n",
            use_stdin ? "стандартный поток ввода" : filename);
    fprintf(stderr, "Интервал Q: [%.2f, %.2f], FIFO-окно: %d, Q0=%.2f, порог=%.2f%%\n\n",
            wp->q_low, wp->q_high, wp->window, p->q0, p->threshold_pct);

    read_records(f, p, wp, &s);

    if (use_stdin) clearerr(stdin);   /* чтобы меню работало после EOF */
    else           fclose(f);

    if (s.records == 0) {
        fprintf(stderr, "Файл не содержит записей.\n");
        return -1;
    }
    print_statistics(&s);
    return 0;
}
