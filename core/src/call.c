/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include "keys.h"
#include "sema_int.h"

static value call_composite(sema *s, ozni_index file, const ozni_node *call, ozni_index afile, ozni_index anode,
                            ozni_index block, const value *params, const ozni_index *pnames, uint32_t np,
                            vessel_hint *vh, need_note *needs) {
  ozni_index saved_file = s->eval.file, saved_mod = s->eval.mod, saved_node = s->eval.last_node;
  ozni_table *saved_scope = s->eval.scope;
  value saved_last = s->eval.last;
  s->eval.scope = ozni_table_new(s->c->arena, sizeof(binding));
  if (s->eval.scope == nullptr) {
    s->c->oom = true;
    s->eval.scope = saved_scope;
    return unknown();
  }
  for (uint32_t k = 0; k < np; k++) {
    if (ozni_sema_first_name(pnames, k)) {
      ozni_sema_bind(s, pnames[k], params[k]);
    }
  }
  s->eval.file = afile;
  s->eval.mod = ozni_sema_mod_at_node(s, afile, anode);
  s->eval.last = unknown();
  s->eval.untracked++;
  ozni_sema_eval_nested(s, block, vh, needs);
  s->eval.untracked--;
  value result = s->eval.last;
  s->eval.file = saved_file;
  s->eval.mod = saved_mod;
  s->eval.scope = saved_scope;
  s->eval.last = saved_last;
  s->eval.last_node = saved_node;
  ozni_index output = 0;
  for (ozni_index c = nd(s, afile, anode)->first; c != 0; c = nd(s, afile, c)->next) {
    if (nd(s, afile, c)->kind == OZNI_N_Output) {
      output = nd(s, afile, c)->first;
    }
  }
  match_verdict fits =
      result.kind == V_FOOD && output != 0
          ? ozni_sema_matches(s, result.f, result.f, afile, output,
                              ozni_sema_output_param(s, afile, anode, output) != 0 ? MATCH_NO_TYPE : 0, 0)
          : MATCH_HOLDS;
  if (fits != MATCH_HOLDS) {
    ozni_buf b = {.a = s->c->allocator};
    ozni_sema_put_food_type(s, &b, result.f);
    ozni_index from = ozni_table_count(s->c->diags);
    if (b.failed) {
      s->c->oom = true;
    } else {
      ozni_str args[2] = {S(s, nd(s, afile, anode)->text), {b.p, (uint32_t)b.len}};
      diag_node(s, OZNI_D_TYP_outputMismatch, file, call, args, 2);
    }
    if (fits == MATCH_SOME) {
      ozni_sema_possible_since(s, from);
    }
    ozni_buf_discard(&b);
  }
  return result;
}

static bool std_enum(sema *s, ozni_index afile, ozni_index type, const char *name) {
  ozni_index df, dn;
  return type != 0 && ozni_sema_find_from(s, afile, nd(s, afile, type)->text, &df, &dn) &&
         nd(s, df, dn)->kind == OZNI_N_Enum && str_is(S(s, nd(s, df, dn)->text), name) &&
         mod_at(s, ozni_sema_mod_of_file(s, df))->is_std;
}

static bool std_heat(sema *s, ozni_index afile, ozni_index pnode) {
  return std_enum(s, afile, field_type_node(s, afile, pnode), LANG_OWNER(Heat, low));
}

static bool uncovered_lid(sema *s, ozni_index afile, const ozni_index *pnodes, const value *params, uint32_t np) {
  for (uint32_t k = 0; k < np; k++) {
    ozni_index type = field_type_node(s, afile, pnodes[k]), range;
    if (params[k].kind == V_ENUM && type != 0 &&
        std_enum(s, afile, ozni_sema_base_type(s, afile, type, &range), LANG_OWNER(Lid, uncovered)) &&
        str_is(S(s, params[k].name), LANG_OF(Lid, uncovered))) {
      return true;
    }
  }
  return false;
}

static ozni_index heat_argument(sema *s, ozni_index afile, const ozni_index *pnodes, const value *params,
                                uint32_t np) {
  for (uint32_t k = 0; k < np; k++) {
    if (params[k].kind == V_ENUM && std_heat(s, afile, pnodes[k])) {
      return params[k].name;
    }
  }
  return 0;
}

static void uneven_addition(sema *s, const value *items, uint32_t n, ozni_index file, const ozni_node *call,
                            ozni_index afile, ozni_index anode) {
  if (!s->c->est.on || ozni_sema_ordered_output_arg(s, afile, anode, named(s, LANG(doneness))) == nullptr) {
    return;
  }
  uint32_t m = 0;
  for (uint32_t i = 0; i < n; i++) {
    m += items[i].kind == V_FOOD ? leaves(items[i].f) : 0;
  }
  ozni_est_part *parts = ozni_arena_alloc(s->c->arena, (m + 1) * sizeof *parts);
  ozni_index *types = ozni_arena_alloc(s->c->arena, (m + 1) * sizeof *types);
  ozni_est_request *r = parts != nullptr && types != nullptr ? ozni_sema_est_request(s, OZNI_EST_ORDER) : nullptr;
  if (r == nullptr) {
    s->c->oom = true;
    return;
  }
  uint32_t j = 0;
  for (uint32_t i = 0; i < n; i++) {
    for (uint32_t k = 0; items[i].kind == V_FOOD && k < leaves(items[i].f); k++) {
      const food *l = leaf(items[i].f, k);
      parts[j] = ozni_sema_est_part(s, l);
      types[j++] = l->type;
    }
  }
  r->file = file;
  r->at = call;
  r->action = nd(s, afile, anode)->text;
  r->stage = named(s, LANG_OF(doneness, done));
  r->parts = parts;
  r->types = types;
  r->n = m;
}

