/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include "keys.h"
#include "sema_int.h"

static void made_from(sema *s, food *o, const ozni_table *made) {
  o->allergens = made;
  ozni_sema_collect_allergens(s, o);
}

void ozni_sema_diag_once(sema *s, ozni_diag_id id, ozni_index file, const ozni_node *n, const ozni_str *args,
                         uint16_t nargs) {
  ozni_sema_diag_once_at(s, id, file, n->span.start, n->span.end, args, nargs);
}

static void ozni_sema_check_result(sema *s, ozni_index name, ozni_index tfile, ozni_index type, const food *f,
                                   ozni_index file, const ozni_node *at) {
  if (f == nullptr || f->file == NONE ||
      !ozni_written_sound(s->pr, ozni_sema_mod_at_node(s, tfile, type), tfile, type)) {
    return;
  }
  uint32_t nalts = 0;
  ozni_index only = 0;
  for (ozni_index ta = nd(s, tfile, type)->first; ta != 0; ta = nd(s, tfile, ta)->next) {
    for (ozni_index alt = nd(s, tfile, ta)->kind == OZNI_N_TypeArgs ? nd(s, tfile, ta)->first : 0; alt != 0;
         alt = nd(s, tfile, alt)->next) {
      nalts++;
      only = alt;
    }
  }
  match_verdict whole =
      ozni_sema_matches(s, f, f, tfile, type, MATCH_RESULT | (nalts == 1 ? MATCH_NO_CONTAINS : 0), 0);
  bool parts = true;
  for (ozni_index a = nalts == 1 ? nd(s, tfile, only)->first : 0; a != 0; a = nd(s, tfile, a)->next) {
    parts = parts &&
            (nd(s, tfile, a)->kind != OZNI_N_ContainsArg || ozni_sema_contains_ok(s, f, tfile, a) == MATCH_HOLDS);
  }
  if (whole == MATCH_HOLDS && parts) {
    return;
  }
  ozni_buf b = {.a = s->c->allocator};
  ozni_sema_put_food_type(s, &b, f);
  if (b.failed) {
    s->c->oom = true;
    ozni_buf_discard(&b);
    return;
  }
  ozni_str shown = {b.p, (uint32_t)b.len};
  if (whole != MATCH_HOLDS) {
    ozni_index from = ozni_table_count(s->c->diags);
    ozni_str args[2] = {S(s, name), shown};
    ozni_sema_diag_once(s, OZNI_D_TYP_outputMismatch, file, at, args, 2);
    if (whole == MATCH_SOME) {
      ozni_sema_possible_since(s, from);
    }
  }
  for (ozni_index a = nalts == 1 ? nd(s, tfile, only)->first : 0; a != 0; a = nd(s, tfile, a)->next) {
    const ozni_node *an = nd(s, tfile, a);
    match_verdict holds = an->kind == OZNI_N_ContainsArg ? ozni_sema_contains_ok(s, f, tfile, a) : MATCH_HOLDS;
    if (holds != MATCH_HOLDS) {
      ozni_index from = ozni_table_count(s->c->diags);
      ozni_str args[3] = {S(s, name), src_text(s, tfile, an), shown};
      ozni_sema_diag_once(s, OZNI_D_TYP_containsMismatch, at == nd(s, tfile, type) ? tfile : file,
                at == nd(s, tfile, type) ? an : at, args, 3);
      if (holds == MATCH_SOME) {
        ozni_sema_possible_since(s, from);
      }
    }
  }
  ozni_buf_discard(&b);
}

static bool result_kind_fits(sema *s, ozni_index file, ozni_index type) {
  ozni_index df, dn;
  if (nd(s, file, type)->kind != OZNI_N_TypeRef || !ozni_sema_find_from(s, file, nd(s, file, type)->text, &df, &dn)) {
    return true;
  }
  ozni_node_kind k = nd(s, df, dn)->kind;
  return k == OZNI_N_Ingredient || k == OZNI_N_Alias || k == OZNI_N_Trait || k == OZNI_N_Dish;
}

static ozni_index ozni_sema_dish_food(const sema *s, ozni_index dfile, ozni_index dish) {
  for (ozni_index c = nd(s, dfile, dish)->first; c != 0; c = nd(s, dfile, c)->next) {
    const ozni_node *cn = nd(s, dfile, c);
    if (cn->kind == OZNI_N_Field && str_is(S(s, cn->text), FIELD(dish_food)) && cn->first != 0 &&
        nd(s, dfile, cn->first)->kind == OZNI_N_TypeRef) {
      return cn->first;
    }
  }
  return 0;
}

dish_read ozni_sema_dish_operand(const sema *s, ozni_index file, ozni_index node) {
  const ozni_node *n = nd(s, file, node);
  if (n->kind == OZNI_N_Name) {
    ozni_str x = S(s, n->text);
    return str_is(x, "servings") ? READ_SERVINGS : str_is(x, "mass") ? READ_MASS : str_is(x, "volume") ? READ_VOLUME
                                                                                                    : READ_NONE;
  }
  if (n->kind == OZNI_N_Call) {
    const ozni_node *callee = n->first != 0 ? nd(s, file, n->first) : nullptr;
    const ozni_node *arg = callee != nullptr && callee->next != 0 ? nd(s, file, callee->next) : nullptr;
    return callee != nullptr && callee->kind == OZNI_N_Name && str_is(S(s, callee->text), "mass") && arg != nullptr &&
                   arg->kind == OZNI_N_Name && arg->next == 0
               ? READ_MASS_OF
               : READ_NONE;
  }
  return n->kind == OZNI_N_Member ? READ_NONE : READ_OTHER;
}

static ozni_index mass_key(const sema *s, ozni_index dfile, ozni_index node) {
  return ozni_sema_dish_operand(s, dfile, node) == READ_MASS_OF ? nd(s, dfile, nd(s, dfile, node)->first)->next : 0;
}

static bool weighed_key(sema *s, ozni_index dfile, ozni_index key) {
  ozni_index kf, kn;
  if (key == 0 || !ozni_sema_find_from(s, dfile, nd(s, dfile, key)->text, &kf, &kn)) {
    return key == 0;
  }
  ozni_node_kind kind = nd(s, kf, kn)->kind;
  return kind == OZNI_N_Ingredient || kind == OZNI_N_Alias || kind == OZNI_N_Trait;
}

static bool dish_amount(sema *s, ozni_index dfile, ozni_index node, const food *f, ozni_qty servings, ozni_qty *out) {
  dish_read read = ozni_sema_dish_operand(s, dfile, node);
  if (read == READ_OTHER) {
    return ozni_sema_value_qty(s, dfile, node, out);
  }
  if (read == READ_SERVINGS) {
    *out = servings;
    return true;
  }
  ozni_qty whole;
  if (read == READ_VOLUME) {
    if (!ozni_sema_to_volume(s, f, &whole, nullptr)) {
      return false;
    }
  } else {
    ozni_index key = mass_key(s, dfile, node);
    ozni_ival sums[3];
    int mass = dim_named(s, LANG(Mass));
    if (mass < 0 || !ozni_sema_mass_split(s, f, dfile, key, sums)) {
      return false;
    }
    whole = (ozni_qty){sums[0], {{0}}, true};
    whole.d.e[mass] = 1;
    if (ozni_rat_add(sums[0].hi, sums[1].hi, &whole.v.hi) != OZNI_OK) {
      return false;
    }
  }
  *out = (ozni_qty){whole.v, whole.d, true};
  return ival_divide(whole.v, servings.v, &out->v);
}

