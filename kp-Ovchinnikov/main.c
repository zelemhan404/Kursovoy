/**
 * @file main.c
 * @brief Система мониторинга давления в реакторе: главное меню.
 */
#ifdef _MSC_VER
#define _CRT_SECURE_NO_WARNINGS
#endif
#include <stdio.h>
#include <stdlib.h>
#include <locale.h>
#include <string.h>
#include "calculations.h"
#include "file_processing.h"

/* Печатает главное меню с текущими настройками. */
static void print_menu(const ControlParams *p)
{
    puts("\n=== Система мониторинга давления в реакторе ===");
    puts("1 - одиночный расчёт Q и контроль состояния");
    puts("2 - потоковая обработка файла + статистика интервала");
    printf("3 - настройки контроля (сейчас Q0=%.2f, порог=%.2f%%)\n",
           p->q0, p->threshold_pct);
    puts("0 - выход");
    printf("Выберите режим: ");
    fflush(stdout);
}

/* Режим 1: ввод X, расчёт Q, контроль, вывод. */
static void run_single(const ControlParams *p)
{
    char          prompt[64];
    double        x, q;
    ControlResult r;

    snprintf(prompt, sizeof prompt, "Введите X (давление в барах, %.0f..%.0f): ",
             X_MIN, X_MAX);
    if (read_number(prompt, &x) != 0) {
        fprintf(stderr, "Некорректный ввод X.\n");
        return;
    }
    if (compute_q(x, &q) != 0) return;
    r = control(q, p);
    print_measurement(x, q, &r);
}

/* Режим 2: ввод имени файла, интервала и окна, потоковая обработка. */
static void run_stream(const ControlParams *p)
{
    char   filename[256];
    char   buf[32];
    double q_low, q_high;
    long   w;
    char  *end;

    printf("Имя файла (Enter - %s, \"-\" - стандартный ввод): ", DEFAULT_FILE);
    fflush(stdout);
    if (!fgets(filename, sizeof filename, stdin)) return;
    filename[strcspn(filename, "\r\n")] = '\0';
    if (filename[0] == '\0') strcpy(filename, DEFAULT_FILE);

    if (read_number("Нижняя граница интервала Q: ", &q_low) != 0 ||
        read_number("Верхняя граница интервала Q: ", &q_high) != 0 ||
        q_high < q_low) {
        fprintf(stderr, "Интервал некорректен: требуется lower <= upper.\n");
        return;
    }

    printf("Размер FIFO-окна (0 - отключить, 1..%d): ", MAX_WINDOW);
    fflush(stdout);
    if (!fgets(buf, sizeof buf, stdin)) return;
    w = strtol(buf, &end, 10);
    if (end == buf || w < 0 || w > MAX_WINDOW) {
        fprintf(stderr, "Недопустимый размер FIFO.\n");
        return;
    }

    process_stream(filename, q_low, q_high, (size_t)w, p);
}

/* Режим 3: изменение Q0 и порога контроля. */
static void run_settings(ControlParams *p)
{
    double v;

    if (read_number("Новое Q0: ", &v) != 0) {
        fprintf(stderr, "Некорректное значение Q0, настройки не изменены.\n");
        return;
    }
    p->q0 = v;

    if (read_number("Порог предупреждения, % от Q0 (0..100]: ", &v) != 0 ||
        v <= 0.0 || v > 100.0) {
        fprintf(stderr, "Некорректный порог, оставлен %.2f%%.\n", p->threshold_pct);
        return;
    }
    p->threshold_pct = v;
}

int main(void)
{
    char          choice[32];
    ControlParams params = { Q0_DEFAULT, THRESHOLD_PCT_DEFAULT };

    setlocale(LC_ALL, "");
    setlocale(LC_NUMERIC, "C");   /* десятичная точка в strtod/printf */

    puts("Программа рассчитывает показатель Q по давлению X и контролирует состояние процесса.");

    for (;;) {
        print_menu(&params);
        if (!fgets(choice, sizeof choice, stdin)) break;

        if (choice[0] == '0')      break;
        else if (choice[0] == '1') run_single(&params);
        else if (choice[0] == '2') run_stream(&params);
        else if (choice[0] == '3') run_settings(&params);
        else fprintf(stderr, "Неизвестный режим. Выберите 0, 1, 2 или 3.\n");
    }

    puts("Работа завершена.");
    return 0;
}
