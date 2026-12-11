/**
 * @file calculations.c
 * @brief Реализация расчёта Q(X), контроля состояния и потоковой статистики.
 */
#include "calculations.h"
#include <stdio.h>
#include <math.h>

/* Кусочная функция Q(X); три участка: корень, линейный, логарифм. */
int compute_q(double x, double *q)
{
    double arg;

    if (x < X_MIN || x > X_MAX) {
        fprintf(stderr, "Ошибка: X=%.4f вне допустимого диапазона [%.1f, %.1f]\n",
                x, X_MIN, X_MAX);
        return -1;
    }

    if (x < 2.2) {
        arg = x - 2.2 + 1.0;
        if (arg < 0.0) {
            fprintf(stderr, "Ошибка: корень из отрицательного числа при X=%.4f\n", x);
            return -1;
        }
        *q = 5.0 * sqrt(arg) + 5.0;
    } else if (x <= 4.2) {
        *q = 2.0 * (x - 3.2) + 50.0;
    } else {
        arg = x - 4.2 + 2.0;
        if (arg <= 0.0) {
            fprintf(stderr, "Ошибка: логарифм неположительного числа при X=%.4f\n", x);
            return -1;
        }
        *q = 4.0 * log(arg) + 60.0;
    }
    return 0;
}

/* Сравнивает |Q-Q0| с двумя порогами и запоминает их для вывода причины. */
ControlResult control(double q, const ControlParams *p)
{
    ControlResult r;

    r.deviation = fabs(q - p->q0);
    r.limit1    = fabs(p->q0) * p->threshold_pct / 100.0;
    r.limit2    = 2.0 * r.limit1;

    if (r.deviation <= r.limit1)      r.state = STATE_NORMAL;
    else if (r.deviation <= r.limit2) r.state = STATE_WARNING;
    else                              r.state = STATE_ALARM;
    return r;
}

/* Печать измерения с причиной перехода в состояние. */
void print_measurement(double x, double q, const ControlResult *r)
{
    printf("  X = %6.2f бар | Q = %8.2f | ", x, q);
    switch (r->state) {
    case STATE_NORMAL:
        printf("НОРМА (|Q-Q0|=%.2f <= %.2f)\n", r->deviation, r->limit1);
        break;
    case STATE_WARNING:
        printf("ПРЕДУПРЕЖДЕНИЕ (%.2f < |Q-Q0|=%.2f <= %.2f)\n",
               r->limit1, r->deviation, r->limit2);
        break;
    default:
        printf("ТРЕВОГА (|Q-Q0|=%.2f > %.2f)\n", r->deviation, r->limit2);
        break;
    }
}

void stats_init(Stats *st)
{
    st->n = 0;
    st->mean = 0.0;
    st->m2 = 0.0;
}

/* Алгоритм Уэлфорда: численно устойчив и не требует хранения значений. */
void stats_add(Stats *st, double value)
{
    double delta;

    st->n++;
    delta = value - st->mean;
    st->mean += delta / st->n;
    st->m2 += delta * (value - st->mean);
}

int stats_result(const Stats *st, double *mean, double *stddev)
{
    if (st->n <= 0) {
        *mean = *stddev = 0.0;
        return -1;
    }
    *mean = st->mean;
    *stddev = sqrt(st->m2 / st->n);
    return 0;
}
