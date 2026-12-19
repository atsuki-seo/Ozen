/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include <string.h>

#include "keys.h"
#include "lang.h"
#include "limit.h"
#include "sema.h"
#include "sema_int.h"
#include "text.h"

static void initial_soil(sema *s, ozni_index file, ozni_index node, axis_state *st) {
  ozni_index leaves = field_first(s, file, node, OZNI_F_ingredient_leaves);
  for (ozni_index d = leaves != 0 ? nd(s, file, leaves)->first : 0; d != 0; d = nd(s, file, d)->next) {
    if (nd(s, file, d)->kind == OZNI_N_Name && str_is(S(s, nd(s, file, d)->text), LANG_OF(surface, soil))) {
      set_item soil = {.item = nd(s, file, d)->text};
      if (!ozni_table_push(st->set, &soil, nullptr)) {
        s->c->oom = true;
      }
      return;
    }
  }
}

void ozni_sema_food_axes(sema *s, food *f) {
  ozni_index file = f->file, node = f->node;
  ozni_index axes = field_first(s, file, node, OZNI_F_ingredient_axes);
  uint32_t count = 0;
  for (ozni_index v = axes != 0 ? nd(s, file, axes)->first : 0; v != 0; v = nd(s, file, v)->next) {
    count += nd(s, file, v)->kind == OZNI_N_Name;
  }
  f->axes = ozni_arena_alloc(s->c->arena, (count + 1) * sizeof *f->axes);
  if (f->axes == nullptr) {
    s->c->oom = true;
    return;
  }
  ozni_index initial = field_first(s, file, node, OZNI_F_ingredient_initial);
  ozni_index init_rec = initial != 0 ? nd(s, file, initial)->first : 0;
  for (ozni_index v = axes != 0 ? nd(s, file, axes)->first : 0; v != 0; v = nd(s, file, v)->next) {
    const ozni_node *an = nd(s, file, v);
    if (an->kind != OZNI_N_Name || !ozni_key_first(s->pr, file, nd(s, file, axes)->first, v)) {
      continue;
    }
    ozni_index afile, anode;
    axis_state *st = &f->axes[f->naxes];
    *st = (axis_state){.axis = an->text, .file = NONE, .kind = AX_TAGGED};
    if (!ozni_sema_find_from(s, file, an->text, &afile, &anode) || nd(s, afile, anode)->kind != OZNI_N_Axis) {
      continue;
    }
    st->file = afile;
    st->node = anode;
    ozni_str kind = S(s, nd(s, afile, anode)->text2);
    st->kind = str_is(kind, "ordered") ? AX_ORDERED
               : str_is(kind, "set")   ? AX_SET
               : str_is(kind, "level") ? AX_LEVEL
                                       : AX_TAGGED;
    if (st->kind == AX_SET) {
      st->set = ozni_table_new(s->c->arena, sizeof(set_item));
      if (st->set != nullptr && str_is(S(s, an->text), LANG(surface))) {
        initial_soil(s, file, node, st);
      }
    } else {
      for (ozni_index val = nd(s, afile, anode)->first; val != 0; val = nd(s, afile, val)->next) {
        if (nd(s, afile, val)->kind == OZNI_N_Value) {
          st->value = nd(s, afile, val)->text;
          break;
        }
      }
    }
    if (init_rec != 0 && nd(s, file, init_rec)->kind == OZNI_N_Record) {
      for (ozni_index e = nd(s, file, init_rec)->first; e != 0; e = nd(s, file, e)->next) {
        const ozni_node *en = nd(s, file, e);
        if (en->text == an->text && en->first != 0 && nd(s, file, en->first)->kind == OZNI_N_Name &&
            ozni_key_first(s->pr, file, nd(s, file, init_rec)->first, e)) {
          st->value = nd(s, file, en->first)->text;
        }
      }
    }
    f->naxes++;
  }
}

bool ozni_sema_copy_axes(sema *s, food *f, const food *src) {
  f->axes = ozni_arena_alloc(s->c->arena, (src->naxes + 1) * sizeof *f->axes);
  if (f->axes == nullptr) {
    s->c->oom = true;
    f->naxes = 0;
    return false;
  }
  for (uint32_t k = 0; k < src->naxes; k++) {
    f->axes[k] = src->axes[k];
    if (src->axes[k].set != nullptr) {
      f->axes[k].set = ozni_table_new(s->c->arena, sizeof(set_item));
      for (ozni_index i = 0; f->axes[k].set != nullptr && i < ozni_table_count(src->axes[k].set); i++) {
        if (!ozni_table_push(f->axes[k].set, ozni_table_get(src->axes[k].set, i), nullptr)) {
          s->c->oom = true;
        }
      }
    }
  }
  return true;
}

ozni_index ozni_sema_initial_value(const sema *s, const axis_state *st) {
  if (st->file == NONE) {
    return 0;
  }
  for (ozni_index val = nd(s, st->file, st->node)->first; val != 0; val = nd(s, st->file, val)->next) {
    if (nd(s, st->file, val)->kind == OZNI_N_Value) {
      return nd(s, st->file, val)->text;
    }
  }
  return 0;
}

int ozni_sema_axis_value_index(const sema *s, const axis_state *st, ozni_index name) {
  if (st->file == NONE) {
    return -1;
  }
  int k = 0;
  for (ozni_index val = nd(s, st->file, st->node)->first; val != 0; val = nd(s, st->file, val)->next) {
    if (nd(s, st->file, val)->kind != OZNI_N_Value) {
      continue;
    }
    if (nd(s, st->file, val)->text == name) {
      return k;
    }
    k++;
  }
  return -1;
}

static ozni_index axis_value_node(const sema *s, const axis_state *st, ozni_index name) {
  for (ozni_index val = st->file != NONE ? nd(s, st->file, st->node)->first : 0; val != 0;
       val = nd(s, st->file, val)->next) {
    if (nd(s, st->file, val)->kind == OZNI_N_Value && nd(s, st->file, val)->text == name) {
      return val;
    }
  }
  return 0;
}

bool ozni_sema_find_axis(sema *s, ozni_index file, ozni_index name, ozni_index *xf, ozni_index *xn) {
  if (ozni_sema_find_from(s, file, name, xf, xn) && nd(s, *xf, *xn)->kind == OZNI_N_Axis) {
    return true;
  }
  ozni_index saved = s->eval.mod;
  s->eval.mod = s->pr->prelude;
  bool found = s->eval.mod != NONE && ozni_sema_find_def(s, name, xf, xn) && nd(s, *xf, *xn)->kind == OZNI_N_Axis;
  s->eval.mod = saved;
  return found;
}

static bool finer_enum(sema *s, const axis_state *st, ozni_index val, ozni_index *efile, ozni_index *enode) {
  ozni_index vn = axis_value_node(s, st, val);
  if (vn == 0) {
    return false;
  }
  ozni_index param = nd(s, st->file, vn)->first;
  if (param == 0 || nd(s, st->file, param)->kind != OZNI_N_Param || nd(s, st->file, param)->first == 0) {
    return false;
  }
  const ozni_node *pt = nd(s, st->file, nd(s, st->file, param)->first);
  ozni_index saved = s->eval.mod;
  for (ozni_index mi = 0; mi < ozni_table_count(s->pr->modules); mi++) {
    if (mod_at(s, mi)->file == st->file) {
      s->eval.mod = mi;
    }
  }
  bool ok = pt->kind == OZNI_N_TypeRef && ozni_sema_find_def(s, pt->text, efile, enode) &&
            nd(s, *efile, *enode)->kind == OZNI_N_Enum;
  s->eval.mod = saved;
  if (!ok) {
    return false;
  }
  for (ozni_index c = nd(s, *efile, *enode)->first; c != 0; c = nd(s, *efile, c)->next) {
    if (nd(s, *efile, c)->kind == OZNI_N_Finer) {
      return true;
    }
  }
  return false;
}

static bool finer_reach(const sema *s, ozni_index efile, ozni_index enode, ozni_index from, ozni_index to) {
  uint32_t targets = 0, nt = 0, ns = 0;
  for (ozni_index c = nd(s, efile, enode)->first; c != 0; c = nd(s, efile, c)->next) {
    for (ozni_index x = nd(s, efile, c)->kind == OZNI_N_Finer ? nd(s, efile, c)->first : 0; x != 0;
         x = nd(s, efile, x)->next) {
      targets++;
    }
  }
  ozni_index *todo = ozni_arena_alloc(s->c->arena, (targets + 1) * sizeof *todo);
  ozni_index *seen = ozni_arena_alloc(s->c->arena, (targets + 1) * sizeof *seen);
  if (todo == nullptr || seen == nullptr) {
    s->c->oom = true;
    return false;
  }
  todo[nt++] = from;
  while (nt > 0) {
    ozni_index cur = todo[--nt];
    for (ozni_index c = nd(s, efile, enode)->first; c != 0; c = nd(s, efile, c)->next) {
      const ozni_node *fn = nd(s, efile, c);
      if (fn->kind != OZNI_N_Finer || fn->text != cur) {
        continue;
      }
      for (ozni_index x = fn->first; x != 0; x = nd(s, efile, x)->next) {
        ozni_index target = nd(s, efile, x)->text;
        if (target == to) {
          return true;
        }
        bool dup = false;
        for (uint32_t k = 0; k < ns; k++) {
          dup = dup || seen[k] == target;
        }
        if (!dup) {
          seen[ns++] = target;
          todo[nt++] = target;
        }
      }
    }
  }
  return false;
}

static bool cand_has(sema *s, const cand *c, ozni_index name) {
  if (c->type == name || c->part == name) {
    return true;
  }
  if (c->pnode != 0 && ozni_sema_part_is(s, c->file, c->node, c->pfile, c->pnode, name, 0)) {
    return true;
  }
  return c->file != NONE && ozni_sema_decl_has_trait(s, c->file, c->node, name, 0);
}

bool ozni_sema_food_has(sema *s, const food *f, ozni_index name) {
  if (str_is(S(s, name), LANG(RawEdible))) {
    return ozni_sema_min_doneness(s, f) == 0;
  }
  for (ozni_index k = 0; f->derived != nullptr && k < ozni_table_count(f->derived); k++) {
    if (*(const ozni_index *)ozni_table_get(f->derived, k) == name) {
      return true;
    }
  }
  if (f->type == name) {
    return true;
  }
  if (f->ncands == 0) {
    cand c = self_cand(f);
    return cand_has(s, &c, name);
  }
  bool any = false, all = true;
  for (uint32_t k = 0; k < f->ncands; k++) {
    bool h = cand_has(s, &f->cands[k], name);
    any = any || h;
    all = all && h;
  }
  return str_is(S(s, name), LANG(Hazard)) ? any : all;
}

static bool type_matches(sema *s, const food *f, ozni_index name) {
  if (f->type == name) {
    return true;
  }
  if (f->ncands > 0) {
    bool all = true;
    for (uint32_t k = 0; k < f->ncands; k++) {
      all = all && f->cands[k].type == name;
    }
    if (all) {
      return true;
    }
  }
  ozni_index tf, tn;
  if (!ozni_sema_find_def(s, name, &tf, &tn) || nd(s, tf, tn)->kind != OZNI_N_Trait) {
    return false;
  }
  for (uint32_t i = 0; i < leaves(f); i++) {
    if (!ozni_sema_food_has(s, leaf(f, i), name)) {
      return false;
    }
  }
  return true;
}

static void put_value_arg(sema *s, ozni_buf *b, const value_arg *arg, uint32_t pos) {
  if (arg->slot != pos && arg->name != 0) {
    ozni_str name = S(s, arg->name);
    ozni_buf_put(b, name.p, name.len);
    ozni_buf_puts(b, ": ");
  }
  ozni_sema_put_value(s, b, &arg->v);
}

void ozni_sema_put_value_args(sema *s, ozni_buf *b, const value_args *args) {
  if (args == nullptr) {
    return;
  }
  ozni_buf_puts(b, "(");
  for (uint32_t pos = 0; pos < args->n; pos++) {
    ozni_buf_puts(b, pos == 0 ? "" : ", ");
    put_value_arg(s, b, &args->at[pos], pos);
  }
  ozni_buf_puts(b, ")");
}

