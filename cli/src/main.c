/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#define _XOPEN_SOURCE 700
#include <dirent.h>
#include <errno.h>
#include <ftw.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#include "../../core/include/ozen.h"
#include "ozni.h"
#include "agents_template.h"
#include "sarif.h"

#ifndef OZEN_VERSION
#define OZEN_VERSION "0.0.0"
#endif

typedef struct heap {
  unsigned long count;
  unsigned long fail_at;
} heap;

static void *heap_alloc(void *ctx, size_t size) {
  heap *h = ctx;
  if (++h->count == h->fail_at) {
    return nullptr;
  }
  return malloc(size);
}

static void heap_release(void *ctx, void *ptr, size_t size) {
  (void)ctx;
  (void)size;
  free(ptr);
}

static char *read_file(const char *path, size_t *len) {
  FILE *f = fopen(path, "rb");
  if (f == nullptr) {
    return nullptr;
  }
  size_t cap = 4096, n = 0;
  char *buf = malloc(cap + 1);
  while (buf != nullptr) {
    size_t got = fread(buf + n, 1, cap - n, f);
    n += got;
    if (got == 0) {
      break;
    }
    if (n == cap) {
      char *bigger = realloc(buf, cap * 2 + 1);
      if (bigger == nullptr) {
        free(buf);
        buf = nullptr;
        break;
      }
      buf = bigger;
      cap *= 2;
    }
  }
  int failed = ferror(f);
  fclose(f);
  if (failed && buf != nullptr) {
    free(buf);
    return nullptr;
  }
  if (buf != nullptr) {
    buf[n] = '\0';
  }
  *len = n;
  return buf;
}

static char *dup_text(const char *s) {
  size_t n = strlen(s);
  char *out = malloc(n + 1);
  if (out != nullptr) {
    memcpy(out, s, n + 1);
  }
  return out;
}

typedef struct strings {
  char **items;
  size_t n;
  size_t cap;
} strings;

static bool push_string(strings *l, const char *s) {
  if (l->n == l->cap) {
    size_t cap = l->cap == 0 ? 16 : l->cap * 2;
    char **p = realloc(l->items, cap * sizeof *p);
    if (p == nullptr) {
      return false;
    }
    l->items = p;
    l->cap = cap;
  }
  l->items[l->n] = dup_text(s);
  return l->items[l->n++] != nullptr;
}

static void free_strings(strings *l) {
  for (size_t i = 0; i < l->n; i++) {
    free(l->items[i]);
  }
  free(l->items);
  *l = (strings){0};
}

static int walk(strings *l, const char *dir) {
  DIR *d = opendir(dir[0] == '\0' ? "." : dir);
  if (d == nullptr) {
    return -1;
  }
  struct dirent *e;
  int rc = 0;
  while (rc == 0 && (e = readdir(d)) != nullptr) {
    if (e->d_name[0] == '.' || (dir[0] == '\0' && strcmp(e->d_name, "out") == 0)) {
      continue;
    }
    char path[4096];
    int n = snprintf(path, sizeof path, "%s%s%s", dir, dir[0] == '\0' ? "" : "/", e->d_name);
    if (n < 0 || (size_t)n >= sizeof path) {
      rc = -1;
      break;
    }
    struct stat st;
    if (stat(path, &st) != 0) {
      continue;
    }
    if (S_ISDIR(st.st_mode)) {
      rc = walk(l, path);
    } else {
      size_t len = strlen(path);
      if (len > 5 && strcmp(path + len - 5, ".ozen") == 0 && !push_string(l, path)) {
        rc = -1;
      }
    }
  }
  closedir(d);
  return rc;
}

static bool stat_file(const char *path) {
  struct stat st;
  return stat(path, &st) == 0 && S_ISREG(st.st_mode);
}

static int cmp_path(const void *a, const void *b) { return strcmp(*(char *const *)a, *(char *const *)b); }

/* Options */

typedef struct cli_options {
  const char *kitchen;
  const char *options;
  const char *entry;
  const char *servings;
  const char *cooks;
  const char *serve_at;
  const char *cleanup;
  const char *prefer;
  const char *format;
  const char *estimates;
  const char *kind;
  const char *lang;
  const char *dialect;
  const char *stage;
  const char *output;
  bool strict;
  bool no_spans;
  bool rules;
  bool help;
  strings levels[3];
  unsigned emit;
} cli_options;

static ozni_limits limits;
static ozni_settings settings;
static cli_options opt;
static const char *level_names[64];
static uint8_t level_kinds[64];
static size_t nlevels;

typedef enum flag_kind : uint8_t {
  FLAG_VALUE,
  FLAG_STRICT,
  FLAG_RECORD,
  FLAG_FIXES,
  FLAG_ALLOW,
  FLAG_WARN,
  FLAG_DENY,
  FLAG_EMIT,
  FLAG_MAX_INPUT_BYTES,
  FLAG_MAX_DEPTH,
  FLAG_MAX_NODES,
  FLAG_MAX_STEPS,
  FLAG_FAIL_ALLOC_AT,
} flag_kind;

static const struct flag_row {
  const char *line;
  const char *flag;
  const char *short_name;
  const char *value;
  const char *field;
  flag_kind kind;
  const char **slot;
} flag_rows[] = {
    {"options: ", "--kitchen", "-k", "NAME|FILE", nullptr, FLAG_VALUE, &opt.kitchen},
    {nullptr, "--options", nullptr, "NAME|FILE", nullptr, FLAG_VALUE, &opt.options},
    {nullptr, "--entry", nullptr, "NAME", nullptr, FLAG_VALUE, &opt.entry},
    {nullptr, "--servings", "-s", "N", "servings", FLAG_VALUE, &opt.servings},
    {nullptr, "--cooks", "-c", "N", "cooks", FLAG_VALUE, &opt.cooks},
    {"         ", "--serve-at", "-t", "TIME", "serveAt", FLAG_VALUE, &opt.serve_at},
    {nullptr, "--cleanup", nullptr, "MODE", "cleanup", FLAG_VALUE, &opt.cleanup},
    {nullptr, "--prefer", nullptr, "A,B", "prefer", FLAG_VALUE, &opt.prefer},
    {nullptr, "--strict", nullptr, nullptr, "strict", FLAG_STRICT, nullptr},
    {nullptr, "--record", nullptr, nullptr, nullptr, FLAG_RECORD, nullptr},
    {nullptr, "--allow", nullptr, "NAME", "allow", FLAG_ALLOW, nullptr},
    {nullptr, "--warn", nullptr, "NAME", "warn", FLAG_WARN, nullptr},
    {nullptr, "--deny", nullptr, "NAME", "deny", FLAG_DENY, nullptr},
    {"         ", "--format", nullptr, "text|json|sarif", nullptr, FLAG_VALUE, &opt.format},
    {nullptr, "--emit", nullptr, "LIST", nullptr, FLAG_EMIT, nullptr},
    {nullptr, "--fixes", nullptr, nullptr, nullptr, FLAG_FIXES, nullptr},
    {nullptr, "--estimates", nullptr, "on|off", "estimates", FLAG_VALUE, &opt.estimates},
    {"         ", "--max-input-bytes", nullptr, "N", nullptr, FLAG_MAX_INPUT_BYTES, nullptr},
    {nullptr, "--max-depth", nullptr, "N", nullptr, FLAG_MAX_DEPTH, nullptr},
    {nullptr, "--max-nodes", nullptr, "N", nullptr, FLAG_MAX_NODES, nullptr},
    {nullptr, "--max-steps", nullptr, "N", nullptr, FLAG_MAX_STEPS, nullptr},
    {nullptr, "--fail-alloc-at", nullptr, "N", nullptr, FLAG_FAIL_ALLOC_AT, nullptr},
    {"render:  ", "--kind", nullptr, "recipe|schedule|shopping|html|settings", nullptr, FLAG_VALUE, &opt.kind},
    {nullptr, "--lang", nullptr, "ja|en", nullptr, FLAG_VALUE, &opt.lang},
    {nullptr, "--dialect", nullptr, "NAME", nullptr, FLAG_VALUE, &opt.dialect},
    {nullptr, "--stage", nullptr, "NAME", nullptr, FLAG_VALUE, &opt.stage},
    {nullptr, "--output", "-o", "FILE", nullptr, FLAG_VALUE, &opt.output},
};

