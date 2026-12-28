#include "state.h"
#include <assert.h>
#include <ctype.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

sc_state_t *_g = NULL;

#define STATE (_g)

#define DATA (STATE->data_cur)
#define TEXT (STATE->text_cur)

static void _sc_init_line (char *);

static char *_sc_init_getline_end ();
static char *_sc_skip_wsp (char *);

static int _next_label (char *); // check if found label

static void _sc_addname (char *, char *, samuint_t);
static samuint_t _sc_getname (char *, samuchar_t *);

static void _skil_data (char *, char *);
static void _skil_text (char *, char *);

static int _str_startswith (char *, char *);
static char *_str_getnextc_withf (char *, char, char *);

static samuint_t _str_makenum (char *, char *, samuchar_t *);

static void _op_data_strtobytes (char *);

static enum SamlikeRegisters _resolve_register (char *);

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

#define STROP_ERR_NUM_OVERFLOW 1
#define STROP_ERR_NUM_INVALID_DIGIT 2

#define SCERR_NAME_NOT_FOUND 11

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
sc_init ()
{
  if (STATE == NULL)
    {
      printf ("null state: call sc_preprocess (sc_state *) first\n");
      sam_exit (-1);
    }

  while (!(STATE->signals.stop))
    _sc_init_line (_sc_init_getline_end ());
}

static void
_sc_init_line (char *l_end)
{
  char *c = STATE->code;

  if (*c == '\0')
    {
      STATE->signals.stop = 1;
      return;
    }

  dbg (printf ("state.code:(%s)\n", c));

  c = _sc_skip_wsp (c);

  dbg (printf ("l_end:(%s)\nc:(%s)\n", l_end, c));

  if (_str_startswith (c, ".data:"))
    {
      STATE->cs = _sccs_DATA;

      c += 6; // eat .data:
      c = _sc_skip_wsp (c);

      STATE->code = c;
      goto end;
    }

  if (_str_startswith (c, ".text"))
    {
      STATE->cs = _sccs_TEXT;

      c += 6;
      c = _sc_skip_wsp (c);

      STATE->code = c;
      goto end;
    }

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
      _sc_addname (c, label_name,
                   (samuint_t)((STATE->cs == _sccs_TEXT ? (STATE->text_cur)
                                                        : (STATE->data_cur))
                               - DATUM));

      c = BUFFER1 + 1; /* eat ':' */
    }

  if (c == l_end)
    return;

  switch (STATE->cs)
    {
    case _sccs_DATA:
      _skil_data (c, l_end);
      break;

    case _sccs_TEXT:
      _skil_text (c, l_end);
      break;

    default:
      break;
    }

end:;
}

