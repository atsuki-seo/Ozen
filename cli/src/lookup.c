/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#define _XOPEN_SOURCE 700
#include "lookup.h"

#include "diagtext.h"

#include <ctype.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static char *read_all(const char *path) {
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
  fclose(f);
  if (buf != nullptr) {
    buf[n] = '\0';
  }
  return buf;
}

static char *definitions_json(const ozni_allocator *a) {
  ozni_limits lim = ozni_default_limits();
  int errors = 0;
  return ozni_run_text(a, &lim, nullptr, nullptr, 0, OZNI_MODE_DEFINITIONS, nullptr, &errors);
}

static const char *find_object(const char *json, const char *key, const char *want) {
  char needle[128];
  snprintf(needle, sizeof needle, "\"%s\":\"%s\"", key, want);
  const char *hit = strstr(json, needle);
  if (hit == nullptr) {
    return nullptr;
  }
  const char *p = hit;
  while (p > json && *p != '{') {
    p--;
  }
  return *p == '{' ? p : nullptr;
}

static void print_object(const char *obj) {
  int depth = 0;
  for (const char *p = obj; *p != '\0'; p++) {
    putchar(*p);
    if (*p == '{') {
      depth++;
    } else if (*p == '}') {
      depth--;
      if (depth == 0) {
        putchar('\n');
        return;
      }
    }
  }
}

static char *field_of(const char *obj, const char *key) {
  char needle[64];
  snprintf(needle, sizeof needle, "\"%s\":\"", key);
  const char *hit = strstr(obj, needle);
  if (hit == nullptr) {
    return nullptr;
  }
  hit += strlen(needle);
  const char *end = hit;
  while (*end != '\0' && *end != '"') {
    end++;
  }
  char *out = malloc((size_t)(end - hit) + 1);
  if (out != nullptr) {
    memcpy(out, hit, (size_t)(end - hit));
    out[end - hit] = '\0';
  }
  return out;
}

static void kebab(const char *name, char *out, size_t cap) {
  size_t n = 0;
  for (size_t i = 0; name[i] != '\0' && n + 2 < cap; i++) {
    unsigned char ch = (unsigned char)name[i];
    if (isupper(ch) && i > 0 && (islower((unsigned char)name[i - 1]) || isdigit((unsigned char)name[i - 1]) ||
                                (name[i + 1] != '\0' && islower((unsigned char)name[i + 1])))) {
      out[n++] = '-';
    }
    out[n++] = (char)tolower(ch);
  }
  out[n] = '\0';
}

static char *phrase_line(const char *name, const char *lang) {
  char key[80], path[4096];
  kebab(name, key + 5, sizeof key - 5);
  memcpy(key, "diag-", 5);
  const char *use = lang != nullptr ? lang : "en";
  snprintf(path, sizeof path, "phrases/%s.ftl", use);
  if (access(path, R_OK) != 0) {
    char exe[4096];
    ssize_t n = readlink("/proc/self/exe", exe, sizeof exe - 1);
    if (n > 0) {
      exe[n] = '\0';
      const char *slash = strrchr(exe, '/');
      if (slash != nullptr) {
        snprintf(path, sizeof path, "%.*s/../../phrases/%s.ftl", (int)(slash - exe), exe, use);
      }
    }
  }
  char *text = read_all(path);
  if (text == nullptr) {
    return nullptr;
  }
  char *line = text;
  char *found = nullptr;
  while (*line != '\0') {
    char *nl = strchr(line, '\n');
    if (nl != nullptr) {
      *nl = '\0';
    }
    if (strncmp(line, key, strlen(key)) == 0 && line[strlen(key)] == ' ') {
      const char *eq = strchr(line, '=');
      if (eq != nullptr) {
        eq++;
        while (*eq == ' ') {
          eq++;
        }
        found = malloc(strlen(eq) + 1);
        if (found != nullptr) {
          strcpy(found, eq);
        }
      }
      break;
    }
    if (nl == nullptr) {
      break;
    }
    line = nl + 1;
  }
  free(text);
  return found;
}

static bool golden_root(char *out, size_t cap) {
  if (access("tests/golden", R_OK) == 0) {
    snprintf(out, cap, "tests/golden");
    return true;
  }
  char exe[4096];
  ssize_t n = readlink("/proc/self/exe", exe, sizeof exe - 1);
  if (n > 0) {
    exe[n] = '\0';
    const char *slash = strrchr(exe, '/');
    if (slash != nullptr) {
      snprintf(out, cap, "%.*s/../../tests/golden", (int)(slash - exe), exe);
      return access(out, R_OK) == 0;
    }
  }
  return false;
}

