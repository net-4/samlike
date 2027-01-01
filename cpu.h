#if !defined(SAMLIKE_CPU_H)
#define SAMLIKE_CPU_H

#include "header.h"
#include "opcodes.h"
#include "port_interface.h"
#include "sammem.h"
#include "samtypes.h"

enum RegisterFlags
{
  RF_CF = 1,
  RF_ZF = 2,
  RF_SF = 3,
  RF_OF = 4,
  RF_PF = 5,
  RF_AF = 6,
  RF_COUNT
};

typedef struct __sam_rf_str
{
  samint_t v[RF_COUNT];

} flags_t;

typedef struct __sam_cpu_str
{
  sammem_t mem;
  reg_t reg;

  flags_t flag;

  samuint_t ip;

  sam_port_t ports;

  struct
  {
    samuchar_t stop;

  } signals;

} cpu_t;

struct __sam_i2
{
  samuchar_t a;
  samuchar_t b;
};

struct __sam_i4
{
  samuchar_t a;
  samuchar_t b;
  samuchar_t c;
  samuchar_t d;
};

#if defined(__cplusplus)
extern "C"
{
#endif

  SAMLIKE_API flags_t sam_flags_new ();

  SAMLIKE_API cpu_t sam_cpu_new ();

  SAMLIKE_API void sam_cpu_emulate (cpu_t *);

  SAMLIKE_API samuchar_t *sam_cpu_append_insts (struct __sam_inst_buf *,
                                                samuchar_t *);

#if defined(__cplusplus)
}
#endif

#endif
