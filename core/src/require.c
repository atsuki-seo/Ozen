/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include "keys.h"
#include "sema_int.h"

value ozni_sema_eval_in(sema *s, ozni_index file, ozni_index node, const value *params, const ozni_index *pnames,
                        uint32_t np, need_note *needs) {
  ozni_index saved_file = s->eval.file, saved_mod = s->eval.mod;
  ozni_table *saved_scope = s->eval.scope;
  s->eval.scope = ozni_table_new(s->c->arena, sizeof(binding));
  if (s->eval.scope == nullptr) {
    s->c->oom = true;
    s->eval.scope = saved_scope;
    return unknown();
  }
  for (uint32_t k = 0; k < np; k++) {
    binding b = {pnames[k], params[k]};
    if (!ozni_table_push(s->eval.scope, &b, nullptr)) {
      s->c->oom = true;
    }
  }
  bool saved_decl = s->eval.in_decl;
  s->eval.file = file;
  s->eval.mod = ozni_sema_mod_at_node(s, file, node);
  s->eval.in_decl = true;
  value v = ozni_sema_eval(s, node, &(vessel_hint){0}, needs);
  s->eval.in_decl = saved_decl;
  s->eval.file = saved_file;
  s->eval.mod = saved_mod;
  s->eval.scope = saved_scope;
  return v;
}

bool ozni_sema_req_met(sema *s, ozni_index rfile, ozni_index rnode, const value *params, const ozni_index *pnames,
                       uint32_t np, need_note *needs) {
  const ozni_node *req = nd(s, rfile, rnode);
  bool unsure = false;
  needs->req_missing = nullptr;
  if (str_is(S(s, req->text), LANG(hands)) ||
      !ozni_uses_sound(s->pr, ozni_sema_mod_at_node(s, rfile, rnode), rfile, rnode)) {
    return true;
  }
  for (ozni_index k = 0; k < ozni_table_count(s->config.kentries); k++) {
    const kentry *e = ozni_table_get(s->config.kentries, k);
    if (ozni_sema_entry_units(s, e) == 0 || !ozni_sema_kind_has(s, e->kfile, e->knode, rfile, req, 0)) {
      continue;
    }
    bool ok = true, sure = true;
    for (ozni_index ta = req->first; ta != 0; ta = nd(s, rfile, ta)->next) {
      ozni_index alt = nd(s, rfile, ta)->kind == OZNI_N_TypeArgs ? nd(s, rfile, ta)->first : 0;
      for (ozni_index a = alt != 0 ? nd(s, rfile, alt)->first : 0; a != 0; a = nd(s, rfile, a)->next) {
        const ozni_node *an = nd(s, rfile, a);
        if (an->kind != OZNI_N_StateArg || an->first == 0) {
          continue;
        }
        bool heated = str_is(S(s, an->text), "heated");
        ozni_index field = heated ? named(s, "maxTemp") : an->text;
        ozni_qty have;
        bool bound = needs->volume_bound;
        const food *before = needs->volume_missing;
        needs->volume_bound = true;
        needs->volume_missing = nullptr;
        value need = ozni_sema_eval_in(s, rfile, an->first, params, pnames, np, needs);
        const food *missing = needs->volume_missing;
        needs->volume_bound = bound;
        needs->volume_missing = before;
        if (!ozni_sema_entry_field_named(s, e, field, &have) || need.kind != V_QTY || !need.q.known ||
            !dims_equal(have.d, need.q.d)) {
          continue;
        }
        if (heated) {
          ok = ok && ozni_rat_cmp(have.v.hi, need.q.v.lo) >= 0;
          continue;
        }
        ozni_str op = S(s, an->text2);
        bool fails = (str_is(op, ">=") && ozni_rat_cmp(have.v.lo, need.q.v.hi) < 0) ||
                     (str_is(op, "<=") && ozni_rat_cmp(have.v.hi, need.q.v.lo) > 0);
        if (missing != nullptr && (str_is(op, ">=") ? !fails : fails)) {
          sure = false;
          needs->req_missing = needs->req_missing != nullptr ? needs->req_missing : missing;
        } else if (fails) {
          ok = false;
        }
      }
    }
    if (ok && sure) {
      needs->req_missing = nullptr;
      return true;
    }
    unsure = unsure || ok;
  }
  return unsure;
}

