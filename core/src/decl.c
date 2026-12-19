/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include "sema_int.h"

typedef enum takes_kind { TT_DIM, TT_OTHER, TT_SILENT } takes_kind;

typedef struct takes_type {
  takes_kind kind;
  ozni_dimvec d;
  ozni_str other;
  sort_kind sort;
} takes_type;

static takes_type takes_type_of(sema *s, ozni_index file, ozni_index e, ozni_index afile, ozni_index anode);

static takes_type takes_both(sema *s, ozni_index file, takes_type l, takes_type r, ozni_index a1) {
  if (l.kind != TT_DIM || r.kind != TT_DIM) {
    return l.kind != TT_DIM ? l : r;
  }
  if (!dims_equal(l.d, r.d)) {
    ozni_str args[2] = {S(s, ozni_sema_dim_name_text(s, l.d)), S(s, ozni_sema_dim_name_text(s, r.d))};
    diag_node(s, OZNI_D_TYP_dimension, file, nd(s, file, a1), args, 2);
    l.kind = TT_SILENT;
  }
  return l;
}

typedef struct takes_args {
  ozni_index file, afile, anode;
  const ozni_builtin *b;
  takes_type t[2];
} takes_args;

static bool takes_arg_fits(sema *s, void *ctx, uint32_t k, ozni_index arg) {
  takes_args *ta = ctx;
  takes_type t = ta->t[k] = takes_type_of(s, ta->file, arg, ta->afile, ta->anode);
  sort_kind got = t.kind == TT_DIM ? SORT_QTY : t.kind == TT_OTHER ? t.sort : SORT_NONE, want = ta->b->sorts[k];
  if (got == SORT_NONE || got == want) {
    return true;
  }
  vkind found = got == SORT_QTY ? V_QTY : got == SORT_FOOD ? V_FOOD : V_LIST;
  ozni_sema_sort_error(s, (sort){.kind = want}, ta->file, arg, ozni_sema_kind_word(found));
  return false;
}

static takes_type takes_call(sema *s, ozni_index file, ozni_index e, const ozni_builtin *b, ozni_index afile,
                             ozni_index anode, takes_type out) {
  takes_args ta = {file, afile, anode, b, {{.kind = TT_SILENT}, {.kind = TT_SILENT}}};
  builtin_use use = {nullptr, takes_arg_fits, &ta};
  builtin_args a = ozni_builtin_args(s, file, nd(s, file, e), b, true, &use);
  int volume = dim_named(s, LANG(Volume));
  if (!a.fits) {
    out.kind = TT_SILENT;
    return out;
  }
  switch (b->result) {
  case RESULT_SAME:
    return ta.t[0];
  case RESULT_BOTH:
    if (ta.t[0].kind == TT_DIM && ta.t[1].kind == TT_DIM && !dims_equal(ta.t[0].d, ta.t[1].d)) {
      // As the call's check names them (eval.c): the second argument's dimension, found where the first's is wanted.
      ozni_str args[2] = {S(s, ozni_sema_dim_name_text(s, ta.t[1].d)), S(s, ozni_sema_dim_name_text(s, ta.t[0].d))};
      diag_node(s, OZNI_D_TYP_dimension, file, nd(s, file, a.at[1]), args, 2);
      out.kind = TT_SILENT;
      return out;
    }
    return takes_both(s, file, ta.t[0], ta.t[1], a.at[1]);
  case RESULT_DIMENSIONLESS:
    out.kind = TT_DIM;
    break;
  case RESULT_VOLUME:
    if (volume >= 0) {
      out.kind = TT_DIM;
      out.d.e[volume] = 1;
    }
    break;
  case RESULT_FOOD:
    break;
  }
  return out;
}

