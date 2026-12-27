/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include "keys.h"
#include "sema_int.h"

static value eval_split(sema *s, const ozni_node *call, ozni_index fnode, value fv, value qv);
static void use_within(sema *s, ozni_index holder, ozni_index name, const value *v);

static void put_hole_choices(sema *s, const value *subj, ozni_buf *b) {
  uint32_t n = 0;
  if (subj == nullptr || subj->kind != V_FOOD || subj->f == nullptr) {
    ozni_buf_puts(b, "a name or a value");
    return;
  }
  s->eval.quiet++;
  for (ozni_index mi = 0; mi < ozni_table_count(s->pr->modules) && n < 16; mi++) {
    const ozni_module *m = mod_at(s, mi);
    for (ozni_index d = 0; d < ozni_table_count(m->defs) && n < 16; d++) {
      const ozni_node *an = nd(s, m->file, def_at(s, mi, d)->node);
      ozni_index ptype = 0;
      if (an->kind != OZNI_N_Action) {
        continue;
      }
      for (ozni_index c = an->first; c != 0; c = nd(s, m->file, c)->next) {
        if (nd(s, m->file, c)->kind == OZNI_N_Param) {
          ptype = nd(s, m->file, c)->first;
          break;
        }
      }
      if (ptype == 0 || ozni_sema_matches(s, subj->f, subj->f, m->file, ptype, MATCH_NAME, 0) == MATCH_FAILS) {
        continue;
      }
      match_verdict fits = ozni_sema_matches(s, subj->f, subj->f, m->file, ptype, 0, 0);
      if (n > 0) {
        ozni_buf_puts(b, ", ");
      }
      ozni_str name = S(s, an->text);
      ozni_buf_put(b, name.p, name.len);
      if (fits == MATCH_FAILS) {
        ozni_str ty = src_text(s, m->file, nd(s, m->file, ptype));
        ozni_buf_puts(b, " (");
        ozni_buf_put(b, ty.p, ty.len);
        ozni_buf_puts(b, ")");
      }
      n++;
    }
  }
  s->eval.quiet--;
  if (n == 0) {
    ozni_buf_puts(b, "a name or a value");
  }
}

static void report_hole(sema *s, ozni_index file, const ozni_node *n, const value *subj) {
  ozni_buf b = {.a = s->c->allocator};
  ozni_str args[1];
  if (s->eval.dry != 0) {
    return;
  }
  put_hole_choices(s, subj, &b);
  args[0] = (ozni_str){b.p != nullptr ? b.p : "a name or a value",
                       b.p != nullptr ? (uint32_t)b.len : (uint32_t)strlen("a name or a value")};
  diag_node(s, OZNI_D_ASM_holeUnfilled, file, n, args, 1);
  ozni_buf_discard(&b);
}

static void note_value(sema *s, ozni_index name, const food *f) {
  ozni_buf *b = s->c->values_json;
  if (b == nullptr || f == nullptr) {
    return;
  }
  ozni_str nm = S(s, name);
  ozni_buf_puts(b, b->len > 0 ? ",{\"name\":" : "{\"name\":");
  ozni_buf_json(b, nm.p, nm.len);
  ozni_buf_puts(b, ",\"type\":");
  ozni_buf tmp = {.a = s->c->allocator};
  ozni_sema_put_food_line(s, &tmp, f);
  ozni_buf_json(b, tmp.p != nullptr ? tmp.p : "", tmp.len);
  ozni_buf_discard(&tmp);
  ozni_buf_puts(b, "}");
}

static value compare(sema *s, const ozni_node *n, ozni_str op, value l, value r) {
  if (!dims_equal(l.q.d, r.q.d)) {
    ozni_str args[2] = {S(s, ozni_sema_dim_name_text(s, l.q.d)), S(s, ozni_sema_dim_name_text(s, r.q.d))};
    diag_node(s, OZNI_D_TYP_dimension, s->eval.file, n, args, 2);
    return unknown();
  }
  bool lt_sure = ozni_rat_cmp(l.q.v.hi, r.q.v.lo) < 0, le_sure = ozni_rat_cmp(l.q.v.hi, r.q.v.lo) <= 0;
  bool gt_sure = ozni_rat_cmp(l.q.v.lo, r.q.v.hi) > 0, ge_sure = ozni_rat_cmp(l.q.v.lo, r.q.v.hi) >= 0;
  bool points = ozni_rat_cmp(l.q.v.lo, l.q.v.hi) == 0 && ozni_rat_cmp(r.q.v.lo, r.q.v.hi) == 0;
  bool eq_sure = points && ozni_rat_cmp(l.q.v.lo, r.q.v.lo) == 0, ne_sure = lt_sure || gt_sure;
  bool yes, no;
  if (str_is(op, "<")) {
    yes = lt_sure, no = ge_sure;
  } else if (str_is(op, "<=")) {
    yes = le_sure, no = gt_sure;
  } else if (str_is(op, ">")) {
    yes = gt_sure, no = le_sure;
  } else if (str_is(op, ">=")) {
    yes = ge_sure, no = lt_sure;
  } else if (str_is(op, "==")) {
    yes = eq_sure, no = ne_sure;
  } else {
    yes = ne_sure, no = eq_sure;
  }
  if (!yes && !no) {
    return (value){.kind = V_UNDECIDED};
  }
  return (value){.kind = V_BOOL, .b = yes};
}

static value divide_food(sema *s, const ozni_node *n, value l, value r) {
  food *f = l.f;
  if (!f->amount.known || !r.q.known) {
    return unknown();
  }
  value out = {.kind = V_QTY};
  int count = dim_named(s, LANG(Count));
  bool number =
      ozni_sema_dimensionless(r.q.d) || (count >= 0 && r.q.d.e[count] == 1 && !dims_equal(f->amount.d, r.q.d));
  if (!number) {
    if (!dims_equal(f->amount.d, r.q.d) || !ival_divide(f->amount.v, r.q.v, &out.q.v)) {
      return unknown();
    }
    out.q.known = true;
    return out;
  }
  food *part = ozni_sema_food_copy(s, f);
  if (part == nullptr || !ival_divide(f->amount.v, r.q.v, &part->amount.v)) {
    return unknown();
  }
  part->irn = ozni_sema_ir_source(s, f);
  part->irpart = f->irpart;
  ozni_rat share;
  if (ozni_rat_cmp(r.q.v.lo, r.q.v.hi) != 0 || ozni_rat_div(ozni_rat_int(1), r.q.v.lo, &share) != OZNI_OK) {
    return unknown();
  }
  const ozni_node *whole = nd(s, s->eval.file, n->first);
  if (f->consumed && !f->divided) {
    ozni_str arg = src_text(s, s->eval.file, whole);
    ozni_index outer = s->eval.trail, related = 0;
    if (f->used_at.end > f->used_at.start &&
        ozni_table_push(s->c->trails, &(ozni_trail){f->used_at, s->eval.trail, OZNI_REL_FIRST_USE}, &related)) {
      s->eval.trail = related + 1;
    }
    diag_node(s, OZNI_D_LIN_doubleUse, s->eval.file, whole, &arg, 1);
    s->eval.trail = outer;
  } else {
    if (!f->divided) {
      f->divided = true;
      f->used = ozni_rat_int(0);
    }
    ozni_rat used;
    ozni_qty have;
    if (ozni_rat_add(f->used, share, &used) != OZNI_OK) {
      return unknown();
    }
    bool over = ozni_rat_cmp(used, ozni_rat_int(1)) > 0;
    if (over && ozni_sema_amount_left(f, &have)) {
      ozni_sema_insufficient(s, src_text(s, s->eval.file, whole), part->amount, have, s->eval.file, n);
    }
    f->used = over ? ozni_rat_int(1) : used;
    f->consumed = ozni_rat_cmp(f->used, ozni_rat_int(1)) >= 0;
    if (f->used_at.end == 0) {
      f->used_at = (ozni_span){s->eval.file, whole->span.start, whole->span.end};
    }
  }
  ozni_buf b = {.a = s->c->allocator};
  ozni_str src = S(s, l.ref);
  ozni_buf_put(&b, src.p, src.len);
  ozni_buf_puts(&b, "/");
  ozni_sema_put_rat(&b, r.q.v.lo);
  value pv = {.kind = V_FOOD, .f = part};
  if (b.failed) {
    s->c->oom = true;
  } else {
    pv.ref = ozni_sema_intern(s, b.p, b.len);
    ozni_buf d = {.a = s->c->allocator};
    ozni_sema_put_rat(&d, r.q.v.lo);
    part->irdiv = ozni_sema_ir_text(s, &d);
  }
  ozni_buf_discard(&b);
  return pv;
}

static bool holds_food(vkind k) { return k == V_FOOD || k == V_LIST || k == V_CHOICE; }

static value food_arithmetic(sema *s, const ozni_node *n, value *l, value *r) {
  ozni_str args[2] = {S(s, n->text), ozni_sema_word(ozni_sema_kind_word(holds_food(l->kind) ? l->kind : r->kind))};
  diag_node(s, OZNI_D_TYP_foodArithmetic, s->eval.file, n, args, 2);
  ozni_sema_refuse(s, l);
  ozni_sema_refuse(s, r);
  return unknown();
}

