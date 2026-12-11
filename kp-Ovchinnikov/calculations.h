/**
 * @file calculations.h
 * @brief Расчёт показателя Q(X), контроль состояния процесса и потоковая статистика.
 */
#ifndef CALCULATIONS_H
#define CALCULATIONS_H

#define X_MIN                 1.0   /**< Нижняя граница давления X, бар */
#define X_MAX                 6.0   /**< Верхняя граница давления X, бар */
#define Q0_DEFAULT           50.0   /**< Номинальное значение Q (по умолчанию) */
#define THRESHOLD_PCT_DEFAULT 3.0   /**< Порог предупреждения, % от Q0 (по умолчанию) */

/** @brief Состояние процесса. */
typedef enum {
    STATE_NORMAL = 0,  /**< отклонение в пределах первого порога */
    STATE_WARNING,     /**< отклонение между первым и вторым порогом */
    STATE_ALARM        /**< отклонение больше второго порога */
} State;

/** @brief Настраиваемые параметры контроля (задаются из меню). */
typedef struct {
    double q0;             /**< номинальное значение Q */
    double threshold_pct;  /**< порог предупреждения в % от q0; порог тревоги вдвое больше */
} ControlParams;

/** @brief Результат контроля: состояние и данные о причине перехода. */
typedef struct {
    State  state;      /**< итоговое состояние */
    double deviation;  /**< |Q - Q0| */
    double limit1;     /**< порог предупреждения */
    double limit2;     /**< порог тревоги */
} ControlResult;

/** @brief Накопитель потоковой статистики (алгоритм Уэлфорда), выборка не хранится. */
typedef struct {
    long   n;     /**< число учтённых значений */
    double mean;  /**< текущее среднее */
    double m2;    /**< сумма квадратов отклонений от среднего */
} Stats;

/**
 * @brief Вычисляет показатель Q по значению давления X.
 * @param x  входное давление, бар (допустимо X_MIN..X_MAX)
 * @param q  [out] вычисленное значение Q
 * @return 0 при успехе, -1 если X вне диапазона или формула не определена
 */
int compute_q(double x, double *q);

/**
 * @brief Определяет состояние процесса по отклонению Q от Q0.
 * @param q  значение показателя
 * @param p  параметры контроля (Q0 и порог)
 * @return состояние и величины, объясняющие причину перехода
 */
ControlResult control(double q, const ControlParams *p);

/**
 * @brief Печатает одно измерение: X, Q, состояние и причину (в stdout).
 * @param x  давление, бар
 * @param q  показатель Q
 * @param r  результат контроля
 */
void print_measurement(double x, double q, const ControlResult *r);

/**
 * @brief Обнуляет накопитель статистики.
 * @param st  накопитель
 */
void stats_init(Stats *st);

/**
 * @brief Добавляет очередное значение в статистику (на лету, без массива).
 * @param st     накопитель
 * @param value  новое значение
 */
void stats_add(Stats *st, double value);

/**
 * @brief Возвращает среднее и среднеквадратическое отклонение.
 * @param st      накопитель
 * @param mean    [out] среднее
 * @param stddev  [out] СКО (по генеральной совокупности, деление на n)
 * @return 0 при успехе, -1 если значений нет
 */
int stats_result(const Stats *st, double *mean, double *stddev);

#endif /* CALCULATIONS_H */
