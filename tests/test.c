#include "cpu.h"
#include "opcodes.h"
#include "samlike.h"
#include "sammem.h"
#include "samtypes.h"
#include <stdio.h>
#include <string.h>

int
main (int argc, char **argv)
{
  cpu_t c = sam_cpu_new ();

  samuchar_t *p = &c.mem.v[MEMORY_LOCATION_TEXT];

  p = sam_cpu_append_insts (sam_opc_movi (5, 12), p);
  p = sam_cpu_append_insts (sam_opc_movi (6, 37), p);
  // p = sam_cpu_append_insts (sam_opc_jumpabs (MEMORY_LOCATION_TEXT - 1), p);
  p = sam_cpu_append_insts (sam_opc_addrr (5, 6), p);
  p = sam_cpu_append_insts (sam_opc_addi (5, 11), p);
  p = sam_cpu_append_insts (sam_opc_addi2 (5, 600), p);
  p = sam_cpu_append_insts (sam_opc_call (MEMORY_LOCATION_TEXT), p);

  sam_cpu_emulate (&c);

  for (int i = 0; i < REG_COUNT; i++)
    printf ("%d = %d\n", i + 1, c.reg.v[i]);
  return 0;
}
