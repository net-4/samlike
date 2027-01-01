#if !defined(SAMLIKE_HEADER_H)
#define SAMLIKE_HEADER_H

#include <assert.h>
#include <ctype.h>
#include <stdalign.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if !defined(SAMLIKE_API)
#define SAMLIKE_API
#endif

#define SAMLIKE_BUILD_DEBUG 1
#define SAMLIKE_BUILD_RELEASE 2

#if !defined(SAMLIKE_BUILD_TYPE)
#define SAMLIKE_BUILD_TYPE SAMLIKE_BUILD_DEBUG
#endif

#if SAMLIKE_BUILD_TYPE == SAMLIKE_BUILD_DEBUG
#define here printf ("%s: %d [%s]\n", __FILE__, __LINE__, __FUNCTION__)
#define dbg(X)                                                                \
  do                                                                          \
    {                                                                         \
      here;                                                                   \
      X;                                                                      \
    }                                                                         \
  while (0);
#else
#define here
#define dbg(X)
#endif

#define sam_exit(X) exit ((X))

#define LIKE(X)

#endif
