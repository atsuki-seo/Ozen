/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include "check.h"
#include "resolve.h"

static const char menu_text[] = "recipe tea {\n  ingredients { water: 200 ml }\n  let boiled = boil(water, 3 min)\n}\n";

static void possible_levels(bool strict, ozni_severity *warned, ozni_severity *infoed) {
  test_alloc alloc = {0};
  ozni_allocator a = test_allocator(&alloc);
  ozni_limits lim = ozni_default_limits();
  ozni_source src = {"tea.ozen", menu_text, sizeof menu_text - 1};
  ozni_ctx c;
  ozni_project pr;
  *warned = *infoed = OZNI_SEV_ERROR;
  if (!ozni_ctx_init(&c, &a, &lim, &src, 1)) {
    return;
  }
  if (!ozni_project_load(&c, &src, 1, &pr)) {
    ozni_ctx_free(&c);
    return;
  }
  c.set.strict = strict;
  ozni_index from = ozni_table_count(c.diags);
  CHECK(ozni_diag_add(&c, OZNI_D_SCH_useWithinMissed, (ozni_span){0, 0, 3}, 0, nullptr, 0));
  CHECK(ozni_diag_add(&c, OZNI_D_SCH_washInserted, (ozni_span){0, 4, 7}, 0, nullptr, 0));
  for (ozni_index k = from; k < ozni_table_count(c.diags); k++) {
    ((ozni_diag *)ozni_table_at(c.diags, k))->possible = true;
  }
  CHECK(ozni_apply_levels(&pr));
  *warned = ((const ozni_diag *)ozni_table_get(c.diags, from))->severity;
  *infoed = ((const ozni_diag *)ozni_table_get(c.diags, from + 1))->severity;
  ozni_ctx_free(&c);
}

void test_levels_possible(void) {
  ozni_severity warned, infoed;
  possible_levels(false, &warned, &infoed);
  CHECK(warned == OZNI_SEV_INFO);
  CHECK(infoed == OZNI_SEV_INFO);
  possible_levels(true, &warned, &infoed);
  CHECK(warned == OZNI_SEV_WARNING);
  CHECK(infoed == OZNI_SEV_INFO);
}