static value eval_binary(sema *s, const ozni_node *n, vessel_hint *vh, need_note *needs) {
  ozni_str op = S(s, n->text);
  value l = ozni_sema_eval(s, n->first, vh, needs);
  if ((str_is(op, "and") || str_is(op, "or")) && l.kind == V_BOOL) {
    if (l.b == str_is(op, "or")) {
      return l;
    }
    value r = ozni_sema_eval(s, nd(s, s->eval.file, n->first)->next, vh, needs);
    if (holds_food(r.kind)) {
      return food_arithmetic(s, n, &l, &r);
    }
    return r.kind == V_BOOL || r.kind == V_UNDECIDED ? r : unknown();
  }
  value r = ozni_sema_eval(s, nd(s, s->eval.file, n->first)->next, vh, needs);
  bool divided = l.kind == V_FOOD && (r.kind == V_QTY || r.kind == V_UNKNOWN) && str_is(op, "/");
  if ((holds_food(l.kind) || holds_food(r.kind)) && !divided) {
    return food_arithmetic(s, n, &l, &r);
  }
  if (l.kind == V_NONE || r.kind == V_NONE) {
    ozni_sema_sort_fits(s, (sort){.kind = l.kind == V_NONE ? SORT_QTY : SORT_NONE}, s->eval.file, n->first, &l);
    ozni_sema_sort_fits(s, (sort){.kind = r.kind == V_NONE ? SORT_QTY : SORT_NONE}, s->eval.file,
                        nd(s, s->eval.file, n->first)->next, &r);
    ozni_sema_refuse(s, &l);
    ozni_sema_refuse(s, &r);
    return unknown();
  }
  if (l.kind == V_FOOD && r.kind == V_QTY && str_is(op, "/")) {
    return divide_food(s, n, l, r);
  }
  if (l.kind != V_QTY || r.kind != V_QTY || !l.q.known || !r.q.known) {
    return unknown();
  }
  if (str_is(op, "<") || str_is(op, "<=") || str_is(op, ">") || str_is(op, ">=") || str_is(op, "==") ||
      str_is(op, "!=")) {
    return compare(s, n, op, l, r);
  }
  value out = {.kind = V_QTY};
  if (str_is(op, "+") || str_is(op, "-")) {
    if (!dims_equal(l.q.d, r.q.d)) {
      ozni_str args[2] = {S(s, ozni_sema_dim_name_text(s, l.q.d)), S(s, ozni_sema_dim_name_text(s, r.q.d))};
      diag_node(s, OZNI_D_TYP_dimension, s->eval.file, n, args, 2);
      return unknown();
    }
    ozni_status st = str_is(op, "+") ? ozni_ival_add(l.q.v, r.q.v, &out.q.v) : ozni_ival_sub(l.q.v, r.q.v, &out.q.v);
    if (st != OZNI_OK) {
      return unknown();
    }
    out.q.d = l.q.d;
    out.q.known = true;
    return out;
  }
  if (str_is(op, "*") || str_is(op, "/")) {
    bool ok = str_is(op, "*") ? ozni_sema_ival_mul(l.q.v, r.q.v, &out.q.v) : ival_divide(l.q.v, r.q.v, &out.q.v);
    if (!ok) {
      return unknown();
    }
    out.q.d = dims_combine(l.q.d, r.q.d, str_is(op, "*") ? 1 : -1);
    out.q.known = true;
    return out;
  }
  return unknown();
}

ozni_index ozni_sema_sub_ref(sema *s, ozni_index ref, uint32_t k) {
  char num[OZNI_U64_DIGITS];
  return ozni_sema_intern_join(s, (ozni_str[]){S(s, ref), {".", 1}, {num, ozni_u64_digits(num, k)}}, 3);
}

value ozni_sema_make_tuple(sema *s, ozni_index ref, food *const *outs, uint32_t n) {
  value out = {.kind = V_TUPLE, .ref = ref};
  out.items = ozni_table_new(s->c->arena, sizeof(value));
  if (out.items == nullptr) {
    s->c->oom = true;
    return out;
  }
  for (uint32_t k = 0; k < n; k++) {
    value item = {.kind = V_FOOD, .f = outs[k], .ref = ozni_sema_sub_ref(s, ref, k + 1)};
    if (!ozni_table_push(out.items, &item, nullptr)) {
      s->c->oom = true;
    }
  }
  return out;
}

static bool amount_in(sema *s, const food *f, ozni_qty q, ozni_qty *have, ozni_qty *need) {
  if (dims_equal(f->amount.d, q.d)) {
    *have = f->amount;
    *need = q;
    return true;
  }
  food tmp = *f;
  tmp.amount = q;
  return ozni_sema_to_mass(s, f, have) && ozni_sema_to_mass(s, &tmp, need);
}

static value eval_split(sema *s, const ozni_node *call, ozni_index fnode, value fv, value qv) {
  if (fv.kind != V_FOOD || qv.kind != V_QTY || !fv.f->amount.known || !qv.q.known) {
    return unknown();
  }
  ozni_qty have, need;
  food left = *fv.f;
  if (!ozni_sema_amount_left(fv.f, &left.amount) || !amount_in(s, &left, qv.q, &have, &need)) {
    return unknown();
  }
  bool enough = ozni_rat_cmp(need.v.hi, have.v.lo) <= 0;
  if (!enough) {
    ozni_sema_insufficient(s, src_text(s, s->eval.file, nd(s, s->eval.file, fnode)), need, have, s->eval.file, call);
  }
  ozni_sema_consume(s, &fv, s->eval.file, fv.f->divided ? 0 : fnode);
  if (!enough) {
    return unknown();
  }
  food *portion = ozni_sema_food_copy(s, fv.f), *rest = ozni_sema_food_copy(s, fv.f);
  if (portion == nullptr || rest == nullptr) {
    return unknown();
  }
  portion->amount = need;
  rest->amount = have;
  if (ozni_ival_sub(have.v, need.v, &rest->amount.v) != OZNI_OK) {
    return unknown();
  }
  if (ozni_rat_cmp(rest->amount.v.lo, ozni_rat_int(0)) < 0) {
    rest->amount.v.lo = ozni_rat_int(0);
  }
  portion->portion = rest->portion = true;
  if (!ozni_table_push(s->eval.portions, &portion, nullptr) || !ozni_table_push(s->eval.portions, &rest, nullptr)) {
    s->c->oom = true;
  }
  value shown[2] = {fv, qv};
  food *outs[2] = {portion, rest};
  ozni_index ref = ozni_sema_record_step(s, ozni_sema_intern(s, "split", 5), shown, 2, nullptr, nullptr, outs, 2);
  ozni_index irn = ozni_sema_ir_simple(s, "split", &fv.f, 1, "amount", &qv, nullptr, outs, 2);
  for (uint32_t k = 0; k < 2; k++) {
    outs[k]->irn = irn;
    outs[k]->irpart = k + 1;
  }
  return ozni_sema_make_tuple(s, ref, outs, 2);
}

static bool counted(ozni_node_kind k) {
  return k == OZNI_N_Name || k == OZNI_N_Quantity || k == OZNI_N_Number || k == OZNI_N_NumberRange ||
         k == OZNI_N_String || k == OZNI_N_MlString || k == OZNI_N_Bool || k == OZNI_N_List || k == OZNI_N_Record ||
         k == OZNI_N_Binary || k == OZNI_N_Unary || k == OZNI_N_Not || k == OZNI_N_Member || k == OZNI_N_Call ||
         k == OZNI_N_Make || k == OZNI_N_Buy || k == OZNI_N_Choose || k == OZNI_N_Assemble;
}

static value eval_inner(sema *s, ozni_index node, vessel_hint *vh, need_note *needs, const alt_note *alt);

static value eval_at(sema *s, ozni_index node, vessel_hint *vh, need_note *needs, const alt_note *alt) {
  const ozni_node *n = nd(s, s->eval.file, node);
  if (s->c->oom || s->c->limit_hit) {
    return unknown();
  }
  if (!ozni_sema_enter(s, s->eval.file, n) || (counted(n->kind) && !ozni_sema_tick(s, s->eval.file, n))) {
    s->eval.depth--;
    return unknown();
  }
  value v = eval_inner(s, node, vh, needs, alt);
  s->eval.depth--;
  return v;
}

value ozni_sema_eval(sema *s, ozni_index node, vessel_hint *vh, need_note *needs) {
  return eval_at(s, node, vh, needs, nullptr);
}

value ozni_sema_eval_option(sema *s, ozni_index node, vessel_hint *vh, need_note *needs, const alt_note *alt) {
  return eval_at(s, node, vh, needs, alt);
}

bool ozni_sema_quantity(sema *s, ozni_index file, ozni_index node, ozni_qty *out) {
  return ozni_sema_prop_at(s, file, node, out);
}

