/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include <string.h>

#include "check.h"
#include "resolve.h"

static const char menu_text[] = "recipe tea {\n  ingredients { water: 200 ml }\n  let boiled = boilWater(water)\n}\n";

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

static const char fixed_text[] = "recipe tea {\n  ingredients { water: 200 ml }\n  let boiled = boilWater(water)\n}\n"
                                 "recipe soup @allow(duplicateArgument) {\n  ingredients { stock: 200 ml }\n"
                                 "  let warmed = boilWater(stock)\n}\n";

typedef struct fixed_run {
  ozni_severity duplicate;
  bool duplicate_hidden;
  bool unknown_hidden;
  int fixed_notes;
  uint32_t note_start;
} fixed_run;

static fixed_run fixed_levels(const char *name, uint8_t kind, bool annotated) {
  test_alloc alloc = {0};
  ozni_allocator a = test_allocator(&alloc);
  ozni_limits lim = ozni_default_limits();
  ozni_source src = {"soup.ozen", fixed_text, sizeof fixed_text - 1};
  ozni_ctx c;
  ozni_project pr;
  fixed_run run = {OZNI_SEV_INFO, true, false, 0, 0};
  if (!ozni_ctx_init(&c, &a, &lim, &src, 1)) {
    return run;
  }
  if (!ozni_project_load(&c, &src, 1, &pr)) {
    ozni_ctx_free(&c);
    return run;
  }
  const char *const names[] = {name, "unknownArgument"};
  const uint8_t kinds[] = {kind, OZNI_LEVEL_ALLOW};
  c.set.level_names = names;
  c.set.level_kinds = kinds;
  c.set.nlevels = name == nullptr ? 0 : 2;
  uint32_t soup = (uint32_t)(strstr(fixed_text, "boilWater(stock)") - fixed_text);
  uint32_t tea = (uint32_t)(strstr(fixed_text, "boilWater(water)") - fixed_text);
  ozni_index from = ozni_table_count(c.diags);
  uint32_t at = annotated ? soup : tea;
  CHECK(ozni_diag_add(&c, OZNI_D_NAM_duplicateArgument, (ozni_span){0, at, at + 9}, 0, nullptr, 0));
  CHECK(ozni_diag_add(&c, OZNI_D_NAM_unknownArgument, (ozni_span){0, tea, tea + 9}, 0, nullptr, 0));
  CHECK(ozni_apply_levels(&pr));
  const ozni_diag *dup = ozni_table_get(c.diags, from);
  run.duplicate = dup->severity;
  run.duplicate_hidden = dup->hidden;
  run.unknown_hidden = ((const ozni_diag *)ozni_table_get(c.diags, from + 1))->hidden;
  for (ozni_index k = from + 2; k < ozni_table_count(c.diags); k++) {
    const ozni_diag *d = ozni_table_get(c.diags, k);
    if (d->id == OZNI_D_SAF_fixedSeverity) {
      run.fixed_notes++;
      run.note_start = d->span.start;
    }
  }
  ozni_ctx_free(&c);
  return run;
}

void test_levels_fixed_codes(void) {
  const char *const flags[] = {"duplicateArgument", "NAM"};
  for (size_t k = 0; k < 2; k++) {
    fixed_run run = fixed_levels(flags[k], OZNI_LEVEL_ALLOW, false);
    CHECK(run.duplicate == OZNI_SEV_ERROR && !run.duplicate_hidden);
    CHECK(run.fixed_notes == 1 && run.note_start == 0);
    CHECK(run.unknown_hidden);
  }
  fixed_run warned = fixed_levels("duplicateArgument", OZNI_LEVEL_WARN, false);
  CHECK(warned.duplicate == OZNI_SEV_ERROR && !warned.duplicate_hidden);
  CHECK(warned.fixed_notes == 1);
  fixed_run annotated = fixed_levels(nullptr, OZNI_LEVEL_ALLOW, true);
  CHECK(annotated.duplicate == OZNI_SEV_ERROR && !annotated.duplicate_hidden);
  CHECK(annotated.fixed_notes == 1 &&
        annotated.note_start == (uint32_t)(strstr(fixed_text, "@allow") - fixed_text));
  CHECK(!annotated.unknown_hidden);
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
