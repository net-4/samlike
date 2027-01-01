#include "samtypes.h"
#include <stdalign.h>
#include <stddef.h>
#include <stdint.h>
#if !defined(SAMLIKE_PORT_INTERFACE_H)
#define SAMLIKE_PORT_INTERFACE_H

/**
 * ports are the reason why samlike exists.
 * they help route essential functionality to the C-side backend
 * where otherwise separate instructions would have been required.
 *
 * we begin with two (2) port interfaces for every VM instance:
 * - port `A`: mostly refers to a module "name"
 * - port `B`: mostly refers to a function in module "A"
 *
 * question:
 * > what should be the dimensions of A and B?
 *
 * I like to assume there are a limited set of modules, but an
 * infinite set of functions.
 * we can only afford some infinites, in general, but none in this case.
 * we use a linked list
 */

#include "header.h"

struct __sam_cpu_str;

/* initial set of 12 modules */
#define PORTS_DIMENSION_A (12)

/**
 * we need to define:
 * - input state: what the functions take as inputs
 * - output state: what they give out
 *
 * input state
 * traditionally we can specify, from a set of flags,
 * the data the function needs to work on.
 * but it's not always possible to specify explicitly any and
 * every form of data to be required by the function (imagine
 * it needs a set of bytes from the stack, it is difficult to
 * categorize it into static and dynamic sets.
 * if we pass the entire cpu (`cpu_t *`) to the function, we risk
 * too much and transfer too much of the power to the function.
 * while I like the idea, this is not exactly API-friendly principle (but a
 * good start) NOTE: we can think of passing an immutable reference (`const
 * cpu_t *`), but that would completely restrict functions from modifying data,
 * even when necessary
 * for v1, we pass the cpu instance as input
 *
 * output state
 * since we are passing the cpu instance, currently we don't need
 * to return anything.
 * in future, we might return an integer that goes in %rax
 */

typedef void (*port_callback_t) (struct __sam_cpu_str *);

typedef struct __sam_port_node
{
  samuchar_t is_up;
  char name[32];
  port_callback_t f;

  struct __sam_port_node *next;
  struct __sam_port_node *prev;

} port_node_t;

/**
 * for fast key access, we define a hash table.
 * built for ~1k keys, might need to optimize when
 * demand increases
 *
 * as of 1 Jan 2027, the map is not integrated.
 * NOTE: remove this note when map is integrated.
 */
#define PI_MAP_TABLE_CAP (2048)
#define PI_MAP_MAX_KEY_LEN (32)

typedef struct __sam_map_entry_str
{
  alignas (64) uint64_t hash;
  char key[PI_MAP_MAX_KEY_LEN];
  port_node_t *val;

} map_entry_t;

typedef struct __sam_map_str
{
  map_entry_t slots[PI_MAP_TABLE_CAP];

} map_t;

enum SamlikePortRegisters
{
  SPR_PORTA,
  SPR_PORTB,
  SPR_PORTCOUNT,
};

typedef struct __sam_port_str
{
  port_node_t nodes[PORTS_DIMENSION_A];
  char name[PORTS_DIMENSION_A][32];

  size_t nl;

  samuchar_t port_reg[SPR_PORTCOUNT];

} sam_port_t;

#if defined(__cplusplus)
extern "C"
{
#endif

  SAMLIKE_API samuchar_t sam_map_insert (map_t *, const char *, size_t,
                                         port_node_t *);

  SAMLIKE_API port_callback_t sam_map_get (map_t *, const char *, size_t);

  SAMLIKE_API sam_port_t sam_port_new ();
  SAMLIKE_API void sam_port_add_module (sam_port_t *, const char *);
  SAMLIKE_API void sam_port_add_function (sam_port_t *, const char *,
                                          const char *, port_callback_t);

#if defined(__cplusplus)
}
#endif

#endif
