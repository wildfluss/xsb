/* Resolve a dynamic predicate while its first instruction changes under the
   assertion mutex. TSan must see the same lock on the decoder's reads. */
#include "xsb_config.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cinterf.h"
#include "cell_xsb.h"
#include "psc_xsb.h"
#include "inst_xsb.h"
#include "thread_xsb.h"

extern PrRef dynpredep_to_prref(CTXTdeclc void *);
extern PrRef get_prref(CTXTdeclc Psc);

#define ROUNDS 20000
static pthread_mutex_t gate = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t *dynamic_mutex;
static PrRefData predicate;
static struct psc_rec symbol;

static void *update_entry(void *unused) {
  int i;
  (void)unused;
  pthread_mutex_lock(&gate);
  pthread_mutex_unlock(&gate);
  for (i = 0; i < ROUNDS; i++) {
    pthread_mutex_lock(dynamic_mutex);
    cell_opcode((CPtr)&predicate) = (i & 1) ? fail : jumptbreg;
    pthread_mutex_unlock(dynamic_mutex);
  }
  return NULL;
}

static void *resolve_entry(void *unused) {
  struct th_context *th = calloc(1, sizeof(*th));
  int i, failed = 0;
  (void)unused;
  if (!th) return (void *)1;
  th->tid = (Thread_T)1;
  pthread_mutex_lock(&gate);
  pthread_mutex_unlock(&gate);
  for (i = 0; i < ROUNDS; i++) {
    if (dynpredep_to_prref(CTXTc &predicate) != &predicate ||
        get_prref(CTXTc &symbol) != &predicate) failed = 1;
  }
  free(th);
  return failed ? (void *)1 : NULL;
}

static int check_wrappers(void) {
  struct th_context *th = calloc(1, sizeof(*th));
  Cell wrapper[8] = {0}, dispatch[2] = {0};
  /* Match the private dynamic dispatch header in biassert.c. */
  struct {
    void *prev, *next;
    int max_thread;
    CPtr entries[2];
  } block = {0};
  int failed = 0;
  if (!th) return 1;
  wrapper[6] = (Cell)&predicate;
  dispatch[0] = switchonthread;
  dispatch[1] = (Cell)&block;
  block.max_thread = 1;
  block.entries[0] = wrapper;
  /* Existing callers may already own this recursive system mutex. */
  pthread_mutex_lock(dynamic_mutex);
  wrapper[0] = tabletrysingle;
  if (dynpredep_to_prref(CTXTc wrapper) != &predicate ||
      dynpredep_to_prref(CTXTc dispatch) != &predicate) failed = 1;
  wrapper[0] = tabletrysinglenoanswers;
  if (dynpredep_to_prref(CTXTc wrapper) != &predicate) failed = 1;
  th->tid = (Thread_T)1;
  if (dynpredep_to_prref(CTXTc dispatch) != NULL) failed = 1;
  pthread_mutex_unlock(dynamic_mutex);
  free(th);
  return failed;
}

int main(void) {
  pthread_t writer, reader;
  void *status;
  int failed;
  init_system_mutexes();
  dynamic_mutex = MUTARRAY_MUTEX(MUTEX_DYNAMIC);
  cell_opcode((CPtr)&predicate) = fail;
  psc_set_ep(&symbol, (pb)&predicate);
  if (check_wrappers()) return 1;
  pthread_mutex_lock(&gate);
  if (pthread_create(&writer, NULL, update_entry, NULL)) {
    pthread_mutex_unlock(&gate);
    return 2;
  }
  if (pthread_create(&reader, NULL, resolve_entry, NULL)) {
    pthread_mutex_unlock(&gate);
    pthread_join(writer, NULL);
    return 2;
  }
  pthread_mutex_unlock(&gate);
  failed = pthread_join(writer, &status) != 0;
  if (pthread_join(reader, &status) || status) failed = 1;
  if (failed) return 1;
  puts("dynamic_entry_lookup_ok");
  return 0;
}