static takes_type takes_type_of(sema *s, ozni_index file, ozni_index e, ozni_index afile, ozni_index anode) {
  const ozni_node *n = nd(s, file, e);
  takes_type out = {TT_OTHER, {{0}}, src_text(s, file, n), SORT_NONE};
  ozni_index a0 = n->first, a1 = a0 != 0 ? nd(s, file, a0)->next : 0;
  ozni_str op = S(s, n->text);
  const ozni_builtin *b = nullptr;
  if (n->kind == OZNI_N_Quantity) {
    ozni_qty q;
    out.kind = ozni_sema_qty_of(s, ozni_sema_mod_at_node(s, file, e), file, e, &q, true) ? TT_DIM : TT_SILENT;
    out.d = q.d;
  } else if (n->kind == OZNI_N_Number || n->kind == OZNI_N_NumberRange) {
    out.kind = TT_DIM;
  } else if (n->kind == OZNI_N_Name) {
    for (ozni_index c = nd(s, afile, anode)->first; c != 0; c = nd(s, afile, c)->next) {
      if (nd(s, afile, c)->kind != OZNI_N_Param || nd(s, afile, c)->text != n->text) {
        continue;
      }
      ozni_index range, ptype = field_type_node(s, afile, c);
      const ozni_node *bn = ptype != 0 ? nd(s, afile, ozni_sema_base_type(s, afile, ptype, &range)) : nullptr;
      int dim = bn != nullptr && bn->kind == OZNI_N_TypeRef ? ozni_sema_dim_index(s, bn->text) : -1;
      if (dim >= 0) {
        out.kind = TT_DIM;
        out.d.e[dim] = 1;
      } else if (ptype != 0) {
        out.other = src_text(s, afile, nd(s, afile, ptype));
        out.sort = nd(s, afile, ptype)->kind == OZNI_N_ListType                         ? SORT_LIST
                   : ozni_sema_type_sort(s, afile, ptype, true).kind == SORT_FOOD ? SORT_FOOD
                                                                                    : SORT_NONE;
      }
      break;
    }
  } else if (n->kind == OZNI_N_Unary && str_is(op, "-") && a0 != 0) {
    return takes_type_of(s, file, a0, afile, anode);
  } else if (a1 != 0 && (n->kind == OZNI_N_Range || (n->kind == OZNI_N_Binary && (str_is(op, "+") || str_is(op, "-"))))) {
    takes_type l = takes_type_of(s, file, a0, afile, anode), r = takes_type_of(s, file, a1, afile, anode);
    return takes_both(s, file, l, r, a1);
  } else if (a1 != 0 && n->kind == OZNI_N_Binary && (str_is(op, "*") || str_is(op, "/"))) {
    takes_type l = takes_type_of(s, file, a0, afile, anode), r = takes_type_of(s, file, a1, afile, anode);
    if (l.kind != TT_DIM || r.kind != TT_DIM) {
      return l.kind != TT_DIM ? l : r;
    }
    out.kind = TT_DIM;
    out.d = dims_combine(l.d, r.d, str_is(op, "*") ? 1 : -1);
  } else if (n->kind == OZNI_N_Call && a0 != 0 && nd(s, file, a0)->kind == OZNI_N_Name &&
             (b = ozni_builtin_find(S(s, nd(s, file, a0)->text))) != nullptr) {
    return takes_call(s, file, e, b, afile, anode, out);
  }
  return out;
}

static void check_takes(sema *s, ozni_index file, ozni_index holder, ozni_index afile, ozni_index anode) {
  int time = dim_named(s, LANG(Time)), count = dim_named(s, LANG(Count));
  for (ozni_index c = nd(s, file, holder)->first; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *cn = nd(s, file, c);
    if (cn->kind == OZNI_N_Variant) {
      check_takes(s, file, c, afile, anode);
    }
    ozni_index e = cn->kind == OZNI_N_Takes ? cn->first : 0;
    if (e == 0 || nd(s, file, e)->kind == OZNI_N_Annotation || time < 0) {
      continue;
    }
    takes_type t = takes_type_of(s, file, e, afile, anode);
    ozni_dimvec want = {{0}}, got = t.d;
    want.e[time] = 1;
    if (count >= 0) {
      got.e[count] = 0;
    }
    if (t.kind == TT_SILENT || (t.kind == TT_DIM && dims_equal(got, want)) ||
        ozni_sema_diag_inside(s, file, nd(s, file, e))) {
      continue;
    }
    ozni_str args[2] = {t.kind == TT_DIM ? S(s, ozni_sema_dim_name_text(s, t.d)) : t.other,
                        S(s, ozni_sema_dim_name_text(s, want))};
    diag_node(s, OZNI_D_TYP_dimension, file, nd(s, file, e), args, 2);
  }
}

