#include "state.h"

static void _sc_init_line (sc_state_t *);

SAMLIKE_API sc_state_t
sc_new (char *u, const char *v, cpu_t *w)
{
  sc_state_t s;

  s.code = u;
  s.code_start = v;
  s.cpu = w;

  s.names = sc_names_new ();

  s.data_start = &s.cpu->mem.v[MEMORY_LOCATION_DATA];
  s.text_start = &s.cpu->mem.v[MEMORY_LOCATION_TEXT];

  s.signals.stop = 0;

  return s;
}

SAMLIKE_API void
sc_preprocess (sc_state_t *s)
{
  /* TODO */
}

SAMLIKE_API sc_name_t
sc_names_new ()
{
  sc_name_t v;

  v.v = NULL;
  v.v_cap = SAMCODE_NAMES_CAP;
  v.v_len = 0;

  return v;
}

SAMLIKE_API void
sc_init (sc_state_t *s)
{
  while (!(s->signals.stop))
    _sc_init_line (s);
}

static void
_sc_init_line (sc_state_t *s)
{
  /* TODO */
}
