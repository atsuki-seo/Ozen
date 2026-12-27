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
                              "  estimates {\n"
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
                              "}\n"
                              "dimension Mass\n"
                              "unit g : Mass = base\n"
                              "unit kg : Mass = 1000 s\n"
                              "action wait(food: Food) -> food {\n"
                              "  uses HeatSource<stovetop>; waits: true\n"
                              "}\n"
                              "action weigh(food: Food) -> food {\n"
                              "  takes 5 g; waits: true\n"
                              "}\n"
                              "action brown(food: Food) -> food<doneness >= done> {\n"
                              "  takes 1 min\n"
                              "}\n"
                              "action finish(food: Food) -> food<doneness: burnt> {\n"
                              "  takes 1 min\n"
                              "}\n"
                              "action turn(food: Food) -> food<side: done> {\n"
                              "  takes 1 min\n"
                              "}\n"
                              "action rest(food: Food) -> food @allow(nosuchName) {\n"
                              "  uses hands; takes 1 min; waits: true\n"
                              "}\n"
                              "property loose = diagnostics(TYP, nosuchMember)\n"
                              "action steam(potato: Potato) -> Potato<doneness: done> {\n"
                              "  takes 1 min\n"
                              "}\n"
                              "action peel(food: Food<donenes: done>, other: Food<doneness: rare>) -> food {\n"
                              "  takes 1 min\n"
                              "}\n"
                              "enum Heat { low, high }\n"
                              "action sear(food: Food, h: Heat = done, t: Time = 5 g, l: Heat = 3 min) -> food {\n"
                              "  takes 1 min; waits: true\n"
                              "}\n"
                              "type Tray {\n"
                              "  weight: Mass = 1 g\n"
                              "  check heavy: weight <= 5 g else warn\n"
                              "  check ZZZ123 light: weight >= 1 g else warn\n"
                              "  check TYP012 inRange: weight >= 1 g else warn\n"
                              "  check TYP012 exact: weight == 5 g else warn\n"
                              "  check TYP012 typo: weight >= 1 g else nosuch\n"
                              "}\n"
                              "action idle(food: Food) -> food {\n"
                              "  takes 1 min\n"
                              "}\n"
                              "action poach(food: Food) -> food<doneness: done> {\n"
                              "  uses HeatSource<stovetop>\n"
                              "  takes 2 min\n"
                              "}\n";

