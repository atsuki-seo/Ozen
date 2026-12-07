/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include "check.h"

typedef struct stack_view {
  const int *items;
} stack_view;

/* Kept out of line so that GCC's -Wdangling-pointer does not see the stack address escape. */
[[gnu::noinline]] static void keep_items(stack_view *v, const int *items) { v->items = items; }

[[gnu::noinline]] static void fill_view(stack_view *v) {
  int items[8];
  for (int i = 0; i < 8; i++) {
    items[i] = i;
  }
  keep_items(v, items);
}

void test_stack_return_detects(void) {
#ifndef TEST_ASAN
  fputs("skipped: stack-use-after-return is reported only in ASan builds\n", stderr);
  return;
#endif
  stack_view v = {0};
  fill_view(&v);
  volatile int seen = v.items[3];
  (void)seen;
}