bool ozni_sema_enum_has(sema *s, ozni_index ef, ozni_index en, ozni_index name) {
  for (ozni_index v = nd(s, ef, en)->first; v != 0; v = nd(s, ef, v)->next) {
    if (nd(s, ef, v)->kind == OZNI_N_Value && nd(s, ef, v)->text == name) {
      return true;
    }
  }
  return false;
}

static ozni_index holding_kind(sema *s, ozni_index afile, ozni_index anode) {
  ozni_index holding = named(s, LANG(Holding));
  for (ozni_index c = nd(s, afile, anode)->first; c != 0; c = nd(s, afile, c)->next) {
    if (nd(s, afile, c)->kind != OZNI_N_Uses || !ozni_key_first(s->pr, afile, nd(s, afile, anode)->first, c)) {
      continue;
    }
    for (ozni_index u = nd(s, afile, c)->first; u != 0; u = nd(s, afile, u)->next) {
      ozni_index kf, kn;
      if (nd(s, afile, u)->kind == OZNI_N_TypeRef && ozni_sema_find_from(s, afile, nd(s, afile, u)->text, &kf, &kn) &&
          nd(s, kf, kn)->kind == OZNI_N_Kind && ozni_sema_kind_is(s, kf, kn, holding, 0)) {
        return nd(s, afile, u)->text;
      }
    }
  }
  return 0;
}

bool ozni_sema_in_recipe_body(const sema *s) { return s->eval.cframe == nullptr; }

static bool time_unstated(sema *s, ozni_index afile, ozni_index anode, const value *params, const ozni_index *pnames,
                          uint32_t np, uint32_t dur, const until_note *note) {
  ozni_index takes = ozni_sema_takes_in(s, afile, anode);
  ozni_rat lo, hi;
  if (takes != 0 && nd(s, afile, takes)->first != 0 &&
      ozni_sema_takes_time(s, afile, nd(s, afile, takes)->first, params, pnames, np, &lo, &hi)) {
    return false;
  }
  bool unstated = false, vague = false;
  for (uint32_t k = 0; k < np; k++) {
    if ((dur >> k & 1) == 0) {
      continue;
    }
    if (params[k].kind == V_QTY && params[k].q.known) {
      return false;
    }
    unstated = unstated || params[k].unstated;
    vague = vague || params[k].vague;
  }
  return unstated || note->unknown || (ozni_sema_record_on(s, mod_at(s, s->eval.mod)) && vague);
}

sort ozni_sema_type_sort(sema *s, ozni_index tfile, ozni_index type, bool runnable) {
  sort out = {SORT_NONE, 0, 0, false};
  if (type == 0) {
    return out;
  }
  const ozni_node *tn = nd(s, tfile, type);
  out.optional = tn->kind == OZNI_N_OptionalType;
  if (tn->kind == OZNI_N_ListType) {
    const ozni_node *el = tn->first != 0 ? nd(s, tfile, tn->first) : nullptr;
    out.kind =
        el != nullptr && el->kind == OZNI_N_TypeRef && ozni_sema_food_ref(s, tfile, el->text) ? SORT_FOODS : SORT_NONE;
    return out;
  }
  ozni_index range, df, dn;
  const ozni_node *bn = nd(s, tfile, ozni_sema_base_type(s, tfile, type, &range));
  if (bn->kind != OZNI_N_TypeRef) {
    return out;
  }
  if (ozni_sema_dim_index(s, bn->text) >= 0) {
    out.kind = SORT_QTY;
  } else if (ozni_sema_food_ref(s, tfile, bn->text)) {
    out.kind = SORT_FOOD;
  } else if (ozni_sema_find_from(s, tfile, bn->text, &df, &dn)) {
    ozni_node_kind k = nd(s, df, dn)->kind;
    out.kind = k == OZNI_N_Enum ? SORT_ENUM : k == OZNI_N_Trait && runnable ? SORT_FOOD
             : k == OZNI_N_Trait || k == OZNI_N_Kind ? SORT_EQUIPMENT : SORT_NONE;
    out.efile = df;
    out.enode = dn;
  }
  return out;
}

static ozni_str sort_word(sema *s, sort want) {
  return want.kind == SORT_FOOD        ? ozni_sema_word(LANG(Food))
         : want.kind == SORT_QTY       ? ozni_sema_word("Quantity")
         : want.kind == SORT_ENUM      ? S(s, nd(s, want.efile, want.enode)->text)
         : want.kind == SORT_EQUIPMENT ? ozni_sema_word("Equipment")
         : want.kind == SORT_VALUE     ? ozni_sema_word("Value")
                                       : ozni_sema_word("List");
}

const char *ozni_sema_kind_word(vkind k) {
  return k == V_QTY ? "Quantity" : k == V_FOOD ? LANG(Food) : k == V_STR ? "String" : k == V_LIST ? "List"
       : k == V_UNDECIDED ? "Range" : k == V_BOOL ? "Bool" : k == V_TUPLE ? "Tuple" : k == V_NONE ? "Nothing"
       : k == V_CHOICE ? "Choice" : "Value";
}

bool ozni_sema_value_name(const sema *s, ozni_index name) {
  for (ozni_index v = 0; v < ozni_table_count(s->pr->values); v++) {
    if (*(const ozni_index *)ozni_table_get(s->pr->values, v) == name) {
      return true;
    }
  }
  return false;
}

bool ozni_sema_definition_name(sema *s, ozni_index file, ozni_index node, ozni_index *df, ozni_index *dn) {
  const ozni_node *n = nd(s, file, node);
  value local;
  ozni_index name = n->kind == OZNI_N_Name || n->kind == OZNI_N_Member ? ozni_sema_callee_name(s, file, node) : 0;
  return name != 0 && !(n->kind == OZNI_N_Name && ozni_sema_lookup_local(s, name, &local)) &&
         ozni_sema_find_from(s, file, name, df, dn);
}