static bool variant_met(sema *s, ozni_index vfile, ozni_index vnode, const value *params, const ozni_index *pnames,
                        uint32_t np, need_note *needs) {
  for (ozni_index u = nd(s, vfile, vnode)->first; u != 0; u = nd(s, vfile, u)->next) {
    if (nd(s, vfile, u)->kind != OZNI_N_Uses || !ozni_key_first(s->pr, vfile, nd(s, vfile, vnode)->first, u)) {
      continue;
    }
    for (ozni_index r = nd(s, vfile, u)->first; r != 0; r = nd(s, vfile, r)->next) {
      if (nd(s, vfile, r)->kind == OZNI_N_TypeRef && !ozni_sema_req_met(s, vfile, r, params, pnames, np, needs)) {
        return false;
      }
    }
  }
  return true;
}

static bool extends_action(sema *s, const ozni_module *m, ozni_index c, ozni_index afile, ozni_index anode) {
  ozni_index tf, tn;
  return nd(s, m->file, c)->kind == OZNI_N_Extend &&
         ozni_sema_find_from(s, m->file, nd(s, m->file, c)->text, &tf, &tn) && tf == afile && tn == anode;
}

static uint32_t action_extends(sema *s, ozni_index afile, ozni_index anode, act_ref **out) {
  uint32_t n = 0, total = 0;
  for (ozni_index mi = 0; mi < ozni_table_count(s->pr->modules); mi++) {
    const ozni_module *m = mod_at(s, mi);
    for (ozni_index c = nd(s, m->file, m->root)->first; c != 0; c = nd(s, m->file, c)->next) {
      total += extends_action(s, m, c, afile, anode) ? 1 : 0;
    }
  }
  *out = ozni_arena_alloc(s->c->arena, (total + 1) * sizeof **out);
  ozni_str *pkgs = ozni_arena_alloc(s->c->arena, (total + 1) * sizeof *pkgs);
  if (*out == nullptr || pkgs == nullptr) {
    s->c->oom = true;
    return 0;
  }
  for (ozni_index mi = 0; mi < ozni_table_count(s->pr->modules); mi++) {
    const ozni_module *m = mod_at(s, mi);
    const ozni_package *pkg = m->pkg != NONE ? ozni_table_get(s->pr->packages, m->pkg) : nullptr;
    ozni_str pname = pkg != nullptr ? S(s, pkg->name) : (ozni_str){"", 0};
    for (ozni_index c = nd(s, m->file, m->root)->first; c != 0 && n < total; c = nd(s, m->file, c)->next) {
      if (!extends_action(s, m, c, afile, anode)) {
        continue;
      }
      uint32_t j = n++;
      while (j > 0 && str_order(pkgs[j - 1], pname) > 0) {
        (*out)[j] = (*out)[j - 1];
        pkgs[j] = pkgs[j - 1];
        j--;
      }
      (*out)[j] = (act_ref){m->file, c, 0};
      pkgs[j] = pname;
    }
  }
  return n;
}

static void push_req(sema *s, ozni_index text) {
  for (ozni_index k = 0; k < ozni_table_count(s->eval.reqs); k++) {
    if (*(const ozni_index *)ozni_table_get(s->eval.reqs, k) == text) {
      return;
    }
  }
  if (!ozni_table_push(s->eval.reqs, &text, nullptr)) {
    s->c->oom = true;
  }
}

static void push_uses(sema *s, ozni_index file, ozni_index uses) {
  for (ozni_index c = nd(s, file, uses)->first; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *cn = nd(s, file, c);
    if (cn->kind != OZNI_N_TypeRef || str_is(S(s, cn->text), LANG(hands))) {
      continue;
    }
    ozni_str text = src_text(s, file, cn);
    push_req(s, ozni_sema_intern(s, text.p, text.len));
  }
}

uint32_t ozni_sema_variant_list(sema *s, ozni_index afile, ozni_index anode, act_ref *out, uint32_t cap) {
  act_ref *ext;
  uint32_t n = 0, next = action_extends(s, afile, anode, &ext);
  for (uint32_t e = 0; e <= next; e++) {
    ozni_index f = e == 0 ? afile : ext[e - 1].file, d = e == 0 ? anode : ext[e - 1].node;
    for (ozni_index c = nd(s, f, d)->first; c != 0; c = nd(s, f, c)->next) {
      if (nd(s, f, c)->kind == OZNI_N_Variant && n >= cap) {
        ozni_limit_hit(s->c, OZNI_LI_actionVariants);
      } else if (nd(s, f, c)->kind == OZNI_N_Variant) {
        out[n++] = (act_ref){f, c, 0};
      }
    }
  }
  return n;
}