static void check_duration(sema *s, ozni_index file, ozni_index anode) {
  const ozni_node *an = nd(s, file, anode);
  ozni_str name = S(s, an->text);
  bool needed = ozni_sema_takes_in(s, file, anode) == 0 && !field_on(s, file, anode, OZNI_F_action_combine) &&
                !str_is(name, LANG(clean)) && !str_is(name, LANG(wipe));
  for (ozni_index c = an->first; c != 0; c = nd(s, file, c)->next) {
    needed = needed && nd(s, file, c)->kind != OZNI_N_Steps;
  }
  if (!needed) {
    return;
  }
  act_ref vars[OZNI_LV_actionVariants];
  uint32_t start, end, nv = ozni_sema_variant_list(s, file, anode, vars, OZNI_LV_actionVariants);
  if (nv == 0) {
    name_span(an, name, &start, &end);
    ozni_sema_diag(s, OZNI_D_TYP_durationMissing, file, start, end, &name, 1);
  }
  for (uint32_t k = 0; k < nv; k++) {
    const ozni_node *vn = nd(s, vars[k].file, vars[k].node);
    if (ozni_sema_takes_in(s, vars[k].file, vars[k].node) != 0) {
      continue;
    }
    ozni_str vname = S(s, vn->text);
    ozni_buf b = {.a = s->c->allocator};
    ozni_buf_put(&b, name.p, name.len);
    ozni_buf_puts(&b, "/");
    ozni_buf_put(&b, vname.p, vname.len);
    if (b.failed) {
      s->c->oom = true;
    } else {
      ozni_str arg = S(s, ozni_sema_intern(s, b.p, b.len));
      name_span(vn, vname, &start, &end);
      ozni_sema_diag(s, OZNI_D_TYP_durationMissing, vars[k].file, start, end, &arg, 1);
    }
    ozni_buf_discard(&b);
  }
}

static void check_durations(sema *s) {
  for (ozni_index mi = 0; mi < ozni_table_count(s->pr->modules); mi++) {
    const ozni_module *m = mod_at(s, mi);
    s->eval.mod = mi;
    for (ozni_index d = 0; m->defs != nullptr && d < ozni_table_count(m->defs); d++) {
      ozni_index an = def_at(s, mi, d)->node;
      if (nd(s, m->file, an)->kind == OZNI_N_Action) {
        check_takes(s, m->file, an, m->file, an);
        check_duration(s, m->file, an);
      }
    }
    for (ozni_index c = nd(s, m->file, m->root)->first; c != 0; c = nd(s, m->file, c)->next) {
      ozni_index tf, tn;
      if (nd(s, m->file, c)->kind == OZNI_N_Extend &&
          ozni_sema_find_from(s, m->file, nd(s, m->file, c)->text, &tf, &tn) && nd(s, tf, tn)->kind == OZNI_N_Action) {
        check_takes(s, m->file, c, tf, tn);
      }
    }
  }
}

static void check_part_names(sema *s, ozni_index file, ozni_index decl) {
  ozni_index ps = ozni_sema_child_section(s, file, decl, OZNI_F_ingredient_parts);
  for (ozni_index p = ps != 0 ? nd(s, file, ps)->first : 0; p != 0; p = nd(s, file, p)->next) {
    const ozni_node *pn = nd(s, file, p);
    ozni_index tf, tn;
    if (ozni_sema_is_part_node(pn) && ozni_sema_find_from(s, file, pn->text, &tf, &tn) &&
        nd(s, tf, tn)->kind == OZNI_N_Trait) {
      ozni_str arg = S(s, pn->text);
      uint32_t end = pn->name_end > pn->name_start ? pn->name_end : pn->span.end;
      uint32_t start = pn->name_end > pn->name_start ? pn->name_start : pn->span.start;
      ozni_sema_diag(s, OZNI_D_NAM_partTraitClash, file, start, end, &arg, 1);
    }
  }
}

