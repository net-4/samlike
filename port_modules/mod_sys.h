#if !defined(SAMLIKE_PORT_MODULES_SYS_H)
#define SAMLIKE_PORT_MODULES_SYS_H

#include "../header.h"
#include "../port_interface.h"

struct __sam_cpu_str;

#if defined(__cplusplus)
extern "C"
{
#endif

  SAMLIKE_API void sam_mod_add_system (struct __sam_cpu_str *);

#if defined(__cplusplus)
}
#endif

#endif
