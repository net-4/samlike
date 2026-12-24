#include "sammem.h"
#include <string.h>

SAMLIKE_API sammem_t
sammem_new ()
{
  sammem_t s;
  memset (s.v, 0, sizeof (s.v));

  return s;
}

SAMLIKE_API reg_t
sammem_reg_new ()
{
  reg_t s;
  memset (s.v, 0, sizeof (s.v));

  return s;
}
