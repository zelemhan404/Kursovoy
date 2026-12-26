/**
 * @file main.c
 * @brief Система мониторинга давления в реакторе: меню и диалоги.
 */
#include <stdio.h>
#include <locale.h>
#include "calculations.h"
#include "file_processing.h"

/* Режим 1: ввод X, расчёт Q, контроль, вывод. */
static void run_single(const ControlParams *p)
{
    double        x, q;
    ControlResult r;

    if (read_number("Введите X (давление в барах, 1..6): ", &x) != 0) {
        fprintf(stderr, "Некорректный ввод X.\n");
        return;
    }
    if (compute_q(x, &q) != 0) return;
    r = control(q, p);
    print_measurement(x, q, &r);
}

/* Режим 2: диалог настройки потока и запуск обработки. */
static void run_stream(const ControlParams *p)
{
    char         filename[FILENAME_SIZE];
    WindowParams wp;
    double       w;

    read_filename(filename);

    if (read_number("Нижняя граница интервала Q: ", &wp.q_low) != 0 ||
        read_number("Верхняя граница интервала Q: ", &wp.q_high) != 0 ||
        !(wp.q_high >= wp.q_low)) {
        fprintf(stderr, "Интервал некорректен: требуется lower <= upper.\n");
        return;
    }
    if (read_number("Размер FIFO-окна (0 - отключить, 1..10): ", &w) != 0 ||
        !(w >= 0 && w <= MAX_WINDOW) || w != (int)w) {
        fprintf(stderr, "Недопустимый размер FIFO.\n");
        return;
    }
    wp.window = (int)w;

    process_stream(filename, p, &wp);
}

/* Режим 3: изменение Q0 и порога контроля. */
static void run_settings(ControlParams *p)
{
    double v;

    if (read_number("Новое Q0: ", &v) != 0 || v != v) {
        fprintf(stderr, "Некорректное значение Q0, настройки не изменены.\n");
        return;
    }
    p->q0 = v;

    if (read_number("Порог предупреждения, % от Q0 (0..100]: ", &v) != 0 ||
        !(v > 0.0 && v <= 100.0)) {
        fprintf(stderr, "Некорректный порог, оставлен %.2f%%.\n", p->threshold_pct);
        return;
    }
    p->threshold_pct = v;
}

int main(void)
{
    char          choice;
    ControlParams params = { Q0_DEFAULT, THRESHOLD_PCT_DEFAULT };

#ifdef _MSC_VER
    setlocale(LC_CTYPE, ".UTF-8");   /* русский текст в консоли Windows */
#endif

    puts("Программа рассчитывает показатель Q по давлению X и контролирует состояние процесса.");

    for (;;) {
        puts("\n=== Система мониторинга давления в реакторе ===");
        puts("1 - одиночный расчёт Q и контроль состояния");
        puts("2 - потоковая обработка файла + статистика интервала");
        printf("3 - настройки контроля (сейчас Q0=%.2f, порог=%.2f%%)\n",
               params.q0, params.threshold_pct);
        puts("0 - выход");
        printf("Выберите режим: ");
        fflush(stdout);

        if (scanf(" %c", &choice) != 1) break;
        if (!finish_line()) choice = '?';
        if (choice == '0') break;

        switch (choice) {
        case '1': run_single(&params);   break;
        case '2': run_stream(&params);   break;
        case '3': run_settings(&params); break;
        default:  fprintf(stderr, "Неизвестный режим. Выберите 0, 1, 2 или 3.\n");
        }
    }

    puts("Работа завершена.");
    return 0;
}