static ozni_index args_style(const value_args *args) {
  if (args == nullptr || args->n == 0 || args->at[0].v.kind != V_ENUM) {
    return 0;
  }
  return args->at[0].v.name;
}

static const value_arg *args_size(const value_args *args) {
  for (uint32_t pos = 0; args != nullptr && pos < args->n; pos++) {
    if (args->at[pos].v.kind == V_QTY) {
      return &args->at[pos];
    }
  }
  return nullptr;
}

typedef struct written_arg {
  ozni_index name;
  ozni_index at;
  ozni_index value;
  ozni_index op;
} written_arg;

static bool comparison(ozni_str op) {
  return str_is(op, "<") || str_is(op, "<=") || str_is(op, ">") || str_is(op, ">=");
}

static written_arg read_arg(const sema *s, ozni_index file, ozni_index arg) {
  const ozni_node *n = nd(s, file, arg);
  if (n->kind == OZNI_N_NamedArg) {
    return (written_arg){n->text, arg, n->first, 0};
  }
  if (n->kind == OZNI_N_Binary && comparison(S(s, n->text)) && n->first != 0 &&
      nd(s, file, n->first)->kind == OZNI_N_Name) {
    return (written_arg){nd(s, file, n->first)->text, n->first, nd(s, file, n->first)->next, n->text};
  }
  return (written_arg){0, 0, arg, 0};
}

static ozni_index decl_param(const sema *s, ozni_index xfile, ozni_index vdecl, const written_arg *w, uint32_t pos,
                             uint32_t *slot) {
  uint32_t k = 0;
  for (ozni_index p = vdecl != 0 ? nd(s, xfile, vdecl)->first : 0; p != 0; p = nd(s, xfile, p)->next) {
    if (nd(s, xfile, p)->kind != OZNI_N_Param) {
      continue;
    }
    if (w->name != 0 ? nd(s, xfile, p)->text == w->name : k == pos) {
      *slot = k;
      return p;
    }
    k++;
  }
  return 0;
}

static bool enum_slot(sema *s, ozni_index xfile, ozni_index param, ozni_index *ef, ozni_index *en) {
  ozni_index ptype = field_type_node(s, xfile, param);
  return ptype != 0 && nd(s, xfile, ptype)->kind == OZNI_N_TypeRef &&
         ozni_sema_find_from(s, xfile, nd(s, xfile, ptype)->text, ef, en) && nd(s, *ef, *en)->kind == OZNI_N_Enum;
}

static bool food_slot(sema *s, ozni_index xfile, ozni_index param) {
  ozni_index ptype = field_type_node(s, xfile, param);
  return ptype != 0 && nd(s, xfile, ptype)->kind == OZNI_N_TypeRef &&
         str_is(S(s, nd(s, xfile, ptype)->text), LANG(Food));
}

static const value_arg *arg_named(const value_args *have, ozni_index name) {
  for (uint32_t k = 0; have != nullptr && k < have->n; k++) {
    if (have->at[k].name == name) {
      return &have->at[k];
    }
  }
  return nullptr;
}

static match_verdict both(match_verdict a, match_verdict b) { return a < b ? a : b; }

static match_verdict either(match_verdict a, match_verdict b) { return a > b ? a : b; }

static match_verdict verdict_of(bool all, bool none) {
  return all ? MATCH_HOLDS : none ? MATCH_FAILS : MATCH_SOME;
}

static match_verdict within(ozni_ival have, ozni_ival want, ozni_str op) {
  bool strict = op.len == 1;
  if (str_is(op, ">=") || str_is(op, ">")) {
    int all = ozni_rat_cmp(have.lo, want.lo), none = ozni_rat_cmp(have.hi, want.lo);
    return verdict_of(strict ? all > 0 : all >= 0, strict ? none <= 0 : none < 0);
  }
  if (str_is(op, "<=") || str_is(op, "<")) {
    int all = ozni_rat_cmp(have.hi, want.hi), none = ozni_rat_cmp(have.lo, want.hi);
    return verdict_of(strict ? all < 0 : all <= 0, strict ? none >= 0 : none > 0);
  }
  return verdict_of(ozni_rat_cmp(want.lo, have.lo) <= 0 && ozni_rat_cmp(have.hi, want.hi) <= 0,
                    ozni_rat_cmp(have.hi, want.lo) < 0 || ozni_rat_cmp(have.lo, want.hi) > 0);
}

static value slot_quantity(sema *s, ozni_index file, ozni_index vnode) {
  const ozni_node *vn = nd(s, file, vnode);
  ozni_index df, dn;
  if (vn->kind == OZNI_N_Name && ozni_sema_find_from(s, file, vn->text, &df, &dn) &&
      nd(s, df, dn)->kind == OZNI_N_Property && nd(s, df, dn)->first != 0) {
    file = df;
    vnode = nd(s, df, dn)->first;
  }
  s->eval.quiet++;
  value v = ozni_sema_eval_in(s, file, vnode, nullptr, nullptr, 0, nullptr);
  s->eval.quiet--;
  return v;
}

static match_verdict food_verdict(sema *s, const value_arg *got, ozni_index want) {
  if (got == nullptr || got->v.kind != V_ENUM) {
    return MATCH_SOME;
  }
  ozni_index df, dn;
  return verdict_of(got->v.name == want || (ozni_sema_find_def(s, got->v.name, &df, &dn) &&
                                            ozni_sema_decl_has_trait(s, df, dn, want, 0)),
                    true);
}

static match_verdict arg_verdict(sema *s, const value_arg *got, ozni_index afile, const written_arg *w,
                                 bool enumerated) {
  const ozni_node *vn = nd(s, afile, w->value);
  bool unknown = got == nullptr || got->v.kind == V_UNKNOWN || (got->v.kind == V_QTY && !got->v.q.known);
  if (vn->kind == OZNI_N_Name && enumerated) {
    if (w->op != 0) {
      return MATCH_HOLDS;
    }
    return unknown ? MATCH_SOME : verdict_of(got->v.kind == V_ENUM && got->v.name == vn->text, true);
  }
  value want = slot_quantity(s, afile, w->value);
  if (want.kind != V_QTY || !want.q.known) {
    return MATCH_HOLDS;
  }
  if (unknown) {
    return MATCH_SOME;
  }
  if (got->v.kind != V_QTY) {
    return MATCH_FAILS;
  }
  if (memcmp(want.q.d.e, got->v.q.d.e, sizeof want.q.d.e) != 0) {
    return MATCH_HOLDS;
  }
  return within(got->v.q.v, want.q.v, w->op != 0 ? S(s, w->op) : (ozni_str){":", 1});
}

static match_verdict value_args_match(sema *s, const value_args *have, const axis_state *st, ozni_index afile,
                                      const ozni_node *v) {
  if (v->kind != OZNI_N_Call || v->first == 0) {
    return MATCH_HOLDS;
  }
  ozni_index vdecl = axis_value_node(s, st, nd(s, afile, v->first)->text);
  match_verdict all = MATCH_HOLDS;
  uint32_t pos = 0;
  uint64_t seen = 0;
  for (ozni_index arg = nd(s, afile, v->first)->next; arg != 0 && all != MATCH_FAILS;
       arg = nd(s, afile, arg)->next, pos++) {
    written_arg w = read_arg(s, afile, arg);
    uint32_t slot;
    ozni_index param = decl_param(s, st->file, vdecl, &w, pos, &slot);
    if (param == 0 || w.value == 0 || slot >= 64 || (seen >> slot & 1) != 0) {
      continue;
    }
    seen |= (uint64_t)1 << slot;
    const ozni_node *vn = nd(s, afile, w.value);
    const value_arg *got = arg_named(have, nd(s, st->file, param)->text);
    ozni_index ef, en;
    bool enumerated = enum_slot(s, st->file, param, &ef, &en);
    if (food_slot(s, st->file, param)) {
      all = both(all, vn->kind == OZNI_N_Name && w.op == 0 && ozni_sema_find_from(s, afile, vn->text, &ef, &en)
                          ? food_verdict(s, got, vn->text)
                          : MATCH_HOLDS);
    } else if (vn->kind != OZNI_N_Name || !enumerated || ozni_sema_enum_has(s, ef, en, vn->text)) {
      all = both(all, arg_verdict(s, got, afile, &w, enumerated));
    }
  }
  return all;
}

static bool same_value(const value *a, const value *b) {
  if (a->kind != b->kind) {
    return false;
  }
  if (a->kind == V_ENUM) {
    return a->name == b->name;
  }
  if (a->kind == V_QTY) {
    return a->q.known == b->q.known && memcmp(a->q.d.e, b->q.d.e, sizeof a->q.d.e) == 0 &&
           (!a->q.known || (ozni_rat_cmp(a->q.v.lo, b->q.v.lo) == 0 && ozni_rat_cmp(a->q.v.hi, b->q.v.hi) == 0));
  }
  return a->kind == V_UNKNOWN;
}

static bool same_args(const value_args *a, const value_args *b) {
  uint32_t na = a != nullptr ? a->n : 0, nb = b != nullptr ? b->n : 0;
  if (na != nb) {
    return false;
  }
  for (uint32_t k = 0; k < na; k++) {
    if (a->at[k].slot != b->at[k].slot || !same_value(&a->at[k].v, &b->at[k].v)) {
      return false;
    }
  }
  return true;
}

static match_verdict satisfies_alt(sema *s, const food *whole, const food *f, ozni_index afile, ozni_index alt,
                                   unsigned mode) {
  match_verdict all = MATCH_HOLDS;
  for (ozni_index a = nd(s, afile, alt)->first; a != 0 && all != MATCH_FAILS; a = nd(s, afile, a)->next) {
    const ozni_node *an = nd(s, afile, a);
    if (an->kind == OZNI_N_ContainsArg) {
      if ((mode & MATCH_NO_CONTAINS) == 0) {
        all = both(all, ozni_sema_contains_ok(s, whole, afile, a));
      }
      continue;
    }
    if (an->kind == OZNI_N_BareArg) {
      all = both(all, verdict_of(ozni_sema_food_has(s, f, an->text), true));
      continue;
    }
    const axis_state *st = nullptr;
    for (uint32_t k = 0; k < f->naxes; k++) {
      if (f->axes[k].axis == an->text) {
        st = &f->axes[k];
      }
    }
    ozni_str op = S(s, an->text2);
    if ((st == nullptr && (str_is(op, "!=") || str_is(op, "lacks"))) ||
        (st != nullptr && st->kind != AX_SET && (str_is(op, "has") || str_is(op, "lacks")))) {
      continue;
    }
    if (st == nullptr || an->first == 0) {
      return MATCH_FAILS;
    }
    const ozni_node *v = nd(s, afile, an->first);
    ozni_index want = v->kind == OZNI_N_Call && v->first != 0 ? nd(s, afile, v->first)->text : v->text;
    if (str_is(op, "!=")) {
      bool found = st->kind != AX_SET && st->value == want;
      for (ozni_index i = 0; st->kind == AX_SET && st->set != nullptr && i < ozni_table_count(st->set); i++) {
        found = found || ((const set_item *)ozni_table_get(st->set, i))->item == want;
      }
      all = both(all, verdict_of(!found, true));
    } else if (str_is(op, "has") || str_is(op, "lacks")) {
      match_verdict found = MATCH_FAILS;
      for (ozni_index i = 0; st->set != nullptr && i < ozni_table_count(st->set); i++) {
        const set_item *it = ozni_table_get(st->set, i);
        if (it->item == want) {
          found = either(found, value_args_match(s, it->args, st, afile, v));
        }
      }
      all = both(all, str_is(op, "has") ? found : (match_verdict)(MATCH_HOLDS - found));
    } else if (str_is(op, ":")) {
      bool same = st->kind != AX_SET && st->value == want;
      all = both(all, same ? value_args_match(s, st->args, st, afile, v) : MATCH_FAILS);
    } else {
      int cur = ozni_sema_axis_value_index(s, st, st->value), w = ozni_sema_axis_value_index(s, st, want);
      all = both(all, verdict_of(cur >= 0 && w >= 0 && (str_is(op, ">=") ? cur >= w : cur <= w), true));
    }
  }
  return all;
}

