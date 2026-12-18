/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include <string.h>

#include "../../include/ozen.h"
#include "check.h"

static const char recipe_text[] = "recipe gohan {\n"
                                  "  ingredients {\n"
                                  "    rice: 300 g\n"
                                  "  }\n"
                                  "  let washed = wash(rice)\n"
                                  "  let cooked = simmer(washed, 20 min)\n"
                                  "}\n";
static const char kitchen_text[] = "kitchen home {\n"
                                   "  places {\n"
                                   "    stove: IHStove\n"
                                   "  }\n"
                                   "}\n";
static const char options_text[] = "options today {\n"
                                   "  servings: 2\n"
                                   "}\n";
static const char merged_text[] = "options first {\n"
                                  "  cooks: 1\n"
                                  "  servings: 2\n"
                                  "}\n"
                                  "options second {\n"
                                  "  cooks: 2\n"
                                  "}\n";

static recipe_config config(test_alloc *t) {
  ozni_allocator a = test_allocator(t);
  recipe_config cfg = recipe_default_config();
  cfg.alloc = a.alloc;
  cfg.release = a.release;
  cfg.alloc_ctx = a.ctx;
  return cfg;
}

static char *build(const recipe_config *cfg, const char *kitchen, const char *options) {
  recipe_source src = {"r.ozen", recipe_text, sizeof recipe_text - 1};
  return recipe_build(cfg, &src, 1, kitchen, kitchen != nullptr ? strlen(kitchen) : 0, options,
                      options != nullptr ? strlen(options) : 0);
}

void test_api_levels_by_null(void) {
  test_alloc t = {0};
  recipe_config cfg = config(&t);
  char *none = build(&cfg, nullptr, nullptr);
  char *opts = build(&cfg, nullptr, options_text);
  char *both = build(&cfg, kitchen_text, options_text);
  CHECK(none != nullptr && strstr(none, "\"level\":0,") != nullptr);
  CHECK(opts != nullptr && strstr(opts, "\"level\":1,") != nullptr);
  CHECK(both != nullptr && strstr(both, "\"level\":2,") != nullptr);
  CHECK(none != nullptr && strstr(none, "\"status\":\"ok\"") != nullptr);
  recipe_free_string(&cfg, none);
  recipe_free_string(&cfg, opts);
  recipe_free_string(&cfg, both);
}

void test_api_free_balance(void) {
  test_alloc t = {0};
  recipe_config cfg = config(&t);
  char *out = build(&cfg, kitchen_text, options_text);
  CHECK(out != nullptr);
  CHECK(t.live == 1);
  recipe_free_string(&cfg, out);
  CHECK(t.live == 0);
  recipe_config bad = recipe_default_config();
  CHECK(build(&bad, nullptr, nullptr) == nullptr);
}

void test_api_options_merge(void) {
  test_alloc t = {0};
  recipe_config cfg = config(&t);
  cfg.emit = RECIPE_EMIT_SCHEDULE;
  char *out = build(&cfg, nullptr, merged_text);
  CHECK(out != nullptr && strstr(out, "\"cooks\":2,") != nullptr);
  CHECK(out != nullptr && strstr(out, "\"level\":1,") != nullptr);
  recipe_free_string(&cfg, out);
  CHECK(t.live == 0);
}

static const char estimates_off_text[] = "options today {\n"
                                         "  estimates: off\n"
                                         "}\n";

static const char soup_text[] = "recipe onionSoup {\n"
                                "  ingredients {\n"
                                "    onion: 1 pcs\n"
                                "  }\n"
                                "  let soup = onion |> peel |> cut(dice, 10 mm) |> simmer(until: doneness >= done)\n"
                                "}\n";

