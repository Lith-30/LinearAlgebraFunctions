#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include "array.h"
#include "perf/perf.h"
#include "matrix.h"

// define a matrix
// 	2d list
// 		nested array
// 			array
// 				resizable??
//

int main(void) {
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

typedef void (*Add)(void *, void *);		// result goes to leftmost input
typedef void (*Mult)(void *, void *);		// result goes to leftmost input
typedef void (*Div)(void *, void *); 		// result is left input divided by right stored in left
typedef void (*Sub)(void *, void *); 		// result is right input subtracted by left stored in left
typedef bool (*Less)(void *, void *); 		// true if left < right else false
typedef bool (*Greater)(void *, void *);	// true if left > right else false

typedef struct Matrix {
	uint64_t rows;		// Number of rows
	uint64_t cols;		// Number of cols
	uint64_t elem_size; // Size of element in bytes
	// function pointers for elementwise operations
	Add add;
	Mult mult;
	Div div;
	Sub sub;

	Less less;
	Greater greater;

	// TODO: Create assignment (=) and compare (==) functions

	void *zero;			// Define the zero value for the type that you are using
	Array *mat;			// Matrix array
} Matrix;

static inline bool InsideBoundsMatrix_(Matrix *m, uint64_t row, uint64_t col) {
	return (row < m->rows && col < m->cols);
}

static inline bool SameSystemMatrix_(Matrix *m1, Matrix *m2) {
	return 	m1->add == m2->add && 
		   	m1->mult == m2->mult &&
	  		m1->elem_size == m2->elem_size &&
			memcmp(m1->zero, m2->zero, m1->elem_size);
}

static inline bool SameSystemMatrixStrict_(Matrix *m1, Matrix *m2) {
	return m1 != NULL && m2 != NULL && m1->rows == m2->rows && m1->cols == m2->cols && SameSystemMatrix_(m1, m2);
}

Matrix *NewMatrix(uint64_t row, uint64_t col, size_t elem_size, Add add, Mult mult, Div div, Sub sub, void *zero) {
	if (row <= 0 || col <= 0) return NULL;

	Matrix *m = malloc(sizeof(Matrix));
	m->rows = row;
	m->cols = col;
	m->add = add;
	m->mult = mult;
	m->div = div;
	m->sub = sub;
	m->mat = NewArray(row, sizeof(Array *));
	m->zero = malloc(elem_size);
	m->elem_size = elem_size;

	memcpy(m->zero, zero, elem_size);
	for (int i = 0; i < row; i++) {
		AppendArray(m->mat, NewArray(col, elem_size));
	}
	return m;
}

bool ZeroMatrix(Matrix *m) {
	if (m == NULL) {
		return false;
	}	
	unsigned char *zero_parts = (unsigned char *)m->zero;
	size_t len = m->rows * m->cols * m->elem_size;
	
	

	free(zero_parts);
}

bool DeleteMatrix(Matrix *m) {
	for (int i = 0; i < m->rows; ++i) {
		DeleteArray(GetArray(m->mat, i));
 	}
	DeleteArray(m->mat);

	free(m);

	return true;
}

void *GetMatrix(Matrix *m, uint64_t row, uint64_t col) {
	Array *r = GetArray(m->mat, row);
	if (!r) return 0;
	return GetArray(r, col);
}

bool ReplaceMatrix(Matrix *m, uint64_t row, uint64_t col, void *val) {
	Array *r = GetArray(m->mat, row);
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
	if (m1->rows != m2->rows || m1->cols != m2->cols || m1->elem_size != m2->elem_size) return false;

	for (int r = 0; r < m1->rows; ++r) {
		for (int c = 0; c < m1->cols; ++c) {
			m1->add(GetMatrix(m1, r, c), GetMatrix(m2, r, c));
		}
	}
	return true;
}

Matrix *MultiplyMatrix(Matrix *m1, Matrix *m2) {
	if (m1->rows != m2->rows || m1->cols != m2->rows || m1->elem_size != m2->elem_size) return NULL;
	Matrix *res = NewMatrix(m2->cols, m1->rows, m1->elem_size, m1->add, m1->mult, m1->zero);
	
	// initalise a zero sum
	void *sum = malloc(m1->elem_size);
	memcpy(res, m1->zero, m1->elem_size);
	void *tmp = malloc(m1->elem_size);


	for (int n_c = 0; n_c < m1->cols; ++n_c) {
		for (int r = 0; r < m1->rows; ++r) {
			for (int c = 0; c < m2->cols; ++c) {
				// m1->mult(GetMatrix(m1, r, n_c), GetMatrix(m2, n_c, c));
				memcpy(tmp, GetMatrix(m1, r, n_c), m1->elem_size);
				m1->mult(tmp, GetMatrix(m2, n_c, c));
				m1->add(sum, tmp);
			}
			ReplaceMatrix(res, r, n_c, sum);
			memcpy(sum, m1->zero, m1->elem_size);
		}
	}
	free(sum);
	free(tmp);
	return res;
}

void PrintMatrix(Matrix *m, char *delim) {
	for (int i = 0; i < m->rows; ++i) {
		for (int j = 0; j < m->cols; ++j) {
			printf(delim, GetMatrix(m, i, j));
			printf(" ");
		}
		printf("\n");
	}
}

// Perform a row operation, with the result going into m2
// s is the constant that is used to to scale the row of m1
// m1 * s + m2
bool RowOp(Matrix *m1, Matrix *m2, uint64_t r1, uint64_t r2, void *s) {
	if (!SameSystemMatrixStrict_(m1, m2)) {
		return false;
	}

	void *z = malloc(m1->elem_size);
	for (int i = 0; i < m1->cols; ++i) {
		memcpy(z, GetMatrix(m1, r1, i), m1->elem_size);
		m1->mult(z, s);
		m1->add(GetMatrix(m2, r2, i), z);
	}
	free(z);

	return true; 
}

// Column operation similar to row operation
bool ColOp(Matrix *m1, Matrix *m2, uint64_t c1, uint64_t c2, void *s) {
	if (!SameSystemMatrixStrict_(m1, m2)) {
		return false;
	}

	void *z = malloc(m1->elem_size);
	for (int i = 0; i < m1->cols; ++i) {
		memcpy(z, GetMatrix(m1, i, c1), m1->elem_size);
		m1->mult(z, s);
		m1->add(GetMatrix(m2, i, c2), z);
	}
	free(z);

	return true; 
}

bool SwapRow(Matrix *m, uint64_t r1, uint64_t r2) {
	if (r1 >= m->rows || r2 >= m->rows) {
		printf("Rows %d and %d must be within number of rows %d.\n", r1, r2, m->rows);
		return false;
	}
	size_t row_size = m->elem_size * m->cols;
	void *row_copy = malloc(row_size);
	// cause rows should be contiguous
	memcpy(row_copy, GetMatrix(m, r1, 0), row_size);
	memcpy(GetMatrix(m, r1, 0), GetMatrix(m, r2, 0), row_size);
	memcpy(GetMatrix(m, r2, 0), row_copy, row_size);
	free(row_copy);

	return true;
}

bool CopyMatrix(Matrix *src, Matrix *dst) {
	if (src == NULL || dst == NULL) {
		return false;
	}

	if (!SameSystemMatrixStrict_(src, dst)) {
		return false;
	}

	ZeroMatrix(dst);

	return AddMatrix(dst, src);
}

bool RowReduceInplace(Matrix *m) {
	uint64_t iter = m->cols < m->rows ? m->cols : m->rows;
	void *pivot = malloc(m->elem_size);
	void *elem = malloc(m->elem_size);
	for (uint64_t i = 0; i < iter; ++i) {
		memcpy(pivot, GetMatrix(m, i, i), m->elem_size);
		if (!memcmp(elem, m->zero, m->elem_size)) {
			// find the smallest pivot element and swap it with the current one
			uint64_t min_row = i;
			void *min = NULL;
			for (uint64_t p = i + 1; p < iter; ++p) {
				if (min == NULL) {
					min = malloc(m->elem_size);
				} else if (m->less(GetMatrix(m, p, i), min)) {
					memcpy(min, GetMatrix(m, p, i), m->elem_size);
					min_row = p;
				}
			}

			if (min != NULL) {
				// swap row i and min_row
				SwapRow(m, i, min_row);
				free(min);
			} else {
				// skip this cause column is already in row echelon form.
				continue;
			}
		}
		for (uint64_t j = i; j < iter; ++j) {
			memcpy(elem, GetMatrix(m, j, i), m->elem_size);
			if (!memcmp(elem, m->zero, m->elem_size)) continue;
			m->div(elem, pivot);
			m->sub(elem, m->zero);
			// row reduce
			RowOp(m, m, i, j, elem);
		}
	}
	free(elem);
	free(pivot);
	return true;
}

bool RowReduce(Matrix *m, Matrix *reduced) {
	if (reduced == NULL) {
		return false;
	}

	if (!SameSystemMatrixStrict_(m, reduced)) {
		printf("Reduced matrix must be the same size and use the same system as the source matrix.\n");
		return false;
	}
	if (!CopyMatrix(m, reduced)) {
		printf("Failed to copy matrix.\n");
		return false;
	}

	return RowReduceInplace(reduced);

}