static match_verdict allergen_alts(sema *s, const food *f, ozni_index afile, ozni_index type) {
  for (ozni_index ta = nd(s, afile, type)->first; ta != 0; ta = nd(s, afile, ta)->next) {
    if (nd(s, afile, ta)->kind != OZNI_N_TypeArgs) {
      continue;
    }
    for (ozni_index alt = nd(s, afile, ta)->first; alt != 0; alt = nd(s, afile, alt)->next) {
      bool all = true;
      for (ozni_index a = nd(s, afile, alt)->first; all && a != 0; a = nd(s, afile, a)->next) {
        const ozni_node *an = nd(s, afile, a);
        ozni_index kind = an->kind == OZNI_N_BareArg                     ? an->text
                          : an->kind == OZNI_N_StateArg && an->first != 0 ? nd(s, afile, an->first)->text
                                                                          : 0;
        all = kind != 0 && ozni_sema_food_allergen(s, f, kind);
      }
      if (all) {
        return MATCH_HOLDS;
      }
    }
    return MATCH_FAILS;
  }
  return verdict_of(ozni_sema_food_allergen(s, f, 0), true);
}

static match_verdict alts_ok(sema *s, const food *whole, const food *f, ozni_index afile, ozni_index type,
                             unsigned mode) {
  for (ozni_index ta = nd(s, afile, type)->first; ta != 0; ta = nd(s, afile, ta)->next) {
    if (nd(s, afile, ta)->kind != OZNI_N_TypeArgs) {
      continue;
    }
    match_verdict all = MATCH_HOLDS;
    for (uint32_t i = 0; i < leaves(f) && all != MATCH_FAILS; i++) {
      match_verdict one = leaf(f, i)->file == NONE ? MATCH_HOLDS : MATCH_FAILS;
      for (ozni_index alt = nd(s, afile, ta)->first; alt != 0 && one != MATCH_HOLDS; alt = nd(s, afile, alt)->next) {
        one = either(one, satisfies_alt(s, whole, leaf(f, i), afile, alt, mode));
      }
      all = both(all, one);
    }
    return all;
  }
  return MATCH_HOLDS;
}

static match_verdict type_fits(sema *s, const food *f, ozni_index afile, ozni_index type, uint32_t depth) {
  const ozni_node *t = nd(s, afile, type);
  ozni_index df, dn;
  bool defined = ozni_sema_find_from(s, afile, t->text, &df, &dn);
  if ((!defined && str_is(S(s, t->text), LANG(Food))) || type_matches(s, f, t->text)) {
    return MATCH_HOLDS;
  }
  if (defined && nd(s, df, dn)->kind == OZNI_N_Alias && depth >= OZNI_LV_aliasDepth) {
    ozni_limit_hit(s->c, OZNI_LI_aliasDepth);
  }
  ozni_index ty = defined && nd(s, df, dn)->kind == OZNI_N_Alias && depth < OZNI_LV_aliasDepth ? nd(s, df, dn)->first : 0;
  while (ty != 0 && nd(s, df, ty)->kind == OZNI_N_Annotation) {
    ty = nd(s, df, ty)->next;
  }
  bool is_union = ty != 0 && nd(s, df, ty)->kind == OZNI_N_UnionType;
  match_verdict fits = MATCH_FAILS;
  for (ozni_index m = is_union ? nd(s, df, ty)->first : ty; m != 0 && fits != MATCH_HOLDS;
       m = is_union ? nd(s, df, m)->next : 0) {
    if (nd(s, df, m)->kind == OZNI_N_TypeRef) {
      fits = either(fits, ozni_sema_matches(s, f, f, df, m, 0, depth + 1));
    }
  }
  return fits;
}

match_verdict ozni_sema_matches(sema *s, const food *whole, const food *f, ozni_index afile, ozni_index type,
                                unsigned mode, uint32_t depth) {
  const ozni_node *t = nd(s, afile, type);
  if ((mode & MATCH_NO_TYPE) != 0) {
    return alts_ok(s, whole, f, afile, type, mode);
  }
  if ((mode & MATCH_NAME) != 0) {
    return type_fits(s, whole, afile, type, depth);
  }
  if (t->kind != OZNI_N_TypeRef) {
    return MATCH_HOLDS;
  }
  if ((mode & MATCH_RESULT) != 0 && ozni_sema_allergen_req(s, afile, type)) {
    return allergen_alts(s, whole, afile, type);
  }
  match_verdict kind = MATCH_HOLDS;
  if ((mode & MATCH_RESULT) != 0) {
    ozni_index df, dn;
    if (ozni_sema_find_from(s, afile, t->text, &df, &dn)) {
      kind = nd(s, df, dn)->kind == OZNI_N_Alias ? type_fits(s, whole, afile, type, depth)
                                                  : verdict_of(type_matches(s, whole, t->text), true);
    }
  } else {
    kind = type_fits(s, whole, afile, type, depth);
    if (kind != MATCH_HOLDS && composite(whole)) {
      match_verdict parts = MATCH_HOLDS;
      for (uint32_t i = 0; i < leaves(f); i++) {
        if (leaf(f, i)->file != NONE) {
          parts = both(parts, type_fits(s, leaf(f, i), afile, type, depth));
        }
      }
      kind = either(kind, parts);
    }
  }
  return kind == MATCH_FAILS ? MATCH_FAILS : both(kind, alts_ok(s, whole, f, afile, type, mode));
}

match_verdict ozni_sema_contains_ok(sema *s, const food *f, ozni_index afile, ozni_index cnode) {
  ozni_index type = nd(s, afile, cnode)->first;
  if (type == 0) {
    return MATCH_HOLDS;
  }
  ozni_index name = nd(s, afile, type)->text, df, dn;
  if (!ozni_sema_find_from(s, afile, name, &df, &dn)) {
    return MATCH_HOLDS;
  }
  match_verdict all = MATCH_FAILS;
  bool any = false;
  for (ozni_index i = 0; f->comps != nullptr && i < ozni_table_count(f->comps); i++) {
    const food *c = *(food *const *)ozni_table_get(f->comps, i);
    if (!type_matches(s, c, name)) {
      continue;
    }
    all = any ? both(all, ozni_sema_matches(s, c, c, afile, type, MATCH_NO_TYPE, 0))
              : ozni_sema_matches(s, c, c, afile, type, MATCH_NO_TYPE, 0);
    any = true;
  }
  return all;
}

typedef struct {
  ozni_index from[8];
  ozni_index to[8];
  uint32_t n;
} coarser_said;

static void say_coarser(sema *s, coarser_said *said, ozni_index from, ozni_index to, ozni_index cfile,
                        const ozni_node *call) {
  for (uint32_t k = 0; k < said->n; k++) {
    if (said->from[k] == from && said->to[k] == to) {
      return;
    }
  }
  if (said->n < 8) {
    said->from[said->n] = from;
    said->to[said->n++] = to;
  }
  ozni_str args[2] = {S(s, from), S(s, to)};
  diag_node(s, OZNI_D_TYP_cutCoarser, cfile, call, args, 2);
}

static const value_args *effect_args(sema *s, const axis_state *st, ozni_index afile, const ozni_node *v,
                                     const value *params, const ozni_index *pnames, const bool *set, uint32_t np) {
  uint32_t n = 0;
  for (ozni_index arg = nd(s, afile, v->first)->next; arg != 0; arg = nd(s, afile, arg)->next) {
    n++;
  }
  if (n == 0) {
    return nullptr;
  }
  value_args *list = ozni_arena_alloc(s->c->arena, sizeof *list);
  value_arg *at = ozni_arena_alloc(s->c->arena, (n + 1) * sizeof *at);
  if (list == nullptr || at == nullptr) {
    s->c->oom = true;
    return nullptr;
  }
  ozni_index vdecl = axis_value_node(s, st, nd(s, afile, v->first)->text);
  uint32_t pos = 0, kept = 0;
  for (ozni_index arg = nd(s, afile, v->first)->next; arg != 0; arg = nd(s, afile, arg)->next, pos++) {
    written_arg w = read_arg(s, afile, arg);
    uint32_t slot = pos;
    ozni_index param = decl_param(s, st->file, vdecl, &w, pos, &slot);
    if ((vdecl != 0 && param == 0) || w.value == 0) {
      continue;
    }
    value_arg one = {.name = param != 0 ? nd(s, st->file, param)->text : 0, .slot = slot};
    const ozni_node *vn = nd(s, afile, w.value);
    if (vn->kind == OZNI_N_Name) {
      one.v = (value){.kind = V_ENUM, .name = vn->text};
      for (uint32_t k = 0; k < np; k++) {
        if (pnames[k] == vn->text) {
          one.v = params[k];
          one.given = set != nullptr && set[k];
        }
      }
      if (one.v.kind == V_FOOD && param != 0 && food_slot(s, st->file, param)) {
        one.v = one.v.f != nullptr && one.v.f->type != 0 ? (value){.kind = V_ENUM, .name = one.v.f->type} : unknown();
      }
    } else {
      s->eval.quiet++;
      one.v = ozni_sema_eval_in(s, afile, w.value, params, pnames, np, nullptr);
      s->eval.quiet--;
      one.given = true;
    }
    uint32_t k = kept;
    bool twice = false;
    for (uint32_t j = 0; j < kept; j++) {
      twice = twice || at[j].slot == slot;
    }
    if (twice) {
      continue;
    }
    while (k > 0 && at[k - 1].slot > slot) {
      at[k] = at[k - 1];
      k--;
    }
    at[k] = one;
    kept++;
  }
  if (kept == 0) {
    return nullptr;
  }
  *list = (value_args){.at = at, .n = kept};
  return list;
}

static bool args_within(const value_args *have, const value_args *want) {
  for (uint32_t k = 0; want != nullptr && k < want->n; k++) {
    bool found = false;
    for (uint32_t j = 0; have != nullptr && j < have->n; j++) {
      found = found || (have->at[j].slot == want->at[k].slot && same_value(&have->at[j].v, &want->at[k].v));
    }
    if (!found) {
      return false;
    }
  }
  return true;
}