static const char expected_a[] =
    "error TYP029 declarationKind std/prelude.ozen:10:12-10:18 args=[\"Potato\", \"trait, kind\", \"ingredient\"]: declaration kind\n"
    "--> std/prelude.ozen:10\n"
    " | kind Pot : Potato\n"
    " |            ^~~~~~\n"
    "error NAM022 unknownAnnotation std/prelude.ozen:13:27-13:34 args=[\"nosuch\"]: unknown annotation\n"
    "--> std/prelude.ozen:13\n"
    " |   takes 5 min @unattended @nosuch\n"
    " |                           ^~~~~~~\n"
    "error NAM023 unknownField std/prelude.ozen:17:3-17:9 args=[\"ingredient\", \"colour\"]: unknown field\n"
    "--> std/prelude.ozen:17\n"
    " |   colour: 3\n"
    " |   ^~~~~~\n"
    "warning EST009 incompleteModel std/prelude.ozen:20:7-20:13 args=[\"Potato\", \"simmer\", \"at\"]: incomplete model\n"
    "--> std/prelude.ozen:20\n"
    " |       simmer {\n"
    " |       ^~~~~~\n"
    "warning EST003 unknownEstimatesField std/prelude.ozen:22:9-22:14 args=[\"ingredient.heating\", \"donne\"]: unknown estimates field\n"
    "--> std/prelude.ozen:22\n"
    " |         donne: 8 min\n"
    " |         ^~~~~\n"
    "warning EST004 estimatesFieldType std/prelude.ozen:23:15-23:16 args=[\"done\", \"Time\", \"Dimensionless\"]: estimates field type\n"
    "--> std/prelude.ozen:23\n"
    " |         done: 8\n"
    " |               ^\n"
    "error NAM001 undefined std/prelude.ozen:34:5-34:9 args=[\"oven\"]: undefined\n"
    "--> std/prelude.ozen:34\n"
    " |     oven: 0.9\n"
    " |     ^~~~\n"
    "error TYP001 dimension std/prelude.ozen:39:18-39:24 args=[\"Time\", \"Mass\"]: dimension\n"
    "--> std/prelude.ozen:39\n"
    " | unit kg : Mass = 1000 s\n"
    " |                  ^~~~~~\n"
    "error TYP032 durationMissing std/prelude.ozen:40:8-40:12 args=[\"wait\"]: duration missing\n"
    "--> std/prelude.ozen:40\n"
    " | action wait(food: Food) -> food {\n"
    " |        ^~~~\n"
    "error TYP001 dimension std/prelude.ozen:44:9-44:12 args=[\"Mass\", \"Time\"]: dimension\n"
    "--> std/prelude.ozen:44\n"
    " |   takes 5 g; waits: true\n"
    " |         ^~~\n"
    "error TYP028 effectForm std/prelude.ozen:46:34-46:50 args=[\"brown\", \"doneness >= done\"]: effect form\n"
    "--> std/prelude.ozen:46\n"
    " | action brown(food: Food) -> food<doneness >= done> {\n"
    " |                                  ^~~~~~~~~~~~~~~~\n"
    "error TYP013 axisValue std/prelude.ozen:49:45-49:50 args=[\"doneness\", \"burnt\"]: axis value\n"
    "--> std/prelude.ozen:49\n"
    " | action finish(food: Food) -> food<doneness: burnt> {\n"
    " |                                             ^~~~~\n"
    "error NAM001 undefined std/prelude.ozen:52:33-52:43 args=[\"side\"]: undefined\n"
    "--> std/prelude.ozen:52\n"
    " | action turn(food: Food) -> food<side: done> {\n"
    " |                                 ^~~~~~~~~~\n"
    "error NAM017 unknownDiagnostic std/prelude.ozen:55:40-55:50 args=[\"nosuchName\"]: unknown diagnostic\n"
    "--> std/prelude.ozen:55\n"
    " | action rest(food: Food) -> food @allow(nosuchName) {\n"
    " |                                        ^~~~~~~~~~\n"
    "error NAM017 unknownDiagnostic std/prelude.ozen:58:35-58:47 args=[\"nosuchMember\"]: unknown diagnostic\n"
    "--> std/prelude.ozen:58\n"
    " | property loose = diagnostics(TYP, nosuchMember)\n"
    " |                                   ^~~~~~~~~~~~\n"
    "error SYN018 removedSyntax std/prelude.ozen:59:33-59:55 args=[\"conversion of one food\", \"alias of a state\"]: removed syntax\n"
    "--> std/prelude.ozen:59\n"
    " | action steam(potato: Potato) -> Potato<doneness: done> {\n"
    " |                                 ^~~~~~~~~~~~~~~~~~~~~~\n";

