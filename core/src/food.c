/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include "keys.h"
#include "sema_int.h"

bool ozni_sema_find_def(sema *s, ozni_index name, ozni_index *file, ozni_index *node) {
  ozni_index m, d;
  if (!ozni_project_find(s->pr, s->eval.mod, name, &m, &d)) {
    return false;
  }
  *file = mod_at(s, m)->file;
  *node = def_at(s, m, d)->node;
  return true;
}

ozni_index ozni_sema_mod_at_node(const sema *s, ozni_index file, ozni_index at) {
  ozni_index found = NONE, first = NONE;
  uint32_t width = UINT32_MAX;
  const ozni_node *n = at != 0 ? nd(s, file, at) : nullptr;
  for (ozni_index mi = 0; mi < ozni_table_count(s->pr->modules); mi++) {
    const ozni_module *m = mod_at(s, mi);
    if (m->file != file) {
      continue;
    }
    first = first == NONE ? mi : first;
    const ozni_node *r = nd(s, file, m->root);
    if (n != nullptr && r->span.start <= n->span.start && n->span.end <= r->span.end &&
        r->span.end - r->span.start < width) {
      found = mi;
      width = r->span.end - r->span.start;
    }
  }
  if (found != NONE) {
    return found;
  }
  return mod_at(s, s->eval.mod)->file == file || first == NONE ? s->eval.mod : first;
}

ozni_index ozni_sema_mod_of_file(const sema *s, ozni_index file) { return ozni_sema_mod_at_node(s, file, 0); }

ozni_index ozni_sema_callee_name(sema *s, ozni_index file, ozni_index callee) {
  const ozni_node *n = nd(s, file, callee);
  if (n->kind == OZNI_N_Name) {
    return n->text;
  }
  const ozni_node *base = n->kind == OZNI_N_Member && n->first != 0 ? nd(s, file, n->first) : nullptr;
  value local;
  if (base == nullptr || base->kind != OZNI_N_Name || ozni_sema_lookup_local(s, base->text, &local)) {
    return 0;
  }
  return ozni_sema_intern_join(s, (ozni_str[]){S(s, base->text), {".", 1}, S(s, n->text)}, 3);
}

bool ozni_sema_find_from(sema *s, ozni_index from_file, ozni_index name, ozni_index *file, ozni_index *node) {
  ozni_index saved = s->eval.mod;
  s->eval.mod = ozni_sema_mod_of_file(s, from_file);
  bool found = ozni_sema_find_def(s, name, file, node);
  for (ozni_index mi = 0; !found && mi < ozni_table_count(s->pr->modules); mi++) {
    if (mi != s->eval.mod && mod_at(s, mi)->file == from_file) {
      s->eval.mod = mi;
      found = ozni_sema_find_def(s, name, file, node);
    }
  }
  s->eval.mod = saved;
  return found;
}

bool ozni_sema_defined_anywhere(sema *s, ozni_index name) {
  ozni_index saved = s->eval.mod, file, node;
  bool found = false;
  for (ozni_index mi = 0; !found && mi < ozni_table_count(s->pr->modules); mi++) {
    s->eval.mod = mi;
    found = !ozni_project_packaged(s->pr, mi) && ozni_sema_find_def(s, name, &file, &node);
  }
  s->eval.mod = saved;
  return found;
}

ozni_index ozni_sema_section_field(const sema *s, ozni_index file, ozni_index decl, ozni_field_id section,
                                   ozni_field_id name) {
  for (ozni_index c = nd(s, file, decl)->first; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *cn = nd(s, file, c);
    if (cn->kind == OZNI_N_Section && str_is(S(s, cn->text), ozni_field_name(section))) {
      return field_first(s, file, c, name);
    }
  }
  return 0;
}

food *ozni_sema_food_new(sema *s, ozni_index type) {
  food *f = ozni_arena_alloc(s->c->arena, sizeof *f);
  if (f == nullptr) {
    s->c->oom = true;
    return nullptr;
  }
  f->type = type;
  ozni_index file, node;
  if (!ozni_sema_find_def(s, type, &file, &node) || nd(s, file, node)->kind != OZNI_N_Ingredient) {
    f->file = NONE;
    return f;
  }
  f->type = nd(s, file, node)->text;
  f->file = file;
  f->node = node;
  ozni_sema_food_axes(s, f);
  return f;
}

food *ozni_sema_food_copy(sema *s, const food *src) {
  food *f = ozni_arena_alloc(s->c->arena, sizeof *f);
  if (f == nullptr) {
    s->c->oom = true;
    return nullptr;
  }
  *f = *src;
  f->consumed = false;
  f->used_at = (ozni_span){0, 0, 0};
  f->mentioned = false;
  f->portion = false;
  f->divided = false;
  f->label = 0;
  f->irn = 0;
  f->irpart = 0;
  f->irdiv = 0;
  f->in_label = 0;
  f->made_by = 0;
  if (!ozni_sema_copy_axes(s, f, src)) {
    return f;
  }
  if (src->comps != nullptr) {
    f->comps = ozni_table_new(s->c->arena, sizeof(food *));
    for (ozni_index i = 0; f->comps != nullptr && i < ozni_table_count(src->comps); i++) {
      food *c = ozni_sema_food_copy(s, *(food *const *)ozni_table_get(src->comps, i));
      if (c == nullptr || !ozni_table_push(f->comps, &c, nullptr)) {
        s->c->oom = true;
      }
    }
  }
  if (src->inner != nullptr) {
    f->inner = ozni_table_new(s->c->arena, sizeof(food *));
    for (ozni_index i = 0; f->inner != nullptr && i < ozni_table_count(src->inner); i++) {
      food *c = ozni_sema_food_copy(s, *(food *const *)ozni_table_get(src->inner, i));
      if (c == nullptr || !ozni_table_push(f->inner, &c, nullptr)) {
        s->c->oom = true;
      }
    }
  }
  return f;
}

