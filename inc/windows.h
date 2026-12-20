#pragma once
#include <stdint.h>

#ifndef __declspec
#define __declspec(x)
#endif

typedef void* HMODULE;
typedef void* HANDLE;
typedef unsigned char BYTE;
typedef unsigned short WORD;
typedef unsigned int DWORD;
typedef int BOOL;
typedef long LONG;
typedef unsigned long ULONG;
typedef long long LONGLONG;
typedef unsigned long long ULONGLONG;
typedef uint64_t UINT64;
typedef uint64_t* PUINT64;
typedef int64_t INT64;
typedef int64_t* PINT64;
typedef uint32_t UINT32;
typedef int32_t INT32;

#define MAXDWORD 0xFFFFFFFF