static void load_rules(sema *s) {
  s->washing.wrules = ozni_table_new(s->c->arena, sizeof(wrule));
  if (s->washing.wrules == nullptr) {
    s->c->oom = true;
    return;
  }
  for (int pass = 0; pass < 2; pass++) {
    for (ozni_index mi = 0; mi < ozni_table_count(s->pr->modules); mi++) {
      const ozni_module *m = mod_at(s, mi);
      if (m->is_std != (pass == 0)) {
        continue;
      }
      for (ozni_index d = nd(s, m->file, m->root)->first; d != 0; d = nd(s, m->file, d)->next) {
        const ozni_node *dn = nd(s, m->file, d);
        ozni_index after = dn->kind == OZNI_N_Rule && !ozni_project_reserved(s->pr, m, dn) ? dn->first : 0;
        if (after == 0 || nd(s, m->file, after)->kind != OZNI_N_TypeRef) {
          continue;
        }
        wrule r = {m->file, d, nd(s, m->file, after)->text, false};
        for (ozni_index c = dn->first; c != 0; c = nd(s, m->file, c)->next) {
          r.fixed = r.fixed || (nd(s, m->file, c)->kind == OZNI_N_Annotation &&
                                str_is(S(s, nd(s, m->file, c)->text), "fixed"));
        }
        bool done = false;
        for (ozni_index k = 0; k < ozni_table_count(s->washing.wrules) && !done; k++) {
          wrule *old = ozni_table_at(s->washing.wrules, k);
          if (old->after != r.after) {
            continue;
          }
          done = true;
          if (old->fixed) {
            ozni_str arg = S(s, r.after);
            bool allergen = str_is(arg, LANG(Allergen));
            diag_node(s, allergen ? OZNI_D_SAF_allergen : OZNI_D_SAF_unwashedHazard, m->file, nd(s, m->file, after),
                      &arg, 1);
          } else {
            *old = r;
          }
        }
        if (!done && !ozni_table_push(s->washing.wrules, &r, nullptr)) {
          s->c->oom = true;
        }
      }
    }
  }
}

static void check_codes(sema *s, bool std) {
  ozni_table *seen = ozni_table_new(s->c->arena, sizeof(ozni_index));
  if (seen == nullptr) {
    s->c->oom = true;
    return;
  }
  for (ozni_index mi = 0; mi < ozni_table_count(s->pr->modules); mi++) {
    const ozni_module *m = mod_at(s, mi);
    if (m->is_std != std) {
      continue;
    }
    for (ozni_index d = nd(s, m->file, m->root)->first; d != 0; d = nd(s, m->file, d)->next) {
      ozni_node_kind kind = nd(s, m->file, d)->kind;
      if ((kind != OZNI_N_Type && kind != OZNI_N_Dish) || (!std && ozni_project_reserved(s->pr, m, nd(s, m->file, d)))) {
        continue;
      }
      for (ozni_index c = nd(s, m->file, d)->first; c != 0; c = nd(s, m->file, c)->next) {
        const ozni_node *cn = nd(s, m->file, c);
        if (cn->kind != OZNI_N_Check) {
          continue;
        }
        ozni_diag_id id;
        if (cn->text2 == 0 || (std && !ozni_diag_lookup(S(s, cn->text2).p, S(s, cn->text2).len, &id))) {
          ozni_str args[2] = {S(s, nd(s, m->file, d)->text), cn->text2 != 0 ? S(s, cn->text2) : (ozni_str){"none", 4}};
          diag_node(s, OZNI_D_TYP_checkCode, m->file, cn, args, 2);
          continue;
        }
        ozni_str form = ozni_sema_check_form(s, m->file, cn);
        if (form.p != nullptr) {
          ozni_str args[2] = {S(s, cn->text), form};
          diag_node(s, OZNI_D_TYP_checkForm, m->file, cn, args, 2);
        }
        for (ozni_index o = form.p == nullptr && kind == OZNI_N_Dish ? nd(s, m->file, cn->first)->first : 0; o != 0;
             o = nd(s, m->file, o)->next) {
          if (ozni_sema_dish_operand(s, m->file, o) == READ_NONE) {
            ozni_str args[2] = {S(s, cn->text), src_text(s, m->file, nd(s, m->file, o))};
            diag_node(s, OZNI_D_TYP_checkForm, m->file, cn, args, 2);
          }
        }
        if (std) {
          continue;
        }
        ozni_str code = S(s, cn->text2);
        bool shape = code.len == 6;
        for (uint32_t k = 0; shape && k < 6; k++) {
          shape = k < 3 ? code.p[k] >= 'A' && code.p[k] <= 'Z' : code.p[k] >= '0' && code.p[k] <= '9';
        }
        bool duplicate = false;
        for (ozni_index k = 0; k < ozni_table_count(seen); k++) {
          duplicate = duplicate || *(const ozni_index *)ozni_table_get(seen, k) == cn->text2;
        }
        if (duplicate || ozni_diag_lookup(code.p, code.len, &id)) {
          diag_node(s, OZNI_D_PKG_checkCodeDuplicate, m->file, cn, &code, 1);
        } else if (!shape || code.p[3] != '9') {
          diag_node(s, OZNI_D_PKG_checkCodeRange, m->file, cn, &code, 1);
        }
        if (!duplicate && !ozni_table_push(seen, &cn->text2, nullptr)) {
          s->c->oom = true;
        }
      }
    }
  }
}

