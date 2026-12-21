#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "matrix.h"
#include "array.h"
#include "perf/perf.h"

typedef uint64_t me;

void add(void *a, void *b) {
	me s = *(me*)a + *(me*)b;
	memcpy(a, &s, sizeof(me));
}
void mult(void *a, void *b) {
	me s = *(me*)a * *(me*)b;
	memcpy(a, &s, sizeof(me));
}
void sub(void *a, void *b) {
	me s = *(me*)b - *(me*)a;
	memcpy(a, &s, sizeof(me));
}
void divide(void *a, void *b) {
	me s = *(me*)a * *(me*)b;
	memcpy(a, &s, sizeof(me));
}

void TestMatrixAdd() {
	me zero = 0;
	
	int size = 4;
	int row = 1;
	int col = 10;
	Matrix *a = NewMatrix(row, col, sizeof(me), add, mult, sub, divide, &zero);
	Matrix *b = NewMatrix(col, row, sizeof(me), add, mult, sub, divide, &zero);
	Matrix *c = NewMatrix(size, size, sizeof(me), add, mult, sub, divide, &zero);
	Timer *t = NewTimer("Add");
	printf("matrix created\n");
	me sum = 0;
	me total = row * col - 1;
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

int main(void) {
    
	TestMatrixAdd();
	return 0;
}
