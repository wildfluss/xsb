/* Pending interrupt roots must be relocated when dead heap cells are removed.
   A native fixture can inspect both roots before any WAM dispatch consumes
   the pending chain, and require actual compaction rather than only marking. */
#include "xsb_config.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cinterf.h"
#include "context.h"
#include "register.h"
#include "heap_xsb.h"
#include "memory_xsb.h"
#include "heap_defs_xsb.h"
#include "subp.h"
#include "flag_defs_xsb.h"
#include "flags_xsb.h"

static int check_chain(CTXTdecl)
{
  Cell link = int_head;
  int i;
  for (i = 1; i <= 2; i++) {
    CPtr node, pair;
    if (!islist(link)) return 0;
    node = clref_val(link);
    if (node < (CPtr)glstack.low || node >= hreg - 1 || !islist(cell(node))) return 0;
    pair = clref_val(cell(node));
    if (pair < (CPtr)glstack.low || pair >= hreg - 1 ||
        cell(pair) != makeint(i) || cell(pair+1) != makeint(i+10)) return 0;
    if (i == 2) return link == int_tail && isref(cell(node+1));
    link = cell(node+1);
  }
  return 0;
}

int main(int argc, char **argv)
{
#ifdef MULTI_THREAD
  th_context *th;
#endif
  CPtr before;
  size_t old_size;
  char *init_string;
  int i, collector, failed, check_globalvar;
  if (argc != 3 && argc != 4) return 2;
  check_globalvar = argc == 4 && !strcmp(argv[3], "globalvar");
  if (argc == 4 && !check_globalvar) return 2;
  if (!strcmp(argv[2], "sliding")) collector = SLIDING_GC;
  else if (!strcmp(argv[2], "copying")) collector = COPYING_GC;
  else if (!strcmp(argv[2], "indirection")) collector = INDIRECTION_SLIDE_GC;
  else return 2;
  init_string = malloc(strlen(argv[1]) + 3);
  if (!init_string) return 2;
  sprintf(init_string, "\"%s\"", argv[1]);
  i = xsb_init_string(init_string);
  free(init_string);
  if (i != XSB_SUCCESS) return 2;
#ifdef MULTI_THREAD
  th = xsb_get_main_thread();
#endif
  if (xsb_command_string(CTXTc "true.") != XSB_SUCCESS) return 2;
  pflags[GARBAGE_COLLECT] = collector;
  /* A bound fixed-address root must survive even when its value does not
     itself point to a heap cell. No WAM register roots this sentinel. */
  if (check_globalvar) bld_int((CPtr)glstack.low + 2, 314159);
  glstack_ensure_space(CTXTc 8200 * sizeof(Cell), 0);
  for (i = 0; i < 8192; i++) {
    bld_int(hreg, 123);
    hreg++;
  }
  add_interrupt(CTXTc makeint(1), makeint(11));
  add_interrupt(CTXTc makeint(2), makeint(12));
  /* Exercise a real expansion while the synthetic interrupt is pending. */
  old_size = glstack.size;
  glstack_realloc(CTXTc old_size * 2, 0);
  if (glstack.size <= old_size || !check_chain(CTXT))
    return 1;
  before = clref_val(int_head);
  gc_heap(CTXTc 0, FALSE);
  failed = !check_chain(CTXT) || clref_val(int_head) == before;
  /* Do not dispatch the synthetic payload as an attributed-variable handler. */
  bld_free(int_head_addr);
  bld_free(int_tail_addr);
  if (failed)
    fprintf(stderr, "%s: pending interrupt roots were not relocated intact\n", argv[2]);
  if (check_globalvar) {
    if (hreg < (CPtr)glstack.low + 3 ||
        cell((CPtr)glstack.low + 2) != makeint(314159)) {
      fprintf(stderr, "%s: fixed-address globalvar cell was lost\n", argv[2]);
      failed = 1;
    }
    bld_free((CPtr)glstack.low + 2);
  }
  if (xsb_close(CTXT) != XSB_SUCCESS) failed = 1;
  if (failed) return 1;
  puts(check_globalvar ? "globalvar_root_gc_ok" : "interrupt_root_gc_ok");
  return 0;
}
