#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include "array.h"
#include "perf/perf.h"


typedef void (*Add)(void *, void *);        // returns left + right in left
typedef void (*Mult)(void *, void *);       // returns left * right in left
typedef void (*Sub)(void *, void *);        // returns right - left in left
typedef void (*Div)(void *, void *);        // returns left / right in left
typedef bool (*Less)(void *, void *);       // returns left < right
typedef bool (*Greater)(void *, void *);    // returns left > right
typedef struct Matrix Matrix;

Matrix *NewMatrix(uint64_t row, uint64_t col, size_t elem_size, Add add, Mult mult, Sub sub, Div div, Less less, Greater greater, void *zero);

bool DeleteMatrix(Matrix *m);

void *GetMatrix(Matrix *m, uint64_t row, uint64_t col);

bool ReplaceMatrix(Matrix *m, uint64_t row, uint64_t col, void *val);

bool AddMatrix(Matrix *m1, Matrix *m2);

Matrix *MultiplyMatrix(Matrix *m1, Matrix *m2);

void PrintMatrix(Matrix *m, char *delim);

uint64_t GetElemSizeMatrix(Matrix *m);

bool RowReduce(Matrix *m, Matrix *reduced);

bool RowReduceInplace(Matrix *m);

bool ReducedRowEchelon(Matrix *m);

bool CopyMatrix(Matrix *src, Matrix *dst);

bool RowOp(Matrix *m1, Matrix *m2, uint64_t r1, uint64_t r2, void *s);

bool ColOp(Matrix *m1, Matrix *m2, uint64_t c1, uint64_t c2, void *s);

bool SwapRow(Matrix *m, uint64_t r1, uint64_t r2);

bool CopyMatrix(Matrix *src, Matrix *dst);