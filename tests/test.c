#include "cpu.h"
#include "opcodes.h"
#include "samcode/state.h"
#include "samlike.h"
#include "sammem.h"
#include "samtypes.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int ARGC;
char **ARGV;

char *
_read_file (char *n)
{
  FILE *f = fopen (n, "rb");

  if (fseek (f, 0, SEEK_END))
    {
      printf ("seek_end err\n");
      fclose (f);
      return NULL;
    }

  long t = ftell (f);

  if (fseek (f, 0, SEEK_SET) != 0)
    {
      printf ("seek_set err\n");
      fclose (f);
      return NULL;
    }

  char *buf = malloc ((size_t)t + 1);
  if (buf == NULL)
    {
      printf ("buffer alloc err\n");
      fclose (f);
      return NULL;
    }

  size_t br = fread (buf, 1, (size_t)t, f);

  if (br != (size_t)t)
    {
      printf ("file_read err\n");
      fclose (f);
      return NULL;
    }

  buf[br] = '\0';
  fclose (f);

  return buf;
}

void
test1 ()
{
  cpu_t c = sam_cpu_new ();

  samuchar_t *p = &c.mem.v[MEMORY_LOCATION_TEXT];

  if (0)
    {
      p = sam_cpu_append_insts (sam_opc_movi (5, 12), p);
      p = sam_cpu_append_insts (sam_opc_movi (6, 37), p);
      // p = sam_cpu_append_insts (sam_opc_jumpabs (MEMORY_LOCATION_TEXT - 1),
      // p);
      p = sam_cpu_append_insts (sam_opc_addrr (5, 6), p);
      p = sam_cpu_append_insts (sam_opc_addi (5, 11), p);
      p = sam_cpu_append_insts (sam_opc_addi2 (5, 600), p);
      p = sam_cpu_append_insts (sam_opc_call (MEMORY_LOCATION_TEXT), p);

      p = sam_cpu_append_insts (sam_opc_exit (), p);
    }

  if (1)
    {
      p = sam_cpu_append_insts (
          sam_opc_jumpabs (MEMORY_LOCATION_TEXT + 2 + 1 + 1 + 4 + 1 + 2 + 1),
          p);
      p = sam_cpu_append_insts (sam_opc_movi (5, 20), p);
      p = sam_cpu_append_insts (sam_opc_addi (5, 5), p);
      p = sam_cpu_append_insts (sam_opc_ret (), p);

      p = sam_cpu_append_insts (sam_opc_call (MEMORY_LOCATION_TEXT + 1 + 2),
                                p);

      p = sam_cpu_append_insts (sam_opc_exit (), p);
    }

  for (int i = MEMORY_LOCATION_TEXT; i < 25 + MEMORY_LOCATION_TEXT; i++)
    printf ("%d   ", c.mem.v[i]);

  printf ("\n");
  sam_cpu_emulate (&c);

  for (int i = 0; i < REG_COUNT; i++)
    printf ("%d = %d\n", i + 1, c.reg.v[i]);
}

void
test2 ()
{
  /* char *code
      = ".data:\n\tvar: db 20, 30\nvar2: db \"Hello, World!\", "
        "0\n.text:\n\tmov r2, 12\n\tmov r0, r2\n\tmov r5, [var]\n\texit";
 */

  char *code = _read_file (ARGV[1]);
  cpu_t c = sam_cpu_new ();

  sc_state_t s = sc_new (code, (const char *)code, &c);

  sc_preprocess (&s);
  sc_init ();

  for (int i = 0; i < 30; i++)
    printf ("%d  ", c.mem.v[i]);

  printf ("\n");

  for (int i = 0; i < s.names.v_len; i++)
    {
      printf ("(%s) = [%d]\n", s.names.v[i].name, s.names.v[i].v);
    }

  for (int i = 0; i < 30; i++)
    printf ("%d ", c.mem.v[MEMORY_LOCATION_TEXT + i]);

  printf ("\n======= EMULATING CPU =======\n");
  sam_cpu_emulate (&c);

  for (int i = 0; i < REG_COUNT; i++)
    printf ("%d = %d\n", i + 1, c.reg.v[i]);

  free (code);
}

void
_test_fun (cpu_t *c)
{
  printf ("inside test fun\n");
}

void
test3 ()
{
  char *code = _read_file (ARGV[1]);
  cpu_t c = sam_cpu_new ();

  sam_port_add_module (&c.ports, "system");
  sam_port_add_function (&c.ports, "system", "test", _test_fun);

  sc_state_t s = sc_new (code, (const char *)code, &c);

  sc_preprocess (&s);
  sc_init ();

  for (int i = 0; i < 30; i++)
    printf ("%d  ", c.mem.v[i]);

  printf ("\n");

  for (int i = 0; i < s.names.v_len; i++)
    {
      printf ("(%s) = [%d]\n", s.names.v[i].name, s.names.v[i].v);
    }

  for (int i = 0; i < 30; i++)
    printf ("%d ", c.mem.v[MEMORY_LOCATION_TEXT + i]);

  printf ("\n======= EMULATING CPU =======\n");
  sam_cpu_emulate (&c);

  for (int i = 0; i < REG_COUNT; i++)
    printf ("%d = %d\n", i + 1, c.reg.v[i]);

  free (code);
}

int
main (int argc, char **argv)
{
  ARGC = argc;
  ARGV = argv;

  test3 ();

  return 0;
}
