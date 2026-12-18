#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include "array.h"
#include "perf/perf.h"
#include "matrix.h"

int maint(void) {
	Timer *t = NewTimer("Insert Timer");
	Array *a = NewArray(0, sizeof(uint8_t));
	
	int num = 10000;
	// Lap(t);
	for (int i = 0; i < num; ++i) {
		// printf("insert %d\n", i);
		AppendArray(a, &i);
		// Lap(t);
	}
	// Lap(t);
	for (int i = 0; i < num; ++i) {;
		// printf("Array at %d = %d\n", i, *((int *)GetArray(a, i)));
		GetArray(a, i);
		// Lap(t);
	}
	
	bool real = false;
	Lap(t);
	for (int i = 0; i < num; ++i) {
		int v = num - i;
		ReplaceArray(a, i, &v);
		// Lap(t);
	}
	Lap(t);
	if (real) printf("Hello World\n");
	// for (int i = 0; i < num; ++i) {;
	// 	printf("Array at %d = %d\n", i, *((int *)GetArray(a, i)));
	// 	// Get(a, i);
	// 	// Lap(t);
	// }
	
	DeleteArray(a);
	DeleteTimer(t);
	
	return 0;
}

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
	void *zero;			// Define the zero value for the type that you are using
	
	Array mat[];			// Matrix 
} Matrix;

static inline bool InsideBoundsMatrix_(Matrix *m, uint64_t row, uint64_t col) {
	return (row < m->rows && col < m->cols);
}

Matrix *NewMatrix(uint64_t row, uint64_t col, size_t elem_size, Add add, Mult mult, void *zero) {
	if (row <= 0 || col <= 0) return NULL;

	Matrix *m = malloc(sizeof(Matrix) + (mat_len * elem_size));
	m->rows = row;
	m->cols = col;
	m->add = add;
	m->mult = mult;
	m->zero = malloc(elem_size);
	m->mat->elem_size = elem_size;

	memcpy(m->zero, zero, elem_size);
	size_t mat_len = elem_size * row * col;
	char *data = m->mat->arr;
	memset(data, m->zero, mat_len);

	return m;
}

bool DeleteMatrix(Matrix *m) {
	free(m);

	return true;
}

void *GetMatrix(Matrix *m, uint64_t row, uint64_t col) {
	if (!InsideBoundsMatrix_(m, row, col)) return 0;
	return GetArray(m->mat, POS(m, row, col));
}

bool ReplaceMatrix(Matrix *m, uint64_t row, uint64_t col, void *val) {
	Array *r = *(Array **)GetArray(m->mat, row);
	if (!r) return 0;
	return ReplaceArray(r, col, val);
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
	if (m1->rows != m2->rows || m1->cols != m2->cols || m1->mat->elem_size != m2->elem_size) return false;
	for (int r = 0; r < m1->rows; ++r) {
		for (int c = 0; c < m1->cols; ++c) {
			m1->add(GetMatrix(m1, r, c), GetMatrix(m2, r, c));
		}
	}
	return true;
}

Matrix *MultiplyMatrix(Matrix *m1, Matrix *m2) {
	if (m1->rows != m2->rows || m1->cols != m2->rows || m1->mat->elem_size != m2->elem_size) return NULL;
	Matrix *res = NewMatrix(m2->cols, m1->rows, m1->mat->elem_size, m1->add, m1->mult, m1->zero);
	
	// initalise a zero sum
	void *sum = malloc(m1->mat->elem_size);
	memcpy(res, m1->zero, m1->mat->elem_size);
	void *tmp = malloc(m1->mat->elem_size);
	for (int c = 0; c < m2->cols; ++c) {
		for (int r = 0; r < m1->rows; ++r) {
			for (int e = 0; e < m1->cols; ++i) {
				memcpy(tmp, GetMatrix(m1, r, e), m1->mat->elem_size);
				m1->mult(tmp, GetMatrix(m2, e, c));
				m1->add(sum, tmp);
			}
			ReplaceMatrix(res, r, c, sum);
			memcpy(sum, m1->zero, m1->mat->elem_size);
		}
	}
	free(sum);
	free(tmp);
	return res;
}

void PrintMatrix(Matrix *m, char *delim) {
	for (int i = 0; i < m->rows; ++i) {
		for (int j = 0; j < m->cols; ++j) {
			printf(delim, *(uint8_t*)GetMatrix(m, i, j));
			printf(" ");
		}
		printf("\n");
	}

}