static void dish_checks(sema *s, ozni_index name, ozni_index dfile, ozni_index dish, const food *f, ozni_index file,
                        const ozni_node *at) {
  for (ozni_index c = f != nullptr ? nd(s, dfile, dish)->first : 0; c != 0; c = nd(s, dfile, c)->next) {
    const ozni_node *cn = nd(s, dfile, c);
    const ozni_node *expr = cn->kind == OZNI_N_Check && cn->first != 0 ? nd(s, dfile, cn->first) : nullptr;
    if (expr == nullptr || cn->text2 == 0 || ozni_sema_check_form(s, dfile, cn).p != nullptr) {
      continue;
    }
    dish_read reads[2] = {ozni_sema_dish_operand(s, dfile, expr->first),
                          ozni_sema_dish_operand(s, dfile, nd(s, dfile, expr->first)->next)};
    bool mass = false, volume = false, per = false;
    for (uint32_t k = 0; k < 2; k++) {
      mass = mass || reads[k] == READ_MASS || reads[k] == READ_MASS_OF;
      volume = volume || reads[k] == READ_VOLUME;
      per = per || reads[k] != READ_OTHER;
    }
    ozni_qty servings = {0};
    ozni_index right = nd(s, dfile, expr->first)->next;
    if (reads[0] == READ_NONE || reads[1] == READ_NONE || !weighed_key(s, dfile, mass_key(s, dfile, expr->first)) ||
        !weighed_key(s, dfile, mass_key(s, dfile, right))) {
      continue;
    }
    if (per && !ozni_sema_serving_count(s, &servings)) {
      if (!s->eval.servings_bad) {
        ozni_sema_diag_once(s, OZNI_D_TYP_servingsUnknown, file, at, nullptr, 0);
      }
      continue;
    }
    if ((mass && !ozni_sema_dish_weighed(s, f, false, name, file, at)) ||
        (volume && !ozni_sema_dish_weighed(s, f, true, name, file, at))) {
      continue;
    }
    ozni_qty l, r;
    int holds = dish_amount(s, dfile, expr->first, f, servings, &l) && dish_amount(s, dfile, right, f, servings, &r)
                    ? ozni_sema_check_verdict(s, expr, l, r)
                    : -1;
    if (holds < 0) {
      ozni_sema_unjudged(s, dfile, cn, expr);
    } else if (holds == 0) {
      ozni_sema_report_check(s, dfile, cn, file, at->span.start, at->span.end, true);
    }
  }
}

static void dish_food_unknown(sema *s, ozni_index file, ozni_index want) {
  const ozni_node *t = nd(s, file, want);
  ozni_index tf, tn;
  ozni_safety_cause cause;
  bool found = false;
  if (!ozni_sema_find_from(s, file, t->text, &tf, &tn) || !result_kind_fits(s, file, want)) {
    found = ozni_safety_cause_in(s->pr, t->span, &cause);
  } else {
    found = ozni_sema_decl_cause(s, tf, tn, &cause);
  }
  if (found) {
    ozni_sema_report_unknown(s, t->text, file, t, &cause);
  }
}

static void check_one_result(sema *s, const ozni_node *rec, ozni_index file, ozni_index type, const food *f) {
  ozni_index df, dn;
  if (ozni_sema_find_from(s, file, nd(s, file, type)->text, &df, &dn) && nd(s, df, dn)->kind == OZNI_N_Dish) {
    ozni_index want = ozni_sema_dish_food(s, df, dn);
    if (want != 0) {
      dish_food_unknown(s, df, want);
    }
    if (want != 0 && result_kind_fits(s, df, want)) {
      ozni_sema_check_result(s, rec->text, df, want, f, file, nd(s, file, type));
    }
    ozni_sema_check_concentration(s, rec->text, df, dn, f, file, nd(s, file, type));
    dish_checks(s, rec->text, df, dn, f, file, nd(s, file, type));
    return;
  }
  ozni_sema_check_result(s, rec->text, file, type, f, file, nd(s, file, type));
}

void ozni_sema_check_recipe_output(sema *s, ozni_index file, const ozni_node *rec, value made) {
  ozni_index output = 0;
  for (ozni_index c = rec->first; c != 0; c = nd(s, file, c)->next) {
    if (nd(s, file, c)->kind == OZNI_N_Output) {
      output = nd(s, file, c)->first;
    }
  }
  const ozni_node *on = output != 0 ? nd(s, file, output) : nullptr;
  if (on == nullptr || (on->kind != OZNI_N_TypeRef && on->kind != OZNI_N_TupleType)) {
    return;
  }
  uint32_t wanted = 0, given = made.kind == V_TUPLE && made.items != nullptr ? ozni_table_count(made.items) : 0;
  for (ozni_index t = on->kind == OZNI_N_TupleType ? on->first : 0; t != 0; t = nd(s, file, t)->next) {
    wanted++;
  }
  if (on->kind == OZNI_N_TypeRef && !result_kind_fits(s, file, output)) {
    return;
  }
  if (on->kind == OZNI_N_TypeRef && made.kind == V_FOOD) {
    check_one_result(s, rec, file, output, made.f);
    return;
  }
  if (on->kind == OZNI_N_TupleType && made.kind == V_TUPLE && wanted == given) {
    ozni_index t = on->first;
    for (ozni_index k = 0; k < given; k++, t = nd(s, file, t)->next) {
      const value *item = ozni_table_get(made.items, k);
      if (item->kind == V_FOOD && result_kind_fits(s, file, t)) {
        check_one_result(s, rec, file, t, item->f);
      }
    }
    return;
  }
  if (made.kind != V_FOOD && made.kind != V_TUPLE && s->eval.broken) {
    return;
  }
  ozni_buf b = {.a = s->c->allocator};
  if (made.kind == V_FOOD) {
    ozni_sema_put_food_type(s, &b, made.f);
  }
  uint32_t listed = made.kind == V_LIST && made.items != nullptr ? ozni_table_count(made.items) : 0;
  for (ozni_index k = 0; k < listed; k++) {
    const value *item = &((const list_item *)ozni_table_get(made.items, k))->v;
    ozni_buf_puts(&b, k == 0 ? "[" : ", ");
    if (item->kind == V_FOOD) {
      ozni_sema_put_food_type(s, &b, item->f);
    }
    ozni_buf_puts(&b, k + 1 == listed ? "]" : "");
  }
  for (ozni_index k = 0; k < given; k++) {
    const value *item = ozni_table_get(made.items, k);
    ozni_buf_puts(&b, k == 0 ? "(" : ", ");
    if (item->kind == V_FOOD) {
      ozni_sema_put_food_type(s, &b, item->f);
    }
    ozni_buf_puts(&b, k + 1 == given ? ")" : "");
  }
  if (b.failed) {
    s->c->oom = true;
  } else {
    ozni_str args[2] = {S(s, rec->text), {b.p != nullptr ? b.p : "", (uint32_t)b.len}};
    ozni_sema_diag_once(s, OZNI_D_TYP_outputMismatch, file, on, args, 2);
  }
  ozni_buf_discard(&b);
}