void test_api_estimates_off(void) {
  test_alloc t = {0};
  recipe_config cfg = config(&t);
  char *on = build(&cfg, nullptr, nullptr);
  char *off = build(&cfg, nullptr, estimates_off_text);
  CHECK(on != nullptr && strstr(on, "\"estimates\":{\"on\":true,") != nullptr);
  CHECK(off != nullptr && strstr(off, "\"estimates\":{\"on\":false,") != nullptr);
  CHECK(off != nullptr && strstr(off, "\"status\":\"ok\"") != nullptr);
  recipe_free_string(&cfg, on);
  recipe_free_string(&cfg, off);
  recipe_source soup = {"soup.ozen", soup_text, sizeof soup_text - 1};
  char *timed = recipe_build(&cfg, &soup, 1, nullptr, 0, nullptr, 0);
  char *untimed = recipe_build(&cfg, &soup, 1, nullptr, 0, estimates_off_text, strlen(estimates_off_text));
  CHECK(timed != nullptr && strstr(timed, "\"code\":\"ASM010\"") != nullptr);
  CHECK(timed != nullptr && strstr(timed, "\"code\":\"SCH012\"") == nullptr);
  CHECK(untimed != nullptr && strstr(untimed, "\"code\":\"ASM010\"") == nullptr);
  CHECK(untimed != nullptr && strstr(untimed, "\"code\":\"SCH012\"") != nullptr);
  recipe_free_string(&cfg, timed);
  recipe_free_string(&cfg, untimed);
  CHECK(t.live == 0);
}

static const char lookup_text[] = "// kitchen ghost {\n"
                                  "phrases ja \"\"\"\n"
                                  "options ghost {\n"
                                  "\"\"\"\n"
                                  "kitchen first { }; local kitchen second { }\n"
                                  "local options today {\n"
                                  "  cooks: 2\n"
                                  "}\n";

void test_config_lookup(void) {
  test_alloc t = {0};
  ozni_allocator a = test_allocator(&t);
  ozni_limits lim = ozni_default_limits();
  ozni_source srcs[2] = {{"a.ozen", lookup_text, sizeof lookup_text - 1}, {"b.ozen", "kitchen first { }\n", 18}};
  ozni_config_ref ref;
  char *second = ozni_config_text(&a, &lim, srcs, 2, false, "second", &ref);
  CHECK(ref.count == 1 && ref.file == 0 && !ref.unread);
  CHECK(second != nullptr && strcmp(second, "\n\n\n\n                         kitchen second { }") == 0);
  CHECK(second != nullptr && ref.len == strlen(second));
  ozni_free_text(&a, second);
  char *today = ozni_config_text(&a, &lim, srcs, 2, true, "today", &ref);
  CHECK(ref.count == 1 && today != nullptr && strstr(today, "options today {\n  cooks: 2\n}") != nullptr);
  ozni_free_text(&a, today);
  ozni_free_text(&a, ozni_config_text(&a, &lim, srcs, 2, false, "first", &ref));
  CHECK(ref.count == 2 && ref.file == 0 && ref.other == 1);
  ozni_free_text(&a, ozni_config_text(&a, &lim, srcs, 2, false, "ghost", &ref));
  CHECK(ref.count == 0 && !ref.unread);
  ozni_free_text(&a, ozni_config_text(&a, &lim, srcs, 2, true, "ghost", &ref));
  CHECK(ref.count == 0 && !ref.unread);
  ozni_free_text(&a, ozni_config_text(&a, &lim, srcs, 2, false, "today", &ref));
  CHECK(ref.count == 0);
  lim.input_bytes = 20;
  ozni_free_text(&a, ozni_config_text(&a, &lim, srcs, 2, false, "second", &ref));
  CHECK(ref.count == 0 && ref.unread);
  CHECK(t.live == 0);
}

static const char *diagnostics_of(const char *json, size_t *len) {
  const char *p = json != nullptr ? strstr(json, "\"diagnostics\":[") : nullptr;
  if (p == nullptr) {
    return nullptr;
  }
  p += strlen("\"diagnostics\":");
  int depth = 0;
  bool text = false;
  for (const char *q = p; *q != '\0'; q++) {
    if (text) {
      text = *q != '"' || q[-1] == '\\';
    } else if (*q == '"') {
      text = true;
    } else if (*q == '[') {
      depth++;
    } else if (*q == ']' && --depth == 0) {
      *len = (size_t)(q + 1 - p);
      return p;
    }
  }
  return nullptr;
}

