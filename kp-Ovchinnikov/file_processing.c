/**
 * @file file_processing.c
 * @brief Реализация ввода с клавиатуры и потоковой обработки данных.
 */
#include "file_processing.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/** @brief Кольцевой буфер FIFO-окна фиксированного размера. */
typedef struct {
    double *buf;    /**< значения окна */
    size_t  cap;    /**< размер окна */
    size_t  count;  /**< сколько значений уже в окне */
    size_t  head;   /**< индекс самого старого значения */
} Fifo;

/* Выделяет память под окно размера cap; 0 при успехе. */
static int fifo_init(Fifo *f, size_t cap)
{
    f->buf = (double *)malloc(cap * sizeof(double));
    f->cap = cap;
    f->count = 0;
    f->head = 0;
    return f->buf ? 0 : -1;
}

/* Освобождает память окна. */
static void fifo_free(Fifo *f)
{
    free(f->buf);
    f->buf = NULL;
}

/* Добавляет значение; при заполненном окне вытесняет самое старое. */
static void fifo_push(Fifo *f, double v)
{
    f->buf[(f->head + f->count) % f->cap] = v;
    if (f->count < f->cap) f->count++;
    else                   f->head = (f->head + 1) % f->cap;
}

/* 1, если все значения окна лежат в [lo, hi]. */
static int fifo_all_in(const Fifo *f, double lo, double hi)
{
    size_t i;
    for (i = 0; i < f->count; i++)
        if (f->buf[i] < lo || f->buf[i] > hi) return 0;
    return 1;
}

/* Разбирает строку: 1 — число в *x, 0 — пустая/комментарий, -1 — ошибка. */
static int parse_line(const char *line, double *x)
{
    const char *p = line;
    char *end;

    while (isspace((unsigned char)*p)) p++;
    if (*p == '\0' || *p == '#') return 0;

    *x = strtod(p, &end);
    if (end == p) return -1;
    while (isspace((unsigned char)*end)) end++;
    if (*end != '\0' && *end != '#') return -1;
    return 1;
}

/* Печатает статистику интервала записей в stderr. */
static void print_statistics(const Stats *st, long records)
{
    double mean, stddev;

    fprintf(stderr, "\n--- Статистический анализ ---\n");
    if (records < STAT_LAST || stats_result(st, &mean, &stddev) != 0) {
        fprintf(stderr, "Недостаточно данных для Q[%d..%d] (нужно %d, получено %ld)\n",
                STAT_FIRST, STAT_LAST, STAT_LAST, records);
        return;
    }
    fprintf(stderr, "Q[%d..%d] (N=%ld):\n", STAT_FIRST, STAT_LAST, st->n);
    fprintf(stderr, "  Среднее:                     %.4f\n", mean);
    fprintf(stderr, "  Среднеквадратич. отклонение: %.4f\n", stddev);
}

int read_number(const char *prompt, double *val)
{
    char buf[64];
    char *end;

    printf("%s", prompt);
    fflush(stdout);
    if (!fgets(buf, sizeof buf, stdin)) return -1;

    *val = strtod(buf, &end);
    if (end == buf) return -1;
    while (isspace((unsigned char)*end)) end++;
    if (*end != '\0') return -1;   /* лишние символы после числа */
    return 0;
}

int process_stream(const char *filename, double q_low, double q_high,
                   size_t w, const ControlParams *p)
{
    FILE          *f;
    int            use_stdin;
    Fifo           fifo = { NULL, 0, 0, 0 };
    Stats          st;
    char           line[256];
    int            line_num = 0;
    long           records = 0;   /* число корректно обработанных записей */
    int            rc;
    double         x, q;
    ControlResult  r;

    use_stdin = (strcmp(filename, "-") == 0);
    f = use_stdin ? stdin : fopen(filename, "r");
    if (!f) {
        fprintf(stderr, "Не удалось открыть файл: %s\n", filename);
        return -1;
    }
    if (w > 0 && fifo_init(&fifo, w) != 0) {
        fprintf(stderr, "Ошибка выделения памяти под FIFO\n");
        if (!use_stdin) fclose(f);
        return -1;
    }
    stats_init(&st);

    fprintf(stderr, "\n--- Потоковая обработка: %s ---\n",
            use_stdin ? "стандартный поток ввода" : filename);
    fprintf(stderr, "Интервал контроля Q: [%.2f, %.2f], FIFO-окно: %lu, Q0=%.2f, порог=%.2f%%\n\n",
            q_low, q_high, (unsigned long)w, p->q0, p->threshold_pct);

    while (fgets(line, sizeof line, f)) {
        line_num++;
        line[strcspn(line, "\r\n")] = '\0';

        rc = parse_line(line, &x);
        if (rc == 0) continue;
        if (rc < 0) {
            fprintf(stderr, "Строка %d: некорректное значение '%s'\n", line_num, line);
            continue;
        }
        if (compute_q(x, &q) != 0) {
            fprintf(stderr, "Строка %d: ошибка вычисления Q при X=%.4f\n", line_num, x);
            continue;
        }

        records++;
        r = control(q, p);
        printf("[%03d]", line_num);
        print_measurement(x, q, &r);

        if (records >= STAT_FIRST && records <= STAT_LAST)
            stats_add(&st, q);

        if (w > 0) {
            fifo_push(&fifo, q);
            if (fifo.count == w)
                fprintf(stderr, "       FIFO[%lu]: все в [%g, %g] -> %s\n",
                        (unsigned long)w, q_low, q_high,
                        fifo_all_in(&fifo, q_low, q_high) ? "ДА" : "НЕТ");
        }
    }

    if (use_stdin) clearerr(stdin);   /* чтобы меню продолжило работу после EOF */
    else           fclose(f);
    fifo_free(&fifo);

    if (records == 0) {
        fprintf(stderr, "Файл не содержит записей.\n");
        return -1;
    }
    print_statistics(&st, records);
    return 0;
}
