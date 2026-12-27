#if !defined(SAMLIKE_OPCODES_H)
#define SAMLIKE_OPCODES_H

#include "header.h"
#include "samtypes.h"

enum Opcodes
{
  OPC_MOVI = 1,    /* mov reg, imm32 */
  OPC_MOV_R_R = 2, /* mov reg1, reg2 */
  OPC_LEAI = 3,    /* lea reg, imm/label */
  OPC_CALL = 4,    /* call 2-byte location */
  OPC_RET = 5,     /* ret */
  OPC_NOP = 6,     /* nop */
  OPC_PUSH_R = 7,
  OPC_PUSHI = 8,
  OPC_POP = 9,
  OPC_JUMP_ABS = 10, /* 2-byte jump address */
  OPC_ADD_R_R = 11,  /* add reg1, reg2 */
  OPC_ADDI = 12,     /* add reg, imm8 */
  OPC_ADDI2 = 13,    /* add reg, imm32 */
  OPC_SUB_R_R = 14,
  OPC_EXIT = 15,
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
  SAMLIKE_API si_ret sam_opc_leai (samuchar_t, samuint_t);
  SAMLIKE_API si_ret sam_opc_jumpabs (samuint_t);
  SAMLIKE_API si_ret sam_opc_addrr (samuchar_t, samuchar_t);
  SAMLIKE_API si_ret sam_opc_addi (samuchar_t, samuchar_t);
  SAMLIKE_API si_ret sam_opc_addi2 (samuchar_t, samuint_t);
  SAMLIKE_API si_ret sam_opc_subrr (samuchar_t, samuchar_t);
  SAMLIKE_API si_ret sam_opc_call (samuint_t);
  SAMLIKE_API si_ret sam_opc_ret ();
  SAMLIKE_API si_ret sam_opc_exit ();

  /* TODO */
  SAMLIKE_API si_ret sam_opc_nop ();
  SAMLIKE_API si_ret sam_opc_pushr ();
  SAMLIKE_API si_ret sam_opc_pushi ();
  SAMLIKE_API si_ret sam_opc_pop ();

#if defined(__cplusplus)
}
#endif

#endif
