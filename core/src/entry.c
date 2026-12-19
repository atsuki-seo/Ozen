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

static bool ir_tables(sema *s) {
  ozni_arena *a = s->c->arena;
  s->irb.graph = (ozni_ir){ozni_table_new(a, sizeof(ozni_ir_node)), ozni_table_new(a, sizeof(ozni_ir_input)),
                           ozni_table_new(a, sizeof(ozni_ir_req)), ozni_table_new(a, sizeof(ozni_ir_variant))};
  s->irb.ir_meta = ozni_table_new(a, sizeof(ir_meta));
  s->irb.ir_args = ozni_table_new(a, sizeof(ir_arg));
  s->irb.input_types = ozni_table_new(a, sizeof(ozni_index));
  s->irb.choices = ozni_table_new(a, sizeof(choice));
  s->irb.ir_groups = ozni_table_new(a, sizeof(ir_group));
  s->irb.decl_ings = ozni_table_new(a, sizeof(decl_ing));
  s->irb.choice_opts = ozni_table_new(a, sizeof(choice_opt));
  s->washing.wmarks = ozni_table_new(a, sizeof(wmark));
  s->washing.wnodes = ozni_table_new(a, sizeof(wnode));
  s->narration = (ozni_buf){.a = s->c->allocator};
  return s->irb.graph.nodes != nullptr && s->irb.graph.inputs != nullptr && s->irb.graph.reqs != nullptr &&
         s->irb.graph.variants != nullptr && s->irb.ir_meta != nullptr && s->irb.ir_args != nullptr &&
         s->irb.input_types != nullptr && s->irb.choices != nullptr && s->irb.ir_groups != nullptr &&
         s->irb.decl_ings != nullptr && s->irb.choice_opts != nullptr && s->washing.wmarks != nullptr &&
         s->washing.wnodes != nullptr;
}

bool ozni_sema_init(sema *s, ozni_project *pr, bool std, struct sema_estimates *settled, struct sema_sched *sched,
                    struct sema_outputs *outputs) {
  ozni_arena *a = pr->c->arena;
  *s = (sema){.pr = pr, .c = pr->c, .settled = settled, .sched = sched, .outputs = outputs};
  s->unitset.table = pr->units;
  if (pr->units == nullptr) {
    return false;
  }
  if (!std) {
    s->recs.rslots = ozni_table_new(a, sizeof(rslot));
    s->recs.stmt_counts = ozni_table_new(a, sizeof(stmt_count));
    if (s->recs.rslots == nullptr || s->recs.stmt_counts == nullptr) {
      return false;
    }
  }
  return ir_tables(s);
}

static bool plate_tables(sema *s) {
  ozni_arena *a = s->c->arena;
  s->plates.plate_infos = ozni_table_new(a, sizeof(plate_info));
  s->plates.use_limits = ozni_table_new(a, sizeof(use_limit));
  s->plates.assemble_infos = ozni_table_new(a, sizeof(plate_info));
  s->plates.plate_units = ozni_table_new(a, sizeof(plate_unit));
  s->plates.wave_infos = ozni_table_new(a, sizeof(wave_info));
  s->plates.vessel_used = ozni_table_new(a, sizeof(uint32_t));
  return s->plates.plate_infos != nullptr && s->plates.use_limits != nullptr && s->plates.plate_units != nullptr &&
         s->plates.wave_infos != nullptr && s->plates.vessel_used != nullptr && s->plates.assemble_infos != nullptr;
}

bool ozni_sema_begin_entry(sema *s, ozni_index mi, const ozni_def *d) {
  const ozni_module *m = mod_at(s, mi);
  const ozni_node *n = nd(s, m->file, d->node);
  if (s->plates.plate_infos == nullptr && !plate_tables(s)) {
    s->c->oom = true;
    return false;
  }
  s->eval.mod = mi;
  s->eval.file = m->file;
  s->eval.step_no = 0;
  s->eval.is_entry = ozni_project_is_entry(s->pr, mi, d->node);
  s->eval.entry_run = s->eval.is_entry;
  if (s->irb.decl_ings != nullptr) {
    ozni_table_truncate(s->irb.decl_ings, 0);
  }
  s->eval.entry_file = m->file;
  s->eval.entry_node = d->node;
  s->plates.small_seen = ozni_table_new(s->c->arena, sizeof(ozni_index));
  s->plates.picks = ozni_table_new(s->c->arena, sizeof(pick_range));
  s->eval.scope = ozni_table_new(s->c->arena, sizeof(binding));
  if (s->eval.scope == nullptr) {
    s->c->oom = true;
    return false;
  }
  s->eval.portions = ozni_table_new(s->c->arena, sizeof(food *));
  s->eval.values = ozni_table_new(s->c->arena, sizeof(tracked));
  s->eval.untracked = 0;
  s->eval.reqs = ozni_table_new(s->c->arena, sizeof(ozni_index));
  s->eval.variant_acts = ozni_table_new(s->c->arena, sizeof(act_ref));
  s->irb.wave_names = ozni_table_new(s->c->arena, sizeof(ozni_index));
  s->irb.wave_no = 0;
  s->irb.choice_no = 0;
  s->irb.ir_count = 0;
  s->irb.ir_base = ozni_table_count(s->irb.graph.nodes);
  s->eval.entry_is_recipe = n->kind == OZNI_N_Recipe;
  if (s->recs.stmt_counts != nullptr) {
    ozni_table_truncate(s->recs.stmt_counts, 0);
  }
  if (s->recs.rslots != nullptr) {
    ozni_table_truncate(s->recs.rslots, 0);
    ozni_sema_rslot_add(s, (rslot){RS_SERVINGS, ozni_sema_servings_origin(s, m->file, n), 0, 0, 0, m->file, d->node});
  }
  if (s->irb.wave_names == nullptr) {
    s->c->oom = true;
    return false;
  }
  s->eval.last = unknown();
  s->eval.last_node = 0;
  s->eval.broken = false;
  if (s->eval.portions == nullptr || s->eval.reqs == nullptr || s->eval.variant_acts == nullptr) {
    s->c->oom = true;
    return false;
  }
  s->eval.servings = (ozni_qty){0};
  s->eval.servings_at = s->eval.people_at = (count_at){0};
  s->eval.servings_bad = s->config.options_servings_bad;
  return true;
}

void ozni_sema_end_entry(sema *s) {
  if (s->asks.unstated_times != nullptr) {
    ozni_table_truncate(s->asks.unstated_times, 0);
  }
  ozni_buf_discard(&s->narration);
  s->narration = (ozni_buf){.a = s->c->allocator};
  s->eval.is_entry = false;
  s->eval.entry_run = false;
}