static char *
_sc_init_getline_end ()
{
  char *x = STATE->code;

  if (x == NULL)
    return x;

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
              BUFFER1 = --c;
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
_sc_addname (char *n_st, char *n_end, samuint_t v)
{
  samint_t saw_name = -1;

  samuint_t len = n_end - n_st;
  assert (len < 32);

  char n[32];
  memcpy (n, n_st, len);
  n[len] = '\0';

  for (samint_t i = 0; i < STATE->names.v_len; i++)
    {
      if (!strcmp (n, STATE->names.v[i].name))
        {
          saw_name = i;
          break;
        }
    }

  dbg (printf ("n = %s\n", n));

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

static int
_str_startswith (char *big, char *small)
{
  for (; *small && *big == *small; big++, small++)
    ;

  return !*small;
}

static char *
_str_getnextc_withf (char *big, char small, char *end)
{
  samint_t in_str = 0;
  char schr = 0;

  while (*big != '\0' && (end == NULL || big < end))
    {
      char c = *big;

      if (c == small && !in_str)
        break;

      if (in_str && c == '\\')
        {
          big++;

          if (*big != '\0' && (end == NULL || (big < end)))
            big++;

          continue;
        }

      if (c == '\"' || c == '\'')
        {
          if (!in_str)
            {
              in_str = 1;
              schr = c;
            }
          else if (c == schr)
            {
              in_str = 0;
            }
        }

      big++;
    }

  return big;
}

static void
_skil_data (char *l, char *e)
{
  if (l == e)
    return;

  l = _sc_skip_wsp (l);

  if (_str_startswith (l, "db"))
    {
      l += 2;
      l = _sc_skip_wsp (l);

      char *p1 = l;
      char *p2 = _str_getnextc_withf (l, ',', e);

      while (p1 < e && p2 <= e)
        {
          dbg (printf ("p1:(%s)\np2:(%s)\n", p1, p2));
          p1 = _sc_skip_wsp (p1);

          dbg (printf ("p1(%s)\n", p1));

          if (*p1 >= '0' && *p1 <= '9')
            {
              samuchar_t er = 0;
              samuint_t rv = _str_makenum (p1, p2, &er);

              dbg (printf ("got num: %d (err = %d)\n", rv, er));

              if (er > 0)
                {
                  printf ("error parsing number: %d\n", er);
                  sam_exit (EXIT_FAILURE);
                }

              *DATA++ = rv;
            }
          else if (*p1 == '\'' || *p1 == '\"')
            {
              _op_data_strtobytes (p1);
            }

          p1 = ++p2;

          if (p2 < e)
            p2 = _str_getnextc_withf (p2, ',', e);
        }

      STATE->code = _sc_skip_wsp (e);
      dbg (printf ("state.code:(%s)\n", STATE->code));
    }

  /* this is intentional */
  if (l == e)
    return;
}

static void
_skil_text (char *l, char *e)
{
  if (l == e)
    return;

  l = _sc_skip_wsp (l);

  if (_str_startswith (l, "mov"))
    {
      l += 3;
      l = _sc_skip_wsp (l);

      char *p1 = l;
      char *p2 = _str_getnextc_withf (l, ',', e);

      p1 = _sc_skip_wsp (p1);

      if (*p1 == 'r' || *p1 == 'R')
        {
          enum SamlikeRegisters rg = _resolve_register (p1);
          assert (rg != REG_COUNT);

          p1 = p2;
          ++p1;
          p1 = _sc_skip_wsp (p1);

          if (*p1 == 'r' || *p1 == 'R')
            {
              enum SamlikeRegisters rg2 = _resolve_register (p1);
              assert (rg2 != REG_COUNT);

              TEXT = sam_cpu_append_insts (
                  sam_opc_movrr ((samuchar_t)rg, (samuchar_t)rg2), TEXT);
            }
          else if (*p1 >= '0' && *p1 <= '9')
            {
              samuchar_t er = 0;
              samuint_t rv = _str_makenum (p1, e, &er);

              dbg (printf ("got num: %d (err = %d)\n", rv, er));

              if (er > 0)
                {
                  printf ("error parsing number: %d\n", er);
                  sam_exit (EXIT_FAILURE);
                }

              TEXT = sam_cpu_append_insts (sam_opc_movi ((samuchar_t)rg, rv),
                                           TEXT);
            }
          else if (*p1 == '[')
            {
              /* label or hardcoded address */
              ++p1;
              p1 = _sc_skip_wsp (p1);

              char *pp = p1;
              samuchar_t saw_plus = 0;

              while (*pp != '\0' && *pp != ']')
                {
                  if (*pp == '+')
                    {
                      saw_plus = 1;
                      break;
                    }

                  pp++;
                }

              samuint_t p = 0;
              samuint_t q = 1;

              char *ppp = pp;
              if (saw_plus)
                {
                  ++pp;
                  pp = _sc_skip_wsp (pp);

                  char *qp = pp;
                  while (*qp != '\0' && *qp != '*' && *qp != ']'
                         && isdigit (*qp))
                    qp++;

                  dbg (printf ("%s\n%s\n", pp, qp));

                  samuchar_t er = 0;
                  p = _str_makenum (pp, qp, &er);

                  if (er > 0)
                    {
                      here;
                      printf ("err: %d\n", er);
                      sam_exit (er);
                    }

                  qp = _sc_skip_wsp (qp);

                  if (*qp == '*')
                    {
                      pp = ++qp;
                      pp = qp = _sc_skip_wsp (pp);

                      while (*pp != '\0' && *pp != ']' && isdigit (*pp))
                        pp++;

                      q = _str_makenum (qp, pp, &er);

                      if (er > 0)
                        {
                          here;
                          printf ("err: %d\n", er);
                          sam_exit (er);
                        }
                    }

                  /* check that p and q are in bounds */
                  if ((p >> 8) > 0 || (q >> 8) > 0)
                    {
                      printf ("offsets p&q out of bounds\n");
                      sam_exit (1);
                    }
                }

              if (*p1 >= '0' && *p1 <= '9')
                {
                  if (!saw_plus)
                    assert (*pp == ']');

                  samuchar_t er = 0;
                  samuint_t rv = _str_makenum (p1, ppp, &er);

                  dbg (printf ("got [address]: %d (err = %d)\n", rv, er));

                  if (saw_plus)
                    {
                      TEXT = sam_cpu_append_insts (
                          sam_opc_movrma_am ((samuchar_t)rg, rv, p, q), TEXT);
                    }
                  else
                    {
                      TEXT = sam_cpu_append_insts (
                          sam_opc_movrma ((samuchar_t)rg, rv), TEXT);
                    }
                }
              else
                {
                  /* label */
                  char *pn = malloc ((ppp - p1 + 1) * sizeof (*pn));
                  assert (pn != NULL);

                  strncpy (pn, p1, ppp - p1);
                  pn[ppp - p1] = '\0';

                  size_t pl = ppp - p1 - 1;

                  while (pl > 0 && isspace (pn[pl]))
                    pn[pl--] = '\0';

                  dbg (printf ("pn:(%s)\n", pn));

                  if (*pn == '%')
                    {
                      enum SamlikeRegisters rg2 = _resolve_register (pn + 1);

                      if (saw_plus)
                        {
                          TEXT = sam_cpu_append_insts (
                              sam_opc_movrrma_am ((samuchar_t)rg,
                                                  (samuchar_t)rg2, p, q),
                              TEXT);
                        }
                      else
                        {
                          TEXT = sam_cpu_append_insts (
                              sam_opc_movrrma ((samuchar_t)rg,
                                               (samuchar_t)rg2),
                              TEXT);
                        }
                    }
                  else
                    {
                      samuchar_t er = 0;
                      samuint_t loc = _sc_getname (pn, &er);

                      if (er > 0)
                        {
                          free (pn);

                          if (er == SCERR_NAME_NOT_FOUND)
                            {
                              printf ("label '%s' not found\n", pn);
                            }

                          sam_exit (er);
                        }

                      if (saw_plus)
                        {
                          TEXT = sam_cpu_append_insts (
                              sam_opc_movrma_am ((samuchar_t)rg, loc, p, q),
                              TEXT);
                        }
                      else
                        {
                          TEXT = sam_cpu_append_insts (
                              sam_opc_movrma ((samuchar_t)rg, loc), TEXT);
                        }
                    }

                  free (pn);
                }
            }
        }
    }
  else if (_str_startswith (l, "exit"))
    {
      TEXT = sam_cpu_append_insts (sam_opc_exit (), TEXT);
    }
  else if (_str_startswith (l, "ret"))
    {
      TEXT = sam_cpu_append_insts (sam_opc_ret (), TEXT);
    }
  else if (_str_startswith (l, "nop"))
    {
      TEXT = sam_cpu_append_insts (sam_opc_nop (), TEXT);
    }
  else if (_str_startswith (l, "lea"))
    {
      l += 3;
      l = _sc_skip_wsp (l);

      char *p1 = l;
      char *p2 = _str_getnextc_withf (l, ',', e);

      p1 = _sc_skip_wsp (p1);

      if (*p1 == 'r' || *p1 == 'R')
        {
          enum SamlikeRegisters rg = _resolve_register (p1);
          assert (rg != REG_COUNT);

          p1 = p2;
          ++p1;
          p1 = _sc_skip_wsp (p1);

          if (*p1 == '[')
            {
              /* register only */
              ++p1;
              p1 = _sc_skip_wsp (p1);

              char *pp = p1;
              samuchar_t saw_plus = 0;
              samuchar_t ptok = 0;

              while (*pp != '\0' && *pp != ']')
                {
                  if (*pp == '+' || *pp == '-')
                    {
                      saw_plus = 1;
                      ptok = *pp;
                      break;
                    }

                  pp++;
                }

              samuint_t p = 0;
              samuint_t q = 1;

              char *ppp = pp;
              if (saw_plus)
                {
                  ++pp;
                  pp = _sc_skip_wsp (pp);

                  char *qp = pp;
                  while (*qp != '\0' && *qp != '*' && *qp != ']'
                         && isdigit (*qp))
                    qp++;

                  dbg (printf ("%s\n%s\n", pp, qp));

                  samuchar_t er = 0;
                  p = _str_makenum (pp, qp, &er);

                  if (er > 0)
                    {
                      here;
                      printf ("err: %d\n", er);
                      sam_exit (er);
                    }

                  qp = _sc_skip_wsp (qp);

                  if (*qp == '*')
                    {
                      pp = ++qp;
                      pp = qp = _sc_skip_wsp (pp);

                      while (*pp != '\0' && *pp != ']' && isdigit (*pp))
                        pp++;

                      q = _str_makenum (qp, pp, &er);

                      if (er > 0)
                        {
                          here;
                          printf ("err: %d\n", er);
                          sam_exit (er);
                        }
                    }

                  /* check that p and q are in bounds */
                  if ((p >> 8) > 0 || (q >> 8) > 0)
                    {
                      printf ("offsets p&q out of bounds\n");
                      sam_exit (1);
                    }
                }

              char *pn = malloc ((ppp - p1 + 1) * sizeof (*pn));
              assert (pn != NULL);

              strncpy (pn, p1, ppp - p1);
              pn[ppp - p1] = '\0';

              size_t pl = ppp - p1 - 1;

              while (pl > 0 && isspace (pn[pl]))
                pn[pl--] = '\0';

              dbg (printf ("pn:(%s)\n", pn));

              if (*pn == '%')
                {
                  enum SamlikeRegisters rg2 = _resolve_register (pn + 1);

                  if (saw_plus)
                    {
                      if (ptok == '+')
                        {
                          TEXT = sam_cpu_append_insts (
                              sam_opc_learpmaam ((samuchar_t)rg,
                                                 (samuchar_t)rg2, p, q),
                              TEXT);
                        }
                      else if (ptok == '-')
                        {
                          TEXT = sam_cpu_append_insts (
                              sam_opc_learmmaam ((samuchar_t)rg,
                                                 (samuchar_t)rg2, p, q),
                              TEXT);
                        }
                    }
                  else
                    {
                      TEXT = sam_cpu_append_insts (
                          sam_opc_lear ((samuchar_t)rg, (samuchar_t)rg2),
                          TEXT);
                    }
                }

              free (pn);
            }
        }
    }
  else if (_str_startswith (l, "call"))
    {
      l += 4;
      l = _sc_skip_wsp (l);

      char *p1 = l;

      if (*p1 >= '0' && *p1 <= '9')
        {
        }
    }

  STATE->code = _sc_skip_wsp (e);
  dbg (printf ("state.code:(%s)\n", STATE->code));

  /* this is intentional */
  if (l == e)
    return;
}

static samuint_t
_str_makenum (char *s, char *e, samuchar_t *err)
{
  samuint_t r = 0;

  while (s < e)
    {
      samuint_t dig = ((samuint_t)*s - '0');

      if (dig > 9)
        {
          dbg (printf ("dig: %d\n", dig));
          if (err != NULL)
            *err = STROP_ERR_NUM_INVALID_DIGIT;

          break;
        }

      if (r > (((samuint_t)-1) - dig) / 10)
        {
          if (err != NULL)
            *err = STROP_ERR_NUM_OVERFLOW;

          break;
        }

      r = r * 10 + dig;
      s++;
    }

  return r;
}

static void
_op_data_strtobytes (char *s LIKE ("\"stuff\""))
{
  char schr = *s++;

  while (*s != '\0')
    {
      char c = *s++;

      if (c == schr)
        break;

      *DATA++ = c;
    }
}

static enum SamlikeRegisters
_resolve_register (char *s)
{
  char c = *s;
  if (c == 'r' || c == 'R')
    {
      c = *(s + 1);

      if (c >= '0' && c <= '9')
        return (c - '0') + REG_R0;
      else if (c == 's' && *(s + 2) == 'p')
        return REG_RSP;
      else if (c == 'b' && *(s + 2) == 'p')
        return REG_RBP;
      else if (c == 'd' && *(s + 2) == 'i')
        return REG_RDI;
      else if (c == 's' && *(s + 2) == 'i')
        return REG_RSI;
      else if (c == 'c' && *(s + 2) == 'x')
        return REG_RCX;
    }

  return REG_COUNT;
}

static samuint_t
_sc_getname (char *s, samuchar_t *er)
{
  for (int i = 0; i < STATE->names.v_len; i++)
    {
      if (!strcmp (STATE->names.v[i].name, s))
        return STATE->names.v[i].v;
    }

  if (er != NULL)
    *er = SCERR_NAME_NOT_FOUND;

  return 0;
}

#undef DATA
#undef TEXT
#undef STATE
