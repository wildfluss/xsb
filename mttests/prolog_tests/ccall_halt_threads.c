/* C-callable worker reuse and native resource reclamation. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <sched.h>
#endif

#include "cinterf.h"
#include "context.h"
#include "thread_xsb.h"

#define WORKERS 8

static void wait_for_gate(const char *directory, const char *name)
{
  char path[4096];
  FILE *gate;
  if (snprintf(path, sizeof(path), "%s/%s", directory, name) >= (int)sizeof(path)) {
    fprintf(stderr, "gate path too long\n");
    exit(2);
  }
  do {
    gate = fopen(path, "r");
    if (!gate) {
#ifdef _WIN32
      SwitchToThread();
#else
      sched_yield();
#endif
    }
  } while (!gate);
  fclose(gate);
}

static int run_wave(th_context *main_thread, int injected)
{
  th_context *workers[WORKERS] = {0};
  int created = 0, i, failed = 0;

  for (i = 0; i < WORKERS; ++i) {
    if (xsb_ccall_thread_create(main_thread, &workers[i]) != 0 || !workers[i]) {
      fprintf(stderr, "C-callable creation failed at worker %d\n", i);
      failed = 1;
      goto cleanup;
    }
    ++created;
    if (injected && created == 3)
      goto cleanup;
  }
  for (i = 0; i < created; ++i) {
    if (xsb_command_string(workers[i], "true.") != XSB_SUCCESS) {
      fprintf(stderr, "C-callable worker %d failed: %s/%s\n", i,
              xsb_get_error_type(workers[i]), xsb_get_error_message(workers[i]));
      failed = 1;
      goto cleanup;
    }
  }

cleanup:
  for (i = created - 1; i >= 0; --i) {
    if (xsb_kill_thread(workers[i]) != XSB_SUCCESS) {
      fprintf(stderr, "C-callable reclaim failed at worker %d\n", i);
      failed = 1;
    }
  }
  return failed;
}

int main(int argc, char **argv)
{
  th_context *main_thread;
  char *init_string;
  int waves, i, failed = 0;

  if (argc != 4 || (strcmp(argv[2], "test") && strcmp(argv[2], "test_long") &&
                    strcmp(argv[2], "test_injected"))) {
    fprintf(stderr, "usage: %s XSB_INSTALL_DIR MODE GATE_DIR\n", argv[0]);
    return 2;
  }
  init_string = malloc(strlen(argv[1]) + sizeof("\"\" --max_threads 9"));
  if (!init_string)
    return 2;
  sprintf(init_string, "\"%s\" --max_threads 9", argv[1]);
  i = xsb_init_string(init_string);
  free(init_string);
  if (i != XSB_SUCCESS) {
    fprintf(stderr, "C-callable XSB initialization failed: %s/%s\n",
            xsb_get_init_error_type(), xsb_get_init_error_message());
    return 1;
  }
  main_thread = xsb_get_main_thread();
  /* Touch all eight reusable slots before the native resource baseline. */
  if (run_wave(main_thread, 0)) {
    xsb_close(main_thread);
    return 1;
  }
  puts("ccall_halt_before");
  fflush(stdout);
  wait_for_gate(argv[3], "ccall_halt_before");

  if (!strcmp(argv[2], "test_injected")) {
    failed = run_wave(main_thread, 1);
    if (!failed)
      failed = run_wave(main_thread, 0);
  } else {
    waves = !strcmp(argv[2], "test_long") ? 5 : 1;
    for (i = 0; i < waves && !failed; ++i)
      failed = run_wave(main_thread, 0);
  }
  puts("ccall_halt_after");
  fflush(stdout);
  wait_for_gate(argv[3], "ccall_halt_after");
  if (xsb_close(main_thread) != XSB_SUCCESS)
    failed = 1;
  if (failed)
    return 1;
  printf("ccall_halt_%s_ok\n", argv[2]);
  return 0;
}