const food *ozni_sema_food_snapshot(sema *s, const food *src) {
  if (src == nullptr) {
    return nullptr;
  }
  food *f = ozni_arena_alloc(s->c->arena, sizeof *f);
  if (f == nullptr) {
    s->c->oom = true;
    return nullptr;
  }
  *f = *src;
  if (!ozni_sema_copy_axes(s, f, src)) {
    return f;
  }
  if (src->derived != nullptr) {
    f->derived = ozni_table_new(s->c->arena, sizeof(ozni_index));
    for (ozni_index i = 0; f->derived != nullptr && i < ozni_table_count(src->derived); i++) {
      if (!ozni_table_push(f->derived, ozni_table_get(src->derived, i), nullptr)) {
        s->c->oom = true;
      }
    }
    s->c->oom = s->c->oom || f->derived == nullptr;
  }
  if (src->comps != nullptr) {
    f->comps = ozni_table_new(s->c->arena, sizeof(food *));
    for (ozni_index i = 0; f->comps != nullptr && i < ozni_table_count(src->comps); i++) {
      const food *c = ozni_sema_food_snapshot(s, *(food *const *)ozni_table_get(src->comps, i));
      if (c == nullptr || !ozni_table_push(f->comps, &c, nullptr)) {
        s->c->oom = true;
      }
    }
    s->c->oom = s->c->oom || f->comps == nullptr;
  }
  return f;
}

void ozni_sema_put_food_type(sema *s, ozni_buf *b, const food *f) {
  ozni_str t = S(s, f->type);
  ozni_buf_put(b, t.p, t.len);
  bool open = false;
  ozni_index base_init = 0;
  ozni_index init_rec = 0;
  if (f->file != NONE) {
    ozni_index initial = field_first(s, f->file, f->node, OZNI_F_ingredient_initial);
    init_rec = initial != 0 ? nd(s, f->file, initial)->first : 0;
  }
  if (f->part != 0) {
    ozni_buf_puts(b, "<");
    ozni_str p = S(s, f->part);
    ozni_buf_put(b, p.p, p.len);
    open = true;
  }
  for (uint32_t k = 0; k < f->naxes; k++) {
    const axis_state *st = &f->axes[k];
    ozni_str axis = S(s, st->axis);
    if (st->kind == AX_SET) {
      for (ozni_index i = 0; st->set != nullptr && i < ozni_table_count(st->set); i++) {
        const set_item *it = ozni_table_get(st->set, i);
        ozni_buf_puts(b, open ? ", " : "<");
        open = true;
        ozni_buf_put(b, axis.p, axis.len);
        ozni_buf_puts(b, " has ");
        ozni_str name = S(s, it->item);
        ozni_buf_put(b, name.p, name.len);
        ozni_sema_put_value_args(s, b, it->args);
      }
      continue;
    }
    base_init = ozni_sema_initial_value(s, st);
    if (init_rec != 0 && nd(s, f->file, init_rec)->kind == OZNI_N_Record) {
      for (ozni_index e = nd(s, f->file, init_rec)->first; e != 0; e = nd(s, f->file, e)->next) {
        const ozni_node *en = nd(s, f->file, e);
        if (en->text == st->axis && en->first != 0 &&
            ozni_key_first(s->pr, f->file, nd(s, f->file, init_rec)->first, e)) {
          base_init = nd(s, f->file, en->first)->text;
        }
      }
    }
    if (st->value == base_init && st->args == nullptr) {
      continue;
    }
    ozni_buf_puts(b, open ? ", " : "<");
    open = true;
    ozni_buf_put(b, axis.p, axis.len);
    ozni_buf_puts(b, ": ");
    ozni_str v = S(s, st->value);
    ozni_buf_put(b, v.p, v.len);
    ozni_sema_put_value_args(s, b, st->args);
  }
  ozni_index ncomps = f->comps != nullptr ? ozni_table_count(f->comps) : 0;
  ozni_index *shown = ozni_sema_array(s, ncomps, sizeof *shown);
  uint32_t nshown = 0;
  for (ozni_index i = 0; shown != nullptr && i < ncomps; i++) {
    ozni_buf cb = {.a = s->c->allocator};
    ozni_sema_put_food_type(s, &cb, *(food *const *)ozni_table_get(f->comps, i));
    ozni_index text = cb.failed ? 0 : ozni_sema_intern(s, cb.p, cb.len);
    ozni_buf_discard(&cb);
    if (text == 0) {
      s->c->oom = true;
      continue;
    }
    bool seen = false;
    for (uint32_t k = 0; k < nshown; k++) {
      seen = seen || shown[k] == text;
    }
    if (seen) {
      continue;
    }
    shown[nshown++] = text;
    ozni_buf_puts(b, open ? ", contains " : "<contains ");
    open = true;
    ozni_str ct = S(s, text);
    ozni_buf_put(b, ct.p, ct.len);
  }
  if (open) {
    ozni_buf_puts(b, ">");
  }
}

void ozni_sema_put_value(sema *s, ozni_buf *b, const value *v) {
  if (v->ref != 0) {
    ozni_str r = S(s, v->ref);
    ozni_buf_put(b, r.p, r.len);
  } else if (v->kind == V_QTY && v->q.known) {
    ozni_sema_put_qty(s, b, v->q);
  } else if (v->kind == V_ENUM || v->kind == V_STR) {
    ozni_str n = S(s, v->name);
    ozni_buf_put(b, n.p, n.len);
  } else if (v->kind == V_LIST) {
    ozni_buf_puts(b, "[");
    for (ozni_index i = 0; v->items != nullptr && i < ozni_table_count(v->items); i++) {
      ozni_buf_puts(b, i == 0 ? "" : ", ");
      ozni_sema_put_value(s, b, ozni_table_get(v->items, i));
    }
    ozni_buf_puts(b, "]");
  } else if (v->unstated) {
    ozni_buf_puts(b, "[unstated]");
  } else {
    ozni_buf_puts(b, "?");
  }
}

static ozni_index allergen_text(sema *s, ozni_index kind) {
  ozni_buf b = {.a = s->c->allocator};
  ozni_str k = S(s, kind);
  ozni_buf_puts(&b, LANG(Allergen));
  ozni_buf_puts(&b, "<");
  ozni_buf_put(&b, k.p, k.len);
  ozni_buf_puts(&b, ">");
  return ozni_sema_ir_text(s, &b);
}

