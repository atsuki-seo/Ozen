/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include <string.h>

#include "intern.h"

struct ozni_intern {
  ozni_arena *arena;
  ozni_table *strings;
  ozni_index *slots;
  uint32_t cap;
};

constexpr uint32_t HASH_START = 2166136261u;

static uint32_t hash(uint32_t h, const char *s, size_t len) {
  for (size_t i = 0; i < len; i++) {
    h = (h ^ (unsigned char)s[i]) * 16777619u;
  }
  return h;
}

ozni_intern *ozni_intern_new(ozni_arena *ar) {
  ozni_intern *in = ozni_arena_alloc(ar, sizeof *in);
  if (in == nullptr) {
    return nullptr;
  }
  in->arena = ar;
  in->strings = ozni_table_new(ar, sizeof(ozni_str));
  in->cap = 256;
  in->slots = ozni_arena_alloc(ar, in->cap * sizeof(ozni_index));
  ozni_str none = {"", 0};
  if (in->strings == nullptr || in->slots == nullptr || !ozni_table_push(in->strings, &none, nullptr)) {
    return nullptr;
  }
  return in;
}

static bool grow(ozni_intern *in) {
  uint32_t cap = in->cap * 2;
  ozni_index *slots = ozni_arena_alloc(in->arena, cap * sizeof(ozni_index));
  if (slots == nullptr) {
    return false;
  }
  for (ozni_index id = 1; id < ozni_table_count(in->strings); id++) {
    const ozni_str *s = ozni_table_get(in->strings, id);
    uint32_t k = hash(HASH_START, s->p, s->len) & (cap - 1);
    while (slots[k] != 0) {
      k = (k + 1) & (cap - 1);
    }
    slots[k] = id;
  }
  in->slots = slots;
  in->cap = cap;
  return true;
}

static bool same_parts(const ozni_str *e, const ozni_str *parts, uint32_t n, size_t len) {
  if (e->len != len) {
    return false;
  }
  size_t at = 0;
  for (uint32_t k = 0; k < n; k++) {
    if (parts[k].len != 0 && memcmp(e->p + at, parts[k].p, parts[k].len) != 0) {
      return false;
    }
    at += parts[k].len;
  }
  return true;
}

bool ozni_intern_join(ozni_intern *in, const ozni_str *parts, uint32_t n, ozni_index *id) {
  size_t len = 0;
  uint32_t h = HASH_START;
  for (uint32_t k = 0; k < n; k++) {
    len += parts[k].len;
    h = hash(h, parts[k].p, parts[k].len);
  }
  if (len > UINT32_MAX) {
    return false;
  }
  uint32_t k = h & (in->cap - 1);
  while (in->slots[k] != 0) {
    const ozni_str *e = ozni_table_get(in->strings, in->slots[k]);
    if (same_parts(e, parts, n, len)) {
      *id = in->slots[k];
      return true;
    }
    k = (k + 1) & (in->cap - 1);
  }
  if ((uint64_t)ozni_table_count(in->strings) * 10 >= (uint64_t)in->cap * 7) {
    if (!grow(in)) {
      return false;
    }
    return ozni_intern_join(in, parts, n, id);
  }
  char *copy = ozni_arena_alloc(in->arena, len + 1);
  if (copy == nullptr) {
    return false;
  }
  size_t at = 0;
  for (uint32_t p = 0; p < n; p++) {
    if (parts[p].len != 0) {
      memcpy(copy + at, parts[p].p, parts[p].len);
    }
    at += parts[p].len;
  }
  ozni_str e = {copy, (uint32_t)len};
  ozni_index fresh;
  if (!ozni_table_push(in->strings, &e, &fresh)) {
    return false;
  }
  in->slots[k] = fresh;
  *id = fresh;
  return true;
}

bool ozni_intern_put(ozni_intern *in, const char *s, size_t len, ozni_index *id) {
  if (len > UINT32_MAX) {
    return false;
  }
  return ozni_intern_join(in, &(ozni_str){s, (uint32_t)len}, 1, id);
}

bool ozni_intern_capital(ozni_intern *in, ozni_str name, ozni_index *id) {
  char first = name.len != 0 && name.p[0] >= 'a' && name.p[0] <= 'z' ? (char)(name.p[0] - 'a' + 'A') : 0;
  if (first == 0) {
    return ozni_intern_join(in, &name, 1, id);
  }
  return ozni_intern_join(in, (ozni_str[]){{&first, 1}, {name.p + 1, name.len - 1}}, 2, id);
}

ozni_str ozni_intern_get(const ozni_intern *in, ozni_index id) {
  const ozni_str *s = ozni_table_get(in->strings, id);
  return s != nullptr ? *s : (ozni_str){"", 0};
}

ozni_index ozni_intern_count(const ozni_intern *in) { return ozni_table_count(in->strings) - 1; }
