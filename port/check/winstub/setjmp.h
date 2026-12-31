#pragma once
typedef struct{_Alignas(16) unsigned long long r[32];}jmp_buf[1];
int _setjmp(jmp_buf) __attribute__((returns_twice));_Noreturn void longjmp(jmp_buf,int);
