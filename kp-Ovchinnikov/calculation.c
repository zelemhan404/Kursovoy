#include "calculations.h"
#include <stdio.h>
#include <math.h>

int compute_q(double x, double *q)
{
    if (x < X_MIN || x > X_MAX) {
        fprintf(stderr, "Ошибка: X=%.4f вне допустимого диапазона [%.1f, %.1f]\n",
                x, X_MIN, X_MAX);
        return -1;
    }

    if (x < 2.2) {
        double arg = x - 2.2 + 1.0;
        *q = 5.0 * sqrt(arg) + 5.0;
    } else if (x <= 4.2) {
        *q = 2.0 * (x - 3.2) + 50.0;
    } else {
        double arg = x - 4.2 + 2.0;
        if (arg <= 0.0) {
            fprintf(stderr, "Ошибка: логарифм неположительного числа при X=%.4f\n", x);
            return -1;
        }
        *q = 4.0 * log(arg) + 60.0;
    }
    return 0;
}

State control(double q)
{
    double deviation  = fabs(q - Q0);
    double threshold1 = Q0 * THRESHOLD_PCT / 100.0;
    double threshold2 = 2.0 * threshold1;

    if (deviation <= threshold1)      return STATE_NORMAL;
    else if (deviation <= threshold2) return STATE_WARNING;
    else                              return STATE_ALARM;
}

void print_measurement(double x, double q, State s)
{
    static const char *names[] = { "НОРМА", "ПРЕДУПРЕЖДЕНИЕ", "ТРЕВОГА" };
    printf("  X = %7.2f бар  |  Q = %8.2f  |  Состояние: %s\n", x, q, names[s]);
}

void compute_statistics(const double *q_array, int start, int end,
                        double *mean, double *stddev)
{
    int n = end - start + 1;
    if (n <= 0) { *mean = *stddev = 0.0; return; }

    double sum = 0.0;
    for (int i = start; i <= end; i++) sum += q_array[i];
    *mean = sum / n;

    double sum_sq = 0.0;
    for (int i = start; i <= end; i++) {
        double d = q_array[i] - *mean;
        sum_sq += d * d;
    }
    *stddev = sqrt(sum_sq / n);
}