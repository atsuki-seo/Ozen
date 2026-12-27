/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include "suggest.h"

#include <string.h>

#include "intern.h"
#include "ozni.h"

enum { OZNI_SUGGEST_MAX = 32, OZNI_SUGGEST_DIST = 2 };

static ozni_str intern_str(const ozni_ctx *c, ozni_index id) {
  return id != 0 ? ozni_intern_get(c->names, id) : (ozni_str){"", 0};
}

static uint32_t edit_distance(ozni_str a, ozni_str b) {
  uint32_t n = a.len, m = b.len;
  if (n > OZNI_SUGGEST_MAX || m > OZNI_SUGGEST_MAX) {
    return OZNI_SUGGEST_DIST + 1;
  }
  uint32_t prev[OZNI_SUGGEST_MAX + 1], cur[OZNI_SUGGEST_MAX + 1];
  for (uint32_t j = 0; j <= m; j++) {
    prev[j] = j;
  }
  for (uint32_t i = 1; i <= n; i++) {
    cur[0] = i;
    for (uint32_t j = 1; j <= m; j++) {
      uint32_t cost = a.p[i - 1] == b.p[j - 1] ? 0 : 1;
      uint32_t del = prev[j] + 1, ins = cur[j - 1] + 1, sub = prev[j - 1] + cost;
      uint32_t best = del < ins ? del : ins;
      cur[j] = best < sub ? best : sub;
    }
    memcpy(prev, cur, (m + 1) * sizeof *prev);
  }
  return prev[m];
}

static uint32_t max_dist(ozni_str name) {
  return name.len <= 4 ? 1 : OZNI_SUGGEST_DIST;
}

static void consider(ozni_str want, ozni_str cand, ozni_str *best, uint32_t *best_d, uint32_t *ties) {
  if (cand.len == 0 || (cand.len == want.len && memcmp(cand.p, want.p, want.len) == 0)) {
    return;
  }
  uint32_t d = edit_distance(want, cand);
  if (d == 0 || d > max_dist(want) || d > *best_d) {
    return;
  }
  if (d < *best_d) {
    *best = cand;
    *best_d = d;
    *ties = 1;
    return;
  }
  *ties += 1;
}

static void consider_id(const ozni_ctx *c, ozni_str want, ozni_index id, ozni_str *best, uint32_t *best_d,
                       uint32_t *ties) {
  consider(want, intern_str(c, id), best, best_d, ties);
}

static void consider_defs(const ozni_project *pr, ozni_str want, ozni_str *best, uint32_t *best_d, uint32_t *ties) {
  for (ozni_index mi = 0; mi < ozni_table_count(pr->modules); mi++) {
    const ozni_module *m = ozni_table_get(pr->modules, mi);
    if (m == nullptr || m->defs == nullptr) {
      continue;
    }
    for (ozni_index d = 0; d < ozni_table_count(m->defs); d++) {
      const ozni_def *e = ozni_table_get(m->defs, d);
      if (e != nullptr) {
        consider_id(pr->c, want, e->name, best, best_d, ties);
      }
    }
  }
  for (ozni_index v = 0; pr->values != nullptr && v < ozni_table_count(pr->values); v++) {
    consider_id(pr->c, want, *(const ozni_index *)ozni_table_get(pr->values, v), best, best_d, ties);
  }
}

static bool wants_name(ozni_diag_id id) {
  return id == OZNI_D_NAM_undefined || id == OZNI_D_NAM_unknownUnit;
}

void ozni_suggest_names(ozni_project *pr) {
  ozni_ctx *c = pr->c;
  ozni_table *next = ozni_table_new(c->arena, sizeof(ozni_index));
  if (next == nullptr) {
    c->oom = true;
    return;
  }
  for (ozni_index i = 0; i < ozni_table_count(c->diags); i++) {
    ozni_diag *d = ozni_table_at(c->diags, i);
    ozni_index start = ozni_table_count(next);
    for (uint16_t k = 0; k < d->nargs; k++) {
      const ozni_index *sid = ozni_table_get(c->diag_args, d->args + k);
      ozni_index id = sid != nullptr ? *sid : 0;
      if (!ozni_table_push(next, &id, nullptr)) {
        c->oom = true;
        return;
      }
    }
    if (wants_name(d->id) && d->nargs == 1) {
      ozni_str want = ozni_diag_arg(c, d, 0);
      ozni_str best = {"", 0};
      uint32_t best_d = max_dist(want) + 1, ties = 0;
      consider_defs(pr, want, &best, &best_d, &ties);
      if (best.len > 0) {
        ozni_index sid = 0;
        if (!ozni_intern_put(c->names, best.p, best.len, &sid) || !ozni_table_push(next, &sid, nullptr)) {
          c->oom = true;
          return;
        }
        d->nargs = 2;
        if (ties == 1 && d->fix == 0) {
          ozni_index fix = 0;
          if (!ozni_intern_put(c->names, best.p, best.len, &fix)) {
            c->oom = true;
            return;
          }
          d->fix = fix + 1;
          d->fix_span = d->span;
        }
      }
    }
    d->args = start;
  }
  c->diag_args = next;
}