static const char expected_b[] =
    "error NAM001 undefined std/prelude.ozen:62:24-62:31 args=[\"donenes\", \"doneness\"]: undefined\n"
    "--> std/prelude.ozen:62\n"
    " | action peel(food: Food<donenes: done>, other: Food<doneness: rare>) -> food {\n"
    " |                        ^~~~~~~\n"
    "error TYP013 axisValue std/prelude.ozen:62:62-62:66 args=[\"doneness\", \"rare\"]: axis value\n"
    "--> std/prelude.ozen:62\n"
    " | action peel(food: Food<donenes: done>, other: Food<doneness: rare>) -> food {\n"
    " |                                                              ^~~~\n"
    "error TYP013 axisValue std/prelude.ozen:66:35-66:39 args=[\"Heat\", \"done\"]: axis value\n"
    "--> std/prelude.ozen:66\n"
    " | action sear(food: Food, h: Heat = done, t: Time = 5 g, l: Heat = 3 min) -> food {\n"
    " |                                   ^~~~\n"
    "error TYP001 dimension std/prelude.ozen:66:51-66:54 args=[\"Mass\", \"Time\"]: dimension\n"
    "--> std/prelude.ozen:66\n"
    " | action sear(food: Food, h: Heat = done, t: Time = 5 g, l: Heat = 3 min) -> food {\n"
    " |                                                   ^~~\n"
    "error TYP015 type std/prelude.ozen:66:66-66:71 args=[\"Heat\", \"Quantity\"]: type\n"
    "--> std/prelude.ozen:66\n"
    " | action sear(food: Food, h: Heat = done, t: Time = 5 g, l: Heat = 3 min) -> food {\n"
    " |                                                                  ^~~~~\n"
    "error TYP036 checkCode std/prelude.ozen:71:3-71:39 args=[\"Tray\", \"none\"]: check code\n"
    "--> std/prelude.ozen:71\n"
    " |   check heavy: weight <= 5 g else warn\n"
    " |   ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n"
    "error TYP036 checkCode std/prelude.ozen:72:3-72:46 args=[\"Tray\", \"ZZZ123\"]: check code\n"
    "--> std/prelude.ozen:72\n"
    " |   check ZZZ123 light: weight >= 1 g else warn\n"
    " |   ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n"
    "error TYP037 checkForm std/prelude.ozen:72:3-72:46 args=[\"light\", \"Tray\"]: check form\n"
    "--> std/prelude.ozen:72\n"
    " |   check ZZZ123 light: weight >= 1 g else warn\n"
    " |   ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n"
    "error TYP037 checkForm std/prelude.ozen:73:3-73:48 args=[\"inRange\", \"Tray\"]: check form\n"
    "--> std/prelude.ozen:73\n"
    " |   check TYP012 inRange: weight >= 1 g else warn\n"
    " |   ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n"
    "error TYP037 checkForm std/prelude.ozen:74:3-74:46 args=[\"exact\", \"==\"]: check form\n"
    "--> std/prelude.ozen:74\n"
    " |   check TYP012 exact: weight == 5 g else warn\n"
    " |   ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n"
    "error TYP037 checkForm std/prelude.ozen:74:3-74:46 args=[\"exact\", \"Tray\"]: check form\n"
    "--> std/prelude.ozen:74\n"
    " |   check TYP012 exact: weight == 5 g else warn\n"
    " |   ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n"
    "error TYP037 checkForm std/prelude.ozen:75:3-75:47 args=[\"typo\", \"Tray\"]: check form\n"
    "--> std/prelude.ozen:75\n"
    " |   check TYP012 typo: weight >= 1 g else nosuch\n"
    " |   ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n"
    "error TYP037 checkForm std/prelude.ozen:75:3-75:47 args=[\"typo\", \"nosuch\"]: check form\n"
    "--> std/prelude.ozen:75\n"
    " |   check TYP012 typo: weight >= 1 g else nosuch\n"
    " |   ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n"
    "error TYP038 effectMissing std/prelude.ozen:77:8-77:12 args=[\"idle\"]: effect missing\n"
    "--> std/prelude.ozen:77\n"
    " | action idle(food: Food) -> food {\n"
    " |        ^~~~\n"
    "error TYP039 duplicateAction std/prelude.ozen:80:8-80:13 args=[\"poach\", \"simmer\"] via std/prelude.ozen:11:8-11:14: duplicate action\n"
    "--> std/prelude.ozen:80\n"
    " | action poach(food: Food) -> food<doneness: done> {\n"
    " |        ^~~~~\n"
    "estimates version= sources=\n"
    "result error errors=28 warnings=3 infos=0\n";

// A linker takes an embedded table out of the static library only to resolve a name that is still missing, so
// defining the names of both tables here makes the core read this std and no estimates package.
const ozni_std_file ozni_std_files[] = {{"package.ozen", manifest, sizeof manifest - 1},
                                        {"prelude.ozen", prelude, sizeof prelude - 1}};
const size_t ozni_std_file_count = sizeof ozni_std_files / sizeof ozni_std_files[0];
const ozni_std_file ozni_estimates_files[] = {{"", "", 0}};
const size_t ozni_estimates_file_count = 0;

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
  size_t na = strlen(expected_a), nb = strlen(expected_b);
  char *expected = malloc(na + nb + 1);
  bool same = false;
  if (expected != nullptr) {
    memcpy(expected, expected_a, na);
    memcpy(expected + na, expected_b, nb + 1);
    same = out != nullptr && strcmp(out, expected) == 0 && has_errors == 1;
    free(expected);
  }
  if (!same) {
    fprintf(stderr, "stdcheck: the definition stage printed\n%s", out != nullptr ? out : "(nothing)\n");
  }
  ozni_free_text(&a, out);
  puts(same ? "stdcheck: ok" : "stdcheck: failed");
  return same ? 0 : 1;
}