static bool unstated_arg_ok(sema *s, ozni_index file, const ozni_node *call, ozni_index arg) {
  ozni_index cname = call->first != 0 ? ozni_sema_callee_name(s, file, call->first) : 0, afile, anode;
  if (cname == 0 || !ozni_sema_find_def(s, cname, &afile, &anode)) {
    return false;
  }
  const ozni_node *act = nd(s, afile, anode);
  if (act->kind != OZNI_N_Action) {
    return false;
  }
  ozni_index pnodes[OZNI_LV_actionParams];
  bool set[OZNI_LV_actionParams];
  uint32_t np = 0, pos = 0;
  for (ozni_index c = act->first; c != 0; c = nd(s, afile, c)->next) {
    if (nd(s, afile, c)->kind == OZNI_N_Param && np == OZNI_LV_actionParams) {
      ozni_limit_hit(s->c, OZNI_LI_actionParams);
      break;
    }
    if (nd(s, afile, c)->kind == OZNI_N_Param) {
      set[np] = false;
      pnodes[np++] = c;
    }
  }
  for (ozni_index a = nd(s, file, call->first)->next; a != 0; a = nd(s, file, a)->next) {
    const ozni_node *an = nd(s, file, a);
    if (an->kind == OZNI_N_Annotation) {
      continue;
    }
    uint32_t k = np;
    if (an->kind == OZNI_N_NamedArg) {
      for (uint32_t j = 0; j < np && !str_is(S(s, an->text), "until"); j++) {
        if (k == np && !set[j] && nd(s, afile, pnodes[j])->text == an->text) {
          k = j;
        }
      }
    } else {
      while (pos < np && set[pos]) {
        pos++;
      }
      k = pos < np ? pos++ : np;
    }
    if (k < np) {
      set[k] = true;
    }
    if (a == arg) {
      return k < np && ozni_sema_quantity_param(s, afile, pnodes[k]);
    }
  }
  return false;
}

static bool unstated_ok(sema *s, ozni_index file, ozni_index node, ozni_index parent, ozni_index grand, bool body) {
  const ozni_node *n = nd(s, file, node);
  if (n->kind == OZNI_N_Item) {
    return true;
  }
  if (n->kind == OZNI_N_Default && parent != 0 && grand != 0) {
    const ozni_node *pn = nd(s, file, parent);
    return pn->kind == OZNI_N_Param && str_is(S(s, pn->text), "servings") && nd(s, file, grand)->kind == OZNI_N_Recipe;
  }
  if (!body) {
    return false;
  }
  if (n->kind == OZNI_N_NamedArg && parent != 0 && nd(s, file, parent)->kind == OZNI_N_Call) {
    return !str_is(S(s, n->text), "until") && unstated_arg_ok(s, file, nd(s, file, parent), node);
  }
  return false;
}

static void check_unstated(sema *s, ozni_index file, ozni_index node, ozni_index parent, ozni_index grand, bool body,
                           uint32_t depth) {
  const ozni_node *n = nd(s, file, node);
  if (depth > 512) {
    return;
  }
  for (ozni_index c = n->first; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *cn = nd(s, file, c);
    if (cn->kind == OZNI_N_Module) {
      continue;
    }
    if (cn->kind == OZNI_N_Unstated) {
      bool ok = n->kind == OZNI_N_Call && body ? c != n->first && unstated_arg_ok(s, file, n, c)
                                               : unstated_ok(s, file, node, parent, grand, body);
      if (!ok) {
        diag_node(s, OZNI_D_TYP_unstatedPlace, file, cn, nullptr, 0);
      }
      continue;
    }
    bool inner = body || (n->kind == OZNI_N_Recipe && cn->kind == OZNI_N_Block);
    check_unstated(s, file, c, node, parent, inner, depth + 1);
  }
}

