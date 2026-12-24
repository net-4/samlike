#include "cpu.h"
#include "samtypes.h"

SAMLIKE_API flags_t
sam_flags_new ()
{
  flags_t s;
  memset (s.v, 0, sizeof (s.v));

  return s;
}
