/* Exercise actual auxiliary-stack initialization and macros without starting
   the Prolog engine. CTest supplies the process watchdog. */
#include "xsb_config.h"
#include <stdio.h>
#include <stdlib.h>
#include "cinterf.h"
#include "memory_xsb.h"
#include "thread_xsb.h"
#include "error_xsb.h"
#include "tries.h"

int main(void) {
  struct th_context *th = calloc(1, sizeof(*th));
  int round, i, failed = 0;
  UInteger before, category;
  if (!th) return 1;
  init_system_mutexes();
  before = mem_space_total();
  category = mem_space_size(TABLE_SPACE);
  for (round = 0; round < 20; round++) {
    init_trie_aux_areas(th);
    if (trieinstr_unif_stkptr != trieinstr_unif_stk - 1) failed = 1;
    /* Reserve far beyond capacity without forming an out-of-array pointer. */
    will_overflow_trieinstr_unif_stk(8193);
    if (trieinstr_unif_stk_size < 8193) failed = 1;
    /* Cross several capacity boundaries, then pop back to the empty marker. */
    for (i = 0; i < 32769; i++) {
      push_trieinstr_unif_stk((Cell)(i + 1));
    }
    for (i = 32768; i >= 0; i--) {
      if (*trieinstr_unif_stkptr-- != (Cell)(i + 1)) failed = 1;
    }
    if (trieinstr_unif_stkptr != trieinstr_unif_stk - 1) failed = 1;
    free_trie_aux_areas(th);
    free_trie_aux_areas(th); /* Cleanup remains safe after partial cleanup. */
    /* VarEnumerator, VarEnumerator_trail and trieinstr_vars are owned by
       free_trie_aux_areas since the worker-scratch release fix; it nulls
       them, so deallocating them here would corrupt the accounting. */
    if (mem_space_total() != before || mem_space_size(TABLE_SPACE) != category)
      failed = 1;
  }
  free(th);
  if (failed) { fputs("trie auxiliary stack mismatch\n", stderr); return 1; }
  puts("trie_auxiliary_ok");
  return 0;
}