uint32_t ozni_sema_duration_params(sema *s, ozni_index afile, ozni_index anode, const ozni_index *pnames, uint32_t np) {
  static_assert(OZNI_LV_actionParams <= 32);
  act_ref holders[OZNI_LV_actionVariants + 1] = {{afile, anode, 0}};
  uint32_t mask = 0, nh = 1 + ozni_sema_variant_list(s, afile, anode, holders + 1, OZNI_LV_actionVariants);
  for (uint32_t h = 0; h < nh; h++) {
    ozni_index t = ozni_sema_takes_in(s, holders[h].file, holders[h].node);
    ozni_index expr = t != 0 ? nd(s, holders[h].file, t)->first : 0;
    const ozni_node *e = expr != 0 ? nd(s, holders[h].file, expr) : nullptr;
    for (uint32_t k = 0; e != nullptr && e->kind == OZNI_N_Name && k < np; k++) {
      mask |= pnames[k] == e->text ? UINT32_C(1) << k : 0;
    }
  }
  return mask;
}

static bool food_raw(sema *s, const food *f) {
  ozni_index doneness = named(s, LANG(doneness));
  for (uint32_t k = 0; k < f->naxes; k++) {
    if (f->axes[k].axis == doneness) {
      return f->axes[k].value == 0 || f->axes[k].value == ozni_sema_initial_value(s, &f->axes[k]);
    }
  }
  return true;
}

static ozni_index lowest_leaf_doneness(sema *s, const food *f) {
  ozni_index doneness = named(s, LANG(doneness)), low = 0;
  int at = 0;
  for (uint32_t i = 0; i < leaves(f); i++) {
    const food *c = leaf(f, i);
    for (uint32_t k = 0; k < c->naxes; k++) {
      int idx = c->axes[k].axis == doneness ? ozni_sema_axis_value_index(s, &c->axes[k], c->axes[k].value) : -1;
      if (c->axes[k].axis == doneness && c->axes[k].value != 0 && (low == 0 || idx < at)) {
        low = c->axes[k].value;
        at = idx;
      }
    }
  }
  return low;
}

static wash_food wash_food_of(sema *s, const food *f) {
  return f != nullptr ? (wash_food){f->type, lowest_leaf_doneness(s, f)} : (wash_food){0};
}

static void push_mark(sema *s, wmark m) {
  if (!ozni_table_push(s->washing.wmarks, &m, nullptr)) {
    s->c->oom = true;
  }
}

static bool std_allergen_dirt(sema *s, ozni_index df, ozni_index dn) {
  return ozni_sema_std_decl(s, df, dn, OZNI_N_Dirt, LANG(allergen));
}

static void dirt_marks(sema *s, wmark base, ozni_index df, ozni_index dn, ozni_index name, const food *f) {
  if (f != nullptr && !food_raw(s, f) && ozni_sema_decl_has_trait(s, df, dn, named(s, LANG(Hazard)), 0)) {
    return;
  }
  if (f != nullptr && str_is(S(s, name), LANG_OF(surface, soil)) && !ozni_sema_soiled(s, f)) {
    return;
  }
  base.dfile = df;
  base.dnode = dn;
  base.dirt = name;
  if (f == nullptr || !ozni_sema_decl_has_trait(s, df, dn, named(s, LANG(Allergen)), 0)) {
    push_mark(s, base);
    return;
  }
  ozni_index kinds[OZNI_LV_allergens];
  uint32_t n = ozni_sema_food_allergens(s, f, kinds, OZNI_LV_allergens);
  for (uint32_t k = 0; k < n; k++) {
    base.allergy = kinds[k];
    push_mark(s, base);
  }
}

static bool dirt_found(sema *s, ozni_index from_file, ozni_index name, ozni_index *df, ozni_index *dn) {
  return ozni_sema_find_from(s, from_file, name, df, dn) && nd(s, *df, *dn)->kind == OZNI_N_Dirt;
}

