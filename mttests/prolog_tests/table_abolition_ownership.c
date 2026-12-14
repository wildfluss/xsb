/* Private variant frames must return to their worker's pool, even after
   another operation has changed the current trie allocation mode. */
#include "xsb_config.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include "cinterf.h"
#include "memory_xsb.h"
#include "thread_xsb.h"
#include "error_xsb.h"
#include "tries.h"
#include "tr_utils.h"

#define WORKERS 8
#define ROUNDS 2000
static pthread_mutex_t gate = PTHREAD_MUTEX_INITIALIZER;

static void *frame_worker(void *unused) {
  struct th_context *th = calloc(1, sizeof(*th));
  Structure_Manager manager = SM_InitDecl(variant_subgoal_frame,
                                         SUBGOAL_FRAMES_PER_BLOCK, "test frames");
  TableInfoFrame table = {0};
  VariantSF frame, reused;
  int round, failed = 0;
  (void)unused;
  if (!th) return (void *)1;
  private_smVarSF = &manager;
  pthread_mutex_lock(&gate);
  pthread_mutex_unlock(&gate);
  for (round = 0; round < ROUNDS; round++) {
    SM_AllocateStruct(manager,frame);
    memset(frame, 0, sizeof(*frame));
    subg_sf_type(frame) = PRIVATE_VARIANT_PRODUCER_SFT;
    subg_tif_ptr(frame) = &table;
    TIF_Subgoals(&table) = frame;
    threads_current_sm = (round & 1) ? PRIVATE_SM : SHARED_SM;
    FreeProducerSF(frame);
    /* Check before allocating again: the defective macro corrupts the
       global pool instead, so failure is deterministic even without TSan. */
    if (SM_FreeList(manager) != frame || TIF_Subgoals(&table) != NULL) {
      failed = 1;
      break;
    }
    SM_AllocateStruct(manager,reused);
    if (reused != frame) failed = 1;
    SM_DeallocateStruct(manager,reused);
  }
  SM_ReleaseResources(manager);
  pthread_mutex_destroy(&manager.sm_lock);
  free(th);
  return failed ? (void *)1 : NULL;
}

int main(void) {
  pthread_t workers[WORKERS];
  int count = 0, i, failed = 0;
  void *status;
  UInteger before;
  init_system_mutexes();
  before = mem_space_total();
  /* Fail safely before exposing the defective global free-list write to
     concurrent workers. No real Prolog engine or shared pool is started. */
  if (frame_worker(NULL)) {
    fputs("private variant frame returned to the wrong manager\n", stderr);
    return 1;
  }
  pthread_mutex_lock(&gate);
  for (i = 0; i < WORKERS; i++) {
    if (pthread_create(&workers[i], NULL, frame_worker, NULL)) break;
    count++;
  }
  pthread_mutex_unlock(&gate);
  if (count != WORKERS) failed = 1;
  for (i = 0; i < count; i++) {
    if (pthread_join(workers[i], &status) || status) failed = 1;
  }
  if (SM_FreeList(smVarSF) != NULL || mem_space_total() != before) failed = 1;
  if (failed) {
    fputs("table abolition ownership mismatch\n", stderr);
    return 1;
  }
  puts("table_abolition_ownership_ok");
  return 0;
}