void ozni_sema_put_food_line(sema *s, ozni_buf *b, const food *f) {
  ozni_sema_put_food_type(s, b, f);
  if (f->vague) {
    ozni_buf_puts(b, " [any amount]");
  } else if (f->unstated) {
    ozni_buf_puts(b, " [unstated]");
  } else if (f->amount.known) {
    ozni_buf_puts(b, " ");
    ozni_sema_put_qty(s, b, f->amount);
  }
  ozni_index ntraits = f->derived != nullptr ? ozni_table_count(f->derived) : 0;
  ozni_index n = ntraits + (f->allergen_kinds != nullptr ? ozni_table_count(f->allergen_kinds) : 0);
  ozni_index *order = ozni_sema_array(s, n, sizeof *order);
  for (ozni_index k = 0; order != nullptr && k < n; k++) {
    order[k] = k < ntraits ? *(const ozni_index *)ozni_table_get(f->derived, k)
                           : allergen_text(s, *(const ozni_index *)ozni_table_get(f->allergen_kinds, k - ntraits));
    ozni_index j = k;
    while (j > 0) {
      ozni_str x = S(s, order[j - 1]), y = S(s, order[j]);
      size_t m = x.len < y.len ? x.len : y.len;
      int r = memcmp(x.p, y.p, m);
      if (r < 0 || (r == 0 && x.len <= y.len)) {
        break;
      }
      ozni_index tmp = order[j - 1];
      order[j - 1] = order[j];
      order[j] = tmp;
      j--;
    }
  }
  for (ozni_index k = 0; order != nullptr && k < n; k++) {
    ozni_buf_puts(b, k == 0 ? " with " : ", ");
    ozni_str tr = S(s, order[k]);
    ozni_buf_put(b, tr.p, tr.len);
  }
}

ozni_index ozni_sema_child_section(const sema *s, ozni_index file, ozni_index node, ozni_field_id id) {
  for (ozni_index c = nd(s, file, node)->first; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *cn = nd(s, file, c);
    if (cn->kind == OZNI_N_Section && str_is(S(s, cn->text), ozni_field_name(id))) {
      return c;
    }
  }
  return 0;
}

bool ozni_sema_is_part_node(const ozni_node *n) { return n->kind == OZNI_N_Marker || n->kind == OZNI_N_Section; }

bool ozni_sema_part_lookup(sema *s, ozni_index file, ozni_index decl, ozni_index name, ozni_index *pfile,
                           ozni_index *pnode, uint32_t depth) {
  if (depth > OZNI_LV_typeDepth) {
    ozni_limit_hit(s->c, OZNI_LI_typeDepth);
    return false;
  }
  ozni_index ps = ozni_sema_child_section(s, file, decl, OZNI_F_ingredient_parts);
  for (ozni_index p = ps != 0 ? nd(s, file, ps)->first : 0; p != 0; p = nd(s, file, p)->next) {
    if (ozni_sema_is_part_node(nd(s, file, p)) && nd(s, file, p)->text == name) {
      *pfile = file;
      *pnode = p;
      return true;
    }
  }
  for (ozni_index c = nd(s, file, decl)->first; c != 0; c = nd(s, file, c)->next) {
    ozni_index tf, tn;
    if (nd(s, file, c)->kind == OZNI_N_TypeRef && !ozni_project_cyclic(s->pr, file, decl) &&
        ozni_sema_find_from(s, file, nd(s, file, c)->text, &tf, &tn) && nd(s, tf, tn)->kind == OZNI_N_Trait &&
        ozni_sema_part_lookup(s, tf, tn, name, pfile, pnode, depth + 1)) {
      return true;
    }
  }
  return false;
}

static uint32_t collect_parts(sema *s, ozni_index file, ozni_index decl, ozni_index *files, ozni_index *nodes,
                              uint32_t n, uint32_t cap, uint32_t depth) {
  if (depth > OZNI_LV_typeDepth) {
    ozni_limit_hit(s->c, OZNI_LI_typeDepth);
    return n;
  }
  ozni_index ps = ozni_sema_child_section(s, file, decl, OZNI_F_ingredient_parts);
  for (ozni_index p = ps != 0 ? nd(s, file, ps)->first : 0; p != 0; p = nd(s, file, p)->next) {
    if (ozni_sema_is_part_node(nd(s, file, p)) && ozni_key_first(s->pr, file, nd(s, file, ps)->first, p) && n++ < cap) {
      files[n - 1] = file;
      nodes[n - 1] = p;
    }
  }
  for (ozni_index c = nd(s, file, decl)->first; c != 0; c = nd(s, file, c)->next) {
    ozni_index tf, tn;
    if (nd(s, file, c)->kind == OZNI_N_TypeRef && !ozni_project_cyclic(s->pr, file, decl) &&
        ozni_sema_find_from(s, file, nd(s, file, c)->text, &tf, &tn) && nd(s, tf, tn)->kind == OZNI_N_Trait) {
      n = collect_parts(s, tf, tn, files, nodes, n, cap, depth + 1);
    }
  }
  return n;
}

bool ozni_sema_part_is(sema *s, ozni_index ofile, ozni_index odecl, ozni_index pfile, ozni_index pnode, ozni_index name,
                       uint32_t depth) {
  if (depth > OZNI_LV_typeDepth) {
    ozni_limit_hit(s->c, OZNI_LI_typeDepth);
    return false;
  }
  if (nd(s, pfile, pnode)->text == name) {
    return true;
  }
  ozni_index traits = field_first(s, pfile, pnode, OZNI_F_part_traits);
  for (ozni_index v = traits != 0 ? nd(s, pfile, traits)->first : 0; v != 0; v = nd(s, pfile, v)->next) {
    ozni_index tf, tn;
    if (nd(s, pfile, v)->text == name ||
        (ozni_sema_find_from(s, pfile, nd(s, pfile, v)->text, &tf, &tn) && nd(s, tf, tn)->kind == OZNI_N_Trait &&
         ozni_sema_decl_has_trait(s, tf, tn, name, 0))) {
      return true;
    }
  }
  ozni_index ext = field_first(s, pfile, pnode, OZNI_F_part_extends);
  ozni_index ef, en;
  return ext != 0 && nd(s, pfile, ext)->first != 0 &&
         ozni_sema_part_lookup(s, ofile, odecl, nd(s, pfile, nd(s, pfile, ext)->first)->text, &ef, &en, 0) &&
         ozni_sema_part_is(s, ofile, odecl, ef, en, name, depth + 1);
}

bool ozni_sema_prop_at(sema *s, ozni_index file, ozni_index field, ozni_qty *out) {
  const ozni_node *v = field != 0 && nd(s, file, field)->first != 0 ? nd(s, file, nd(s, file, field)->first) : nullptr;
  if (v != nullptr && (v->kind == OZNI_N_Number || v->kind == OZNI_N_NumberRange)) {
    ozni_str digits = S(s, v->text);
    *out = (ozni_qty){0};
    out->known = ozni_sema_ival_parse(digits.p, digits.len, &out->v) && ozni_rat_cmp(out->v.lo, out->v.hi) <= 0;
    return out->known;
  }
  if (v != nullptr && v->kind == OZNI_N_Range && v->first != 0 && nd(s, file, v->first)->next != 0) {
    ozni_index lo = v->first, hi = nd(s, file, lo)->next;
    ozni_qty a, b;
    ozni_index mod = ozni_sema_mod_at_node(s, file, field);
    *out = (ozni_qty){0};
    if (nd(s, file, lo)->kind != OZNI_N_Quantity || nd(s, file, hi)->kind != OZNI_N_Quantity ||
        !ozni_sema_qty_of(s, mod, file, lo, &a, false) || !ozni_sema_qty_of(s, mod, file, hi, &b, false) ||
        !dims_equal(a.d, b.d) || ozni_rat_cmp(a.v.lo, b.v.hi) > 0) {
      return false;
    }
    *out = (ozni_qty){.v = {a.v.lo, b.v.hi}, .d = a.d, .known = true};
    return true;
  }
  if (v == nullptr || v->kind != OZNI_N_Quantity) {
    return false;
  }
  return ozni_sema_qty_of(s, ozni_sema_mod_at_node(s, file, field), file, nd(s, file, field)->first, out, false);
}

