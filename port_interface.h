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
 */

#endif
