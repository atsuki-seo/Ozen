/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include "sema_int.h"

typedef struct {
  ozni_index file, node;
} reached_ref;

bool ozni_sema_entry_listed(ozni_table *refs, ozni_index file, ozni_index node) {
  for (ozni_index i = 0; i < ozni_table_count(refs); i++) {
    const reached_ref *r = ozni_table_get(refs, i);
    if (r->file == file && r->node == node) {
      return true;
    }
  }
  return false;
}

static void entry_makes(sema *s, ozni_table *refs, ozni_index file, ozni_index node, uint32_t depth) {
  if (depth > 256) {
    return;
  }
  for (ozni_index c = nd(s, file, node)->first; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *cn = nd(s, file, c);
    ozni_index call = cn->kind == OZNI_N_Make ? cn->first : 0;
    ozni_index callee = call != 0 && nd(s, file, call)->kind == OZNI_N_Call ? nd(s, file, call)->first : call;
    ozni_index df, dn;
    ozni_index cname = callee != 0 ? ozni_sema_callee_name(s, file, callee) : 0;
    if (cname != 0 && ozni_sema_find_from(s, file, cname, &df, &dn) &&
        (nd(s, df, dn)->kind == OZNI_N_Recipe || nd(s, df, dn)->kind == OZNI_N_Menu) &&
        !ozni_sema_entry_listed(refs, df, dn)) {
      reached_ref r = {df, dn};
      if (!ozni_table_push(refs, &r, nullptr)) {
        s->c->oom = true;
        return;
      }
    }
    entry_makes(s, refs, file, c, depth + 1);
  }
}

ozni_table *ozni_sema_entry_reached(sema *s) {
  ozni_table *refs = ozni_table_new(s->c->arena, sizeof(reached_ref));
  if (refs == nullptr) {
    s->c->oom = true;
    return nullptr;
  }
  for (ozni_index mi = 0; mi < ozni_table_count(s->pr->modules); mi++) {
    const ozni_module *m = mod_at(s, mi);
    for (ozni_index d = 0; !m->is_std && d < ozni_table_count(m->defs); d++) {
      const ozni_def *e = ozni_table_get(m->defs, d);
      ozni_node_kind k = nd(s, m->file, e->node)->kind;
      if ((k == OZNI_N_Recipe || k == OZNI_N_Menu) && ozni_project_is_entry(s->pr, mi, e->node)) {
        reached_ref r = {m->file, e->node};
        if (!ozni_table_push(refs, &r, nullptr)) {
          s->c->oom = true;
          return nullptr;
        }
      }
    }
  }
  for (ozni_index i = 0; i < ozni_table_count(refs) && !s->c->oom; i++) {
    const reached_ref *r = ozni_table_get(refs, i);
    entry_makes(s, refs, r->file, r->node, 0);
  }
  return refs;
}

static int trail_order(const ozni_ctx *c, ozni_index a, ozni_index b) {
  while (a != b && a != 0 && b != 0) {
    const ozni_trail *x = ozni_table_get(c->trails, a - 1), *y = ozni_table_get(c->trails, b - 1);
    if (x->span.file != y->span.file) {
      return x->span.file < y->span.file ? -1 : 1;
    }
    if (x->span.start != y->span.start) {
      return x->span.start < y->span.start ? -1 : 1;
    }
    if (x->span.end != y->span.end) {
      return x->span.end < y->span.end ? -1 : 1;
    }
    a = x->prev;
    b = y->prev;
  }
  return a == b ? 0 : a == 0 ? -1 : 1;
}

static int said_order(const ozni_ctx *c, ozni_index a, ozni_index b) {
  const ozni_diag *x = ozni_table_get(c->diags, a), *y = ozni_table_get(c->diags, b);
  const uint64_t xs[7] = {x->id, x->span.file, x->span.start, x->span.end, x->nargs, x->code_text, x->name_text};
  const uint64_t ys[7] = {y->id, y->span.file, y->span.start, y->span.end, y->nargs, y->code_text, y->name_text};
  for (uint32_t k = 0; k < 7; k++) {
    if (xs[k] != ys[k]) {
      return xs[k] < ys[k] ? -1 : 1;
    }
  }
  for (uint16_t k = 0; k < x->nargs; k++) {
    ozni_index p = *(const ozni_index *)ozni_table_get(c->diag_args, x->args + k);
    ozni_index q = *(const ozni_index *)ozni_table_get(c->diag_args, y->args + k);
    if (p != q) {
      return p < q ? -1 : 1;
    }
  }
  return 0;
}

static void sort_said(const ozni_ctx *c, ozni_index *v, ozni_index *tmp, size_t n) {
  if (n < 2) {
    return;
  }
  size_t h = n / 2, i = 0, j = h, k = 0;
  sort_said(c, v, tmp, h);
  sort_said(c, v + h, tmp, n - h);
  while (i < h || j < n) {
    int order = i == h ? 1 : j == n ? -1 : said_order(c, v[i], v[j]);
    if (order == 0) {
      const ozni_diag *x = ozni_table_get(c->diags, v[i]), *y = ozni_table_get(c->diags, v[j]);
      order = trail_order(c, x->trail, y->trail);
    }
    tmp[k++] = order <= 0 ? v[i++] : v[j++];
  }
  for (k = 0; k < n; k++) {
    v[k] = tmp[k];
  }
}

void ozni_sema_report_once(ozni_ctx *c) {
  ozni_index n = ozni_table_count(c->diags), kept = 0;
  ozni_index *v = ozni_arena_alloc(c->arena, ((size_t)n + 1) * 2 * sizeof *v);
  bool *again = ozni_arena_alloc(c->arena, (size_t)n + 1);
  if (v == nullptr || again == nullptr) {
    c->oom = true;
    return;
  }
  for (ozni_index i = 0; i < n; i++) {
    v[i] = i;
    again[i] = false;
  }
  sort_said(c, v, v + n, n);
  bool plain = false;
  for (ozni_index i = 0; i < n; i++) {
    const ozni_diag *d = ozni_table_get(c->diags, v[i]);
    if (i == 0 || said_order(c, v[i - 1], v[i]) != 0) {
      plain = d->trail == 0;
      continue;
    }
    const ozni_diag *before = ozni_table_get(c->diags, v[i - 1]);
    again[v[i]] = plain || trail_order(c, before->trail, d->trail) == 0;
  }
  for (ozni_index i = 0; i < n; i++) {
    if (!again[i]) {
      *(ozni_diag *)ozni_table_at(c->diags, kept++) = *(const ozni_diag *)ozni_table_get(c->diags, i);
    }
  }
  ozni_table_truncate(c->diags, kept);
}
