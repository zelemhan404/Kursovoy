#ifndef FILE_PROCESSING_H
#define FILE_PROCESSING_H

#include <stddef.h>

#define DEFAULT_FILE "data.txt"
#define MAX_WINDOW   100
#define MAX_RECORDS  1000

int  read_x(double *x);
int  read_number(const char *prompt, double *val);
void process_stream(const char *filename, double q_low, double q_high, size_t w);

#endif