static void put_usage(FILE *f) {
  fputs("usage: ozen init [DIR] [--name NAME]\n"
        "       ozen check [OPTIONS] [ENTRY|FILE]\n"
        "       ozen build [OPTIONS] [ENTRY|FILE...]\n"
        "       ozen render [OPTIONS] [ENTRY|FILE]\n"
        "       ozen bundle [ENTRY] [-o FILE]\n"
        "       ozen unbundle FILE [-o DIR]\n"
        "       ozen debug ast [--no-spans] [--rules] FILE\n"
        "       ozen debug modules\n"
        "       ozen debug definitions [FILE]\n"
        "       ozen debug steps|requires|ir|schedule|record [FILE]\n"
        "       ozen debug entry [--entry NAME] [FILE]\n"
        "       ozen debug options [OPTIONS]\n"
        "       ozen debug embedded-std\n"
        "       ozen debug embedded-estimates\n"
        "       ozen debug annotations\n"
        "       ozen debug fields\n"
        "       ozen debug std-check\n"
        "       ozen --version\n"
        "       ozen --help\n",
        f);
  for (size_t k = 0; k < sizeof flag_rows / sizeof flag_rows[0]; k++) {
    const struct flag_row *row = &flag_rows[k];
    if (row->line != nullptr) {
      fputs(k == 0 ? "" : "\n", f);
      fputs(row->line, f);
    } else {
      fputs(" ", f);
    }
    if (row->short_name != nullptr) {
      fprintf(f, "%s/", row->short_name);
    }
    fputs(row->flag, f);
    if (row->value != nullptr) {
      fprintf(f, " %s", row->value);
    }
  }
  fputs("\n", f);
}

static int usage(void) {
  put_usage(stderr);
  return 2;
}

static int unread_flag(const char *cmd) {
  bool render = strcmp(cmd, "render") == 0;
  bool output_ok = render || strcmp(cmd, "bundle") == 0 || strcmp(cmd, "unbundle") == 0;
  bool after = false;
  for (size_t k = 0; k < sizeof flag_rows / sizeof flag_rows[0]; k++) {
    const struct flag_row *row = &flag_rows[k];
    after = after || (row->line != nullptr && strncmp(row->line, "render:", 7) == 0);
    if (!after || row->slot == nullptr || *row->slot == nullptr) {
      continue;
    }
    if (row->slot == &opt.output && !output_ok) {
      fputs("cli: --output applies to render, bundle and unbundle only\n", stderr);
      return 2;
    }
    if (row->slot != &opt.output && !render) {
      fprintf(stderr, "cli: %s applies to render only\n", row->flag);
      return 2;
    }
  }
  return 0;
}

static bool parse_number(const char *s, unsigned long long *out) {
  if (*s == '\0') {
    return false;
  }
  unsigned long long v = 0;
  for (; *s != '\0'; s++) {
    if (*s < '0' || *s > '9' || v > 100000000000000ull) {
      return false;
    }
    v = v * 10 + (unsigned long long)(*s - '0');
  }
  *out = v;
  return true;
}

static int take_options(int argc, char **argv, heap *h) {
  int out = 1;
  for (int i = 1; i < argc; i++) {
    const char *a = argv[i];
    if (a[0] != '-' || strcmp(a, "-") == 0 || strcmp(a, "--version") == 0) {
      argv[out++] = argv[i];
      continue;
    }
    const struct flag_row *row = nullptr;
    for (size_t k = 0; k < sizeof flag_rows / sizeof flag_rows[0] && row == nullptr; k++) {
      if (strcmp(a, flag_rows[k].flag) == 0 || (flag_rows[k].short_name != nullptr && strcmp(a, flag_rows[k].short_name) == 0)) {
        row = &flag_rows[k];
      }
    }
    if (row == nullptr && (strcmp(a, "--help") == 0 || strcmp(a, "-h") == 0)) {
      opt.help = true;
      continue;
    }
    if (row == nullptr && (strcmp(a, "--no-spans") == 0 || strcmp(a, "--rules") == 0)) {
      opt.no_spans = opt.no_spans || a[2] == 'n';
      opt.rules = opt.rules || a[2] == 'r';
      continue;
    }
    if (row == nullptr) {
      fprintf(stderr, "cli: unknown option: %s\n", a);
      return -2;
    }
    if (row->value != nullptr && i + 1 >= argc) {
      return -1;
    }
    unsigned long long v = 0;
    switch (row->kind) {
    case FLAG_VALUE:
      *row->slot = argv[++i];
      break;
    case FLAG_STRICT:
      opt.strict = true;
      settings.strict = true;
      break;
    case FLAG_RECORD:
      settings.record = true;
      break;
    case FLAG_FIXES:
      settings.fixes = true;
      break;
    case FLAG_ALLOW:
    case FLAG_WARN:
    case FLAG_DENY: {
      int level = row->kind == FLAG_ALLOW ? OZNI_LEVEL_ALLOW : row->kind == FLAG_WARN ? OZNI_LEVEL_WARN : OZNI_LEVEL_DENY;
      if (nlevels >= sizeof level_names / sizeof level_names[0]) {
        return -1;
      }
      level_names[nlevels] = argv[++i];
      level_kinds[nlevels++] = (uint8_t)level;
      if (!push_string(&opt.levels[level], argv[i])) {
        return -1;
      }
      settings.level_names = level_names;
      settings.level_kinds = level_kinds;
      settings.nlevels = nlevels;
      break;
    }
    case FLAG_EMIT: {
      static const struct {
        const char *name;
        unsigned bit;
      } kinds[] = {
#define OZNI_EMIT(name, bit, key) {#name, bit},
#include "emit.def"
#undef OZNI_EMIT
      };
      char list[256];
      snprintf(list, sizeof list, "%s", argv[++i]);
      for (char *rest = nullptr, *tok = strtok_r(list, ",", &rest); tok != nullptr; tok = strtok_r(nullptr, ",", &rest)) {
        bool known = false;
        for (size_t k = 0; k < sizeof kinds / sizeof kinds[0]; k++) {
          if (strcmp(tok, kinds[k].name) == 0) {
            opt.emit |= kinds[k].bit;
            known = true;
          }
        }
        if (!known) {
          return -1;
        }
      }
      break;
    }
    case FLAG_MAX_INPUT_BYTES:
    case FLAG_MAX_DEPTH:
    case FLAG_MAX_NODES:
    case FLAG_MAX_STEPS:
    case FLAG_FAIL_ALLOC_AT:
      if (!parse_number(argv[i + 1], &v)) {
        return -1;
      }
      i++;
      if (row->kind == FLAG_MAX_INPUT_BYTES) {
        limits.input_bytes = (size_t)v;
      } else if (row->kind == FLAG_MAX_DEPTH) {
        limits.depth = (uint32_t)(v > UINT32_MAX ? UINT32_MAX : v);
      } else if (row->kind == FLAG_MAX_NODES) {
        limits.nodes = (uint32_t)(v > UINT32_MAX ? UINT32_MAX : v);
      } else if (row->kind == FLAG_MAX_STEPS) {
        limits.steps = v;
      } else {
        h->fail_at = (unsigned long)v;
      }
      break;
    }
  }
  if (opt.format != nullptr && strcmp(opt.format, "text") != 0 && strcmp(opt.format, "json") != 0 &&
      strcmp(opt.format, "sarif") != 0) {
    return -1;
  }
  if (opt.estimates != nullptr && strcmp(opt.estimates, "on") != 0 && strcmp(opt.estimates, "off") != 0) {
    return -1;
  }
  settings.estimates = opt.estimates == nullptr               ? OZNI_ESTIMATES_FIELD
                       : strcmp(opt.estimates, "on") == 0 ? OZNI_ESTIMATES_ON
                                                          : OZNI_ESTIMATES_OFF;
  settings.json = opt.format != nullptr && strcmp(opt.format, "json") == 0;
  settings.entry = opt.entry;
  return out;
}

static bool format_is(const char *f) { return opt.format != nullptr && strcmp(opt.format, f) == 0; }