static bool equipment(const sema *s, ozni_index file, ozni_index node) {
  ozni_node_kind k = nd(s, file, node)->kind;
  return k == OZNI_N_Kind || k == OZNI_N_Trait || k == OZNI_N_Vessel;
}

const char *ozni_sema_found_word(sema *s, ozni_index file, ozni_index node, const value *v) {
  const ozni_node *n = nd(s, file, node);
  ozni_index df, dn;
  if (n->kind == OZNI_N_Construct || n->kind == OZNI_N_Record) {
    return "Record";
  }
  if (ozni_sema_definition_name(s, file, node, &df, &dn)) {
    return equipment(s, df, dn) ? "Equipment" : "Definition";
  }
  return v->kind == V_UNKNOWN || (v->kind == V_ENUM && !ozni_sema_value_name(s, v->name))
             ? nullptr
             : ozni_sema_kind_word(v->kind);
}

void ozni_sema_mention(const value *v) {
  if (v->kind == V_FOOD && v->f != nullptr) {
    v->f->mentioned = true;
  }
  for (ozni_index i = 0; v->kind == V_LIST && v->items != nullptr && i < ozni_table_count(v->items); i++) {
    ozni_sema_mention(ozni_table_get(v->items, i));
  }
  for (ozni_index i = 0; v->kind == V_CHOICE && v->items != nullptr && i < ozni_table_count(v->items); i++) {
    ((const chosen *)ozni_table_get(v->items, i))->f->mentioned = true;
  }
}

void ozni_sema_refuse(const sema *s, const value *v) {
  if (s->eval.dry == 0) {
    ozni_sema_mention(v);
  }
}

void ozni_sema_sort_error(sema *s, sort want, ozni_index file, ozni_index node, const char *found) {
  const ozni_node *n = nd(s, file, node);
  if (found != nullptr && !(n->kind == OZNI_N_Name && ozni_sema_diag_inside(s, file, n))) {
    ozni_str args[2] = {sort_word(s, want), ozni_sema_word(found)};
    diag_node(s, OZNI_D_TYP_type, file, n, args, 2);
  }
}

bool ozni_sema_foods_fit(sema *s, ozni_index file, ozni_index node, const value *v) {
  bool all = true;
  ozni_index item = nd(s, file, node)->kind == OZNI_N_List ? nd(s, file, node)->first : 0;
  for (ozni_index i = 0; v->items != nullptr && i < ozni_table_count(v->items); i++) {
    while (item != 0 && nd(s, file, item)->kind == OZNI_N_Annotation) {
      item = nd(s, file, item)->next;
    }
    const value *iv = ozni_table_get(v->items, i);
    if (iv->kind != V_FOOD) {
      all = false;
      if (item != 0) {
        ozni_sema_sort_error(s, (sort){.kind = SORT_FOOD}, file, item, ozni_sema_found_word(s, file, item, iv));
      }
    }
    item = item != 0 ? nd(s, file, item)->next : 0;
  }
  return all;
}

bool ozni_sema_sort_fits(sema *s, sort want, ozni_index file, ozni_index node, const value *v) {
  if (want.kind == SORT_NONE || v->unstated || v->vague ||
      (want.optional && v->kind == V_ENUM && str_is(S(s, v->name), "none"))) {
    return true;
  }
  bool foods = want.kind == SORT_FOOD || want.kind == SORT_FOODS;
  if ((want.kind == SORT_FOOD && v->kind == V_FOOD) || (want.kind == SORT_QTY && v->kind == V_QTY) ||
      (want.kind == SORT_LIST && v->kind == V_LIST) ||
      (want.kind == SORT_ENUM && v->kind == V_ENUM && ozni_sema_enum_has(s, want.efile, want.enode, v->name)) ||
      (foods && v->kind == V_LIST && ozni_sema_foods_fit(s, file, node, v))) {
    return true;
  }
  const char *found = foods && v->kind == V_LIST ? nullptr : ozni_sema_found_word(s, file, node, v);
  ozni_index df, dn;
  if (found == nullptr && !foods) {
    return true;
  }
  if (found != nullptr && want.kind == SORT_EQUIPMENT && ozni_sema_definition_name(s, file, node, &df, &dn) &&
      equipment(s, df, dn)) {
    ozni_index type = nd(s, want.efile, want.enode)->text;
    if (ozni_sema_kind_is(s, df, dn, type, 0)) {
      return true;
    }
    ozni_str args[2] = {S(s, type), src_text(s, file, nd(s, file, node))};
    diag_node(s, OZNI_D_TYP_type, file, nd(s, file, node), args, 2);
  } else if (want.kind == SORT_ENUM && v->kind == V_ENUM && found != nullptr) {
    ozni_str args[2] = {sort_word(s, want), S(s, v->name)};
    diag_node(s, OZNI_D_TYP_axisValue, file, nd(s, file, node), args, 2);
  } else {
    ozni_sema_sort_error(s, want, file, node, found);
  }
  return false;
}

bool ozni_sema_one_fits(sema *s, sort_kind want, ozni_index node, const value *v) {
  if (want == SORT_FOOD && v->kind == V_LIST) {
    ozni_sema_sort_error(s, (sort){.kind = want}, s->eval.file, node, ozni_sema_kind_word(V_LIST));
    return false;
  }
  return ozni_sema_sort_fits(s, (sort){.kind = want}, s->eval.file, node, v);
}

static uint32_t collect_params(sema *s, ozni_index afile, const ozni_node *act, value *params, ozni_index *pnames,
                               ozni_index *pnodes, ozni_index *argnodes, bool *set) {
  uint32_t np = 0;
  for (ozni_index c = act->first; c != 0; c = nd(s, afile, c)->next) {
    if (nd(s, afile, c)->kind == OZNI_N_Param && np == OZNI_LV_actionParams) {
      ozni_limit_hit(s->c, OZNI_LI_actionParams);
      break;
    }
    if (nd(s, afile, c)->kind == OZNI_N_Param) {
      pnames[np] = nd(s, afile, c)->text;
      pnodes[np] = c;
      set[np] = false;
      argnodes[np] = 0;
      params[np++] = unknown();
    }
  }
  return np;
}

