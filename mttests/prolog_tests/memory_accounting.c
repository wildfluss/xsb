/* Exact permanent-space accounting across reallocations and native workers.
   CTest supplies a process watchdog. Partial creation releases and joins every
   already-created worker before reporting failure. */
#include "xsb_config.h"
#include <stdio.h>
#include <pthread.h>
#include "cinterf.h"
#include "memory_xsb.h"
#include "thread_xsb.h"

#define WORKERS 8
#define ROUNDS 1000
static pthread_mutex_t gate = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t changed = PTHREAD_COND_INITIALIZER;
static int started, stop, holding, release_workers;

static void *allocation_worker(void *unused) {
  int i, abort_worker;
  void *ptr, *grown;
  (void)unused;
  pthread_mutex_lock(&gate);
  while (!started && !stop) pthread_cond_wait(&changed, &gate);
  abort_worker = stop;
  pthread_mutex_unlock(&gate);
  if (abort_worker) return NULL;
  for (i = 0; i < ROUNDS; i++) {
    ptr = mem_alloc(64, OTHER_SPACE);
    ptr = mem_realloc(ptr, 64, 128, OTHER_SPACE);
    grown = mem_realloc_nocheck(ptr, 128, 256, OTHER_SPACE);
    if (!grown) {
      mem_dealloc(ptr, 128, OTHER_SPACE);
      pthread_mutex_lock(&gate);
      stop = 1;
      pthread_cond_broadcast(&changed);
      pthread_mutex_unlock(&gate);
      return (void *)1;
    }
    ptr = grown;
    mem_dealloc(ptr, 256, OTHER_SPACE);
  }
  ptr = mem_alloc(256, OTHER_SPACE);
  pthread_mutex_lock(&gate);
  holding++;
  pthread_cond_broadcast(&changed);
  while (!release_workers) pthread_cond_wait(&changed, &gate);
  pthread_mutex_unlock(&gate);
  mem_dealloc(ptr, 256, OTHER_SPACE);
  return NULL;
}

int main(void) {
  pthread_t workers[WORKERS];
  int i, count = 0, failed = 0;
  void *ptr, *grown, *status;
  UInteger category, total;
  init_system_mutexes();
  category = mem_space_size(OTHER_SPACE);
  total = mem_space_total();
  ptr = mem_alloc(64, OTHER_SPACE);
  ptr = mem_realloc(ptr, 64, 128, OTHER_SPACE);
  if (mem_space_size(OTHER_SPACE) != category + 128 ||
      mem_space_total() != total + 128) failed = 1;
  grown = mem_realloc_nocheck(ptr, 128, 256, OTHER_SPACE);
  if (!grown) {
    mem_dealloc(ptr, 128, OTHER_SPACE);
    return 1;
  }
  ptr = grown;
  if (mem_space_size(OTHER_SPACE) != category + 256 ||
      mem_space_total() != total + 256) failed = 1;
  mem_dealloc(ptr, 256, OTHER_SPACE);
  if (failed) {
    fprintf(stderr, "sequential realloc accounting mismatch\n");
    return 1;
  }
  for (i = 0; i < WORKERS; i++) {
    if (pthread_create(&workers[i], NULL, allocation_worker, NULL)) break;
    count++;
  }
  pthread_mutex_lock(&gate);
  if (count != WORKERS) {
    stop = 1;
    failed = 1;
  } else started = 1;
  pthread_cond_broadcast(&changed);
  pthread_mutex_unlock(&gate);
  /* Snapshot/reset diagnostics while allocations are allowed to run. */
  for (i = 0; i < 3; i++) print_mem_allocs("accounting workers");
  pthread_mutex_lock(&gate);
  while (!stop && holding != WORKERS) pthread_cond_wait(&changed, &gate);
  if (!stop && (mem_space_size(OTHER_SPACE) != category + WORKERS * 256 ||
                mem_space_total() != total + WORKERS * 256)) failed = 1;
  release_workers = 1;
  pthread_cond_broadcast(&changed);
  pthread_mutex_unlock(&gate);
  for (i = 0; i < count; i++) {
    if (pthread_join(workers[i], &status) || status) failed = 1;
  }
  if (mem_space_size(OTHER_SPACE) != category || mem_space_total() != total)
    failed = 1;
  if (failed) {
    fprintf(stderr, "memory accounting mismatch\n");
    return 1;
  }
  puts("memory_accounting_ok");
  return 0;
}
