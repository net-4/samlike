#include "opcodes.h"

/**
 * we use one buffer to store instruction
 * codes so memory doesn't skyrocket
 */
static struct __sam_inst _inst_buffer;

SAMLIKE_API si_ret
sam_opc_movi (samuchar_t u, samuint_t v)
{
}

SAMLIKE_API si_ret
sam_opc_movrr (samuchar_t u, samuchar_t v)
{
}

SAMLIKE_API si_ret
sam_opc_leai (samuchar_t u, samuint_t v)
{
}