static bool condition_flags(void) {
  return opt.servings != nullptr || opt.cooks != nullptr || opt.serve_at != nullptr || opt.cleanup != nullptr ||
         opt.prefer != nullptr;
}

/* Projects and declarations */

typedef struct project {
  strings paths;
  ozni_source *srcs;
  size_t n;
} project;

static void free_project(project *p) {
  for (size_t i = 0; p->srcs != nullptr && i < p->n; i++) {
    free((void *)p->srcs[i].text);
  }
  free(p->srcs);
  free_strings(&p->paths);
  *p = (project){0};
}

static int load_project(project *p, const char *file, bool allow_empty) {
  if (file == nullptr && allow_empty && !stat_file("package.ozen")) {
    p->srcs = calloc(3, sizeof *p->srcs);
    return p->srcs == nullptr ? 2 : 0;
  }
  if (file != nullptr && stat_file(file)) {
    if (!push_string(&p->paths, file)) {
      return 2;
    }
  } else if (stat_file("package.ozen")) {
    if (walk(&p->paths, "") != 0) {
      fputs("ozen: cannot read the project folder\n", stderr);
      return 2;
    }
  } else {
    fputs("ozen: no FILE given and no package.ozen in this folder\n", stderr);
    return 2;
  }
  qsort(p->paths.items, p->paths.n, sizeof *p->paths.items, cmp_path);
  p->srcs = calloc(p->paths.n + 3, sizeof *p->srcs);
  if (p->srcs == nullptr) {
    return 2;
  }
  for (size_t i = 0; i < p->paths.n; i++) {
    size_t len = 0;
    char *text = read_file(p->paths.items[i], &len);
    if (text == nullptr) {
      fprintf(stderr, "ozen: cannot read %s\n", p->paths.items[i]);
      return 2;
    }
    p->srcs[p->n++] = (ozni_source){p->paths.items[i], text, len};
  }
  return 0;
}

static size_t skip_space(const char *t, size_t n, size_t i) {
  while (i < n) {
    if (t[i] == ' ' || t[i] == '\t' || t[i] == '\r' || t[i] == '\n') {
      i++;
    } else if (i + 1 < n && t[i] == '/' && t[i + 1] == '/') {
      while (i < n && t[i] != '\n') {
        i++;
      }
    } else {
      break;
    }
  }
  return i;
}

static bool ident_char(char c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
}

static bool word_at(const char *t, size_t n, size_t i, const char *w) {
  size_t k = strlen(w);
  return i + k <= n && memcmp(t + i, w, k) == 0 && (i + k == n || !ident_char(t[i + k]));
}

typedef struct config_text {
  char *text;
  size_t len;
  bool by_name;
} config_text;

static void *plain_alloc(void *ctx, size_t size) {
  (void)ctx;
  return malloc(size);
}

static void plain_release(void *ctx, void *ptr, size_t size) {
  (void)ctx;
  (void)size;
  free(ptr);
}

static int resolve_config(const project *p, const char *value, bool options, config_text *out) {
  *out = (config_text){0};
  if (value == nullptr) {
    return 0;
  }
  const ozni_allocator plain = {plain_alloc, plain_release, nullptr};
  ozni_config_ref ref;
  if (stat_file(value)) {
    size_t len = 0;
    char *text = read_file(value, &len);
    if (text == nullptr) {
      fprintf(stderr, "ozen: cannot read %s\n", value);
      return 2;
    }
    ozni_source src = {value, text, len};
    ozni_limits whole = limits;
    whole.input_bytes = len;
    char *slice = ozni_config_text(&plain, &whole, &src, 1, options, nullptr, &ref);
    if (slice != nullptr && (ref.unread || (options && ref.count == 1))) {
      free(slice);
      out->text = text;
      out->len = len;
      return 0;
    }
    free(text);
    if (slice != nullptr && ref.count != 1) {
      fprintf(stderr, options ? "cli: options not found in %s\n" : "cli: kitchen not found in %s\n", value);
      free(slice);
      return 2;
    }
    out->text = slice;
    out->len = ref.len;
    return slice == nullptr ? 2 : 0;
  }
  char *slice = ozni_config_text(&plain, &limits, p->srcs, p->n, options, value, &ref);
  if (slice == nullptr) {
    return 2;
  }
  if (ref.count == 0 && !ref.unread) {
    fprintf(stderr, options ? "cli: options not found: %s\n" : "cli: kitchen not found: %s\n", value);
    free(slice);
    return 2;
  }
  if (ref.count > 1) {
    fprintf(stderr, options ? "cli: options are ambiguous: %s (%s, %s)\n" : "cli: kitchen is ambiguous: %s (%s, %s)\n",
            value, p->srcs[ref.file].path, p->srcs[ref.other].path);
    free(slice);
    return 2;
  }
  out->by_name = true;
  if (ref.count == 0) {
    free(slice);
    return 0;
  }
  out->text = slice;
  out->len = ref.len;
  return 0;
}

static void append(char **buf, size_t *len, size_t *cap, const char *s, size_t n) {
  if (*buf == nullptr || *len + n + 1 > *cap) {
    size_t c = (*cap + n + 1) * 2;
    char *b = realloc(*buf, c);
    if (b == nullptr) {
      return;
    }
    *buf = b;
    *cap = c;
  }
  memcpy(*buf + *len, s, n);
  *len += n;
  (*buf)[*len] = '\0';
}

static void appends(char **buf, size_t *len, size_t *cap, const char *s) { append(buf, len, cap, s, strlen(s)); }

static char *cli_options_text(const char *base, size_t base_len, bool levels, size_t *out_len) {
  char *buf = nullptr;
  size_t len = 0, cap = 0;
  appends(&buf, &len, &cap, "");
  if (base != nullptr && base_len > 0) {
    append(&buf, &len, &cap, base, base_len);
    if (buf != nullptr && len > 0 && buf[len - 1] != '\n') {
      appends(&buf, &len, &cap, "\n");
    }
  }
  bool any_level =
      levels && (opt.strict || opt.estimates != nullptr || opt.levels[0].n + opt.levels[1].n + opt.levels[2].n > 0);
  if (condition_flags() || any_level) {
    char line[512];
    appends(&buf, &len, &cap, "options cli {\n");
    const char *fields[4] = {opt.servings, opt.cooks, opt.serve_at, opt.cleanup};
    static const char *const names[4] = {"servings", "cooks", "serveAt", "cleanup"};
    for (int k = 0; k < 4; k++) {
      if (fields[k] != nullptr) {
        snprintf(line, sizeof line, "  %s: %s\n", names[k], fields[k]);
        appends(&buf, &len, &cap, line);
      }
    }
    if (opt.prefer != nullptr) {
      appends(&buf, &len, &cap, "  prefer: [");
      char list[256];
      snprintf(list, sizeof list, "%s", opt.prefer);
      bool first = true;
      for (char *rest = nullptr, *tok = strtok_r(list, ",", &rest); tok != nullptr; tok = strtok_r(nullptr, ",", &rest)) {
        appends(&buf, &len, &cap, first ? "" : ", ");
        appends(&buf, &len, &cap, tok);
        first = false;
      }
      appends(&buf, &len, &cap, "]\n");
    }
    if (levels && opt.strict) {
      appends(&buf, &len, &cap, "  strict: on\n");
    }
    if (levels && opt.estimates != nullptr) {
      snprintf(line, sizeof line, "  estimates: %s\n", opt.estimates);
      appends(&buf, &len, &cap, line);
    }
    static const char *const lnames[3] = {"allow", "warn", "deny"};
    for (int k = 0; levels && k < 3; k++) {
      if (opt.levels[k].n == 0) {
        continue;
      }
      snprintf(line, sizeof line, "  %s: [", lnames[k]);
      appends(&buf, &len, &cap, line);
      for (size_t i = 0; i < opt.levels[k].n; i++) {
        snprintf(line, sizeof line, "%s%s", i == 0 ? "" : ", ", opt.levels[k].items[i]);
        appends(&buf, &len, &cap, line);
      }
      appends(&buf, &len, &cap, "]\n");
    }
    appends(&buf, &len, &cap, "}\n");
  }
  *out_len = len;
  return buf;
}

static bool result_failed(const char *json) { return strstr(json, "\"status\":\"error\"") != nullptr; }

