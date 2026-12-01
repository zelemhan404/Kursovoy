#ifndef CALCULATIONS_H
#define CALCULATIONS_H

#include <math.h>

typedef enum {
    STATE_NORMAL,
    STATE_WARNING,
    STATE_ALARM
} State;

#define Q0            50.00
#define THRESHOLD_PCT 3.0
#define X_MIN         1.0
#define X_MAX         6.0

int  compute_q(double x, double *q);
State control(double q);
void  print_measurement(double x, double q, State s);
void  compute_statistics(const double *q_array, int start, int end,
                         double *mean, double *stddev);

#endif