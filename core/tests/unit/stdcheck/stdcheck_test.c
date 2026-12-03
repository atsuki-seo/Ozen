/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ozni.h"
#include "stdembed.h"

static const char manifest[] = "package std {\n"
                               "  version: \"0.0.0\"\n"
                               "}\n";

static const char prelude[] = "dimension Time\n"
                              "unit s : Time = base\n"
                              "unit min : Time = 60 s\n"
                              "axis doneness : ordered { raw, par, done }\n"
                              "trait Capability\n"
                              "trait HeatSource : Capability {\n"
                              "  modes: stovetop\n"
                              "}\n"
                              "kind Stove : HeatSource\n"
                              "kind Pot : Potato\n"
                              "action simmer(food: Food) -> food<doneness: done> {\n"
                              "  uses HeatSource<stovetop>\n"
                              "  takes 5 min @unattended @nosuch\n"
                              "}\n"
                              "ingredient Potato {\n"
                              "  axes: doneness\n"
                              "  colour: 3\n"
                              "  props {\n"
                              "    heating {\n"
                              "      simmer {\n"
                              "        heatUp: 4 min\n"
                              "        donne: 8 min\n"
                              "        done: 8\n"
                              "      }\n"
                              "    }\n"
                              "  }\n"
                              "}\n"
                              "kitchen bench {\n"
                              "  places {\n"
                              "    stove: Stove\n"
                              "  }\n"
                              "  calibration {\n"
                              "    stovetop: 1.1\n"
                              "    oven: 0.9\n"
                              "  }\n"
                              "}\n";

static const char expected[] =
    "error TYP029 declarationKind std/prelude.ozen:10:12-10:18 args=[\"Potato\", \"trait, kind\", \"ingredient\"]: "
    "declaration kind\n"
    "error NAM022 unknownAnnotation std/prelude.ozen:13:27-13:34 args=[\"nosuch\"]: unknown annotation\n"
    "error NAM023 unknownField std/prelude.ozen:17:3-17:9 args=[\"ingredient\", \"colour\"]: unknown field\n"
    "error NAM023 unknownField std/prelude.ozen:22:9-22:14 args=[\"ingredient.heating\", \"donne\"]: unknown field\n"
    "error TYP001 dimension std/prelude.ozen:23:15-23:16 args=[\"Dimensionless\", \"Time\"]: dimension\n"
    "error NAM001 undefined std/prelude.ozen:34:5-34:9 args=[\"oven\"]: undefined\n"
    "result error errors=6 warnings=0 infos=0\n";

// A linker takes the embedded std out of the static library only to resolve a name that is still missing, so
// defining both of its names here makes the core read this std.
const ozni_std_file ozni_std_files[] = {{"package.ozen", manifest, sizeof manifest - 1},
                                        {"prelude.ozen", prelude, sizeof prelude - 1}};
const size_t ozni_std_file_count = sizeof ozni_std_files / sizeof ozni_std_files[0];

static void *heap_alloc(void *ctx, size_t size) {
  (void)ctx;
  return malloc(size);
}

static void heap_release(void *ctx, void *ptr, size_t size) {
  (void)ctx;
  (void)size;
  free(ptr);
}

int main(void) {
  ozni_allocator a = {heap_alloc, heap_release, nullptr};
  ozni_limits lim = ozni_default_limits();
  int has_errors = 0;
  char *out = ozni_run_text(&a, &lim, nullptr, nullptr, 0, OZNI_MODE_STD_CHECK, nullptr, &has_errors);
  bool same = out != nullptr && strcmp(out, expected) == 0 && has_errors == 1;
  if (!same) {
    fprintf(stderr, "stdcheck: the definition stage printed\n%s", out != nullptr ? out : "(nothing)\n");
  }
  ozni_free_text(&a, out);
  puts(same ? "stdcheck: ok" : "stdcheck: failed");
  return same ? 0 : 1;
}