bool ozni_sema_stands_alone(sema *s, ozni_index file, ozni_index entry) {
  for (ozni_index c = nd(s, file, entry)->first; c != 0; c = nd(s, file, c)->next) {
    if (nd(s, file, c)->kind == OZNI_N_Param && field_default(s, file, c) == 0) {
      return false;
    }
  }
  return true;
}

static value made_list(sema *s, ozni_index ref, food *const *outs, uint32_t n) {
  value out = {.kind = V_LIST, .ref = ref};
  out.items = ozni_sema_list_new(s);
  if (out.items == nullptr) {
    s->c->oom = true;
    return out;
  }
  for (uint32_t k = 0; k < n; k++) {
    value item = {.kind = V_FOOD, .f = outs[k], .ref = ozni_sema_sub_ref(s, ref, k + 1)};
    ozni_sema_list_push(s, out.items, &item, 0, 0);
  }
  return out;
}

static void refuse_uncallable(sema *s, const ozni_node *call, ozni_index callee, ozni_index cname, ozni_index rfile,
                              ozni_index rnode, vessel_hint *vh, need_note *needs) {
  ozni_str args[2] = {S(s, cname), ozni_sema_word(ozni_decl_word(nd(s, rfile, rnode)->kind))};
  diag_node(s, OZNI_D_NAM_notCallable, s->eval.file, nd(s, s->eval.file, callee), args, 2);
  for (ozni_index arg = call->kind == OZNI_N_Call ? nd(s, s->eval.file, callee)->next : 0; arg != 0;
       arg = nd(s, s->eval.file, arg)->next) {
    const ozni_node *an = nd(s, s->eval.file, arg);
    ozni_index vnode = an->kind == OZNI_N_NamedArg ? an->first : an->kind == OZNI_N_Annotation ? 0 : arg;
    if (vnode != 0) {
      value v = ozni_sema_eval(s, vnode, vh, needs);
      ozni_sema_refuse(s, &v);
    }
  }
}

static uint32_t recipe_params(sema *s, ozni_index rfile, const ozni_node *rec, ozni_index *pnames, ozni_index *pnodes,
                              bool *set) {
  uint32_t np = 0;
  for (ozni_index c = rec->first; c != 0; c = nd(s, rfile, c)->next) {
    if (nd(s, rfile, c)->kind == OZNI_N_Param && np == OZNI_LV_recipeParams) {
      ozni_limit_hit(s->c, OZNI_LI_recipeParams);
      break;
    }
    if (nd(s, rfile, c)->kind == OZNI_N_Param) {
      pnames[np] = nd(s, rfile, c)->text;
      pnodes[np] = c;
      set[np++] = false;
    }
  }
  return np;
}

static bool bind_make_args(sema *s, const ozni_node *call, ozni_index callee, ozni_index rfile, const ozni_node *rec,
                           const ozni_index *pnames, const ozni_index *pnodes, uint32_t np, value *vals,
                           ozni_index *anodes, bool *set,
                           value *shown, ozni_index *shown_names, uint32_t *nshown_out, bool *bad_out, bool *unfit_out,
                           bool assigned, uint32_t diners, vessel_hint *vh, need_note *needs) {
  bool bad = false, unfit = false;
  uint32_t nshown = 0, pos = 0;
  for (ozni_index arg = call->kind == OZNI_N_Call ? nd(s, s->eval.file, callee)->next : 0; arg != 0;
       arg = nd(s, s->eval.file, arg)->next) {
    const ozni_node *an = nd(s, s->eval.file, arg);
    if (an->kind == OZNI_N_Annotation) {
      continue;
    }
    bool named = an->kind == OZNI_N_NamedArg;
    ozni_index vnode = named ? an->first : arg;
    value v = vnode != 0 ? ozni_sema_eval(s, vnode, vh, needs) : unknown();
    uint32_t k = np;
    if (named) {
      bool known = false;
      for (uint32_t j = 0; j < np; j++) {
        known = known || pnames[j] == an->text;
        k = pnames[j] == an->text && !set[j] ? j : k;
      }
      if (k == np && (!known || ozni_key_first(s->pr, s->eval.file, nd(s, s->eval.file, callee)->next, arg))) {
        ozni_str args[2] = {S(s, rec->text), S(s, an->text)};
        diag_node(s, known ? OZNI_D_NAM_duplicateArgument : OZNI_D_NAM_unknownArgument, s->eval.file, an, args, 2);
      }
    } else {
      while (pos < np && set[pos]) {
        pos++;
      }
      k = pos;
      if (k == np) {
        ozni_str arg_name = S(s, rec->text);
        diag_node(s, OZNI_D_NAM_arity, s->eval.file, an, &arg_name, 1);
      }
    }
    if (nshown < OZNI_LV_recipeParams) {
      shown_names[nshown] = named ? an->text : 0;
      shown[nshown++] = v;
    }
    if (k == np) {
      if (vnode != 0) {
        ozni_sema_refuse(s, &v);
      }
      continue;
    }
    ozni_index sfile = rfile, stype = field_type_node(s, rfile, pnodes[k]);
    if (str_is(S(s, pnames[k]), "servings")) {
      stype = ozni_sema_servings_type(s, rfile, stype, &sfile);
    }
    if (vnode != 0 && !ozni_sema_sort_fits(s, ozni_sema_type_sort(s, sfile, stype, true), s->eval.file, vnode, &v)) {
      ozni_sema_refuse(s, &v);
      bad = true;
      set[k] = true;
      continue;
    }
    if (v.kind == V_FOOD && s->eval.dry == 0) {
      ozni_index ptype = field_type_node(s, rfile, pnodes[k]);
      match_verdict fits =
          ptype != 0 && v.f->file != NONE ? ozni_sema_matches(s, v.f, v.f, rfile, ptype, 0, 0) : MATCH_HOLDS;
      if (fits != MATCH_HOLDS) {
        ozni_index from = ozni_table_count(s->c->diags);
        ozni_str args[3] = {S(s, rec->text), S(s, pnames[k]), src_text(s, s->eval.file, nd(s, s->eval.file, vnode))};
        diag_node(s, OZNI_D_TYP_stateRequired, s->eval.file, nd(s, s->eval.file, vnode), args, 3);
        if (fits == MATCH_SOME) {
          ozni_sema_possible_since(s, from);
        }
        unfit = unfit || fits == MATCH_FAILS;
      }
      ozni_sema_consume(s, &v, s->eval.file, vnode);
      ozni_sema_ir_source(s, v.f);
      food *copy = ozni_sema_food_copy(s, v.f);
      if (copy == nullptr) {
        return false;
      }
      copy->irn = v.f->irn;
      copy->irpart = v.f->irpart;
      copy->irdiv = v.f->irdiv;
      v.f = copy;
    }
    ozni_index tfile = rfile, ptype = field_type_node(s, rfile, pnodes[k]);
    if (str_is(S(s, pnames[k]), "servings")) {
      ptype = ozni_sema_servings_type(s, rfile, ptype, &tfile);
    }
    if (v.kind == V_QTY && ptype != 0 && ozni_sema_dim_type(s, tfile, ptype)) {
      ozni_index qfile, qnode, qtrail, saved_trail = s->eval.trail;
      bool *reported;
      if (ozni_sema_qty_site(s, s->eval.file, vnode, &qfile, &qnode, &qtrail, &reported)) {
        s->eval.trail = qtrail;
        bool fits = s->eval.dry != 0 ? ozni_sema_check_dim(s, v.q, tfile, ptype, qfile, qnode)
                                     : ozni_sema_check_qty(s, v.q, tfile, ptype, pnames[k], qfile, qnode);
        if (!fits) {
          v = unknown();
          unfit = true;
          if (reported != nullptr) {
            *reported = true;
          }
        }
        s->eval.trail = saved_trail;
      }
    }
    if (assigned && v.kind == V_QTY && str_is(S(s, pnames[k]), "servings") && ozni_sema_people_differ(diners, v.q)) {
      ozni_sema_people_error(s, 0, vnode, diners, v.q);
    }
    vals[k] = v;
    anodes[k] = vnode;
    set[k] = true;
  }
  *nshown_out = nshown;
  *bad_out = bad;
  *unfit_out = unfit;
  return true;
}