static bool find_golden(const char *dir, const char *code, char *ozen_path, size_t cap, bool *fixed) {
  DIR *d = opendir(dir);
  if (d == nullptr) {
    return false;
  }
  struct dirent *ent;
  bool found = false;
  while ((ent = readdir(d)) != nullptr) {
    if (ent->d_name[0] == '.') {
      continue;
    }
    char path[4096];
    snprintf(path, sizeof path, "%s/%s", dir, ent->d_name);
    struct stat st;
    if (stat(path, &st) == 0 && S_ISDIR(st.st_mode)) {
      if (find_golden(path, code, ozen_path, cap, fixed)) {
        found = true;
        break;
      }
      continue;
    }
    size_t n = strlen(ent->d_name);
    if (n < 5 || strcmp(ent->d_name + n - 4, ".out") != 0) {
      continue;
    }
    char *text = read_all(path);
    if (text == nullptr) {
      continue;
    }
    char mark[32];
    snprintf(mark, sizeof mark, " %s ", code);
    bool hit = strstr(text, mark) != nullptr;
    bool ok = strstr(text, "result ok") != nullptr;
    bool json_args = strstr(text, "// args:") != nullptr;
    free(text);
    snprintf(ozen_path, cap, "%s/%.*s.ozen", dir, (int)(n - 4), ent->d_name);
    if (access(ozen_path, R_OK) != 0) {
      continue;
    }
    char *src = read_all(ozen_path);
    bool skip = src == nullptr || strstr(src, "// args:") != nullptr || strstr(src, "bundle {") != nullptr ||
                (strstr(src, "recipe ") == nullptr && strstr(src, "menu ") == nullptr);
    free(src);
    if (skip || json_args) {
      continue;
    }
    if (hit && !*fixed) {
      found = true;
      break;
    }
    if (*fixed && ok && !hit) {
      found = true;
      break;
    }
  }
  closedir(d);
  return found;
}

int ozen_explain(const ozni_allocator *a, const char *query, const char *lang) {
  if (query == nullptr) {
    fputs("cli: explain needs a diagnostic code or name\n", stderr);
    return 2;
  }
  char *defs = definitions_json(a);
  if (defs == nullptr) {
    fputs("ozen: out of memory\n", stderr);
    return 2;
  }
  const char *obj = find_object(defs, "code", query);
  if (obj == nullptr) {
    obj = find_object(defs, "name", query);
  }
  if (obj == nullptr) {
    fprintf(stderr, "cli: no diagnostic named %s\n", query);
    ozni_free_text(a, defs);
    return 2;
  }
  char *code = field_of(obj, "code");
  char *name = field_of(obj, "name");
  printf("%s %s\n", code != nullptr ? code : query, name != nullptr ? name : query);
  char *phrase = phrase_line(name != nullptr ? name : query, lang);
  if (phrase != nullptr) {
    for (char *p = phrase; *p != '\0';) {
      if (p[0] == '{' && p[1] == ' ' && p[2] == '$') {
        char *end = strchr(p, '}');
        if (end != nullptr) {
          char *var = p + 3;
          char *stop = end;
          while (stop > var && stop[-1] == ' ') {
            stop--;
          }
          printf("<%.*s>", (int)(stop - var), var);
          p = end + 1;
          continue;
        }
      }
      putchar(*p++);
    }
    putchar('\n');
    free(phrase);
  }
  char root[4096], bad[4096] = {0}, good[4096];
  if (golden_root(root, sizeof root) && code != nullptr) {
    bool want_fixed = false;
    if (find_golden(root, code, bad, sizeof bad, &want_fixed)) {
      printf("bad example: %s\n", bad);
      char *src = read_all(bad);
      if (src != nullptr) {
        fputs(src, stdout);
        if (src[0] != '\0' && src[strlen(src) - 1] != '\n') {
          putchar('\n');
        }
        free(src);
      }
    }
    want_fixed = true;
    char folder[4096];
    snprintf(folder, sizeof folder, "%s", bad);
    char *slash = strrchr(folder, '/');
    if (slash != nullptr) {
      *slash = '\0';
    }
    if (bad[0] != '\0' && (find_golden(slash != nullptr ? folder : root, code, good, sizeof good, &want_fixed) ||
                           find_golden(root, code, good, sizeof good, &want_fixed))) {
      printf("fixed example: %s\n", good);
      char *src = read_all(good);
      if (src != nullptr) {
        fputs(src, stdout);
        if (src[0] != '\0' && src[strlen(src) - 1] != '\n') {
          putchar('\n');
        }
        free(src);
      }
    }
  }
  free(code);
  free(name);
  ozni_free_text(a, defs);
  return 0;
}

static void print_names(const char *json) {
  const char *p = json;
  while ((p = strstr(p, "\"name\":\"")) != nullptr) {
    p += 8;
    const char *end = strchr(p, '"');
    if (end == nullptr) {
      break;
    }
    printf("%.*s\n", (int)(end - p), p);
    p = end + 1;
  }
}

int ozen_doc(const ozni_allocator *a, int nargs, char **args, const char *format) {
  if (nargs > 1) {
    fputs("cli: doc takes at most one name\n", stderr);
    return 2;
  }
  char *defs = definitions_json(a);
  if (defs == nullptr) {
    fputs("ozen: out of memory\n", stderr);
    return 2;
  }
  bool json = format != nullptr && strcmp(format, "json") == 0;
  if (nargs == 0) {
    if (json) {
      fputs(defs, stdout);
    } else {
      print_names(defs);
    }
    ozni_free_text(a, defs);
    return 0;
  }
  const char *obj = find_object(defs, "name", args[0]);
  if (obj == nullptr) {
    fprintf(stderr, "cli: no definition named %s\n", args[0]);
    ozni_free_text(a, defs);
    return 2;
  }
  if (json) {
    print_object(obj);
  } else {
    char *kind = field_of(obj, "kind");
    char *name = field_of(obj, "name");
    printf("%s %s\n", kind != nullptr ? kind : "definition", name != nullptr ? name : args[0]);
    print_object(obj);
    free(kind);
    free(name);
  }
  ozni_free_text(a, defs);
  return 0;
}
