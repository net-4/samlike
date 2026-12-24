#include "opcodes.h"

/**
 * we use one buffer to store instruction
 * codes so memory doesn't skyrocket
 */
static struct __sam_inst _inst_buffer;

#define IB (_inst_buffer)

SAMLIKE_API si_ret
sam_opc_movi (samuchar_t u, samuint_t v)
{
  IB.v[0] = u;
  IB.v[4] = v & 0xFF;
  IB.v[3] = (v >> 8) & 0xFF;
  IB.v[2] = (v >> 16) & 0xFF;
  IB.v[1] = (v >> 24) & 0xFF;

  IB.len = 5;
  return &IB;
}

SAMLIKE_API si_ret
sam_opc_movrr (samuchar_t u, samuchar_t v)
{
  IB.v[0] = u;
  IB.v[1] = v;

  IB.len = 2;
  return &IB;
}

SAMLIKE_API si_ret
sam_opc_leai (samuchar_t u, samuint_t v)
{
  IB.v[0] = u;
  IB.v[1] = v;

  IB.len = 2;
  return &IB;
}

SAMLIKE_API si_ret
sam_opc_call ()
{
  return &IB;
}

SAMLIKE_API si_ret
sam_opc_ret ()
{
  return &IB;
}

SAMLIKE_API si_ret
sam_opc_nop ()
{
  return &IB;
}

SAMLIKE_API si_ret
sam_opc_pushr ()
{
  return &IB;
}

SAMLIKE_API si_ret
sam_opc_pushi ()
{
  return &IB;
}

SAMLIKE_API si_ret
sam_opc_pop ()
{
  return &IB;
}

SAMLIKE_API si_ret
sam_opc_jumpabs ()
{
  return &IB;
}
