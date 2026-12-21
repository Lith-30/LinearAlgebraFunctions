#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "matrix.h"
#include "array.h"
#include "perf/perf.h"

typedef uint8_t me_t;

void add(void *a, void *b) {
	me_t s = *(me_t*)a + *(me_t*)b;
	memcpy(a, &s, sizeof(me_t));
}
void mult(void *a, void *b) {
	me_t s = *(me_t*)a * *(me_t*)b;
	memcpy(a, &s, sizeof(me_t));
}
void sub(void *a, void *b) {
	me_t s = *(me_t*)b - *(me_t*)a;
	memcpy(a, &s, sizeof(me_t));
}
void divide(void *a, void *b) {
	me_t s = *(me_t*)a * *(me_t*)b;
	memcpy(a, &s, sizeof(me_t));
}

bool less(void *a, void *b) {
	return *(me_t*)a < *(me_t*)b;
}
bool greater(void *a, void *b) {
	return *(me_t*)a > *(me_t*)b;
}

void TestMatrixAdd() {
	me_t zero = 0;
	
	int size = 4;
	int row = 1;
	int col = 10;
	Matrix *a = NewMatrix(row, col, sizeof(me_t), add, mult, sub, divide, less, greater, &zero);
	Matrix *b = NewMatrix(col, row, sizeof(me_t), add, mult, sub, divide, less, greater, &zero);
	Matrix *c = NewMatrix(size, size, sizeof(me_t), add, mult, sub, divide, less, greater, &zero);
	Timer *t = NewTimer("Add");
	printf("matrix created\n");
	me_t sum = 0;
	me_t total = row * col - 1;
	for (int j = 0; j < row; ++j) {
		for (int i = 0; i < col; ++i) {
			ReplaceMatrix(a, j, i, &sum);
			ReplaceMatrix(b, i, j, &total);
			printf("%d, %d\n", sum, total);
			++sum;
			++total;
		}
	}
	printf("\n");
	PrintMatrix(a, "%d");	
	printf("\n");
	PrintMatrix(b, "%d");
	printf("\n");
	
	Lap(t);
	Matrix *res = MultiplyMatrix(a, b);
	if (!res) printf("Failed to multiply\n");	
	Lap(t);
	PrintMatrix(res, "%d");	
	DeleteMatrix(res);
	DeleteMatrix(a);
	DeleteMatrix(b);
	DeleteMatrix(c);
	DeleteTimer(t);
}

void TestRowReduce() {
	me_t zero = 0;
	int row = 4;
	int col = 4;
	Matrix *a = NewMatrix(row, col, sizeof(me_t), add, mult, sub, divide, less, greater, &zero);
	for (int i = 0; i < row; ++i) {
		for (int j = 0; j < col; ++j) {
			uint8_t v = row * col - (i + j);
			ReplaceMatrix(a, i, j, &v);
		}
	}
	PrintMatrix(a, "%d");
	RowReduceInplace(a);

	PrintMatrix(a, "%d");
}

int main(void) {
    
	TestRowReduce();
	return 0;
}