static void check_mark_targets(sema *s, ozni_index file, ozni_index node, ozni_index parent, bool in_recipe,
                               uint32_t depth) {
  const ozni_node *n = nd(s, file, node);
  ozni_node_kind pk = parent != 0 ? nd(s, file, parent)->kind : OZNI_N_File;
  if (n->kind == OZNI_N_Annotation && (str_is(S(s, n->text), "lines") || str_is(S(s, n->text), "notRecorded")) &&
      pk != OZNI_N_Recipe) {
    ozni_sema_mark_problem(s, file, n, str_is(S(s, n->text), "lines") ? "lines" : "notRecorded", "target");
  } else if (n->kind == OZNI_N_Annotation && str_is(S(s, n->text), "supplied") && !in_recipe) {
    ozni_sema_mark_problem(s, file, n, "supplied", "target");
  } else if (n->kind == OZNI_N_Annotation && str_is(S(s, n->text), "cue") && pk != OZNI_N_Enum) {
    ozni_sema_mark_problem(s, file, n, "cue", "target");
  }
  for (ozni_index c = n->first; depth < 256 && c != 0; c = nd(s, file, c)->next) {
    check_mark_targets(s, file, c, node, in_recipe || n->kind == OZNI_N_Recipe, depth + 1);
  }
}

static value literal_value(sema *s, ozni_index file, ozni_index node, bool items) {
  const ozni_node *n = nd(s, file, node);
  ozni_node_kind k = n->kind, inner = k == OZNI_N_Unary && n->first != 0 ? nd(s, file, n->first)->kind : k;
  ozni_index df, dn;
  bool number = inner == OZNI_N_Quantity || inner == OZNI_N_Number || inner == OZNI_N_NumberRange;
  value v = {.kind = number                                                                    ? V_QTY
                     : k == OZNI_N_String || k == OZNI_N_MlString                              ? V_STR
                     : k == OZNI_N_Bool                                                        ? V_BOOL
                     : k == OZNI_N_List                                                        ? V_LIST
                     : k == OZNI_N_Name && !ozni_sema_definition_name(s, file, node, &df, &dn) ? V_ENUM
                                                                                               : V_UNKNOWN,
             .name = k == OZNI_N_Name ? n->text : 0};
  if (v.kind != V_LIST || !items) {
    return v;
  }
  v.items = ozni_sema_list_new(s);
  for (ozni_index c = n->first; v.items != nullptr && c != 0; c = nd(s, file, c)->next) {
    value item = literal_value(s, file, c, false);
    if (nd(s, file, c)->kind != OZNI_N_Annotation) {
      ozni_sema_list_push(s, v.items, &item, file, c);
    }
  }
  return v;
}

bool ozni_decl_default(sema *s, ozni_index file, ozni_index param, bool runnable) {
  const ozni_node *pn = nd(s, file, param);
  ozni_index tfile = file, type = field_type_node(s, file, param), def = field_default(s, file, param);
  if (runnable && (str_is(S(s, pn->text), "servings") || str_is(S(s, pn->text), "people"))) {
    type = ozni_sema_servings_type(s, file, type, &tfile);
  }
  if (type == 0 || def == 0 || nd(s, file, def)->kind == OZNI_N_Unstated) {
    return true;
  }
  if (ozni_sema_levels_type(s, tfile, type)) {
    return ozni_sema_check_levels(s, file, def);
  }
  value v = literal_value(s, file, def, true);
  return ozni_sema_sort_fits(s, ozni_sema_type_sort(s, tfile, type, runnable), file, def, &v) &&
         ozni_sema_check_value(s, file, def, tfile, type, pn->text);
}

static bool serve_listed(const ozni_table *serves, ozni_index name) {
  for (ozni_index k = 0; k < ozni_table_count(serves); k++) {
    if (*(const ozni_index *)ozni_table_get(serves, k) == name) {
      return true;
    }
  }
  return false;
}

