#pragma once
#include <3ds/types.h>

#ifndef NORETURN
#define NORETURN __attribute__((noreturn))
#endif
#ifndef PACKED
#define PACKED __attribute__((packed))
#endif
#ifndef ALIGN
#define ALIGN(m) __attribute__((aligned(m)))
#endif
#ifndef USED
#define USED __attribute__((used))
#endif
#ifndef UNUSED
#define UNUSED __attribute__((unused))
#endif
#ifndef DEPRECATED
#define DEPRECATED __attribute__((deprecated))
#endif
#ifndef NAKED
#define NAKED __attribute__((naked))
#endif
#ifndef INLINE
#define INLINE static inline __attribute__((always_inline))
#endif