static void leaf_effects(sema *s, food *f, ozni_index afile, ozni_index output_type, const value *params,
                         const ozni_index *pnames, const bool *set, uint32_t np, ozni_index cfile,
                         const ozni_node *call, coarser_said *said) {
  const ozni_node *t = nd(s, afile, output_type);
  for (ozni_index ta = t->first; ta != 0; ta = nd(s, afile, ta)->next) {
    if (nd(s, afile, ta)->kind != OZNI_N_TypeArgs) {
      continue;
    }
    ozni_index alt = nd(s, afile, ta)->first;
    for (ozni_index a = alt != 0 ? nd(s, afile, alt)->first : 0; a != 0; a = nd(s, afile, a)->next) {
      const ozni_node *an = nd(s, afile, a);
      if (an->kind != OZNI_N_StateArg || an->first == 0 || !ozni_key_first(s->pr, afile, nd(s, afile, alt)->first, a)) {
        continue;
      }
      axis_state *st = nullptr;
      for (uint32_t k = 0; k < f->naxes; k++) {
        if (f->axes[k].axis == an->text) {
          st = &f->axes[k];
        }
      }
      if (st == nullptr) {
        continue;
      }
      const ozni_node *v = nd(s, afile, an->first);
      ozni_index name = 0;
      const value_args *args = nullptr;
      if (v->kind == OZNI_N_Name) {
        name = v->text;
        for (uint32_t k = 0; k < np; k++) {
          if (pnames[k] == v->text) {
            name = params[k].kind == V_ENUM ? params[k].name : 0;
          }
        }
      } else if (v->kind == OZNI_N_Call && v->first != 0) {
        name = nd(s, afile, v->first)->text;
        args = effect_args(s, st, afile, v, params, pnames, set, np);
      }
      if (name == 0) {
        continue;
      }
      ozni_str op = S(s, an->text2);
      if (st->kind == AX_SET && str_is(op, "has")) {
        bool updated = false;
        for (ozni_index i = 0; st->set != nullptr && i < ozni_table_count(st->set); i++) {
          set_item *it = ozni_table_at(st->set, i);
          if (it->item == name && same_args(it->args, args)) {
            it->args = args;
            updated = true;
          }
        }
        set_item it = {name, args};
        if (!updated && st->set != nullptr && !ozni_table_push(st->set, &it, nullptr)) {
          s->c->oom = true;
        }
      } else if (st->kind == AX_SET && str_is(op, "lacks")) {
        ozni_index kept = 0;
        for (ozni_index i = 0; st->set != nullptr && i < ozni_table_count(st->set); i++) {
          set_item it = *(const set_item *)ozni_table_get(st->set, i);
          if (it.item != name || !args_within(it.args, args)) {
            *(set_item *)ozni_table_at(st->set, kept++) = it;
          }
        }
        if (st->set != nullptr) {
          ozni_table_truncate(st->set, kept);
        }
      } else if (st->kind == AX_ORDERED && str_is(op, ":")) {
        int cur = -1, want = -1, k = 0;
        for (ozni_index val = nd(s, st->file, st->node)->first; val != 0; val = nd(s, st->file, val)->next) {
          if (nd(s, st->file, val)->kind != OZNI_N_Value) {
            continue;
          }
          if (nd(s, st->file, val)->text == st->value) {
            cur = k;
          }
          if (nd(s, st->file, val)->text == name) {
            want = k;
          }
          k++;
        }
        if (want >= cur) {
          st->value = name;
        }
      } else if (str_is(op, ":")) {
        ozni_index efile, enode;
        ozni_index style = args_style(args), had = args_style(st->args);
        if (finer_enum(s, st, name, &efile, &enode) && style != 0) {
          int cur = ozni_sema_axis_value_index(s, st, st->value), want = ozni_sema_axis_value_index(s, st, name);
          if (st->value == name && had != 0 && !finer_reach(s, efile, enode, had, style)) {
            say_coarser(s, said, had, style, cfile, call);
          } else if (cur > want && want >= 0) {
            say_coarser(s, said, st->value, style, cfile, call);
          }
        }
        ozni_sema_check_whole_size(s, f, st, args, cfile, call);
        st->value = name;
        st->args = args;
      }
    }
  }
}

void ozni_sema_apply_effects(sema *s, food *f, ozni_index afile, ozni_index output_type, const value *params,
                             const ozni_index *pnames, const bool *set, uint32_t np, ozni_index cfile,
                             const ozni_node *call) {
  coarser_said said = {0};
  for (uint32_t i = 0; i < leaves(f); i++) {
    leaf_effects(s, leaf_of(f, i), afile, output_type, params, pnames, set, np, cfile, call, &said);
  }
}

bool ozni_sema_effects_lost(sema *s, const food *f, ozni_index afile, ozni_index output_type) {
  bool any = false;
  for (ozni_index ta = nd(s, afile, output_type)->first; ta != 0; ta = nd(s, afile, ta)->next) {
    ozni_index alt = nd(s, afile, ta)->kind == OZNI_N_TypeArgs ? nd(s, afile, ta)->first : 0;
    for (ozni_index a = alt != 0 ? nd(s, afile, alt)->first : 0; a != 0; a = nd(s, afile, a)->next) {
      const ozni_node *an = nd(s, afile, a);
      ozni_index xf, xn;
      if (an->kind != OZNI_N_StateArg || an->first == 0 || !ozni_sema_find_axis(s, afile, an->text, &xf, &xn)) {
        continue;
      }
      any = true;
      for (uint32_t i = 0; i < leaves(f); i++) {
        const food *l = leaf(f, i);
        for (uint32_t k = 0; k < l->naxes; k++) {
          if (l->axes[k].axis == an->text) {
            return false;
          }
        }
        if (l->file == NONE) {
          return false;
        }
      }
    }
  }
  return any;
}

bool ozni_sema_effect_values_ok(sema *s, ozni_index afile, ozni_index output, const value *params,
                                const ozni_index *pnames, const ozni_index *argnodes, uint32_t np, ozni_index file,
                                const ozni_node *call) {
  bool ok = true;
  for (ozni_index ta = nd(s, afile, output)->first; ta != 0; ta = nd(s, afile, ta)->next) {
    ozni_index alt = nd(s, afile, ta)->kind == OZNI_N_TypeArgs ? nd(s, afile, ta)->first : 0;
    for (ozni_index a = alt != 0 ? nd(s, afile, alt)->first : 0; a != 0; a = nd(s, afile, a)->next) {
      const ozni_node *an = nd(s, afile, a);
      ozni_index xf, xn;
      if (an->kind != OZNI_N_StateArg || an->first == 0 || nd(s, afile, an->first)->kind != OZNI_N_Name ||
          !ozni_sema_find_axis(s, afile, an->text, &xf, &xn)) {
        continue;
      }
      axis_state st = {.file = xf, .node = xn};
      for (uint32_t k = 0; k < np; k++) {
        if (pnames[k] != nd(s, afile, an->first)->text ||
            (params[k].kind == V_ENUM && axis_value_node(s, &st, params[k].name) != 0)) {
          continue;
        }
        ok = false;
        ozni_buf b = {.a = s->c->allocator};
        ozni_sema_put_value(s, &b, &params[k]);
        if (b.failed) {
          s->c->oom = true;
        } else if (params[k].kind != V_UNKNOWN) {
          ozni_str args[2] = {S(s, an->text), {b.p, (uint32_t)b.len}};
          diag_node(s, OZNI_D_TYP_axisValue, file, argnodes[k] != 0 ? nd(s, file, argnodes[k]) : call, args, 2);
        }
        ozni_buf_discard(&b);
      }
    }
  }
  return ok;
}

static bool fix_candidate(sema *s, ozni_index file, ozni_index node, const food *f, ozni_index afile,
                          ozni_index ptype) {
  const ozni_node *act = nd(s, file, node);
  ozni_index param = 0, output = 0;
  uint32_t required = 0;
  for (ozni_index c = act->first; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *cn = nd(s, file, c);
    if (cn->kind == OZNI_N_Param && field_default(s, file, c) == 0) {
      required++;
      param = c;
    } else if (cn->kind == OZNI_N_Output) {
      output = cn->first;
    }
  }
  ozni_index food_type = required == 1 ? field_type_node(s, file, param) : 0;
  if (food_type == 0 || output == 0 || nd(s, file, food_type)->kind != OZNI_N_TypeRef ||
      ozni_sema_output_param(s, file, node, output) != param ||
      ozni_sema_matches(s, f, f, file, food_type, 0, 0) != MATCH_HOLDS) {
    return false;
  }
  food *trial = ozni_sema_food_copy(s, f);
  if (trial == nullptr) {
    return false;
  }
  s->eval.quiet++;
  ozni_sema_apply_effects(s, trial, file, output, nullptr, nullptr, nullptr, 0, file, act);
  s->eval.quiet--;
  return ozni_sema_matches(s, trial, trial, afile, ptype, 0, 0) == MATCH_HOLDS;
}

static void suggest_fix(sema *s, const food *f, ozni_index afile, ozni_index anode, ozni_index ptype, ozni_str arg) {
  ozni_index order[2] = {s->pr->prelude, s->eval.mod};
  for (int pass = 0; pass < 2; pass++) {
    if (order[pass] == NONE) {
      continue;
    }
    const ozni_module *m = mod_at(s, order[pass]);
    for (ozni_index d = 0; d < ozni_table_count(m->defs); d++) {
      const ozni_def *e = def_at(s, order[pass], d);
      if ((m->file == afile && e->node == anode) || nd(s, m->file, e->node)->kind != OZNI_N_Action ||
          !fix_candidate(s, m->file, e->node, f, afile, ptype)) {
        continue;
      }
      ozni_buf b = {.a = s->c->allocator};
      ozni_str name = S(s, nd(s, m->file, e->node)->text);
      ozni_buf_put(&b, name.p, name.len);
      ozni_buf_puts(&b, "(");
      ozni_buf_put(&b, arg.p, arg.len);
      ozni_buf_puts(&b, ")");
      uint32_t count = ozni_table_count(s->c->diags);
      if (b.failed) {
        s->c->oom = true;
      } else if (count > 0) {
        ((ozni_diag *)ozni_table_at(s->c->diags, count - 1))->fix = ozni_sema_intern(s, b.p, b.len) + 1;
      }
      ozni_buf_discard(&b);
      return;
    }
  }
}

static uint32_t effect_axes(sema *s, ozni_index afile, ozni_index anode, ozni_index pname, ozni_index *axes,
                            uint32_t cap) {
  ozni_index out = 0;
  for (ozni_index c = nd(s, afile, anode)->first; c != 0; c = nd(s, afile, c)->next) {
    out = nd(s, afile, c)->kind == OZNI_N_Output ? nd(s, afile, c)->first : out;
  }
  if (out == 0 || nd(s, afile, out)->kind != OZNI_N_TypeRef || nd(s, afile, out)->text != pname) {
    return 0;
  }
  uint32_t n = 0;
  for (ozni_index ta = nd(s, afile, out)->first; ta != 0; ta = nd(s, afile, ta)->next) {
    for (ozni_index alt = nd(s, afile, ta)->kind == OZNI_N_TypeArgs ? nd(s, afile, ta)->first : 0; alt != 0;
         alt = nd(s, afile, alt)->next) {
      for (ozni_index a = nd(s, afile, alt)->first; a != 0; a = nd(s, afile, a)->next) {
        const ozni_node *an = nd(s, afile, a);
        ozni_str op = an->kind == OZNI_N_StateArg ? S(s, an->text2) : (ozni_str){"", 0};
        ozni_index xf, xn;
        if ((str_is(op, ":") || str_is(op, "has") || str_is(op, "lacks")) &&
            ozni_sema_find_axis(s, afile, an->text, &xf, &xn) && n++ < cap) {
          axes[n - 1] = an->text;
        }
      }
    }
  }
  return n;
}

static bool reached(const food *f, const ozni_index *axes, uint32_t n) {
  if (f->file == NONE) {
    return true;
  }
  for (uint32_t k = 0; k < f->naxes; k++) {
    for (uint32_t j = 0; j < n; j++) {
      if (f->axes[k].axis == axes[j]) {
        return true;
      }
    }
  }
  return false;
}

static bool any_reached(const food *f, const ozni_index *axes, uint32_t n) {
  for (uint32_t i = 0; i < leaves(f); i++) {
    if (reached(leaf(f, i), axes, n)) {
      return true;
    }
  }
  return false;
}

static const food *reached_leaves(sema *s, const food *f, const ozni_index *axes, uint32_t n) {
  food *sub = ozni_arena_alloc(s->c->arena, sizeof *sub);
  ozni_table *comps = ozni_table_new(s->c->arena, sizeof(food *));
  if (sub == nullptr || comps == nullptr) {
    s->c->oom = true;
    return f;
  }
  *sub = *f;
  sub->comps = comps;
  for (uint32_t i = 0; i < leaves(f); i++) {
    const food *l = leaf(f, i);
    if (reached(l, axes, n) && !ozni_table_push(comps, &l, nullptr)) {
      s->c->oom = true;
      return f;
    }
  }
  return sub;
}

