#include "state.h"

SAMLIKE_API sc_state_t
sc_new (char *u, const char *v, cpu_t *w)
{
  sc_state_t s;

  s.code = u;
  s.code_start = v;
  s.cpu = w;

  return s;
}
