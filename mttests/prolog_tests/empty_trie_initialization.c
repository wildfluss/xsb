#include <stdio.h>
#include "dynamic_stack.h"

/* A zero-capacity stack must be reusable after growing and shrinking. */
int main(void) {
  DynamicStack stack = {0};
  int *frame;

  DynStk_Init(&stack, 0, int, "empty trie stack");
  for (int pass = 0; pass < 2; pass++) {
    if (DynStk_Base(stack) || DynStk_Top(stack) || DynStk_Ceiling(stack) ||
        !DynStk_IsEmpty(stack) || !DynStk_IsFull(stack) ||
        DynStk_NumFrames(stack) != 0 || DynStk_WillOverflow(stack, 0) ||
        !DynStk_WillOverflow(stack, 1))
      return 1;

    DynStk_Push(stack, frame);
    *frame = 42;
    DynStk_Pop(stack, frame);
    if (!frame || *frame != 42 || !DynStk_IsEmpty(stack)) return 1;
    dsShrink(&stack);

    DynStk_ExpandIfOverflow(stack, 64);
    if (DynStk_WillOverflow(stack, 64)) return 1;
    for (int i = 0; i < 65; i++) {
      if (i == 64 && !DynStk_IsFull(stack)) return 1;
      DynStk_Push(stack, frame);
      *frame = i;
    }
    if (DynStk_NumFrames(stack) != 65) return 1;
    for (int i = 64; i >= 0; i--) {
      DynStk_Pop(stack, frame);
      if (!frame || *frame != i) return 1;
    }
    dsShrink(&stack);
    if (DynStk_Base(stack)) {
      fputs("zero-capacity stack still owns storage after shrink\n", stderr);
      return 1;
    }
  }
  puts("empty_trie_initialization_ok");
  return 0;
}