static void check_serve(sema *s, ozni_index file, const ozni_node *serve, ozni_table *serves) {
  for (ozni_index c = serve->first; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *an = nd(s, file, c);
    if (an->kind != OZNI_N_After) {
      continue;
    }
    if (!serve_listed(serves, an->text)) {
      ozni_str arg = S(s, an->text);
      ozni_sema_diag(s, OZNI_D_NAM_undefined, file, an->name_start, an->name_end, &arg, 1);
    }
    ozni_qty gap;
    ozni_dimvec time = {{0}};
    int dim = dim_named(s, LANG(Time));
    if (dim >= 0) {
      time.e[dim] = 1;
    }
    if (an->first != 0 && ozni_sema_value_qty(s, file, an->first, &gap) && gap.known && !dims_equal(gap.d, time)) {
      ozni_str args[2] = {S(s, ozni_sema_dim_name_text(s, gap.d)), S(s, named(s, LANG(Time)))};
      diag_node(s, OZNI_D_TYP_dimension, file, nd(s, file, an->first), args, 2);
    }
  }
  if (!serve_listed(serves, serve->text) && !ozni_table_push(serves, &serve->text, nullptr)) {
    s->c->oom = true;
  }
}

static void check_serving(sema *s, ozni_index file, ozni_index node, ozni_table *serves, uint32_t depth) {
  const ozni_node *n = nd(s, file, node);
  ozni_str written = S(s, n->text);
  bool plate = n->kind == OZNI_N_Plate, choose = n->kind == OZNI_N_Choose;
  if (n->kind == OZNI_N_Serve) {
    check_serve(s, file, n, serves);
  } else if ((plate || choose) && !str_is(written, "perPerson") && !(plate && str_is(written, "shared"))) {
    ozni_str args[2] = {ozni_sema_word(plate ? "plate" : "choose"), written};
    ozni_sema_diag(s, OZNI_D_TYP_axisValue, file, n->name_start, n->name_end, args, 2);
  }
  for (ozni_index c = n->first; depth < 256 && c != 0; c = nd(s, file, c)->next) {
    check_serving(s, file, c, serves, depth + 1);
  }
}

static bool reversed_written(sema *s, ozni_index mod, ozni_index file, const ozni_node *n) {
  ozni_ival iv;
  if (n->kind == OZNI_N_NumberRange) {
    ozni_str t = S(s, n->text);
    return ozni_sema_ival_parse(t.p, t.len, &iv) && ozni_rat_cmp(iv.lo, iv.hi) > 0;
  }
  if (n->kind == OZNI_N_Quantity) {
    for (ozni_index c = n->first; c != 0; c = nd(s, file, c)->next) {
      ozni_str t = S(s, nd(s, file, c)->text);
      if (nd(s, file, c)->kind == OZNI_N_QtyPart && ozni_sema_ival_parse(t.p, t.len, &iv) &&
          ozni_rat_cmp(iv.lo, iv.hi) > 0) {
        return true;
      }
    }
    return false;
  }
  if (n->kind != OZNI_N_Range || n->first == 0 || nd(s, file, n->first)->next == 0) {
    return false;
  }
  const ozni_node *lo = nd(s, file, n->first), *hi = nd(s, file, lo->next);
  ozni_qty a = {0}, b = {0};
  if (lo->kind == OZNI_N_Number && hi->kind == OZNI_N_Number) {
    ozni_str x = S(s, lo->text), y = S(s, hi->text);
    return ozni_sema_ival_parse(x.p, x.len, &a.v) && ozni_sema_ival_parse(y.p, y.len, &b.v) &&
           ozni_rat_cmp(a.v.lo, b.v.hi) > 0;
  }
  return lo->kind == OZNI_N_Quantity && hi->kind == OZNI_N_Quantity &&
         ozni_sema_qty_of(s, mod, file, n->first, &a, false) && ozni_sema_qty_of(s, mod, file, lo->next, &b, false) &&
         dims_equal(a.d, b.d) && ozni_rat_cmp(a.v.lo, b.v.hi) > 0;
}

