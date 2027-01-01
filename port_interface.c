#include "port_interface.h"
#include "samtypes.h"
#include <stdint.h>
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
}

static void
_pack_key (const char *s, size_t l, uint64_t o[4])
{
  o[0] = o[1] = o[2] = o[3];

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
  uint64_t u[64];
  memcpy (u, k, PI_MAP_MAX_KEY_LEN);
  return ((u[0] ^ w[0]) | (u[1] ^ w[1]) | (u[2] ^ w[2]) | (u[3] ^ w[3])) == 0;
}
