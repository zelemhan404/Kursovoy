/**
 * @file file_processing.h
 * @brief Ввод чисел с клавиатуры и потоковая обработка файла / stdin.
 */
#ifndef FILE_PROCESSING_H
#define FILE_PROCESSING_H

#include <stddef.h>
#include "calculations.h"

#define DEFAULT_FILE "data.txt"  /**< файл, если имя не введено */
#define MAX_WINDOW   10          /**< максимальный размер FIFO-окна */
#define STAT_FIRST   11          /**< первая запись для статистики (с 1) */
#define STAT_LAST    25          /**< последняя запись для статистики (с 1) */

/**
 * @brief Выводит приглашение и читает одно число из stdin.
 * @param prompt  текст приглашения
 * @param val     [out] прочитанное число
 * @return 0 при успехе, -1 при ошибке ввода или некорректном числе
 */
int read_number(const char *prompt, double *val);

/**
 * @brief Потоково обрабатывает записи: X -> Q -> контроль -> вывод -> следующая.
 *
 * Значения не накапливаются: статистика по записям STAT_FIRST..STAT_LAST
 * считается на лету. Служебный вывод (FIFO, статистика, ошибки) идёт в stderr.
 *
 * @param filename  имя файла; "-" означает стандартный поток ввода
 * @param q_low     нижняя граница интервала контроля Q
 * @param q_high    верхняя граница интервала контроля Q
 * @param w         размер FIFO-окна (0 — окно отключено)
 * @param p         параметры контроля
 * @return 0 при успехе, -1 если источник не открыт или в нём нет записей
 */
int process_stream(const char *filename, double q_low, double q_high,
                   size_t w, const ControlParams *p);

#endif /* FILE_PROCESSING_H */