/* Text output through the core */

static int emit_text(const ozni_allocator *a, char *text, int has_errors) {
  if (text == nullptr) {
    fputs("ozen: out of memory\n", stderr);
    return 2;
  }
  fputs(text, stdout);
  ozni_free_text(a, text);
  return has_errors ? 1 : 0;
}

typedef struct run_inputs {
  ozni_settings set;
  char *kitchen;
  char *base;
  char *options;
  size_t extra;
} run_inputs;

static void run_free(run_inputs *in) {
  free(in->kitchen);
  free(in->base);
  free(in->options);
}

static int run_prepare(project *p, const char *entry, run_inputs *in) {
  *in = (run_inputs){.set = settings};
  in->set.entry = entry;
  config_text kitchen = {0}, base = {0};
  int rc = 0;
  if (opt.kitchen != nullptr) {
    rc = resolve_config(p, opt.kitchen, false, &kitchen);
    in->kitchen = kitchen.text;
    if (rc == 0 && kitchen.by_name) {
      in->set.kitchen = opt.kitchen;
    } else if (rc == 0) {
      in->set.kitchen = "<kitchen>";
      p->srcs[p->n + in->extra++] = (ozni_source){"<kitchen>", kitchen.text, kitchen.len};
    }
  }
  if (rc == 0 && opt.options != nullptr && !condition_flags() && !stat_file(opt.options)) {
    rc = resolve_config(p, opt.options, true, &base);
    in->base = base.text;
    in->set.options = opt.options;
  } else if (rc == 0 && (opt.options != nullptr || condition_flags())) {
    rc = resolve_config(p, opt.options, true, &base);
    in->base = base.text;
    size_t len = 0;
    if (rc == 0 && base.by_name) {
      in->options = cli_options_text(nullptr, 0, false, &len);
      in->set.options = opt.options;
      in->set.flags = "<options>";
    } else if (rc == 0) {
      in->options = cli_options_text(base.text, base.len, false, &len);
      in->set.options = "<options>";
    }
    if (in->options != nullptr) {
      p->srcs[p->n + in->extra++] = (ozni_source){"<options>", in->options, len};
    }
  }
  if (rc != 0) {
    run_free(in);
  }
  return rc;
}

static int text_run(const ozni_allocator *a, project *p, ozni_mode mode, const char *entry, char **text_out,
                    int *errors_out) {
  run_inputs in;
  int rc = run_prepare(p, entry, &in);
  if (rc != 0) {
    return rc;
  }
  in.set.schedule = mode == OZNI_MODE_CHECK && (opt.emit & (OZNI_EMIT_schedule | OZNI_EMIT_steps)) != 0;
  int has_errors = 0;
  *text_out = ozni_run_text(a, &limits, &in.set, p->srcs, p->n + in.extra, mode, entry, &has_errors);
  *errors_out = has_errors;
  run_free(&in);
  return -1;
}

static int json_run(const ozni_allocator *a, project *p, const char *entry, unsigned emit, char **json_out) {
  run_inputs in;
  int rc = run_prepare(p, entry, &in);
  if (rc != 0) {
    return rc;
  }
  int has_errors = 0;
  *json_out = ozni_run_json(a, &limits, &in.set, p->srcs, p->n + in.extra, emit, &has_errors);
  run_free(&in);
  return -1;
}

/* Entries */

typedef struct entry_ref {
  char *module;
  char *name;
  size_t count;
} entry_ref;

typedef struct entry_list {
  entry_ref *items;
  size_t n;
} entry_list;

static char *module_of_path(const char *path) {
  size_t n = strlen(path);
  if (n > 5 && strcmp(path + n - 5, ".ozen") == 0) {
    n -= 5;
  }
  char *m = malloc(n + 1);
  if (m == nullptr) {
    return nullptr;
  }
  for (size_t i = 0; i < n; i++) {
    m[i] = path[i] == '/' ? '.' : path[i];
  }
  m[n] = '\0';
  return m;
}

static bool is_manifest(const char *path) {
  size_t n = strlen(path);
  return n >= 12 && strcmp(path + n - 12, "package.ozen") == 0 && (n == 12 || path[n - 13] == '/');
}

static void collect_entries(const project *p, entry_list *out) {
  for (size_t f = 0; f < p->n; f++) {
    const char *t = p->srcs[f].text, *path = p->srcs[f].path;
    size_t len = p->srcs[f].len;
    if (is_manifest(path)) {
      continue;
    }
    for (size_t i = 0; i < len; i++) {
      if (i > 0 && t[i - 1] != '\n') {
        continue;
      }
      size_t j = word_at(t, len, i, "recipe") ? i + 6 : word_at(t, len, i, "menu") ? i + 4 : len;
      if (j >= len) {
        continue;
      }
      j = skip_space(t, len, j);
      size_t k = j;
      while (k < len && ident_char(t[k])) {
        k++;
      }
      if (k == j) {
        continue;
      }
      entry_ref *items = realloc(out->items, (out->n + 1) * sizeof *items);
      char *name = malloc(k - j + 1);
      if (items == nullptr || name == nullptr) {
        free(name);
        if (items != nullptr) {
          out->items = items;
        }
        return;
      }
      out->items = items;
      memcpy(name, t + j, k - j);
      name[k - j] = '\0';
      out->items[out->n++] = (entry_ref){module_of_path(path), name, 0};
    }
  }
  for (size_t i = 0; i < out->n; i++) {
    for (size_t k = 0; k < out->n; k++) {
      out->items[i].count += out->items[i].module != nullptr && out->items[k].module != nullptr &&
                                     strcmp(out->items[i].module, out->items[k].module) == 0
                                 ? 1
                                 : 0;
    }
  }
}

static void free_entries(entry_list *l) {
  for (size_t i = 0; i < l->n; i++) {
    free(l->items[i].module);
    free(l->items[i].name);
  }
  free(l->items);
  *l = (entry_list){0};
}

static bool module_exists(const project *p, const char *m) {
  for (size_t f = 0; f < p->n; f++) {
    char *name = module_of_path(p->srcs[f].path);
    bool same = name != nullptr && strcmp(name, m) == 0 && !is_manifest(p->srcs[f].path);
    free(name);
    if (same) {
      return true;
    }
  }
  return false;
}

static int cmp_entry(const void *a, const void *b) {
  const entry_ref *x = a, *y = b;
  int r = strcmp(x->module, y->module);
  return r != 0 ? r : strcmp(x->name, y->name);
}

static bool split_target(const project *p, const char *arg, char *module, size_t msize, char *name, size_t nsize) {
  size_t len = strlen(arg);
  for (size_t k = 1; k <= len; k++) {
    if (k < len && arg[k] != '.') {
      continue;
    }
    char prefix[1024];
    snprintf(prefix, sizeof prefix, "%.*s", (int)k, arg);
    if (module_exists(p, prefix)) {
      snprintf(module, msize, "%s", prefix);
      snprintf(name, nsize, "%s", k < len ? arg + k + 1 : "");
      return true;
    }
  }
  return false;
}

static bool in_target(const entry_ref *e, const char *module, bool folder) {
  size_t mlen = strlen(module);
  return folder ? strncmp(e->module, module, mlen) == 0 && e->module[mlen] == '.' : strcmp(e->module, module) == 0;
}