bool ozni_sema_reversed(sema *s, ozni_index file, ozni_index field) {
  const ozni_node *v = field != 0 && nd(s, file, field)->first != 0 ? nd(s, file, nd(s, file, field)->first) : nullptr;
  ozni_ival iv;
  if (v != nullptr && v->kind == OZNI_N_NumberRange) {
    ozni_str t = S(s, v->text);
    return ozni_sema_ival_parse(t.p, t.len, &iv) && ozni_rat_cmp(iv.lo, iv.hi) > 0;
  }
  if (v != nullptr && v->kind == OZNI_N_Quantity) {
    for (ozni_index c = v->first; c != 0; c = nd(s, file, c)->next) {
      ozni_str t = S(s, nd(s, file, c)->text);
      if (nd(s, file, c)->kind == OZNI_N_QtyPart && ozni_sema_ival_parse(t.p, t.len, &iv) &&
          ozni_rat_cmp(iv.lo, iv.hi) > 0) {
        return true;
      }
    }
    return false;
  }
  if (v != nullptr && v->kind == OZNI_N_Range && v->first != 0 && nd(s, file, v->first)->next != 0) {
    ozni_qty a, b;
    ozni_index mod = ozni_sema_mod_at_node(s, file, field), lo = v->first, hi = nd(s, file, lo)->next;
    return nd(s, file, lo)->kind == OZNI_N_Quantity && nd(s, file, hi)->kind == OZNI_N_Quantity &&
           ozni_sema_qty_of(s, mod, file, lo, &a, false) && ozni_sema_qty_of(s, mod, file, hi, &b, false) &&
           dims_equal(a.d, b.d) && ozni_rat_cmp(a.v.lo, b.v.hi) > 0;
  }
  return false;
}

bool ozni_sema_dims(sema *s, const char *over, const char *under, ozni_dimvec *out) {
  int a = dim_named(s, over), b = under != nullptr ? dim_named(s, under) : -1;
  memset(out, 0, sizeof *out);
  if (a < 0 || (under != nullptr && (b < 0 || b == a))) {
    return false;
  }
  out->e[a] = 1;
  if (b >= 0) {
    out->e[b] = -1;
  }
  return true;
}

bool ozni_sema_find(sema *s, const char *name, ozni_index *file, ozni_index *node) {
  ozni_index m, d;
  if (!ozni_project_find_estimates(s->pr, s->eval.mod, named(s, name), &m, &d)) {
    return false;
  }
  *file = mod_at(s, m)->file;
  *node = def_at(s, m, d)->node;
  return true;
}

static bool kitchen_read(const sema *s, const ozni_node *n) {
  const ozni_node *in = n->first != 0 ? nd(s, s->eval.file, n->first) : nullptr;
  if (in == nullptr || in->kind != OZNI_N_Member || in->first == 0) {
    return false;
  }
  const ozni_node *base = nd(s, s->eval.file, in->first);
  value local;
  if (base->kind != OZNI_N_Name || !str_is(S(s, base->text), "kitchen") ||
      (!s->eval.in_decl && ozni_sema_lookup_local(s, base->text, &local))) {
    return false;
  }
  return n->kind == OZNI_N_Member || (n->kind == OZNI_N_Call && str_is(S(s, in->text), "has") && in->next != 0);
}

static value eval_member(sema *s, const ozni_node *n) {
  const ozni_node *step = n;
  while (step->first != 0 && nd(s, s->eval.file, step->first)->kind == OZNI_N_Member) {
    step = nd(s, s->eval.file, step->first);
  }
  const ozni_node *base = step->first != 0 ? nd(s, s->eval.file, step->first) : nullptr;
  value bv;
  if (!s->eval.in_decl && base != nullptr && base->kind == OZNI_N_Name && ozni_sema_lookup_local(s, base->text, &bv)) {
    ozni_str args[2] = {S(s, base->text), S(s, step->text)};
    diag_node(s, OZNI_D_NAM_valueField, s->eval.file, step, args, 2);
    return unknown();
  }
  if (!kitchen_read(s, n)) {
    return unknown();
  }
  const ozni_node *inner = nd(s, s->eval.file, n->first);
  ozni_str read = src_text(s, s->eval.file, n);
  diag_node(s, OZNI_D_SCH_kitchenDependent, s->eval.file, n, &read, 1);
  if (s->config.knode == 0) {
    return unknown();
  }
  for (ozni_index k = 0; k < ozni_table_count(s->config.kentries); k++) {
    const kentry *e = ozni_table_get(s->config.kentries, k);
    if (e->name != inner->text) {
      continue;
    }
    value v = {.kind = V_QTY};
    if (ozni_sema_entry_field_named(s, e, n->text, &v.q)) {
      return v;
    }
    if (!ozni_sema_entry_states(s, e, n->text)) {
      ozni_str args[2] = {src_text(s, s->eval.file, inner), S(s, n->text)};
      diag_node(s, OZNI_D_NAM_valueField, s->eval.file, n, args, 2);
    }
    return unknown();
  }
  ozni_str args[2] = {S(s, nd(s, s->eval.file, inner->first)->text), S(s, inner->text)};
  diag_node(s, OZNI_D_NAM_valueField, s->eval.file, inner, args, 2);
  return unknown();
}