static void leaves_marks(sema *s, ozni_index irn, uint32_t variant, ozni_index file, ozni_index holder,
                         const value *params, const ozni_index *pnames, uint32_t np) {
  ozni_index field = field_first(s, file, holder, variant == UINT32_MAX ? OZNI_F_action_leaves : OZNI_F_variant_leaves);
  for (ozni_index item = field != 0 ? nd(s, file, field)->first : 0; item != 0; item = nd(s, file, item)->next) {
    const ozni_node *on = nd(s, file, item);
    if (on->kind != OZNI_N_On || on->first == 0 || nd(s, file, on->first)->next == 0) {
      continue;
    }
    ozni_index what = nd(s, file, on->first)->text;
    wmark base = {.irn = irn, .variant = variant, .cfile = file, .cnode = nd(s, file, on->first)->next};
    const food *f = nullptr;
    for (uint32_t k = 0; k < np; k++) {
      if (pnames[k] == what && params[k].kind == V_FOOD) {
        f = params[k].f;
      }
    }
    if (f == nullptr) {
      base.food = (wash_food){0};
      for (uint32_t k = 0; k < np && base.food.type == 0; k++) {
        base.food = params[k].kind == V_FOOD ? wash_food_of(s, params[k].f) : (wash_food){0};
      }
      ozni_index df, dn;
      if (dirt_found(s, file, what, &df, &dn)) {
        dirt_marks(s, base, df, dn, what, nullptr);
      }
      continue;
    }
    base.food = wash_food_of(s, f);
    ozni_index own = f->file != NONE ? field_first(s, f->file, f->node, OZNI_F_ingredient_leaves) : 0, df, dn;
    bool wrote = false;
    for (ozni_index d = own != 0 ? nd(s, f->file, own)->first : 0; d != 0; d = nd(s, f->file, d)->next) {
      ozni_index name = nd(s, f->file, d)->text;
      if (nd(s, f->file, d)->kind == OZNI_N_Name && dirt_found(s, f->file, name, &df, &dn)) {
        dirt_marks(s, base, df, dn, name, f);
        wrote = wrote || std_allergen_dirt(s, df, dn);
      }
    }
    ozni_index allergen = named(s, LANG(allergen));
    if (!wrote && dirt_found(s, file, allergen, &df, &dn) && std_allergen_dirt(s, df, dn)) {
      dirt_marks(s, base, df, dn, allergen, f);
    }
  }
}

void ozni_sema_wash_record(sema *s, ozni_index irn, ozni_index afile, ozni_index anode, const act_ref *vars,
                           uint32_t nv, const value *params, const ozni_index *pnames, uint32_t np) {
  if (s->washing.wmarks == nullptr || s->washing.wnodes == nullptr || irn == 0) {
    return;
  }
  const food *in = nullptr;
  for (uint32_t k = 0; k < np && in == nullptr; k++) {
    in = params[k].kind == V_FOOD ? params[k].f : nullptr;
  }
  wnode w = {irn, wash_food_of(s, in), in != nullptr ? in->file : NONE, in != nullptr ? in->node : 0,
             in != nullptr ? in->derived : nullptr, in != nullptr && ozni_sema_food_has(s, in, named(s, LANG(RawEdible)))};
  if (!ozni_table_push(s->washing.wnodes, &w, nullptr)) {
    s->c->oom = true;
  }
  if (nv == 0) {
    leaves_marks(s, irn, UINT32_MAX, afile, anode, params, pnames, np);
  }
  for (uint32_t k = 0; k < nv; k++) {
    leaves_marks(s, irn, k, vars[k].file, vars[k].node, params, pnames, np);
  }
}

