#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "matrix.h"
#include "array.h"
#include "perf/perf.h"

void TestMatrixAdd() {
	uint8_t zero = 0;
	void add(void *a, void *b) {
		uint8_t s = *(uint8_t*)a + *(uint8_t*)b;

		memcpy(a, &s, sizeof(uint8_t));
	}
	void mult(void *a, void *b) {
		// do nothing
	}
	int size = 4;
	Matrix *a = NewMatrix(size, size, sizeof(uint8_t), add, mult, &zero);
	Matrix *b = NewMatrix(size, size, sizeof(uint8_t), add, mult, &zero);
	Matrix *c = NewMatrix(size, size, sizeof(uint8_t), add, mult, &zero);
	Timer *t = NewTimer("Add");
	printf("matrix created\n");
	uint8_t sum = 0;
	uint8_t total = size * size - 1;
	for (int j = 0; j < size; ++j) {
		for (int i = 0; i < size; ++i) {
			ReplaceMatrix(a, j, i, &sum);
			ReplaceMatrix(b, j, i, &total);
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
	if (!res) printf("\n");	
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
