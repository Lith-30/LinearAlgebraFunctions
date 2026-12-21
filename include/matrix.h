#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include "array.h"
#include "perf/perf.h"


typedef void (*Add)(void *, void *);
typedef void (*Mult)(void *, void *);
typedef void (*Sub)(void *, void *);
typedef void (*Div)(void *, void *);
typedef struct Matrix Matrix;

Matrix *NewMatrix(uint64_t row, uint64_t col, size_t elem_size, Add add, Mult mult, Sub sub, Div div, void *zero);

bool DeleteMatrix(Matrix *m);

void *GetMatrix(Matrix *m, uint64_t row, uint64_t col);

bool ReplaceMatrix(Matrix *m, uint64_t row, uint64_t col, void *val);

bool AddMatrix(Matrix *m1, Matrix *m2);

Matrix *MultiplyMatrix(Matrix *m1, Matrix *m2);

void PrintMatrix(Matrix *m, char *delim);

uint64_t GetElemSizeMatrix(Matrix *m);
