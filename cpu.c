#include "cpu.h"
#include "header.h"
#include "sammem.h"
#include "samtypes.h"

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