static const ozni_builtin builtins[] = {
#define OZNI_BUILTIN(n, count, first, second, result)                                                                \
  {OZNI_BI_##n, #n, count, {SORT_##first, SORT_##second}, RESULT_##result},
#include "builtins.def"
#undef OZNI_BUILTIN
};

const ozni_builtin *ozni_builtin_find(ozni_str name) {
  for (size_t k = 0; k < sizeof builtins / sizeof builtins[0]; k++) {
    if (str_is(name, builtins[k].name)) {
      return &builtins[k];
    }
  }
  return nullptr;
}

builtin_args ozni_builtin_args(sema *s, ozni_index file, const ozni_node *call, const ozni_builtin *b, bool report,
                               const builtin_use *use) {
  ozni_str name = ozni_sema_word(b->name);
  builtin_args out = {{0, 0}, 0, true};
  uint32_t written = 0;
  for (ozni_index arg = nd(s, file, call->first)->next; arg != 0; arg = nd(s, file, arg)->next) {
    const ozni_node *an = nd(s, file, arg);
    if (an->kind == OZNI_N_Annotation) {
      continue;
    }
    written++;
    if (an->kind != OZNI_N_NamedArg && out.given < b->count) {
      out.at[out.given] = arg;
      if (use->take != nullptr) {
        use->take(s, use->ctx, out.given, arg);
      }
      out.given++;
      continue;
    }
    ozni_index inner = an->kind == OZNI_N_NamedArg ? an->first : arg;
    if (inner != 0 && use->take != nullptr) {
      use->take(s, use->ctx, OZNI_BUILTIN_EXTRA, inner);
    }
    if (!report) {
      continue;
    }
    if (an->kind == OZNI_N_NamedArg) {
      ozni_str args[2] = {name, S(s, an->text)};
      diag_node(s, OZNI_D_NAM_unknownArgument, file, an, args, 2);
    } else {
      diag_node(s, OZNI_D_NAM_arity, file, an, &name, 1);
    }
    out.fits = false;
  }
  for (uint32_t k = 0; k < out.given && report; k++) {
    out.fits = use->fits(s, use->ctx, k, out.at[k]) && out.fits;
  }
  if (written < b->count) {
    if (out.fits && report) {
      diag_node(s, OZNI_D_NAM_arity, file, call, &name, 1);
    }
    out.fits = false;
  }
  return out;
}

typedef struct builtin_eval {
  const ozni_builtin *b;
  vessel_hint *vh;
  need_note *needs;
  value v[2];
} builtin_eval;

static void eval_builtin_arg(sema *s, void *ctx, uint32_t k, ozni_index arg) {
  builtin_eval *e = ctx;
  if (k != OZNI_BUILTIN_EXTRA) {
    if (e->b->sorts[k] != SORT_NONE) {
      e->v[k] = ozni_sema_eval(s, arg, e->vh, e->needs);
    }
    return;
  }
  value extra = ozni_sema_eval(s, arg, e->vh, e->needs);
  if (!s->eval.in_decl) {
    ozni_sema_refuse(s, &extra);
  }
}

static bool eval_builtin_fits(sema *s, void *ctx, uint32_t k, ozni_index arg) {
  builtin_eval *e = ctx;
  return ozni_sema_one_fits(s, e->b->sorts[k], arg, &e->v[k]);
}

static value eval_builtin(sema *s, const ozni_node *call, const ozni_builtin *b, vessel_hint *vh, need_note *needs) {
  builtin_eval e = {b, vh, needs, {unknown(), unknown()}};
  builtin_use use = {eval_builtin_arg, eval_builtin_fits, &e};
  builtin_args a = ozni_builtin_args(s, s->eval.file, call, b, !s->eval.in_decl, &use);
  bool fits = a.fits, two = b->result == RESULT_BOTH;
  value *v = e.v;
  if (fits && two && !s->eval.in_decl && v[0].kind == V_QTY && v[1].kind == V_QTY && v[0].q.known && v[1].q.known &&
      !dims_equal(v[0].q.d, v[1].q.d)) {
    ozni_str args[2] = {S(s, ozni_sema_dim_name_text(s, v[1].q.d)), S(s, ozni_sema_dim_name_text(s, v[0].q.d))};
    diag_node(s, OZNI_D_TYP_dimension, s->eval.file, nd(s, s->eval.file, a.at[1]), args, 2);
    fits = false;
  }
  if (s->eval.dry != 0) {
    return unknown();
  }
  if (!fits) {
    for (uint32_t k = 0; k < a.given && !s->eval.in_decl; k++) {
      if (b->id == OZNI_BI_split && b->sorts[k] == SORT_FOOD && v[k].kind == V_FOOD) {
        ozni_sema_consume(s, &v[k], s->eval.file, a.at[k]);
      } else {
        ozni_sema_mention(&v[k]);
      }
    }
    return unknown();
  }
  value l = v[0], r = v[1];
  switch (b->id) {
  case OZNI_BI_split:
    return eval_split(s, call, a.at[0], l, r);
  case OZNI_BI_volume: {
    value out = {.kind = V_QTY};
    const food *missing = nullptr;
    if (l.kind != V_FOOD) {
      return unknown();
    }
    if (!ozni_sema_to_volume(s, l.f, &out.q, &missing)) {
      if (needs == nullptr || !needs->volume_bound || missing == nullptr) {
        return unknown();
      }
      needs->volume_missing = needs->volume_missing != nullptr ? needs->volume_missing : l.f;
    }
    return out;
  }
  case OZNI_BI_ceil:
  case OZNI_BI_floor: {
    if (l.kind != V_QTY || !l.q.known) {
      return unknown();
    }
    bool up = b->id == OZNI_BI_ceil;
    l.q.v.lo = up ? ozni_rat_ceil(l.q.v.lo) : ozni_rat_floor(l.q.v.lo);
    l.q.v.hi = up ? ozni_rat_ceil(l.q.v.hi) : ozni_rat_floor(l.q.v.hi);
    return l;
  }
  case OZNI_BI_min:
  case OZNI_BI_max: {
    if (l.kind != V_QTY || r.kind != V_QTY || !l.q.known || !r.q.known || !dims_equal(l.q.d, r.q.d)) {
      return unknown();
    }
    bool mn = b->id == OZNI_BI_min;
    value out = l;
    out.q.v.lo = (ozni_rat_cmp(l.q.v.lo, r.q.v.lo) < 0) == mn ? l.q.v.lo : r.q.v.lo;
    out.q.v.hi = (ozni_rat_cmp(l.q.v.hi, r.q.v.hi) < 0) == mn ? l.q.v.hi : r.q.v.hi;
    return out;
  }
  case OZNI_BI_len: {
    if (l.kind != V_LIST || l.items == nullptr) {
      return unknown();
    }
    value out = {.kind = V_QTY};
    out.q.v.lo = out.q.v.hi = ozni_rat_int(ozni_table_count(l.items));
    out.q.known = true;
    return out;
  }
  }
  return unknown();
}

static value eval_range(sema *s, const ozni_node *n, vessel_hint *vh, need_note *needs) {
  value l = ozni_sema_eval(s, n->first, vh, needs),
        r = ozni_sema_eval(s, nd(s, s->eval.file, n->first)->next, vh, needs);
  if (l.kind != V_QTY || r.kind != V_QTY || !l.q.known || !r.q.known) {
    return unknown();
  }
  if (!dims_equal(l.q.d, r.q.d)) {
    ozni_str args[2] = {S(s, ozni_sema_dim_name_text(s, l.q.d)), S(s, ozni_sema_dim_name_text(s, r.q.d))};
    diag_node(s, OZNI_D_TYP_dimension, s->eval.file, n, args, 2);
    return unknown();
  }
  if (ozni_rat_cmp(l.q.v.lo, r.q.v.hi) > 0) {
    ozni_str arg = src_text(s, s->eval.file, n);
    diag_node(s, OZNI_D_TYP_reversedRange, s->eval.file, n, &arg, 1);
    return unknown();
  }
  value out = {.kind = V_QTY};
  out.q.v = (ozni_ival){l.q.v.lo, r.q.v.hi};
  out.q.d = l.q.d;
  out.q.known = true;
  return out;
}

static bool survey_evaluates(ozni_node_kind k) {
  return k == OZNI_N_Unstated || k == OZNI_N_Vague || k == OZNI_N_Bool || k == OZNI_N_Not || k == OZNI_N_Unary ||
         k == OZNI_N_Name || k == OZNI_N_Range || k == OZNI_N_Quantity || k == OZNI_N_Number ||
         k == OZNI_N_NumberRange || k == OZNI_N_String || k == OZNI_N_MlString || k == OZNI_N_List ||
         k == OZNI_N_Call || k == OZNI_N_Buy;
}

static value survey_node(sema *s, const ozni_node *n, vessel_hint *vh, need_note *needs) {
  if (n->kind == OZNI_N_Annotation || n->kind == OZNI_N_BindName || n->kind == OZNI_N_Ingredients) {
    return unknown();
  }
  if (n->kind == OZNI_N_Make) {
    return ozni_sema_eval_make(s, n, vh, needs, nullptr);
  }
  ozni_index mark = ozni_table_count(s->eval.scope);
  for (ozni_index c = n->first; c != 0; c = nd(s, s->eval.file, c)->next) {
    ozni_sema_eval(s, c, vh, needs);
  }
  if (n->kind == OZNI_N_Block) {
    ozni_table_truncate(s->eval.scope, mark);
  }
  value bound = {.kind = V_UNKNOWN, .skipped = s->eval.dry == 2};
  if (n->kind == OZNI_N_Let) {
    ozni_sema_bind(s, n->text, bound);
  }
  for (ozni_index c = n->kind == OZNI_N_LetTuple ? n->first : 0; c != 0; c = nd(s, s->eval.file, c)->next) {
    if (nd(s, s->eval.file, c)->kind == OZNI_N_BindName) {
      ozni_sema_bind(s, nd(s, s->eval.file, c)->text, bound);
    }
  }
  return unknown();
}

static void survey(sema *s, ozni_index node, bool starved, vessel_hint *vh, need_note *needs) {
  uint8_t outer = s->eval.dry;
  s->eval.dry = starved ? 2 : 1;
  if (node != 0) {
    ozni_sema_eval(s, node, vh, needs);
  }
  s->eval.dry = outer;
}

static value eval_inner(sema *s, ozni_index node, vessel_hint *vh, need_note *needs, const alt_note *alt) {
  const ozni_node *n = nd(s, s->eval.file, node);
  if (s->eval.dry != 0 && !survey_evaluates(n->kind)) {
    return survey_node(s, n, vh, needs);
  }
  if (n->kind == OZNI_N_Unstated) {
    return (value){.kind = V_UNKNOWN, .unstated = true};
  }
  if (n->kind == OZNI_N_Vague) {
    return (value){.kind = V_UNKNOWN, .vague = true};
  }
  if (n->kind == OZNI_N_Bool) {
    return (value){.kind = V_BOOL, .b = str_is(S(s, n->text), "true")};
  }
  if (n->kind == OZNI_N_Not && n->first != 0) {
    value v = ozni_sema_eval(s, n->first, vh, needs);
    if (v.kind == V_BOOL) {
      v.b = !v.b;
    }
    return v;
  }
  if (n->kind == OZNI_N_Unary && n->first != 0) {
    value v = ozni_sema_eval(s, n->first, vh, needs);
    if (v.kind == V_QTY && v.q.known && str_is(S(s, n->text), "-")) {
      ozni_rat lo = ozni_rat_neg(v.q.v.hi), hi = ozni_rat_neg(v.q.v.lo);
      v.q.v = (ozni_ival){lo, hi};
    }
    return v;
  }
  if (n->kind == OZNI_N_Member) {
    return eval_member(s, n);
  }
  if (n->kind == OZNI_N_Name) {
    value v;
    if (str_is(S(s, n->text), "_")) {
      report_hole(s, s->eval.file, n, nullptr);
      return unknown();
    }
    if (ozni_sema_lookup_local(s, n->text, &v)) {
      if (s->eval.dry == 2) {
        ozni_sema_mention(&v);
      }
      return v;
    }
    ozni_index file, def;
    if (ozni_sema_find_def(s, n->text, &file, &def)) {
      return unknown();
    }
    return (value){.kind = V_ENUM, .name = n->text};
  }
  if (n->kind == OZNI_N_Range && n->first != 0 && nd(s, s->eval.file, n->first)->next != 0) {
    return eval_range(s, n, vh, needs);
  }
  if (n->kind == OZNI_N_Quantity) {
    value v = {.kind = V_QTY};
    if (!ozni_sema_qty_of(s, s->eval.mod, s->eval.file, node, &v.q, true)) {
      return unknown();
    }
    return v;
  }
  if (n->kind == OZNI_N_Number || n->kind == OZNI_N_NumberRange) {
    value v = {.kind = V_QTY};
    ozni_str t = S(s, n->text);
    if (!ozni_sema_ival_parse(t.p, t.len, &v.q.v)) {
      diag_node(s, OZNI_D_TYP_undeterminedValue, s->eval.file, n, &t, 1);
      return unknown();
    }
    if (ozni_rat_cmp(v.q.v.lo, v.q.v.hi) > 0) {
      diag_node(s, OZNI_D_TYP_reversedRange, s->eval.file, n, &t, 1);
      return unknown();
    }
    v.q.known = true;
    return v;
  }
  if (n->kind == OZNI_N_String || n->kind == OZNI_N_MlString) {
    return (value){.kind = V_STR, .name = n->text};
  }
  if (n->kind == OZNI_N_Binary) {
    return eval_binary(s, n, vh, needs);
  }
  if (n->kind == OZNI_N_Make) {
    return ozni_sema_eval_make(s, n, vh, needs, alt);
  }
  if (n->kind == OZNI_N_Buy) {
    return ozni_sema_eval_buy(s, n, vh, needs);
  }
  if (n->kind == OZNI_N_Choose) {
    return ozni_sema_eval_choose(s, n, vh, needs);
  }
  if (n->kind == OZNI_N_Assemble) {
    return ozni_sema_eval_assemble(s, n, node, vh, needs);
  }
  if (n->kind == OZNI_N_List) {
    value v = {.kind = V_LIST};
    v.items = ozni_sema_list_new(s);
    for (ozni_index c = n->first; v.items != nullptr && c != 0; c = nd(s, s->eval.file, c)->next) {
      if (nd(s, s->eval.file, c)->kind == OZNI_N_Annotation) {
        continue;
      }
      value item = ozni_sema_eval(s, c, vh, needs);
      ozni_sema_list_push(s, v.items, &item, s->eval.file, c);
    }
    return v;
  }
  if (n->kind == OZNI_N_Call && n->first != 0) {
    const ozni_node *callee = nd(s, s->eval.file, n->first);
    ozni_index afile, anode, cname = ozni_sema_callee_name(s, s->eval.file, n->first);
    if (callee->kind == OZNI_N_Name && str_is(S(s, callee->text), "_")) {
      value subj = unknown();
      bool first = true;
      for (ozni_index c = callee->next; c != 0; c = nd(s, s->eval.file, c)->next) {
        value arg;
        if (nd(s, s->eval.file, c)->kind == OZNI_N_Annotation) {
          continue;
        }
        arg = ozni_sema_eval(s, c, vh, needs);
        ozni_sema_refuse(s, &arg);
        if (first) {
          subj = arg;
          first = false;
        }
      }
      report_hole(s, s->eval.file, callee, &subj);
      return unknown();
    }
    if (cname != 0 && ozni_sema_find_def(s, cname, &afile, &anode) && nd(s, afile, anode)->kind == OZNI_N_Action) {
      if (s->eval.dry == 0 && callee->span.start == n->span.start && callee->next != 0) {
        const ozni_node *subj = nd(s, s->eval.file, callee->next);
        ozni_buf canon = {.a = s->c->allocator};
        ozni_str sub = src_text(s, s->eval.file, subj);
        ozni_buf_put(&canon, sub.p, sub.len);
        ozni_buf_puts(&canon, " |> ");
        ozni_str cal = src_text(s, s->eval.file, callee);
        ozni_buf_put(&canon, cal.p, cal.len);
        if (subj->next != 0) {
          ozni_buf_puts(&canon, "(");
          bool first = true;
          for (ozni_index a = subj->next; a != 0; a = nd(s, s->eval.file, a)->next) {
            if (nd(s, s->eval.file, a)->kind == OZNI_N_Annotation) {
              continue;
            }
            if (!first) {
              ozni_buf_puts(&canon, ", ");
            }
            first = false;
            ozni_str at = src_text(s, s->eval.file, nd(s, s->eval.file, a));
            ozni_buf_put(&canon, at.p, at.len);
          }
          ozni_buf_puts(&canon, ")");
        }
        ozni_str args[2] = {src_text(s, s->eval.file, n), {canon.p != nullptr ? canon.p : "", (uint32_t)canon.len}};
        diag_node(s, OZNI_D_ASM_callForm, s->eval.file, n, args, 2);
        ozni_buf_discard(&canon);
      }
      return ozni_sema_call_action(s, s->eval.file, node, afile, anode, vh, needs);
    }
    const ozni_builtin *b = callee->kind == OZNI_N_Name ? ozni_builtin_find(S(s, callee->text)) : nullptr;
    if (b != nullptr) {
      return eval_builtin(s, n, b, vh, needs);
    }
    if (s->eval.dry == 0 && kitchen_read(s, n)) {
      value out = {.kind = V_BOOL, .b = s->config.knode == 0};
      const ozni_node *want = nd(s, s->eval.file, callee->next);
      ozni_str read = src_text(s, s->eval.file, n);
      diag_node(s, OZNI_D_SCH_kitchenDependent, s->eval.file, n, &read, 1);
      for (ozni_index k = 0; s->config.knode != 0 && k < ozni_table_count(s->config.kentries); k++) {
        const kentry *e = ozni_table_get(s->config.kentries, k);
        out.b = out.b ||
                (ozni_sema_entry_units(s, e) != 0 && ozni_sema_kind_has(s, e->kfile, e->knode, s->eval.file, want, 0));
      }
      return out;
    }
    if (callee->kind == OZNI_N_Member) {
      const ozni_node *step = callee;
      while (step->first != 0 && nd(s, s->eval.file, step->first)->kind == OZNI_N_Member) {
        step = nd(s, s->eval.file, step->first);
      }
      const ozni_node *base = step->first != 0 ? nd(s, s->eval.file, step->first) : nullptr;
      value bv;
      if (base != nullptr && base->kind == OZNI_N_Name && ozni_sema_lookup_local(s, base->text, &bv)) {
        ozni_str args[2] = {S(s, base->text), S(s, step->text)};
        diag_node(s, OZNI_D_NAM_methodCall, s->eval.file, step, args, 2);
      }
    }
    if (!s->eval.in_decl && cname != 0 && ozni_sema_find_def(s, cname, &afile, &anode)) {
      const char *word = ozni_decl_word(nd(s, afile, anode)->kind);
      ozni_str args[2] = {S(s, cname), {word, (uint32_t)strlen(word)}};
      diag_node(s, OZNI_D_NAM_notCallable, s->eval.file, callee, args, 2);
    }
    for (ozni_index c = callee->next; c != 0; c = nd(s, s->eval.file, c)->next) {
      value arg = ozni_sema_eval(s, c, vh, needs);
      ozni_sema_refuse(s, &arg);
    }
    return unknown();
  }
  return unknown();
}

bool ozni_sema_amount_dims(sema *s, ozni_dimvec d) {
  static const ozni_lang names[] = {LANG_ID(Mass), LANG_ID(Volume), LANG_ID(Count)};
  for (size_t k = 0; k < sizeof names / sizeof names[0]; k++) {
    int dim = dim_named(s, ozni_lang_name(names[k]));
    ozni_dimvec want = {{0}};
    if (dim >= 0) {
      want.e[dim] = 1;
      if (dims_equal(d, want)) {
        return true;
      }
    }
  }
  return false;
}

bool ozni_sema_serving_count(sema *s, ozni_qty *out) {
  if (s->eval.servings_bad) {
    return false;
  }
  ozni_qty q = s->eval.servings;
  ozni_index sf = s->config.ofile;
  ozni_index sv = s->config.onode != 0 ? ozni_sema_options_value(s, ozni_sema_intern(s, "servings", 8), &sf) : 0;
  if (!q.known && (sv == 0 || !ozni_sema_value_qty(s, sf, sv, &q) || !q.known)) {
    return false;
  }
  int count = dim_named(s, LANG(Count));
  if (count >= 0 && q.d.e[count] == 1) {
    q.d.e[count] = 0;
  }
  if (!ozni_sema_dimensionless(q.d)) {
    return false;
  }
  *out = q;
  return true;
}

static void take_cause(sema *s, ozni_index file, ozni_index decl, ozni_safety_cause *best, bool *found) {
  ozni_safety_cause here;
  if (ozni_safety_broken(s->pr, file, decl, &here) && (!*found || ozni_safety_before(s->pr, &here, best))) {
    *best = here;
    *found = true;
  }
}

static void broken_walk(sema *s, ozni_index file, ozni_index decl, ozni_safety_cause *best, bool *found,
                        uint32_t depth) {
  take_cause(s, file, decl, best, found);
  const ozni_node *n = nd(s, file, decl);
  for (ozni_index c = depth <= OZNI_LV_typeDepth ? n->first : 0; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *cn = nd(s, file, c);
    bool members = n->kind == OZNI_N_Alias && cn->kind == OZNI_N_UnionType;
    for (ozni_index m = members ? cn->first : c; m != 0; m = members ? nd(s, file, m)->next : 0) {
      const ozni_node *mn = nd(s, file, m);
      ozni_index tf, tn;
      if (mn->kind == OZNI_N_TypeRef && !ozni_project_cyclic(s->pr, file, decl) &&
          ozni_sema_find_from(s, file, mn->text, &tf, &tn) &&
          (nd(s, tf, tn)->kind == OZNI_N_Trait || nd(s, tf, tn)->kind == OZNI_N_Kind ||
           nd(s, tf, tn)->kind == OZNI_N_Alias)) {
        broken_walk(s, tf, tn, best, found, depth + 1);
      }
    }
  }
  ozni_index leaves = n->kind == OZNI_N_Ingredient ? field_first(s, file, decl, OZNI_F_ingredient_leaves) : 0;
  for (ozni_index d = leaves != 0 ? nd(s, file, leaves)->first : 0; d != 0; d = nd(s, file, d)->next) {
    ozni_index df, dn;
    if (nd(s, file, d)->kind == OZNI_N_Name && ozni_sema_find_from(s, file, nd(s, file, d)->text, &df, &dn) &&
        nd(s, df, dn)->kind == OZNI_N_Dirt) {
      take_cause(s, df, dn, best, found);
    }
  }
}

bool ozni_sema_decl_cause(sema *s, ozni_index file, ozni_index decl, ozni_safety_cause *cause) {
  bool found = false;
  if (ozni_safety_count(s->pr) > 0) {
    broken_walk(s, file, decl, cause, &found, 0);
  }
  return found;
}

void ozni_sema_report_unknown(sema *s, ozni_index what, ozni_index file, const ozni_node *at,
                              const ozni_safety_cause *cause) {
  if (s->eval.quiet > 0) {
    return;
  }
  const char *code = ozni_diag_code(cause->id);
  ozni_str args[2] = {S(s, what), {code, (uint32_t)strlen(code)}};
  ozni_sema_diag_once_at(s, OZNI_D_SAF_safetyUnknown, file, at->span.start, at->span.end, args, 2);
}

void ozni_sema_food_unknown(sema *s, const food *f, ozni_index what, const ozni_node *at, ozni_span written) {
  ozni_safety_cause cause, other;
  bool found = f->file == NONE ? ozni_safety_cause_in(s->pr, written, &cause)
                               : ozni_sema_decl_cause(s, f->file, f->node, &cause);
  ozni_index af, an;
  if (ozni_sema_find_from(s, s->eval.file, what, &af, &an) && nd(s, af, an)->kind == OZNI_N_Alias &&
      ozni_sema_decl_cause(s, af, an, &other) && (!found || ozni_safety_before(s->pr, &other, &cause))) {
    cause = other;
    found = true;
  }
  for (uint32_t k = 0; k < f->ncands; k++) {
    if (f->cands[k].file != NONE && ozni_sema_decl_cause(s, f->cands[k].file, f->cands[k].node, &other) &&
        (!found || ozni_safety_before(s->pr, &other, &cause))) {
      cause = other;
      found = true;
    }
  }
  if (found) {
    ozni_sema_report_unknown(s, what, s->eval.file, at, &cause);
  }
}

static void eval_ingredients(sema *s, const ozni_node *n, vessel_hint *vh, need_note *needs) {
  for (ozni_index it = n->first; it != 0 && !s->c->limit_hit; it = nd(s, s->eval.file, it)->next) {
    const ozni_node *item = nd(s, s->eval.file, it);
    if (!ozni_sema_tick(s, s->eval.file, item)) {
      return;
    }
    ozni_index type = 0, amount = 0, tnode = 0;
    for (ozni_index c = item->first; c != 0; c = nd(s, s->eval.file, c)->next) {
      const ozni_node *cn = nd(s, s->eval.file, c);
      if (cn->kind == OZNI_N_TypeRef) {
        type = cn->text;
        tnode = c;
      } else if (cn->kind != OZNI_N_Annotation) {
        amount = c;
      }
    }
    if (type == 0) {
      if (S(s, item->text).len == 0) {
        continue;
      }
      type = ozni_sema_capitalized(s, item->text);
    }
    food *f = tnode != 0 ? ozni_sema_food_typed(s, s->eval.file, tnode, true, 0) : ozni_sema_food_new(s, type);
    if (f == nullptr) {
      return;
    }
    uint32_t wstart, wend;
    name_span(item, S(s, item->text), &wstart, &wend);
    ozni_sema_food_unknown(s, f, tnode != 0 ? nd(s, s->eval.file, tnode)->text : type, item,
                           tnode != 0 ? nd(s, s->eval.file, tnode)->span : (ozni_span){s->eval.file, wstart, wend});
    if (tnode == 0 && f->file != NONE) {
      ozni_sema_add_contains_traits(s, f, f->file, f->node, 0);
    }
    ozni_sema_collect_allergens(s, f);
    bool per = amount != 0 && nd(s, s->eval.file, amount)->kind == OZNI_N_PerServing;
    ozni_index expr = per ? nd(s, s->eval.file, amount)->first : amount;
    bool stated = expr != 0 && nd(s, s->eval.file, expr)->kind == OZNI_N_Vague;
    uint8_t amount_origin = stated ? RO_VAGUE : RO_NULL;
    if (stated) {
      f->vague = true;
      if (!ozni_sema_record_on(s, mod_at(s, s->eval.mod))) {
        ozni_str arg = S(s, item->text);
        diag_node(s, OZNI_D_TYP_vagueAmount, s->eval.file, nd(s, s->eval.file, expr), &arg, 1);
      }
    } else if (expr != 0) {
      value v = ozni_sema_eval(s, expr, vh, needs);
      f->unstated = v.unstated && !per;
      stated = v.kind == V_QTY || v.unstated;
      amount_origin = v.unstated ? RO_UNSTATED : v.kind == V_QTY ? RO_STATED : RO_NULL;
      if (v.kind == V_QTY && v.q.known && ozni_sema_amount_dims(s, v.q.d) &&
          ozni_rat_cmp(v.q.v.lo, ozni_rat_int(0)) <= 0) {
        ozni_str args[2] = {S(s, item->text), src_text(s, s->eval.file, nd(s, s->eval.file, amount))};
        diag_node(s, OZNI_D_TYP_nonPositiveAmount, s->eval.file, nd(s, s->eval.file, amount), args, 2);
      }
      ozni_qty servings;
      if (per && v.kind == V_QTY && v.q.known && !ozni_sema_serving_count(s, &servings)) {
        if (!s->eval.servings_bad) {
          diag_node(s, OZNI_D_TYP_servingsUnknown, s->eval.file, nd(s, s->eval.file, amount), nullptr, 0);
        }
        v = unknown();
      } else if (per && v.kind == V_QTY && v.q.known && !ozni_sema_ival_mul(v.q.v, servings.v, &v.q.v)) {
        v = unknown();
      }
      if (v.kind == V_QTY && v.q.known && !ozni_sema_amount_dims(s, v.q.d)) {
        ozni_str args[2] = {S(s, ozni_sema_dim_name_text(s, v.q.d)), S(s, named(s, LANG(Mass)))};
        diag_node(s, OZNI_D_TYP_dimension, s->eval.file, nd(s, s->eval.file, amount), args, 2);
      } else if (v.kind == V_QTY && v.q.known) {
        f->amount = v.q;
      }
    }
    ozni_sema_rslot_add(s, (rslot){RS_INGREDIENT, RO_STATED, item->text, 0, 0, s->eval.file, it});
    ozni_sema_rslot_add(s, (rslot){RS_AMOUNT, amount_origin, item->text, 0, 0, s->eval.file, it});
    if (!stated && ozni_sema_record_on(s, mod_at(s, s->eval.mod))) {
      ozni_str arg = S(s, item->text);
      diag_node(s, OZNI_D_REC_amountMissing, s->eval.file, item, &arg, 1);
    }
    f->in_label = item->text;
    value fv = {.kind = V_FOOD, .f = f, .ref = item->text};
    if (ozni_key_first(s->pr, s->eval.file, n->first, it)) {
      ozni_sema_bind(s, item->text, fv);
    }
    uint32_t name_end = item->name_end > item->name_start ? item->name_end : item->span.start + S(s, item->text).len;
    uint32_t name_start = item->name_end > item->name_start ? item->name_start : item->span.start;
    ozni_sema_track(s, &fv, (ozni_span){s->eval.file, name_start, name_end}, item->text);
    decl_ing di = {item->text, f};
    if (s->irb.decl_ings != nullptr && !ozni_table_push(s->irb.decl_ings, &di, nullptr)) {
      s->c->oom = true;
    }
    note_value(s, item->text, f);
    if (ozni_sema_narrating(s)) {
      ozni_buf_puts(&s->narration, "  ");
      ozni_str nm = S(s, item->text);
      ozni_buf_put(&s->narration, nm.p, nm.len);
      ozni_buf_puts(&s->narration, " : ");
      ozni_sema_put_food_line(s, &s->narration, f);
      ozni_buf_puts(&s->narration, "\n");
    }
  }
}

static void ozni_sema_label(food *f, ozni_index name, ozni_span span) {
  if (f != nullptr && f->label == 0) {
    f->label = name;
    f->label_span = span;
  }
}

static void tick_annotations(sema *s, const ozni_node *n) {
  for (ozni_index c = n->first; c != 0; c = nd(s, s->eval.file, c)->next) {
    if (nd(s, s->eval.file, c)->kind == OZNI_N_Annotation) {
      ozni_sema_tick(s, s->eval.file, nd(s, s->eval.file, c));
    }
  }
}

static void eval_scoped(sema *s, ozni_index block, vessel_hint *vh, need_note *needs) {
  ozni_index mark = ozni_table_count(s->eval.scope);
  ozni_sema_eval_nested(s, block, vh, needs);
  ozni_table_truncate(s->eval.scope, mark);
}

static void kitchen_gap(sema *s, ozni_index node, bool report, ozni_index *read, bool *carried) {
  const ozni_node *n = nd(s, s->eval.file, node);
  value v;
  if (n->kind == OZNI_N_Annotation || n->kind == OZNI_N_BindName || n->kind == OZNI_N_Block) {
    return;
  }
  if (n->kind == OZNI_N_Name) {
    *carried = *carried || (ozni_sema_lookup_local(s, n->text, &v) && v.skipped);
    return;
  }
  if (kitchen_read(s, n)) {
    *read = *read != 0 ? *read : node;
    if (report) {
      ozni_str text = src_text(s, s->eval.file, n);
      diag_node(s, OZNI_D_SCH_kitchenDependent, s->eval.file, n, &text, 1);
    }
    return;
  }
  ozni_index c = n->kind == OZNI_N_Call && n->first != 0 ? nd(s, s->eval.file, n->first)->next : n->first;
  for (; c != 0 && n->kind != OZNI_N_Member; c = nd(s, s->eval.file, c)->next) {
    kitchen_gap(s, c, report, read, carried);
  }
}

void ozni_sema_leave_unevaluated(sema *s) {
  ozni_sema_mention(&s->eval.last);
  s->eval.last = unknown();
  s->eval.last_node = 0;
  s->eval.broken = true;
}

static bool kitchen_skips(sema *s, ozni_index stmt, ozni_index expr, vessel_hint *vh, need_note *needs) {
  ozni_index read = 0;
  bool carried = false;
  if (s->config.knode != 0) {
    return false;
  }
  kitchen_gap(s, expr, false, &read, &carried);
  if (read == 0 && !carried) {
    return false;
  }
  kitchen_gap(s, expr, true, &read, &carried);
  if (read != 0 && s->eval.entry_run) {
    ozni_str arg = src_text(s, s->eval.file, nd(s, s->eval.file, read));
    diag_node(s, OZNI_D_ASM_notEvaluated, s->eval.file, nd(s, s->eval.file, stmt), &arg, 1);
  }
  survey(s, stmt, true, vh, needs);
  ozni_sema_leave_unevaluated(s);
  s->eval.kitchen_missed = true;
  return true;
}

static bool reported_in(const sema *s, const ozni_node *n) {
  for (ozni_index k = 0; k < ozni_table_count(s->c->diags); k++) {
    const ozni_diag *d = ozni_table_get(s->c->diags, k);
    if (d->span.file == s->eval.file && d->span.start >= n->span.start && d->span.end <= n->span.end &&
        d->id != OZNI_D_SCH_kitchenDependent && d->id != OZNI_D_TYP_servingsUnknown) {
      return true;
    }
  }
  for (ozni_index k = 0; s->asks.unstated_times != nullptr && k < ozni_table_count(s->asks.unstated_times); k++) {
    const unstated_time *held = ozni_table_get(s->asks.unstated_times, k);
    if (held->file == s->eval.file && held->at->span.start >= n->span.start && held->at->span.end <= n->span.end) {
      return true;
    }
  }
  return false;
}

static bool reads_servings(const sema *s, ozni_index node) {
  const ozni_node *n = nd(s, s->eval.file, node);
  value v;
  if (n->kind == OZNI_N_Name) {
    return str_is(S(s, n->text), "servings") && !ozni_sema_lookup_local(s, n->text, &v);
  }
  for (ozni_index c = n->first; c != 0; c = nd(s, s->eval.file, c)->next) {
    if (reads_servings(s, c)) {
      return true;
    }
  }
  return false;
}

static bool servings_missed(const sema *s, ozni_index expr) {
  return reads_servings(s, expr) && !reported_in(s, nd(s, s->eval.file, expr));
}

static bool closed(sema *s, ozni_index node) {
  const ozni_node *n = nd(s, s->eval.file, node);
  ozni_node_kind k = n->kind;
  value v;
  ozni_index df, dn;
  if (k == OZNI_N_Name) {
    return ozni_sema_lookup_local(s, n->text, &v)
               ? v.kind != V_UNKNOWN
               : ozni_sema_find_def(s, n->text, &df, &dn) || ozni_sema_value_name(s, n->text);
  }
  if (k == OZNI_N_Quantity || k == OZNI_N_Number || k == OZNI_N_NumberRange || k == OZNI_N_String ||
      k == OZNI_N_MlString || k == OZNI_N_Bool) {
    return true;
  }
  if (k != OZNI_N_Binary && k != OZNI_N_Unary && k != OZNI_N_Not && k != OZNI_N_Range && k != OZNI_N_List) {
    return false;
  }
  for (ozni_index c = n->first; c != 0; c = nd(s, s->eval.file, c)->next) {
    if (!closed(s, c)) {
      return false;
    }
  }
  return true;
}

static void undecided(sema *s, ozni_index expr, const value *v, const char *want, bool starved) {
  const ozni_node *n = nd(s, s->eval.file, expr);
  if (starved) {
    if (!s->eval.servings_bad) {
      diag_node(s, OZNI_D_TYP_servingsUnknown, s->eval.file, n, nullptr, 0);
    }
    ozni_sema_leave_unevaluated(s);
    return;
  }
  const char *found = ozni_sema_found_word(s, s->eval.file, expr, v);
  if (found == nullptr && v->kind == V_UNKNOWN && closed(s, expr) && !reported_in(s, n)) {
    found = ozni_sema_kind_word(V_UNKNOWN);
  }
  if (found != nullptr) {
    ozni_str args[2] = {ozni_sema_word(want), ozni_sema_word(found)};
    diag_node(s, OZNI_D_TYP_type, s->eval.file, n, args, 2);
  }
}

static void eval_if(sema *s, ozni_index node, vessel_hint *vh, need_note *needs) {
  const ozni_node *n = nd(s, s->eval.file, node);
  if (!ozni_sema_tick(s, s->eval.file, n) || n->first == 0 || kitchen_skips(s, node, n->first, vh, needs)) {
    return;
  }
  value cond = ozni_sema_eval(s, n->first, vh, needs);
  ozni_index then = nd(s, s->eval.file, n->first)->next;
  ozni_index other = then != 0 ? nd(s, s->eval.file, then)->next : 0;
  if (cond.kind != V_BOOL) {
    bool starved = servings_missed(s, n->first);
    survey(s, then, starved, vh, needs);
    survey(s, other, starved, vh, needs);
    undecided(s, n->first, &cond, "Bool", starved);
    return;
  }
  ozni_index pick = cond.b ? then : other;
  survey(s, cond.b ? other : then, false, vh, needs);
  if (pick != 0 && nd(s, s->eval.file, pick)->kind == OZNI_N_If) {
    eval_if(s, pick, vh, needs);
  } else if (pick != 0) {
    eval_scoped(s, pick, vh, needs);
  }
}

static bool count_of(sema *s, const value *v, uint32_t *out) {
  int count = dim_named(s, LANG(Count));
  ozni_dimvec d = v->q.d;
  if (count >= 0 && d.e[count] == 1) {
    d.e[count] = 0;
  }
  if (v->kind != V_QTY || !v->q.known || !ozni_sema_dimensionless(d) || ozni_rat_cmp(v->q.v.lo, v->q.v.hi) != 0 ||
      v->q.v.lo.den != 1 || v->q.v.lo.num < 0 || v->q.v.lo.num > 100000) {
    return false;
  }
  *out = (uint32_t)v->q.v.lo.num;
  return true;
}

static void eval_repeat(sema *s, ozni_index node, vessel_hint *vh, need_note *needs) {
  const ozni_node *n = nd(s, s->eval.file, node);
  if (!ozni_sema_tick(s, s->eval.file, n) || n->first == 0 || kitchen_skips(s, node, n->first, vh, needs)) {
    return;
  }
  value count = ozni_sema_eval(s, n->first, vh, needs);
  ozni_index body = nd(s, s->eval.file, n->first)->next;
  uint32_t times = 0;
  if (!count_of(s, &count, &times)) {
    bool starved = servings_missed(s, n->first);
    survey(s, body, starved, vh, needs);
    count.kind = count.kind == V_QTY ? V_UNDECIDED : count.kind;
    undecided(s, n->first, &count, LANG(Count), starved);
    return;
  }
  if (times == 0) {
    survey(s, body, false, vh, needs);
  }
  s->eval.untracked++;
  for (uint32_t k = 0; k < times && body != 0 && !s->c->limit_hit && !s->c->oom; k++) {
    eval_scoped(s, body, vh, needs);
  }
  s->eval.untracked--;
}

static ozni_index group_of(sema *s, const ozni_node *stmt, ozni_index outer) {
  for (ozni_index c = stmt->first; c != 0; c = nd(s, s->eval.file, c)->next) {
    const ozni_node *an = nd(s, s->eval.file, c);
    if (an->kind == OZNI_N_Annotation && str_is(S(s, an->text), "group") && an->first != 0) {
      return nd(s, s->eval.file, an->first)->text;
    }
  }
  return outer;
}

static void use_within(sema *s, ozni_index holder, ozni_index name, const value *v) {
  for (ozni_index c = nd(s, s->eval.file, holder)->first; c != 0; c = nd(s, s->eval.file, c)->next) {
    const ozni_node *an = nd(s, s->eval.file, c);
    ozni_qty q;
    if (an->kind != OZNI_N_Annotation || !str_is(S(s, an->text), "useWithin") || an->first == 0 ||
        !ozni_annotation_first(s->pr, s->eval.mod, s->eval.file, holder, c) ||
        !ozni_sema_qty_of(s, s->eval.mod, s->eval.file, an->first, &q, false)) {
      continue;
    }
    ozni_dimvec time = {{0}};
    int dim = ozni_sema_dim_index(s, named(s, LANG(Time)));
    if (dim >= 0) {
      time.e[dim] = 1;
    }
    if (!dims_equal(q.d, time) || v->kind != V_FOOD || v->f == nullptr) {
      continue;
    }
    if (v->f->in_label != 0) {
      ozni_str arg = S(s, an->text);
      diag_node(s, OZNI_D_TYP_annotationTarget, s->eval.file, an, &arg, 1);
      continue;
    }
    use_limit lim = {v->f->irn, q.v.hi, s->eval.file, c, name, holder};
    if (v->f->irn != 0 && !ozni_table_push(s->plates.use_limits, &lim, nullptr)) {
      s->c->oom = true;
    }
  }
}

static void count_statement(sema *s, ozni_index file, ozni_index node) {
  if (s->recs.stmt_counts == nullptr || !s->eval.entry_is_recipe) {
    return;
  }
  for (ozni_index k = 0; k < ozni_table_count(s->recs.stmt_counts); k++) {
    stmt_count *c = ozni_table_at(s->recs.stmt_counts, k);
    if (c->file == file && c->node == node) {
      c->n++;
      return;
    }
  }
  stmt_count c = {file, node, 1};
  if (!ozni_table_push(s->recs.stmt_counts, &c, nullptr)) {
    s->c->oom = true;
  }
}

uint32_t ozni_sema_statement_count(const sema *s, ozni_index file, ozni_index node) {
  for (ozni_index k = 0; s->recs.stmt_counts != nullptr && k < ozni_table_count(s->recs.stmt_counts); k++) {
    const stmt_count *c = ozni_table_get(s->recs.stmt_counts, k);
    if (c->file == file && c->node == node) {
      return c->n;
    }
  }
  return 1;
}

static bool value_fits(sema *s, ozni_index node, const value *v, bool bound) {
  if (v->kind == V_LIST) {
    return ozni_sema_foods_fit(s, s->eval.file, node, v);
  }
  if (v->kind == V_FOOD || v->kind == V_QTY || v->kind == V_BOOL || v->kind == V_TUPLE || v->kind == V_UNDECIDED ||
      v->kind == V_CHOICE || (v->kind == V_NONE && (!bound || nd(s, s->eval.file, node)->kind == OZNI_N_Make))) {
    return true;
  }
  const char *found = ozni_sema_found_word(s, s->eval.file, node, v);
  ozni_sema_sort_error(s, (sort){.kind = SORT_VALUE}, s->eval.file, node, found);
  return found == nullptr;
}

static void count_error(sema *s, const ozni_node *at, uint32_t given, uint32_t named) {
  ozni_buf gb = {.a = s->c->allocator}, nb = {.a = s->c->allocator};
  ozni_buf_putu(&gb, given);
  ozni_buf_putu(&nb, named);
  if (gb.failed || nb.failed) {
    s->c->oom = true;
  } else {
    ozni_str args[2] = {{gb.p, (uint32_t)gb.len}, {nb.p, (uint32_t)nb.len}};
    ozni_sema_diag(s, OZNI_D_TYP_type, s->eval.file, at->name_start, at->name_end, args, 2);
  }
  ozni_buf_discard(&gb);
  ozni_buf_discard(&nb);
}

bool ozni_sema_failed(const sema *s, const value *v) {
  return s->eval.cframe == nullptr && v->kind == V_UNKNOWN && !v->unstated && !v->vague;
}

void ozni_sema_eval_nested(sema *s, ozni_index block, vessel_hint *vh, need_note *needs) {
  const ozni_node *bn = nd(s, s->eval.file, block);
  if (!ozni_sema_enter(s, s->eval.file, bn) || !ozni_sema_tick(s, s->eval.file, bn)) {
    s->eval.depth--;
    return;
  }
  for (ozni_index st = bn->first; st != 0 && !s->c->oom && !s->c->limit_hit; st = nd(s, s->eval.file, st)->next) {
    const ozni_node *n = nd(s, s->eval.file, st);
    if (s->eval.cframe == nullptr && s->eval.make_depth == 0) {
      s->recs.stmt_file = s->eval.file;
      s->recs.stmt_node = st;
      count_statement(s, s->eval.file, st);
    }
    if (n->kind == OZNI_N_Ingredients) {
      if (ozni_key_first(s->pr, s->eval.file, bn->first, st) && ozni_sema_tick(s, s->eval.file, n)) {
        eval_ingredients(s, n, vh, needs);
      }
    } else if (n->kind == OZNI_N_Let) {
      if (!ozni_sema_tick(s, s->eval.file, n)) {
        break;
      }
      if (kitchen_skips(s, st, st, vh, needs)) {
        continue;
      }
      tick_annotations(s, n);
      ozni_index outer_group = s->irb.group_key;
      s->irb.group_key = group_of(s, n, outer_group);
      ozni_index vessel_ann = 0;
      for (ozni_index c = n->first != 0 ? nd(s, s->eval.file, n->first)->next : 0; c != 0;
           c = nd(s, s->eval.file, c)->next) {
        const ozni_node *an = nd(s, s->eval.file, c);
        if (vessel_ann == 0 && an->kind == OZNI_N_Annotation &&
            (str_is(S(s, an->text), "sameVessel") || str_is(S(s, an->text), "newVessel"))) {
          vessel_ann = c;
          vh->note = str_is(S(s, an->text), "sameVessel") ? 1 : 2;
        }
      }
      vh->file = s->eval.file;
      vh->node = vessel_ann != 0 ? n->first : 0;
      vh->ok = false;
      value v = n->first != 0 ? ozni_sema_eval(s, n->first, vh, needs) : unknown();
      if (n->first != 0 && !value_fits(s, n->first, &v, true)) {
        v = unknown();
      }
      ozni_sema_report_ended_items(s, n->first, &v);
      if (vessel_ann != 0 && vh->note == 1 && !vh->ok) {
        ozni_str arg = S(s, nd(s, s->eval.file, vessel_ann)->text);
        diag_node(s, OZNI_D_TYP_annotationTarget, s->eval.file, nd(s, s->eval.file, vessel_ann), &arg, 1);
      }
      vh->node = 0;
      vh->note = 0;
      s->irb.group_key = outer_group;
      use_within(s, st, n->text, &v);
      s->eval.broken = s->eval.broken || ozni_sema_failed(s, &v);
      if (v.kind == V_FOOD) {
        ozni_sema_label(v.f, n->text, (ozni_span){s->eval.file, n->name_start, n->name_end});
        note_value(s, n->text, v.f);
        s->eval.last = v;
        s->eval.last_node = n->first;
      } else if ((v.kind == V_LIST || v.kind == V_TUPLE) && v.items != nullptr && ozni_table_count(v.items) > 0) {
        s->eval.last = v;
        s->eval.last_node = n->first;
      }
      ozni_sema_track(s, &v, (ozni_span){s->eval.file, n->name_start, n->name_end}, n->text);
      ozni_sema_bind(s, n->text, v);
    } else if (n->kind == OZNI_N_LetTuple) {
      if (!ozni_sema_tick(s, s->eval.file, n)) {
        break;
      }
      if (kitchen_skips(s, st, st, vh, needs)) {
        continue;
      }
      value v = unknown();
      ozni_index expr = 0;
      for (ozni_index c = n->first; c != 0; c = nd(s, s->eval.file, c)->next) {
        if (nd(s, s->eval.file, c)->kind != OZNI_N_BindName && nd(s, s->eval.file, c)->kind != OZNI_N_Annotation) {
          expr = c;
        }
      }
      tick_annotations(s, n);
      ozni_index outer_group = s->irb.group_key;
      s->irb.group_key = group_of(s, n, outer_group);
      if (expr != 0) {
        v = ozni_sema_eval(s, expr, vh, needs);
      }
      if (expr != 0 && !value_fits(s, expr, &v, true)) {
        v = unknown();
      }
      s->irb.group_key = outer_group;
      s->eval.broken = s->eval.broken || ozni_sema_failed(s, &v);
      if (v.kind == V_TUPLE) {
        s->eval.last = v;
        s->eval.last_node = expr;
      }
      uint32_t names = 0, given = v.kind == V_TUPLE && v.items != nullptr ? ozni_table_count(v.items) : 1;
      for (ozni_index c = n->first; c != 0; c = nd(s, s->eval.file, c)->next) {
        names += nd(s, s->eval.file, c)->kind == OZNI_N_BindName ? 1 : 0;
      }
      bool matched = v.kind == V_UNKNOWN || v.kind == V_ENUM || v.kind == V_UNDECIDED || names == given;
      if (!matched) {
        count_error(s, n, given, names);
      }
      ozni_index k = 0;
      for (ozni_index c = n->first; c != 0; c = nd(s, s->eval.file, c)->next) {
        const ozni_node *bnd = nd(s, s->eval.file, c);
        if (bnd->kind != OZNI_N_BindName) {
          continue;
        }
        value item = {.kind = V_UNKNOWN, .skipped = v.kind == V_UNKNOWN && v.skipped};
        if (matched && v.kind == V_TUPLE && v.items != nullptr && k < ozni_table_count(v.items)) {
          item = *(const value *)ozni_table_get(v.items, k);
        }
        if (item.kind == V_FOOD) {
          ozni_sema_label(item.f, bnd->text, bnd->span);
        }
        ozni_sema_bind(s, bnd->text, item);
        k++;
      }
    } else if (n->kind == OZNI_N_Serve) {
      if (ozni_sema_tick(s, s->eval.file, n) && !kitchen_skips(s, st, st, vh, needs)) {
        ozni_sema_eval_serve(s, n, vh, needs);
      }
    } else if (n->kind == OZNI_N_If) {
      eval_if(s, st, vh, needs);
    } else if (n->kind == OZNI_N_Repeat) {
      eval_repeat(s, st, vh, needs);
    } else if (!kitchen_skips(s, st, st, vh, needs)) {
      value v = ozni_sema_eval(s, st, vh, needs);
      if (!value_fits(s, st, &v, false)) {
        v = unknown();
      }
      use_within(s, st, 0, &v);
      ozni_sema_track(s, &v, (ozni_span){s->eval.file, n->span.start, n->span.end}, 0);
      s->eval.broken = s->eval.broken || ozni_sema_failed(s, &v);
      if (v.kind == V_FOOD) {
        s->eval.last = v;
        s->eval.last_node = st;
      }
    }
  }
  s->eval.depth--;
}

void ozni_sema_eval_block(sema *s, ozni_index block) {
  vessel_hint vh = {0};
  ozni_sema_eval_nested(s, block, &vh, nullptr);
}
