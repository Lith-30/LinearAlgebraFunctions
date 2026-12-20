#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include "array.h"
#include "perf/perf.h"
#include "matrix.h"


// Convert row and column into matrix array position
#define POS(m, r, c) ((m)->cols * (r) + (c))


typedef void (*Add)(void *, void *);
typedef void (*Mult)(void *, void *);
typedef void (*Sub)(void *, void *);
typedef void (*Div)(void *, void *);

typedef struct Matrix {
	uint64_t rows;		// Number of rows
	uint64_t cols;		// Number of cols
	// function pointers for elementwise operations
	Add add;
	Mult mult;
	void *zero;		// Define the zero value for the type that you are using
	
	Array *mat;		// Matrix 
} Matrix;

static inline bool InsideBoundsMatrix_(Matrix *m, uint64_t row, uint64_t col) {
	return (row < m->rows && col < m->cols);
}

Matrix *NewMatrix(uint64_t row, uint64_t col, size_t elem_size, Add add, Mult mult, void *zero) {
	if (row <= 0 || col <= 0) return NULL;

	Matrix *m = malloc(sizeof(Matrix));
	m->mat = NewArray(row * col, elem_size);
	if (!m->mat) return NULL;
	m->rows = row;
	m->cols = col;
	m->add = add;
	m->mult = mult;
	m->zero = malloc(elem_size);

	memcpy(m->zero, zero, elem_size);
	size_t mat_len = elem_size * row * col;
	// set all values to zero
	FillArray(m->mat, m->zero);

	return m;
}

bool DeleteMatrix(Matrix *m) {
	free(m);

	return true;
}

uint64_t GetElemSizeMatrix(Matrix *m) {
	return GetElemSizeArray(m->mat);
}

void *GetMatrix(Matrix *m, uint64_t row, uint64_t col) {
	if (!InsideBoundsMatrix_(m, row, col)) return 0;
	return GetArray(m->mat, POS(m, row, col));
}

bool ReplaceMatrix(Matrix *m, uint64_t row, uint64_t col, void *val) {
	if (!m) return false;
	return ReplaceArray(m->mat, POS(m, row, col), val);
}

/*
	Add should be a + operator for the matrix elements, up to user definition.
	Add is done inplace with the first parameter storing the result
	e.g. add function for uint8_t
	void add(void *l, void *r) {
		*((uint8_t *)l) = *((uint8_t *)l) + *((uint8_t *)r)
	}
*/
bool AddMatrix(Matrix *m1, Matrix *m2) {
	// Done inplace into matrix m1.
	if (m1->rows != m2->rows || m1->cols != m2->cols || GetElemSizeMatrix(m1) != GetElemSizeMatrix(m2)) return false;
	for (int r = 0; r < m1->rows; ++r) {
		for (int c = 0; c < m1->cols; ++c) {
			m1->add(GetMatrix(m1, r, c), GetMatrix(m2, r, c));
		}
	}
	return true;
}

Matrix *MultiplyMatrix(Matrix *m1, Matrix *m2) {
	if (m1->rows != m2->rows || m1->cols != m2->rows || GetElemSizeMatrix(m1) != GetElemSizeMatrix(m2)) return NULL;
	Matrix *res = NewMatrix(m2->cols, m1->rows, GetElemSizeMatrix(m1), m1->add, m1->mult, m1->zero);
	printf("rows %d\n", res->cols);	

	// initalise a zero sum
	void *sum = malloc(GetElemSizeMatrix(m1));
	memcpy(res, m1->zero, GetElemSizeMatrix(m1));
	void *tmp = malloc(GetElemSizeMatrix(m1));
	for (int c = 0; c < m2->cols; ++c) {
		for (int r = 0; r < m1->rows; ++r) {
			for (int e = 0; e < m1->cols; ++e) {
				memcpy(tmp, GetMatrix(m1, r, e), GetElemSizeMatrix(m1));
				m1->mult(tmp, GetMatrix(m2, e, c));
				m1->add(sum, tmp);
			}
			ReplaceMatrix(res, r, c, sum);
			memcpy(sum, m1->zero, GetElemSizeMatrix(m1));
		}
	}
	free(sum);
	free(tmp);
	return res;
}

void PrintMatrix(Matrix *m, char *delim) {
	printf("%d, %d\n", m->rows, m->cols);
	for (int i = 0; i < m->rows; ++i) {
		for (int j = 0; j < m->cols; ++j) {
			printf(delim, *(uint8_t*)GetMatrix(m, i, j));
			printf(" ");
		}
		printf("\n");
	}

}
