/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#define _XOPEN_SOURCE 700
#include "diagtext.h"

#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

typedef struct phrase {
  char *key;
  char *body;
} phrase;

typedef struct phrases {
  phrase *items;
  size_t n;
} phrases;

static char *read_file(const char *path) {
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

static char *copy_n(const char *s, size_t n) {
  char *out = malloc(n + 1);
  if (out != nullptr) {
    memcpy(out, s, n);
    out[n] = '\0';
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

static bool load_ftl(phrases *ph, const char *path) {
  char *text = read_file(path);
  if (text == nullptr) {
    return false;
  }
  char *line = text;
  phrase *cur = nullptr;
  while (*line != '\0') {
    char *nl = strchr(line, '\n');
    if (nl != nullptr) {
      *nl = '\0';
    }
    if (line[0] != '\0' && line[0] != '#' && line[0] != ' ' && line[0] != '\t' && strchr(line, '=') != nullptr) {
      char *eq = strchr(line, '=');
      *eq = '\0';
      char *key = line;
      while (*key != '\0' && isspace((unsigned char)key[strlen(key) - 1])) {
        key[strlen(key) - 1] = '\0';
      }
      char *body = eq + 1;
      while (*body == ' ') {
        body++;
      }
      phrase *bigger = realloc(ph->items, (ph->n + 1) * sizeof *ph->items);
      if (bigger == nullptr) {
        free(text);
        return false;
      }
      ph->items = bigger;
      ph->items[ph->n++] = (phrase){copy_n(key, strlen(key)), copy_n(body, strlen(body))};
      cur = &ph->items[ph->n - 1];
    } else if (cur != nullptr && (line[0] == ' ' || line[0] == '\t')) {
      size_t old = strlen(cur->body), add = strlen(line);
      char *bigger = realloc(cur->body, old + add + 2);
      if (bigger != nullptr) {
        bigger[old] = '\n';
        memcpy(bigger + old + 1, line, add + 1);
        cur->body = bigger;
      }
    } else {
      cur = nullptr;
    }
    if (nl == nullptr) {
      break;
    }
    line = nl + 1;
  }
  free(text);
  return ph->n > 0;
}

static const char *find_phrase(const phrases *ph, const char *key) {
  for (size_t i = 0; i < ph->n; i++) {
    if (strcmp(ph->items[i].key, key) == 0) {
      return ph->items[i].body;
    }
  }
  return nullptr;
}

static void free_phrases(phrases *ph) {
  for (size_t i = 0; i < ph->n; i++) {
    free(ph->items[i].key);
    free(ph->items[i].body);
  }
  free(ph->items);
}

static bool file_has_diag_key(const char *path) {
  char *text = read_file(path);
  const char *p;
  bool found = false;
  if (text == nullptr) {
    return false;
  }
  p = text;
  if (strncmp(p, "diag-", 5) == 0) {
    found = true;
  }
  while (!found && (p = strstr(p, "\ndiag-")) != nullptr) {
    found = true;
  }
  free(text);
  return found;
}

static char *phrases_file(const char *dir, const char *lang) {
  char path[4096];
  int n = snprintf(path, sizeof path, "%s/phrases/%s.ftl", dir[0] != '\0' ? dir : ".", lang);
  if (n < 0 || (size_t)n >= sizeof path) {
    return nullptr;
  }
  if (access(path, R_OK) == 0 && file_has_diag_key(path)) {
    return copy_n(path, (size_t)n);
  }
  return nullptr;
}

static char *walk_phrases(const char *start, const char *lang) {
  char dir[4096];
  if (start == nullptr || start[0] == '\0') {
    if (getcwd(dir, sizeof dir) == nullptr) {
      return nullptr;
    }
  } else {
    size_t n = strlen(start);
    if (n >= sizeof dir) {
      return nullptr;
    }
    memcpy(dir, start, n + 1);
    char *slash = strrchr(dir, '/');
    if (slash != nullptr) {
      if (slash == dir) {
        dir[1] = '\0';
      } else {
        *slash = '\0';
      }
    } else if (getcwd(dir, sizeof dir) == nullptr) {
      return nullptr;
    }
  }
  for (;;) {
    char *found = phrases_file(dir, lang);
    if (found != nullptr) {
      return found;
    }
    if (strcmp(dir, "/") == 0) {
      break;
    }
    char *slash = strrchr(dir, '/');
    if (slash == nullptr) {
      break;
    }
    if (slash == dir) {
      dir[1] = '\0';
    } else {
      *slash = '\0';
    }
  }
  return nullptr;
}

static char *sibling_phrases(const char *argv0, const char *lang) {
  const char *env = getenv("OZEN_PHRASES");
  char path[4096];
  if (env != nullptr) {
    int n = snprintf(path, sizeof path, "%s/%s.ftl", env, lang);
    if (n >= 0 && (size_t)n < sizeof path && access(path, R_OK) == 0) {
      return copy_n(path, (size_t)n);
    }
  }
  char exe[4096];
  ssize_t n = readlink("/proc/self/exe", exe, sizeof exe - 1);
  if (n > 0) {
    exe[n] = '\0';
    char *found = walk_phrases(exe, lang);
    if (found != nullptr) {
      return found;
    }
  }
  if (argv0 != nullptr) {
    char *found = walk_phrases(argv0, lang);
    if (found != nullptr) {
      return found;
    }
  }
  return walk_phrases(nullptr, lang);
}

static void append(char **out, size_t *len, size_t *cap, const char *s, size_t n) {
  if (*len + n + 1 > *cap) {
    size_t next = (*cap == 0 ? 256 : *cap);
    while (next < *len + n + 1) {
      next *= 2;
    }
    char *bigger = realloc(*out, next);
    if (bigger == nullptr) {
      return;
    }
    *out = bigger;
    *cap = next;
  }
  memcpy(*out + *len, s, n);
  *len += n;
  (*out)[*len] = '\0';
}

static char *interpolate(const char *body, char **args, size_t nargs) {
  char *out = nullptr;
  size_t len = 0, cap = 0;
  for (size_t i = 0; body[i] != '\0';) {
    if (body[i] == '{' && body[i + 1] == ' ' && body[i + 2] == '$' && strncmp(body + i + 3, "arg", 3) == 0) {
      size_t k = i + 6;
      unsigned idx = 0;
      while (isdigit((unsigned char)body[k])) {
        idx = idx * 10 + (unsigned)(body[k] - '0');
        k++;
      }
      if (body[k] == ' ' && body[k + 1] == '}' && idx >= 1 && idx <= nargs) {
        append(&out, &len, &cap, args[idx - 1], strlen(args[idx - 1]));
        i = k + 2;
        continue;
      }
    }
    append(&out, &len, &cap, body + i, 1);
    i++;
  }
  return out;
}

static const char *skip_space(const char *s) {
  while (*s == ' ' || *s == '\t' || *s == '\n') {
    s++;
  }
  return s;
}

static const char *scan_variant_text(const char *p) {
  int depth = 0;
  while (*p != '\0') {
    if (*p == '{') {
      depth++;
    } else if (*p == '}') {
      if (depth == 0) {
        break;
      }
      depth--;
    } else if (depth == 0 && (*p == '[' || (*p == '*' && p[1] == '['))) {
      break;
    }
    p++;
  }
  return p;
}

static char *format_phrase(const char *body, char **args, size_t nargs) {
  const char *sel = strstr(body, " ->");
  if (sel == nullptr || body[0] != '{' || strstr(body, "$arg") == nullptr) {
    return interpolate(body, args, nargs);
  }
  const char *p = body + 1;
  p = skip_space(p);
  unsigned idx = 0;
  if (p[0] == '$' && strncmp(p + 1, "arg", 3) == 0) {
    p += 4;
    while (isdigit((unsigned char)*p)) {
      idx = idx * 10 + (unsigned)(*p - '0');
      p++;
    }
  }
  const char *want = (idx >= 1 && idx <= nargs) ? args[idx - 1] : "";
  const char *chosen = nullptr;
  const char *fallback = nullptr;
  size_t chosen_n = 0, fallback_n = 0;
  p = strstr(body, "->");
  if (p == nullptr) {
    return interpolate(body, args, nargs);
  }
  p += 2;
  while (*p != '\0') {
    p = skip_space(p);
    bool star = false;
    if (*p == '*') {
      star = true;
      p++;
    }
    if (*p != '[') {
      break;
    }
    p++;
    const char *key = p;
    while (*p != '\0' && *p != ']') {
      p++;
    }
    size_t kn = (size_t)(p - key);
    if (*p == ']') {
      p++;
    }
    p = skip_space(p);
    const char *text = p;
    p = scan_variant_text(p);
    const char *end = p;
    while (end > text && (end[-1] == ' ' || end[-1] == '\n' || end[-1] == '\t')) {
      end--;
    }
    size_t tn = (size_t)(end - text);
    if (star) {
      fallback = text;
      fallback_n = tn;
    }
    if (strlen(want) == kn && memcmp(want, key, kn) == 0) {
      chosen = text;
      chosen_n = tn;
      break;
    }
    if (star) {
      chosen = text;
      chosen_n = tn;
    }
  }
  const char *use = chosen != nullptr ? chosen : fallback;
  size_t use_n = chosen != nullptr ? chosen_n : fallback_n;
  if (use == nullptr) {
    return interpolate(body, args, nargs);
  }
  char *piece = copy_n(use, use_n);
  if (piece == nullptr) {
    return nullptr;
  }
  char *out = interpolate(piece, args, nargs);
  free(piece);
  return out;
}

static char *fill_reason(const phrases *ph, char *text, char **args, size_t nargs) {
  const char *mark = "{ $reason }";
  char *at = text != nullptr ? strstr(text, mark) : nullptr;
  if (at == nullptr || nargs < 4) {
    return text;
  }
  char key[80];
  snprintf(key, sizeof key, "reason-%s", args[3]);
  const char *body = find_phrase(ph, key);
  if (body == nullptr) {
    return text;
  }
  char *other[1] = {nargs >= 3 ? args[2] : args[3]};
  char *filled = interpolate(body, other, 1);
  if (filled == nullptr) {
    return text;
  }
  char *other_at = strstr(filled, "{ $other }");
  if (other_at != nullptr && nargs >= 3) {
    size_t pre = (size_t)(other_at - filled);
    size_t n = pre + strlen(args[2]) + strlen(other_at + 10) + 1;
    char *rewritten = malloc(n);
    if (rewritten != nullptr) {
      memcpy(rewritten, filled, pre);
      memcpy(rewritten + pre, args[2], strlen(args[2]));
      memcpy(rewritten + pre + strlen(args[2]), other_at + 10, strlen(other_at + 10) + 1);
      free(filled);
      filled = rewritten;
    }
  }
  size_t pre = (size_t)(at - text);
  size_t n = pre + strlen(filled) + strlen(at + strlen(mark)) + 1;
  char *out = malloc(n);
  if (out == nullptr) {
    free(filled);
    return text;
  }
  memcpy(out, text, pre);
  memcpy(out + pre, filled, strlen(filled));
  memcpy(out + pre + strlen(filled), at + strlen(mark), strlen(at + strlen(mark)) + 1);
  free(filled);
  free(text);
  return out;
}

static size_t parse_args(const char *line, char **args, size_t cap) {
  const char *p = strstr(line, " args=[");
  if (p == nullptr) {
    return 0;
  }
  p += 7;
  size_t n = 0;
  while (*p != '\0' && *p != ']' && n < cap) {
    if (*p == '"') {
      p++;
      const char *start = p;
      while (*p != '\0' && *p != '"') {
        if (*p == '\\' && p[1] != '\0') {
          p += 2;
        } else {
          p++;
        }
      }
      args[n++] = copy_n(start, (size_t)(p - start));
      if (*p == '"') {
        p++;
      }
    } else {
      p++;
    }
  }
  return n;
}

char *ozen_rewrite_check_text(const char *text, const char *lang, const char *argv0) {
  const char *use = lang != nullptr ? lang : "en";
  char *path = sibling_phrases(argv0, use);
  phrases ph = {0};
  if (path == nullptr || !load_ftl(&ph, path)) {
    free(path);
    return nullptr;
  }
  free(path);
  char *out = nullptr;
  size_t len = 0, cap = 0;
  const char *line = text;
  while (*line != '\0') {
    const char *nl = strchr(line, '\n');
    size_t n = nl != nullptr ? (size_t)(nl - line) : strlen(line);
    bool diag = (n > 6 && (strncmp(line, "error ", 6) == 0 || strncmp(line, "info ", 5) == 0)) ||
                (n > 8 && strncmp(line, "warning ", 8) == 0);
    const char *msg = nullptr;
    if (diag) {
      for (size_t i = 0; i + 1 < n; i++) {
        if (line[i] == ':' && line[i + 1] == ' ') {
          msg = line + i + 2;
        }
      }
    }
    if (msg != nullptr) {
      const char *name = line;
      while (*name != '\0' && *name != ' ') {
        name++;
      }
      if (*name == ' ') {
        name++;
      }
      while (*name != '\0' && *name != ' ') {
        name++;
      }
      if (*name == ' ') {
        name++;
      }
      const char *name_end = name;
      while (*name_end != '\0' && *name_end != ' ') {
        name_end++;
      }
      char dname[64], key[80];
      size_t dn = (size_t)(name_end - name);
      if (dn >= sizeof dname) {
        dn = sizeof dname - 1;
      }
      memcpy(dname, name, dn);
      dname[dn] = '\0';
      kebab(dname, key + 5, sizeof key - 5);
      memcpy(key, "diag-", 5);
      const char *body = find_phrase(&ph, key);
      if (body != nullptr) {
        char *args[9] = {0};
        size_t nargs = parse_args(line, args, 9);
        char *formatted = format_phrase(body, args, nargs);
        formatted = fill_reason(&ph, formatted, args, nargs);
        append(&out, &len, &cap, line, (size_t)(msg - line));
        if (formatted != nullptr) {
          append(&out, &len, &cap, formatted, strlen(formatted));
          free(formatted);
        }
        if (nargs >= 2 && strcmp(dname, "undefined") == 0) {
          const char *hint = find_phrase(&ph, "diag-close-name");
          char *one[1] = {args[1]};
          char *extra = hint != nullptr ? format_phrase(hint, one, 1) : nullptr;
          if (extra != nullptr) {
            append(&out, &len, &cap, extra, strlen(extra));
            free(extra);
          }
        }
        for (size_t i = 0; i < nargs; i++) {
          free(args[i]);
        }
      } else {
        append(&out, &len, &cap, line, n);
      }
    } else {
      append(&out, &len, &cap, line, n);
    }
    if (nl != nullptr) {
      append(&out, &len, &cap, "\n", 1);
      line = nl + 1;
    } else {
      break;
    }
  }
  free_phrases(&ph);
  return out;
}
