#ifndef PERF_H
#define PERF_H
#include <stdio.h>
#include <time.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>

#define USE_PERF

#define TIMER_NAME_SIZE 64

typedef struct Timer {
    char name[TIMER_NAME_SIZE];
    unsigned long long start;
} Timer;

static inline unsigned long long GetTimeStamp() {
#if __APPLE__
	return clock_gettime_nsec_np(CLOCK_UPTIME_RAW);
#elif __linux__
	struct timespec stamp;
    	clock_gettime(CLOCK_MONOTONIC_RAW, &stamp);
	return stamp.tv_sec * 1000000000LL + stamp.tv_nsec;
#else
	return 0;
#endif
}

static inline Timer *NewTimer(char *name) {
#ifdef USE_PERF
    Timer *t = malloc(sizeof(Timer));

    strncpy(t->name, name, sizeof(t->name));
    if (t->name[TIMER_NAME_SIZE - 1] != '\0') {
        t->name[TIMER_NAME_SIZE - 1] = '\0';
    }
    printf("Timer started with name: %s.\n", name);
    t->start = GetTimeStamp();
    return t;
#else
    return NULL;

#endif
}

static inline void DeleteTimer(Timer *t) {
#ifdef USE_PERF
    free(t);
#endif
}

static inline void Lap(Timer *t) {
#ifdef USE_PERF
    unsigned long long now = GetTimeStamp();
    unsigned long long elapsed = now - t->start;

    printf("%s: %lld ns\n", t->name, elapsed);
    t->start = GetTimeStamp();
#endif
}



#endif  // PERF_H