bool ozni_sema_part_prop(sema *s, const cand *c, ozni_index pfile, ozni_index pnode, ozni_field_id key, ozni_qty *out,
                         uint32_t depth) {
  if (depth > OZNI_LV_typeDepth) {
    ozni_limit_hit(s->c, OZNI_LI_typeDepth);
    return false;
  }
  ozni_index props = ozni_sema_child_section(s, pfile, pnode, OZNI_F_part_props);
  if (props != 0 && ozni_sema_prop_at(s, pfile, field_first(s, pfile, props, key), out)) {
    return true;
  }
  ozni_index ext = field_first(s, pfile, pnode, OZNI_F_part_extends);
  ozni_index ef, en;
  return ext != 0 && nd(s, pfile, ext)->first != 0 &&
         ozni_sema_part_lookup(s, c->file, c->node, nd(s, pfile, nd(s, pfile, ext)->first)->text, &ef, &en, 0) &&
         ozni_sema_part_prop(s, c, ef, en, key, out, depth + 1);
}

static bool decl_prop(sema *s, ozni_index file, ozni_index decl, ozni_field_id key, ozni_qty *out, uint32_t depth);

typedef struct share {
  ozni_ival frac, val;
  ozni_rat w;
  bool used;
} share;

static bool share_bound(share *sh, uint32_t n, ozni_rat lo_sum, int side, ozni_rat *bound) {
  ozni_rat rem;
  if (ozni_rat_sub(ozni_rat_int(1), lo_sum, &rem) != OZNI_OK) {
    return false;
  }
  for (uint32_t k = 0; k < n; k++) {
    sh[k].w = sh[k].frac.lo;
    sh[k].used = false;
  }
  for (uint32_t step = 0; step < n; step++) {
    uint32_t best = n;
    for (uint32_t k = 0; k < n; k++) {
      ozni_rat vk = side == 0 ? sh[k].val.lo : sh[k].val.hi;
      if (!sh[k].used && (best == n || (side == 0 ? ozni_rat_cmp(vk, sh[best].val.lo) < 0
                                                  : ozni_rat_cmp(vk, sh[best].val.hi) > 0))) {
        best = k;
      }
    }
    sh[best].used = true;
    ozni_rat room, add;
    if (ozni_rat_sub(sh[best].frac.hi, sh[best].frac.lo, &room) != OZNI_OK) {
      return false;
    }
    add = ozni_rat_cmp(room, rem) < 0 ? room : rem;
    if (ozni_rat_add(sh[best].w, add, &sh[best].w) != OZNI_OK || ozni_rat_sub(rem, add, &rem) != OZNI_OK) {
      return false;
    }
  }
  *bound = ozni_rat_int(0);
  for (uint32_t k = 0; k < n; k++) {
    ozni_rat term;
    if (ozni_rat_mul(sh[k].w, side == 0 ? sh[k].val.lo : sh[k].val.hi, &term) != OZNI_OK ||
        ozni_rat_add(*bound, term, bound) != OZNI_OK) {
      return false;
    }
  }
  return true;
}

static bool contains_prop(sema *s, ozni_index file, ozni_index decl, ozni_field_id key, ozni_qty *out, uint32_t depth) {
  ozni_index field = field_first(s, file, decl, OZNI_F_ingredient_contains);
  ozni_index rec = field != 0 ? nd(s, file, field)->first : 0;
  if (rec == 0 || nd(s, file, rec)->kind != OZNI_N_Record) {
    return false;
  }
  uint32_t n = 0, items = 0;
  for (ozni_index e = nd(s, file, rec)->first; e != 0; e = nd(s, file, e)->next) {
    items++;
  }
  share *sh = ozni_arena_alloc(s->c->arena, (items + 1) * sizeof *sh);
  if (sh == nullptr) {
    s->c->oom = true;
    return false;
  }
  ozni_dimvec d = {{0}};
  for (ozni_index e = nd(s, file, rec)->first; e != 0; e = nd(s, file, e)->next) {
    const ozni_node *en = nd(s, file, e);
    ozni_index cf, cn;
    ozni_qty fq, vq;
    if (!ozni_key_first(s->pr, file, nd(s, file, rec)->first, e)) {
      continue;
    }
    if (en->first == 0 ||
        !ozni_sema_qty_of(s, ozni_sema_mod_at_node(s, file, en->first), file, en->first, &fq, false) ||
        !ozni_sema_dimensionless(fq.d) || !ozni_sema_find_from(s, file, en->text, &cf, &cn) ||
        nd(s, cf, cn)->kind != OZNI_N_Ingredient || !decl_prop(s, cf, cn, key, &vq, depth + 1) ||
        (n > 0 && !dims_equal(d, vq.d))) {
      return false;
    }
    d = vq.d;
    sh[n++] = (share){.frac = fq.v, .val = vq.v};
  }
  ozni_rat lo_sum = ozni_rat_int(0), hi_sum = ozni_rat_int(0);
  for (uint32_t k = 0; k < n; k++) {
    if (ozni_rat_add(lo_sum, sh[k].frac.lo, &lo_sum) != OZNI_OK ||
        ozni_rat_add(hi_sum, sh[k].frac.hi, &hi_sum) != OZNI_OK) {
      return false;
    }
  }
  if (n == 0 || ozni_rat_cmp(lo_sum, ozni_rat_int(1)) > 0 || ozni_rat_cmp(hi_sum, ozni_rat_int(1)) < 0) {
    return false;
  }
  ozni_rat bound[2];
  if (!share_bound(sh, n, lo_sum, 0, &bound[0]) || !share_bound(sh, n, lo_sum, 1, &bound[1])) {
    return false;
  }
  *out = (ozni_qty){{bound[0], bound[1]}, d, true};
  return true;
}