bool ozni_sema_check_food_arg(sema *s, const food *whole, const food *pf, ozni_index afile, ozni_index anode,
                              ozni_index ptype, ozni_index pname, ozni_index sfile, const ozni_node *argn) {
  uint32_t naxes = effect_axes(s, afile, anode, pname, nullptr, 0);
  ozni_index *axes = ozni_sema_array(s, naxes, sizeof *axes);
  naxes = axes != nullptr ? effect_axes(s, afile, anode, pname, axes, naxes) : 0;
  if (naxes > 0 && any_reached(whole, axes, naxes)) {
    if (whole != pf && !composite(pf) && !reached(pf, axes, naxes)) {
      return true;
    }
    if (whole == pf && composite(pf)) {
      whole = pf = reached_leaves(s, pf, axes, naxes);
    }
  }
  match_verdict fits =
      ptype == 0 || pf->file == NONE ? MATCH_HOLDS : ozni_sema_matches(s, whole, pf, afile, ptype, 0, 0);
  if (fits == MATCH_HOLDS) {
    return true;
  }
  const ozni_node *act = nd(s, afile, anode);
  ozni_str arg_text = src_text(s, sfile, argn);
  if (fits == MATCH_SOME) {
    ozni_index from = ozni_table_count(s->c->diags);
    ozni_str args[3] = {S(s, act->text), S(s, pname), arg_text};
    diag_node(s, OZNI_D_TYP_stateRequired, sfile, argn, args, 3);
    ozni_sema_possible_since(s, from);
    return true;
  }
  ozni_index failing = 0;
  bool some = false;
  for (uint32_t c = 0; c < pf->ncands; c++) {
    food one = *pf;
    const cand *cd = &pf->cands[c];
    one.type = cd->type;
    one.file = cd->file;
    one.node = cd->node;
    one.part = cd->part;
    one.pfile = cd->pfile;
    one.pnode = cd->pnode;
    one.ncands = 0;
    one.cands = nullptr;
    if (ozni_sema_matches(s, whole == pf ? &one : whole, &one, afile, ptype, 0, 0) != MATCH_FAILS) {
      some = true;
    } else if (failing == 0) {
      failing = cd->part != 0 ? cd->part : cd->type;
    }
  }
  if (some && failing != 0) {
    ozni_str args[4] = {S(s, act->text), S(s, pname), arg_text, S(s, failing)};
    diag_node(s, OZNI_D_TYP_aliasCandidates, sfile, argn, args, 4);
  } else {
    ozni_str args[3] = {S(s, act->text), S(s, pname), arg_text};
    diag_node(s, OZNI_D_TYP_stateRequired, sfile, argn, args, 3);
    if (s->eval.quiet == 0 && s->eval.make_depth == 0) {
      suggest_fix(s, pf, afile, anode, ptype, arg_text);
    }
  }
  return false;
}

const ozni_node *ozni_sema_ordered_output_arg(sema *s, ozni_index afile, ozni_index anode, ozni_index axis) {
  ozni_index output = 0;
  for (ozni_index c = nd(s, afile, anode)->first; c != 0; c = nd(s, afile, c)->next) {
    if (nd(s, afile, c)->kind == OZNI_N_Output) {
      output = nd(s, afile, c)->first;
    }
  }
  if (output == 0 || nd(s, afile, output)->kind != OZNI_N_TypeRef) {
    return nullptr;
  }
  for (ozni_index ta = nd(s, afile, output)->first; ta != 0; ta = nd(s, afile, ta)->next) {
    if (nd(s, afile, ta)->kind != OZNI_N_TypeArgs || nd(s, afile, ta)->first == 0) {
      continue;
    }
    ozni_index alt = nd(s, afile, ta)->first;
    for (ozni_index a = nd(s, afile, alt)->first; a != 0; a = nd(s, afile, a)->next) {
      const ozni_node *an = nd(s, afile, a);
      ozni_index xf, xn;
      if (an->kind != OZNI_N_StateArg || (axis != 0 && an->text != axis) ||
          !ozni_sema_find_from(s, afile, an->text, &xf, &xn) || nd(s, xf, xn)->kind != OZNI_N_Axis ||
          !str_is(S(s, nd(s, xf, xn)->text2), "ordered")) {
        continue;
      }
      return an;
    }
  }
  return nullptr;
}

static bool cue_enum(sema *s, ozni_index ef, ozni_index en) {
  for (ozni_index c = nd(s, ef, en)->first; c != 0; c = nd(s, ef, c)->next) {
    if (nd(s, ef, c)->kind == OZNI_N_Annotation && str_is(S(s, nd(s, ef, c)->text), "cue")) {
      return true;
    }
  }
  return false;
}

static bool is_cue(sema *s, ozni_index name) {
  ozni_index ef, en;
  if (ozni_sema_find_def(s, named(s, LANG(Cue)), &ef, &en) && nd(s, ef, en)->kind == OZNI_N_Enum &&
      ozni_sema_enum_has(s, ef, en, name)) {
    return true;
  }
  for (ozni_index mi = 0; mi < ozni_table_count(s->pr->modules); mi++) {
    const ozni_module *m = mod_at(s, mi);
    for (ozni_index d = 0; m->defs != nullptr && d < ozni_table_count(m->defs); d++) {
      ozni_index node = def_at(s, mi, d)->node;
      const ozni_node *dn = nd(s, m->file, node);
      if (dn->kind == OZNI_N_Enum && cue_enum(s, m->file, node) && ozni_sema_enum_has(s, m->file, node, name) &&
          ozni_sema_find_def(s, dn->text, &ef, &en) && ef == m->file && en == node) {
        return true;
      }
    }
  }
  return false;
}

ozni_est_part ozni_sema_est_part(sema *s, const food *c) {
  ozni_est_part part = {.file = c->comps == nullptr ? c->file : NONE, .node = c->node};
  for (uint32_t k = 0; k < c->naxes; k++) {
    const axis_state *st = &c->axes[k];
    if (str_is(S(s, st->axis), LANG(form)) && str_is(S(s, st->value), LANG_OF(form, pieces))) {
      const value_arg *size = args_size(st->args);
      part.cut = true;
      part.size = size != nullptr ? size->v.q : (ozni_qty){0};
    } else if (str_is(S(s, st->axis), LANG(form)) && str_is(S(s, st->value), LANG_OF(form, whole))) {
      part.whole = true;
    } else if (str_is(S(s, st->axis), LANG(doneness))) {
      part.doneness = true;
      part.heated = ozni_sema_axis_value_index(s, st, st->value) > 0;
    }
    bool temp = st->kind != AX_SET && str_is(S(s, st->axis), LANG_OWNER(temp, boiling));
    int boil = temp ? ozni_sema_axis_value_index(s, st, named(s, LANG_OF(temp, boiling))) : -1;
    int now = boil >= 0 ? ozni_sema_axis_value_index(s, st, st->value) : -1;
    part.hot = part.hot || (now >= 0 && now >= boil);
    part.cold = part.cold || (now >= 0 && now < boil);
  }
  part.liquid = ozni_sema_runny(s, c);
  part.oil = part.liquid && ozni_sema_food_has(s, c, named(s, LANG(Oil)));
  part.solid = !ozni_sema_food_has(s, c, named(s, LANG(Liquid)));
  part.volume.known = ozni_sema_to_volume(s, c, &part.volume, nullptr);
  part.mass.known = part.solid && ozni_sema_to_mass(s, c, &part.mass);
  return part;
}

static ozni_est_part *est_parts(sema *s, const food *in, uint32_t n) {
  ozni_est_part *parts = ozni_arena_alloc(s->c->arena, (n + 1) * sizeof *parts);
  if (parts == nullptr) {
    s->c->oom = true;
    return nullptr;
  }
  for (uint32_t i = 0; i < n; i++) {
    parts[i] = ozni_sema_est_part(s, in->comps != nullptr ? *(food *const *)ozni_table_get(in->comps, i) : in);
  }
  return parts;
}

void ozni_sema_apply_until(sema *s, ozni_index file, const ozni_node *until, const ozni_node *act, ozni_index afile,
                           ozni_index anode, const food *in, food *out, bool has_time, bool timed, until_note *note) {
  const ozni_node *v = until->first != 0 ? nd(s, file, until->first) : nullptr;
  ozni_str text = v != nullptr ? src_text(s, file, v) : (ozni_str){"", 0};
  ozni_str args[2] = {S(s, act->text), text};
  ozni_index axis = 0, want = 0;
  if (v != nullptr && v->kind == OZNI_N_Binary && str_is(S(s, v->text), ">=") && v->first != 0 &&
      nd(s, file, v->first)->kind == OZNI_N_Name && nd(s, file, v->first)->next != 0 &&
      nd(s, file, nd(s, file, v->first)->next)->kind == OZNI_N_Name) {
    axis = nd(s, file, v->first)->text;
    want = nd(s, file, nd(s, file, v->first)->next)->text;
  }
  if (v != nullptr && (v->kind == OZNI_N_Vague || v->kind == OZNI_N_Unstated)) {
    note->attend = true;
    note->unknown = v->kind == OZNI_N_Vague && !timed;
    return;
  }
  if (axis == 0 && v != nullptr && v->kind == OZNI_N_Name && is_cue(s, v->text)) {
    note->attend = true;
    note->axis = 0;
    note->value = v->text;
    note->text = v->text;
    note->unknown = !timed;
    return;
  }
  bool paired = in != nullptr && out != nullptr && leaves(in) == leaves(out) && composite(in) == composite(out);
  bool reached = false;
  for (uint32_t i = 0; paired && axis != 0 && i < leaves(in); i++) {
    const food *ci = leaf(in, i);
    for (uint32_t k = 0; k < ci->naxes; k++) {
      reached = reached || (ci->axes[k].axis == axis && ozni_sema_axis_value_index(s, &ci->axes[k], want) >= 0 &&
                            ozni_sema_axis_value_index(s, &ci->axes[k], ci->axes[k].value) <
                                ozni_sema_axis_value_index(s, &ci->axes[k], want));
    }
  }
  if (!reached || ozni_sema_ordered_output_arg(s, afile, anode, axis) == nullptr) {
    diag_node(s, OZNI_D_TYP_untilTarget, file, v != nullptr ? v : until, args, 2);
    return;
  }
  ozni_index target = 0;
  for (uint32_t i = 0; i < leaves(in); i++) {
    const food *ci = leaf(in, i);
    food *co = leaf_of(out, i);
    for (uint32_t k = 0; k < co->naxes && k < ci->naxes; k++) {
      if (co->axes[k].axis != axis || ci->axes[k].axis != axis) {
        continue;
      }
      bool below = ozni_sema_axis_value_index(s, &ci->axes[k], ci->axes[k].value) <
                   ozni_sema_axis_value_index(s, &ci->axes[k], want);
      co->axes[k].value = below ? want : ci->axes[k].value;
      co->axes[k].args = below ? nullptr : ci->axes[k].args;
      target = target == 0 && below ? ci->type : target;
    }
  }
  note->attend = true;
  note->axis = axis;
  note->value = want;
  note->text = ozni_sema_intern(s, text.p, text.len);
  note->food = target;
  if (!has_time) {
    return;
  }
  uint32_t n = in->comps != nullptr ? ozni_table_count(in->comps) : 1;
  ozni_est_part *parts = est_parts(s, in, n);
  if (parts == nullptr) {
    return;
  }
  ozni_index *types = in->comps != nullptr ? ozni_arena_alloc(s->c->arena, (n + 1) * sizeof *types) : nullptr;
  ozni_est_request *r = in->comps == nullptr || types != nullptr ? ozni_sema_est_request(s, OZNI_EST_UNTIL) : nullptr;
  if (r == nullptr) {
    s->c->oom = true;
    return;
  }
  for (uint32_t i = 0; types != nullptr && i < n; i++) {
    types[i] = (*(food *const *)ozni_table_get(in->comps, i))->type;
  }
  r->action = act->text;
  r->stage = want;
  r->parts = parts;
  r->types = types;
  r->n = n;
  r->timed = timed;
  r->record = ozni_sema_record_on(s, mod_at(s, s->eval.mod));
  note->request = ozni_table_count(s->asks.est_requests);
  note->pending = !timed;
  note->unknown = note->unknown || !timed;
}