void test_api_emit_same(void) {
  test_alloc t = {0};
  recipe_config cfg = config(&t);
  char *plain = build(&cfg, nullptr, nullptr);
  cfg.emit = RECIPE_EMIT_SCHEDULE;
  char *with = build(&cfg, nullptr, nullptr);
  size_t na = 0, nb = 0;
  const char *a = diagnostics_of(plain, &na);
  const char *b = diagnostics_of(with, &nb);
  CHECK(a != nullptr && b != nullptr && na == nb && memcmp(a, b, na) == 0);
  CHECK(b != nullptr && strstr(with, "\"code\":\"SCH009\"") != nullptr);
  recipe_free_string(&cfg, plain);
  recipe_free_string(&cfg, with);
  CHECK(t.live == 0);
}

static const char lunch_a_text[] = "recipe lunch {\n"
                                   "  ingredients {\n"
                                   "    dashi: 400 ml\n"
                                   "  }\n"
                                   "  let simmered = simmer(dashi, 5 min)\n"
                                   "}\n";
static const char lunch_b_text[] = "recipe lunch {\n"
                                   "  ingredients {\n"
                                   "    rice: 300 g\n"
                                   "  }\n"
                                   "  let washed = wash(rice)\n"
                                   "}\n";

static char *build_entry(const recipe_config *cfg, const char *entry) {
  recipe_config with = *cfg;
  with.entry = entry;
  recipe_source srcs[2] = {{"a.ozen", lunch_a_text, sizeof lunch_a_text - 1},
                           {"b.ozen", lunch_b_text, sizeof lunch_b_text - 1}};
  return recipe_build(&with, srcs, 2, nullptr, 0, nullptr, 0);
}

void test_api_entry_unknown(void) {
  test_alloc t = {0};
  recipe_config cfg = config(&t);
  char *out = build_entry(&cfg, "nosuch");
  CHECK(out != nullptr && strstr(out, "\"status\":\"error\"") != nullptr);
  CHECK(out != nullptr && strstr(out, "\"code\":\"NAM010\"") != nullptr);
  CHECK(out != nullptr && strstr(out, "\"args\":[\"nosuch\"]") != nullptr);
  recipe_free_string(&cfg, out);
  CHECK(t.live == 0);
}

void test_api_entry_ambiguous(void) {
  test_alloc t = {0};
  recipe_config cfg = config(&t);
  char *out = build_entry(&cfg, "lunch");
  CHECK(out != nullptr && strstr(out, "\"status\":\"error\"") != nullptr);
  CHECK(out != nullptr && strstr(out, "\"code\":\"NAM009\"") != nullptr);
  CHECK(out != nullptr && strstr(out, "\"args\":[\"a.lunch\",\"b.lunch\"]") != nullptr);
  recipe_free_string(&cfg, out);
  CHECK(t.live == 0);
}

void test_api_entry_qualified(void) {
  test_alloc t = {0};
  recipe_config cfg = config(&t);
  char *a = build_entry(&cfg, "a.lunch");
  char *b = build_entry(&cfg, "b.lunch");
  CHECK(a != nullptr && strstr(a, "\"status\":\"ok\"") != nullptr);
  CHECK(a != nullptr && strstr(a, "\"entry\":\"lunch\"") != nullptr);
  CHECK(a != nullptr && strstr(a, "\"code\":\"SAF001\"") == nullptr);
  CHECK(b != nullptr && strstr(b, "\"code\":\"SAF001\"") != nullptr);
  CHECK(b != nullptr && strstr(b, "\"args\":[\"300 s\"]") == nullptr);
  recipe_free_string(&cfg, a);
  recipe_free_string(&cfg, b);
  CHECK(t.live == 0);
}
