#pragma once
#include "abi.h"

static inline long call(long n, long a, long b) {
    __asm__ volatile("int $128" : "+a"(n) : "D"(a),"S"(b) : "memory","cc");
    return n;
}
static inline _Noreturn void stop(int status) {
    call(EXIT,status,0);
    __builtin_trap();
}
#define CHECK(x) do { if (!(x)) stop(__LINE__ % 126 + 1); } while (0)
#define PRINT(s) CHECK(call(OUTPUT,(long)(s),sizeof(s)-1) == sizeof(s)-1)

static inline long call3(long n,long a,long b,long c){
    __asm__ volatile("int $128" : "+a"(n) : "D"(a),"S"(b),"d"(c) : "memory","cc");
    return n;
}
