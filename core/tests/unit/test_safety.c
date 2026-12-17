/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include <string.h>

#include "../../include/ozen.h"
#include "check.h"
#include "resolve.h"
#include "safety.h"

static const char marks_text[] = "ingredient Squid : Fish, Hazard {\n  axes: doneness, form, surface, temp\n"
                                 "  initial: { temp: chilled }\n  leaves: rawFsh\n  props {\n    minDoneness: dne\n"
                                 "  }\n}\n"
                                 "ingredient Roll : Grain {\n  axes: doneness, form, surface, temp\n}\n"
                                 "ingredient Roll : Grain, Allergen<wheat> {\n  axes: doneness, form, surface, temp\n}\n"
                                 "ingredient Clean : Vegetable {\n  axes: doneness, form, surface, temp\n}\n";

static ozni_index decl_named(const ozni_project *pr, const char *name) {
  for (ozni_index mi = 0; mi < ozni_table_count(pr->modules); mi++) {
    const ozni_module *m = ozni_project_module(pr, mi);
    for (ozni_index d = 0; m->file == 0 && d < ozni_table_count(m->defs); d++) {
      const ozni_def *def = ozni_table_get(m->defs, d);
      ozni_str n = ozni_intern_get(pr->c->names, def->name);
      if (n.len == strlen(name) && memcmp(n.p, name, n.len) == 0) {
        return def->node;
      }
    }
  }
  return 0;
}

void test_safety_marks_once(void) {
  test_alloc alloc = {0};
  ozni_allocator a = test_allocator(&alloc);
  ozni_limits lim = ozni_default_limits();
  ozni_source src = {"marks.ozen", marks_text, sizeof marks_text - 1};
  ozni_ctx c;
  ozni_project pr;
  if (!ozni_ctx_init(&c, &a, &lim, &src, 1)) {
    CHECK(false);
    return;
  }
  if (!ozni_project_load(&c, &src, 1, &pr)) {
    CHECK(false);
    ozni_ctx_free(&c);
    return;
  }
  CHECK(ozni_safety_count(&pr) == 0);
  CHECK(ozni_safety_marks(&pr));
  size_t first = ozni_safety_count(&pr);
  CHECK(ozni_safety_marks(&pr));
  CHECK(first == 2 && ozni_safety_count(&pr) == first);
  ozni_safety_cause cause = {0};
  CHECK(ozni_safety_broken(&pr, 0, decl_named(&pr, "Squid"), &cause) && cause.id == OZNI_D_NAM_undefined &&
        cause.span.start == (uint32_t)(strstr(marks_text, "rawFsh") - marks_text));
  CHECK(ozni_safety_broken(&pr, 0, decl_named(&pr, "Roll"), &cause) &&
        cause.id == OZNI_D_NAM_duplicateDefinition);
  CHECK(!ozni_safety_broken(&pr, 0, decl_named(&pr, "Clean"), &cause));
  ozni_ctx_free(&c);
}