static bool serve_everyone(sema *s, const ozni_node *mk, ozni_index rfile, const ozni_index *pnames,
                           const ozni_index *pnodes, uint32_t np, value *vals, bool *set, bool assigned,
                           uint32_t diners) {
  bool unfit = false;
  value people = {.kind = V_QTY, .q = ozni_sema_count_qty(diners)};
  bool counted = assigned;
  if (!assigned && !s->eval.entry_is_recipe && s->eval.make_depth == 0) {
    counted = ozni_sema_people(s, &people.q, nullptr) != PEOPLE_NONE && people.q.known;
  }
  for (uint32_t k = 0; counted && k < np; k++) {
    if (set[k] || !str_is(S(s, pnames[k]), "servings")) {
      continue;
    }
    ozni_index tfile, ptype = ozni_sema_servings_type(s, rfile, field_type_node(s, rfile, pnodes[k]), &tfile);
    bool fits = ptype == 0 || !ozni_sema_dim_type(s, tfile, ptype) ||
                ozni_sema_check_qty(s, people.q, tfile, ptype, pnames[k], s->eval.file, mk->first);
    vals[k] = fits ? people : unknown();
    unfit = unfit || !fits;
    set[k] = true;
  }
  return unfit;
}

/* The places of a make's arguments servings and people, which a count in the made recipe reports. */
static void made_count_places(sema *s, const ozni_index *pnames, uint32_t np, const ozni_index *anodes, const bool *set,
                              count_at *servings_at, count_at *people_at) {
  *servings_at = *people_at = (count_at){0};
  for (uint32_t k = 0; k < np; k++) {
    bool servings = str_is(S(s, pnames[k]), "servings");
    ozni_index file, node, trail;
    bool *reported;
    if (!set[k] || anodes[k] == 0 || !(servings || str_is(S(s, pnames[k]), "people")) ||
        !ozni_sema_qty_site(s, s->eval.file, anodes[k], &file, &node, &trail, &reported)) {
      continue;
    }
    *(servings ? servings_at : people_at) = (count_at){file, node, pnames[k], trail, true};
  }
}

static value eval_recipe_body(sema *s, const ozni_node *mk, ozni_index rfile, ozni_index rnode, const ozni_node *rec,
                              const ozni_index *pnames, uint32_t np, const value *vals, const ozni_index *anodes,
                              const bool *set, bool unfit,
                              bool *nothing, bool *missed, ozni_table **made_allergens, vessel_hint *vh,
                              need_note *needs) {
  saved_entry saved = ozni_sema_save_entry(s);
  count_at servings_at, people_at;
  made_count_places(s, pnames, np, anodes, set, &servings_at, &people_at);
  ozni_table *outer_allergens = s->irb.allergens;
  s->irb.allergens = ozni_table_new(s->c->arena, sizeof(ozni_index));
  ozni_index outer_trail = s->eval.trail, via = 0;
  if (ozni_table_push(s->c->trails, &(ozni_trail){{s->eval.file, mk->span.start, mk->span.end}, s->eval.trail}, &via)) {
    s->eval.trail = via + 1;
  } else {
    s->c->oom = true;
  }
  s->eval.quiet += unfit ? 1 : 0;
  s->eval.make_depth++;
  s->eval.file = rfile;
  s->eval.mod = ozni_sema_mod_at_node(s, rfile, rnode);
  s->eval.scope = ozni_table_new(s->c->arena, sizeof(binding));
  s->eval.portions = ozni_table_new(s->c->arena, sizeof(food *));
  bool only_made = s->c->set.entry != nullptr && !ozni_sema_stands_alone(s, rfile, rnode);
  s->eval.values = only_made ? ozni_table_new(s->c->arena, sizeof(tracked)) : nullptr;
  s->eval.reqs = ozni_table_new(s->c->arena, sizeof(ozni_index));
  s->eval.variant_acts = ozni_table_new(s->c->arena, sizeof(act_ref));
  s->eval.last = unknown();
  s->eval.last_node = 0;
  s->eval.servings = (ozni_qty){0};
  s->eval.servings_at = servings_at;
  s->eval.people_at = people_at;
  s->eval.servings_bad = s->config.options_servings_bad;
  s->eval.is_entry = false;
  s->eval.broken = false;
  bool outer_missed = s->eval.kitchen_missed;
  s->eval.kitchen_missed = false;
  value last = unknown();
  if (s->eval.scope != nullptr && s->eval.portions != nullptr && s->eval.reqs != nullptr &&
      s->eval.variant_acts != nullptr) {
    for (uint32_t k = 0; k < np; k++) {
      if (set[k] && ozni_sema_first_name(pnames, k)) {
        ozni_sema_bind(s, pnames[k], vals[k]);
      }
    }
    for (ozni_index c = rec->first; c != 0; c = nd(s, rfile, c)->next) {
      if (nd(s, rfile, c)->kind == OZNI_N_Param) {
        ozni_sema_eval_param(s, rfile, c);
      } else if (nd(s, rfile, c)->kind == OZNI_N_Block) {
        ozni_sema_eval_nested(s, c, vh, needs);
      }
    }
    last = entry_result(s);
    ozni_sema_check_recipe_output(s, rfile, rec, last);
    if (only_made) {
      ozni_sema_report_left(s);
    }
  } else {
    s->c->oom = true;
  }
  s->eval.trail = outer_trail;
  s->eval.quiet -= unfit ? 1 : 0;
  s->eval.make_depth--;
  *nothing = !s->eval.broken && last.kind != V_FOOD && last.kind != V_TUPLE;
  ozni_sema_restore_entry(s, &saved);
  *missed = s->eval.kitchen_missed;
  s->eval.kitchen_missed = outer_missed || *missed;
  *made_allergens = s->irb.allergens;
  s->irb.allergens = outer_allergens;
  return last;
}