static uint32_t bind_args(sema *s, ozni_index file, const ozni_node *call, ozni_index afile, ozni_index anode,
                          const ozni_node *act, value *params, const ozni_index *pnames, ozni_index *argnodes,
                          bool *set, uint32_t np, value *shown, ozni_index *shown_names, uint32_t *shown_of,
                          const ozni_node **until_arg, vessel_hint *vh, need_note *needs) {
  uint32_t pos = 0;
  uint32_t nshown = 0;
  for (uint32_t k = 0; k < OZNI_LV_actionParams; k++) {
    shown_of[k] = UINT32_MAX;
  }
  const ozni_node *until = nullptr;
  bool takes_until = ozni_sema_ordered_output_arg(s, afile, anode, 0) != nullptr;
  for (ozni_index arg = nd(s, file, call->first)->next; arg != 0; arg = nd(s, file, arg)->next) {
    const ozni_node *an = nd(s, file, arg);
    if (an->kind == OZNI_N_Annotation) {
      continue;
    }
    ozni_index name = 0;
    value v;
    if (an->kind == OZNI_N_NamedArg && takes_until && str_is(S(s, an->text), "until") && until == nullptr) {
      until = an;
      ozni_str ut = an->first != 0 ? src_text(s, file, nd(s, file, an->first)) : (ozni_str){"", 0};
      if (nshown < OZNI_LV_actionParams) {
        shown_names[nshown] = an->text;
        shown[nshown++] = (value){.kind = V_STR, .name = ozni_sema_intern(s, ut.p, ut.len)};
      }
      continue;
    }
    if (an->kind == OZNI_N_NamedArg) {
      name = an->text;
      v = an->first != 0 ? ozni_sema_eval(s, an->first, vh, needs) : unknown();
      bool known = false;
      for (uint32_t k = 0; k < np; k++) {
        if (pnames[k] != name) {
          continue;
        }
        known = true;
        if (set[k]) {
          if (ozni_key_first(s->pr, file, nd(s, file, call->first)->next, arg)) {
            ozni_str args[2] = {S(s, act->text), S(s, name)};
            diag_node(s, OZNI_D_NAM_duplicateArgument, file, an, args, 2);
          }
          ozni_sema_refuse(s, &v);
          continue;
        }
        params[k] = v;
        set[k] = true;
        shown_of[k] = nshown;
        argnodes[k] = an->first;
      }
      if (!known) {
        ozni_str args[2] = {S(s, act->text), S(s, name)};
        diag_node(s, OZNI_D_NAM_unknownArgument, file, an, args, 2);
        ozni_sema_refuse(s, &v);
      }
    } else {
      v = ozni_sema_eval(s, arg, vh, needs);
      while (pos < np && set[pos]) {
        pos++;
      }
      if (pos < np) {
        params[pos] = v;
        set[pos] = true;
        shown_of[pos] = nshown;
        argnodes[pos] = arg;
        pos++;
      } else {
        ozni_str arg_name = S(s, act->text);
        diag_node(s, OZNI_D_NAM_arity, file, an, &arg_name, 1);
        ozni_sema_refuse(s, &v);
      }
    }
    if (nshown < OZNI_LV_actionParams) {
      shown_names[nshown] = name;
      shown[nshown++] = v;
    }
  }
  *until_arg = until;
  return nshown;
}

static void fill_defaults(sema *s, ozni_index file, const ozni_node *call, ozni_index afile, const ozni_node *act,
                          value *params, const ozni_index *pnames, const ozni_index *pnodes, const bool *set,
                          uint32_t np, uint32_t dur, const ozni_node *until, vessel_hint *vh, need_note *needs) {
  for (uint32_t k = 0; k < np; k++) {
    if (set[k]) {
      continue;
    }
    bool has_default = false;
    for (ozni_index c = nd(s, afile, pnodes[k])->first; c != 0; c = nd(s, afile, c)->next) {
      if (nd(s, afile, c)->kind == OZNI_N_Default && nd(s, afile, c)->first != 0) {
        has_default = true;
        if (s->eval.dry != 0) {
          continue;
        }
        ozni_index saved_file = s->eval.file;
        s->eval.file = afile;
        params[k] = ozni_sema_eval(s, nd(s, afile, c)->first, vh, needs);
        s->eval.file = saved_file;
        s->eval.quiet++;
        if (!ozni_sema_sort_fits(s, ozni_sema_type_sort(s, afile, field_type_node(s, afile, pnodes[k]), false), afile,
                                 nd(s, afile, c)->first, &params[k])) {
          params[k] = unknown();
        }
        s->eval.quiet--;
        if (ozni_sema_in_recipe_body(s) && ozni_sema_record_on(s, mod_at(s, s->eval.mod)) &&
            ozni_sema_quantity_param(s, afile, pnodes[k]) &&
            ((dur >> k & 1) != 0 || !ozni_sema_none_default(s, afile, pnodes[k]))) {
          ozni_str args[3] = {S(s, act->text), S(s, pnames[k]), src_text(s, afile, nd(s, afile, nd(s, afile, c)->first))};
          diag_node(s, OZNI_D_REC_defaultArgument, file, call, args, 3);
        }
      }
    }
    if (!has_default && !(until != nullptr && (dur >> k & 1) != 0)) {
      ozni_str args[2] = {S(s, act->text), S(s, pnames[k])};
      diag_node(s, OZNI_D_NAM_arity, file, call, args, 2);
    }
  }
}