static int select_entries(const project *p, const entry_list *all, int nargs, char **args, bool *chosen) {
  for (size_t i = 0; i < all->n; i++) {
    chosen[i] = nargs == 0;
  }
  for (int a = 0; a < nargs; a++) {
    const char *arg = args[a];
    if (strchr(arg, ':') != nullptr) {
      fputs("cli: use a module path, not file:name\n", stderr);
      return 2;
    }
    char module[1024] = "", name[256] = "";
    bool folder = false;
    if (stat_file(arg)) {
      char *m = module_of_path(arg);
      snprintf(module, sizeof module, "%s", m != nullptr ? m : "");
      free(m);
    } else if (!split_target(p, arg, module, sizeof module, name, sizeof name)) {
      snprintf(module, sizeof module, "%s", arg);
      folder = true;
    }
    if (name[0] == '\0' && opt.entry != nullptr) {
      snprintf(name, sizeof name, "%s", opt.entry);
    }
    size_t matched = 0;
    for (size_t i = 0; i < all->n; i++) {
      matched += in_target(&all->items[i], module, folder) && (name[0] == '\0' || strcmp(all->items[i].name, name) == 0);
    }
    if (!folder && name[0] == '\0' && matched > 1) {
      fputs("cli: several entries; choose one of: ", stderr);
      bool first = true;
      for (size_t i = 0; i < all->n; i++) {
        if (strcmp(all->items[i].module, module) == 0) {
          fprintf(stderr, "%s%s", first ? "" : ", ", all->items[i].name);
          first = false;
        }
      }
      fputs("\n", stderr);
      return 2;
    }
    if (matched == 0) {
      fprintf(stderr, "cli: no entry matches %s\n", arg);
      return 2;
    }
    for (size_t i = 0; i < all->n; i++) {
      chosen[i] = chosen[i] ||
                  (in_target(&all->items[i], module, folder) && (name[0] == '\0' || strcmp(all->items[i].name, name) == 0));
    }
  }
  return 0;
}

static int remove_entry(const char *path, const struct stat *st, int flag, struct FTW *ftw) {
  (void)st;
  (void)flag;
  (void)ftw;
  return remove(path);
}

static bool make_dirs(const char *path) {
  char buf[4096];
  snprintf(buf, sizeof buf, "%s", path);
  for (char *s = buf + 1; *s != '\0'; s++) {
    if (*s == '/') {
      *s = '\0';
      if (mkdir(buf, 0777) != 0 && errno != EEXIST) {
        return false;
      }
      *s = '/';
    }
  }
  return mkdir(buf, 0777) == 0 || errno == EEXIST;
}

static bool write_text(const char *dir, const char *name, const char *text) {
  char path[8192];
  snprintf(path, sizeof path, "%s/%s", dir, name);
  FILE *f = fopen(path, "wb");
  if (f == nullptr) {
    return false;
  }
  fputs(text, f);
  return fclose(f) == 0;
}

static long long count_of(const char *json, const char *key) {
  char pat[64];
  snprintf(pat, sizeof pat, "\"%s\":", key);
  const char *at = strstr(json, pat);
  return at != nullptr ? strtoll(at + strlen(pat), nullptr, 10) : 0;
}

static void build_one(const ozni_allocator *a, project *p, const entry_ref *e, FILE *index, size_t *total,
                      size_t *passed) {
  char dir[4096], rel[2048];
  snprintf(rel, sizeof rel, "%s", e->module);
  for (char *s = rel; *s != '\0'; s++) {
    *s = *s == '.' ? '/' : *s;
  }
  if (e->count > 1) {
    size_t n = strlen(rel);
    snprintf(rel + n, sizeof rel - n, "/%s", e->name);
  }
  snprintf(dir, sizeof dir, "out/%s", rel);
  make_dirs(dir);
  char *diags = nullptr, *sched = nullptr;
  json_run(a, p, e->name, 0, &diags);
  json_run(a, p, e->name, OZNI_EMIT_schedule, &sched);
  char *ir = nullptr;
  int errors = 0;
  int trc = text_run(a, p, OZNI_MODE_IR, e->name, &ir, &errors);
  bool failed = diags == nullptr || result_failed(diags);
  if (diags != nullptr) {
    write_text(dir, "diagnostics.json", diags);
  }
  if (diags != nullptr && format_is("sarif")) {
    char path[8192];
    snprintf(path, sizeof path, "%s/diagnostics.sarif", dir);
    FILE *f = fopen(path, "wb");
    if (f != nullptr) {
      ozen_write_sarif(f, diags, strlen(diags));
      fclose(f);
    }
  }
  if (sched != nullptr) {
    write_text(dir, "schedule.json", sched);
  }
  if (trc == -1 && ir != nullptr) {
    write_text(dir, "ir.txt", ir);
    ozni_free_text(a, ir);
  }
  if (index != nullptr) {
    fprintf(index,
            "%s{\"module\":\"%s\",\"entry\":\"%s\",\"status\":\"%s\",\"errors\":%lld,\"warnings\":%lld,\"infos\":%lld,"
            "\"dir\":\"%s\"}",
            *total == 0 ? "" : ",", e->module, e->name, failed ? "error" : "ok",
            diags != nullptr ? count_of(diags, "errors") : 0, diags != nullptr ? count_of(diags, "warnings") : 0,
            diags != nullptr ? count_of(diags, "infos") : 0, rel);
  }
  (*total)++;
  *passed += failed ? 0 : 1;
  ozni_free_text(a, diags);
  ozni_free_text(a, sched);
}

static int build(const ozni_allocator *a, int nargs, char **args) {
  project p = {0};
  int rc = load_project(&p, nargs == 1 && stat_file(args[0]) && !stat_file("package.ozen") ? args[0] : nullptr, false);
  entry_list all = {0};
  bool *chosen = nullptr;
  if (rc == 0) {
    collect_entries(&p, &all);
    qsort(all.items, all.n, sizeof *all.items, cmp_entry);
    chosen = calloc(all.n + 1, sizeof *chosen);
    rc = chosen == nullptr ? 2 : select_entries(&p, &all, nargs, args, chosen);
  }
  if (rc == 0) {
    run_inputs in;
    rc = run_prepare(&p, nullptr, &in);
    if (rc == 0) {
      run_free(&in);
    }
  }
  if (rc != 0) {
    free(chosen);
    free_entries(&all);
    free_project(&p);
    return rc;
  }
  nftw("out", remove_entry, 16, FTW_DEPTH | FTW_PHYS);
  make_dirs("out");
  FILE *index = fopen("out/index.json", "wb");
  size_t total = 0, passed = 0;
  if (index != nullptr) {
    fputs("{\"schemaVersion\":1,\"entries\":[", index);
  }
  for (size_t i = 0; i < all.n; i++) {
    if (chosen[i]) {
      build_one(a, &p, &all.items[i], index, &total, &passed);
    }
  }
  if (index != nullptr) {
    fputs("]}", index);
    fclose(index);
  }
  printf("build: %zu entries, %zu passed\n", total, passed);
  free(chosen);
  free_entries(&all);
  free_project(&p);
  return passed == total ? 0 : 1;
}

static int pick_entry(const ozni_allocator *a, project *p, int nargs, char **args, char *out, size_t size) {
  if (nargs == 1) {
    entry_list all = {0};
    collect_entries(p, &all);
    bool *chosen = calloc(all.n + 1, sizeof *chosen);
    int rc = chosen == nullptr ? 2 : select_entries(p, &all, 1, args, chosen);
    size_t n = 0;
    for (size_t i = 0; rc == 0 && i < all.n; i++) {
      if (chosen[i] && n++ == 0) {
        snprintf(out, size, "%s", all.items[i].name);
      }
    }
    if (rc == 0 && n != 1) {
      fprintf(stderr, "cli: %s names %zu entries; choose one with --entry\n", args[0], n);
      rc = 2;
    }
    free(chosen);
    free_entries(&all);
    return rc;
  }
  if (opt.entry != nullptr) {
    snprintf(out, size, "%s", opt.entry);
    return 0;
  }
  int has_errors = 0;
  char *text = ozni_run_text(a, &limits, &settings, p->srcs, p->n, OZNI_MODE_ENTRY, nullptr, &has_errors);
  const char *sp = text != nullptr && strncmp(text, "entry ", 6) == 0 ? strchr(text + 6, ' ') : nullptr;
  if (sp == nullptr) {
    return emit_text(a, text, 1);
  }
  snprintf(out, size, "%.*s", (int)strcspn(sp + 1, "\n"), sp + 1);
  ozni_free_text(a, text);
  return 0;
}

static void append_quoted(char **buf, size_t *len, size_t *cap, const char *s) {
  appends(buf, len, cap, " '");
  for (; *s != '\0'; s++) {
    if (*s == '\'') {
      appends(buf, len, cap, "'\\''");
    } else {
      append(buf, len, cap, s, 1);
    }
  }
  appends(buf, len, cap, "'");
}

static char *sibling(const char *path, const char *rel) {
  const char *slash = strrchr(path, '/');
  size_t dir = slash == nullptr ? 0 : (size_t)(slash - path) + 1;
  char *out = malloc(dir + strlen(rel) + 1);
  if (out != nullptr) {
    memcpy(out, path, dir);
    strcpy(out + dir, rel);
  }
  return out;
}

