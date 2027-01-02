#include "opcodes.h"
#include "samtypes.h"

/**
 * we use one buffer to store instruction
 * codes so memory doesn't skyrocket
 */
static struct __sam_inst_buf _inst_buffer;

#define IB (_inst_buffer)

SAMLIKE_API si_ret
sam_opc_movi (samuchar_t u, samuint_t v)
{
  IB.v[0] = OPC_MOVI;
  IB.v[1] = u;
  IB.v[5] = v & 0xFF;
  IB.v[4] = (v >> 8) & 0xFF;
  IB.v[3] = (v >> 16) & 0xFF;
  IB.v[2] = (v >> 24) & 0xFF;

  IB.len = 6;
  return &IB;
}

SAMLIKE_API si_ret
sam_opc_movrr (samuchar_t u, samuchar_t v)
{
  IB.v[0] = OPC_MOV_R_R;
  IB.v[1] = u;
  IB.v[2] = v;

  IB.len = 3;
  return &IB;
}

SAMLIKE_API si_ret
sam_opc_movrma (samuchar_t u, samuint_t v)
{
  IB.v[0] = OPC_MOV_R_MA;

  IB.v[1] = u;
  IB.v[2] = (v >> 8) & 0xFF;
  IB.v[3] = v & 0xFF;

  IB.len = 4;
  return &IB;
}

SAMLIKE_API si_ret
sam_opc_movrma_am (samuchar_t u, samuint_t v, samuchar_t p, samuchar_t q)
{
  IB.v[0] = OPC_MOV_R_MA_AM;

  IB.v[1] = u;
  IB.v[2] = (v >> 8) & 0xFF;
  IB.v[3] = v & 0xFF;
  IB.v[4] = p;
  IB.v[5] = q;

  IB.len = 6;
  return &IB;
}

SAMLIKE_API si_ret
sam_opc_movrrma (samuchar_t u, samuchar_t v)
{
  IB.v[0] = OPC_MOV_R_RMA;

  IB.v[1] = u;
  IB.v[2] = v;

  IB.len = 3;
  return &IB;
}

SAMLIKE_API si_ret
sam_opc_movrrma_am (samuchar_t u, samuchar_t v, samuchar_t p, samuchar_t q)
{
  IB.v[0] = OPC_MOV_R_RMA_AM;

  IB.v[1] = u;
  IB.v[2] = v;
  IB.v[3] = p;
  IB.v[4] = q;

  IB.len = 5;

  return &IB;
}

SAMLIKE_API si_ret
sam_opc_ret ()
{
  IB.v[0] = OPC_RET;

  IB.len = 1;
  return &IB;
}

SAMLIKE_API si_ret
sam_opc_nop ()
{
  IB.v[0] = OPC_NOP;

  IB.len = 1;
  return &IB;
}

SAMLIKE_API si_ret
sam_opc_pushr (samuchar_t u)
{
  IB.v[0] = OPC_PUSH_R;

  IB.v[1] = u;

  IB.len = 2;
  return &IB;
}

SAMLIKE_API si_ret
sam_opc_pushr2 (samuchar_t u)
{
  IB.v[0] = OPC_PUSH_R2;

  IB.v[1] = u;

  IB.len = 2;
  return &IB;
}

SAMLIKE_API si_ret
sam_opc_pushi (samuchar_t u)
{
  IB.v[0] = OPC_PUSHI;

  IB.v[1] = u;

  IB.len = 2;
  return &IB;
}

SAMLIKE_API si_ret
sam_opc_popr (samuchar_t u)
{
  IB.v[0] = OPC_POP_R;

  IB.v[1] = u;

  IB.len = 2;
  return &IB;
}

SAMLIKE_API si_ret
sam_opc_popr2 (samuchar_t u)
{
  IB.v[0] = OPC_POP_R2;

  IB.v[1] = u;

  IB.len = 2;
  return &IB;
}

SAMLIKE_API si_ret
sam_opc_jumpabs (samuint_t u)
{
  IB.v[0] = OPC_JUMP_ABS;

  IB.v[2] = u & 0xFF;
  IB.v[1] = (u >> 8) & 0xFF;

  IB.len = 3;

  return &IB;
}

SAMLIKE_API si_ret
sam_opc_addrr (samuchar_t u, samuchar_t v)
{
  IB.v[0] = OPC_ADD_R_R;

  IB.v[1] = u;
  IB.v[2] = v;

  IB.len = 3;

  return &IB;
}

SAMLIKE_API si_ret
sam_opc_subrr (samuchar_t u, samuchar_t v)
{
  IB.v[0] = OPC_SUB_R_R;

  IB.v[1] = u;
  IB.v[2] = v;

  IB.len = 3;

  return &IB;
}

SAMLIKE_API si_ret
sam_opc_addi (samuchar_t u, samuchar_t v)
{
  IB.v[0] = OPC_ADDI;

  IB.v[1] = u;
  IB.v[2] = v;

  IB.len = 3;

  return &IB;
}

