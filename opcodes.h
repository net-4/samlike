#if !defined(SAMLIKE_OPCODES_H)
#define SAMLIKE_OPCODES_H

#include "header.h"
#include "samtypes.h"

enum Opcodes
{
  OPC_MOVI = 1,    /* mov reg, imm */
  OPC_MOV_R_R = 2, /* mov reg1, reg2 */
  OPC_LEAI = 3,    /* lea reg, imm/label */
  OPC_CALL = 4,
  OPC_RET = 5,
  OPC_NOP = 6,
  OPC_PUSH_R = 7,
  OPC_PUSHI = 8,
  OPC_POP = 9,
  OPC_JUMP_ABS = 10, /* 4-byte jump address */
  OPC_COUNT
};

#endif