void ozni_sema_written_time(sema *s, ozni_index file, const ozni_node *call, const ozni_node *act, const food *in,
                            const food *out, ozni_ival time) {
  if (!s->c->est.on || leaves(in) != leaves(out) || composite(in) != composite(out)) {
    return;
  }
  uint32_t n = leaves(in);
  ozni_est_part *parts = est_parts(s, in, n);
  ozni_index *types = ozni_arena_alloc(s->c->arena, (n + 1) * sizeof *types);
  if (parts == nullptr || types == nullptr) {
    s->c->oom = true;
    return;
  }
  bool any = false;
  for (uint32_t i = 0; i < n; i++) {
    const food *before = leaf(in, i), *after = leaf(out, i);
    types[i] = before->type;
    for (uint32_t k = 0; k < after->naxes && k < before->naxes; k++) {
      const axis_state *was = &before->axes[k], *now = &after->axes[k];
      if (now->axis != was->axis || !str_is(S(s, now->axis), LANG(doneness))) {
        continue;
      }
      if (ozni_sema_axis_value_index(s, was, was->value) < ozni_sema_axis_value_index(s, now, now->value)) {
        parts[i].stage = now->value;
        any = true;
      }
    }
  }
  ozni_est_request *r = any ? ozni_sema_est_request(s, OZNI_EST_WRITTEN) : nullptr;
  if (r == nullptr) {
    s->c->oom = s->c->oom || any;
    return;
  }
  r->file = file;
  r->at = call;
  r->action = act->text;
  r->parts = parts;
  r->types = types;
  r->n = n;
  r->time = time;
}

void ozni_sema_evaporation(sema *s, ozni_index file, const ozni_node *call, const ozni_node *act, const food *in,
                           ozni_index heat, ozni_ival time) {
  if (!s->c->est.on) {
    return;
  }
  uint32_t n = leaves(in);
  ozni_est_part *parts = est_parts(s, in, n);
  ozni_est_request *r = parts != nullptr ? ozni_sema_est_request(s, OZNI_EST_EVAPORATION) : nullptr;
  if (r == nullptr) {
    s->c->oom = true;
    return;
  }
  r->file = file;
  r->at = call;
  r->action = act->text;
  r->heat = heat;
  r->parts = parts;
  r->n = n;
  r->time = time;
}

void ozni_sema_wait(sema *s, ozni_index file, const ozni_node *call, const food *in, food *out, bool known,
                    ozni_ival time) {
  out->waited = time;
  out->waiting = known && (!in->waiting || ozni_ival_add(in->waited, time, &out->waited) == OZNI_OK);
  out->wait_request = 0;
  if (!out->waiting) {
    return;
  }
  if (in->wait_request != 0) {
    ((ozni_est_request *)ozni_table_at(s->asks.est_requests, in->wait_request - 1))->continued = true;
  }
  ozni_index hazard = named(s, LANG(Hazard));
  uint32_t i = 0;
  while (s->c->est.on && i < leaves(out) && !ozni_sema_food_has(s, leaf(out, i), hazard)) {
    i++;
  }
  if (!s->c->est.on || i == leaves(out)) {
    return;
  }
  ozni_index *types = ozni_arena_alloc(s->c->arena, sizeof *types);
  ozni_est_request *r = types != nullptr ? ozni_sema_est_request(s, OZNI_EST_WAIT) : nullptr;
  if (r == nullptr) {
    s->c->oom = true;
    return;
  }
  types[0] = leaf(out, i)->type;
  r->file = file;
  r->at = call;
  r->time = out->waited;
  r->types = types;
  r->n = 1;
  out->wait_request = ozni_table_count(s->asks.est_requests);
}

static bool effect_reaches(sema *s, ozni_index file, ozni_index action, ozni_index type, ozni_index axis,
                           ozni_index wanted) {
  const ozni_node *t = nd(s, file, type);
  for (ozni_index ta = t->kind == OZNI_N_TypeRef ? t->first : 0; ta != 0; ta = nd(s, file, ta)->next) {
    if (nd(s, file, ta)->kind != OZNI_N_TypeArgs) {
      continue;
    }
    for (ozni_index alt = nd(s, file, ta)->first; alt != 0; alt = nd(s, file, alt)->next) {
      for (ozni_index a = nd(s, file, alt)->first; a != 0; a = nd(s, file, a)->next) {
        const ozni_node *an = nd(s, file, a);
        if (an->kind != OZNI_N_StateArg || an->text != axis || an->first == 0) {
          continue;
        }
        const ozni_node *v = nd(s, file, an->first);
        ozni_index name = v->kind == OZNI_N_Call && v->first != 0 ? nd(s, file, v->first)->text : v->text;
        if (name == wanted) {
          return true;
        }
        for (ozni_index c = nd(s, file, action)->first; v->kind == OZNI_N_Name && c != 0; c = nd(s, file, c)->next) {
          if (nd(s, file, c)->kind == OZNI_N_Param && nd(s, file, c)->text == v->text) {
            return true;
          }
        }
      }
    }
  }
  return false;
}

static bool value_reachable(sema *s, ozni_index axis, ozni_index wanted) {
  for (ozni_index mi = 0; mi < ozni_table_count(s->pr->modules); mi++) {
    const ozni_module *m = mod_at(s, mi);
    for (ozni_index d = 0; d < ozni_table_count(m->defs); d++) {
      const ozni_node *n = nd(s, m->file, def_at(s, mi, d)->node);
      if (n->kind == OZNI_N_Action) {
        for (ozni_index c = n->first; c != 0; c = nd(s, m->file, c)->next) {
          if (nd(s, m->file, c)->kind == OZNI_N_Output && nd(s, m->file, c)->first != 0 &&
              effect_reaches(s, m->file, def_at(s, mi, d)->node, nd(s, m->file, c)->first, axis, wanted)) {
            return true;
          }
        }
      } else if (n->kind == OZNI_N_Ingredient) {
        ozni_index init = field_first(s, m->file, def_at(s, mi, d)->node, OZNI_F_ingredient_initial);
        ozni_index rec = init != 0 ? nd(s, m->file, init)->first : 0;
        for (ozni_index e = rec != 0 && nd(s, m->file, rec)->kind == OZNI_N_Record ? nd(s, m->file, rec)->first : 0;
             e != 0; e = nd(s, m->file, e)->next) {
          const ozni_node *en = nd(s, m->file, e);
          if (en->text == axis && en->first != 0 && nd(s, m->file, en->first)->text == wanted &&
              ozni_key_first(s->pr, m->file, nd(s, m->file, rec)->first, e)) {
            return true;
          }
        }
      }
    }
  }
  return false;
}

static void check_contradictions(sema *s, ozni_index mi, ozni_index axis, ozni_index afile, ozni_index anode) {
  const ozni_module *m = mod_at(s, mi);
  axis_state st = {.axis = axis, .file = afile, .node = anode, .kind = AX_ORDERED};
  for (ozni_index d = 0; d < ozni_table_count(m->defs); d++) {
    const ozni_node *n = nd(s, m->file, def_at(s, mi, d)->node);
    if (n->kind != OZNI_N_Action) {
      continue;
    }
    int need = -1;
    ozni_index set_to = 0;
    for (ozni_index c = n->first; c != 0; c = nd(s, m->file, c)->next) {
      const ozni_node *cn = nd(s, m->file, c);
      ozni_index type = cn->first;
      if ((cn->kind != OZNI_N_Param && cn->kind != OZNI_N_Output) || type == 0 ||
          nd(s, m->file, type)->kind != OZNI_N_TypeRef) {
        continue;
      }
      for (ozni_index ta = nd(s, m->file, type)->first; ta != 0; ta = nd(s, m->file, ta)->next) {
        if (nd(s, m->file, ta)->kind != OZNI_N_TypeArgs) {
          continue;
        }
        ozni_index alt = nd(s, m->file, ta)->first;
        for (ozni_index a = alt != 0 ? nd(s, m->file, alt)->first : 0; a != 0; a = nd(s, m->file, a)->next) {
          const ozni_node *an = nd(s, m->file, a);
          if (an->kind != OZNI_N_StateArg || an->text != axis || an->first == 0 ||
              !ozni_key_first(s->pr, m->file, nd(s, m->file, alt)->first, a)) {
            continue;
          }
          ozni_index v = nd(s, m->file, an->first)->text;
          ozni_str op = S(s, an->text2);
          if (cn->kind == OZNI_N_Param && str_is(op, ">=")) {
            need = ozni_sema_axis_value_index(s, &st, v);
          } else if (cn->kind == OZNI_N_Output && str_is(op, ":")) {
            set_to = v;
          }
        }
      }
    }
    int to = set_to != 0 ? ozni_sema_axis_value_index(s, &st, set_to) : -1;
    if (need >= 0 && to >= 0 && to < need) {
      ozni_str args[3] = {{"contradiction", 13}, S(s, axis), S(s, set_to)};
      diag_node(s, OZNI_D_TYP_axisDefinition, m->file, n, args, 3);
    }
  }
}

void ozni_sema_check_axes(sema *s) {
  for (ozni_index mi = 0; mi < ozni_table_count(s->pr->modules); mi++) {
    const ozni_module *m = mod_at(s, mi);
    if (m->is_std) {
      continue;
    }
    for (ozni_index d = 0; d < ozni_table_count(m->defs); d++) {
      const ozni_def *e = def_at(s, mi, d);
      const ozni_node *n = nd(s, m->file, e->node);
      if (n->kind != OZNI_N_Axis) {
        continue;
      }
      bool first = true;
      for (ozni_index v = n->first; v != 0; v = nd(s, m->file, v)->next) {
        const ozni_node *vn = nd(s, m->file, v);
        if (vn->kind != OZNI_N_Value) {
          continue;
        }
        bool set_axis = str_is(S(s, n->text2), "set");
        if ((!first || set_axis) && ozni_key_first(s->pr, m->file, n->first, v) &&
            !value_reachable(s, n->text, vn->text)) {
          ozni_str args[3] = {{"unreachable", 11}, S(s, n->text), S(s, vn->text)};
          diag_node(s, OZNI_D_TYP_axisDefinition, m->file, vn, args, 3);
        }
        first = false;
      }
      if (str_is(S(s, n->text2), "ordered")) {
        for (ozni_index mj = 0; mj < ozni_table_count(s->pr->modules); mj++) {
          if (!mod_at(s, mj)->is_std) {
            check_contradictions(s, mj, n->text, m->file, e->node);
          }
        }
      }
    }
  }
}

static void effect_form(sema *s, ozni_index file, ozni_index anode, uint32_t start, uint32_t end) {
  ozni_str args[2] = {S(s, nd(s, file, anode)->text), {s->c->srcs[file].text + start, end - start}};
  ozni_sema_diag(s, OZNI_D_TYP_effectForm, file, start, end, args, 2);
}

static bool other_than_set(sema *s, ozni_index file, ozni_index name) {
  ozni_index xf, xn;
  return ozni_sema_find_axis(s, file, name, &xf, &xn) && !str_is(S(s, nd(s, xf, xn)->text2), "set");
}

static void check_effect_value(sema *s, ozni_index file, ozni_index anode, const ozni_node *an) {
  ozni_index xf, xn;
  if (!ozni_sema_find_axis(s, file, an->text, &xf, &xn)) {
    ozni_str arg = S(s, an->text), removed[2];
    if (ozni_removed_named(OZNI_RK_AXIS, arg, removed)) {
      ozni_sema_diag(s, OZNI_D_SYN_removedSyntax, file, an->span.start, an->span.start + arg.len, removed, 2);
    } else {
      diag_node(s, OZNI_D_NAM_undefined, file, an, &arg, 1);
    }
    return;
  }
  if (an->first == 0) {
    return;
  }
  const ozni_node *v = nd(s, file, an->first);
  const ozni_node *vn = v->kind == OZNI_N_Call && v->first != 0 ? nd(s, file, v->first) : v;
  bool ok = false;
  for (ozni_index c = nd(s, xf, xn)->first; vn->kind == OZNI_N_Name && c != 0; c = nd(s, xf, c)->next) {
    ok = ok || (nd(s, xf, c)->kind == OZNI_N_Value && nd(s, xf, c)->text == vn->text);
  }
  for (ozni_index c = nd(s, file, anode)->first; v->kind == OZNI_N_Name && c != 0; c = nd(s, file, c)->next) {
    ok = ok || (nd(s, file, c)->kind == OZNI_N_Param && nd(s, file, c)->text == v->text);
  }
  if (!ok) {
    ozni_str args[2] = {S(s, an->text), src_text(s, file, vn)};
    diag_node(s, OZNI_D_TYP_axisValue, file, vn, args, 2);
  }
}

