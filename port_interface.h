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

#endif
