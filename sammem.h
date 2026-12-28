#if !defined(SAMLIKE_SAMMEM_H)
#define SAMLIKE_SAMMEM_H

#include "header.h"
#include "samtypes.h"

/**
 * This file included implementation
 * details of the emulator memory
 * of samlike
 * This is different from malloc.h
 * which is used to manage the internal
 * memory of samlike library
 */

#define SAMMEM_MEMORY_SIZE 32768

/* memory locations */
#define MEMORY_LOCATION_DATA 0
#define MEMORY_LOCATION_TEXT 8192

/* stack grows down */
#define MEMORY_LOCATION_STACK_TOP 32767

#define MEMORY_ENDIANNESS_BIG 1
#define MEMORY_ENDIANNESS_LITTLE 2

#define MEMORY_ENDIANNESS MEMORY_ENDIANNESS_BIG

enum SamlikeRegisters
{
  REG_R0 = 1,
  REG_R1 = 2,
  REG_R2 = 3,
  REG_R3 = 4,
  REG_R4 = 5,
  REG_R5 = 6,
  REG_R6 = 7,
  REG_R7 = 8,
  REG_R8 = 9,
  REG_R9 = 10,
  REG_RSP = 11,
  REG_RBP = 12,
  REG_RSI = 13,
  REG_RDI = 14,
  REG_RCX = 15,
  REG_COUNT,
};

typedef struct __sammem_str
{
  samuchar_t v[SAMMEM_MEMORY_SIZE];

} sammem_t;

typedef struct __sammem_regstr
{
  samuint_t v[REG_COUNT];

} reg_t;

#if defined(__cplusplus)
extern "C"
{
#endif

  SAMLIKE_API sammem_t sammem_new ();
  SAMLIKE_API reg_t sammem_reg_new ();

#if defined(__cplusplus)
}
#endif

#endif
