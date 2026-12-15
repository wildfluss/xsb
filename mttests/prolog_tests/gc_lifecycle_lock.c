/* Private heap GC must finish while a lifecycle operation owns th_mutex.
   Model message decoding by retaining a queue mutex in the collector. The
   holder releases th_mutex after a bounded wait so defective builds fail
   explicitly instead of hanging until the CTest watchdog. */
#include "xsb_config.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef _WIN32
#include <windows.h>
#endif
#include "cinterf.h"
#include "context.h"
#include "thread_xsb.h"
#include "heap_xsb.h"

static pthread_mutex_t gate = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t queue_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t changed = PTHREAD_COND_INITIALIZER;
static int ready, finished, timed_out;
static pthread_mutex_t *lifecycle_mutex;

static void *hold_lifecycle_lock(void *unused)
{
  struct timespec deadline;
  int rc = 0;
  (void)unused;
  pthread_mutex_lock(lifecycle_mutex);
  pthread_mutex_lock(&gate);
  ready = 1;
  pthread_cond_broadcast(&changed);
  deadline.tv_sec = time(NULL) + 10;
  deadline.tv_nsec = 0;
  while (!finished && rc == 0)
    rc = pthread_cond_timedwait(&changed, &gate, &deadline);
  timed_out = !finished;
  pthread_mutex_unlock(&gate);
  if (!timed_out) {
    /* Lifecycle teardown takes a queue lock before releasing th_mutex. */
    pthread_mutex_lock(&queue_mutex);
    pthread_mutex_unlock(&queue_mutex);
  }
  pthread_mutex_unlock(lifecycle_mutex);
  return NULL;
}

int main(int argc, char **argv)
{
  th_context *th, *worker = NULL;
  pthread_t holder;
  char *init_string;
  int failed = 0, rc, count, i;
  if (argc != 2) return 2;
  init_string = malloc(strlen(argv[1]) + 3);
  if (!init_string) return 2;
  sprintf(init_string, "\"%s\"", argv[1]);
  rc = xsb_init_string(init_string);
  free(init_string);
  if (rc != XSB_SUCCESS) return 2;
  th = xsb_get_main_thread();
#ifdef _WIN32
  /* Internal data exports need explicit lookup across the runtime DLL. */
  lifecycle_mutex = (pthread_mutex_t *)GetProcAddress(GetModuleHandleA("xsb.dll"), "th_mutex");
  if (!lifecycle_mutex) {
    fputs("cannot resolve runtime lifecycle mutex\n", stderr);
    return 2;
  }
#else
  lifecycle_mutex = &th_mutex;
#endif
  if (xsb_command_string(th, "true.") != XSB_SUCCESS) return 2;
  if (pthread_create(&holder, NULL, hold_lifecycle_lock, NULL)) return 2;
  pthread_mutex_lock(&gate);
  while (!ready) pthread_cond_wait(&changed, &gate);
  pthread_mutex_unlock(&gate);

  count = th->_num_gc;
  for (i = 0; i < 256; i++) gc_heap(th,0,XSB_GC_STRINGS_AUTO);
  if (th->_num_gc != count) {
    fputs("deferred string requests repeatedly collected the private heap\n",stderr);
    failed = 1;
  }

  pthread_mutex_lock(&queue_mutex);
  if (xsb_command_string(th, "gc_heap.") != XSB_SUCCESS) failed = 1;
  pthread_mutex_unlock(&queue_mutex);
  pthread_mutex_lock(&gate);
  finished = 1;
  pthread_cond_broadcast(&changed);
  pthread_mutex_unlock(&gate);
  pthread_join(holder, NULL);
  failed |= timed_out || gc_strings;
  if (xsb_ccall_thread_create(th,&worker) != 0 || !worker) return 2;
  if (xsb_command_string(worker,"true.") != XSB_SUCCESS) return 2;
  count = th->_num_gc;
  for (i = 0; i < 256; i++) gc_heap(th,0,XSB_GC_STRINGS_AUTO);
  if (th->_num_gc != count) {
    fputs("automatic string requests collected while another engine was alive\n",stderr);
    failed = 1;
  }
  gc_heap(th,0,FALSE);
  if (th->_num_gc != count+1 || gc_strings) {
    fputs("explicit private collection failed while another engine was alive\n",stderr);
    failed = 1;
  }
  if (xsb_kill_thread(worker) != XSB_SUCCESS) return 2;
  count = th->_num_gc;
  gc_heap(th,0,XSB_GC_STRINGS_AUTO);
  if (th->_num_gc != count+1) {
    fputs("automatic string collection did not resume after lifecycle unlock\n",stderr);
    failed = 1;
  }
  if (xsb_command_string(th, "gc_heap.") != XSB_SUCCESS) failed = 1;
  if (xsb_close(th) != XSB_SUCCESS) failed = 1;
  if (failed) {
    fputs("heap GC waited for lifecycle lock or retained string marking\n", stderr);
    return 1;
  }
  puts("gc_lifecycle_lock_ok");
  return 0;
}