static bool decl_prop(sema *s, ozni_index file, ozni_index decl, ozni_field_id key, ozni_qty *out, uint32_t depth) {
  if (depth > OZNI_LV_containsDepth) {
    ozni_limit_hit(s->c, OZNI_LI_containsDepth);
    return false;
  }
  return ozni_sema_prop_at(s, file, ozni_sema_section_field(s, file, decl, OZNI_F_ingredient_props, key), out) ||
         contains_prop(s, file, decl, key, out, depth);
}

static bool cand_prop(sema *s, const cand *c, ozni_field_id key, ozni_qty *out) {
  if (c->file == NONE) {
    return false;
  }
  return (c->pnode != 0 && ozni_sema_part_prop(s, c, c->pfile, c->pnode, key, out, 0)) ||
         decl_prop(s, c->file, c->node, key, out, 0);
}

bool ozni_sema_food_prop(sema *s, const food *f, ozni_field_id key, ozni_qty *out) {
  if (f->ncands == 0) {
    cand c = self_cand(f);
    return cand_prop(s, &c, key, out);
  }
  for (uint32_t k = 0; k < f->ncands; k++) {
    ozni_qty q;
    if (!cand_prop(s, &f->cands[k], key, &q) || (k > 0 && !dims_equal(q.d, out->d))) {
      return false;
    }
    if (k == 0) {
      *out = q;
    } else {
      out->v.lo = ozni_rat_cmp(q.v.lo, out->v.lo) < 0 ? q.v.lo : out->v.lo;
      out->v.hi = ozni_rat_cmp(q.v.hi, out->v.hi) > 0 ? q.v.hi : out->v.hi;
    }
  }
  return true;
}

void ozni_sema_inherit_traits(sema *s, food *into, const food *from) {
  ozni_index hazard = named(s, LANG(Hazard));
  if (ozni_sema_food_has(s, from, hazard)) {
    ozni_sema_add_derived(s, into, hazard);
  }
  for (ozni_index k = 0; from->allergen_kinds != nullptr && k < ozni_table_count(from->allergen_kinds); k++) {
    ozni_sema_add_allergen_kind(s, into, *(const ozni_index *)ozni_table_get(from->allergen_kinds, k));
  }
  if (from->file == NONE) {
    return;
  }
  ozni_sema_add_decl_allergens(s, into, from->file, from->node);
}

void ozni_sema_add_contains_traits(sema *s, food *f, ozni_index file, ozni_index decl, uint32_t depth) {
  ozni_index field = field_first(s, file, decl, OZNI_F_ingredient_contains);
  ozni_index rec = field != 0 ? nd(s, file, field)->first : 0;
  if (depth > OZNI_LV_containsDepth) {
    ozni_limit_hit(s->c, OZNI_LI_containsDepth);
  }
  if (depth > OZNI_LV_containsDepth || rec == 0 || nd(s, file, rec)->kind != OZNI_N_Record) {
    return;
  }
  ozni_index hazard = named(s, LANG(Hazard));
  for (ozni_index e = nd(s, file, rec)->first; e != 0; e = nd(s, file, e)->next) {
    ozni_index cf, cn;
    if (!ozni_sema_find_from(s, file, nd(s, file, e)->text, &cf, &cn) || nd(s, cf, cn)->kind != OZNI_N_Ingredient) {
      continue;
    }
    if (ozni_sema_decl_has_trait(s, cf, cn, hazard, 0)) {
      ozni_sema_add_derived(s, f, hazard);
    }
    ozni_sema_add_decl_allergens(s, f, cf, cn);
    ozni_sema_add_contains_traits(s, f, cf, cn, depth + 1);
  }
}

void ozni_sema_gather(sema *s, food *into, const value *items, uint32_t n) {
  ozni_index raw_edible = named(s, LANG(RawEdible));
  bool all_raw = n > 0;
  into->comps = ozni_table_new(s->c->arena, sizeof(food *));
  for (uint32_t k = 0; k < n; k++) {
    const food *f = items[k].kind == V_FOOD ? items[k].f : nullptr;
    all_raw = all_raw && f != nullptr && ozni_sema_food_has(s, f, raw_edible);
    if (f == nullptr) {
      continue;
    }
    ozni_sema_inherit_traits(s, into, f);
    for (ozni_index i = 0; into->comps != nullptr && i < (f->comps != nullptr ? ozni_table_count(f->comps) : 1); i++) {
      food *c = ozni_sema_food_copy(s, f->comps != nullptr ? *(food *const *)ozni_table_get(f->comps, i) : f);
      if (c == nullptr || !ozni_table_push(into->comps, &c, nullptr)) {
        s->c->oom = true;
      }
    }
    ozni_sema_keep_held_mass(s, into, f);
  }
  if (all_raw) {
    ozni_sema_add_derived(s, into, raw_edible);
  }
}

bool ozni_sema_amount_sum(sema *s, const value *items, uint32_t n, ozni_index file, const ozni_node *at,
                          ozni_qty *out) {
  ozni_qty total = {0};
  bool all_known = true, same = true;
  for (uint32_t k = 0; k < n; k++) {
    const food *f = items[k].kind == V_FOOD ? items[k].f : nullptr;
    if (f == nullptr || !f->amount.known) {
      all_known = false;
      continue;
    }
    if (k > 0 && items[0].kind == V_FOOD && items[0].f->amount.known && !dims_equal(items[0].f->amount.d, f->amount.d)) {
      same = false;
    }
  }
  bool ok = all_known;
  bool first = true;
  for (uint32_t k = 0; k < n && ok; k++) {
    ozni_qty m;
    if (!ozni_sema_to_mass(s, items[k].f, &m)) {
      if (!same && ozni_ref_allowed(s->pr, ozni_sema_mod_of_file(s, file), OZNI_REF_FOOD, items[k].f->type)) {
        ozni_str arg = S(s, items[k].f->type);
        diag_node(s, OZNI_D_TYP_densityMissing, file, at, &arg, 1);
      }
      ok = false;
      break;
    }
    if (first) {
      total = m;
      first = false;
    } else {
      ozni_ival sum;
      if (ozni_ival_add(total.v, m.v, &sum) != OZNI_OK) {
        ok = false;
        break;
      }
      total.v = sum;
    }
  }
  if (!ok && all_known && same && n > 0) {
    total = items[0].f->amount;
    ok = true;
    for (uint32_t k = 1; k < n; k++) {
      ozni_ival sum;
      if (ozni_ival_add(total.v, items[k].f->amount.v, &sum) != OZNI_OK) {
        ok = false;
        break;
      }
      total.v = sum;
    }
  }
  if (ok && n > 0) {
    *out = total;
  }
  return ok && n > 0;
}

