#include "matrix.h"


// Convert row and column into matrix array position
#define POS(m, r, c) ((m)->cols * (r) + (c))

typedef struct Matrix {
	uint64_t rows;		// Number of rows
	uint64_t cols;		// Number of cols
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
	  		GetElemSizeMatrix(m1) == GetElemSizeMatrix(m2) &&
			memcmp(m1->zero, m2->zero, GetElemSizeMatrix(m1));
}

static inline bool SameSystemMatrixStrict_(Matrix *m1, Matrix *m2) {
	return m1->rows == m2->rows && m1->cols == m2->cols && SameSystemMatrix_(m1, m2);
}

Matrix *NewMatrix(uint64_t row, uint64_t col, size_t elem_size, 
		Add add, Mult mult, Sub sub, Div div, Less less, Greater greater, void *zero) {
	if (row <= 0 || col <= 0) return NULL;

	Matrix *m = malloc(sizeof(Matrix));
	m->mat = NewArray(row * col, elem_size);
	if (!m->mat) return NULL;
	m->rows = row;
	m->cols = col;
	m->add = add;
	m->mult = mult;
	m->sub = sub;
	m->div = div;
	m->less = less;
	m->greater = greater;
	m->zero = malloc(elem_size);

	memcpy(m->zero, zero, elem_size);
	size_t mat_len = elem_size * row * col;
	// set all values to zero
	FillArray(m->mat, m->zero);

	return m;
}

Matrix *NewMatrixCopy(Matrix *m) {
	return NewMatrix(m->rows, m->cols, GetElemSizeMatrix(m), m->add, m->mult, m->sub, m->div, m->less, m->greater, m->zero);
}

Matrix *NewMatrixSystem(Matrix *m, uint64_t row, uint64_t col) {
	return NewMatrix(row, col, GetElemSizeMatrix(m), m->add, m->mult, m->sub, m->div, m->less, m->greater, m->zero);
}

bool ZeroMatrix(Matrix *m) {
	if (m == NULL) {
		return false;
	}	
	unsigned char *zero_parts = (unsigned char *)m->zero;
	size_t len = m->rows * m->cols * GetElemSizeMatrix(m);
	
	free(zero_parts);
	return true;
}

bool DeleteMatrix(Matrix *m) {
	DeleteArray(m->mat);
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

Matrix *TransposeMatrix(Matrix *m) {
	uint64_t total = m->rows * m->cols;
	Matrix *t = NewMatrixSystem(m, m->cols, m->rows);
	
	void *tmp = malloc(GetElemSizeMatrix(m));
	for (int i = 0; i < m->rows; ++i) {
		for (int j = 0; j < m->cols; ++j) {
			memcpy(GetMatrix(t, j, i), GetMatrix(m, i, j), GetElemSizeMatrix(m));
		}
	}
	return t;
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
	if (m1->cols != m2->rows || GetElemSizeMatrix(m1) != GetElemSizeMatrix(m2)) {
		printf("Matrices cannot be mulitplied with by each other.\n");
		return NULL;
	}

	Matrix *res = NewMatrixSystem(m1, m1->rows, m2->cols);

	// initalise a zero sum
	void *sum = malloc(GetElemSizeMatrix(m1));
	memcpy(sum, m1->zero, GetElemSizeMatrix(m1));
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

Matrix *MultiplyMatrixTranspose(Matrix *m1, Matrix *t2) {
	if (m1->cols != t2->cols || GetElemSizeMatrix(m1) != GetElemSizeMatrix(t2)) {
		printf("Matrices cannot be mulitplied with by each other.\n");
		return NULL;
	}
	Matrix *res = NewMatrixSystem(m1, m1->rows, t2->rows);

	// initalise a zero sum
	void *sum = malloc(GetElemSizeMatrix(m1));
	memcpy(sum, m1->zero, GetElemSizeMatrix(m1));
	void *tmp = malloc(GetElemSizeMatrix(m1) * m1->cols);
	void *iter = tmp; 
	for (int c = 0; c < t2->rows; ++c) {
		for (int r = 0; r < m1->rows; ++r) {
			memcpy(tmp, GetMatrix(m1, r, 0), GetElemSizeMatrix(m1) * m1->cols);
			for (int e = 0; e < m1->cols; ++e) {
				m1->mult(tmp, GetMatrix(t2, c, e));
				m1->add(sum, tmp);
				iter += GetElemSizeMatrix(m1);
			}
			ReplaceMatrix(res, r, c, sum);
			memcpy(sum, m1->zero, GetElemSizeMatrix(m1));
			iter = tmp;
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
			if (j == 0) printf("| ");
			printf(delim, *(uint8_t*)GetMatrix(m, i, j));
			if (j == m->cols - 1) printf(" |");
			else printf(" ");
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

	void *z = malloc(GetElemSizeMatrix(m1));
	for (int i = 0; i < m1->cols; ++i) {
		memcpy(z, GetMatrix(m1, r1, i), GetElemSizeMatrix(m1));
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

	void *z = malloc(GetElemSizeMatrix(m1));
	for (int i = 0; i < m1->cols; ++i) {
		memcpy(z, GetMatrix(m1, i, c1), GetElemSizeMatrix(m1));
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
	size_t row_size = GetElemSizeMatrix(m) * m->cols;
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
	void *pivot = malloc(GetElemSizeMatrix(m));
	void *elem = malloc(GetElemSizeMatrix(m));
	for (uint64_t i = 0; i < iter; ++i) {
		memcpy(pivot, GetMatrix(m, i, i), GetElemSizeMatrix(m));
		if (!memcmp(elem, m->zero, GetElemSizeMatrix(m))) {
			// find the smallest pivot element and swap it with the current one
			uint64_t min_row = i;
			void *min = NULL;
			for (uint64_t p = i + 1; p < iter; ++p) {
				if (min == NULL) {
					min = malloc(GetElemSizeMatrix(m));
				} else if (m->less(GetMatrix(m, p, i), min)) {
					memcpy(min, GetMatrix(m, p, i), GetElemSizeMatrix(m));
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
			memcpy(elem, GetMatrix(m, j, i), GetElemSizeMatrix(m));
			if (!memcmp(elem, m->zero, GetElemSizeMatrix(m))) continue;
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
