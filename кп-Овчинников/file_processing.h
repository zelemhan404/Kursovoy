/**
 * @file file_processing.h
 * @brief Ввод с клавиатуры и потоковая обработка файла / stdin.
 */
#ifndef FILE_PROCESSING_H
#define FILE_PROCESSING_H

#include <stdio.h>
#include "calculations.h"

#define DEFAULT_FILE  "data.txt"  /**< файл, если имя не введено */
#define FILENAME_SIZE 256         /**< размер строки с именем файла */
#define MAX_WINDOW    10          /**< максимальный размер FIFO-окна */
#define STAT_FIRST    11          /**< первая запись для статистики (по заданию) */
#define STAT_LAST     25          /**< последняя запись для статистики (по заданию) */

/** @brief Настройки контроля интервала Q в скользящем окне. */
typedef struct {
    double q_low;   /**< нижняя граница интервала Q */
    double q_high;  /**< верхняя граница интервала Q */
    int    window;  /**< размер FIFO-окна (0 - отключено) */
} WindowParams;

/** @brief Накопленное состояние потока (сами значения не хранятся). */
typedef struct {
    Stats stats;    /**< статистика по записям STAT_FIRST..STAT_LAST */
    long  records;  /**< число обработанных записей */
    long  streak;   /**< сколько значений Q подряд попало в интервал */
} StreamState;

/**
 * @brief Дочитывает текущую строку stdin до конца.
 * @return 1, если в остатке были только пробелы, иначе 0
 */
int finish_line(void);

/**
 * @brief Выводит приглашение и читает одно число.
 * @param prompt  текст приглашения
 * @param val     [out] прочитанное число
 * @return 0 при успехе, -1 при некорректном вводе
 */
int read_number(const char *prompt, double *val);

/**
 * @brief Читает имя файла; при пустой строке подставляет DEFAULT_FILE.
 * @param name  [out] массив символов размером FILENAME_SIZE
 */
void read_filename(char name[]);

/**
 * @brief Обрабатывает одно измерение: Q, контроль, вывод, статистика, окно.
 * @param x   давление, бар
 * @param p   параметры контроля
 * @param wp  параметры окна
 * @param s   [in,out] состояние потока
 */
void process_record(double x, const ControlParams *p,
                    const WindowParams *wp, StreamState *s);

/**
 * @brief Читает числа из открытого потока до конца и обрабатывает по одному.
 * @param f   открытый поток
 * @param p   параметры контроля
 * @param wp  параметры окна
 * @param s   [in,out] состояние потока
 */
void read_records(FILE *f, const ControlParams *p,
                  const WindowParams *wp, StreamState *s);

/**
 * @brief Печатает в stderr среднее и СКО по записям STAT_FIRST..STAT_LAST.
 * @param s  состояние потока после обработки
 */
void print_statistics(const StreamState *s);

/**
 * @brief Открывает источник, запускает обработку и выводит итог.
 * @param filename  имя файла; "-" означает стандартный ввод
 * @param p         параметры контроля
 * @param wp        параметры окна
 * @return 0 при успехе, -1 если источник не открыт или записей нет
 */
int process_stream(const char *filename, const ControlParams *p,
                   const WindowParams *wp);

#endif /* FILE_PROCESSING_H */
