#include "mod_sys.h"
#include "../cpu.h"
#include <stdio.h>

#define CPU (c)
#define REG(X) (CPU->reg.v[(X) - 1])
#define MEMORY(X) (CPU->mem.v[(X)])
#define FLAGS(X) (CPU->flag.v[(X)])
#define PORTREG(X) (CPU->ports.port_reg[(X)])

/**
 * `printf` takes r0 as input.
 * it reads the memory at r0, and keeps printing until it reaches
 * a 0 byte (null terminator)
 */
static void _modsys_printf (cpu_t *);

/**
 * `getchar` takes no input.
 * it leaves the result in r0
 */
static void _modsys_getchar (cpu_t *);

SAMLIKE_API void
sam_mod_add_system (cpu_t *c)
{
  sam_port_add_module (&c->ports, "system");
  sam_port_add_function (&c->ports, "system", "printf", _modsys_printf);
  sam_port_add_function (&c->ports, "system", "getchar", _modsys_getchar);
}

static void
_modsys_printf (cpu_t *c)
{
  here;
  samuint_t u = REG (REG_R0);

  dbg (printf ("u = %d\nmem(u) = %d\n", u, MEMORY (u)));

  while (MEMORY (u) != 0)
    putchar (MEMORY (u++));
}

static void
_modsys_getchar (cpu_t *c)
{
  REG (REG_R0) = (samuchar_t)getchar ();
}

#undef PORTREG
#undef FLAGS
#undef MEMORY
#undef REG
#undef CPU
