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

static void _getline_ptrs (char *, char **, char **);

static samuchar_t _pp_size_mov (char *, char *);
static samuchar_t _pp_size_lea (char *, char *);
static samuchar_t _pp_size_add (char *, char *);
static samuchar_t _pp_size_sub (char *, char *);
static samuchar_t _pp_size_pop (char *, char *);
static samuchar_t _pp_size_push (char *, char *);

static samuchar_t _pp_size_data_db (char *, char *);

static void _pr_n (char *, size_t);

static void _strip_comments (char *, char *);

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

static char *_str_strdup (const char *);

SAMLIKE_API sc_state_t
sc_new (char *u, const char *v, cpu_t *w)
{
  assert (u == v);
  sc_state_t s;

  s.code = _str_strdup (u);
  s.code_start = s.code;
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

  enum _sc_CurrentSection cs = _sccs_DATA; /* current section */
  samuint_t sc = 0;                        /* size counter */

  /**
   * Here we will one pass the
   * entire source file
   * to find out label names
   * and store their memory location
   */

  char *le = NULL;
  char *ls = NULL;

  _getline_ptrs (s->code, &ls, &le);

  while (*ls != '\0')
    {
      _strip_comments (ls, le);
      ls = _sc_skip_wsp (ls);

      if (ls >= le)
        goto skip_sec_check;

      dbg (printf ("ls:(%s)\n", ls));

      if (*ls == '.' && _next_label (ls + 1))
        {
          dbg (printf ("BUFFER1:(%s)\n", BUFFER1));

          if (_str_startswith (ls, ".data:"))
            {
              dbg (printf ("got .data\n"));
              cs = _sccs_DATA;
              sc = MEMORY_LOCATION_DATA;
            }
          else if (_str_startswith (ls, ".text:"))
            {
              dbg (printf ("got .text\n"));
              cs = _sccs_TEXT;
              sc = MEMORY_LOCATION_TEXT;
            }

          ls = _sc_skip_wsp (BUFFER1);
          ls++; // eat ':'
        }
      else if (_next_label (ls))
        {
          char *label_name_end = BUFFER1;

          /* dbg (printf ("got le:(%s)\nlabel_name_end:(%s)\n", ls,
                       label_name_end)); */

          dbg (_pr_n (ls, label_name_end - ls));

          _sc_addname (ls, label_name_end, sc);

          ls = _sc_skip_wsp (label_name_end);
          ls++; // eat ':'
        }

      ls = _sc_skip_wsp (ls);
      if (ls >= le)
        goto skip_sec_check;

      switch (cs)
        {
        case _sccs_TEXT:
          {
            here;
            if (_str_startswith (ls, "mov"))
              {
                samuchar_t t = _pp_size_mov (ls, le);
                dbg (printf ("pp[mov]: %d\n", t));

                sc += t;
              }
            else if (_str_startswith (ls, "lea"))
              {
                samuchar_t t = _pp_size_lea (ls, le);
                dbg (printf ("pp[lea]: %d\n", t));

                sc += t;
              }
            else if (_str_startswith (ls, "call"))
              {
                dbg (printf ("pp[call]: 3\n"));
                sc += 3;
              }
            else if (_str_startswith (ls, "ret"))
              {
                dbg (printf ("pp[ret]: 1\n"));
                sc += 1;
              }
            else if (_str_startswith (ls, "nop"))
              {
                dbg (printf ("pp[nop]: 1\n"));
                sc += 1;
              }
            else if (_str_startswith (ls, "exit"))
              {
                dbg (printf ("pp[exit]: 1\n"));
                sc += 1;
              }
            else if (_str_startswith (ls, "jz"))
              {
                dbg (printf ("pp[jz]\n"));
                sc += 3;
              }
            else if (_str_startswith (ls, "jnz"))
              {
                dbg (printf ("pp[jnz]\n"));
                sc += 3;
              }
            else if (_str_startswith (ls, "jmp"))
              {
                dbg (printf ("pp[jmp]\n"));
                sc += 3;
              }
            else if (_str_startswith (ls, "cmp"))
              {
                dbg (printf ("pp[cmp]\n"));
                sc += 3;
              }
            else if (_str_startswith (ls, "add"))
              {
                samuchar_t t = _pp_size_add (ls, le);
                dbg (printf ("pp[add]\n"));

                sc += t;
              }
            else if (_str_startswith (ls, "sub"))
              {
                samuchar_t t = _pp_size_sub (ls, le);
                dbg (printf ("pp[sub]\n"));

                sc += t;
              }
            else if (_str_startswith (ls, "push"))
              {
                samuchar_t t = _pp_size_push (ls, le);
                dbg (printf ("pp[push]\n"));

                sc += t;
              }
            else if (_str_startswith (ls, "pop"))
              {
                samuchar_t t = _pp_size_pop (ls, le);
                dbg (printf ("pp[pop]\n"));

                sc += t;
              }
            else if (_str_startswith (ls, "port")) /* porta & portb */
              {
                dbg (printf ("pp[port%c]\n", *(ls + 4)));

                sc += 2;
              }
            else if (_str_startswith (ls, "pcall"))
              {
                dbg (printf ("pp[pcall]\n"));
                sc += 1;
              }
          }
          break;
        case _sccs_DATA:
          {
            here;
            if (_str_startswith (ls, "db"))
              {
                samuchar_t t = _pp_size_data_db (ls, le);
                dbg (printf ("pp[data db]: %d\n", t));

                sc += t;
              }
          }
          break;
        default:
          break;
        }

    skip_sec_check:

      if (*le == '\0')
        ls = le;
      else
        ls = ++le;

      _getline_ptrs (le, &ls, &le);
    }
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
      if (*BUFFER1 != ':')
        {
          BUFFER1 = _sc_skip_wsp (BUFFER1);
        }

      c = BUFFER1 + 1; /* eat ':' */
    }

  if (c >= l_end)
    {
      STATE->code = _sc_skip_wsp (l_end);
      return;
    }

  _strip_comments (c, l_end);
  c = _sc_skip_wsp (c);

  if (c >= l_end)
    {
      STATE->code = _sc_skip_wsp (l_end);
      return;
    }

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
          || (cc == '_' || cc == '$') || (cc >= '0' && cc <= '9'))
        {
          /* continue forward */
        }
      else if (cc == ' ')
        {
          char *cp = c;
          /**
           * someone can `.text     :`
           */
          while (*c != '\0' && isspace (*c))
            c++;

          if (*c == ':')
            {
              BUFFER1 = --cp;
              return 1;
            }
          else
            {
              return 0;
            }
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

  dbg (printf ("n = %s\nv = %d\n", n, v));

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
    }

  STATE->code = _sc_skip_wsp (e);
  dbg (printf ("state.code:(%s)\n", STATE->code));

  /* this is intentional */
  if (l == e)
    return;
}