value ozni_sema_combine(sema *s, const value *items, uint32_t n, const ozni_table *taken, ozni_index file,
                        const ozni_node *at, const ozni_node *use) {
  food *mix = ozni_sema_food_new(s, named(s, LANG(Mixture)));
  if (mix == nullptr) {
    return unknown();
  }
  ozni_sema_amount_sum(s, items, n, file, at, &mix->amount);
  if (use == nullptr || use->kind == OZNI_N_List) {
    ozni_index item_node = at->kind == OZNI_N_List ? at->first : 0;
    for (uint32_t k = 0; k < n; k++) {
      while (item_node != 0 && nd(s, file, item_node)->kind == OZNI_N_Annotation) {
        item_node = nd(s, file, item_node)->next;
      }
      ozni_sema_consume(s, &items[k], file, item_node != 0 ? item_node : 0);
      if (item_node != 0) {
        item_node = nd(s, file, item_node)->next;
      }
    }
  } else {
    bool shown = false;
    for (uint32_t k = 0; k < n; k++) {
      const list_item *it = ozni_table_get(taken, k);
      bool quiet = shown || it->reported;
      shown = ozni_sema_use_food(s, &items[k], file, quiet ? nullptr : use, it->node != 0 ? it->file : file,
                                 it->node != 0 ? nd(s, it->file, it->node) : use) ||
              shown;
    }
  }
  ozni_sema_gather(s, mix, items, n);
  value out = {.kind = V_FOOD, .f = mix};
  value list = {.kind = V_LIST};
  list.items = ozni_sema_list_new(s);
  for (uint32_t k = 0; list.items != nullptr && k < n; k++) {
    ozni_sema_list_push(s, list.items, &items[k], 0, 0);
  }
  out.ref = ozni_sema_record_step(s, named(s, LANG(combine)), &list, 1, nullptr, mix, nullptr, 0);
  food *ins[OZNI_LV_combineItems];
  uint32_t nin = 0;
  if (n > OZNI_LV_combineItems) {
    ozni_limit_hit(s->c, OZNI_LI_combineItems);
  }
  for (uint32_t k = 0; k < n && nin < OZNI_LV_combineItems; k++) {
    if (items[k].kind == V_FOOD) {
      ins[nin++] = items[k].f;
    }
  }
  mix->irn = ozni_sema_ir_simple(s, LANG(combine), ins, nin, nullptr, nullptr, mix, nullptr, 0);
  return out;
}

food *ozni_sema_join_inputs(sema *s, food *out, uint32_t from, ozni_index afile, ozni_index anode, const value *params,
                            const ozni_index *pnames, const ozni_index *pnodes, uint32_t np, ozni_index file,
                            const ozni_node *call) {
  value items[OZNI_LV_actionParams + 1];
  uint32_t n = 0;
  for (uint32_t k = 0; k < np && n < OZNI_LV_actionParams; k++) {
    if (ozni_sema_joined(s, k, from, afile, anode, params, pnames, pnodes)) {
      items[n++] = params[k];
    }
  }
  if (n == 0) {
    return out;
  }
  items[n++] = (value){.kind = V_FOOD, .f = out};
  food *mix = ozni_sema_food_new(s, named(s, LANG(Mixture)));
  if (mix == nullptr) {
    return out;
  }
  ozni_sema_amount_sum(s, items, n, file, call, &mix->amount);
  ozni_sema_gather(s, mix, items, n);
  mix->altered = true;
  return mix;
}

bool ozni_sema_food_ref(sema *s, ozni_index file, ozni_index name) {
  ozni_index df, dn;
  if (ozni_sema_find_from(s, file, name, &df, &dn)) {
    return nd(s, df, dn)->kind == OZNI_N_Ingredient || nd(s, df, dn)->kind == OZNI_N_Alias;
  }
  return str_is(S(s, name), LANG(Food));
}

bool ozni_sema_food_param(sema *s, ozni_index afile, ozni_index param) {
  ozni_index type = field_type_node(s, afile, param);
  return type != 0 && nd(s, afile, type)->kind == OZNI_N_TypeRef &&
         ozni_sema_food_ref(s, afile, nd(s, afile, type)->text);
}

static bool food_inside(sema *s, ozni_index afile, ozni_index param, ozni_node_kind kind) {
  ozni_index type = field_type_node(s, afile, param);
  ozni_index item = type != 0 && nd(s, afile, type)->kind == kind ? nd(s, afile, type)->first : 0;
  return item != 0 && nd(s, afile, item)->kind == OZNI_N_TypeRef &&
         ozni_sema_food_ref(s, afile, nd(s, afile, item)->text);
}

bool ozni_sema_food_list_param(sema *s, ozni_index afile, ozni_index param) {
  return food_inside(s, afile, param, OZNI_N_ListType);
}

bool ozni_sema_food_optional_param(sema *s, ozni_index afile, ozni_index param) {
  return food_inside(s, afile, param, OZNI_N_OptionalType);
}

ozni_index ozni_sema_output_param(sema *s, ozni_index afile, ozni_index anode, ozni_index output) {
  const ozni_node *on = nd(s, afile, output);
  for (ozni_index c = on->kind == OZNI_N_TypeRef ? nd(s, afile, anode)->first : 0; c != 0; c = nd(s, afile, c)->next) {
    if (nd(s, afile, c)->kind == OZNI_N_Param && nd(s, afile, c)->text == on->text) {
      return ozni_sema_food_param(s, afile, c) ? c : 0;
    }
  }
  return 0;
}

bool ozni_sema_decl_has_trait(sema *s, ozni_index file, ozni_index decl, ozni_index name, uint32_t depth) {
  if (depth > OZNI_LV_typeDepth) {
    ozni_limit_hit(s->c, OZNI_LI_typeDepth);
    return false;
  }
  for (ozni_index c = nd(s, file, decl)->first; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *cn = nd(s, file, c);
    if (cn->kind != OZNI_N_TypeRef) {
      continue;
    }
    if (cn->text == name) {
      return true;
    }
    ozni_index tfile, tnode;
    if (!ozni_project_cyclic(s->pr, file, decl) && ozni_sema_find_from(s, file, cn->text, &tfile, &tnode) &&
        nd(s, tfile, tnode)->kind == OZNI_N_Trait && ozni_sema_decl_has_trait(s, tfile, tnode, name, depth + 1)) {
      return true;
    }
  }
  return false;
}

