#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>
#include "array.h"
#include "matrix.h"

#define BASE_LEN 1024

typedef struct Array {
	uint64_t size;		// number of elements that are currently stored
	uint64_t capacity;	// total number of elements that can be stored
	size_t elem_size;	// size of each individual element
	char arr[];		// raw byte array
} Array;

// Get the address of the array at index i
#define ADDR(a, i) ((a)->arr + ((i) * (a)->elem_size))

// Replace array element at index i with value v
#define REPLACE(a, i, v) (memcpy(ADDR(a, i), (v), (a)->elem_size))

static inline bool InsideBoundsArray_(Array *a, uint64_t idx) {
	return idx < a->size;
}

Array *NewArray(size_t len, size_t elem_size) {
	if (len <= 0) {
		printf("Array length must be greater than zero\n");
		return NULL;
			
	}
	Array *n = malloc(sizeof(Array) + elem_size * len);
	n->size = len;
	n->elem_size = elem_size;

	return n;
}

bool FillArray(Array *a, void *val) {
	for (uint64_t i = 0; i < a->size; ++i) {
		REPLACE(a, i, val);
	}

	return true;	
}

bool DeleteArray(Array *a) {
	free(a);

	return true;
}

bool ReplaceArray(Array *a, uint64_t idx, void *val) {
	if (!InsideBoundsArray_(a, idx)) {
		return false;
	}
	REPLACE(a, idx, val);
	return true;
}

bool AppendArray(Array *a, void *val) {
	if (a->size >= a->capacity) {
		printf("Array is at capacity, allocate a new array with more space.\n");
		return false;
	}
	++a->size;
	
	ReplaceArray(a, a->size - 1, val);

	return true;
}

void *GetArray(Array *a, uint64_t idx) {
	if (!InsideBoundsArray_(a, idx)) {
		printf("Out of bounds idx = %ld\n", idx);
		return NULL;
	}
	return ADDR(a, idx);
}

bool InsertArray(Array *a, uint64_t idx, void *val) {
	if (!InsideBoundsArray_(a, idx)) {
		return false;
	}

	if (a->size >= a->capacity) {
		printf("Array is at capacity, allocate a new array with more space.\n");
	}

	// Move elements to the right to make space
	memmove(ADDR(a, idx + 1), ADDR(a, idx), (a->size - idx) * a->elem_size);
	REPLACE(a, idx, val);
	++a->size;
	return true;
}

bool RemoveArray(Array *a, uint64_t idx) {
	if (!InsideBoundsArray_(a, idx)) return false;
	
	// Move elements to the left to fill the gap
	memmove(ADDR(a, idx), ADDR(a, idx + 1), (a->size - idx - 1) * a->elem_size);
	--a->size;

	return true;
}

bool ExistsArray(Array *a, void *val) {
	for (uint64_t i = 0; i < a->size; ++i) {
		if (memcmp(ADDR(a, i), val, a->elem_size) == 0) return true;
	}

	return false;
}

uint64_t CountArray(Array *a, void *val) {
	uint64_t count = 0;	
	for (uint64_t i = 0; i < a->size; ++i) {
		if (memcmp(ADDR(a, i), val, a->elem_size) == 0) ++count;
	}

	return count;
}

uint64_t GetElemSizeArray(Array *a) {
	return a->elem_size;
};
