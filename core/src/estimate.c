/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include <string.h>

#include "estimate.h"

static bool own_code(const ozni_diag *d) {
  const char *code = ozni_diag_code(d->id);
  return d->code_text == 0 && (strncmp(code, "EST", 3) == 0 || strcmp(code, "ASM010") == 0);
}

static bool reported(const ozni_ctx *c) {
  for (ozni_index i = 0; i < ozni_table_count(c->diags); i++) {
    const ozni_diag *d = ozni_table_get(c->diags, i);
    if (!d->hidden && own_code(d)) {
      return true;
    }
  }
  return false;
}

static bool before(ozni_str a, ozni_str b) {
  size_t n = a.len < b.len ? a.len : b.len;
  int r = n == 0 ? 0 : memcmp(a.p, b.p, n);
  return r < 0 || (r == 0 && a.len < b.len);
}

static size_t sorted_sources(const ozni_ctx *c, ozni_str **out) {
  size_t n = c->est.sources != nullptr ? ozni_table_count(c->est.sources) : 0;
  ozni_str *v = ozni_arena_alloc(c->arena, (n + 1) * sizeof *v);
  if (v == nullptr) {
    return 0;
  }
  for (size_t i = 0; i < n; i++) {
    ozni_str s = ozni_intern_get(c->names, *(const ozni_index *)ozni_table_get(c->est.sources, (ozni_index)i));
    size_t j = i;
    for (; j > 0 && before(s, v[j - 1]); j--) {
      v[j] = v[j - 1];
    }
    v[j] = s;
  }
  *out = v;
  return n;
}

static ozni_str version(const ozni_ctx *c) {
  return c->est.version != 0 ? ozni_intern_get(c->names, c->est.version) : (ozni_str){"", 0};
}

void ozni_estimates_line(const ozni_ctx *c, ozni_buf *b) {
  if (!c->est.on || !reported(c)) {
    return;
  }
  ozni_str v = version(c), *names = nullptr;
  size_t n = sorted_sources(c, &names);
  ozni_buf_puts(b, "estimates version=");
  ozni_buf_put(b, v.p, v.len);
  ozni_buf_puts(b, " sources=");
  for (size_t i = 0; i < n; i++) {
    ozni_buf_puts(b, i == 0 ? "" : ",");
    ozni_buf_put(b, names[i].p, names[i].len);
  }
  ozni_buf_puts(b, "\n");
}

void ozni_estimates_json(const ozni_ctx *c, ozni_buf *b) {
  ozni_str v = version(c), *names = nullptr;
  size_t n = sorted_sources(c, &names);
  ozni_buf_puts(b, c->est.on ? "{\"on\":true,\"version\":" : "{\"on\":false,\"version\":");
  ozni_buf_json(b, v.p, v.len);
  ozni_buf_puts(b, ",\"sources\":[");
  for (size_t i = 0; i < n; i++) {
    ozni_buf_puts(b, i == 0 ? "" : ",");
    ozni_buf_json(b, names[i].p, names[i].len);
  }
  ozni_buf_puts(b, "]}");
}
