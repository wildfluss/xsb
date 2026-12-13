/* Internal qualification only. Flags live in an isolated fixture directory;
 * the external controller arms them only after startup and removes them
 * before checking recovery. Normal builds perform no file operations. */
#ifndef XSB_LIFETIME_AUDIT_H
#define XSB_LIFETIME_AUDIT_H
#ifdef XSB_LIFETIME_AUDIT
#include <stdio.h>
static int lifetime_audit_fail(const char *point) {
  FILE *flag = fopen(point, "r");
  if (!flag) return 0;
  fclose(flag);
  fprintf(stderr, "lifetime_injected:%s\n", point);
  return 1;
}
#else
#define lifetime_audit_fail(point) 0
#endif
#endif
