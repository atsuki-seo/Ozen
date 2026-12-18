/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include "sema_int.h"

ozni_str ozni_sema_after_head(ozni_str x, const char *name, char open) {
  size_t n = strlen(name);
  if (!str_starts(x, name) || x.len == n || x.p[n] != open) {
    return (ozni_str){nullptr, 0};
  }
  return (ozni_str){x.p + n + 1, x.len - (uint32_t)n - 1};
}

ozni_index ozni_sema_intern(sema *s, const char *p, size_t n) {
  ozni_index id = 0;
  if (!ozni_intern_put(s->c->names, p, n, &id)) {
    s->c->oom = true;
  }
  return id;
}

void ozni_sema_diag(sema *s, ozni_diag_id id, ozni_index file, uint32_t start, uint32_t end, const ozni_str *args,
                    uint16_t nargs) {
  if (s->eval.quiet > 0) {
    return;
  }
  if (!ozni_diag_add(s->c, id, (ozni_span){file, start, end}, s->eval.trail, args, nargs)) {
    s->c->oom = true;
    return;
  }
}

void ozni_sema_possible_since(sema *s, ozni_index from) {
  for (ozni_index k = from; k < ozni_table_count(s->c->diags); k++) {
    ((ozni_diag *)ozni_table_at(s->c->diags, k))->possible = true;
  }
}

void ozni_sema_diag_once_at(sema *s, ozni_diag_id id, ozni_index file, uint32_t start, uint32_t end,
                            const ozni_str *args, uint16_t nargs) {
  for (ozni_index k = 0; k < ozni_table_count(s->c->diags); k++) {
    const ozni_diag *d = ozni_table_get(s->c->diags, k);
    bool same = d->id == id && d->span.file == file && d->span.start == start && d->span.end == end &&
                d->nargs == nargs;
    for (uint16_t a = 0; same && a < nargs; a++) {
      ozni_str shown = ozni_diag_arg(s->c, d, a);
      same = shown.len == args[a].len && memcmp(shown.p, args[a].p, shown.len) == 0;
    }
    if (same) {
      return;
    }
  }
  ozni_sema_diag(s, id, file, start, end, args, nargs);
}

bool ozni_sema_diag_inside(const sema *s, ozni_index file, const ozni_node *n) {
  for (ozni_index k = 0; k < ozni_table_count(s->c->diags); k++) {
    const ozni_diag *d = ozni_table_get(s->c->diags, k);
    if (d->span.file == file && d->span.start >= n->span.start && d->span.end <= n->span.end) {
      return true;
    }
  }
  return false;
}

ozni_est_request *ozni_sema_est_request(sema *s, uint8_t kind) {
  if (s->asks.est_requests == nullptr) {
    s->asks.est_requests = ozni_table_new(s->c->arena, sizeof(ozni_est_request));
  }
  ozni_est_request r = {.kind = kind,
                        .quiet = s->eval.quiet > 0,
                        .trail = s->eval.trail,
                        .mod = s->eval.mod,
                        .scope = s->eval.file,
                        .rslot = UINT32_MAX,
                        .flow = UINT32_MAX};
  ozni_index at;
  if (s->asks.est_requests == nullptr || !ozni_table_push(s->asks.est_requests, &r, &at)) {
    return nullptr;
  }
  return ozni_table_at(s->asks.est_requests, at);
}

bool ozni_sema_narrating(const sema *s) { return s->eval.quiet == 0 && s->eval.make_depth == 0; }

void ozni_sema_limit_diag_at(sema *s, ozni_diag_id id, ozni_index file, uint32_t start, uint32_t end, uint64_t limit) {
  char num[24], rev[24];
  size_t len = 0;
  do {
    rev[len++] = (char)('0' + limit % 10);
    limit /= 10;
  } while (limit != 0);
  for (size_t k = 0; k < len; k++) {
    num[k] = rev[len - 1 - k];
  }
  ozni_str arg = {num, (uint32_t)len};
  if (!ozni_diag_add(s->c, id, (ozni_span){file, start, end}, s->eval.trail, &arg, 1)) {
    s->c->oom = true;
  }
  s->c->limit_hit = true;
}

static void limit_diag(sema *s, ozni_diag_id id, ozni_index file, const ozni_node *n, uint64_t limit) {
  ozni_sema_limit_diag_at(s, id, file, n->span.start, n->span.end, limit);
}

bool ozni_sema_tick(sema *s, ozni_index file, const ozni_node *n) {
  if (s->c->limit_hit || s->c->oom) {
    return false;
  }
  if (file >= s->c->nuser) {
    return true;
  }
  if (++s->c->steps_used > s->c->lim.steps) {
    limit_diag(s, OZNI_D_MAC_fuelExhausted, file, n, s->c->lim.steps);
    return false;
  }
  return true;
}

bool ozni_sema_enter(sema *s, ozni_index file, const ozni_node *n) {
  if (++s->eval.depth > s->c->lim.depth && file < s->c->nuser) {
    limit_diag(s, OZNI_D_MAC_depthExceeded, file, n, s->c->lim.depth);
    return false;
  }
  return !s->c->limit_hit;
}

sema_site ozni_sema_site_enter(sema *s, sema_site at) {
  sema_site was = {s->eval.mod, s->eval.file, s->eval.trail, s->eval.quiet};
  s->eval.mod = at.mod;
  s->eval.file = at.file;
  s->eval.trail = at.trail;
  s->eval.quiet = at.quiet;
  return was;
}

void ozni_sema_site_leave(sema *s, sema_site was) { ozni_sema_site_enter(s, was); }
