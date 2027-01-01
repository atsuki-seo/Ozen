/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#define _XOPEN_SOURCE 700
#include <dirent.h>
#include <errno.h>
#include <ftw.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include "../../core/include/ozen.h"
#include "ozni.h"
#include "agents_template.h"
#include "diagtext.h"
#include "lookup.h"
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
  bool watch;
  const char *name;
  strings levels[3];
  unsigned emit;
} cli_options;

static ozni_limits limits;
static ozni_settings settings;
static cli_options opt;
static const char **level_names;
static uint8_t *level_kinds;
static const char **level_flags;
static size_t nlevels, level_cap;

typedef enum flag_kind : uint8_t {
  FLAG_VALUE,
  FLAG_LIST,
  FLAG_STRICT,
  FLAG_RECORD,
  FLAG_FIXES,
  FLAG_WATCH,
  FLAG_ALLOW,
  FLAG_WARN,
  FLAG_DENY,
  FLAG_EMIT,
  FLAG_MAX_INPUT_BYTES,
  FLAG_MAX_DEPTH,
  FLAG_MAX_NODES,
  FLAG_MAX_STEPS,
  FLAG_FAIL_ALLOC_AT,
  FLAG_HELP,
  FLAG_NAME,
  FLAG_NO_SPANS,
  FLAG_RULES,
} flag_kind;

typedef enum repeat_rule : uint8_t {
  REPEAT_ONCE,
  REPEAT_NAMED,
} repeat_rule;

typedef enum usage_place : uint8_t {
  USAGE_LISTED,
  USAGE_IN_COMMAND,
  USAGE_HIDDEN,
} usage_place;

enum : uint32_t {
#define OZEN_COMMAND(ID, NAME, BIT) ID = 1u << (BIT),
#define OZEN_COMMAND_SET(ID, COMMANDS) ID = (COMMANDS),
#include "flags.def"
};

static const struct command_row {
  const char *name;
  uint32_t bit;
} command_rows[] = {
#define OZEN_COMMAND(ID, NAME, BIT) {NAME, ID},
#include "flags.def"
};

static const struct flag_row {
  const char *line;
  const char *flag;
  const char *short_name;
  const char *value;
  flag_kind kind;
  repeat_rule repeat;
  usage_place usage;
  uint32_t commands;
  const char **slot;
} flag_rows[] = {
#define OZEN_FLAG(LONG, SHORT, VALUE, KIND, FIELD, SLOT, REPEAT, COMMANDS, HIDDEN, LINE)                              \
  {LINE, LONG, SHORT, VALUE, KIND, REPEAT, HIDDEN, COMMANDS, SLOT},
#include "flags.def"
};

enum : unsigned {
#define OZEN_FORMAT(ID, NAME, BIT) ID = 1u << (BIT),
#include "flags.def"
};

static const struct format_row {
  const char *name;
  unsigned bit;
} format_rows[] = {
#define OZEN_FORMAT(ID, NAME, BIT) {NAME, ID},
#include "flags.def"
};

static const struct form_row {
  const char *flag;
  uint32_t commands;
  unsigned formats;
  const char *message;
} form_rows[] = {
#define OZEN_FORM(LONG, COMMANDS, FORMATS, MESSAGE) {LONG, COMMANDS, FORMATS, MESSAGE},
#include "flags.def"
};

typedef enum renderer_arg : uint8_t {
#define OZEN_RENDERER_ARG(ID, TEXT) ID,
#include "flags.def"
} renderer_arg;

static const char *const renderer_args[] = {
#define OZEN_RENDERER_ARG(ID, TEXT) TEXT,
#include "flags.def"
};

static const struct flag_row *find_flag(const char *a) {
  for (size_t k = 0; k < sizeof flag_rows / sizeof flag_rows[0]; k++) {
    const struct flag_row *row = &flag_rows[k];
    if (strcmp(a, row->flag) == 0 || (row->short_name != nullptr && strcmp(a, row->short_name) == 0)) {
      return row;
    }
  }
  return nullptr;
}

static const struct command_row *find_command(const char *word, const char *next) {
  for (size_t k = 0; k < sizeof command_rows / sizeof command_rows[0]; k++) {
    const char *name = command_rows[k].name, *space = strchr(name, ' ');
    size_t head = space != nullptr ? (size_t)(space - name) : strlen(name);
    if (strlen(word) == head && strncmp(name, word, head) == 0 &&
        (space == nullptr || (next != nullptr && strcmp(space + 1, next) == 0))) {
      return &command_rows[k];
    }
  }
  return nullptr;
}