food *ozni_sema_food_new_in(sema *s, ozni_index file, ozni_index type) {
  ozni_index saved = s->eval.mod;
  s->eval.mod = ozni_sema_mod_of_file(s, file);
  food *f = ozni_sema_food_new(s, type);
  s->eval.mod = saved;
  return f;
}

typedef struct cand_list {
  cand *p;
  uint32_t n, cap;
} cand_list;

static void push_cand(sema *s, cand_list *l, cand c) {
  for (uint32_t k = 0; k < l->n; k++) {
    if (l->p[k].type == c.type && l->p[k].pfile == c.pfile && l->p[k].pnode == c.pnode) {
      return;
    }
  }
  if (l->n == l->cap) {
    uint32_t cap = l->cap == 0 ? 8 : l->cap * 2;
    cand *p = ozni_sema_array(s, cap, sizeof *p);
    if (p == nullptr) {
      return;
    }
    for (uint32_t k = 0; k < l->n; k++) {
      p[k] = l->p[k];
    }
    l->p = p;
    l->cap = cap;
  }
  l->p[l->n++] = c;
}

static bool set_cands(sema *s, food *f, const cand *cs, uint32_t n) {
  f->cands = ozni_arena_alloc(s->c->arena, n * sizeof *cs);
  if (f->cands == nullptr) {
    s->c->oom = true;
    return false;
  }
  for (uint32_t k = 0; k < n; k++) {
    f->cands[k] = cs[k];
  }
  f->ncands = n;
  return true;
}

static food *food_alias(sema *s, ozni_index afile, ozni_index anode, ozni_index name, uint32_t depth) {
  ozni_index ty = nd(s, afile, anode)->first;
  while (ty != 0 && nd(s, afile, ty)->kind == OZNI_N_Annotation) {
    ty = nd(s, afile, ty)->next;
  }
  if (ty != 0 && depth > OZNI_LV_aliasDepth) {
    ozni_limit_hit(s->c, OZNI_LI_aliasDepth);
  }
  if (ty == 0 || depth > OZNI_LV_aliasDepth) {
    return ozni_sema_food_new(s, name);
  }
  cand_list cs = {0};
  food *f = nullptr;
  bool is_union = nd(s, afile, ty)->kind == OZNI_N_UnionType;
  for (ozni_index m = is_union ? nd(s, afile, ty)->first : ty; m != 0; m = is_union ? nd(s, afile, m)->next : 0) {
    if (nd(s, afile, m)->kind != OZNI_N_TypeRef) {
      continue;
    }
    food *mf = ozni_sema_food_typed(s, afile, m, false, depth + 1);
    if (mf == nullptr) {
      return nullptr;
    }
    if (f == nullptr) {
      f = mf;
    }
    if (mf->ncands > 0) {
      for (uint32_t k = 0; k < mf->ncands; k++) {
        push_cand(s, &cs, mf->cands[k]);
      }
    } else {
      push_cand(s, &cs, self_cand(mf));
    }
  }
  if (f == nullptr) {
    return ozni_sema_food_new(s, name);
  }
  if (!set_cands(s, f, cs.p, cs.n)) {
    return f;
  }
  f->type = name;
  f->part = 0;
  f->pfile = 0;
  f->pnode = 0;
  return f;
}

food *ozni_sema_food_typed(sema *s, ozni_index file, ozni_index tnode, bool report, uint32_t depth) {
  const ozni_node *t = nd(s, file, tnode);
  ozni_index df, dn;
  if (ozni_sema_find_from(s, file, t->text, &df, &dn) && nd(s, df, dn)->kind == OZNI_N_Alias) {
    return food_alias(s, df, dn, nd(s, df, dn)->text, depth);
  }
  food *f = ozni_sema_food_new_in(s, file, t->text);
  if (f == nullptr || f->file == NONE) {
    return f;
  }
  ozni_sema_add_contains_traits(s, f, f->file, f->node, 0);
  ozni_index targs = 0;
  for (ozni_index c = t->first; c != 0; c = nd(s, file, c)->next) {
    if (nd(s, file, c)->kind == OZNI_N_TypeArgs) {
      targs = c;
    }
  }
  if (targs == 0) {
    return f;
  }
  cand_list cs = {0};
  uint32_t nalts = 0, nbare = 0;
  ozni_index single = 0;
  bool states = false;
  for (ozni_index alt = nd(s, file, targs)->first; alt != 0; alt = nd(s, file, alt)->next) {
    nalts++;
    for (ozni_index a = nd(s, file, alt)->first; a != 0; a = nd(s, file, a)->next) {
      const ozni_node *an = nd(s, file, a);
      if (an->kind == OZNI_N_StateArg) {
        states = states || nalts == 1;
        continue;
      }
      if (an->kind != OZNI_N_BareArg) {
        continue;
      }
      if (nalts == 1) {
        nbare++;
        single = a;
      }
      ozni_index pf, pn, tf, tn;
      if (ozni_sema_part_lookup(s, f->file, f->node, an->text, &pf, &pn, 0)) {
        push_cand(s, &cs, (cand){f->type, f->file, f->node, an->text, pf, pn});
        continue;
      }
      uint32_t np = collect_parts(s, f->file, f->node, nullptr, nullptr, 0, 0, 0);
      ozni_index *pfs = ozni_sema_array(s, np, sizeof *pfs), *pns = ozni_sema_array(s, np, sizeof *pns);
      if (pfs == nullptr || pns == nullptr) {
        return f;
      }
      collect_parts(s, f->file, f->node, pfs, pns, 0, np, 0);
      if (np == 0) {
        if (report) {
          ozni_str args[2] = {S(s, f->type), S(s, an->text)};
          diag_node(s, OZNI_D_TYP_partless, file, an, args, 2);
        }
      } else if (ozni_sema_find_from(s, file, an->text, &tf, &tn) && nd(s, tf, tn)->kind == OZNI_N_Trait) {
        for (uint32_t k = 0; k < np; k++) {
          if (ozni_sema_part_is(s, f->file, f->node, pfs[k], pns[k], an->text, 0)) {
            push_cand(s, &cs, (cand){f->type, f->file, f->node, nd(s, pfs[k], pns[k])->text, pfs[k], pns[k]});
          }
        }
      } else if (report) {
        ozni_str arg = S(s, an->text);
        diag_node(s, OZNI_D_NAM_undefined, file, an, &arg, 1);
      }
    }
  }
  if (nalts == 1 && nbare == 1 && cs.n == 1 && cs.p[0].part == nd(s, file, single)->text) {
    f->part = cs.p[0].part;
    f->pfile = cs.p[0].pfile;
    f->pnode = cs.p[0].pnode;
    f->discard = field_on(s, f->pfile, f->pnode, OZNI_F_part_discard);
  } else if (cs.n > 0 && set_cands(s, f, cs.p, cs.n)) {
    f->part = nalts == 1 && nbare == 1 ? nd(s, file, single)->text : 0;
  }
  if (states) {
    ozni_sema_apply_effects(s, f, file, tnode, nullptr, nullptr, nullptr, 0, file, t);
  }
  return f;
}