SAMLIKE_API si_ret
sam_opc_addi2 (samuchar_t u, samuint_t v)
{
  IB.v[0] = OPC_ADDI2;

  IB.v[1] = u;
  IB.v[5] = v & 0xFF;
  IB.v[4] = (v >> 8) & 0xFF;
  IB.v[3] = (v >> 16) & 0xFF;
  IB.v[2] = (v >> 24) & 0xFF;

  IB.len = 6;

  return &IB;
}

SAMLIKE_API si_ret
sam_opc_call (samuint_t u)
{
  IB.v[0] = OPC_CALL;

  IB.v[2] = u & 0xFF;
  IB.v[1] = (u >> 8) & 0xFF;

  IB.len = 3;

  return &IB;
}

SAMLIKE_API si_ret
sam_opc_exit ()
{
  IB.v[0] = OPC_EXIT;

  IB.len = 1;

  return &IB;
}

SAMLIKE_API si_ret
sam_opc_lear (samuchar_t u, samuint_t v)
{
  IB.v[0] = OPC_LEA_R;

  IB.v[1] = u;
  IB.v[2] = v;

  IB.len = 3;
  return &IB;
}

SAMLIKE_API si_ret
sam_opc_learpmaam (samuchar_t u, samuchar_t v, samuchar_t p, samuchar_t q)
{
  IB.v[0] = OPC_LEA_RPMA_AM;

  IB.v[1] = u;
  IB.v[2] = v;
  IB.v[3] = p;
  IB.v[4] = q;

  IB.len = 5;
  return &IB;
}

SAMLIKE_API si_ret
sam_opc_learmmaam (samuchar_t u, samuchar_t v, samuchar_t p, samuchar_t q)
{
  IB.v[0] = OPC_LEA_RMMA_AM;

  IB.v[1] = u;
  IB.v[2] = v;
  IB.v[3] = p;
  IB.v[4] = q;

  IB.len = 5;
  return &IB;
}

SAMLIKE_API si_ret
sam_opc_subi (samuchar_t u, samuchar_t v)
{
  IB.v[0] = OPC_SUBI;

  IB.v[1] = u;
  IB.v[2] = v;

  IB.len = 3;
  return &IB;
}

SAMLIKE_API si_ret
sam_opc_subi2 (samuchar_t u, samuint_t v)
{
  IB.v[0] = OPC_SUBI2;

  IB.v[1] = u;
  IB.v[5] = v & 0xFF;
  IB.v[4] = (v >> 8) & 0xFF;
  IB.v[3] = (v >> 16) & 0xFF;
  IB.v[2] = (v >> 24) & 0xFF;

  IB.len = 6;
  return &IB;
}

SAMLIKE_API si_ret
sam_opc_cmprr (samuchar_t u, samuchar_t v)
{
  IB.v[0] = OPC_CMP_R_R;

  IB.v[1] = u;
  IB.v[2] = v;

  IB.len = 3;
  return &IB;
}

SAMLIKE_API si_ret
sam_opc_cmpri (samuchar_t u, samuchar_t v)
{
  IB.v[0] = OPC_CMP_RI;

  IB.v[1] = u;
  IB.v[2] = v;

  IB.len = 3;
  return &IB;
}

SAMLIKE_API si_ret
sam_opc_jnz (samuint_t u)
{
  IB.v[0] = OPC_JNZ;

  IB.v[1] = (u >> 8) & 0xFF;
  IB.v[2] = u & 0xFF;

  IB.len = 3;
  return &IB;
}

SAMLIKE_API si_ret
sam_opc_jz (samuint_t u)
{
  IB.v[0] = OPC_JZ;

  IB.v[1] = (u >> 8) & 0xFF;
  IB.v[2] = u & 0xFF;

  IB.len = 3;
  return &IB;
}

SAMLIKE_API si_ret
sam_opc_porta (samuchar_t u)
{
  IB.v[0] = OPC_PORTA;

  IB.v[1] = u;

  IB.len = 2;
  return &IB;
}

SAMLIKE_API si_ret
sam_opc_portb (samuchar_t u)
{
  IB.v[0] = OPC_PORTB;

  IB.v[1] = u;

  IB.len = 2;
  return &IB;
}

SAMLIKE_API si_ret
sam_opc_pcall ()
{
  IB.v[0] = OPC_PCALL;

  IB.len = 1;
  return &IB;
}

SAMLIKE_API si_ret
sam_opc_movrmar (samuchar_t u, samuchar_t v)
{
  IB.v[0] = OPC_MOV_RMA_R;

  IB.v[1] = u;
  IB.v[2] = v;

  IB.len = 3;
  return &IB;
}

SAMLIKE_API si_ret
sam_opc_movrma_amr (samuchar_t u, samuchar_t v, samuchar_t w, samuchar_t x)
{
  IB.v[0] = OPC_MOV_RMA_AM_R;

  IB.v[1] = u;
  IB.v[2] = v;
  IB.v[3] = w;
  IB.v[4] = x;

  IB.len = 5;
  return &IB;
}

SAMLIKE_API si_ret
sam_opc_movrma_ami (samuchar_t u, samuchar_t v, samuchar_t w, samuchar_t x)
{
  IB.v[0] = OPC_MOV_RMA_AM_I;

  IB.v[1] = u;
  IB.v[2] = v;
  IB.v[3] = w;
  IB.v[4] = x;

  IB.len = 5;
  return &IB;
}