void ozni_sema_note_requirements(sema *s, ozni_index file, const ozni_node *call, ozni_index afile, ozni_index anode,
                                 const value *params, const ozni_index *pnames, uint32_t np) {
  act_ref vars[OZNI_LV_actionVariants];
  uint32_t nv = ozni_sema_variant_list(s, afile, anode, vars, OZNI_LV_actionVariants);
  need_note needs = {0};
  if (nv == 0) {
    for (ozni_index c = nd(s, afile, anode)->first; c != 0; c = nd(s, afile, c)->next) {
      if (nd(s, afile, c)->kind != OZNI_N_Uses || !ozni_key_first(s->pr, afile, nd(s, afile, anode)->first, c)) {
        continue;
      }
      push_uses(s, afile, c);
      for (ozni_index r = nd(s, afile, c)->first; s->config.knode != 0 && r != 0; r = nd(s, afile, r)->next) {
        if (nd(s, afile, r)->kind != OZNI_N_TypeRef) {
          continue;
        }
        bool met = ozni_sema_req_met(s, afile, r, params, pnames, np, &needs);
        const food *missing = needs.req_missing;
        needs.req_missing = nullptr;
        ozni_str arg = src_text(s, afile, nd(s, afile, r));
        if (met && missing != nullptr) {
          ozni_sema_volume_unknown(s, call, missing, nd(s, afile, r)->text);
          ozni_index from = ozni_table_count(s->c->diags);
          diag_node(s, OZNI_D_KIT_requiresUnmet, file, call, &arg, 1);
          ozni_sema_possible_since(s, from);
        } else if (!met && ozni_sema_small_tool(s, nd(s, afile, r)->text)) {
          ozni_sema_assume_small(s, nd(s, afile, r)->text);
        } else if (!met) {
          diag_node(s, OZNI_D_KIT_requiresUnmet, file, call, &arg, 1);
        }
      }
    }
    return;
  }
  uint32_t usable = 0;
  for (uint32_t k = 0; k < nv; k++) {
    if (s->config.knode == 0 || variant_met(s, vars[k].file, vars[k].node, params, pnames, np, &needs)) {
      usable |= 1u << k;
    }
  }
  if (s->config.knode == 0 && s->eval.is_entry && nv > 1) {
    ozni_buf b = {.a = s->c->allocator};
    for (uint32_t k = 1; k < nv; k++) {
      ozni_buf_puts(&b, k == 1 ? "" : ", ");
      ozni_str v = S(s, nd(s, vars[k].file, vars[k].node)->text);
      ozni_buf_put(&b, v.p, v.len);
    }
    if (b.failed) {
      s->c->oom = true;
    } else {
      ozni_str args[3] = {S(s, nd(s, afile, anode)->text), S(s, nd(s, vars[0].file, vars[0].node)->text),
                          {b.p, (uint32_t)b.len}};
      diag_node(s, OZNI_D_ASM_firstVariant, file, call, args, 3);
    }
    ozni_buf_discard(&b);
  }
  if (usable == 0) {
    ozni_buf b = {.a = s->c->allocator};
    for (uint32_t k = 0; k < nv; k++) {
      ozni_buf_puts(&b, k == 0 ? "" : ", ");
      ozni_str v = S(s, nd(s, vars[k].file, vars[k].node)->text);
      ozni_buf_put(&b, v.p, v.len);
    }
    if (b.failed) {
      s->c->oom = true;
    } else {
      ozni_str args[2] = {S(s, nd(s, afile, anode)->text), {b.p, (uint32_t)b.len}};
      diag_node(s, OZNI_D_KIT_noVariant, file, call, args, 2);
    }
    ozni_buf_discard(&b);
  }
  for (ozni_index k = 0; k < ozni_table_count(s->eval.variant_acts); k++) {
    const act_ref *r = ozni_table_get(s->eval.variant_acts, k);
    if (r->file == afile && r->node == anode) {
      return;
    }
  }
  act_ref r = {afile, anode, usable};
  if (!ozni_table_push(s->eval.variant_acts, &r, nullptr)) {
    s->c->oom = true;
  }
}

static ozni_index output_part(const sema *s, ozni_index afile, ozni_index item) {
  ozni_index part = 0;
  for (ozni_index ta = nd(s, afile, item)->first; ta != 0; ta = nd(s, afile, ta)->next) {
    ozni_index alt = nd(s, afile, ta)->kind == OZNI_N_TypeArgs ? nd(s, afile, ta)->first : 0;
    for (ozni_index a = alt != 0 ? nd(s, afile, alt)->first : 0; a != 0; a = nd(s, afile, a)->next) {
      if (nd(s, afile, a)->kind == OZNI_N_BareArg) {
        part = nd(s, afile, a)->text;
      }
    }
  }
  return part;
}

