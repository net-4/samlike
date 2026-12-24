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

  samuchar_t code[] = { OPC_MOVI, 5, 0, 0, 0, 12, 0 };

  memcpy (&c.mem.v[MEMORY_LOCATION_TEXT], code, sizeof (code));

  sam_cpu_emulate (&c);

  for (int i = 0; i < REG_COUNT; i++)
    printf ("%d = %d\n", i + 1, c.reg.v[i]);
  return 0;
}
