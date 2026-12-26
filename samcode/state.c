#include "state.h"
#include <stdlib.h>
#include <string.h>

sc_state_t *_g = NULL;

#define STATE (_g)

static void _sc_init_line (char *);

static char *_sc_init_getline_end ();
static char *_sc_skip_wsp (char *);

static int _next_label (char *); // check if found label

static void _sc_addname (char *, samuint_t);

/**
 * buffer variables for check operations
 * buf1: used by _next_label
 * buf2: usecase pending
 * buf3: usecase pending
 */
static char *_buf1 = NULL;
static char *_buf2 = NULL;
static char *_buf3 = NULL;

#define BUFFER1 (_buf1)
#define BUFFER2 (_buf2)
#define BUFFER3 (_buf3)

#define DATUM (STATE->data_start)

SAMLIKE_API sc_state_t
sc_new (char *u, const char *v, cpu_t *w)
{
  sc_state_t s;

  s.code = u;
  s.code_start = v;
  s.cpu = w;

  s.names = sc_names_new ();

  s.data_start = &s.cpu->mem.v[MEMORY_LOCATION_DATA];
  s.data_cur = s.data_start;

  s.text_start = &s.cpu->mem.v[MEMORY_LOCATION_TEXT];
  s.text_cur = s.text_start;

  s.signals.stop = 0;

  return s;
}

SAMLIKE_API void
sc_preprocess (sc_state_t *s)
{
  _g = s;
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
    _sc_init_line (_sc_init_getline_end ());
}

static void
_sc_init_line (char *l_end)
{
  char *c = STATE->code;
  c = _sc_skip_wsp (c);

  if (_next_label (c))
    {
      char *label_name = BUFFER1;

      /**
       * NOTE: since data section is
       * the first section in the emulator,
       * our datum is data_start,
       * even when our current section
       * is text section
       */
      _sc_addname (label_name,
                   (samuint_t)((STATE->cs == _sccs_TEXT ? (STATE->text_cur)
                                                        : (STATE->data_cur))
                               - DATUM));
    }
}

static char *
_sc_init_getline_end ()
{
  char *x = STATE->code;

  while (*x != '\0')
    {
      if (*x == '\n')
        return x;
      ++x;
    }

  return x;
}

static char *
_sc_skip_wsp (char *s)
{
  while (*s != '\0')
    {
      if (*s == ' ' || *s == '\t' || *s == '\n')
        s++;
      else
        break;
    }

  return s;
}

/* uses buf1 */
static int
_next_label (char *c)
{
  while (*c != '\0')
    {
      char cc = *c++;

      if ((cc >= 'A' && cc <= 'Z') || (cc >= 'a' && cc <= 'z')
          || (cc == '_' && cc == '$') || (cc >= '0' && cc <= '9'))
        {
          /* continue forward */
        }
      else
        {
          if (cc == ':')
            {
              BUFFER1 = c;
              return 1;
            }
          else
            {
              return 0;
            }
        }
    }

  return 0;
}

static void
_sc_addname (char *n, samuint_t v)
{
  int saw_name = -1;

  for (int i = 0; i < STATE->names.v_len; i++)
    {
      if (!strcmp (n, STATE->names.v[i].name))
        {
          saw_name = i;
          break;
        }
    }

  if (saw_name == -1)
    {
      if (STATE->names.v == NULL)
        {
          STATE->names.v
              = malloc (STATE->names.v_cap * sizeof (*STATE->names.v));
        }
      else
        {
          if (STATE->names.v_len == STATE->names.v_cap)
            {
              STATE->names.v_cap += SAMCODE_NAMES_CAP;
              STATE->names.v
                  = realloc (STATE->names.v,
                             STATE->names.v_cap * sizeof (*STATE->names.v));
            }
        }

      struct _sc_labelname_str t;
      strcpy (t.name, n);
      t.v = v;

      STATE->names.v[STATE->names.v_len++] = t;
    }
  else
    {
      STATE->names.v[saw_name].v = v;
    }
}