static char *on_path(const char *argv0) {
  const char *path = getenv("PATH");
  if (strchr(argv0, '/') != nullptr || path == nullptr) {
    return nullptr;
  }
  char buf[4096];
  for (const char *p = path; *p != '\0';) {
    const char *end = strchr(p, ':');
    size_t len = end != nullptr ? (size_t)(end - p) : strlen(p);
    snprintf(buf, sizeof buf, "%.*s/%s", (int)len, len > 0 ? p : ".", argv0);
    if (access(buf, X_OK) == 0) {
      size_t n = strlen(buf) + 1;
      char *copy = malloc(n);
      if (copy != nullptr) {
        memcpy(copy, buf, n);
      }
      return copy;
    }
    p += len + (end != nullptr ? 1 : 0);
  }
  return nullptr;
}

/* The renderer is JavaScript next to the source tree, so it is found from the executable's real path
   (build/<dir>/ozen); OZEN_RENDERER overrides that for installs elsewhere. macOS has no /proc/self/exe,
   so a bare argv[0] is looked up on PATH as the shell did. */
static char *find_renderer(const char *argv0) {
  const char *env = getenv("OZEN_RENDERER");
  if (env != nullptr) {
    if (stat_file(env)) {
      return realpath(env, nullptr);
    }
    fprintf(stderr, "cli: renderer not found: %s\n", env);
    return nullptr;
  }
  static const char *const rels[] = {"../../renderers/cli.mjs", "../renderers/cli.mjs"};
  char *found = on_path(argv0);
  const char *exes[] = {"/proc/self/exe", argv0, found};
  for (size_t e = 0; e < 3; e++) {
    char *exe = exes[e] != nullptr ? realpath(exes[e], nullptr) : nullptr;
    for (size_t r = 0; exe != nullptr && r < 2; r++) {
      char *cand = sibling(exe, rels[r]);
      char *real = cand != nullptr ? realpath(cand, nullptr) : nullptr;
      free(cand);
      if (real != nullptr && stat_file(real)) {
        free(exe);
        free(found);
        return real;
      }
      free(real);
    }
    free(exe);
  }
  free(found);
  fputs("cli: renderer not found; set OZEN_RENDERER to renderers/cli.mjs\n", stderr);
  return nullptr;
}

static int render(const ozni_allocator *a, int nargs, char **args, const char *argv0) {
  if (nargs > 1) {
    return usage();
  }
  char *renderer = find_renderer(argv0);
  if (renderer == nullptr) {
    return 2;
  }
  const char *target = nargs == 1 && stat_file(args[0]) && !stat_file("package.ozen") ? args[0] : nullptr;
  project p = {0};
  char name[256] = "";
  int rc = load_project(&p, target, false);
  if (rc == 0) {
    rc = pick_entry(a, &p, target != nullptr ? 0 : nargs, args, name, sizeof name);
  }
  const char *entry = name;
  char *json = nullptr;
  if (rc == 0) {
    static const unsigned emit = OZNI_EMIT_ir | OZNI_EMIT_schedule | OZNI_EMIT_steps | OZNI_EMIT_definitions | OZNI_EMIT_types;
    rc = json_run(a, &p, entry, emit, &json);
    rc = rc != -1 ? rc : json == nullptr ? 2 : 0;
  }
  char *cmd = nullptr;
  size_t len = 0, cap = 0;
  if (rc == 0) {
    const char *node = getenv("OZEN_NODE");
    char *std = sibling(renderer, "../phrases");
    struct stat st;
    appends(&cmd, &len, &cap, "exec");
    append_quoted(&cmd, &len, &cap, node != nullptr ? node : "node");
    append_quoted(&cmd, &len, &cap, renderer);
    const char *pairs[][2] = {{"--kind", opt.kind},
                              {"--lang", opt.lang},
                              {"--dialect", opt.dialect},
                              {"--stage", opt.stage},
                              {"--output", opt.output},
                              {"--std", std},
                              {"--project", stat("phrases", &st) == 0 && S_ISDIR(st.st_mode) ? "phrases" : nullptr}};
    for (size_t k = 0; k < sizeof pairs / sizeof pairs[0]; k++) {
      if (pairs[k][1] != nullptr) {
        append_quoted(&cmd, &len, &cap, pairs[k][0]);
        append_quoted(&cmd, &len, &cap, pairs[k][1]);
      }
    }
    free(std);
    DIR *deps = opendir("deps");
    struct dirent *e;
    while (deps != nullptr && (e = readdir(deps)) != nullptr) {
      char dir[4096], pair[4352];
      int n = snprintf(dir, sizeof dir, "deps/%s/phrases", e->d_name);
      if (e->d_name[0] == '.' || n < 0 || (size_t)n >= sizeof dir || stat(dir, &st) != 0 || !S_ISDIR(st.st_mode)) {
        continue;
      }
      snprintf(pair, sizeof pair, "%s=%s", e->d_name, dir);
      append_quoted(&cmd, &len, &cap, "--dep");
      append_quoted(&cmd, &len, &cap, pair);
    }
    if (deps != nullptr) {
      closedir(deps);
    }
  }
  if (rc == 0 && cmd != nullptr) {
    fflush(stdout);
    FILE *pipe = popen(cmd, "w");
    if (pipe == nullptr) {
      fputs("cli: cannot start the renderer\n", stderr);
      rc = 2;
    } else {
      fputs(json, pipe);
      int status = pclose(pipe);
      int code = status == -1 || !WIFEXITED(status) ? 2 : WEXITSTATUS(status);
      rc = code != 0 ? code : result_failed(json) ? 1 : 0;
    }
  } else if (rc == 0) {
    rc = 2;
  }
  free(cmd);
  ozni_free_text(a, json);
  free_project(&p);
  free(renderer);
  return rc;
}

static int list_ftl(strings *l, const char *dir) {
  DIR *d = opendir(dir);
  if (d == nullptr) {
    return 0;
  }
  struct dirent *e;
  int rc = 0;
  while (rc == 0 && (e = readdir(d)) != nullptr) {
    size_t len = strlen(e->d_name);
    char path[4096];
    if (e->d_name[0] == '.' || len <= 4 || strcmp(e->d_name + len - 4, ".ftl") != 0) {
      continue;
    }
    int n = snprintf(path, sizeof path, "%s/%s", dir, e->d_name);
    rc = n < 0 || (size_t)n >= sizeof path || !push_string(l, path) ? -1 : 0;
  }
  closedir(d);
  return rc;
}

static int collect_phrases(strings *l) {
  int rc = list_ftl(l, "phrases");
  DIR *d = opendir("deps");
  if (d != nullptr) {
    struct dirent *e;
    while (rc == 0 && (e = readdir(d)) != nullptr) {
      char dir[4096];
      int n = snprintf(dir, sizeof dir, "deps/%s/phrases", e->d_name);
      if (e->d_name[0] != '.' && n > 0 && (size_t)n < sizeof dir) {
        rc = list_ftl(l, dir);
      }
    }
    closedir(d);
  }
  if (l->n > 1) {
    qsort(l->items, l->n, sizeof *l->items, cmp_path);
  }
  return rc;
}

