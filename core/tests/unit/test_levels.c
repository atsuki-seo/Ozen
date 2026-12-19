/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include <string.h>

#include "../../include/ozen.h"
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

static const char stops_text[] = "recipe tea {\n  ingredients { water: 200 ml }\n  let boiled = boilWater(water)\n}\n"
                                 "recipe soup @allow(unexpectedToken, removedSyntax, nodeLimit, internalLimit) {\n"
                                 "  ingredients { stock: 200 ml }\n  let warmed = boilWater(stock)\n}\n";

typedef struct stop_run {
  ozni_severity severity;
  bool hidden;
  int fixed_notes;
} stop_run;

static stop_run stop_levels(ozni_diag_id id, const char *name, uint8_t kind, bool annotated) {
  test_alloc alloc = {0};
  ozni_allocator a = test_allocator(&alloc);
  ozni_limits lim = ozni_default_limits();
  ozni_source src = {"soup.ozen", stops_text, sizeof stops_text - 1};
  ozni_ctx c;
  ozni_project pr;
  stop_run run = {OZNI_SEV_INFO, true, 0};
  if (!ozni_ctx_init(&c, &a, &lim, &src, 1)) {
    return run;
  }
  if (!ozni_project_load(&c, &src, 1, &pr)) {
    ozni_ctx_free(&c);
    return run;
  }
  const char *const names[] = {name};
  const uint8_t kinds[] = {kind};
  c.set.level_names = names;
  c.set.level_kinds = kinds;
  c.set.nlevels = name == nullptr ? 0 : 1;
  const char *word = annotated ? "boilWater(stock)" : "boilWater(water)";
  uint32_t at = (uint32_t)(strstr(stops_text, word) - stops_text);
  ozni_index from = ozni_table_count(c.diags);
  CHECK(ozni_diag_add(&c, id, (ozni_span){0, at, at + 9}, 0, nullptr, 0));
  CHECK(ozni_apply_levels(&pr));
  const ozni_diag *d = ozni_table_get(c.diags, from);
  run.severity = d->severity;
  run.hidden = d->hidden;
  for (ozni_index k = from + 1; k < ozni_table_count(c.diags); k++) {
    run.fixed_notes += ((const ozni_diag *)ozni_table_get(c.diags, k))->id == OZNI_D_SAF_fixedSeverity;
  }
  ozni_ctx_free(&c);
  return run;
}

static const char removed_text[] = "ingredient Scallop : Fish, Hazard {\n  axes: doneness, form, surface, temp\n"
                                   "  initial: { temp: chilled }\n  props {\n    safeDoneness: done\n  }\n}\n";
static const char deep_text[] = "trait Rind0\n"
                                "trait Rind1 : Rind0\ntrait Rind2 : Rind1\ntrait Rind3 : Rind2\ntrait Rind4 : Rind3\n"
                                "trait Rind5 : Rind4\ntrait Rind6 : Rind5\ntrait Rind7 : Rind6\ntrait Rind8 : Rind7\n"
                                "trait Rind9 : Rind8\ntrait Rind10 : Rind9\ntrait Rind11 : Rind10\n"
                                "trait Rind12 : Rind11\n"
                                "trait Rind13 : Rind12\ntrait Rind14 : Rind13\ntrait Rind15 : Rind14\n"
                                "trait Rind16 : Rind15\ntrait Rind17 : Rind16\ntrait Rind18 : Rind17\n"
                                "trait Rind19 : Rind18\ntrait Rind20 : Rind19\ntrait Rind21 : Rind20\n"
                                "trait Rind22 : Rind21\ntrait Rind23 : Rind22\ntrait Rind24 : Rind23\n"
                                "trait Rind25 : Rind24\ntrait Rind26 : Rind25\ntrait Rind27 : Rind26\n"
                                "trait Rind28 : Rind27\ntrait Rind29 : Rind28\ntrait Rind30 : Rind29\n"
                                "trait Rind31 : Rind30\ntrait Rind32 : Rind31\n"
                                "ingredient Spelt : Meat, Hazard, Rind32 {\n"
                                "  axes: doneness, form, surface, temp\n  initial: { temp: chilled }\n}\n"
                                "recipe speltSlices {\n  ingredients { spelt: Spelt 200 g }\n"
                                "  let sliced = cut(spelt, style: slice)\n}\n";

static bool options_keep(const char *text, const char *options, const char *code) {
  test_alloc t = {0};
  ozni_allocator a = test_allocator(&t);
  recipe_config cfg = recipe_default_config();
  cfg.alloc = a.alloc;
  cfg.release = a.release;
  cfg.alloc_ctx = a.ctx;
  recipe_source src = {"stop.ozen", text, strlen(text)};
  char *out = recipe_build(&cfg, &src, 1, nullptr, 0, options, strlen(options));
  char kept[64];
  snprintf(kept, sizeof kept, "\"code\":\"%s\",\"name\":", code);
  const char *at = out == nullptr ? nullptr : strstr(out, kept);
  const char *notes = out == nullptr ? nullptr : strstr(out, "\"code\":\"SAF002\"");
  bool ok = at != nullptr && strstr(at, "\"severity\":\"error\"") == strstr(at, "\"severity\":") && notes != nullptr &&
            strstr(notes + 1, "\"code\":\"SAF002\"") == nullptr && strstr(out, "\"status\":\"error\"") != nullptr;
  recipe_free_string(&cfg, out);
  return ok && t.live == 0;
}

void test_levels_fixed_stops(void) {
  const ozni_diag_id stops[] = {OZNI_D_SYN_unexpectedToken, OZNI_D_SYN_removedSyntax, OZNI_D_MAC_nodeLimit,
                                OZNI_D_MAC_internalLimit};
  for (size_t k = 0; k < sizeof stops / sizeof stops[0]; k++) {
    char category[4] = {0};
    memcpy(category, ozni_diag_code(stops[k]), 3);
    const stop_run runs[] = {
        stop_levels(stops[k], ozni_diag_name(stops[k]), OZNI_LEVEL_ALLOW, false),
        stop_levels(stops[k], category, OZNI_LEVEL_ALLOW, false),
        stop_levels(stops[k], ozni_diag_name(stops[k]), OZNI_LEVEL_WARN, false),
        stop_levels(stops[k], nullptr, OZNI_LEVEL_ALLOW, true),
    };
    for (size_t r = 0; r < sizeof runs / sizeof runs[0]; r++) {
      CHECK(runs[r].severity == OZNI_SEV_ERROR && !runs[r].hidden);
      CHECK(runs[r].fixed_notes == 1);
    }
  }
  CHECK(options_keep(removed_text, "options today {\n  allow: [removedSyntax]\n}\n", "SYN018"));
  CHECK(options_keep(deep_text, "options today {\n  allow: [internalLimit]\n}\n", "MAC005"));
  stop_run lowered = stop_levels(OZNI_D_NAM_unknownArgument, "unknownArgument", OZNI_LEVEL_ALLOW, false);
  CHECK(lowered.hidden && lowered.fixed_notes == 0);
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