/**
 * Instructions implemented:
 * - OPC_MOVI
 * - OPC_MOV_R_R
 * - OPC_MOV_R_MA
 * - OPC_MOV_R_RMA
 * - OPC_MOV_R_MA_AM
 * - OPC_MOV_R_RMA_AM
 * - OPC_MOV_RMA_R
 * - OPC_MOV_RMA_AM_R
 * - OPC_MOV_RMA_AM_I
 * - OPC_EXIT
 * - OPC_NOP
 * - OPC_RET
 * - OPC_LEA_R
 * - OPC_LEA_RPMA_AM
 * - OPC_LEA_RMMA_AM
 * - OPC_CALL
 * - OPC_JUMP_ABS
 * - OPC_JZ
 * - OPC_JNZ
 * - OPC_POP_R
 * - OPC_POP_R2
 * - OPC_PUSHI
 * - OPC_PUSH_R
 * - OPC_PUSH_R2
 * - OPC_CMP_RI
 * - OPC_CMP_R_R
 * - OPC_SUBI
 * - OPC_SUBI2
 * - OPC_SUB_R_R
 * - OPC_ADDI
 * - OPC_ADDI2
 * - OPC_ADD_R_R
 * - OPC_PORTA
 * - OPC_PORTB
 * - OPC_PCALL
 */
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

                          if (er == SCERR_NAME_NOT_FOUND)
                            {
                              printf ("label '%s' not found\n", pn);
                            }

                          free (pn);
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
          else
            {
              /* label */
              p2 = e - 1;
              while (p2 > p1 && isspace (*p2))
                p2--;

              samchar_t t = *(p2 + 1);
              *(p2 + 1) = '\0';

              dbg (printf ("label name:(%s)\n", p1));
              samuchar_t er = 0;
              samuint_t v = _sc_getname (p1, &er);

              dbg (printf ("v = %d\n", v));

              if (er > 0)
                {
                  here;
                  printf ("label err: %d\n", er);
                  sam_exit (er);
                }

              *(p2 + 1) = t;

              TEXT = sam_cpu_append_insts (sam_opc_movi ((samuchar_t)rg, v),
                                           TEXT);
            }
        }
      else if (*p1 == '[')
        {
          p1 = _sc_skip_wsp (++p1);

          assert (*p1 == '%');
          p1++;

          enum SamlikeRegisters rv = _resolve_register (p1);
          samuchar_t saw_plus = 0;

          while (p1 < e && *p1 != ']')
            {
              if (*p1 == '+')
                {
                  saw_plus = 1;
                  break;
                }

              p1++;
            }

          if (saw_plus)
            {
              samuchar_t saw_mult = 0;
              char *p1v = _sc_skip_wsp (++p1);

              while (p1 < e && *p1 != ']')
                {
                  if (*p1 == '*')
                    {
                      saw_mult = 1;
                      break;
                    }

                  p1++;
                }

              samuchar_t er = 0;
              samuint_t vp = _str_makenum (p1v, p1, &er);
              samuint_t vq = 1;

              if (er > 0)
                {
                  printf ("invalid number, err: %d\n", er);
                  sam_exit (er);
                }

              if (saw_mult)
                {
                  char *pe = p1;

                  while (pe < e && *pe != ']')
                    pe++;

                  assert (*pe == ']');

                  er = 0;
                  vq = _str_makenum (p1, pe, &er);

                  if (er > 0)
                    {
                      printf ("invalid number, err: %d\n", er);
                      sam_exit (er);
                    }
                }

              while (p1 < e && *p1 != ']')
                p1++;

              p1 = _sc_skip_wsp (++p1);

              assert (*p1 == ',');
              p1 = _sc_skip_wsp (++p1);

              if (*p1 == 'r' || *p1 == 'R')
                {
                  enum SamlikeRegisters rv2 = _resolve_register (p1);

                  TEXT = sam_cpu_append_insts (
                      sam_opc_movrma_amr ((samuchar_t)rv, vp, vq,
                                          (samuchar_t)rv2),
                      TEXT);
                }
              else
                {
                  assert (saw_plus); /* only 1 scheme, `mov [%reg + p * q],
                                        imm8` */

                  if (*p1 >= '0' && *p1 <= '9')
                    {
                      samuchar_t er = 0;
                      samuint_t v = _str_makenum (p1, e, &er);

                      if (er > 0)
                        {
                          printf ("invalid number, err: %d\n", er);
                          sam_exit (er);
                        }

                      TEXT = sam_cpu_append_insts (
                          sam_opc_movrma_ami ((samuchar_t)rv, vp, vq,
                                              (samuchar_t)(v & 0xFF)),
                          TEXT);
                    }
                  else
                    {
                      /* for now */
                      printf ("scheme `mov [%%reg + p * q], imm8` requires a "
                              "1-byte immediate value. An address is 2-bytes "
                              "long\n");

                      sam_exit (1);
                    }
                }
            }
          else
            {
              assert (*p1 == ']');
              p1 = _sc_skip_wsp (++p1);

              assert (*p1 == ',');
              p1 = _sc_skip_wsp (++p1);

              assert (*p1 == 'r' || *p1 == 'R');

              enum SamlikeRegisters rv2 = _resolve_register (p1);

              TEXT = sam_cpu_append_insts (
                  sam_opc_movrmar ((samuchar_t)rv, (samuchar_t)rv2), TEXT);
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

      if (l >= e)
        {
          printf ("syntax error for call\n");
          sam_exit (1);
        }

      char *p1 = l;
      char *p2 = e - 1;

      while (p2 > p1 && isspace (*p2))
        p2--;

      if (*p1 >= '0' && *p1 <= '9')
        {
          samuchar_t er = 0;
          samuint_t rv = _str_makenum (p1, p2 + 1, &er);

          if (er > 0)
            {
              printf ("call_err: %d\n", er);
              sam_exit (er);
            }

          TEXT = sam_cpu_append_insts (sam_opc_call (rv), TEXT);
        }
      else
        {
          /* label */

          /* quick workaround */
          samchar_t t = *(p2 + 1);
          *(p2 + 1) = '\0';

          samuchar_t er = 0;
          samuint_t v = _sc_getname (p1, &er);

          if (er > 0)
            {
              printf ("label err: %d\n", er);
              sam_exit (er);
            }

          *(p2 + 1) = t;

          TEXT = sam_cpu_append_insts (sam_opc_call (v), TEXT);
        }
    }
  else if (_str_startswith (l, "jmp"))
    {
      l += 3;
      l = _sc_skip_wsp (l);

      char *p1 = l;
      char *p2 = e - 1;

      while (p2 > p1 && isspace (*p2))
        p2--;

      if (*p1 >= '0' && *p1 <= '9')
        {
          samuchar_t er = 0;
          samuint_t v = _str_makenum (p1, p2 + 1, &er);

          if (er > 0)
            {
              printf ("invalid number, err: %d\n", er);
              sam_exit (er);
            }

          TEXT = sam_cpu_append_insts (sam_opc_jumpabs (v), TEXT);
        }
      else
        {
          /* label */
          samuchar_t t = *(p2 + 1);
          *(p2 + 1) = '\0';

          samuchar_t er = 0;
          samuint_t rv = _sc_getname (p1, &er);

          if (er > 0)
            {
              printf ("label err: %d\n", er);
              sam_exit (er);
            }

          *(p2 + 1) = t;

          TEXT = sam_cpu_append_insts (sam_opc_jumpabs (rv), TEXT);
        }
    }
  else if (_str_startswith (l, "jz"))
    {
      l += 2;
      l = _sc_skip_wsp (l);

      char *p1 = l;
      char *p2 = e - 1;

      while (p2 > p1 && isspace (*p2))
        p2--;

      if (*p1 >= '0' && *p1 <= '9')
        {
          samuchar_t er = 0;
          samuint_t v = _str_makenum (p1, p2 + 1, &er);

          if (er > 0)
            {
              printf ("invalid number, err: %d\n", er);
              sam_exit (er);
            }

          TEXT = sam_cpu_append_insts (sam_opc_jz (v), TEXT);
        }
      else
        {
          /* label */
          samuchar_t t = *(p2 + 1);
          *(p2 + 1) = '\0';

          samuchar_t er = 0;
          samuint_t rv = _sc_getname (p1, &er);

          if (er > 0)
            {
              printf ("label err: %d\n", er);
              sam_exit (er);
            }

          *(p2 + 1) = t;

          TEXT = sam_cpu_append_insts (sam_opc_jz (rv), TEXT);
        }
    }
  else if (_str_startswith (l, "jnz"))
    {
      l += 3;
      l = _sc_skip_wsp (l);

      char *p1 = l;
      char *p2 = e - 1;

      while (p2 > p1 && isspace (*p2))
        p2--;

      if (*p1 >= '0' && *p1 <= '9')
        {
          samuchar_t er = 0;
          samuint_t v = _str_makenum (p1, p2 + 1, &er);

          if (er > 0)
            {
              printf ("invalid number, err: %d\n", er);
              sam_exit (er);
            }

          TEXT = sam_cpu_append_insts (sam_opc_jnz (v), TEXT);
        }
      else
        {
          /* label */
          samuchar_t t = *(p2 + 1);
          *(p2 + 1) = '\0';

          samuchar_t er = 0;
          samuint_t rv = _sc_getname (p1, &er);

          if (er > 0)
            {
              printf ("label err: %d\n", er);
              sam_exit (er);
            }

          *(p2 + 1) = t;

          TEXT = sam_cpu_append_insts (sam_opc_jnz (rv), TEXT);
        }
    }
  else if (_str_startswith (l, "add"))
    {
      l += 3;

      samuchar_t vi32b = 0; /* second arg (v) is 32 bits */
      if (*l == '2')
        {
          /* add2 */
          vi32b = 1;
          l++;
        }

      l = _sc_skip_wsp (l);
      assert (*l == 'r' || *l == 'R');

      enum SamlikeRegisters r1 = _resolve_register (l);

      l = _str_getnextc_withf (l, ',', e);
      l = _sc_skip_wsp (++l);

      if (*l == 'r' || *l == 'R')
        {
          if (vi32b)
            {
              printf ("invalid use of add2\n");
              sam_exit (1);
            }

          enum SamlikeRegisters r2 = _resolve_register (l);

          TEXT = sam_cpu_append_insts (
              sam_opc_addrr ((samuchar_t)r1, (samuchar_t)r2), TEXT);
        }
      else
        {
          char *p2 = e - 1;

          while (p2 > l && isspace (*p2))
            p2--;

          samuchar_t er = 0;
          samuint_t v = _str_makenum (l, p2 + 1, &er);

          if (vi32b)
            {
              TEXT = sam_cpu_append_insts (sam_opc_addi2 ((samuchar_t)r1, v),
                                           TEXT);
            }
          else
            {
              TEXT = sam_cpu_append_insts (
                  sam_opc_addi ((samuchar_t)r1, (samuchar_t)(v & 0xFF)), TEXT);
            }
        }
    }
  else if (_str_startswith (l, "sub"))
    {
      l += 3;

      samuchar_t vi32b = 0; /* second arg (v) is 32 bits */
      if (*l == '2')
        {
          /* sub2 */
          vi32b = 1;
          l++;
        }

      l = _sc_skip_wsp (l);
      assert (*l == 'r' || *l == 'R');

      enum SamlikeRegisters r1 = _resolve_register (l);

      l = _str_getnextc_withf (l, ',', e);
      l = _sc_skip_wsp (++l);

      if (*l == 'r' || *l == 'R')
        {
          if (vi32b)
            {
              printf ("invalid use of sub2\n");
              sam_exit (1);
            }

          enum SamlikeRegisters r2 = _resolve_register (l);

          TEXT = sam_cpu_append_insts (
              sam_opc_subrr ((samuchar_t)r1, (samuchar_t)r2), TEXT);
        }
      else
        {
          char *p2 = e - 1;

          while (p2 > l && isspace (*p2))
            p2--;

          samuchar_t er = 0;
          samuint_t v = _str_makenum (l, p2 + 1, &er);

          if (vi32b)
            {
              TEXT = sam_cpu_append_insts (sam_opc_subi2 ((samuchar_t)r1, v),
                                           TEXT);
            }
          else
            {
              TEXT = sam_cpu_append_insts (
                  sam_opc_subi ((samuchar_t)r1, (samuchar_t)(v & 0xFF)), TEXT);
            }
        }
    }
  else if (_str_startswith (l, "cmp"))
    {
      l += 3;
      l = _sc_skip_wsp (l);

      assert (*l == 'r' || *l == 'R');

      enum SamlikeRegisters r1 = _resolve_register (l);

      l = _str_getnextc_withf (l, ',', e);
      l = _sc_skip_wsp (++l);

      if (*l == 'r' || *l == 'R')
        {
          enum SamlikeRegisters r2 = _resolve_register (l);

          TEXT = sam_cpu_append_insts (
              sam_opc_cmprr ((samuchar_t)r1, (samuchar_t)r2), TEXT);
        }
      else
        {
          char *p2 = e - 1;
          while (p2 > l && isspace (*p2))
            p2--;

          samuchar_t er = 0;
          samuint_t v = _str_makenum (l, p2 + 1, &er);

          if (er > 0)
            {
              printf ("invalid number, err: %d\n", er);
              sam_exit (er);
            }

          TEXT = sam_cpu_append_insts (
              sam_opc_cmpri ((samuchar_t)r1, v & 0xFF), TEXT);
        }
    }
  else if (_str_startswith (l, "push"))
    {
      l += 4;
      samuchar_t is2v = 0;

      if (*l == '2')
        {
          l++;
          is2v = 1;
        }

      l = _sc_skip_wsp (l);

      if (*l == 'r' || *l == 'R')
        {
          enum SamlikeRegisters rv = _resolve_register (l);

          if (is2v)
            {
              TEXT = sam_cpu_append_insts (sam_opc_pushr2 ((samuchar_t)rv),
                                           TEXT);
            }
          else
            {
              TEXT = sam_cpu_append_insts (sam_opc_pushr ((samuchar_t)rv),
                                           TEXT);
            }
        }
      else
        {
          if (is2v)
            {
              /* push2 variant only takes register */
              printf ("push2 expects register\n");
              sam_exit (1);
            }

          char *p2 = e - 1;

          while (p2 > l && isspace (*p2))
            p2--;

          samuchar_t er = 0;
          samuint_t v = _str_makenum (l, e, &er);

          if (er > 0)
            {
              printf ("invalid number, err: %d\n", er);
              sam_exit (er);
            }

          if ((v >> 8) != 0)
            {
              printf ("number %d out of bounds\n", v);
              sam_exit (1);
            }

          TEXT = sam_cpu_append_insts (sam_opc_pushi ((samuchar_t)(v & 0xFF)),
                                       TEXT);
        }
    }
  else if (_str_startswith (l, "pop"))
    {
      l += 3;
      samuchar_t is2v = 0;

      if (*l == '2')
        {
          l++;
          is2v = 1;
        }

      l = _sc_skip_wsp (l);

      assert (*l == 'r' || *l == 'R');

      enum SamlikeRegisters rv = _resolve_register (l);

      if (is2v)
        {
          TEXT = sam_cpu_append_insts (sam_opc_popr2 ((samuchar_t)rv), TEXT);
        }
      else
        {
          TEXT = sam_cpu_append_insts (sam_opc_popr ((samuchar_t)rv), TEXT);
        }
    }
  else if (_str_startswith (l, "port"))
    {
      l += 4;
      char ll = *l++;

      l = _sc_skip_wsp (l);
      assert (*l >= '0' && *l <= '9');

      samuchar_t er = 0;
      samuint_t lv = _str_makenum (l, e, &er);

      if (er > 0)
        {
          printf ("invalid number, err: %d\n", er);
          sam_exit (er);
        }

      if (ll == 'a')
        {
          TEXT = sam_cpu_append_insts (sam_opc_porta ((samuchar_t)(lv & 0xFF)),
                                       TEXT);
        }
      else if (ll == 'b')
        {
          TEXT = sam_cpu_append_insts (sam_opc_portb ((samuchar_t)(lv & 0xFF)),
                                       TEXT);
        }
    }
  else if (_str_startswith (l, "pcall"))
    {
      TEXT = sam_cpu_append_insts (sam_opc_pcall (), TEXT);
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
  if (s >= e)
    return 0;

  char *p2 = e - 1;

  while (p2 > s && isspace (*p2))
    p2--;

  e = p2 + 1;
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

static void
_getline_ptrs (char *src, char **ls, char **le)
{
  *ls = src++;

  while (*src != '\0' && *src != '\n')
    src++;

  *le = src;
}

static samuchar_t
_pp_size_mov (char *s, char *e)
{
  s += 3; // eat mov
  s = _sc_skip_wsp (s);

  samuchar_t res = 0;

  if (*s == '[')
    {
      while (s < e && *s != ']')
        {
          if (*s == '+')
            {
              return 5;
            }

          s++;
        }

      return 3;
    }

  char *c = _str_getnextc_withf (s, ',', e);
  c = _sc_skip_wsp (++c);

  if (*c == 'r' || *c == 'R')
    {
      res = 3;
    }
  else if (*c >= '0' && *c <= '9')
    {
      res = 6;
    }
  else if (*c == '[')
    {
      c = _sc_skip_wsp (++c);

      if (*c == '%')
        {
          samuchar_t saw_plus = 0;

          while (*c != '\0' && *c != ']')
            {
              if (*c == '+')
                {
                  saw_plus = 1;
                  break;
                }
              c++;
            }

          if (saw_plus)
            res = 5;
          else
            res = 3;
        }
      else
        {
          samuchar_t saw_plus = 0;

          while (*c != '\0' && *c != ']')
            {
              if (*c == '+')
                {
                  saw_plus = 1;
                  break;
                }
              c++;
            }

          if (saw_plus)
            res = 6;
          else
            res = 4;
        }
    }
  else
    {
      res = 6;
    }

  return res;
}

static samuchar_t
_pp_size_add (char *u, char *v)
{
  if ((u + 3 < v) && *(u + 3) == '2')
    return 6;

  return 3;
}

static samuchar_t
_pp_size_sub (char *u, char *v)
{
  if ((u + 3 < v) && *(u + 3) == '2')
    return 6;

  return 3;
}

static samuchar_t
_pp_size_pop (char *u, char *v)
{
  return 2;
}

static samuchar_t
_pp_size_push (char *u, char *v)
{
  return 2;
}

static samuchar_t
_pp_size_lea (char *s, char *e)
{
  s += 3; // eat lea
  s = _sc_skip_wsp (s);

  samuchar_t res = 0;

  assert (*s == 'r' || *s == 'R');

  s = _str_getnextc_withf (s, ',', e);
  s = _sc_skip_wsp (++s);

  assert (*s == '[');
  s = _sc_skip_wsp (++s);

  assert (*s == '%');

  samuchar_t saw_pm = 0;
  while (*s != '\0' && *s != ']')
    {
      if (*s == '+' || *s == '-')
        {
          saw_pm = 1;
          break;
        }

      s++;
    }

  if (saw_pm)
    res = 5;
  else
    res = 3;

  return res;
}

static samuchar_t
_pp_size_data_db (char *s, char *e)
{
  s += 2;
  s = _sc_skip_wsp (s);

  samuchar_t res = 0;

  while (s < e)
    {
      if (*s >= '0' && *s <= '9')
        {
          res += 1;
          s = _str_getnextc_withf (s, ',', e);
          s = _sc_skip_wsp (++s);
        }
      else if (*s == '\'' || *s == '\"')
        {
          samchar_t st = *s;
          s++;

          samuint_t slen = 0;

          while (s < e && *s != st)
            {
              slen++;
              s++;
            }

          res += slen;
          s++;

          s = _str_getnextc_withf (s, ',', e);
          s = _sc_skip_wsp (++s);
        }
    }

  return res;
}

static void
_pr_n (char *a, size_t s)
{
  for (size_t i = 0; i < s; i++)
    printf ("%c", *(a + i));

  printf ("\n");
}

static void
_strip_comments (char *p1, char *p2)
{
  samuchar_t in_str = 0;
  samuchar_t stk = 0;

  while (p1 < p2)
    {
      char c = *p1++;

      if (c == '\"' || c == '\'')
        {
          if (in_str)
            {
              if (c == stk)
                {
                  in_str = 0;
                  stk = 0;
                }
            }
          else
            {
              in_str = 1;
              stk = c;
            }
        }

      if (!in_str && c == ';')
        {
          /**
           * simple workaround
           * replace everything in the comment with a space
           * (including the semi-colon)
           */

          --p1;
          while (p1 < p2)
            {
              *p1++ = ' ';
            }

          break;
        }
    }
}

static char *
_str_strdup (const char *s)
{
  if (!s)
    return NULL;

  size_t sl = strlen (s) + 1;
  char *n = malloc (sl);

  if (!n)
    return NULL;

  return memcpy (n, s, sl);
}

#undef DATA
#undef TEXT
#undef STATE