static bool refuse_unfit(sema *s, ozni_index file, ozni_index afile, value *params, const ozni_index *pnodes,
                         const ozni_index *argnodes, uint32_t np, value *refused) {
  bool bad = false;
  for (uint32_t k = 0; k < np; k++) {
    refused[k] = unknown();
    if (argnodes[k] != 0 &&
        !ozni_sema_sort_fits(s, ozni_sema_type_sort(s, afile, field_type_node(s, afile, pnodes[k]), false), file,
                             argnodes[k], &params[k])) {
      refused[k] = params[k];
      params[k] = unknown();
      bad = true;
    }
  }
  return bad;
}

static void check_dry_dims(sema *s, ozni_index file, ozni_index afile, const value *params, const ozni_index *pnodes,
                           const ozni_index *argnodes, uint32_t np) {
  for (uint32_t k = 0; k < np; k++) {
    ozni_index qfile, qnode, qtrail, ptype = field_type_node(s, afile, pnodes[k]);
    bool *reported;
    if (argnodes[k] != 0 && params[k].kind == V_QTY && ptype != 0 && ozni_sema_dim_type(s, afile, ptype) &&
        ozni_sema_qty_site(s, file, argnodes[k], &qfile, &qnode, &qtrail, &reported)) {
      ozni_index saved_trail = s->eval.trail;
      s->eval.trail = qtrail;
      ozni_sema_check_dim(s, params[k].q, afile, ptype, qfile, qnode);
      s->eval.trail = saved_trail;
    }
  }
}

static void combine_lists(sema *s, ozni_index file, const ozni_node *call, ozni_index afile, ozni_index anode,
                          value *params, const ozni_index *pnodes, const ozni_index *argnodes, uint32_t np,
                          const ozni_table **litems, value *shown, const uint32_t *shown_of, uint32_t nshown) {
  for (uint32_t k = 0; k < np; k++) {
    litems[k] = nullptr;
    if (params[k].kind == V_LIST && params[k].items != nullptr) {
      uint32_t n = ozni_table_count(params[k].items);
      value items[OZNI_LV_combineItems];
      if (n > OZNI_LV_combineItems) {
        ozni_limit_hit(s->c, OZNI_LI_combineItems);
      }
      for (uint32_t i = 0; i < n && i < OZNI_LV_combineItems; i++) {
        items[i] = *(const value *)ozni_table_get(params[k].items, i);
      }
      bool foods = true;
      for (uint32_t i = 0; i < n && i < OZNI_LV_combineItems; i++) {
        foods = foods && items[i].kind == V_FOOD;
      }
      ozni_index ptype = 0;
      for (ozni_index c = nd(s, afile, pnodes[k])->first; c != 0; c = nd(s, afile, c)->next) {
        if (nd(s, afile, c)->kind != OZNI_N_Default) {
          ptype = c;
        }
      }
      bool combining = ptype != 0 && nd(s, afile, ptype)->kind == OZNI_N_ListType &&
                       field_on(s, afile, anode, OZNI_F_action_combine);
      if (foods && ptype != 0 && (nd(s, afile, ptype)->kind == OZNI_N_TypeRef || combining)) {
        const ozni_node *argn = nullptr;
        for (ozni_index arg = nd(s, file, call->first)->next; arg != 0; arg = nd(s, file, arg)->next) {
          if (nd(s, file, arg)->kind == OZNI_N_List && argn == nullptr) {
            argn = nd(s, file, arg);
          }
        }
        uneven_addition(s, items, n < OZNI_LV_combineItems ? n : OZNI_LV_combineItems, file, call, afile, anode);
        litems[k] = params[k].items;
        params[k] =
            ozni_sema_combine(s, items, n < OZNI_LV_combineItems ? n : OZNI_LV_combineItems, litems[k], file,
                              argn != nullptr ? argn : call, argnodes[k] != 0 ? nd(s, file, argnodes[k]) : nullptr);
        if (shown_of[k] < nshown) {
          shown[shown_of[k]] = params[k];
        }
      }
    }
  }
}

static void check_food_args(sema *s, ozni_index file, ozni_index afile, ozni_index anode, const value *params,
                            const ozni_index *pnames, const ozni_index *pnodes, const ozni_index *argnodes, uint32_t np,
                            const ozni_table *const *litems, bool *unfit) {
  for (uint32_t k = 0; k < np; k++) {
    if (params[k].kind != V_FOOD || argnodes[k] == 0) {
      continue;
    }
    ozni_index ptype = 0;
    for (ozni_index c = nd(s, afile, pnodes[k])->first; c != 0; c = nd(s, afile, c)->next) {
      if (nd(s, afile, c)->kind != OZNI_N_Default) {
        ptype = c;
      }
    }
    const food *pf = params[k].f;
    const ozni_node *argn = nd(s, file, argnodes[k]);
    if (litems[k] != nullptr) {
      ozni_index item_node = argn->kind == OZNI_N_List ? argn->first : 0;
      for (ozni_index i = 0; i < ozni_table_count(litems[k]); i++) {
        while (item_node != 0 && nd(s, file, item_node)->kind == OZNI_N_Annotation) {
          item_node = nd(s, file, item_node)->next;
        }
        const value *item = ozni_table_get(litems[k], i);
        if (item->kind == V_FOOD) {
          unfit[k] = !ozni_sema_check_food_arg(s, pf, item->f, afile, anode, ptype, pnames[k], file,
                                               item_node != 0 ? nd(s, file, item_node) : argn) ||
                     unfit[k];
        }
        if (item_node != 0) {
          item_node = nd(s, file, item_node)->next;
        }
      }
    } else {
      unfit[k] = !ozni_sema_check_food_arg(s, pf, pf, afile, anode, ptype, pnames[k], file, argn);
    }
  }
}