static value made_portions(sema *s, value last, bool foods, ozni_index action, const value *shown, uint32_t nshown,
                           const ozni_index *shown_names, const ozni_table *made_allergens, ozni_index ir_from) {
  food *outs[OZNI_LV_combineItems];
  uint32_t n = 0;
  if (ozni_table_count(last.items) > OZNI_LV_combineItems) {
    ozni_limit_hit(s->c, OZNI_LI_combineItems);
  }
  for (ozni_index k = 0; k < ozni_table_count(last.items) && n < OZNI_LV_combineItems; k++) {
    const value *item = foods ? &((const list_item *)ozni_table_get(last.items, k))->v : ozni_table_get(last.items, k);
    food *o = item->kind == V_FOOD ? ozni_sema_food_copy(s, item->f) : nullptr;
    if (o == nullptr) {
      return unknown();
    }
    o->irn = item->f->irn;
    o->irpart = item->f->irpart;
    o->portion = true;
    made_from(s, o, made_allergens);
    if (!ozni_table_push(s->eval.portions, &o, nullptr)) {
      s->c->oom = true;
    }
    outs[n++] = o;
  }
  ozni_index ref = ozni_sema_record_step(s, action, shown, nshown, shown_names, nullptr, outs, n);
  for (uint32_t k = 0; k < n; k++) {
    outs[k]->ir_from = ir_from;
    outs[k]->ir_to = ozni_table_count(s->irb.graph.nodes);
  }
  return foods ? made_list(s, ref, outs, n) : ozni_sema_make_tuple(s, ref, outs, n);
}

static value made_food(sema *s, value last, ozni_index rfile, ozni_index rnode, ozni_index action, const value *shown,
                       uint32_t nshown, const ozni_index *shown_names, const ozni_table *made_allergens,
                       ozni_index ir_from) {
  food *o = ozni_sema_food_copy(s, last.f);
  if (o == nullptr) {
    return unknown();
  }
  o->irn = last.f->irn;
  o->irpart = last.f->irpart;
  o->irdiv = last.f->irdiv;
  made_from(s, o, made_allergens);
  o->made_file = rfile;
  o->made_node = rnode;
  o->altered = false;
  value out = {.kind = V_FOOD, .f = o};
  out.ref = ozni_sema_record_step(s, action, shown, nshown, shown_names, o, nullptr, 0);
  o->ir_from = ir_from;
  o->ir_to = ozni_table_count(s->irb.graph.nodes);
  return out;
}

value ozni_sema_eval_make(sema *s, const ozni_node *mk, vessel_hint *vh, need_note *needs, const alt_note *alt) {
  ozni_index ir_from = ozni_table_count(s->irb.graph.nodes);
  bool assigned = alt != nullptr && alt->assigned && s->eval.dry == 0;
  uint32_t diners = alt != nullptr ? alt->diners : 0;
  const ozni_node *call = mk->first != 0 ? nd(s, s->eval.file, mk->first) : nullptr;
  ozni_index callee = call == nullptr ? 0 : call->kind == OZNI_N_Call ? call->first : mk->first;
  ozni_index rfile, rnode, cname = callee != 0 ? ozni_sema_callee_name(s, s->eval.file, callee) : 0;
  if (s->eval.make_depth > OZNI_LV_makeDepth) {
    ozni_limit_hit(s->c, OZNI_LI_makeDepth);
  }
  if (cname == 0 || s->eval.make_depth > OZNI_LV_makeDepth || !ozni_sema_find_def(s, cname, &rfile, &rnode)) {
    return unknown();
  }
  if (nd(s, rfile, rnode)->kind != OZNI_N_Recipe) {
    refuse_uncallable(s, call, callee, cname, rfile, rnode, vh, needs);
    return unknown();
  }
  const ozni_node *rec = nd(s, rfile, rnode);
  ozni_index pnames[OZNI_LV_recipeParams], pnodes[OZNI_LV_recipeParams];
  value vals[OZNI_LV_recipeParams], shown[OZNI_LV_recipeParams];
  ozni_index anodes[OZNI_LV_recipeParams] = {0};
  ozni_index shown_names[OZNI_LV_recipeParams];
  bool set[OZNI_LV_recipeParams], bad, unfit;
  uint32_t nshown;
  uint32_t np = recipe_params(s, rfile, rec, pnames, pnodes, set);
  if (!bind_make_args(s, call, callee, rfile, rec, pnames, pnodes, np, vals, anodes, set, shown, shown_names, &nshown,
                      &bad, &unfit, assigned, diners, vh, needs)) {
    return unknown();
  }
  if (bad || s->eval.dry != 0) {
    return unknown();
  }
  unfit = serve_everyone(s, mk, rfile, pnames, pnodes, np, vals, set, assigned, diners) || unfit;
  bool nothing, missed;
  ozni_table *made_allergens;
  value last = eval_recipe_body(s, mk, rfile, rnode, rec, pnames, np, vals, anodes, set, unfit, &nothing, &missed,
                                &made_allergens, vh, needs);
  ozni_index action = ozni_sema_prefixed(s, "make ", rec->text);
  bool foods = last.kind == V_LIST && last.items != nullptr && ozni_table_count(last.items) > 0;
  for (ozni_index k = 0; foods && k < ozni_table_count(last.items); k++) {
    foods = ((const list_item *)ozni_table_get(last.items, k))->v.kind == V_FOOD;
  }
  if ((last.kind == V_TUPLE && last.items != nullptr) || foods) {
    return made_portions(s, last, foods, action, shown, nshown, shown_names, made_allergens, ir_from);
  }
  if (last.kind != V_FOOD) {
    ozni_sema_record_step(s, action, shown, nshown, shown_names, nullptr, nullptr, 0);
    if (missed) {
      ozni_sema_leave_unevaluated(s);
    }
    return (value){.kind = nothing ? V_NONE : V_UNKNOWN, .skipped = missed};
  }
  return made_food(s, last, rfile, rnode, action, shown, nshown, shown_names, made_allergens, ir_from);
}

