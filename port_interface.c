#include "port_interface.h"
#include "cpu.h"
#include "header.h"
#include "samtypes.h"
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void _pack_key (const char *, size_t, uint64_t[4]);
static uint64_t _hash_words (uint64_t[4]);
static uint64_t _mix64 (uint64_t);
static samuchar_t _keys_equal (const char[PI_MAP_MAX_KEY_LEN],
                               const uint64_t[4]);

SAMLIKE_API samuchar_t
sam_map_insert (map_t *m, const char *k, size_t l, port_node_t *v)
{
  uint64_t w[4];
  /**
   * since our max key size is 32 bytes, we can pack
   * the key into 32-byte block of 4 numbers,
   * then we compare 8 bytes together instead of 1
   * for hashing
   */

  _pack_key (k, l, w);
  uint64_t h = _hash_words (w);
  size_t idx = h & (PI_MAP_TABLE_CAP - 1);

  for (size_t i = 0; i < PI_MAP_TABLE_CAP; i++)
    {
      map_entry_t *e = &m->slots[idx];

      if (e->hash == 0)
        {
          e->hash = h;
          e->val = v;
          memcpy (e->key, w, PI_MAP_MAX_KEY_LEN);
          return 1;
        }

      if (e->hash == h && _keys_equal (e->key, w))
        {
          e->val = v; /* update existing */
          return 1;
        }

      idx = (idx + 1) & (PI_MAP_TABLE_CAP - 1);
    }

  return 0;
}

SAMLIKE_API port_callback_t
sam_map_get (map_t *m, const char *k, size_t l)
{
  uint64_t w[4];
  _pack_key (k, l, w);

  uint64_t h = _hash_words (w);
  size_t idx = h & (PI_MAP_TABLE_CAP - 1);

  for (size_t i = 0; i < PI_MAP_TABLE_CAP; i++)
    {
      const map_entry_t *e = &m->slots[idx];

      if (e->hash == 0)
        return NULL;

      if (e->hash == h && _keys_equal (e->key, w))
        return e->val ? e->val->f : NULL;

      idx = (idx + 1) & (PI_MAP_TABLE_CAP - 1);
    }

  return NULL;
}

static void
_pack_key (const char *s, size_t l, uint64_t o[4])
{
  o[0] = o[1] = o[2] = o[3] = 0;

  if (l > PI_MAP_MAX_KEY_LEN)
    l = PI_MAP_MAX_KEY_LEN;

  memcpy (o, s, l);
}

static uint64_t
_hash_words (uint64_t w[4])
{
  uint64_t h = _mix64 (
      w[0] ^ 0x9e3779b97f4a7c15ULL); /* some constant I found online */

  h = _mix64 (h ^ w[1]);
  h = _mix64 (h ^ w[2]);
  h = _mix64 (h ^ w[3]);

  return h | 1ULL; /* make sure LSB is 1 so a hash of 0 is always an empty slot
                    */
}

static uint64_t
_mix64 (uint64_t u)
{
  u ^= u >> 30;
  u *= 0xbf58476d1ce4e5b9ULL; /* what even */
  u ^= u >> 27;
  u *= 0x94d049bb133111ebULL; /* could've guessed this */
  u ^= u >> 31;
  return u;
}

static samuchar_t
_keys_equal (const char k[PI_MAP_MAX_KEY_LEN], const uint64_t w[4])
{
  uint64_t u[4];
  memcpy (u, k, PI_MAP_MAX_KEY_LEN);
  return ((u[0] ^ w[0]) | (u[1] ^ w[1]) | (u[2] ^ w[2]) | (u[3] ^ w[3])) == 0;
}

SAMLIKE_API sam_port_t
sam_port_new ()
{
  sam_port_t s = { 0 };
  s.nl = 0;
  s.port_reg[0] = s.port_reg[1] = 0;
  return s;
}

SAMLIKE_API void
sam_port_add_module (sam_port_t *p, const char *s)
{
  size_t sl = strnlen (s, 31);
  char *d = p->name[p->nl];
  memcpy (d, s, sl);
  d[sl] = '\0';

  p->nodes[p->nl].next = p->nodes[p->nl].prev = NULL;
  p->nodes[p->nl].is_up = 0;
  p->nl++;
}

SAMLIKE_API void
sam_port_add_function (sam_port_t *p, const char *m, const char *f,
                       port_callback_t v)
{
  size_t mi = 0;
  while (mi < p->nl)
    {
      if (!strcmp (p->name[mi], m))
        break;
      mi++;
    }

  if (mi == p->nl)
    return;

  if (p->nodes[mi].is_up == 0)
    {
      port_node_t n;
      n.f = v;
      n.next = NULL;
      n.prev = NULL;

      size_t fl = strnlen (f, 31);
      char *fd = n.name;
      memcpy (fd, f, fl);
      fd[fl] = '\0';

      n.is_up = 1;
      p->nodes[mi] = n;
    }
  else
    {
      port_node_t *n = malloc (sizeof (*n));
      n->f = v;

      size_t fl = strnlen (f, 31);
      char *fd = n->name;
      memcpy (fd, f, fl);
      fd[fl] = '\0';

      n->is_up = 1;
      port_node_t *pn = &p->nodes[mi];

      while (pn->is_up && pn->next != NULL)
        {
          pn = pn->next;
        }

      pn->next = n;
      n->prev = pn;
      n->next = NULL;
    }
}

SAMLIKE_API void
sam_port_call (cpu_t *c)
{
  samuchar_t a = c->ports.port_reg[SPR_PORTA];
  samchar_t b = (samchar_t)c->ports.port_reg[SPR_PORTB];

  dbg (printf ("a = %d\tb = %d\n", a, b));

  assert (a < PORTS_DIMENSION_A);

  port_node_t *nd = &c->ports.nodes[a];
  assert (nd != NULL);

  while (b > 0)
    {
      if (nd == NULL)
        {
          printf ("invalid port call\n");
          sam_exit (1);
        }

      nd = nd->next;
      b--;
    }

  if (nd == NULL)
    {
      printf ("invalid module in port\n");
      sam_exit (1);
    }

  assert (nd->f != NULL);
  nd->f (c); /* the magic line */
}