static bool data_of_others(sema *s, ozni_index file, const ozni_node *n) {
  bool table = n->kind == OZNI_N_Property && n->first != 0 && nd(s, file, n->first)->kind == OZNI_N_Record;
  return n->kind == OZNI_N_Annotation || table ||
         (n->kind == OZNI_N_Section && str_is(S(s, n->text), FIELD(ingredient_estimates)));
}

static void reversed_in(sema *s, ozni_index mod, ozni_index file, ozni_index node, uint32_t depth) {
  const ozni_node *n = nd(s, file, node);
  if (depth > 256 || data_of_others(s, file, n)) {
    return;
  }
  if (reversed_written(s, mod, file, n)) {
    ozni_str arg = n->kind == OZNI_N_NumberRange ? S(s, n->text) : src_text(s, file, n);
    ozni_sema_diag_once_at(s, OZNI_D_TYP_reversedRange, file, n->span.start, n->span.end, &arg, 1);
    return;
  }
  for (ozni_index c = n->first; c != 0; c = nd(s, file, c)->next) {
    reversed_in(s, mod, file, c, depth + 1);
  }
}

static void reversed_ranges(sema *s) {
  for (ozni_index mi = 0; mi < ozni_table_count(s->pr->modules); mi++) {
    const ozni_module *m = mod_at(s, mi);
    if (!m->is_std && m->file < s->c->nuser) {
      reversed_in(s, mi, m->file, m->root, 0);
    }
  }
}

void ozni_decl_check(sema *s, bool std) {
  check_codes(s, std);
  if (!std) {
    reversed_ranges(s);
  }
  check_durations(s);
  for (ozni_index mi = 0; mi < ozni_table_count(s->pr->modules); mi++) {
    const ozni_module *m = mod_at(s, mi);
    if (m->is_std != std) {
      continue;
    }
    s->eval.mod = mi;
    check_unstated(s, m->file, m->root, 0, 0, false, 0);
    if (ozni_sema_record_on(s, m)) {
      check_mark_targets(s, m->file, m->root, 0, false, 0);
    }
    for (ozni_index c = nd(s, m->file, m->root)->first; c != 0; c = nd(s, m->file, c)->next) {
      ozni_node_kind k = nd(s, m->file, c)->kind;
      if (k == OZNI_N_Ingredient || k == OZNI_N_Trait) {
        check_part_names(s, m->file, c);
      }
    }
    for (ozni_index d = 0; d < ozni_table_count(m->defs); d++) {
      ozni_index an = def_at(s, mi, d)->node;
      ozni_node_kind k = nd(s, m->file, an)->kind;
      if (k == OZNI_N_Action) {
        ozni_sema_check_list_params(s, m->file, an);
        ozni_sema_check_medium_fields(s, m->file, an);
        ozni_sema_check_effect_shown(s, m->file, an);
      }
      for (ozni_index c = k == OZNI_N_Action ? nd(s, m->file, an)->first : 0; c != 0; c = nd(s, m->file, c)->next) {
        if (nd(s, m->file, c)->kind == OZNI_N_Output && nd(s, m->file, c)->first != 0) {
          ozni_sema_check_output(s, m->file, an, nd(s, m->file, c)->first);
        }
      }
      if (k == OZNI_N_Type) {
        ozni_sema_check_diner_fields(s, m->file, an);
      }
      bool runnable = k == OZNI_N_Recipe || k == OZNI_N_Menu;
      if (k == OZNI_N_Action || k == OZNI_N_Alias || runnable) {
        ozni_sema_check_value_args(s, m->file, an);
      }
      for (ozni_index c = k == OZNI_N_Action || k == OZNI_N_Type || runnable ? nd(s, m->file, an)->first : 0; c != 0;
           c = nd(s, m->file, c)->next) {
        if (nd(s, m->file, c)->kind == OZNI_N_Param || nd(s, m->file, c)->kind == OZNI_N_TypeField) {
          ozni_decl_default(s, m->file, c, runnable);
        }
      }
      ozni_table *serves = runnable ? ozni_table_new(s->c->arena, sizeof(ozni_index)) : nullptr;
      if (serves != nullptr) {
        check_serving(s, m->file, an, serves, 0);
      }
    }
  }
  ozni_sema_check_duplicates(s, std);
  if (!std) {
    load_rules(s);
  }
}