bool ozni_sema_type_field(sema *s, ozni_index tfile, ozni_index tnode, ozni_index name, ozni_index *ffile,
                          ozni_index *fnode, uint32_t depth) {
  if (depth > OZNI_LV_typeDepth) {
    ozni_limit_hit(s->c, OZNI_LI_typeDepth);
    return false;
  }
  for (ozni_index c = nd(s, tfile, tnode)->first; c != 0; c = nd(s, tfile, c)->next) {
    const ozni_node *cn = nd(s, tfile, c);
    if (cn->kind == OZNI_N_TypeField && cn->text == name) {
      *ffile = tfile;
      *fnode = c;
      return true;
    }
  }
  for (ozni_index c = nd(s, tfile, tnode)->first; c != 0; c = nd(s, tfile, c)->next) {
    ozni_index sf, sn;
    if (nd(s, tfile, c)->kind == OZNI_N_TypeRef && !ozni_project_cyclic(s->pr, tfile, tnode) &&
        ozni_sema_find_from(s, tfile, nd(s, tfile, c)->text, &sf, &sn) && nd(s, sf, sn)->kind == OZNI_N_Type &&
        ozni_sema_type_field(s, sf, sn, name, ffile, fnode, depth + 1)) {
      return true;
    }
  }
  return false;
}

bool ozni_sema_value_qty(sema *s, ozni_index file, ozni_index node, ozni_qty *out) {
  const ozni_node *n = nd(s, file, node);
  *out = (ozni_qty){0};
  if (n->kind == OZNI_N_Number) {
    ozni_str txt = S(s, n->text);
    out->known = ozni_sema_ival_parse(txt.p, txt.len, &out->v);
    return out->known;
  }
  if (n->kind == OZNI_N_Unary && str_is(S(s, n->text), "-") && n->first != 0 &&
      ozni_sema_value_qty(s, file, n->first, out)) {
    ozni_rat lo = ozni_rat_neg(out->v.hi), hi = ozni_rat_neg(out->v.lo);
    out->v = (ozni_ival){lo, hi};
    return true;
  }
  if (n->kind == OZNI_N_Quantity) {
    return ozni_sema_qty_of(s, ozni_sema_mod_at_node(s, file, node), file, node, out, false);
  }
  return false;
}

ozni_index ozni_sema_base_type(const sema *s, ozni_index tfile, ozni_index tnode, ozni_index *range) {
  *range = 0;
  for (int k = 0; k < 2; k++) {
    const ozni_node *tn = nd(s, tfile, tnode);
    if (tn->kind == OZNI_N_OptionalType) {
      tnode = tn->first;
    } else if (tn->kind == OZNI_N_RangedType) {
      *range = nd(s, tfile, tn->first)->next;
      tnode = tn->first;
    }
  }
  return tnode;
}

bool ozni_sema_quantity_param(sema *s, ozni_index afile, ozni_index pnode) {
  ozni_index ptype = field_type_node(s, afile, pnode), range, ef, en;
  if (ptype == 0) {
    return false;
  }
  const ozni_node *bn = nd(s, afile, ozni_sema_base_type(s, afile, ptype, &range));
  return bn->kind == OZNI_N_TypeRef &&
         (ozni_sema_dim_index(s, bn->text) >= 0 ||
          (ozni_sema_find_from(s, afile, bn->text, &ef, &en) && nd(s, ef, en)->kind == OZNI_N_Enum));
}

bool ozni_sema_kind_has(sema *s, ozni_index kfile, ozni_index knode, ozni_index rfile, const ozni_node *req,
                        uint32_t depth) {
  if (depth > OZNI_LV_typeDepth) {
    ozni_limit_hit(s->c, OZNI_LI_typeDepth);
    return false;
  }
  ozni_index rargs = 0;
  for (ozni_index c = req->first; c != 0; c = nd(s, rfile, c)->next) {
    if (nd(s, rfile, c)->kind == OZNI_N_TypeArgs) {
      rargs = nd(s, rfile, c)->first;
    }
  }
  bool bare = false;
  for (ozni_index a = rargs != 0 ? nd(s, rfile, rargs)->first : 0; a != 0; a = nd(s, rfile, a)->next) {
    bare = bare || nd(s, rfile, a)->kind == OZNI_N_BareArg;
  }
  if (nd(s, kfile, knode)->text == req->text && !bare) {
    return true;
  }
  for (ozni_index c = nd(s, kfile, knode)->first; c != 0; c = nd(s, kfile, c)->next) {
    const ozni_node *cn = nd(s, kfile, c);
    if (cn->kind != OZNI_N_TypeRef) {
      continue;
    }
    if (cn->text == req->text) {
      bool all = true;
      for (ozni_index a = rargs != 0 ? nd(s, rfile, rargs)->first : 0; a != 0; a = nd(s, rfile, a)->next) {
        if (nd(s, rfile, a)->kind != OZNI_N_BareArg) {
          continue;
        }
        bool found = false;
        for (ozni_index ta = cn->first; ta != 0; ta = nd(s, kfile, ta)->next) {
          ozni_index alt = nd(s, kfile, ta)->kind == OZNI_N_TypeArgs ? nd(s, kfile, ta)->first : 0;
          for (ozni_index b = alt != 0 ? nd(s, kfile, alt)->first : 0; b != 0; b = nd(s, kfile, b)->next) {
            found = found || nd(s, kfile, b)->text == nd(s, rfile, a)->text;
          }
        }
        all = all && found;
      }
      if (all) {
        return true;
      }
    }
    ozni_index sf, sn;
    if (!ozni_project_cyclic(s->pr, kfile, knode) && ozni_sema_find_from(s, kfile, cn->text, &sf, &sn) &&
        (nd(s, sf, sn)->kind == OZNI_N_Kind || nd(s, sf, sn)->kind == OZNI_N_Trait ||
         nd(s, sf, sn)->kind == OZNI_N_Vessel) &&
        ozni_sema_kind_has(s, sf, sn, rfile, req, depth + 1)) {
      return true;
    }
  }
  return false;
}