static void check_quantities(sema *s, ozni_index file, ozni_index afile, const value *params, const ozni_index *pnames,
                             const ozni_index *pnodes, const ozni_index *argnodes, uint32_t np, ozni_index *qfiles,
                             ozni_index *qnodes, ozni_index *qtrails, bool *qfailed) {
  for (uint32_t k = 0; k < np; k++) {
    qnodes[k] = 0;
    qfailed[k] = false;
    if (argnodes[k] == 0) {
      continue;
    }
    bool *reported;
    bool fresh = ozni_sema_qty_site(s, file, argnodes[k], &qfiles[k], &qnodes[k], &qtrails[k], &reported);
    ozni_index ptype = field_type_node(s, afile, pnodes[k]);
    if (!fresh) {
      qfailed[k] = true;
    } else if (params[k].kind == V_QTY && ptype != 0 && ozni_sema_dim_type(s, afile, ptype)) {
      ozni_index saved_trail = s->eval.trail;
      s->eval.trail = qtrails[k];
      qfailed[k] = !ozni_sema_check_qty(s, params[k].q, afile, ptype, pnames[k], qfiles[k], qnodes[k]);
      s->eval.trail = saved_trail;
      if (qfailed[k] && reported != nullptr) {
        *reported = true;
      }
    }
  }
}

static bool call_steps(sema *s, ozni_index file, ozni_index callnode, const ozni_node *call, const ozni_node *act,
                       ozni_index afile, ozni_index anode, value *params, ozni_index *pnames, const ozni_index *pnodes,
                       const bool *set, uint32_t np, uint32_t dur, const ozni_node *until, ozni_index *qfiles,
                       ozni_index *qnodes, ozni_index *qtrails, bool *qfailed, value *refused, vessel_hint *vh,
                       need_note *needs, until_note *note, value *result) {
  for (ozni_index c = act->first; c != 0; c = nd(s, afile, c)->next) {
    if (nd(s, afile, c)->kind == OZNI_N_Steps && nd(s, afile, c)->first != 0) {
      cframe *saved_cframe = s->eval.cframe;
      cframe cf = {pnames, qfiles, qnodes, qtrails, qfailed, np};
      s->eval.cframe = &cf;
      value out = call_composite(s, file, call, afile, anode, nd(s, afile, c)->first, params, pnames, np, vh, needs);
      s->eval.cframe = saved_cframe;
      for (uint32_t k = 0; k < np; k++) {
        ozni_sema_mention(&refused[k]);
      }
      s->irb.ir_call_file = file;
      s->irb.ir_call_node = callnode;
      ozni_sema_rslot_call(s, file, act, afile, params, pnames, pnodes, set, np, dur, until,
                           out.kind == V_FOOD && out.f != nullptr ? out.f->irn : 0, true, false, note);
      *result = out;
      return true;
    }
  }
  return false;
}

static void consume_inputs(sema *s, ozni_index file, value *params, const ozni_index *argnodes,
                           const ozni_table *const *litems, value *refused, uint32_t np) {
  for (uint32_t k = 0; k < np; k++) {
    if (params[k].kind == V_FOOD && argnodes[k] != 0 && litems[k] == nullptr) {
      ozni_sema_consume(s, &params[k], file, argnodes[k]);
    }
    ozni_sema_mention(&refused[k]);
  }
}

static ozni_index output_type(sema *s, ozni_index afile, const ozni_node *act) {
  ozni_index output = 0;
  for (ozni_index c = act->first; c != 0; c = nd(s, afile, c)->next) {
    if (nd(s, afile, c)->kind == OZNI_N_Output) {
      output = nd(s, afile, c)->first;
    }
  }
  return output;
}

static food *typed_output(sema *s, ozni_index file, const ozni_node *call, const ozni_node *act, ozni_index afile,
                          ozni_index anode, ozni_index output, value *params, const ozni_index *pnames,
                          const ozni_index *pnodes, const ozni_index *argnodes, const bool *set, uint32_t np,
                          const bool *unfit, bool *no_value, bool *lost, const food **heated, uint32_t *joined_from) {
  food *out = nullptr;
  ozni_index df, dn;
  bool named = false;
  uint32_t from = 0;
  for (uint32_t k = 0; k < np; k++) {
    if (pnames[k] == nd(s, afile, output)->text) {
      named = true;
      bool food_in = params[k].kind == V_FOOD && ozni_sema_food_param(s, afile, pnodes[k]);
      out = food_in ? ozni_sema_food_copy(s, params[k].f) : nullptr;
      from = k;
    }
  }
  if (out != nullptr && !ozni_sema_effect_values_ok(s, afile, output, params, pnames, argnodes, np, file, call)) {
    out = nullptr;
    *no_value = true;
  } else if (out != nullptr && !unfit[from] && ozni_sema_effects_lost(s, params[from].f, afile, output)) {
    ozni_buf b = {.a = s->c->allocator};
    ozni_sema_put_food_type(s, &b, params[from].f);
    if (b.failed) {
      s->c->oom = true;
    } else {
      ozni_str args[2] = {S(s, act->text), {b.p != nullptr ? b.p : "", (uint32_t)b.len}};
      diag_node(s, OZNI_D_TYP_effectLost, file, argnodes[from] != 0 ? nd(s, file, argnodes[from]) : call, args, 2);
    }
    ozni_buf_discard(&b);
    *lost = true;
  } else if (out != nullptr) {
    ozni_sema_apply_effects(s, out, afile, output, params, pnames, set, np, file, call);
    *heated = params[from].f;
    *joined_from = from;
    ozni_sema_absorb(s, out, from, afile, anode, params, pnames, argnodes, np, file, call);
    ozni_sema_hold_inputs(s, out, params[from].f, from, afile, anode, params, pnames, pnodes, np);
    out->altered = true;
  } else if (!named && ozni_sema_find_from(s, afile, nd(s, afile, output)->text, &df, &dn) &&
             nd(s, df, dn)->kind == OZNI_N_Ingredient) {
    out = ozni_sema_food_new_in(s, afile, nd(s, afile, output)->text);
    bool sized = false;
    if (out != nullptr) {
      out->converted = true;
    }
    for (uint32_t k = 0; out != nullptr && k < np; k++) {
      const ozni_table *list = params[k].kind == V_LIST ? params[k].items : nullptr;
      for (ozni_index i = 0; list != nullptr && i < ozni_table_count(list); i++) {
        const value *item = ozni_table_get(list, i);
        if (item->kind == V_FOOD) {
          ozni_sema_inherit_traits(s, out, item->f);
          ozni_sema_carry_input(s, out, item->f);
        }
      }
      if (params[k].kind != V_FOOD) {
        continue;
      }
      ozni_sema_inherit_traits(s, out, params[k].f);
      ozni_sema_carry_input(s, out, params[k].f);
      if (!sized && params[k].f->amount.known) {
        out->amount = params[k].f->amount;
        sized = true;
      }
    }
  }
  return out;
}