value ozni_sema_eval_assemble(sema *s, const ozni_node *n, ozni_index at, vessel_hint *vh, need_note *needs) {
  uint32_t k = 0, nin = 0, total = 0;
  for (ozni_index c = n->first; c != 0; c = nd(s, s->eval.file, c)->next) {
    total++;
  }
  value *items = ozni_sema_array(s, total, sizeof *items);
  food **ins = ozni_sema_array(s, total, sizeof *ins);
  ozni_index *item_nodes = ozni_sema_array(s, total, sizeof *item_nodes);
  if (items == nullptr || ins == nullptr || item_nodes == nullptr) {
    return unknown();
  }
  bool known = true;
  for (ozni_index c = n->first; c != 0; c = nd(s, s->eval.file, c)->next) {
    if (nd(s, s->eval.file, c)->kind == OZNI_N_Annotation) {
      continue;
    }
    items[k] = ozni_sema_eval(s, c, vh, needs);
    if (items[k].kind == V_FOOD && items[k].f != nullptr) {
      ozni_sema_consume(s, &items[k], s->eval.file, c);
      ozni_sema_ir_source(s, items[k].f);
      known = known && items[k].f->amount.known &&
              (nin == 0 || dims_equal(ins[0]->amount.d, items[k].f->amount.d));
      item_nodes[nin] = c;
      ins[nin++] = items[k].f;
    } else if (!ozni_sema_one_fits(s, SORT_FOOD, c, &items[k])) {
      ozni_sema_mention(&items[k]);
    }
    k++;
  }
  food *out = ozni_sema_food_new(s, named(s, LANG(Assembly)));
  if (out == nullptr) {
    return unknown();
  }
  ozni_sema_gather(s, out, items, k);
  for (uint32_t i = 0; known && i < nin; i++) {
    ozni_ival sum;
    if (i == 0) {
      out->amount = ins[0]->amount;
    } else if (ozni_ival_add(out->amount.v, ins[i]->amount.v, &sum) == OZNI_OK) {
      out->amount.v = sum;
    } else {
      out->amount.known = false;
    }
  }
  ozni_ir_node node = {.kind = OZNI_IR_OP,
                       .label = ozni_sema_intern(s, "assemble", 8),
                       .ninputs = nin,
                       .first_input = ozni_table_count(s->irb.graph.inputs),
                       .first_req = ozni_table_count(s->irb.graph.reqs),
                       .file = s->eval.file,
                       .src = at};
  ozni_buf b = {.a = s->c->allocator};
  for (uint32_t i = 0; i < nin; i++) {
    ozni_buf_puts(&b, i == 0 ? " " : ", ");
    ozni_sema_ir_put_ref(s, &b, ins[i]);
  }
  ozni_buf_puts(&b, " :");
  for (uint32_t i = 0; i < nin; i++) {
    ozni_buf_puts(&b, i == 0 ? " " : ", ");
    ozni_sema_put_food_type(s, &b, ins[i]);
  }
  ozni_buf_puts(&b, " -> ");
  ozni_sema_put_food_line(s, &b, out);
  ozni_index lf, ld;
  ozni_buf_puts(&b, " [");
  if (ozni_sema_find_def(s, named(s, LANG(layer)), &lf, &ld) && nd(s, lf, ld)->kind == OZNI_N_Action) {
    ozni_sema_ir_put_uses(s, &b, lf, ld, 0, 0, nullptr, nullptr, 0, NONE, &node.time_lo, &node.time_hi,
                          &node.unattended, &node.nreqs, &node.provisional, &(until_note){0});
  }
  ozni_buf_puts(&b, "]");
  node.text = ozni_sema_ir_text(s, &b);
  out->irn = ozni_sema_ir_add(s, node);
  ozni_sema_meta_push(s, out->irn, out, nullptr, nullptr, 0);
  plate_info info = {.irn = out->irn, .file = s->eval.file, .items = item_nodes,
                     .served = ozni_sema_array(s, nin, sizeof *info.served), .nitems = nin};
  if (info.served != nullptr && s->plates.assemble_infos != nullptr && out->irn != 0 &&
      !ozni_table_push(s->plates.assemble_infos, &info, nullptr)) {
    s->c->oom = true;
  }
  value v = {.kind = V_FOOD, .f = out};
  v.ref = ozni_sema_record_step(s, ozni_sema_intern(s, "assemble", 8), items, k, nullptr, out, nullptr, 0);
  return v;
}

value ozni_sema_eval_buy(sema *s, const ozni_node *n, vessel_hint *vh, need_note *needs) {
  ozni_index tnode = n->first, qnode = tnode != 0 ? nd(s, s->eval.file, tnode)->next : 0;
  if (tnode != 0 && ozni_sema_in_recipe_body(s) && ozni_sema_record_on(s, mod_at(s, s->eval.mod))) {
    ozni_str arg = src_text(s, s->eval.file, nd(s, s->eval.file, tnode));
    diag_node(s, OZNI_D_REC_inlineIngredient, s->eval.file, n, &arg, 1);
  }
  food *f = tnode != 0 ? ozni_sema_food_typed(s, s->eval.file, tnode, true, 0) : nullptr;
  if (f == nullptr) {
    return unknown();
  }
  ozni_sema_food_unknown(s, f, nd(s, s->eval.file, tnode)->text, n, nd(s, s->eval.file, tnode)->span);
  if (qnode != 0) {
    value q = ozni_sema_eval(s, qnode, vh, needs);
    if (q.kind == V_QTY && q.q.known && !ozni_sema_amount_dims(s, q.q.d)) {
      ozni_str args[2] = {S(s, ozni_sema_dim_name_text(s, q.q.d)), S(s, named(s, LANG(Mass)))};
      diag_node(s, OZNI_D_TYP_dimension, s->eval.file, nd(s, s->eval.file, qnode), args, 2);
    } else if (q.kind == V_QTY && q.q.known) {
      f->amount = q.q;
    }
  }
  if (s->eval.dry != 0) {
    return unknown();
  }
  s->eval.step_no++;
  value out = {.kind = V_FOOD, .f = f, .ref = ozni_sema_step_ref(s)};
  ozni_buf ib = {.a = s->c->allocator};
  ozni_buf_puts(&ib, " : ");
  ozni_sema_put_food_line(s, &ib, f);
  ozni_str ty = src_text(s, s->eval.file, nd(s, s->eval.file, tnode));
  ozni_ir_node node = {.kind = OZNI_IR_BUY, .label = ozni_sema_intern(s, ty.p, ty.len), .text = ozni_sema_ir_text(s, &ib)};
  f->irn = ozni_sema_ir_add(s, node);
  ozni_sema_meta_push(s, f->irn, f, nullptr, nullptr, 0);
  if (ozni_sema_narrating(s)) {
    ozni_buf *b = &s->narration;
    ozni_buf_puts(b, "  ");
    ozni_str r = S(s, out.ref);
    ozni_buf_put(b, r.p, r.len);
    ozni_buf_puts(b, " = buy ");
    ozni_buf_put(b, ty.p, ty.len);
    if (qnode != 0) {
      ozni_str q = src_text(s, s->eval.file, nd(s, s->eval.file, qnode));
      ozni_buf_puts(b, " ");
      ozni_buf_put(b, q.p, q.len);
    }
    ozni_buf_puts(b, " : ");
    ozni_sema_put_food_line(s, b, f);
    ozni_buf_puts(b, "\n");
  }
  return out;
}