static void put_usage(FILE *f) {
  fputs("usage: ozen init [DIR] [--name NAME]\n"
        "       ozen check [OPTIONS] [ENTRY|FILE]\n"
        "       ozen build [OPTIONS] [ENTRY|FILE...]\n"
        "       ozen render [OPTIONS] [ENTRY|FILE]\n"
        "       ozen bundle [ENTRY|DIR] [-o FILE]\n"
        "       ozen unbundle FILE [-o DIR]\n"
        "       ozen fix [FILE]\n"
        "       ozen explain CODE|NAME\n"
        "       ozen doc [NAME]\n"
        "       ozen fmt FILE\n"
        "       ozen diff FILE1 FILE2\n"
        "       ozen new recipe|menu|kitchen NAME\n"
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
  bool first = true;
  for (size_t k = 0; k < sizeof flag_rows / sizeof flag_rows[0]; k++) {
    const struct flag_row *row = &flag_rows[k];
    if (row->usage != USAGE_LISTED) {
      continue;
    }
    if (row->line != nullptr) {
      fputs(first ? "" : "\n", f);
      fputs(row->line, f);
    } else {
      fputs(" ", f);
    }
    first = false;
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

static void put_commands(FILE *f, uint32_t commands) {
  size_t total = 0, n = 0;
  for (size_t k = 0; k < sizeof command_rows / sizeof command_rows[0]; k++) {
    total += (command_rows[k].bit & commands) != 0;
  }
  for (size_t k = 0; k < sizeof command_rows / sizeof command_rows[0]; k++) {
    if ((command_rows[k].bit & commands) != 0) {
      n++;
      fputs(n == 1 ? "" : n == total ? " and " : ", ", f);
      fputs(command_rows[k].name, f);
    }
  }
}

static unsigned format_bit(const char *name) {
  for (size_t k = 0; k < sizeof format_rows / sizeof format_rows[0]; k++) {
    if (strcmp(name, format_rows[k].name) == 0) {
      return format_rows[k].bit;
    }
  }
  return 0;
}

static int unread_flag(const struct flag_row *row, uint32_t cmd, const char *value, const char *format) {
  if ((row->commands & cmd) == 0) {
    fprintf(stderr, "cli: %s applies to ", row->flag);
    put_commands(stderr, row->commands);
    fputs(" only\n", stderr);
    return -2;
  }
  unsigned bit = format_bit(row->slot == &opt.format ? value : format);
  for (size_t k = 0; k < sizeof form_rows / sizeof form_rows[0]; k++) {
    const struct form_row *form = &form_rows[k];
    if (strcmp(form->flag, row->flag) == 0 && (form->commands & cmd) != 0 && bit != 0 && (form->formats & bit) == 0) {
      fprintf(stderr, "cli: %s\n", form->message);
      return -2;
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

static int refuse(const struct flag_row *row, const char *what) {
  fprintf(stderr, "cli: %s %s\n", row->flag, what);
  return -2;
}

static size_t item_length(const char *item) {
  const char *comma = strchr(item, ',');
  return comma != nullptr ? (size_t)(comma - item) : strlen(item);
}

static int list_refusal(const struct flag_row *row, const char *list) {
  for (const char *item = list;; item += item_length(item) + 1) {
    size_t len = item_length(item);
    if (len == 0) {
      return refuse(row, "names nothing");
    }
    for (const char *prev = list; prev < item; prev += item_length(prev) + 1) {
      if (item_length(prev) == len && strncmp(prev, item, len) == 0) {
        fprintf(stderr, "cli: %s names %.*s twice\n", row->flag, (int)len, item);
        return -2;
      }
    }
    if (item[len] == '\0') {
      return 0;
    }
  }
}

static const char *diagnostic_of(const char *text) {
  ozni_diag_id id;
  return ozni_diag_lookup(text, strlen(text), &id) ? ozni_diag_name(id) : text;
}

static int add_level(const struct flag_row *row, const char *name) {
  const char *diagnostic = diagnostic_of(name);
  for (size_t k = 0; k < nlevels; k++) {
    if (strcmp(diagnostic_of(level_names[k]), diagnostic) != 0) {
      continue;
    }
    if (level_flags[k] == row->flag) {
      fprintf(stderr, "cli: %s given twice to %s\n", diagnostic, row->flag);
    } else {
      fprintf(stderr, "cli: %s given to %s and %s\n", diagnostic, level_flags[k], row->flag);
    }
    return -2;
  }
  if (nlevels == level_cap) {
    size_t cap = level_cap == 0 ? 16 : level_cap * 2;
    const char **names = realloc(level_names, cap * sizeof *names);
    if (names == nullptr) {
      return -1;
    }
    level_names = names;
    uint8_t *kinds = realloc(level_kinds, cap * sizeof *kinds);
    if (kinds == nullptr) {
      return -1;
    }
    level_kinds = kinds;
    const char **flags = realloc(level_flags, cap * sizeof *flags);
    if (flags == nullptr) {
      return -1;
    }
    level_flags = flags;
    level_cap = cap;
  }
  int level = row->kind == FLAG_ALLOW ? OZNI_LEVEL_ALLOW : row->kind == FLAG_WARN ? OZNI_LEVEL_WARN : OZNI_LEVEL_DENY;
  level_names[nlevels] = name;
  level_kinds[nlevels] = (uint8_t)level;
  level_flags[nlevels++] = row->flag;
  if (!push_string(&opt.levels[level], name)) {
    return -1;
  }
  settings.level_names = level_names;
  settings.level_kinds = level_kinds;
  settings.nlevels = nlevels;
  return 0;
}

static int take_emit(const char *list) {
  static const struct {
    const char *name;
    unsigned bit;
  } kinds[] = {
#define OZNI_EMIT(name, bit, key) {#name, bit},
#include "emit.def"
#undef OZNI_EMIT
  };
  for (const char *item = list;; item += item_length(item) + 1) {
    size_t len = item_length(item);
    bool known = false;
    for (size_t k = 0; k < sizeof kinds / sizeof kinds[0]; k++) {
      if (strlen(kinds[k].name) == len && strncmp(item, kinds[k].name, len) == 0) {
        opt.emit |= kinds[k].bit;
        known = true;
      }
    }
    if (!known) {
      return -1;
    }
    if (item[len] == '\0') {
      return 0;
    }
  }
}

typedef struct scanned {
  bool help;
  const char *unknown;
  const struct command_row *command;
  const char *format;
} scanned;

static bool positional(const char *a) { return a[0] != '-' || strcmp(a, "-") == 0 || find_command(a, nullptr) != nullptr; }

static scanned scan_args(int argc, char **argv) {
  scanned s = {false, nullptr, nullptr, nullptr};
  const char *words[2] = {nullptr, nullptr};
  int nwords = 0;
  for (int i = 1; i < argc; i++) {
    const char *a = argv[i];
    if (positional(a)) {
      if (nwords < 2) {
        words[nwords++] = a;
      }
      continue;
    }
    const struct flag_row *row = find_flag(a);
    if (row == nullptr) {
      s.unknown = s.unknown != nullptr ? s.unknown : a;
      continue;
    }
    s.help = s.help || row->kind == FLAG_HELP;
    if (row->value != nullptr && i + 1 < argc && find_flag(argv[i + 1]) == nullptr) {
      s.format = row->slot == &opt.format && s.format == nullptr ? argv[i + 1] : s.format;
      i++;
    }
  }
  s.command = words[0] != nullptr ? find_command(words[0], words[1]) : nullptr;
  s.format = s.format != nullptr ? s.format : format_rows[0].name;
  return s;
}

static int help_first(const scanned *s) {
  if (!s->help) {
    return -1;
  }
  if (s->unknown != nullptr) {
    fprintf(stderr, "cli: unknown option: %s\n", s->unknown);
    return 2;
  }
  put_usage(stdout);
  return 0;
}

static int take_options(int argc, char **argv, heap *h, const scanned *s) {
  bool seen[sizeof flag_rows / sizeof flag_rows[0]] = {false};
  int out = 1;
  for (int i = 1; i < argc; i++) {
    const char *a = argv[i];
    if (positional(a)) {
      argv[out++] = argv[i];
      continue;
    }
    const struct flag_row *row = find_flag(a);
    if (row == nullptr) {
      fprintf(stderr, "cli: unknown option: %s\n", a);
      return -2;
    }
    if (row->repeat == REPEAT_ONCE && seen[row - flag_rows]) {
      return refuse(row, "given twice");
    }
    seen[row - flag_rows] = true;
    const char *v = nullptr;
    if (row->value != nullptr) {
      if (i + 1 >= argc || find_flag(argv[i + 1]) != nullptr) {
        return refuse(row, "needs a value");
      }
      v = argv[++i];
      if (*v == '\0') {
        return refuse(row, "names nothing");
      }
      if ((row->kind == FLAG_LIST || row->kind == FLAG_EMIT) && list_refusal(row, v) != 0) {
        return -2;
      }
    }
    if (s->command != nullptr && unread_flag(row, s->command->bit, v, s->format) != 0) {
      return -2;
    }
    unsigned long long n = 0;
    int rc = 0;
    switch (row->kind) {
    case FLAG_VALUE:
    case FLAG_LIST:
      *row->slot = v;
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
    case FLAG_WATCH:
      opt.watch = true;
      break;
    case FLAG_HELP:
      break;
    case FLAG_NO_SPANS:
      opt.no_spans = true;
      break;
    case FLAG_RULES:
      opt.rules = true;
      break;
    case FLAG_NAME:
      opt.name = v;
      break;
    case FLAG_ALLOW:
    case FLAG_WARN:
    case FLAG_DENY:
      rc = add_level(row, v);
      break;
    case FLAG_EMIT:
      rc = take_emit(v);
      break;
    case FLAG_MAX_INPUT_BYTES:
    case FLAG_MAX_DEPTH:
    case FLAG_MAX_NODES:
    case FLAG_MAX_STEPS:
    case FLAG_FAIL_ALLOC_AT:
      if (!parse_number(v, &n)) {
        return -1;
      }
      if (row->kind == FLAG_MAX_INPUT_BYTES) {
        limits.input_bytes = (size_t)n;
      } else if (row->kind == FLAG_MAX_DEPTH) {
        limits.depth = (uint32_t)(n > UINT32_MAX ? UINT32_MAX : n);
      } else if (row->kind == FLAG_MAX_NODES) {
        limits.nodes = (uint32_t)(n > UINT32_MAX ? UINT32_MAX : n);
      } else if (row->kind == FLAG_MAX_STEPS) {
        limits.steps = n;
      } else {
        h->fail_at = (unsigned long)n;
      }
      break;
    }
    if (rc != 0) {
      return rc;
    }
  }
  if (opt.format != nullptr && format_bit(opt.format) == 0) {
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
  if (file != nullptr && stat_file(file) && !stat_file("package.ozen")) {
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

static int load_files(project *p, int nargs, char **args) {
  bool any = false;
  for (int i = 0; i < nargs; i++) {
    any = any || stat_file(args[i]);
  }
  if (!any) {
    fputs("ozen: no FILE given and no package.ozen in this folder\n", stderr);
    return 2;
  }
  for (int i = 0; i < nargs; i++) {
    if (!stat_file(args[i])) {
      fprintf(stderr, "ozen: cannot read %s\n", args[i]);
      return 2;
    }
    if (!push_string(&p->paths, args[i])) {
      return 2;
    }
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

static bool target_ok(const char *arg) {
  if (arg != nullptr && strchr(arg, ':') != nullptr) {
    fputs("cli: use a module path, not file:name\n", stderr);
    return false;
  }
  return true;
}

static const char *core_target(const char *target) {
  const char *t = target != nullptr && strncmp(target, "./", 2) == 0 ? target + 2 : target;
  bool alone = t != nullptr && stat_file(t) && !stat_file("package.ozen");
  return alone || (t != nullptr && strcmp(t, "package.ozen") == 0) ? nullptr : target;
}

static char *package_path(const char *arg) {
  struct stat st;
  if (stat(arg, &st) != 0 || !S_ISREG(st.st_mode)) {
    return nullptr;
  }
  const char *slash = strrchr(arg, '/');
  char dir[4096];
  snprintf(dir, sizeof dir, "%.*s", slash == nullptr ? 1 : slash == arg ? 1 : (int)(slash - arg),
           slash == nullptr ? "." : arg);
  char *real = realpath(dir, nullptr), *root = realpath(".", nullptr), *rel = nullptr;
  size_t n = root != nullptr ? strlen(root) : 0;
  if (real != nullptr && root != nullptr && strncmp(real, root, n) == 0 && (real[n] == '\0' || real[n] == '/')) {
    const char *sub = real[n] == '/' ? real + n + 1 : "";
    const char *base = slash == nullptr ? arg : slash + 1;
    size_t len = strlen(sub) + strlen(base) + 2;
    rel = malloc(len);
    if (rel != nullptr) {
      snprintf(rel, len, "%s%s%s", sub, sub[0] != '\0' ? "/" : "", base);
    }
  }
  free(real);
  free(root);
  return rel;
}

static void package_targets(int nargs, char **args) {
  for (int k = 0; stat_file("package.ozen") && k < nargs; k++) {
    char *rel = package_path(args[k]);
    const char *typed = strncmp(args[k], "./", 2) == 0 ? args[k] + 2 : args[k];
    if (rel != nullptr && strcmp(rel, typed) != 0) {
      args[k] = rel;
    } else {
      free(rel);
    }
  }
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


static const char *cli_argv0;

static int emit_text(const ozni_allocator *a, char *text, int has_errors) {
  if (text == nullptr) {
    fputs("ozen: out of memory\n", stderr);
    return 2;
  }
  const char *lang = opt.lang != nullptr ? opt.lang : "en";
  char *rewritten = nullptr;
  if (strcmp(lang, "ja") == 0 || strcmp(lang, "en") == 0) {
    rewritten = ozen_rewrite_check_text(text, lang, cli_argv0);
  }
  fputs(rewritten != nullptr ? rewritten : text, stdout);
  free(rewritten);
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

static int run_prepare(project *p, const char *entry, const char *target, run_inputs *in) {
  *in = (run_inputs){.set = settings};
  in->set.entry = entry;
  in->set.target = target;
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

static int text_run(const ozni_allocator *a, project *p, ozni_mode mode, const char *entry, const char *target,
                    char **text_out, int *errors_out) {
  run_inputs in;
  int rc = run_prepare(p, entry, target, &in);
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

static int json_run(const ozni_allocator *a, project *p, const char *entry, const char *target, bool pick,
                    unsigned emit, char **json_out) {
  run_inputs in;
  int rc = run_prepare(p, entry, target, &in);
  if (rc != 0) {
    return rc;
  }
  in.set.pick = pick;
  int has_errors = 0;
  *json_out = ozni_run_json(a, &limits, &in.set, p->srcs, p->n + in.extra, emit, &has_errors);
  run_free(&in);
  return -1;
}


typedef struct entry_ref {
  char *module;
  char *name;
  size_t count;
} entry_ref;

typedef struct entry_list {
  entry_ref *items;
  size_t n;
} entry_list;

static void free_entries(entry_list *l) {
  for (size_t i = 0; i < l->n; i++) {
    free(l->items[i].module);
    free(l->items[i].name);
  }
  free(l->items);
  *l = (entry_list){0};
}

static int cmp_entry(const void *a, const void *b) {
  const entry_ref *x = a, *y = b;
  int r = strcmp(x->module, y->module);
  return r != 0 ? r : strcmp(x->name, y->name);
}

static char *dup_span(const char *s, size_t n) {
  char *d = malloc(n + 1);
  if (d != nullptr) {
    memcpy(d, s, n);
    d[n] = '\0';
  }
  return d;
}

static int list_entries(const ozni_allocator *a, project *p, const char *entry, const char *target, bool pick,
                        entry_list *out) {
  ozni_settings set = settings;
  set.entry = entry;
  set.target = target;
  set.pick = pick;
  int has_errors = 0;
  char *text = ozni_run_text(a, &limits, &set, p->srcs, p->n, OZNI_MODE_ENTRIES, nullptr, &has_errors);
  if (text == nullptr || has_errors) {
    return emit_text(a, text, 1);
  }
  for (const char *line = text; *line != '\0';) {
    const char *end = strchr(line, '\n');
    const char *m = strchr(line, ' ');
    const char *n = m != nullptr ? strchr(m + 1, ' ') : nullptr;
    if (end == nullptr || n == nullptr || n > end) {
      break;
    }
    entry_ref *items = realloc(out->items, (out->n + 1) * sizeof *items);
    if (items == nullptr) {
      break;
    }
    out->items = items;
    out->items[out->n++] = (entry_ref){dup_span(m + 1, (size_t)(n - m - 1)), dup_span(n + 1, (size_t)(end - n - 1)), 0};
    line = end + 1;
  }
  ozni_free_text(a, text);
  qsort(out->items, out->n, sizeof *out->items, cmp_entry);
  for (size_t i = 0; i < out->n; i++) {
    for (size_t k = 0; k < out->n; k++) {
      out->items[i].count += strcmp(out->items[i].module, out->items[k].module) == 0 ? 1 : 0;
    }
  }
  return 0;
}

static bool same_entry(const entry_ref *x, const entry_ref *y) {
  return strcmp(x->module, y->module) == 0 && strcmp(x->name, y->name) == 0;
}

static bool names_module(const entry_list *all, const char *arg) {
  size_t len = strlen(arg);
  for (size_t i = 0; i < all->n; i++) {
    const entry_ref *e = &all->items[i];
    size_t m = strlen(e->module);
    if (strcmp(e->module, arg) == 0 ||
        (len > m && strncmp(arg, e->module, m) == 0 && arg[m] == '.' && strcmp(arg + m + 1, e->name) == 0)) {
      return true;
    }
  }
  return false;
}

static bool entry_named(const entry_ref *e) { return opt.entry == nullptr || strcmp(e->name, opt.entry) == 0; }

static bool under_folder(const entry_ref *e, const char *folder) {
  size_t len = strlen(folder);
  return strncmp(e->module, folder, len) == 0 && e->module[len] == '.';
}

static int select_entries(const ozni_allocator *a, project *p, const entry_list *all, bool package, int nargs,
                          char **args, bool *chosen) {
  if (!package || nargs == 0) {
    entry_list one = {0};
    int rc = opt.entry != nullptr ? list_entries(a, p, opt.entry, nullptr, false, &one) : 0;
    for (size_t i = 0; rc == 0 && i < all->n; i++) {
      chosen[i] = opt.entry == nullptr || (one.n == 1 && same_entry(&all->items[i], &one.items[0]));
    }
    free_entries(&one);
    return rc;
  }
  for (int k = 0; k < nargs; k++) {
    const char *arg = args[k];
    if (core_target(arg) == nullptr) {
      for (size_t i = 0; i < all->n; i++) {
        chosen[i] = chosen[i] || entry_named(&all->items[i]);
      }
      continue;
    }
    size_t under = 0;
    for (size_t i = 0; !stat_file(arg) && !names_module(all, arg) && i < all->n; i++) {
      under += under_folder(&all->items[i], arg) && entry_named(&all->items[i]) ? 1 : 0;
    }
    if (under > 0) {
      for (size_t i = 0; i < all->n; i++) {
        chosen[i] = chosen[i] || (under_folder(&all->items[i], arg) && entry_named(&all->items[i]));
      }
      continue;
    }
    entry_list one = {0};
    int rc = list_entries(a, p, opt.entry, arg, false, &one);
    for (size_t i = 0; rc == 0 && one.n == 1 && i < all->n; i++) {
      chosen[i] = chosen[i] || same_entry(&all->items[i], &one.items[0]);
    }
    free_entries(&one);
    if (rc != 0) {
      return rc;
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

static void put_json_string(FILE *f, const char *key, const char *s) {
  fprintf(f, "\"%s\":\"", key);
  for (; *s != '\0'; s++) {
    unsigned char c = (unsigned char)*s;
    if (c == '"' || c == '\\') {
      fprintf(f, "\\%c", c);
    } else if (c < 0x20) {
      fprintf(f, "\\u%04x", c);
    } else {
      fputc(c, f);
    }
  }
  fputc('"', f);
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
  json_run(a, p, e->name, e->module, false, 0, &diags);
  json_run(a, p, e->name, e->module, false, OZNI_EMIT_schedule, &sched);
  char *ir = nullptr;
  int errors = 0;
  int trc = text_run(a, p, OZNI_MODE_IR, e->name, e->module, &ir, &errors);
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
    fputs(*total == 0 ? "{" : ",{", index);
    put_json_string(index, "module", e->module);
    fputc(',', index);
    put_json_string(index, "entry", e->name);
    fprintf(index, ",\"status\":\"%s\",\"errors\":%lld,\"warnings\":%lld,\"infos\":%lld,", failed ? "error" : "ok",
            diags != nullptr ? count_of(diags, "errors") : 0, diags != nullptr ? count_of(diags, "warnings") : 0,
            diags != nullptr ? count_of(diags, "infos") : 0);
    put_json_string(index, "dir", rel);
    fputc('}', index);
  }
  (*total)++;
  *passed += failed ? 0 : 1;
  ozni_free_text(a, diags);
  ozni_free_text(a, sched);
}

static int build(const ozni_allocator *a, int nargs, char **args) {
  for (int k = 0; k < nargs; k++) {
    if (!target_ok(args[k])) {
      return 2;
    }
  }
  project p = {0};
  bool package = stat_file("package.ozen");
  int rc = !package && nargs > 0 ? load_files(&p, nargs, args) : load_project(&p, nullptr, false);
  entry_list all = {0};
  bool *chosen = nullptr;
  if (rc == 0) {
    rc = list_entries(a, &p, nullptr, nullptr, false, &all);
  }
  if (rc == 0) {
    chosen = calloc(all.n + 1, sizeof *chosen);
    rc = chosen == nullptr ? 2 : select_entries(a, &p, &all, package, nargs, args, chosen);
  }
  if (rc == 0) {
    run_inputs in;
    rc = run_prepare(&p, nullptr, nullptr, &in);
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

/* macOS has no /proc/self/exe; a bare argv[0] is resolved on PATH. */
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
  const char *target = nargs == 1 ? args[0] : nullptr;
  if (!target_ok(target)) {
    free(renderer);
    return 2;
  }
  project p = {0};
  int rc = load_project(&p, target, false);
  entry_list one = {0};
  if (rc == 0) {
    rc = list_entries(a, &p, opt.entry, core_target(target), true, &one);
  }
  char *json = nullptr;
  if (rc == 0 && one.n != 1) {
    rc = 2;
  }
  if (rc == 0) {
    static const unsigned emit = OZNI_EMIT_ir | OZNI_EMIT_schedule | OZNI_EMIT_steps | OZNI_EMIT_definitions | OZNI_EMIT_types;
    rc = json_run(a, &p, one.items[0].name, one.items[0].module, false, emit, &json);
    rc = rc != -1 ? rc : json == nullptr ? 2 : 0;
  }
  if (rc == 0 && result_failed(json)) {
    char *text = nullptr;
    int errors = 0;
    rc = text_run(a, &p, OZNI_MODE_CHECK, one.items[0].name, one.items[0].module, &text, &errors);
    rc = rc != -1 ? rc : emit_text(a, text, 1);
  }
  free_entries(&one);
  char *cmd = nullptr;
  size_t len = 0, cap = 0;
  if (rc == 0) {
    const char *node = getenv("OZEN_NODE");
    char *std = sibling(renderer, "../phrases");
    struct stat st;
    appends(&cmd, &len, &cap, "exec");
    append_quoted(&cmd, &len, &cap, node != nullptr ? node : "node");
    append_quoted(&cmd, &len, &cap, renderer);
    const struct {
      renderer_arg arg;
      const char *value;
    } pairs[] = {{RENDERER_KIND, opt.kind},
                 {RENDERER_LANG, opt.lang},
                 {RENDERER_DIALECT, opt.dialect},
                 {RENDERER_STAGE, opt.stage},
                 {RENDERER_OUTPUT, opt.output},
                 {RENDERER_STD, std},
                 {RENDERER_PROJECT, stat("phrases", &st) == 0 && S_ISDIR(st.st_mode) ? "phrases" : nullptr}};
    for (size_t k = 0; k < sizeof pairs / sizeof pairs[0]; k++) {
      if (pairs[k].value != nullptr) {
        append_quoted(&cmd, &len, &cap, renderer_args[pairs[k].arg]);
        append_quoted(&cmd, &len, &cap, pairs[k].value);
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
      append_quoted(&cmd, &len, &cap, renderer_args[RENDERER_DEP]);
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
      rc = status == -1 || !WIFEXITED(status) ? 2 : WEXITSTATUS(status);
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
  if (!target_ok(nargs == 1 ? args[0] : nullptr)) {
    return 2;
  }
  project p = {0};
  int rc = load_project(&p, nullptr, false);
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
    set.entry = opt.entry;
    set.target = nargs == 1 ? args[0] : nullptr;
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

static int fix_cmd(const ozni_allocator *a, int nargs, char **args) {
  if (nargs > 1) {
    return usage();
  }
  const char *target = nargs == 1 ? args[0] : nullptr;
  if (!target_ok(target)) {
    return 2;
  }
  project p = {0};
  int rc = load_project(&p, target, false);
  if (rc != 0) {
    free_project(&p);
    return rc;
  }
  char *out = nullptr;
  rc = json_run(a, &p, opt.entry, core_target(target), false, 0, &out);
  free_project(&p);
  if (out == nullptr) {
    fputs("ozen: out of memory\n", stderr);
    return 2;
  }
  rc = ozen_apply_fixes(out, strlen(out));
  ozni_free_text(a, out);
  return rc;
}

static uint64_t project_stamp(const char *target) {
  project p = {0};
  uint64_t stamp = 14695981039346656037ull;
  if (load_project(&p, target, false) != 0) {
    free_project(&p);
    return 0;
  }
  for (size_t i = 0; i < p.n; i++) {
    struct stat st;
    if (stat(p.srcs[i].path, &st) != 0) {
      continue;
    }
#if defined(__APPLE__)
#if !defined(_POSIX_C_SOURCE) || defined(_DARWIN_C_SOURCE)
    stamp ^= (uint64_t)st.st_mtimespec.tv_sec;
    stamp *= 1099511628211ull;
    stamp ^= (uint64_t)st.st_mtimespec.tv_nsec;
#else
    stamp ^= (uint64_t)st.st_mtime;
    stamp *= 1099511628211ull;
    stamp ^= (uint64_t)st.st_mtimensec;
#endif
#else
    stamp ^= (uint64_t)st.st_mtim.tv_sec;
    stamp *= 1099511628211ull;
    stamp ^= (uint64_t)st.st_mtim.tv_nsec;
#endif
    stamp *= 1099511628211ull;
    stamp ^= (uint64_t)st.st_size;
    stamp *= 1099511628211ull;
  }
  free_project(&p);
  return stamp;
}

static int check(const ozni_allocator *a, int nargs, char **args, ozni_mode mode) {
  if (nargs > 1) {
    return usage();
  }
  const char *target = nargs == 1 ? args[0] : nullptr;
  if (!target_ok(target)) {
    return 2;
  }
  project p = {0};
  int rc = load_project(&p, target, target == nullptr && mode == OZNI_MODE_DEFINITIONS);
  if (rc != 0) {
    free_project(&p);
    return rc;
  }
  if (mode == OZNI_MODE_CHECK && (format_is("json") || format_is("sarif"))) {
    char *out = nullptr;
    rc = json_run(a, &p, opt.entry, core_target(target), false, opt.emit, &out);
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
  rc = text_run(a, &p, mode, opt.entry, core_target(target), &text, &errors);
  if (rc == -1) {
    if (opt.lang != nullptr && strcmp(opt.lang, "ja") != 0 && strcmp(opt.lang, "en") != 0) {
      fprintf(stderr, "cli: --lang takes ja or en\n");
      ozni_free_text(a, text);
      free_project(&p);
      return 2;
    }
    rc = emit_text(a, text, errors);
  }
  free_project(&p);
  return rc;
}

static int check_watch(const ozni_allocator *a, int nargs, char **args) {
  const char *target = nargs == 1 ? args[0] : nullptr;
  uint64_t last;
  struct timespec pause = {.tv_sec = 0, .tv_nsec = 300000000};
  int rc = check(a, nargs, args, OZNI_MODE_CHECK);
  if (rc == 2) {
    return 2;
  }
  fflush(stdout);
  fflush(stderr);
  last = project_stamp(target);
  for (;;) {
    uint64_t now;
    nanosleep(&pause, nullptr);
    now = project_stamp(target);
    if (now == last) {
      continue;
    }
    last = now;
    rc = check(a, nargs, args, OZNI_MODE_CHECK);
    fflush(stdout);
    fflush(stderr);
  }
}

static int load_one_file(project *p, const char *file) {
  size_t len = 0;
  char *text;
  if (!stat_file(file)) {
    fprintf(stderr, "ozen: cannot read %s\n", file);
    return 2;
  }
  if (!push_string(&p->paths, file)) {
    return 2;
  }
  p->srcs = calloc(4, sizeof *p->srcs);
  if (p->srcs == nullptr) {
    return 2;
  }
  text = read_file(file, &len);
  if (text == nullptr) {
    fprintf(stderr, "ozen: cannot read %s\n", file);
    return 2;
  }
  p->srcs[p->n++] = (ozni_source){p->paths.items[0], text, len};
  return 0;
}

static char *steps_of(const ozni_allocator *a, const char *file, int *errors) {
  project p = {0};
  char *text = nullptr;
  int rc = load_one_file(&p, file);
  if (rc != 0) {
    free_project(&p);
    return nullptr;
  }
  rc = text_run(a, &p, OZNI_MODE_STEPS, nullptr, nullptr, &text, errors);
  free_project(&p);
  return rc == -1 ? text : nullptr;
}

static bool body_line(const char *line, size_t n) {
  return n >= 2 && line[0] == ' ' && line[1] == ' ';
}

static void print_diff_lines(const char *left, const char *right) {
  const char *a = left, *b = right;
  unsigned step = 0;
  bool any = false;
  while ((a != nullptr && *a != '\0') || (b != nullptr && *b != '\0')) {
    const char *ae = a != nullptr ? strchr(a, '\n') : nullptr;
    const char *be = b != nullptr ? strchr(b, '\n') : nullptr;
    size_t an = a == nullptr || *a == '\0' ? 0 : ae != nullptr ? (size_t)(ae - a) : strlen(a);
    size_t bn = b == nullptr || *b == '\0' ? 0 : be != nullptr ? (size_t)(be - b) : strlen(b);
    bool a_body = a != nullptr && body_line(a, an);
    bool b_body = b != nullptr && body_line(b, bn);
    if (!a_body && a != nullptr && *a != '\0') {
      a = ae != nullptr ? ae + 1 : a + an;
      continue;
    }
    if (!b_body && b != nullptr && *b != '\0') {
      b = be != nullptr ? be + 1 : b + bn;
      continue;
    }
    if (!a_body && !b_body) {
      break;
    }
    step++;
    if (an != bn || (a_body && b_body && memcmp(a, b, an) != 0) || a_body != b_body) {
      printf("step %u: %.*s → %.*s\n", step, (int)(a_body ? an : 0), a_body ? a : "", (int)(b_body ? bn : 0),
             b_body ? b : "");
      any = true;
    }
    if (a_body) {
      a = ae != nullptr ? ae + 1 : a + an;
    }
    if (b_body) {
      b = be != nullptr ? be + 1 : b + bn;
    }
  }
  if (!any) {
    puts("no difference");
  }
}

static int diff_cmd(const ozni_allocator *a, int nargs, char **args) {
  int err_a = 0, err_b = 0;
  char *left, *right;
  if (nargs != 2) {
    return usage();
  }
  left = steps_of(a, args[0], &err_a);
  right = steps_of(a, args[1], &err_b);
  if (left == nullptr || right == nullptr) {
    if (left != nullptr) {
      ozni_free_text(a, left);
    }
    if (right != nullptr) {
      ozni_free_text(a, right);
    }
    return 2;
  }
  if (err_a || err_b) {
    fputs(left, stdout);
    fputs(right, stdout);
    ozni_free_text(a, left);
    ozni_free_text(a, right);
    return 1;
  }
  print_diff_lines(left, right);
  ozni_free_text(a, left);
  ozni_free_text(a, right);
  return 0;
}

static bool recipe_name(const char *s) {
  if (s == nullptr || !((*s >= 'a' && *s <= 'z') || (*s >= 'A' && *s <= 'Z'))) {
    return false;
  }
  for (const char *c = s; *c != '\0'; c++) {
    if (!((*c >= 'a' && *c <= 'z') || (*c >= 'A' && *c <= 'Z') || (*c >= '0' && *c <= '9') || *c == '_')) {
      return false;
    }
  }
  return true;
}

static int new_cmd(int nargs, char **args) {
  char path[4096], body[1024];
  FILE *f;
  if (nargs != 2) {
    return usage();
  }
  if (strcmp(args[0], "recipe") != 0 && strcmp(args[0], "menu") != 0 && strcmp(args[0], "kitchen") != 0) {
    return usage();
  }
  if (!recipe_name(args[1])) {
    fprintf(stderr, "cli: '%s' cannot be a name\n", args[1]);
    return 2;
  }
  snprintf(path, sizeof path, "%s.ozen", args[1]);
  if (stat_file(path)) {
    fprintf(stderr, "cli: %s already exists\n", path);
    return 2;
  }
  if (strcmp(args[0], "recipe") == 0) {
    snprintf(body, sizeof body,
             "recipe %s {\n  ingredients {\n    water: 400 ml\n  }\n  let cooked = water |> simmer(10 min)\n}\n",
             args[1]);
  } else if (strcmp(args[0], "menu") == 0) {
    snprintf(body, sizeof body, "menu %s(people: 2) {\n}\n", args[1]);
  } else {
    snprintf(body, sizeof body, "kitchen %s {\n  places {\n  }\n}\n", args[1]);
  }
  f = fopen(path, "wb");
  if (f == nullptr || fputs(body, f) < 0 || fclose(f) != 0) {
    if (f != nullptr) {
      fclose(f);
    }
    fprintf(stderr, "ozen: cannot write %s\n", path);
    return 1;
  }
  printf("created %s\n", path);
  return 0;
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
  const char *dir = nullptr, *name = opt.name;
  for (int k = 0; k < n; k++) {
    if (args[k][0] == '-' || dir != nullptr) {
      return usage();
    }
    dir = args[k];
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
  cli_argv0 = argc > 0 ? argv[0] : nullptr;
  scanned s = scan_args(argc, argv);
  int help = help_first(&s);
  if (help >= 0) {
    return help;
  }
  for (int i = 1; argc > 2 && i < argc; i++) {
    const struct command_row *alone = find_command(argv[i], nullptr);
    if (alone != nullptr && alone->bit == CMD_VERSION) {
      fprintf(stderr, "cli: %s takes no other argument\n", alone->name);
      return 2;
    }
  }
  heap h = {0, 0};
  ozni_allocator a = {heap_alloc, heap_release, &h};
  limits = ozni_default_limits();
  int n = take_options(argc, argv, &h, &s);
  if (n == -2) {
    return 2;
  }
  if (n < 2) {
    return usage();
  }
  const struct command_row *command = find_command(argv[1], n >= 3 ? argv[2] : nullptr);
  if (command == nullptr) {
    return usage();
  }
  if (command->bit == CMD_INIT) {
    return init(n - 2, argv + 2);
  }
  int skip = strchr(command->name, ' ') != nullptr ? 3 : 2;
  int nargs = n - skip;
  char **args = argv + skip;
  if ((command->bit & (CMD_CHECK | CMD_BUILD | CMD_RENDER | CMD_BUNDLE | CMD_CHECKING_DEBUG | CMD_PROJECT_DEBUG)) != 0) {
    package_targets(nargs, args);
  }
  ozni_mode mode = OZNI_MODE_CHECK;
  switch (command->bit) {
  case CMD_CHECK:
    return opt.watch ? check_watch(&a, nargs, args) : check(&a, nargs, args, OZNI_MODE_CHECK);
  case CMD_BUILD:
    return build(&a, nargs, args);
  case CMD_RENDER:
    return render(&a, nargs, args, argv[0]);
  case CMD_BUNDLE:
    return bundle(&a, nargs, args);
  case CMD_UNBUNDLE:
    return unbundle(&a, nargs, args);
  case CMD_FIX:
    return fix_cmd(&a, nargs, args);
  case CMD_EXPLAIN:
    return nargs == 1 ? ozen_explain(&a, args[0], opt.lang) : usage();
  case CMD_DOC:
    return ozen_doc(&a, nargs, args, opt.format);
  case CMD_FMT: {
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
    char *out = ozni_format_text(&a, &limits, &in, &has_errors);
    free(src);
    if (out == nullptr || has_errors) {
      free(out);
      fprintf(stderr, "ozen: cannot format %s\n", args[0]);
      return 1;
    }
    FILE *f = fopen(args[0], "wb");
    int rc = f == nullptr || fputs(out, f) < 0 ? 1 : 0;
    if (f != nullptr) {
      fclose(f);
    }
    ozni_free_text(&a, out);
    return rc;
  }
  case CMD_DIFF:
    return diff_cmd(&a, nargs, args);
  case CMD_NEW:
    return new_cmd(nargs, args);
  case CMD_VERSION:
    puts("ozen " OZEN_VERSION);
    return 0;
  case CMD_DEBUG_AST:
    return debug_ast(&a, nargs, args);
  case CMD_DEBUG_OPTIONS:
    return nargs == 0 ? debug_options() : usage();
  case CMD_DEBUG_MODULES:
    return nargs == 0 ? check(&a, 0, args, OZNI_MODE_MODULES) : usage();
  case CMD_DEBUG_DEFINITIONS:
    mode = OZNI_MODE_DEFINITIONS;
    break;
  case CMD_DEBUG_STEPS:
    mode = OZNI_MODE_STEPS;
    break;
  case CMD_DEBUG_REQUIRES:
    mode = OZNI_MODE_REQUIRES;
    break;
  case CMD_DEBUG_IR:
    mode = OZNI_MODE_IR;
    break;
  case CMD_DEBUG_SCHEDULE:
    mode = OZNI_MODE_SCHEDULE;
    break;
  case CMD_DEBUG_RECORD:
    mode = OZNI_MODE_RECORD;
    break;
  case CMD_DEBUG_ENTRY:
    mode = OZNI_MODE_ENTRY;
    break;
  case CMD_DEBUG_ANNOTATIONS:
    mode = OZNI_MODE_ANNOTATIONS;
    break;
  case CMD_DEBUG_FIELDS:
    mode = OZNI_MODE_FIELDS;
    break;
  case CMD_DEBUG_STD_CHECK:
    mode = OZNI_MODE_STD_CHECK;
    break;
  case CMD_DEBUG_EMBEDDED_STD:
    mode = OZNI_MODE_EMBEDDED_STD;
    break;
  case CMD_DEBUG_EMBEDDED_ESTIMATES:
    mode = OZNI_MODE_EMBEDDED_ESTIMATES;
    break;
  default:
    return usage();
  }
  if ((command->bit & (CMD_CHECKING_DEBUG | CMD_DEBUG_DEFINITIONS | CMD_DEBUG_ENTRY)) != 0) {
    return nargs <= 1 ? check(&a, nargs, args, mode) : usage();
  }
  if (nargs != 0) {
    return usage();
  }
  int has_errors = 0;
  char *text = ozni_run_text(&a, &limits, &settings, nullptr, 0, mode, nullptr, &has_errors);
  return emit_text(&a, text, has_errors);
}