static int bundle(const ozni_allocator *a, int nargs, char **args) {
  if (nargs > 1) {
    return usage();
  }
  struct stat st;
  char output[8200] = "";
  if (opt.output != nullptr) {
    snprintf(output, sizeof output, "%s", opt.output);
  }
  if (nargs == 1 && stat(args[0], &st) == 0 && S_ISDIR(st.st_mode)) {
    char cwd[4096];
    if (opt.output != nullptr && opt.output[0] != '/' && getcwd(cwd, sizeof cwd) != nullptr &&
        (size_t)snprintf(output, sizeof output, "%s/%s", cwd, opt.output) >= sizeof output) {
      fputs("ozen: output path too long\n", stderr);
      return 2;
    }
    if (chdir(args[0]) != 0) {
      fprintf(stderr, "ozen: cannot enter %s\n", args[0]);
      return 2;
    }
    nargs = 0;
  }
  if (!stat_file("package.ozen")) {
    fputs("cli: bundle needs a package.ozen in this folder\n", stderr);
    return 2;
  }
  project p = {0};
  const char *entry = opt.entry;
  char name[256] = "";
  int rc = load_project(&p, nullptr, false);
  if (rc == 0 && nargs == 1) {
    rc = pick_entry(a, &p, 1, args, name, sizeof name);
    entry = name;
  }
  strings files = {0};
  ozni_source *phrases = nullptr;
  if (rc == 0 && collect_phrases(&files) != 0) {
    fputs("ozen: cannot read the phrases folders\n", stderr);
    rc = 2;
  }
  if (rc == 0) {
    phrases = calloc(files.n + 1, sizeof *phrases);
    rc = phrases == nullptr ? 2 : 0;
  }
  for (size_t i = 0; rc == 0 && i < files.n; i++) {
    size_t len = 0;
    char *text = read_file(files.items[i], &len);
    if (text == nullptr) {
      fprintf(stderr, "ozen: cannot read %s\n", files.items[i]);
      rc = 2;
      break;
    }
    phrases[i] = (ozni_source){files.items[i], text, len};
    if (strstr(text, "\"\"\"") != nullptr) {
      fprintf(stderr, "cli: %s holds \"\"\", which a bundle cannot quote\n", files.items[i]);
      rc = 2;
    }
  }
  if (rc == 0) {
    ozni_settings set = settings;
    set.entry = entry;
    int has_errors = 0;
    char *text = ozni_bundle_text(a, &limits, &set, p.srcs, p.n, phrases, files.n, &has_errors);
    if (text != nullptr && !has_errors && output[0] != '\0') {
      FILE *f = fopen(output, "wb");
      rc = f == nullptr || fputs(text, f) < 0 ? 2 : 0;
      if (f != nullptr && fclose(f) != 0) {
        rc = 2;
      }
      if (rc != 0) {
        fprintf(stderr, "ozen: cannot write %s\n", output);
      }
      ozni_free_text(a, text);
    } else {
      rc = emit_text(a, text, has_errors);
    }
  }
  for (size_t i = 0; phrases != nullptr && i < files.n; i++) {
    free((void *)phrases[i].text);
  }
  free(phrases);
  free_strings(&files);
  free_project(&p);
  return rc;
}

static bool make_parents(const char *path) {
  char dir[8200];
  size_t n = strlen(path);
  if (n >= sizeof dir) {
    return false;
  }
  memcpy(dir, path, n + 1);
  for (size_t k = 1; k < n; k++) {
    if (dir[k] == '/') {
      dir[k] = '\0';
      if (mkdir(dir, 0777) != 0 && errno != EEXIST) {
        return false;
      }
      dir[k] = '/';
    }
  }
  return true;
}

typedef struct unbundled {
  char path[8200];
  const char *text;
  size_t len;
} unbundled;

static int unbundle(const ozni_allocator *a, int nargs, char **args) {
  if (nargs != 1) {
    return usage();
  }
  size_t len = 0;
  char *src = read_file(args[0], &len);
  if (src == nullptr) {
    fprintf(stderr, "ozen: cannot read %s\n", args[0]);
    return 2;
  }
  ozni_source in = {args[0], src, len};
  int has_errors = 0;
  char *text = ozni_unbundle_text(a, &limits, &in, &has_errors);
  free(src);
  if (text == nullptr) {
    return emit_text(a, text, 0);
  }
  if (has_errors) {
    fputs(text, stderr);
    ozni_free_text(a, text);
    return 1;
  }
  const char *dir = opt.output != nullptr ? opt.output : ".";
  size_t cap = 16, n = 0;
  unbundled *files = malloc(cap * sizeof *files);
  int rc = files == nullptr ? 2 : 0;
  for (const char *p = text; rc == 0 && *p != '\0';) {
    const char *nl = strchr(p, '\n');
    const char *nl2 = nl != nullptr ? strchr(nl + 1, '\n') : nullptr;
    unsigned long long size = 0;
    char num[32];
    if (nl2 == nullptr || (size_t)(nl2 - nl - 1) >= sizeof num) {
      rc = 2;
      break;
    }
    memcpy(num, nl + 1, (size_t)(nl2 - nl - 1));
    num[nl2 - nl - 1] = '\0';
    if (!parse_number(num, &size) || size > strlen(nl2 + 1)) {
      rc = 2;
      break;
    }
    if (n == cap) {
      unbundled *more = realloc(files, cap * 2 * sizeof *files);
      if (more == nullptr) {
        rc = 2;
        break;
      }
      files = more;
      cap *= 2;
    }
    int w = snprintf(files[n].path, sizeof files[n].path, "%s/%.*s", dir, (int)(nl - p), p);
    if (w < 0 || (size_t)w >= sizeof files[n].path) {
      rc = 2;
      break;
    }
    files[n].text = nl2 + 1;
    files[n].len = (size_t)size;
    n++;
    p = nl2 + 1 + size;
  }
  if (rc != 0) {
    fputs("cli: unbundle could not read the files back\n", stderr);
  }
  for (size_t k = 0; rc == 0 && k < n; k++) {
    if (stat_file(files[k].path)) {
      fprintf(stderr, "cli: unbundle would overwrite %s\n", files[k].path);
      rc = 2;
    }
  }
  for (size_t k = 0; rc == 0 && k < n; k++) {
    FILE *f = make_parents(files[k].path) ? fopen(files[k].path, "wb") : nullptr;
    bool ok = f != nullptr && fwrite(files[k].text, 1, files[k].len, f) == files[k].len;
    if (f != nullptr && fclose(f) != 0) {
      ok = false;
    }
    if (!ok) {
      fprintf(stderr, "ozen: cannot write %s\n", files[k].path);
      rc = 2;
    }
  }
  free(files);
  ozni_free_text(a, text);
  return rc;
}

static int check(const ozni_allocator *a, int nargs, char **args, ozni_mode mode) {
  if (nargs > 1) {
    return usage();
  }
  const char *target = nargs == 1 ? args[0] : nullptr;
  if (target != nullptr && strchr(target, ':') != nullptr) {
    fputs("cli: use a module path, not file:name\n", stderr);
    return 2;
  }
  project p = {0};
  const char *entry = opt.entry;
  char module[1024] = "", name[256] = "";
  int rc = load_project(&p, target, mode == OZNI_MODE_DEFINITIONS || mode == OZNI_MODE_ENTRY);
  if (rc == 0 && target != nullptr && !stat_file(target) &&
      split_target(&p, target, module, sizeof module, name, sizeof name) && name[0] != '\0') {
    entry = name;
  }
  if (rc != 0) {
    free_project(&p);
    return rc;
  }
  if (mode == OZNI_MODE_CHECK && (format_is("json") || format_is("sarif"))) {
    char *out = nullptr;
    rc = json_run(a, &p, entry, opt.emit, &out);
    if (rc == -1 && out == nullptr) {
      fputs("ozen: out of memory\n", stderr);
      rc = 2;
    } else if (rc == -1) {
      if (format_is("sarif")) {
        ozen_write_sarif(stdout, out, strlen(out));
      } else {
        fputs(out, stdout);
      }
      rc = result_failed(out) ? 1 : 0;
      ozni_free_text(a, out);
    }
    free_project(&p);
    return rc;
  }
  char *text = nullptr;
  int errors = 0;
  rc = text_run(a, &p, mode, entry, &text, &errors);
  if (rc == -1) {
    rc = emit_text(a, text, errors);
  }
  free_project(&p);
  return rc;
}

static int debug_ast(const ozni_allocator *a, int nargs, char **args) {
  if (nargs != 1) {
    return usage();
  }
  size_t len = 0;
  char *text = read_file(args[0], &len);
  if (text == nullptr) {
    fprintf(stderr, "ozen: cannot read %s\n", args[0]);
    return 2;
  }
  unsigned flags = (opt.no_spans ? 0u : (unsigned)OZNI_AST_SPANS) | (opt.rules ? (unsigned)OZNI_AST_RULES : 0u);
  ozni_source src = {args[0], text, len};
  int has_errors = 0;
  char *out = ozni_debug_ast_text(a, &limits, &src, flags, &has_errors);
  free(text);
  return emit_text(a, out, has_errors);
}