static void apply_until_arg(sema *s, ozni_index file, const ozni_node *call, const ozni_node *until,
                            const ozni_node *act, ozni_index afile, ozni_index anode, const value *params,
                            const ozni_index *pnodes, const bool *set, uint32_t np, uint32_t dur, const food *heated,
                            food *out, until_note *note) {
  const food *in = nullptr;
  bool timed = false;
  for (uint32_t k = 0; k < np; k++) {
    in = in == nullptr && params[k].kind == V_FOOD ? params[k].f : in;
    timed = timed || ((dur >> k & 1) != 0 && set[k]);
  }
  in = heated != nullptr && field_on(s, afile, anode, OZNI_F_action_joins) ? heated : in;
  ozni_sema_apply_until(s, file, until, act, afile, anode, in, out, dur != 0, timed, note);
  if (note->request != 0) {
    ozni_est_request *r = ozni_table_at(s->asks.est_requests, note->request - 1);
    r->file = file;
    r->at = call;
    r->heat = heat_argument(s, afile, pnodes, params, np);
  }
}

static food *apply_written_times(sema *s, ozni_index file, const ozni_node *call, const ozni_node *act,
                                 ozni_index afile, ozni_index anode, value *params, const ozni_index *pnames,
                                 const ozni_index *pnodes, const bool *set, const bool *qfailed, uint32_t np,
                                 uint32_t dur, const food *heated, food *out, uint32_t joined_from) {
  bool uncovered = heated != nullptr && out != nullptr && uncovered_lid(s, afile, pnodes, params, np);
  for (uint32_t k = 0; heated != nullptr && out != nullptr && k < np; k++) {
    if ((dur >> k & 1) != 0 && set[k] && !qfailed[k] && params[k].kind == V_QTY && params[k].q.known) {
      ozni_sema_written_time(s, file, call, act, heated, out, params[k].q.v);
      if (uncovered) {
        ozni_sema_evaporation(s, file, call, act, heated, heat_argument(s, afile, pnodes, params, np), params[k].q.v);
        uncovered = false;
      }
    }
  }
  if (heated != nullptr && out != nullptr && field_on(s, afile, anode, OZNI_F_action_waits)) {
    uint32_t k = 0;
    while (k < np && !((dur >> k & 1) != 0 && set[k] && !qfailed[k] && params[k].kind == V_QTY && params[k].q.known)) {
      k++;
    }
    ozni_sema_wait(s, file, call, heated, out, k < np, k < np ? params[k].q.v : (ozni_ival){0});
  }
  if (heated != nullptr && out != nullptr) {
    out = ozni_sema_join_inputs(s, out, joined_from, afile, anode, params, pnames, pnodes, np, file, call);
  }
  return out;
}

static bool held_before(ozni_index hk, const value *params, const ozni_table *const *litems, uint32_t np,
                        ozni_index *prev) {
  bool found = false;
  for (uint32_t k = 0; hk != 0 && !found && k < np; k++) {
    uint32_t n = litems[k] != nullptr ? ozni_table_count(litems[k]) : params[k].kind == V_FOOD ? 1 : 0;
    for (uint32_t i = 0; !found && i < n; i++) {
      const value *item = litems[k] != nullptr ? ozni_table_get(litems[k], i) : &params[k];
      if (item->kind == V_FOOD && item->f->held_kind == hk && item->f->held_seq != 0) {
        *prev = item->f->held_irn;
        found = true;
      }
    }
  }
  return found;
}

static void note_unstated(sema *s, ozni_index file, const ozni_node *call, const ozni_node *act, ozni_index afile,
                          ozni_index anode, const value *params, const ozni_index *pnames, uint32_t np, uint32_t dur,
                          until_note *note) {
  note->time_unstated = time_unstated(s, afile, anode, params, pnames, np, dur, note);
  if (note->pending) {
    ((ozni_est_request *)ozni_table_at(s->asks.est_requests, note->request - 1))->unstated = note->time_unstated;
  } else if (note->time_unstated && s->eval.quiet == 0) {
    unstated_time held = {file, call, act->text, s->eval.trail};
    if (s->asks.unstated_times == nullptr) {
      s->asks.unstated_times = ozni_table_new(s->c->arena, sizeof(unstated_time));
    }
    if (s->asks.unstated_times == nullptr || !ozni_table_push(s->asks.unstated_times, &held, nullptr)) {
      s->c->oom = true;
    }
  }
}

static void mark_held(sema *s, food *out, ozni_index irn, ozni_index prev, ozni_index hk, bool fresh) {
  if (irn != 0 && hk != 0) {
    if (s->irb.cont_marks == nullptr) {
      s->irb.cont_marks = ozni_table_new(s->c->arena, sizeof(cont_mark));
    }
    cont_mark cm = {irn, prev, hk, fresh};
    if (s->irb.cont_marks == nullptr || !ozni_table_push(s->irb.cont_marks, &cm, nullptr)) {
      s->c->oom = true;
    }
  }
  if (out != nullptr && hk != 0) {
    out->held_kind = hk;
    out->held_irn = irn;
    out->held_seq = ++s->eval.hold_seq;
  }
  if (out != nullptr) {
    out->irn = irn;
  }
}

