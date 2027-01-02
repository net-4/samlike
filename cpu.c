#include "cpu.h"
#include "header.h"
#include "opcodes.h"
#include "sammem.h"
#include "samtypes.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static cpu_t *_cpu = NULL;

#define CPU (_cpu)
#define REG(X) (CPU->reg.v[(X) - 1])
#define MEMORY(X) (CPU->mem.v[(X)])
#define FLAGS(X) (CPU->flag.v[(X)])
#define PORTREG(X) (CPU->ports.port_reg[(X)])

#define NEXT (CPU->mem.v[++CPU->ip])

static void _emulate_one ();

static void _stack_push1 (samuchar_t);
static void _stack_push2 (samuchar_t, samuchar_t);
static void _stack_push4 (samuchar_t, samuchar_t, samuchar_t, samuchar_t);

static samuchar_t _stack_pop1 ();
static struct __sam_i2 _stack_pop2 ();
static struct __sam_i4 _stack_pop4 ();

static struct __sam_i4 _ispl (samuint_t);
static samuint_t _ijin (struct __sam_i4);
static samuint_t _ijin2 (struct __sam_i2);

static struct __sam_i4 _next4 ();
static struct __sam_i2 _next2 ();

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

  s.signals.stop = 0;

  s.ip = MEMORY_LOCATION_TEXT - 1;

  s.mem = sammem_new ();
  s.reg = sammem_reg_new ();

  s.ports = sam_port_new ();

  return s;
}

