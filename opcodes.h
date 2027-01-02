#if !defined(SAMLIKE_OPCODES_H)
#define SAMLIKE_OPCODES_H

#include "header.h"
#include "samtypes.h"

/**
 * after adding an instruction here:
 * - add a generator function in this file (define it in opcodes.c)
 * - implement it in cpu.c
 * - add translation layer in state.c
 * - add size determination in sc_preprocess (state.c)
 * - test everything
 */
enum Opcodes
{
  OPC_MOVI = 1,         /* mov reg, imm32 */
  OPC_MOV_R_R = 2,      /* mov reg1, reg2 */
  OPC_MOV_R_MA = 3,     /* mov reg, [2-byte address] */
  OPC_MOV_R_MA_AM = 4,  /* mov reg, [addr + p(1-byte) * q(1-byte)] */
  OPC_MOV_R_RMA = 5,    /* mov reg, [%reg] */
  OPC_MOV_R_RMA_AM = 6, /* mov reg, [%reg + p(1-byte) * q(1-byte)] */
  OPC_MOV_RMA_R = 7,    /* mov [%reg], reg */
  OPC_MOV_RMA_AM_R = 8, /* mov [%reg + p(1-byte) * q(1-byte)], reg */
  OPC_MOV_RMA_AM_I = 9, /* mov [%reg + p(1-byte) * q(1-byte)], imm8 */
  OPC_LEA_R = 10,       /* lea reg1, [reg2] */
  OPC_LEA_RPMA_AM = 11, /* lea reg1, [reg2 + p(1-byte) * q(1-byte)] */
  OPC_LEA_RMMA_AM = 12, /* lea reg1, [reg2 - p(1-byte) * q(1-byte)] */
  OPC_CALL = 13,        /* call 2-byte location */
  OPC_RET = 14,         /* ret */
  OPC_NOP = 15,         /* nop */
  OPC_PUSH_R = 16,      /* push reg.lowest_byte */
  OPC_PUSH_R2 = 17,     /* push reg.all_bytes */
  OPC_PUSHI = 18,       /* push imm8 */
  OPC_POP_R = 19,       /* pop r.one-byte */
  OPC_POP_R2 = 20,      /* pop r.4_bytes */
  OPC_JUMP_ABS = 21,    /* 2-byte jump address */
  OPC_ADD_R_R = 22,     /* add reg1, reg2 */
  OPC_ADDI = 23,        /* add reg, imm8 */
  OPC_ADDI2 = 24,       /* add2 reg, imm32 */
  OPC_SUB_R_R = 25,     /* sub reg1, reg2 */
  OPC_SUBI = 26,        /* sub reg, imm8 */
  OPC_SUBI2 = 27,       /* sub2 reg, imm32  */
  OPC_EXIT = 28,        /* exit */
  OPC_CMP_R_R = 29,     /* cmp reg1, reg2 */
  OPC_CMP_RI = 30,      /* cmp reg1, imm8 */
  OPC_JNZ = 31,         /* jnz 2-byte address */
  OPC_JZ = 32,          /* jz 2-byte-address */
  OPC_PORTA = 33,       /* porta imm8 */
  OPC_PORTB = 34,       /* portb imm8 */
  OPC_PCALL = 35,       /* pcall */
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
  SAMLIKE_API si_ret sam_opc_movrmar (samuchar_t, samuchar_t);
  SAMLIKE_API si_ret sam_opc_movrma_amr (samuchar_t, samuchar_t, samuchar_t,
                                         samuchar_t);
  SAMLIKE_API si_ret sam_opc_movrma_ami (samuchar_t, samuchar_t, samuchar_t,
                                         samuchar_t);
  SAMLIKE_API si_ret sam_opc_lear (samuchar_t, samuint_t);
  SAMLIKE_API si_ret sam_opc_learpmaam (samuchar_t, samuchar_t, samuchar_t,
                                        samuchar_t);
  SAMLIKE_API si_ret sam_opc_learmmaam (samuchar_t, samuchar_t, samuchar_t,
                                        samuchar_t);
  SAMLIKE_API si_ret sam_opc_jumpabs (samuint_t);
  SAMLIKE_API si_ret sam_opc_addrr (samuchar_t, samuchar_t);
  SAMLIKE_API si_ret sam_opc_addi (samuchar_t, samuchar_t);
  SAMLIKE_API si_ret sam_opc_addi2 (samuchar_t, samuint_t);
  SAMLIKE_API si_ret sam_opc_subrr (samuchar_t, samuchar_t);
  SAMLIKE_API si_ret sam_opc_subi (samuchar_t, samuchar_t);
  SAMLIKE_API si_ret sam_opc_subi2 (samuchar_t, samuint_t);
  SAMLIKE_API si_ret sam_opc_call (samuint_t);
  SAMLIKE_API si_ret sam_opc_ret ();
  SAMLIKE_API si_ret sam_opc_exit ();
  SAMLIKE_API si_ret sam_opc_nop ();
  SAMLIKE_API si_ret sam_opc_cmprr (samuchar_t, samuchar_t);
  SAMLIKE_API si_ret sam_opc_cmpri (samuchar_t, samuchar_t);
  SAMLIKE_API si_ret sam_opc_jnz (samuint_t);
  SAMLIKE_API si_ret sam_opc_jz (samuint_t);
  SAMLIKE_API si_ret sam_opc_pushr (samuchar_t);
  SAMLIKE_API si_ret sam_opc_pushr2 (samuchar_t);
  SAMLIKE_API si_ret sam_opc_pushi (samuchar_t);
  SAMLIKE_API si_ret sam_opc_popr (samuchar_t);
  SAMLIKE_API si_ret sam_opc_popr2 (samuchar_t);
  SAMLIKE_API si_ret sam_opc_porta (samuchar_t);
  SAMLIKE_API si_ret sam_opc_portb (samuchar_t);
  SAMLIKE_API si_ret sam_opc_pcall ();

#if defined(__cplusplus)
}
#endif

#endif
