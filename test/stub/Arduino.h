#pragma once
#include <cstdio>
#include <cstring>
#include <cassert>
#define LOW 0
#define HIGH 1
#define OUTPUT 2
inline void pinMode(int, int) {}
inline void delay(int) {}
void digitalWrite(int, int);
static struct { void printf(const char *, ...) {} } Serial;
