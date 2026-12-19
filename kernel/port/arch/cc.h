#pragma once
#include "console.h"
#define LWIP_NO_INTTYPES_H 1
#define LWIP_NO_UNISTD_H 1
#define LWIP_NO_CTYPE_H 1
#define LWIP_PLATFORM_ASSERT(msg) panic(msg)
#define LWIP_PLATFORM_DIAG(args) ((void)0)
#define U16_F "u"
#define S16_F "d"
#define U32_F "u"
#define S32_F "d"
#define X32_F "x"
#define X16_F "x"
#define X8_F "x"
#define SZT_F "zu"