static bool picks_type(sema *s, ozni_index file, ozni_index person, ozni_index type) {
  for (ozni_index e = nd(s, file, person)->first; e != 0; e = nd(s, file, e)->next) {
    const ozni_node *en = nd(s, file, e);
    if (en->kind != OZNI_N_Entry || !str_is(S(s, en->text), "picks") || en->first == 0 ||
        !ozni_key_first(s->pr, file, nd(s, file, person)->first, e)) {
      continue;
    }
    for (ozni_index v = nd(s, file, en->first)->first; v != 0; v = nd(s, file, v)->next) {
      if (nd(s, file, v)->kind == OZNI_N_Name && nd(s, file, v)->text == type) {
        return true;
      }
    }
  }
  return false;
}

bool ozni_sema_person_allergic(sema *s, ozni_index file, ozni_index person, ozni_index kind) {
  for (ozni_index e = nd(s, file, person)->first; e != 0; e = nd(s, file, e)->next) {
    const ozni_node *en = nd(s, file, e);
    if (en->kind != OZNI_N_Entry || !str_is(S(s, en->text), "allergies") || en->first == 0 ||
        !ozni_key_first(s->pr, file, nd(s, file, person)->first, e)) {
      continue;
    }
    for (ozni_index v = nd(s, file, en->first)->first; v != 0; v = nd(s, file, v)->next) {
      if (nd(s, file, v)->text == kind) {
        return true;
      }
    }
  }
  return false;
}

static ozni_index alternative_name(sema *s, ozni_index alt) {
  const ozni_node *an = nd(s, s->eval.file, alt);
  const ozni_node *head = an->first != 0 ? nd(s, s->eval.file, an->first) : nullptr;
  value local;
  if (an->kind == OZNI_N_Make && head != nullptr) {
    return head->kind != OZNI_N_Call ? head->text : head->first != 0 ? nd(s, s->eval.file, head->first)->text : 0;
  }
  if (an->kind == OZNI_N_Buy && head != nullptr) {
    return head->text;
  }
  if (an->kind == OZNI_N_Name && ozni_sema_lookup_local(s, an->text, &local) && local.kind == V_FOOD) {
    return local.f->made_node != 0 ? nd(s, local.f->made_file, local.f->made_node)->text : local.f->type;
  }
  return 0;
}

static uint32_t diner_pick(sema *s, ozni_index diner, const ozni_index *names, uint32_t k, bool *refused) {
  uint32_t pick = k, matched = 0;
  *refused = false;
  for (ozni_index e = nd(s, s->config.dfile, diner)->first; e != 0; e = nd(s, s->config.dfile, e)->next) {
    const ozni_node *en = nd(s, s->config.dfile, e);
    if (en->kind != OZNI_N_Entry || !str_is(S(s, en->text), "picks") || en->first == 0 ||
        !ozni_key_first(s->pr, s->config.dfile, nd(s, s->config.dfile, diner)->first, e)) {
      continue;
    }
    for (ozni_index v = nd(s, s->config.dfile, en->first)->first; v != 0; v = nd(s, s->config.dfile, v)->next) {
      *refused = *refused || (nd(s, s->config.dfile, v)->kind == OZNI_N_Name &&
                              !ozni_sema_pickable(s, nd(s, s->config.dfile, v)->text));
    }
  }
  for (uint32_t j = 0; j < k; j++) {
    if (names[j] != 0 && picks_type(s, s->config.dfile, diner, names[j])) {
      pick = matched++ == 0 ? j : pick;
    }
  }
  return matched == 1 ? pick : k;
}

static void pick_error(sema *s, const ozni_node *n, uint32_t who, const ozni_index *names, const ozni_index *onodes,
                       uint32_t k) {
  ozni_buf wb = {.a = s->c->allocator};
  ozni_buf_putu(&wb, who);
  if (wb.failed) {
    s->c->oom = true;
  } else {
    ozni_str *args = ozni_sema_array(s, k + 1, sizeof *args);
    for (uint32_t j = 0; args != nullptr && j < k; j++) {
      args[j + 1] = names[j] != 0 ? S(s, names[j]) : src_text(s, s->eval.file, nd(s, s->eval.file, onodes[j]));
    }
    if (args != nullptr) {
      args[0] = (ozni_str){wb.p, (uint32_t)wb.len};
      diag_node(s, OZNI_D_TYP_pickUnmatched, s->eval.file, n, args, (uint16_t)(k + 1));
    }
  }
  ozni_buf_discard(&wb);
}