static int debug_options(void) {
  config_text base = {0};
  project p = {0};
  if (opt.options != nullptr) {
    int rc = resolve_config(&p, opt.options, true, &base);
    if (rc != 0) {
      return rc;
    }
  }
  size_t len = 0;
  char *text = cli_options_text(base.text, base.len, true, &len);
  if (text != nullptr) {
    fputs(text, stdout);
  }
  free(text);
  free(base.text);
  return 0;
}

static bool is_package_name(const char *s) {
  if (s == nullptr || !((*s >= 'a' && *s <= 'z') || (*s >= 'A' && *s <= 'Z') || *s == '_')) {
    return false;
  }
  for (const char *c = s; *c != '\0'; c++) {
    if (!((*c >= 'a' && *c <= 'z') || (*c >= 'A' && *c <= 'Z') || (*c >= '0' && *c <= '9') || *c == '_')) {
      return false;
    }
  }
  return strcmp(s, "std") != 0 && strcmp(s, "estimates") != 0;
}

static int init(int n, char **args) {
  const char *dir = nullptr, *name = nullptr;
  for (int k = 0; k < n; k++) {
    if (strcmp(args[k], "--name") == 0 && k + 1 < n) {
      name = args[++k];
    } else if (args[k][0] == '-' || dir != nullptr) {
      return usage();
    } else {
      dir = args[k];
    }
  }
  char folder[4096], base[4096];
  if (dir != nullptr) {
    snprintf(folder, sizeof folder, "%s", dir);
  } else if (getcwd(folder, sizeof folder) == nullptr) {
    fprintf(stderr, "cli: cannot read the current folder\n");
    return 1;
  }
  size_t len = strlen(folder);
  while (len > 1 && folder[len - 1] == '/') {
    folder[--len] = '\0';
  }
  const char *slash = strrchr(folder, '/');
  snprintf(base, sizeof base, "%s", slash != nullptr ? slash + 1 : folder);
  if (name == nullptr) {
    name = base;
  }
  if (!is_package_name(name)) {
    fprintf(stderr, "cli: '%s' cannot be a package name (use letters, digits and _, not std); pass --name NAME\n",
            name);
    return 2;
  }
  const char *prefix = dir != nullptr ? folder : ".";
  const char *files[] = {"package.ozen", "AGENTS.md"};
  for (size_t k = 0; k < 2; k++) {
    char path[8192];
    struct stat st;
    snprintf(path, sizeof path, "%s/%s", prefix, files[k]);
    if (stat(path, &st) == 0) {
      fprintf(stderr, "cli: %s already exists; ozen init writes nothing\n", path);
      return 1;
    }
  }
  if (dir != nullptr && !make_dirs(folder)) {
    fprintf(stderr, "cli: cannot create %s\n", folder);
    return 1;
  }
  char manifest[4352];
  snprintf(manifest, sizeof manifest, "package %s {\n  version: \"0.1.0\"\n}\n", name);
  const char *tmpl = (const char *)agents_template;
  size_t cap = strlen(tmpl) * 2 + 1, used = 0;
  char *agents = malloc(cap);
  if (agents == nullptr) {
    return 1;
  }
  for (const char *c = tmpl; *c != '\0';) {
    const char *piece = c;
    size_t take = 1;
    if (strncmp(c, "@VERSION@", 9) == 0) {
      piece = OZEN_VERSION;
      take = strlen(OZEN_VERSION);
      c += 9;
    } else {
      c++;
    }
    memcpy(agents + used, piece, take);
    used += take;
  }
  agents[used] = '\0';
  bool ok = write_text(prefix, files[0], manifest) && write_text(prefix, files[1], agents);
  free(agents);
  if (!ok) {
    fprintf(stderr, "cli: cannot write into %s\n", prefix);
    return 1;
  }
  for (size_t k = 0; k < 2; k++) {
    if (dir != nullptr) {
      printf("created %s/%s\n", folder, files[k]);
    } else {
      printf("created %s\n", files[k]);
    }
  }
  puts("If this folder already has a CLAUDE.md, add the line @AGENTS.md to it.");
  return 0;
}

int main(int argc, char **argv) {
  if (argc >= 2 && strcmp(argv[1], "init") == 0) {
    for (int i = 2; i < argc; i++) {
      if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
        put_usage(stdout);
        return 0;
      }
    }
    return init(argc - 2, argv + 2);
  }
  heap h = {0, 0};
  ozni_allocator a = {heap_alloc, heap_release, &h};
  limits = ozni_default_limits();
  int n = take_options(argc, argv, &h);
  if (n == -2) {
    return 2;
  }
  if (opt.help) {
    put_usage(stdout);
    return 0;
  }
  if (n < 2) {
    return usage();
  }
  const char *cmd = argv[1];
  if (unread_flag(cmd) != 0) {
    return 2;
  }
  if (strcmp(cmd, "--version") == 0 && n == 2) {
    puts("ozen " OZEN_VERSION);
    return 0;
  }
  if (strcmp(cmd, "check") == 0) {
    return check(&a, n - 2, argv + 2, OZNI_MODE_CHECK);
  }
  if (strcmp(cmd, "build") == 0) {
    return build(&a, n - 2, argv + 2);
  }
  if (strcmp(cmd, "render") == 0) {
    return render(&a, n - 2, argv + 2, argv[0]);
  }
  if (strcmp(cmd, "bundle") == 0) {
    return bundle(&a, n - 2, argv + 2);
  }
  if (strcmp(cmd, "unbundle") == 0) {
    return unbundle(&a, n - 2, argv + 2);
  }
  if (strcmp(cmd, "debug") != 0 || n < 3) {
    return usage();
  }
  const char *sub = argv[2];
  int nargs = n - 3;
  char **args = argv + 3;
  if (strcmp(sub, "ast") == 0) {
    return debug_ast(&a, nargs, args);
  }
  if (strcmp(sub, "options") == 0 && nargs == 0) {
    return debug_options();
  }
  static const struct {
    const char *name;
    ozni_mode mode;
  } modes[] = {{"definitions", OZNI_MODE_DEFINITIONS},
               {"steps", OZNI_MODE_STEPS},
               {"requires", OZNI_MODE_REQUIRES},
               {"ir", OZNI_MODE_IR},
               {"schedule", OZNI_MODE_SCHEDULE},
               {"record", OZNI_MODE_RECORD},
               {"entry", OZNI_MODE_ENTRY}};
  for (size_t k = 0; k < sizeof modes / sizeof modes[0]; k++) {
    if (strcmp(sub, modes[k].name) == 0 && nargs <= 1) {
      return check(&a, nargs, args, modes[k].mode);
    }
  }
  if (strcmp(sub, "modules") == 0 && nargs == 0) {
    return check(&a, 0, args, OZNI_MODE_MODULES);
  }
  if (strcmp(sub, "annotations") == 0 && nargs == 0) {
    int has_errors = 0;
    return emit_text(&a, ozni_run_text(&a, &limits, &settings, nullptr, 0, OZNI_MODE_ANNOTATIONS, nullptr, &has_errors),
                     has_errors);
  }
  if (strcmp(sub, "fields") == 0 && nargs == 0) {
    int has_errors = 0;
    return emit_text(&a, ozni_run_text(&a, &limits, &settings, nullptr, 0, OZNI_MODE_FIELDS, nullptr, &has_errors),
                     has_errors);
  }
  if (strcmp(sub, "std-check") == 0 && nargs == 0) {
    int has_errors = 0;
    return emit_text(&a, ozni_run_text(&a, &limits, &settings, nullptr, 0, OZNI_MODE_STD_CHECK, nullptr, &has_errors),
                     has_errors);
  }
  if ((strcmp(sub, "embedded-std") == 0 || strcmp(sub, "embedded-estimates") == 0) && nargs == 0) {
    int has_errors = 0;
    ozni_mode mode = strcmp(sub, "embedded-std") == 0 ? OZNI_MODE_EMBEDDED_STD : OZNI_MODE_EMBEDDED_ESTIMATES;
    return emit_text(&a, ozni_run_text(&a, &limits, &settings, nullptr, 0, mode, nullptr, &has_errors), has_errors);
  }
  return usage();
}
