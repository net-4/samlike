#if !defined(SAMLIKE_SAMCODE_STATE_H)
#define SAMLIKE_SAMCODE_STATE_H

#include "../cpu.h"
#include "../header.h"

enum _sc_CurrentSection
{
  _sccs_TEXT = 1,
  _sccs_DATA = 2,
  _sccs_COUNT
};

typedef struct _sc_state_str
{
  enum _sc_CurrentSection cs;

  char *code;
  const char *code_start; // pointer to start of code

  cpu_t *cpu;

} sc_state_t;

#if defined(__cplusplus)
extern "C"
{
#endif

  SAMLIKE_API sc_state_t sc_new (char *, const char *, cpu_t *);

#if defined(__cplusplus)
}
#endif

#endif