value ozni_sema_butcher(sema *s, const ozni_node *act, ozni_index afile, ozni_index anode, ozni_index output,
                        const value *params, const ozni_index *pnames, const ozni_index *pnodes, uint32_t np,
                        const value *shown, uint32_t nshown, const ozni_index *shown_names, ozni_index file,
                        const ozni_node *call) {
  const food *in = nullptr;
  for (ozni_index item = nd(s, afile, output)->first; item != 0 && in == nullptr; item = nd(s, afile, item)->next) {
    ozni_index param = ozni_sema_output_param(s, afile, anode, item);
    for (uint32_t k = 0; param != 0 && k < np && in == nullptr; k++) {
      if (pnodes[k] == param && params[k].kind == V_FOOD) {
        in = params[k].f;
      }
    }
  }
  bool partless = false;
  for (ozni_index item = nd(s, afile, output)->first; item != 0 && in != nullptr && in->file != NONE;
       item = nd(s, afile, item)->next) {
    ozni_index part = output_part(s, afile, item), pf, pn;
    if (part != 0 && !ozni_sema_part_lookup(s, in->file, in->node, part, &pf, &pn, 0) &&
        !(ozni_sema_find_from(s, afile, part, &pf, &pn) && nd(s, pf, pn)->kind == OZNI_N_Trait)) {
      ozni_str args[2] = {S(s, in->type), S(s, part)};
      diag_node(s, OZNI_D_TYP_partless, file, call, args, 2);
      partless = true;
    }
  }
  if (partless) {
    return unknown();
  }
  uint32_t n = 0, open = 0, items = 0;
  for (ozni_index item = nd(s, afile, output)->first; item != 0; item = nd(s, afile, item)->next) {
    items++;
  }
  food **outs = ozni_arena_alloc(s->c->arena, (items + 1) * sizeof *outs);
  if (outs == nullptr) {
    s->c->oom = true;
    return unknown();
  }
  ozni_ival used = {ozni_rat_int(0), ozni_rat_int(0)};
  bool amounts = in != nullptr && in->amount.known;
  for (ozni_index item = nd(s, afile, output)->first; item != 0; item = nd(s, afile, item)->next) {
    food *o = in != nullptr ? ozni_sema_food_copy(s, in) : nullptr;
    if (o == nullptr) {
      return unknown();
    }
    o->portion = true;
    ozni_index part = output_part(s, afile, item);
    ozni_index pf, pn;
    ozni_qty y;
    o->part = part;
    o->pfile = o->pnode = 0;
    o->ncands = 0;
    o->cands = nullptr;
    if (part != 0 && in->file != NONE && ozni_sema_part_lookup(s, in->file, in->node, part, &pf, &pn, 0)) {
      o->pfile = pf;
      o->pnode = pn;
      o->discard = field_on(s, pf, pn, OZNI_F_part_discard);
    }
    cand c = self_cand(o);
    if (amounts && o->pnode != 0 && ozni_sema_part_prop(s, &c, o->pfile, o->pnode, OZNI_F_part_props_yield, &y, 0) &&
        ozni_sema_dimensionless(y.d)) {
      ozni_ival v;
      if (!ozni_sema_ival_mul(in->amount.v, y.v, &v) || ozni_ival_add(used, v, &used) != OZNI_OK) {
        amounts = false;
      }
      o->amount.v = v;
    } else {
      o->amount.known = false;
      open++;
    }
    outs[n++] = o;
  }
  ozni_ival rest;
  if (amounts && ozni_ival_sub(in->amount.v, used, &rest) == OZNI_OK) {
    if (ozni_rat_cmp(rest.lo, ozni_rat_int(0)) < 0) {
      rest.lo = ozni_rat_int(0);
    }
    for (uint32_t k = 0; k < n; k++) {
      if (!outs[k]->amount.known) {
        outs[k]->amount = in->amount;
        outs[k]->amount.v = rest;
        if (open > 1) {
          outs[k]->amount.v.lo = ozni_rat_int(0);
        }
      }
    }
  } else {
    for (uint32_t k = 0; k < n; k++) {
      outs[k]->amount.known = false;
    }
  }
  for (uint32_t k = 0; k < n; k++) {
    if (!ozni_table_push(s->eval.portions, &outs[k], nullptr)) {
      s->c->oom = true;
    }
  }
  ozni_index irn =
      ozni_sema_ir_record_call(s, act, afile, anode, params, pnames, np, nullptr, outs, n, &(until_note){0});
  for (uint32_t k = 0; k < n; k++) {
    outs[k]->irn = irn;
    outs[k]->irpart = k + 1;
  }
  ozni_index ref = ozni_sema_record_step(s, act->text, shown, nshown, shown_names, nullptr, outs, n);
  return ozni_sema_make_tuple(s, ref, outs, n);
}
