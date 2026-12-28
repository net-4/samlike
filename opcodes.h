#if !defined(SAMLIKE_OPCODES_H)
#define SAMLIKE_OPCODES_H

#include "header.h"
#include "samtypes.h"

enum Opcodes
{
  OPC_MOVI = 1,         /* mov reg, imm32 */
  OPC_MOV_R_R = 2,      /* mov reg1, reg2 */
  OPC_MOV_R_MA = 3,     /* mov reg, [2-byte address] */
  OPC_MOV_R_MA_AM = 4,  /* mov reg, [addr + p(1-byte) * q(1-byte)] */
  OPC_MOV_R_RMA = 5,    /* mov reg, [%reg] */
  OPC_MOV_R_RMA_AM = 6, /* mov reg, [%reg + p(1-byte) * q(1-byte)] */
  OPC_LEAI = 7,         /* lea reg, imm/label */
  OPC_CALL = 8,         /* call 2-byte location */
  OPC_RET = 9,          /* ret */
  OPC_NOP = 10,         /* nop */
  OPC_PUSH_R = 11,
  OPC_PUSHI = 12,
  OPC_POP = 13,
  OPC_JUMP_ABS = 14, /* 2-byte jump address */
  OPC_ADD_R_R = 15,  /* add reg1, reg2 */
  OPC_ADDI = 16,     /* add reg, imm8 */
  OPC_ADDI2 = 17,    /* add reg, imm32 */
  OPC_SUB_R_R = 18,
  OPC_EXIT = 19,
  OPC_COUNT
};

struct __sam_inst_buf
{
  samuchar_t v[31];
  samuchar_t len;
};

typedef struct __sam_inst_buf *si_ret;

#if defined(__cplusplus)
extern "C"
{
#endif

  SAMLIKE_API si_ret sam_opc_movi (samuchar_t, samuint_t);
  SAMLIKE_API si_ret sam_opc_movrr (samuchar_t, samuchar_t);
  SAMLIKE_API si_ret sam_opc_movrma (samuchar_t, samuint_t);
  SAMLIKE_API si_ret sam_opc_movrma_am (samuchar_t, samuint_t, samuchar_t,
                                        samuchar_t);
  SAMLIKE_API si_ret sam_opc_movrrma (samuchar_t, samuchar_t);
  SAMLIKE_API si_ret sam_opc_movrrma_am (samuchar_t, samuchar_t, samuchar_t,
                                         samuchar_t);
  SAMLIKE_API si_ret sam_opc_leai (samuchar_t, samuint_t);
  SAMLIKE_API si_ret sam_opc_jumpabs (samuint_t);
  SAMLIKE_API si_ret sam_opc_addrr (samuchar_t, samuchar_t);
  SAMLIKE_API si_ret sam_opc_addi (samuchar_t, samuchar_t);
  SAMLIKE_API si_ret sam_opc_addi2 (samuchar_t, samuint_t);
  SAMLIKE_API si_ret sam_opc_subrr (samuchar_t, samuchar_t);
  SAMLIKE_API si_ret sam_opc_call (samuint_t);
  SAMLIKE_API si_ret sam_opc_ret ();
  SAMLIKE_API si_ret sam_opc_exit ();
  SAMLIKE_API si_ret sam_opc_nop ();

  /* TODO */
  SAMLIKE_API si_ret sam_opc_pushr ();
  SAMLIKE_API si_ret sam_opc_pushi ();
  SAMLIKE_API si_ret sam_opc_pop ();

#if defined(__cplusplus)
}
#endif

#endif