value ozni_sema_eval_choose(sema *s, const ozni_node *n, vessel_hint *vh, need_note *needs) {
  uint32_t k = 0, total = 0, diners, written = 0;
  for (ozni_index c = n->first; c != 0; c = nd(s, s->eval.file, c)->next) {
    written++;
  }
  value *opts = ozni_sema_array(s, written, sizeof *opts);
  ozni_index *onodes = ozni_sema_array(s, written, sizeof *onodes), *names = ozni_sema_array(s, written, sizeof *names);
  ozni_index *ir_from = ozni_sema_array(s, written, sizeof *ir_from), *ir_to = ozni_sema_array(s, written, sizeof *ir_to);
  uint64_t *masks = ozni_sema_array(s, written, sizeof *masks), *reported = ozni_sema_array(s, written, sizeof *reported);
  uint32_t *counts = ozni_sema_array(s, written, sizeof *counts);
  bool *made = ozni_sema_array(s, written, sizeof *made);
  if (opts == nullptr || onodes == nullptr || names == nullptr || ir_from == nullptr || ir_to == nullptr ||
      masks == nullptr || reported == nullptr || counts == nullptr || made == nullptr) {
    return unknown();
  }
  for (ozni_index c = n->first; c != 0; c = nd(s, s->eval.file, c)->next) {
    if (nd(s, s->eval.file, c)->kind != OZNI_N_Annotation) {
      names[k] = alternative_name(s, c);
      onodes[k++] = c;
    }
  }
  if (k == 0) {
    return unknown();
  }
  ozni_index people = ozni_sema_diners_list(s, &diners);
  if (people != 0) {
    uint32_t who = 0;
    for (ozni_index p = ozni_sema_diner_next(s, people, 0); p != 0; p = ozni_sema_diner_next(s, people, p)) {
      bool refused;
      uint32_t pick = diner_pick(s, p, names, k, &refused);
      who++;
      if (pick == k) {
        if (!refused) {
          pick_error(s, n, who, names, onodes, k);
        }
        continue;
      }
      counts[pick]++;
      total++;
      if (who > OZNI_LV_diners) {
        ozni_limit_hit(s->c, OZNI_LI_diners);
      }
      masks[pick] |= who <= OZNI_LV_diners ? (uint64_t)1 << (who - 1) : 0;
    }
  } else {
    ozni_qty q;
    ozni_sema_people(s, &q, &total);
    for (uint32_t j = 0; j < k; j++) {
      counts[j] = total / k + (j < total % k ? 1 : 0);
    }
    if (s->eval.is_entry && total != 0) {
      char num[OZNI_U64_DIGITS];
      ozni_str args[2] = {S(s, n->text), {num, ozni_u64_digits(num, total)}};
      diag_node(s, OZNI_D_ASM_evenChoice, s->eval.file, n, args, 2);
    }
  }
  ozni_index start = ozni_table_count(s->irb.graph.nodes);
  for (uint32_t j = 0; j < k; j++) {
    made[j] = people == 0 || counts[j] != 0;
    ir_from[j] = ir_to[j] = ozni_table_count(s->irb.graph.nodes);
    opts[j] = unknown();
    if (!made[j]) {
      s->eval.dry = 1;
      value unpicked = ozni_sema_eval(s, onodes[j], vh, needs);
      s->eval.dry = 0;
      if (unpicked.kind != V_FOOD) {
        ozni_sema_one_fits(s, SORT_FOOD, onodes[j], &unpicked);
      }
      continue;
    }
    alt_note alt = {people != 0 && nd(s, s->eval.file, onodes[j])->kind == OZNI_N_Make, counts[j]};
    opts[j] = ozni_sema_eval_option(s, onodes[j], vh, needs, &alt);
    ir_to[j] = ozni_table_count(s->irb.graph.nodes);
    if (opts[j].kind != V_FOOD && !ozni_sema_one_fits(s, SORT_FOOD, onodes[j], &opts[j])) {
      ozni_sema_mention(&opts[j]);
    }
  }
  if (people != 0) {
    for (ozni_index p = ozni_sema_diner_next(s, people, 0); p != 0; p = ozni_sema_diner_next(s, people, p)) {
      bool refused;
      uint32_t pick = diner_pick(s, p, names, k, &refused);
      ozni_index kinds[OZNI_LV_allergens];
      uint32_t nk = pick < k && opts[pick].kind == V_FOOD
                        ? ozni_sema_food_allergens(s, opts[pick].f, kinds, OZNI_LV_allergens)
                        : 0;
      for (uint32_t a = 0; a < nk; a++) {
        if ((reported[pick] >> a & 1) == 0 && ozni_sema_person_allergic(s, s->config.dfile, p, kinds[a])) {
          reported[pick] |= (uint64_t)1 << a;
          ozni_str args[2] = {S(s, kinds[a]), src_text(s, s->eval.file, nd(s, s->eval.file, onodes[pick]))};
          diag_node(s, OZNI_D_SAF_allergen, s->eval.file, n, args, 2);
        }
      }
    }
    for (uint32_t j = 0; j < k && s->plates.picks != nullptr; j++) {
      pick_range r = {ir_from[j], ir_to[j], masks[j]};
      if (r.end == r.first && opts[j].kind == V_FOOD) {
        r.first = opts[j].f->ir_from;
        r.end = opts[j].f->ir_to;
      }
      if (masks[j] != 0 && r.end > r.first && !ozni_table_push(s->plates.picks, &r, nullptr)) {
        s->c->oom = true;
      }
    }
  }
  if (s->irb.choices != nullptr) {
    choice ch = {start, n->text, ozni_table_count(s->irb.choice_opts), 0};
    for (uint32_t j = 0; j < k; j++) {
      const ozni_node *on = nd(s, s->eval.file, onodes[j]);
      ozni_index lab = on->first != 0 ? nd(s, s->eval.file, on->first)->text : 0;
      if (on->kind == OZNI_N_Make && on->first != 0 && nd(s, s->eval.file, on->first)->kind == OZNI_N_Call &&
          nd(s, s->eval.file, on->first)->first != 0) {
        lab = nd(s, s->eval.file, nd(s, s->eval.file, on->first)->first)->text;
      }
      choice_opt co = {ir_to[j] > ir_from[j] ? ir_to[j] : 0, lab, counts[j]};
      if (opts[j].kind == V_FOOD) {
        co.irn = ozni_sema_ir_source(s, opts[j].f);
      }
      if (made[j]) {
        ch.nopts++;
        if (!ozni_table_push(s->irb.choice_opts, &co, nullptr)) {
          s->c->oom = true;
        }
      }
    }
    if (!ozni_table_push(s->irb.choices, &ch, nullptr)) {
      s->c->oom = true;
    }
  }
  s->eval.step_no++;
  value out = {.kind = V_CHOICE,
               .ref = ozni_sema_step_ref(s),
               .items = ozni_table_new(s->c->arena, sizeof(chosen)),
               .choice = ++s->irb.choice_no};
  if (out.items == nullptr) {
    s->c->oom = true;
    return unknown();
  }
  for (uint32_t j = 0; j < k; j++) {
    chosen member = {opts[j].kind == V_FOOD ? opts[j].f : nullptr, counts[j]};
    if (member.f != nullptr && !ozni_table_push(out.items, &member, nullptr)) {
      s->c->oom = true;
    }
  }
  if (ozni_sema_narrating(s)) {
    ozni_buf *b = &s->narration;
    ozni_buf_puts(b, "  ");
    ozni_str r = S(s, out.ref);
    ozni_buf_put(b, r.p, r.len);
    ozni_buf_puts(b, " = choose ");
    ozni_str name = S(s, n->text);
    ozni_buf_put(b, name.p, name.len);
    ozni_buf_puts(b, " {");
    bool first = true;
    for (uint32_t j = 0; j < k; j++) {
      if (!made[j]) {
        continue;
      }
      ozni_buf_puts(b, first ? " " : ", ");
      first = false;
      ozni_str o = S(s, opts[j].ref);
      ozni_buf_put(b, o.p, o.len);
      ozni_buf_puts(b, ": ");
      ozni_buf_putu(b, counts[j]);
    }
    ozni_buf_puts(b, " }\n");
  }
  return ozni_table_count(out.items) != 0 ? out : unknown();
}

bool ozni_sema_kind_is(sema *s, ozni_index kfile, ozni_index knode, ozni_index name, uint32_t depth) {
  if (depth > OZNI_LV_typeDepth) {
    ozni_limit_hit(s->c, OZNI_LI_typeDepth);
    return false;
  }
  if (nd(s, kfile, knode)->text == name) {
    return true;
  }
  for (ozni_index c = nd(s, kfile, knode)->first; c != 0; c = nd(s, kfile, c)->next) {
    ozni_index tf, tn;
    if (nd(s, kfile, c)->kind != OZNI_N_TypeRef) {
      continue;
    }
    if (nd(s, kfile, c)->text == name) {
      return true;
    }
    if (!ozni_project_cyclic(s->pr, kfile, knode) && ozni_sema_find_from(s, kfile, nd(s, kfile, c)->text, &tf, &tn) &&
        (nd(s, tf, tn)->kind == OZNI_N_Kind || nd(s, tf, tn)->kind == OZNI_N_Trait ||
         nd(s, tf, tn)->kind == OZNI_N_Vessel) &&
        ozni_sema_kind_is(s, tf, tn, name, depth + 1)) {
      return true;
    }
  }
  return false;
}