value ozni_sema_call_action(sema *s, ozni_index file, ozni_index callnode, ozni_index afile, ozni_index anode,
                            vessel_hint *vh, need_note *needs) {
  const ozni_node *call = nd(s, file, callnode);
  const ozni_node *act = nd(s, afile, anode);
  value params[OZNI_LV_actionParams];
  ozni_index pnames[OZNI_LV_actionParams], pnodes[OZNI_LV_actionParams], argnodes[OZNI_LV_actionParams];
  bool set[OZNI_LV_actionParams];
  uint32_t np = collect_params(s, afile, act, params, pnames, pnodes, argnodes, set);
  uint32_t dur = ozni_sema_duration_params(s, afile, anode, pnames, np);
  value shown[OZNI_LV_actionParams];
  ozni_index shown_names[OZNI_LV_actionParams];
  uint32_t shown_of[OZNI_LV_actionParams];
  const ozni_node *until;
  uint32_t nshown = bind_args(s, file, call, afile, anode, act, params, pnames, argnodes, set, np, shown, shown_names,
                              shown_of, &until, vh, needs);
  fill_defaults(s, file, call, afile, act, params, pnames, pnodes, set, np, dur, until, vh, needs);
  value refused[OZNI_LV_actionParams];
  bool bad = refuse_unfit(s, file, afile, params, pnodes, argnodes, np, refused);
  if (s->eval.dry != 0) {
    check_dry_dims(s, file, afile, params, pnodes, argnodes, np);
    return unknown();
  }
  const ozni_table *litems[OZNI_LV_actionParams];
  combine_lists(s, file, call, afile, anode, params, pnodes, argnodes, np, litems, shown, shown_of, nshown);
  ozni_sema_note_requirements(s, file, call, afile, anode, params, pnames, np);
  bool unfit[OZNI_LV_actionParams] = {false};
  check_food_args(s, file, afile, anode, params, pnames, pnodes, argnodes, np, litems, unfit);
  ozni_index qfiles[OZNI_LV_actionParams], qnodes[OZNI_LV_actionParams], qtrails[OZNI_LV_actionParams];
  bool qfailed[OZNI_LV_actionParams];
  check_quantities(s, file, afile, params, pnames, pnodes, argnodes, np, qfiles, qnodes, qtrails, qfailed);
  until_note note = {0};
  value steps;
  if (call_steps(s, file, callnode, call, act, afile, anode, params, pnames, pnodes, set, np, dur, until, qfiles,
                 qnodes, qtrails, qfailed, refused, vh, needs, &note, &steps)) {
    return bad ? unknown() : steps;
  }
  consume_inputs(s, file, params, argnodes, litems, refused, np);
  food *out = nullptr;
  bool no_value = false, lost = false;
  const food *heated = nullptr;
  uint32_t joined_from = 0;
  ozni_index output = output_type(s, afile, act);
  if (field_on(s, afile, anode, OZNI_F_action_combine)) {
    for (uint32_t k = 0; k < np; k++) {
      if (params[k].kind == V_FOOD) {
        return bad ? unknown() : params[k];
      }
    }
  }
  if (output != 0 && nd(s, afile, output)->kind == OZNI_N_TupleType) {
    value parts = ozni_sema_butcher(s, act, afile, anode, output, params, pnames, pnodes, np, shown, nshown,
                                    shown_names, file, call);
    return bad ? unknown() : parts;
  }
  if (output != 0 && nd(s, afile, output)->kind == OZNI_N_TypeRef) {
    out = typed_output(s, file, call, act, afile, anode, output, params, pnames, pnodes, argnodes, set, np, unfit,
                       &no_value, &lost, &heated, &joined_from);
    bad = bad || lost;
  }
  if (until != nullptr && !lost) {
    apply_until_arg(s, file, call, until, act, afile, anode, params, pnodes, set, np, dur, heated, out, &note);
  }
  out = apply_written_times(s, file, call, act, afile, anode, params, pnames, pnodes, set, qfailed, np, dur, heated,
                            out, joined_from);
  ozni_index hk = holding_kind(s, afile, anode);
  ozni_index prev = 0;
  bool found = held_before(hk, params, litems, np, &prev);
  bool noted = vh->node == callnode && vh->file == file;
  bool fresh = noted && vh->note == 2;
  if (noted && found && vh->note == 1) {
    vh->ok = true;
  }
  s->irb.ir_call_file = file;
  s->irb.ir_call_node = callnode;
  note_unstated(s, file, call, act, afile, anode, params, pnames, np, dur, &note);
  ozni_index irn = ozni_sema_ir_record_call(s, act, afile, anode, params, pnames, np, out, nullptr, 0, &note);
  if (note.request != 0) {
    ((ozni_est_request *)ozni_table_at(s->asks.est_requests, note.request - 1))->irn = irn;
  }
  ozni_sema_rslot_call(
      s, file, act, afile, params, pnames, pnodes, set, np, dur, until, irn, false,
      irn != 0 && ((const ozni_ir_node *)ozni_table_get(s->irb.graph.nodes, irn - 1))->kind == OZNI_IR_CHOOSE, &note);
  mark_held(s, out, irn, prev, hk, fresh);
  value result = out != nullptr ? (value){.kind = V_FOOD, .f = out}
               : no_value || output != 0 ? unknown() : (value){.kind = V_NONE};
  result.ref = ozni_sema_record_step(s, act->text, shown, nshown, shown_names, out, nullptr, 0);
  return bad ? unknown() : result;
}