static bool action_param(const sema *s, ozni_index file, ozni_index anode, ozni_index name) {
  for (ozni_index c = anode != 0 ? nd(s, file, anode)->first : 0; c != 0; c = nd(s, file, c)->next) {
    if (nd(s, file, c)->kind == OZNI_N_Param && nd(s, file, c)->text == name) {
      return true;
    }
  }
  return false;
}

static uint32_t food_inputs(sema *s, ozni_index file, ozni_index anode, uint32_t *lists) {
  uint32_t foods = 0;
  *lists = 0;
  for (ozni_index c = nd(s, file, anode)->first; c != 0; c = nd(s, file, c)->next) {
    if (nd(s, file, c)->kind == OZNI_N_Param) {
      bool listed = ozni_sema_food_list_param(s, file, c);
      *lists += listed;
      foods += listed || ozni_sema_food_param(s, file, c) || ozni_sema_food_optional_param(s, file, c);
    }
  }
  return foods;
}

static bool one_food_in(sema *s, ozni_index file, ozni_index anode) {
  uint32_t lists;
  return !field_on(s, file, anode, OZNI_F_action_combine) && !field_on(s, file, anode, OZNI_F_action_structural) &&
         food_inputs(s, file, anode, &lists) == 1 && lists == 0;
}

static ozni_node_kind output_kind(sema *s, ozni_index file, ozni_index anode, const ozni_node *on) {
  ozni_index df, dn;
  if (on->kind != OZNI_N_TypeRef || action_param(s, file, anode, on->text) ||
      !ozni_sema_find_from(s, file, on->text, &df, &dn)) {
    return OZNI_N_File;
  }
  return nd(s, df, dn)->kind;
}

static bool uses_vessel(sema *s, ozni_index file, ozni_index holder) {
  for (ozni_index c = nd(s, file, holder)->first; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *cn = nd(s, file, c);
    bool first = cn->kind == OZNI_N_Uses && ozni_key_first(s->pr, file, nd(s, file, holder)->first, c);
    for (ozni_index r = first ? cn->first : 0; r != 0; r = nd(s, file, r)->next) {
      if (nd(s, file, r)->kind == OZNI_N_TypeRef && str_is(S(s, nd(s, file, r)->text), LANG(Vessel))) {
        return true;
      }
    }
    if (cn->kind == OZNI_N_Variant && uses_vessel(s, file, c)) {
      return true;
    }
  }
  return false;
}

static bool output_changes(sema *s, ozni_index file, ozni_index anode, ozni_index out) {
  const ozni_node *on = nd(s, file, out);
  if (on->kind != OZNI_N_TypeRef || !action_param(s, file, anode, on->text)) {
    return true;
  }
  for (ozni_index c = on->first; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *cn = nd(s, file, c);
    if (cn->kind == OZNI_N_TypeArgs && cn->first != 0 && nd(s, file, cn->first)->first != 0) {
      return true;
    }
  }
  return false;
}

static bool shows_effect(sema *s, ozni_index file, ozni_index anode) {
  if (field_on(s, file, anode, OZNI_F_action_waits) || field_on(s, file, anode, OZNI_F_action_joins) ||
      field_on(s, file, anode, OZNI_F_action_combine)) {
    return true;
  }
  ozni_index out = 0;
  for (ozni_index c = nd(s, file, anode)->first; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *cn = nd(s, file, c);
    if (cn->kind == OZNI_N_Steps) {
      return true;
    }
    out = cn->kind == OZNI_N_Output ? cn->first : out;
  }
  uint32_t lists;
  return out == 0 || food_inputs(s, file, anode, &lists) >= 2 || uses_vessel(s, file, anode) ||
         output_changes(s, file, anode, out);
}

void ozni_sema_check_effect_shown(sema *s, ozni_index file, ozni_index anode) {
  const ozni_node *an = nd(s, file, anode);
  if (an->kind == OZNI_N_Action && !shows_effect(s, file, anode)) {
    ozni_str arg = S(s, an->text);
    ozni_sema_diag(s, OZNI_D_TYP_effectMissing, file, an->name_start, an->name_end, &arg, 1);
  }
}

static bool same_text(ozni_str a, ozni_str b) {
  uint32_t i = 0, j = 0;
  for (;;) {
    while (i < a.len && (a.p[i] == ' ' || a.p[i] == '\t' || a.p[i] == '\n' || a.p[i] == '\r')) {
      i++;
    }
    while (j < b.len && (b.p[j] == ' ' || b.p[j] == '\t' || b.p[j] == '\n' || b.p[j] == '\r')) {
      j++;
    }
    if (i == a.len || j == b.len) {
      return i == a.len && j == b.len;
    }
    if (a.p[i++] != b.p[j++]) {
      return false;
    }
  }
}

typedef struct {
  ozni_index file, node;
} decl_at;

// An action's `leaves:` lines are keyed by their dirt and target, so each is a member of its own.
static ozni_index next_member(sema *s, decl_at d, ozni_index c, ozni_node_kind kind, const char *field) {
  bool lines = field != nullptr && ozni_strcmp(field, FIELD(action_leaves)) == 0;
  for (c = c == 0 ? nd(s, d.file, d.node)->first : nd(s, d.file, c)->next; c != 0; c = nd(s, d.file, c)->next) {
    const ozni_node *cn = nd(s, d.file, c);
    if (cn->kind == kind && (field == nullptr || str_is(S(s, cn->text), field)) &&
        (lines || ozni_key_first(s->pr, d.file, nd(s, d.file, d.node)->first, c))) {
      return c;
    }
  }
  return 0;
}

static ozni_str member_text(sema *s, decl_at d, ozni_index c, bool type) {
  if (c == 0) {
    return (ozni_str){"", 0};
  }
  ozni_index shown = type ? field_type_node(s, d.file, c) : c;
  return shown != 0 ? src_text(s, d.file, nd(s, d.file, shown)) : (ozni_str){"", 0};
}

static bool same_members(sema *s, decl_at a, decl_at b, ozni_node_kind kind, const char *field, bool names) {
  ozni_index x = next_member(s, a, 0, kind, field), y = next_member(s, b, 0, kind, field);
  while (x != 0 && y != 0) {
    if ((names && nd(s, a.file, x)->text != nd(s, b.file, y)->text) ||
        !same_text(member_text(s, a, x, kind == OZNI_N_Param), member_text(s, b, y, kind == OZNI_N_Param))) {
      return false;
    }
    x = next_member(s, a, x, kind, field);
    y = next_member(s, b, y, kind, field);
  }
  return x == 0 && y == 0;
}

static bool same_place(sema *s, decl_at a, decl_at b) {
  return same_members(s, a, b, OZNI_N_Uses, nullptr, false) &&
         same_members(s, a, b, OZNI_N_Field, FIELD(action_leaves), false);
}

static bool same_variants(sema *s, decl_at a, decl_at b) {
  ozni_index x = next_member(s, a, 0, OZNI_N_Variant, nullptr), y = next_member(s, b, 0, OZNI_N_Variant, nullptr);
  while (x != 0 && y != 0) {
    if (nd(s, a.file, x)->text != nd(s, b.file, y)->text ||
        !same_place(s, (decl_at){a.file, x}, (decl_at){b.file, y})) {
      return false;
    }
    x = next_member(s, a, x, OZNI_N_Variant, nullptr);
    y = next_member(s, b, y, OZNI_N_Variant, nullptr);
  }
  return x == 0 && y == 0;
}

static const ozni_field_id medium_fields[] = {OZNI_F_action_separates, OZNI_F_action_absorbs};

static bool medium_field(sema *s, const ozni_node *n) {
  for (uint32_t k = 0; k < sizeof medium_fields / sizeof medium_fields[0]; k++) {
    if (n->kind == OZNI_N_Field && str_is(S(s, n->text), ozni_field_name(medium_fields[k]))) {
      return true;
    }
  }
  return false;
}

static bool same_action(sema *s, decl_at a, decl_at b) {
  static const ozni_field_id marks[] = {OZNI_F_action_waits, OZNI_F_action_joins, OZNI_F_action_combine,
                                        OZNI_F_action_structural};
  for (uint32_t k = 0; k < sizeof marks / sizeof marks[0]; k++) {
    if (field_on(s, a.file, a.node, marks[k]) != field_on(s, b.file, b.node, marks[k])) {
      return false;
    }
  }
  for (uint32_t k = 0; k < sizeof medium_fields / sizeof medium_fields[0]; k++) {
    if (!same_members(s, a, b, OZNI_N_Field, ozni_field_name(medium_fields[k]), false)) {
      return false;
    }
  }
  ozni_index x = next_member(s, a, 0, OZNI_N_Output, nullptr), y = next_member(s, b, 0, OZNI_N_Output, nullptr);
  return (x == 0) == (y == 0) &&
         (x == 0 || same_text(member_text(s, a, nd(s, a.file, x)->first, false),
                              member_text(s, b, nd(s, b.file, y)->first, false))) &&
         same_members(s, a, b, OZNI_N_Param, nullptr, true) && same_place(s, a, b) && same_variants(s, a, b);
}

static bool action_of(sema *s, ozni_index mi, ozni_index d, decl_at *out) {
  const ozni_module *m = mod_at(s, mi);
  *out = (decl_at){m->file, def_at(s, mi, d)->node};
  return nd(s, out->file, out->node)->kind == OZNI_N_Action && next_member(s, *out, 0, OZNI_N_Steps, nullptr) == 0;
}

static bool seen_from(sema *s, ozni_index mi, decl_at d) {
  ozni_index f, n;
  return ozni_sema_find_from(s, mod_at(s, mi)->file, nd(s, d.file, d.node)->text, &f, &n) && f == d.file &&
         n == d.node;
}

static bool one_scope(sema *s, decl_at a, decl_at b) {
  for (ozni_index mi = 0; mi < ozni_table_count(s->pr->modules); mi++) {
    if (seen_from(s, mi, a) && seen_from(s, mi, b)) {
      return true;
    }
  }
  return false;
}

static void duplicate_of(sema *s, decl_at later, ozni_index upto_mod, ozni_index upto_def, bool std) {
  for (ozni_index mi = 0; mi < ozni_table_count(s->pr->modules); mi++) {
    const ozni_module *m = mod_at(s, mi);
    bool before = m->is_std != std || mi < upto_mod;
    ozni_index count = before ? ozni_table_count(m->defs) : mi == upto_mod ? upto_def : 0;
    for (ozni_index d = 0; (m->is_std || !std) && d < count; d++) {
      decl_at earlier;
      if (!action_of(s, mi, d, &earlier) ||
          nd(s, earlier.file, earlier.node)->text == nd(s, later.file, later.node)->text ||
          !same_action(s, earlier, later) || !one_scope(s, earlier, later)) {
        continue;
      }
      const ozni_node *ln = nd(s, later.file, later.node), *en = nd(s, earlier.file, earlier.node);
      ozni_str args[2] = {S(s, ln->text), S(s, en->text)};
      ozni_index outer = s->eval.trail, via = 0;
      if (ozni_table_push(s->c->trails, &(ozni_trail){{earlier.file, en->name_start, en->name_end}, 0}, &via)) {
        s->eval.trail = via + 1;
      } else {
        s->c->oom = true;
      }
      ozni_sema_diag(s, OZNI_D_TYP_duplicateAction, later.file, ln->name_start, ln->name_end, args, 2);
      s->eval.trail = outer;
      return;
    }
  }
}

