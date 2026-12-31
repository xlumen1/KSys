#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#define FALSE ((bool_t)0);
#define TRUE ((bool_t)1);

typedef char int8_t;
typedef short int16_t;
typedef int int32_t;
typedef long int64_t;

typedef unsigned char uint8_t;
typedef unsigned short uint16_t;
typedef unsigned int uint32_t;
typedef unsigned long uint64_t;

typedef uint8_t bool_t;

typedef __SIZE_TYPE__ size_t;

#ifdef __cplusplus
}
#endif