SAMLIKE_API void
sam_cpu_emulate (cpu_t *c)
{
  _cpu = c;

  REG (REG_RSP) = MEMORY_LOCATION_STACK_TOP;

  // while (MEMORY (CPU->ip + 1))
  while (!(CPU->signals.stop))
    _emulate_one ();

  printf ("stopped at ip=%d\n", CPU->ip);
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
void
_emulate_one ()
{
  samuchar_t op = CPU->mem.v[++CPU->ip];

  dbg (printf ("op = %d\n", op));

  switch (op)
    {
      /**
       * Standard MOVI moves
       * 4 bytes immediate into
       * register
       */
    case OPC_MOVI:
      {
        /* registers are 1-indexed */
        samuchar_t u = NEXT; /* register */

        samuchar_t p = NEXT;
        samuchar_t q = NEXT;
        samuchar_t r = NEXT;
        samuchar_t s = NEXT;

        samuint_t v = ((samuint_t)s) | (((samuint_t)r) << 8)
                      | (((samuint_t)q) << 16) | (((samuint_t)p) << 24);

        dbg (printf ("movi\t\tu = %d\n\t\tp = %d\n\t\tq = %d\n\t\tr = "
                     "%d\n\t\ts = %d\n\t\tv = %d\n",
                     u, p, q, r, s, v));

        if (u >= REG_COUNT)
          {
            printf ("error: invalid register.\n");
            exit (-1);
          }

        REG (u) = v;
      }
      break;

    case OPC_MOV_R_R:
      {
        samuchar_t u = NEXT;
        samuchar_t v = NEXT;

        dbg (printf ("movrr\tu = %d\tv = %d\n", u, v));

        REG (u) = REG (v);
      }
      break;

    case OPC_MOV_R_MA:
      {
        samuchar_t u = NEXT;
        struct __sam_i2 vi = _next2 ();
        samuint_t v = _ijin2 (vi);

        dbg (printf ("movrma\tu = %d\tv = %d\n", u, v));

        REG (u) = MEMORY (v);
      }
      break;

    case OPC_MOV_R_MA_AM:
      {
        samuchar_t u = NEXT;
        struct __sam_i2 vi = _next2 ();
        samuint_t v = _ijin2 (vi);

        samuchar_t p = NEXT;
        samuchar_t q = NEXT;
        samuint_t offt = p * q;

        v += offt;

        dbg (printf (
            "movrmaam\n\t\tu = %d\n\t\tv = %d\n\t\tp = %d\n\t\tq = %d\n", u, v,
            p, q));

        REG (u) = MEMORY (v);
      }
      break;

    case OPC_MOV_R_RMA:
      {
        samuchar_t u = NEXT;
        samuchar_t v = NEXT;

        dbg (printf ("movrrma\tu = %d\tv = %d\n", u, v));

        REG (u) = MEMORY (REG (v));
      }
      break;

    case OPC_MOV_R_RMA_AM:
      {
        samuchar_t u = NEXT;
        samuchar_t v = NEXT;

        samuchar_t p = NEXT;
        samuchar_t q = NEXT;
        samuint_t offt = p * q;

        dbg (printf (
            "movrrmaam\n\t\tu = %d\n\t\tv = %d\n\t\tp = %d\n\t\tq = %d\n", u,
            v, p, q));

        REG (u) = MEMORY (REG (v) + offt);
      }
      break;

    case OPC_MOV_RMA_R:
      {
        samuchar_t u = NEXT;
        samuchar_t v = NEXT;

        dbg (printf ("movrmar\n\t\tu = %d\n\t\tv = %d\n", u, v));

        MEMORY (REG (u)) = REG (v);
      }
      break;

    case OPC_MOV_RMA_AM_R:
      {
        samuchar_t u = NEXT;
        samuchar_t p = NEXT;
        samuchar_t q = NEXT;

        samuchar_t v = NEXT;

        samuint_t offt = p * q;

        dbg (printf (
            "movrmaamr\n\t\tu = %d\n\t\tp = %d\n\t\tq = %d\n\t\tv = %d\n", u,
            p, q, v));

        MEMORY (REG (u) + offt) = REG (v);
      }
      break;

    case OPC_MOV_RMA_AM_I:
      {
        samuchar_t u = NEXT;
        samuchar_t p = NEXT;
        samuchar_t q = NEXT;

        samuchar_t v = NEXT;

        samuint_t offt = p * q;

        dbg (printf (
            "movrmaami\n\t\tu = %d\n\t\tp = %d\n\t\tq = %d\n\t\tv = %d\n", u,
            p, q, v));

        MEMORY (REG (u) + offt) = (samuint_t)v;
      }
      break;

    case OPC_LEA_R:
      {
        samuchar_t u = NEXT;
        samuchar_t v = NEXT;

        dbg (printf ("lear\tu = %d\tv = %d\n", u, v));

        REG (u) = REG (v);
      }
      break;

    case OPC_LEA_RPMA_AM:
      {
        samuchar_t u = NEXT;
        samuchar_t v = NEXT;
        samuchar_t p = NEXT;
        samuchar_t q = NEXT;

        samuint_t pq = (samuint_t)p * q;

        pq = REG (v) + pq;

        REG (u) = pq;
      }
      break;

    case OPC_LEA_RMMA_AM:
      {
        samuchar_t u = NEXT;
        samuchar_t v = NEXT;
        samuchar_t p = NEXT;
        samuchar_t q = NEXT;

        samuint_t pq = (samuint_t)p * q;

        pq = REG (v) - pq;

        REG (u) = pq;
      }
      break;

    case OPC_CALL:
      {
        struct __sam_i2 v2 = _next2 ();

        /* push ip to stack */
        samuint_t oldip = CPU->ip;
        struct __sam_i4 ip_split = _ispl (CPU->ip);
        _stack_push4 (ip_split.a, ip_split.b, ip_split.c, ip_split.d);

        CPU->ip = _ijin2 (v2) - 1;

        dbg (printf (
            "call\t\tv2.a = %d\n\t\tv2.b = %d\n\t\tIP = %d\n\t\tIP_OLD = %d\n",
            v2.a, v2.b, CPU->ip, oldip));
      }
      break;

    case OPC_RET:
      {
        /* pop ip from stack */
        struct __sam_i4 ip_old = _stack_pop4 ();

        dbg (printf ("[ret] %d\t%d\t%d\t%d\n", ip_old.a, ip_old.b, ip_old.c,
                     ip_old.d));
        samuint_t ip_old_jn = _ijin (ip_old);

        dbg (printf ("ret\t\tip_old = %d\n", ip_old_jn));

        CPU->ip = ip_old_jn;
      }
      break;

    case OPC_NOP:
      {
        dbg (printf ("nop\n"));
      }
      break;

    case OPC_POP_R:
      {
        samuchar_t r = NEXT;

        REG (r) = _stack_pop1 ();
      }
      break;

    case OPC_POP_R2:
      {
        samuchar_t r = NEXT;

        assert (r < REG_COUNT);

        struct __sam_i4 p4 = _stack_pop4 ();
        samuint_t vl = _ijin (p4);

        REG (r) = vl;
      }
      break;

    case OPC_PUSH_R:
      {
        samuchar_t u = NEXT;
        dbg (printf ("pushr\t\tu = %d\n", u));

        assert (u < REG_COUNT);
        _stack_push1 (REG (u) & 0xFF);
      }
      break;

    case OPC_PUSH_R2:
      {
        samuchar_t r = NEXT;

        assert (r < REG_COUNT);

        samuint_t rv = REG (r);
        struct __sam_i4 rvi = _ispl (rv);

        /**
         * [  x  ] <-- stack top
         * [  w  ]
         * [  v  ]
         * [  u  ]
         */
        _stack_push4 (rvi.a, rvi.b, rvi.c, rvi.d);
      }
      break;

    case OPC_PUSHI:
      {
        samuchar_t u = NEXT;
        dbg (printf ("pushi\t\tu = %d\n", u));

        _stack_push1 (u);
      }
      break;

    case OPC_JUMP_ABS:
      {
        struct __sam_i2 n2 = _next2 ();
        samuint_t j = _ijin2 (n2);

        dbg (printf ("jumpabs\t\tj = %d\n", j));

        CPU->ip = j - 1;
      }
      break;

    case OPC_ADD_R_R:
      {
        samuint_t u = NEXT;
        samuint_t v = NEXT;

        samuint_t uu = REG (u);
        samuint_t vv = REG (v);

        samuint_t w = uu + vv;

        dbg (printf ("addrr\t\tu = %d\n\t\tv = %d\n\t\tuu = %d\n\t\tvv = "
                     "%d\n\t\tw = %d\n",
                     u, v, uu, vv, w));

        if (w < uu || w < vv)
          {
            /* overflow */
            FLAGS (RF_CF) = 1;
          }

        if (w == 0)
          {
            /* answer is 0 */
            FLAGS (RF_ZF) = 1;
          }

        REG (u) = w;
      }
      break;

    case OPC_ADDI:
      {
        samuint_t u = NEXT;
        samuint_t v = NEXT;

        samuint_t uu = REG (u);

        samuint_t w = uu + v;

        dbg (printf ("addi\t\tu = %d\n\t\tv = %d\n\t\tuu = %d\n\t\tw = %d\n",
                     u, v, uu, w));

        if (w < uu || w < v)
          {
            /* overflow */
            FLAGS (RF_CF) = 1;
          }

        if (w == 0)
          {
            /* answer is 0 */
            FLAGS (RF_ZF) = 1;
          }

        REG (u) = w;
      }
      break;

    case OPC_ADDI2:
      {
        samuint_t u = NEXT;

        struct __sam_i4 vr = _next4 ();
        samuint_t v = _ijin (vr);

        samuint_t uu = REG (u);

        samuint_t w = uu + v;

        dbg (printf ("addi2\t\tu = %d\n\t\tv = %d\n\t\tuu = %d\n\t\tw = %d\n",
                     u, v, uu, w));

        if (w < uu || w < v)
          {
            /* overflow */
            FLAGS (RF_CF) = 1;
          }

        if (w == 0)
          {
            /* answer is 0 */
            FLAGS (RF_ZF) = 1;
          }

        REG (u) = w;
      }
      break;

    case OPC_SUB_R_R:
      {
        samuint_t u = NEXT;
        samuint_t v = NEXT;

        samuint_t uu = REG (u);
        samuint_t vv = REG (v);

        samuint_t w = uu - vv;

        dbg (printf ("subrr\t\tu = %d\n\t\tv = %d\n\t\tuu = %d\n\t\tvv = "
                     "%d\n\t\tw = %d\n",
                     u, v, uu, vv, w));

        if (uu < vv)
          {
            /* overflow */
            FLAGS (RF_CF) = 1;
          }

        if (w == 0)
          {
            FLAGS (RF_ZF) = 1;
          }

        REG (u) = w;
      }
      break;

    case OPC_SUBI:
      {
        samuint_t u = NEXT;
        samuint_t v = NEXT;

        samuint_t uu = REG (u);

        samuint_t w = uu - v;

        dbg (printf ("subi\t\tu = %d\n\t\tv = %d\n\t\tuu = %d\n\t\tw = %d\n",
                     u, v, uu, w));

        if (uu < v)
          {
            /* overflow */
            FLAGS (RF_CF) = 1;
          }

        if (w == 0)
          {
            /* answer is 0 */
            FLAGS (RF_ZF) = 1;
          }

        REG (u) = w;
      }
      break;

    case OPC_SUBI2:
      {
        samuint_t u = NEXT;

        struct __sam_i4 vr = _next4 ();
        samuint_t v = _ijin (vr);

        samuint_t uu = REG (u);

        samuint_t w = uu - v;

        dbg (printf ("subi2\t\tu = %d\n\t\tv = %d\n\t\tuu = %d\n\t\tw = %d\n",
                     u, v, uu, w));

        if (uu < v)
          {
            /* overflow */
            FLAGS (RF_CF) = 1;
          }

        if (w == 0)
          {
            /* answer is 0 */
            FLAGS (RF_ZF) = 1;
          }

        REG (u) = w;
      }
      break;

    case OPC_CMP_R_R:
      {
        samuint_t u = NEXT;
        samuint_t v = NEXT;

        u = REG (u);
        v = REG (v);

        samuint_t uv = u - v;

        /**
         * ideally, CMP updates
         * all 6 sign flags (CF, OF, ZF, SF, AF, PF
         *
         * we will build gradually
         */
        FLAGS (RF_CF) = u < v ? 1 : 0;
        FLAGS (RF_ZF) = uv == 0 ? 1 : 0;
        FLAGS (RF_SF) = (uv >> 31) & 1;
        FLAGS (RF_OF) = (((u ^ v) & (u ^ uv)) & ((samuint_t)1 << 31)) != 0;
        FLAGS (RF_AF) = ((u ^ v ^ uv) & 0x10) != 0;

        samuchar_t p = uv & 0xFF;
        p ^= p >> 4;
        p ^= p >> 2;
        p ^= p >> 1;
        FLAGS (RF_PF) = (~p) & 1;
      }
      break;

    case OPC_CMP_RI:
      {
        samuint_t u = NEXT;
        samuint_t v = NEXT;

        u = REG (u);

        samuint_t uv = u - v;

        /**
         * ideally, CMP updates
         * all 6 sign flags (CF, OF, ZF, SF, AF, PF
         *
         * we will build gradually
         */
        FLAGS (RF_CF) = u < v ? 1 : 0;
        FLAGS (RF_ZF) = uv == 0 ? 1 : 0;
        FLAGS (RF_SF) = (uv >> 31) & 1;
        FLAGS (RF_OF) = (((u ^ v) & (u ^ uv)) & ((samuint_t)1 << 31)) != 0;
        FLAGS (RF_AF) = ((u ^ v ^ uv) & 0x10) != 0;

        samuchar_t p = uv & 0xFF;
        p ^= p >> 4;
        p ^= p >> 2;
        p ^= p >> 1;
        FLAGS (RF_PF) = (~p) & 1;
      }
      break;

    case OPC_JZ:
      {
        struct __sam_i2 vi = _next2 ();
        samuint_t v = _ijin2 (vi);

        if (FLAGS (RF_ZF) == 1)
          {
            CPU->ip = v - 1;
          }
      }
      break;

    case OPC_JNZ:
      {
        struct __sam_i2 vi = _next2 ();
        samuint_t v = _ijin2 (vi);

        if (FLAGS (RF_ZF) == 0)
          {
            CPU->ip = v - 1;
          }
      }
      break;

    case OPC_EXIT:
      {
        CPU->signals.stop = 1;
      }
      break;

    case OPC_PORTA:
      {
        samuchar_t u = NEXT;
        PORTREG (SPR_PORTA) = u;
      }
      break;

    case OPC_PORTB:
      {
        samuchar_t u = NEXT;
        PORTREG (SPR_PORTB) = u;
      }
      break;

    case OPC_PCALL:
      {
        sam_port_call (CPU);
      }
      break;

    default:
      break;
    }
}

static void
_stack_push1 (samuchar_t u)
{
  samuint_t rsp = REG (REG_RSP);

  MEMORY (rsp) = u;
  REG (REG_RSP) = rsp - 1;
}

static void
_stack_push2 (samuchar_t u, samuchar_t v)
{
  samuint_t rsp = REG (REG_RSP);

  _stack_push1 (u);
  _stack_push1 (v);

  assert (REG (REG_RSP) == rsp - 2);
}

static void
_stack_push4 (samuchar_t u, samuchar_t v, samuchar_t w, samuchar_t x)
{
  samuint_t rsp = REG (REG_RSP);

  _stack_push2 (u, v);
  _stack_push2 (w, x);

  assert (REG (REG_RSP) == rsp - 4);
}

static struct __sam_i4
_ispl (samuint_t i)
{
  struct __sam_i4 r;

#if MEMORY_ENDIANNESS == MEMORY_ENDIANNESS_BIG
  r.d = i & 0xFF;
  r.c = (i >> 8) & 0xFF;
  r.b = (i >> 16) & 0xFF;
  r.a = (i >> 24) & 0xFF;
#elif MEMORY_ENDIANNESS == MEMORY_ENDIANNESS_LITTLE
  r.a = i & 0xFF;
  r.b = (i >> 8) & 0xFF;
  r.c = (i >> 16) & 0xFF;
  r.d = (i >> 24) & 0xFF;
#endif

  return r;
}

static samuint_t
_ijin (struct __sam_i4 i)
{
  samuint_t v;

#if MEMORY_ENDIANNESS == MEMORY_ENDIANNESS_BIG
  v = i.d;
  v |= ((samuint_t)i.c) << 8;
  v |= ((samuint_t)i.b) << 16;
  v |= ((samuint_t)i.a) << 24;
#elif MEMORY_ENDIANNESS == MEMORY_ENDIANNESS_LITTLE
  v = i.a;
  v |= ((samuint_t)i.b) << 8;
  v |= ((samuint_t)i.c) << 16;
  v |= ((samuint_t)i.d) << 24;
#endif

  return v;
}

static samuint_t
_ijin2 (struct __sam_i2 i)
{
  samuint_t v;

#if MEMORY_ENDIANNESS == MEMORY_ENDIANNESS_BIG
  v = i.b;
  v |= ((samuint_t)i.a) << 8;
#elif MEMORY_ENDIANNESS == MEMORY_ENDIANNESS_LITTLE
  v = i.a;
  v |= ((samuint_t)i.b) << 8;
#endif

  return v;
}

static samuchar_t
_stack_pop1 ()
{
  samuint_t rsp = REG (REG_RSP);
  samuchar_t u = MEMORY (++rsp);

  REG (REG_RSP) = rsp;
  return u;
}

static struct __sam_i2
_stack_pop2 ()
{
  samuint_t rsp = REG (REG_RSP);

  samuchar_t u = _stack_pop1 (), v = _stack_pop1 ();
  struct __sam_i2 r = { .a = u, .b = v };

  assert (REG (REG_RSP) == rsp + 2);

  return r;
}
static struct __sam_i4
_stack_pop4 ()
{
  samuint_t rsp = REG (REG_RSP);

  struct __sam_i2 u = _stack_pop2 (), v = _stack_pop2 ();
  struct __sam_i4 r = { .a = v.b, .b = v.a, .c = u.b, .d = u.a };

  assert (REG (REG_RSP) == rsp + 4);

  return r;
}

static struct __sam_i4
_next4 ()
{
  samuchar_t u, v, w, x;

  u = NEXT;
  v = NEXT;
  w = NEXT;
  x = NEXT;

  struct __sam_i4 r;
  r.a = u;
  r.b = v;
  r.c = w;
  r.d = x;

  return r;
}

static struct __sam_i2
_next2 ()
{
  samuchar_t u, v;

  u = NEXT;
  v = NEXT;

  struct __sam_i2 r;
  r.a = u;
  r.b = v;

  return r;
}

SAMLIKE_API samuchar_t *
sam_cpu_append_insts (struct __sam_inst_buf *b, samuchar_t *s)
{
  memcpy (s, b->v, b->len);

  return s + b->len;
}