void ozni_sema_check_duplicates(sema *s, bool std) {
  for (ozni_index mi = 0; mi < ozni_table_count(s->pr->modules); mi++) {
    const ozni_module *m = mod_at(s, mi);
    for (ozni_index d = 0; m->is_std == std && d < ozni_table_count(m->defs); d++) {
      decl_at later;
      if (action_of(s, mi, d, &later)) {
        duplicate_of(s, later, mi, d, std);
      }
    }
  }
}

void ozni_sema_check_list_params(sema *s, ozni_index file, ozni_index anode) {
  if (field_on(s, file, anode, OZNI_F_action_combine)) {
    return;
  }
  for (ozni_index c = nd(s, file, anode)->first; c != 0; c = nd(s, file, c)->next) {
    if (nd(s, file, c)->kind == OZNI_N_Param && ozni_sema_food_list_param(s, file, c)) {
      effect_form(s, file, anode, nd(s, file, c)->span.start, nd(s, file, field_type_node(s, file, c))->span.end);
    }
  }
}

void ozni_sema_check_medium_fields(sema *s, ozni_index file, ozni_index anode) {
  ozni_index subject = 0;
  for (ozni_index c = nd(s, file, anode)->first; c != 0 && subject == 0; c = nd(s, file, c)->next) {
    if (nd(s, file, c)->kind == OZNI_N_Param &&
        (ozni_sema_food_param(s, file, c) || ozni_sema_food_list_param(s, file, c) ||
         ozni_sema_food_optional_param(s, file, c))) {
      subject = c;
    }
  }
  for (ozni_index c = nd(s, file, anode)->first; c != 0; c = nd(s, file, c)->next) {
    if (!medium_field(s, nd(s, file, c)) || !ozni_key_first(s->pr, file, nd(s, file, anode)->first, c)) {
      continue;
    }
    for (ozni_index v = nd(s, file, c)->first; v != 0; v = nd(s, file, v)->next) {
      if (nd(s, file, v)->kind != OZNI_N_Name || !ozni_key_first(s->pr, file, nd(s, file, c)->first, v)) {
        continue;
      }
      ozni_index param = 0;
      for (ozni_index p = nd(s, file, anode)->first; p != 0 && param == 0; p = nd(s, file, p)->next) {
        param = nd(s, file, p)->kind == OZNI_N_Param && nd(s, file, p)->text == nd(s, file, v)->text ? p : 0;
      }
      if (param == 0 || param == subject || !ozni_sema_food_param(s, file, param)) {
        effect_form(s, file, anode, nd(s, file, v)->span.start, nd(s, file, v)->span.end);
      }
    }
  }
}

void ozni_sema_check_output(sema *s, ozni_index file, ozni_index anode, ozni_index out) {
  const ozni_node *on = nd(s, file, out);
  if (on->kind == OZNI_N_TupleType) {
    for (ozni_index c = on->first; c != 0; c = nd(s, file, c)->next) {
      ozni_sema_check_output(s, file, anode, c);
    }
    return;
  }
  ozni_node_kind made = output_kind(s, file, anode, on);
  if ((made == OZNI_N_Ingredient || made == OZNI_N_Alias) && one_food_in(s, file, anode)) {
    ozni_removed_row_args removed = ozni_removed_args(OZNI_RM_CONVERSION);
    ozni_sema_diag(s, OZNI_D_SYN_removedSyntax, file, on->span.start, on->span.end, removed.args, 2);
    return;
  }
  if (made == OZNI_N_Alias) {
    ozni_str arg = S(s, on->text);
    diag_node(s, OZNI_D_NAM_undefined, file, on, &arg, 1);
    return;
  }
  ozni_index targs = 0;
  for (ozni_index c = on->kind == OZNI_N_TypeRef ? on->first : 0; c != 0 && targs == 0; c = nd(s, file, c)->next) {
    targs = nd(s, file, c)->kind == OZNI_N_TypeArgs ? c : 0;
  }
  if (targs == 0) {
    return;
  }
  bool named = false;
  for (ozni_index c = nd(s, file, anode)->first; c != 0; c = nd(s, file, c)->next) {
    named = named || (nd(s, file, c)->kind == OZNI_N_Param && nd(s, file, c)->text == on->text);
  }
  ozni_index df, dn, alt = nd(s, file, targs)->first;
  uint32_t args_start = nd(s, file, targs)->span.start;
  if (!named) {
    if (ozni_sema_find_from(s, file, on->text, &df, &dn) && nd(s, df, dn)->kind == OZNI_N_Ingredient) {
      effect_form(s, file, anode, args_start, on->span.end);
    }
    return;
  }
  if (ozni_sema_output_param(s, file, anode, out) == 0) {
    return;
  }
  if (alt != 0 && nd(s, file, alt)->next != 0) {
    effect_form(s, file, anode, args_start, on->span.end);
    return;
  }
  for (ozni_index a = alt != 0 ? nd(s, file, alt)->first : 0; a != 0; a = nd(s, file, a)->next) {
    const ozni_node *an = nd(s, file, a);
    ozni_str op = an->kind == OZNI_N_StateArg ? S(s, an->text2) : (ozni_str){"", 0};
    bool trait = an->kind == OZNI_N_BareArg && ozni_sema_find_from(s, file, an->text, &df, &dn) &&
                 nd(s, df, dn)->kind == OZNI_N_Trait;
    bool item = str_is(op, "lacks") || str_is(op, "has");
    if (an->kind == OZNI_N_StateArg && item && other_than_set(s, file, an->text)) {
      effect_form(s, file, anode, an->span.start, an->span.end);
    } else if (an->kind == OZNI_N_StateArg && (str_is(op, ":") || str_is(op, "has") || str_is(op, "lacks"))) {
      check_effect_value(s, file, anode, an);
    } else if (an->kind != OZNI_N_BareArg || trait) {
      effect_form(s, file, anode, an->span.start, an->span.end);
    }
  }
}

static void slot_type_error(sema *s, ozni_index file, ozni_index xfile, ozni_index ptype, const ozni_node *vn) {
  ozni_str args[2] = {src_text(s, xfile, nd(s, xfile, ptype)), src_text(s, file, vn)};
  diag_node(s, OZNI_D_TYP_type, file, vn, args, 2);
}

static void check_arg_value(sema *s, ozni_index file, ozni_index anode, ozni_index xfile, ozni_index param,
                            ozni_index at, const written_arg *w) {
  const ozni_node *vn = nd(s, file, w->value);
  ozni_index ptype = field_type_node(s, xfile, param), ef, en;
  if (ptype == 0) {
    return;
  }
  bool edible = food_slot(s, xfile, param), enumerated = enum_slot(s, xfile, param, &ef, &en);
  if (enumerated && w->op != 0 && !str_is(S(s, nd(s, ef, en)->text2), "ordered")) {
    ozni_str args[2] = {S(s, nd(s, ef, en)->text), src_text(s, file, nd(s, file, at))};
    diag_node(s, OZNI_D_TYP_axisValue, file, nd(s, file, at), args, 2);
    return;
  }
  if (vn->kind == OZNI_N_Name) {
    if (action_param(s, file, anode, vn->text)) {
      return;
    }
    if (enumerated) {
      if (!ozni_sema_enum_has(s, ef, en, vn->text)) {
        ozni_str arg = S(s, vn->text);
        diag_node(s, OZNI_D_NAM_undefined, file, vn, &arg, 1);
      }
      return;
    }
    if (!ozni_sema_find_from(s, file, vn->text, &ef, &en)) {
      ozni_str arg = S(s, vn->text);
      diag_node(s, OZNI_D_NAM_undefined, file, vn, &arg, 1);
      return;
    }
    ozni_node_kind kind = nd(s, ef, en)->kind;
    if (edible ? kind != OZNI_N_Ingredient && kind != OZNI_N_Alias && kind != OZNI_N_Trait : kind != OZNI_N_Property) {
      slot_type_error(s, file, xfile, ptype, vn);
      return;
    }
    if (edible) {
      return;
    }
  } else if (edible) {
    slot_type_error(s, file, xfile, ptype, vn);
    return;
  }
  value v = vn->kind == OZNI_N_Name ? slot_quantity(s, file, w->value)
                                    : ozni_sema_eval_in(s, file, w->value, nullptr, nullptr, 0, nullptr);
  if (v.kind == V_QTY) {
    ozni_sema_check_dim(s, v.q, xfile, ptype, file, w->value);
  } else if (vn->kind == OZNI_N_Name) {
    slot_type_error(s, file, xfile, ptype, vn);
  }
}

static void check_state_call(sema *s, ozni_index file, ozni_index anode, const ozni_node *an) {
  ozni_index xf, xn;
  const ozni_node *v = nd(s, file, an->first);
  if (v->kind != OZNI_N_Call || v->first == 0 || !ozni_sema_find_axis(s, file, an->text, &xf, &xn)) {
    return;
  }
  axis_state st = {.file = xf, .node = xn};
  ozni_index vdecl = axis_value_node(s, &st, nd(s, file, v->first)->text);
  uint32_t pos = 0;
  uint64_t filled = 0;
  for (ozni_index arg = nd(s, file, v->first)->next; vdecl != 0 && arg != 0; arg = nd(s, file, arg)->next, pos++) {
    written_arg w = read_arg(s, file, arg);
    uint32_t slot;
    ozni_index param = decl_param(s, xf, vdecl, &w, pos, &slot);
    if (param == 0 && w.name != 0) {
      ozni_str name = S(s, w.name);
      uint32_t start = nd(s, file, w.at)->span.start;
      ozni_sema_diag(s, OZNI_D_NAM_undefined, file, start, start + name.len, &name, 1);
    } else if (param == 0) {
      ozni_str name = S(s, nd(s, file, v->first)->text);
      diag_node(s, OZNI_D_NAM_arity, file, nd(s, file, arg), &name, 1);
    } else if (slot < 64 && (filled >> slot & 1) != 0) {
      if (ozni_key_first(s->pr, file, nd(s, file, v->first)->next, arg)) {
        ozni_str args[2] = {S(s, nd(s, file, v->first)->text), S(s, nd(s, xf, param)->text)};
        diag_node(s, OZNI_D_NAM_duplicateArgument, file, nd(s, file, arg), args, 2);
      }
    } else if (anode != 0 && w.op != 0) {
      const ozni_node *at = nd(s, file, arg);
      effect_form(s, file, anode, at->span.start, at->span.end);
    } else if (w.value != 0) {
      filled |= slot < 64 ? (uint64_t)1 << slot : 0;
      check_arg_value(s, file, anode, xf, param, arg, &w);
    }
  }
}

static void check_states_in(sema *s, ozni_index file, ozni_index anode, ozni_index node, uint32_t depth) {
  const ozni_node *n = nd(s, file, node);
  if (n->kind == OZNI_N_StateArg && n->first != 0) {
    check_state_call(s, file, anode, n);
  }
  for (ozni_index c = n->first; depth < 256 && c != 0; c = nd(s, file, c)->next) {
    check_states_in(s, file, anode, c, depth + 1);
  }
}

static void check_bought_in(sema *s, ozni_index file, ozni_index node, uint32_t depth) {
  const ozni_node *n = nd(s, file, node);
  for (ozni_index c = n->first; depth < 256 && c != 0; c = nd(s, file, c)->next) {
    if (n->kind == OZNI_N_Buy && nd(s, file, c)->kind == OZNI_N_TypeRef) {
      check_states_in(s, file, 0, c, 0);
    } else {
      check_bought_in(s, file, c, depth + 1);
    }
  }
}

void ozni_sema_check_value_args(sema *s, ozni_index file, ozni_index decl) {
  bool action = nd(s, file, decl)->kind == OZNI_N_Action;
  for (ozni_index c = nd(s, file, decl)->first; c != 0; c = nd(s, file, c)->next) {
    ozni_node_kind k = nd(s, file, c)->kind;
    if (k != OZNI_N_Block && k != OZNI_N_Steps) {
      check_states_in(s, file, action && k == OZNI_N_Output ? decl : 0, c, 0);
    } else if (!action) {
      check_bought_in(s, file, c, 0);
    }
  }
}
