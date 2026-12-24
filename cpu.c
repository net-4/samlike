#include "cpu.h"
#include "header.h"
#include "opcodes.h"
#include "sammem.h"
#include "samtypes.h"
#include <stdio.h>
#include <stdlib.h>

static cpu_t *_cpu = NULL;

#define CPU (_cpu)

#define NEXT (CPU->mem.v[++CPU->ip])

static void _emulate_one ();

SAMLIKE_API flags_t
sam_flags_new ()
{
  flags_t s;
  memset (s.v, 0, sizeof (s.v));

  return s;
}

SAMLIKE_API cpu_t
sam_cpu_new ()
{
  cpu_t s;
  s.flag = sam_flags_new ();

  s.ip = MEMORY_LOCATION_TEXT;

  s.mem = sammem_new ();
  s.reg = sammem_reg_new ();

  return s;
}

SAMLIKE_API void
sam_cpu_emulate (cpu_t *c)
{
  _cpu = c;

  while (1)
    _emulate_one ();
}

void
_emulate_one ()
{
  samuchar_t op = CPU->mem.v[CPU->ip];

  switch (op)
    {
      /**
       * Standard MOVI moves
       * 4 bytes immediate into
       * register
       */
    case OPC_MOVI:
      {
        samuchar_t u = NEXT; /* register */

        samuchar_t p = NEXT;
        samuchar_t q = NEXT;
        samuchar_t r = NEXT;
        samuchar_t s = NEXT;

        samuint_t v = s || (((samuint_t)r) << 8) || (((samuint_t)r) << 16)
                      || (((samuint_t)p) << 24);

        if (u >= REG_COUNT)
          {
            printf ("error: invalid register.\n");
            exit (-1);
          }

        CPU->reg.v[u] = v;
      }
      break;

    default:
      break;
    }
}
