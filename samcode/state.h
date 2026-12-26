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

struct _sc_labelname_str
{
  char name[32];
  samuint_t v;
};

typedef struct
{
  struct _sc_labelname_str *v;
  samuint_t v_len;
  samuint_t v_cap;

} sc_name_t;

#define SAMCODE_NAMES_CAP 32

typedef struct _sc_state_str
{
  enum _sc_CurrentSection cs;

  char *code;
  const char *code_start; // pointer to start of code

  cpu_t *cpu;

  sc_name_t names;

  samuchar_t *data_start;
  samuchar_t *data_cur;

  samuchar_t *text_start;
  samuchar_t *text_cur;

  struct
  {
    samuchar_t stop;

  } signals;

} sc_state_t;

#if defined(__cplusplus)
extern "C"
{
#endif

  SAMLIKE_API sc_state_t sc_new (char *, const char *, cpu_t *);
  SAMLIKE_API sc_name_t sc_names_new ();

  SAMLIKE_API void sc_preprocess (sc_state_t *);
  SAMLIKE_API void sc_init (sc_state_t *);

#if defined(__cplusplus)
}
#endif

#endif
