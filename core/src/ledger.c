/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include "defcheck.h"
#include "keys.h"
#include "lang.h"
#include "limit.h"
#include "resolve.h"
#include "sema.h"
#include "sema_int.h"
#include "text.h"

bool ozni_sema_to_mass(sema *s, const food *f, ozni_qty *out) {
  int mass = dim_named(s, LANG(Mass)), volume = dim_named(s, LANG(Volume)), count = dim_named(s, LANG(Count));
  if (!f->amount.known || mass < 0) {
    return false;
  }
  ozni_dimvec want = {{0}};
  want.e[mass] = 1;
  if (dims_equal(f->amount.d, want)) {
    *out = f->amount;
    return true;
  }
  ozni_field_id key = OZNI_F_COUNT;
  if (volume >= 0 && f->amount.d.e[volume] == 1) {
    key = OZNI_F_ingredient_props_density;
  } else if (count >= 0 && f->amount.d.e[count] == 1) {
    key = OZNI_F_ingredient_props_unitWeight;
  }
  ozni_qty k;
  if (key == OZNI_F_COUNT || !ozni_sema_food_prop(s, f, key, &k)) {
    return false;
  }
  ozni_dimvec d = dims_combine(f->amount.d, k.d, 1);
  if (!dims_equal(d, want)) {
    return false;
  }
  ozni_ival v;
  if (!ozni_sema_ival_mul(f->amount.v, k.v, &v)) {
    return false;
  }
  *out = (ozni_qty){v, want, true};
  return true;
}

bool ozni_sema_to_volume(sema *s, const food *f, ozni_qty *out, const food **missing) {
  int volume = dim_named(s, LANG(Volume));
  ozni_dimvec want = {{0}};
  if (volume >= 0) {
    want.e[volume] = 1;
  }
  *out = (ozni_qty){{ozni_rat_int(0), ozni_rat_int(0)}, want, volume >= 0};
  if (volume < 0) {
    return false;
  }
  if (f->absorbed) {
    ozni_ival ratio;
    bool same = f->amount.known && ozni_rat_cmp(f->amount.v.lo, f->sum_amount.v.lo) == 0 &&
                ozni_rat_cmp(f->amount.v.hi, f->sum_amount.v.hi) == 0;
    if (!f->sum_volume.known || !f->amount.known || !dims_equal(f->amount.d, f->sum_amount.d) ||
        (!same && (!ival_divide(f->amount.v, f->sum_amount.v, &ratio) ||
                   !ozni_sema_ival_mul(f->sum_volume.v, ratio, &out->v)))) {
      if (missing != nullptr && *missing == nullptr) {
        *missing = f;
      }
      return false;
    }
    out->v = same ? f->sum_volume.v : out->v;
    return true;
  }
  if (composite(f)) {
    bool whole = true, weighed = true;
    ozni_qty mass = {{ozni_rat_int(0), ozni_rat_int(0)}, {{0}}, true};
    for (uint32_t k = 0; k < leaves(f); k++) {
      ozni_qty part, m;
      bool known = ozni_sema_to_volume(s, leaf(f, k), &part, missing);
      if (known && ozni_ival_add(out->v, part.v, &out->v) != OZNI_OK) {
        return false;
      }
      whole = whole && known;
      if (weighed && ozni_sema_to_mass(s, leaf(f, k), &m) && ozni_ival_add(mass.v, m.v, &mass.v) == OZNI_OK) {
        mass.d = m.d;
      } else {
        weighed = false;
      }
    }
    ozni_qty total;
    ozni_ival ratio;
    if (weighed && ozni_sema_to_mass(s, f, &total) && dims_equal(total.d, mass.d) &&
        (ozni_rat_cmp(total.v.lo, mass.v.lo) != 0 || ozni_rat_cmp(total.v.hi, mass.v.hi) != 0) &&
        ozni_rat_cmp(mass.v.lo, ozni_rat_int(0)) > 0 && ival_divide(total.v, mass.v, &ratio) &&
        !ozni_sema_ival_mul(out->v, ratio, &out->v)) {
      return false;
    }
    return whole;
  }
  ozni_qty m, density;
  ozni_ival v;
  if (f->amount.known && dims_equal(f->amount.d, want)) {
    *out = f->amount;
    return true;
  }
  if (!ozni_sema_to_mass(s, f, &m) || !ozni_sema_food_prop(s, f, OZNI_F_ingredient_props_density, &density) ||
      !ival_divide(m.v, density.v, &v) || !dims_equal(dims_combine(m.d, density.d, -1), want)) {
    if (missing != nullptr && *missing == nullptr) {
      *missing = f;
    }
    return false;
  }
  *out = (ozni_qty){v, want, true};
  return true;
}

static bool field_names(sema *s, ozni_index afile, ozni_index anode, ozni_field_id field, ozni_index name) {
  ozni_index at = field_first(s, afile, anode, field);
  for (ozni_index v = at != 0 ? nd(s, afile, at)->first : 0; name != 0 && v != 0; v = nd(s, afile, v)->next) {
    if (nd(s, afile, v)->kind == OZNI_N_Name && nd(s, afile, v)->text == name) {
      return true;
    }
  }
  return false;
}

static void rescale_held(food *f) {
  ozni_ival ratio;
  if (ozni_rat_cmp(f->amount.v.lo, f->sum_amount.v.lo) == 0 && ozni_rat_cmp(f->amount.v.hi, f->sum_amount.v.hi) == 0) {
    return;
  }
  if (!f->amount.known || !f->sum_amount.known || !dims_equal(f->amount.d, f->sum_amount.d) ||
      !ival_divide(f->amount.v, f->sum_amount.v, &ratio) || !ozni_sema_ival_mul(f->own_mass.v, ratio, &f->own_mass.v)) {
    f->own_mass.known = false;
    return;
  }
  for (ozni_index i = 0; f->inner != nullptr && i < ozni_table_count(f->inner); i++) {
    food *held = *(food **)ozni_table_at(f->inner, i);
    if (held->adds_mass && held->amount.known && !ozni_sema_ival_mul(held->amount.v, ratio, &held->amount.v)) {
      held->amount.known = false;
    }
  }
}

void ozni_sema_absorb(sema *s, food *out, uint32_t from, ozni_index afile, ozni_index anode, const value *params,
                      const ozni_index *pnames, const ozni_index *argnodes, uint32_t np, ozni_index file,
                      const ozni_node *call) {
  for (uint32_t k = 0; k < np; k++) {
    if (k == from || params[k].kind != V_FOOD || params[k].f == nullptr ||
        !field_names(s, afile, anode, OZNI_F_action_absorbs, pnames[k])) {
      continue;
    }
    value both[2] = {{.kind = V_FOOD, .f = out}, params[k]};
    ozni_qty volume, more, sum = {0};
    bool whole = ozni_sema_to_volume(s, out, &volume, nullptr) &&
                 ozni_sema_to_volume(s, params[k].f, &more, nullptr) && dims_equal(volume.d, more.d) &&
                 ozni_ival_add(volume.v, more.v, &volume.v) == OZNI_OK;
    volume.known = volume.known && whole;
    if (out->absorbed) {
      rescale_held(out);
    } else if (!ozni_sema_to_mass(s, out, &out->own_mass)) {
      out->own_mass.known = false;
    }
    ozni_sema_amount_sum(s, both, 2, file, argnodes[k] != 0 ? nd(s, file, argnodes[k]) : call, &sum);
    out->amount = sum;
    out->absorbed = true;
    out->sum_amount = sum;
    out->sum_volume = volume;
  }
}

static void amount_unknown(sema *s, const ozni_node *item, const food *f, ozni_index holder, bool mass) {
  for (uint32_t k = 0; k < leaves(f); k++) {
    ozni_qty part;
    bool seen = false;
    for (uint32_t j = 0; j < k && !seen; j++) {
      seen = leaf(f, j)->type == leaf(f, k)->type &&
             !(mass ? ozni_sema_to_mass(s, leaf(f, j), &part) : ozni_sema_to_volume(s, leaf(f, j), &part, nullptr));
    }
    if (!seen &&
        !(mass ? ozni_sema_to_mass(s, leaf(f, k), &part) : ozni_sema_to_volume(s, leaf(f, k), &part, nullptr))) {
      ozni_str args[2] = {S(s, leaf(f, k)->type), S(s, holder)};
      diag_node(s, OZNI_D_ASM_volumeUnknown, s->eval.file, item, args, 2);
    }
  }
}

void ozni_sema_volume_unknown(sema *s, const ozni_node *item, const food *f, ozni_index holder) {
  amount_unknown(s, item, f, holder, false);
}

static void step_load(sema *s, const value *params, uint32_t np, bool subject, bool mass, ozni_ir_load *load) {
  bool any = false, whole = true;
  for (uint32_t k = 0; k < np; k++) {
    if (params[k].kind != V_FOOD || params[k].f == nullptr) {
      continue;
    }
    ozni_qty part;
    bool known = mass ? ozni_sema_to_mass(s, params[k].f, &part) : ozni_sema_to_volume(s, params[k].f, &part, nullptr);
    bool counted = known || !mass;
    if (counted && !any) {
      load->q.v = part.v;
      load->q.d = part.d;
      load->q.known = part.known;
      any = true;
    } else if (counted && (!dims_equal(load->q.d, part.d) || ozni_ival_add(load->q.v, part.v, &load->q.v) != OZNI_OK)) {
      known = false;
    }
    whole = whole && known;
    if (subject) {
      break;
    }
  }
  load->whole = whole && any;
}

static bool rice_cooking(sema *s, const kentry *e) {
  return e->snode != 0 && str_is(S(s, nd(s, e->sfile, e->snode)->text), LANG(RiceCookingSpec));
}

static bool mass_capacity(sema *s, ozni_qty cap) {
  int mass = dim_named(s, LANG(Mass));
  ozni_dimvec want = {{0}};
  if (mass >= 0) {
    want.e[mass] = 1;
  }
  return mass >= 0 && dims_equal(cap.d, want);
}

void ozni_sema_step_load(sema *s, const value *params, uint32_t np, ozni_ir_req *req) {
  step_load(s, params, np, false, false, &req->volume);
  step_load(s, params, np, true, false, &req->subject);
  step_load(s, params, np, false, true, &req->mass);
  if (s->config.knode == 0 || s->irb.ir_call_node == 0) {
    return;
  }
  for (ozni_index k = 0; k < ozni_table_count(s->config.kentries); k++) {
    const kentry *e = ozni_table_get(s->config.kentries, k);
    ozni_qty cap;
    if (!ozni_sema_entry_field(s, e, "capacity", &cap)) {
      continue;
    }
    bool by_mass = mass_capacity(s, cap);
    if ((!by_mass && (!req->volume.q.known || !dims_equal(cap.d, req->volume.q.d))) ||
        !ozni_sema_kind_has(s, e->kfile, e->knode, req->file, nd(s, req->file, req->type), 0)) {
      continue;
    }
    bool only = !by_mass && rice_cooking(s, e);
    if (by_mass ? req->mass.whole : only ? req->subject.whole : req->volume.whole) {
      return;
    }
    const ozni_node *at = nd(s, s->irb.ir_call_file, s->irb.ir_call_node);
    for (uint32_t p = 0, seen = 0; p < np && (seen == 0 || !only); p++) {
      if (params[p].kind == V_FOOD && params[p].f != nullptr) {
        ozni_index saved = s->eval.file;
        s->eval.file = s->irb.ir_call_file;
        amount_unknown(s, at, params[p].f, nd(s, e->kfile, e->knode)->text, by_mass);
        s->eval.file = saved;
        seen++;
      }
    }
    return;
  }
}

bool ozni_sema_unit_holds(sema *s, const kentry *e, const ozni_ir_req *req, ozni_qty *load, ozni_qty *cap) {
  if (e == nullptr || !ozni_sema_entry_field(s, e, "capacity", cap)) {
    return true;
  }
  const ozni_ir_load *l = dims_equal(cap->d, req->mass.q.d) && req->mass.q.known ? &req->mass
                          : rice_cooking(s, e)                                    ? &req->subject
                                                                                  : &req->volume;
  if (!l->q.known || !dims_equal(cap->d, l->q.d)) {
    return true;
  }
  *load = l->q;
  return ozni_rat_cmp(l->q.v.hi, cap->v.lo) <= 0;
}

void ozni_sema_check_whole_size(sema *s, const food *f, const axis_state *st, const value_args *args, ozni_index cfile,
                                const ozni_node *call) {
  ozni_qty whole;
  if (args == nullptr || !str_is(S(s, st->axis), LANG(form)) || str_is(S(s, st->value), LANG_OF(form, pieces)) ||
      !ozni_sema_food_prop(s, f, OZNI_F_ingredient_props_size, &whole) || !whole.known) {
    return;
  }
  for (uint32_t k = 0; k < args->n; k++) {
    const value_arg *a = &args->at[k];
    if (!a->given || a->v.kind != V_QTY || !a->v.q.known || !dims_equal(a->v.q.d, whole.d) ||
        ozni_rat_cmp(a->v.q.v.hi, whole.v.hi) <= 0) {
      continue;
    }
    ozni_buf cb = {.a = s->c->allocator}, wb = {.a = s->c->allocator};
    ozni_sema_put_qty_arg(s, &cb, a->v.q);
    ozni_sema_put_qty_arg(s, &wb, whole);
    ozni_index from = ozni_table_count(s->c->diags);
    if (cb.failed || wb.failed) {
      s->c->oom = true;
    } else {
      ozni_str diag_args[3] = {S(s, f->type), {cb.p, (uint32_t)cb.len}, {wb.p, (uint32_t)wb.len}};
      diag_node(s, OZNI_D_TYP_cutLarger, cfile, call, diag_args, 3);
    }
    if (ozni_rat_cmp(a->v.q.v.lo, whole.v.hi) <= 0) {
      ozni_sema_possible_since(s, from);
    }
    ozni_buf_discard(&cb);
    ozni_buf_discard(&wb);
  }
}

static void plate_capacity(sema *s, const ozni_node *item, const food *f, const kentry *e, ozni_qty per) {
  ozni_index vessel = nd(s, e->kfile, e->knode)->text;
  ozni_qty cap;
  if (!ozni_sema_entry_field(s, e, "capacity", &cap)) {
    return;
  }
  ozni_qty need;
  bool whole = ozni_sema_to_volume(s, f, &need, nullptr);
  if (!need.known || !dims_equal(need.d, cap.d) || (per.known && !ival_divide(need.v, per.v, &need.v))) {
    return;
  }
  if (!whole) {
    ozni_sema_volume_unknown(s, item, f, vessel);
  }
  bool over = ozni_rat_cmp(need.v.hi, cap.v.lo) > 0;
  if (over || !whole) {
    ozni_buf pb = {.a = s->c->allocator}, cb = {.a = s->c->allocator};
    ozni_sema_put_qty_arg(s, &pb, need);
    ozni_sema_put_qty_arg(s, &cb, cap);
    ozni_index from = ozni_table_count(s->c->diags);
    if (pb.failed || cb.failed) {
      s->c->oom = true;
    } else {
      ozni_str args[3] = {S(s, vessel), {pb.p, (uint32_t)pb.len}, {cb.p, (uint32_t)cb.len}};
      diag_node(s, OZNI_D_SCH_vesselOverflow, s->eval.file, item, args, 3);
    }
    if (!over) {
      ozni_sema_possible_since(s, from);
    }
    ozni_buf_discard(&pb);
    ozni_buf_discard(&cb);
  }
}

void ozni_sema_plate_capacities(sema *s, const ozni_node *item, const food *f, ozni_index on, const plate_info *info,
                                ozni_qty per) {
  if (s->config.knode == 0) {
    return;
  }
  const kentry **done = ozni_sema_array(s, ozni_table_count(s->config.kentries), sizeof *done);
  uint32_t ndone = 0;
  for (uint32_t u = 0; done != nullptr && u < info->nunits; u++) {
    const plate_unit *pu = ozni_table_get(s->plates.plate_units, info->first_unit + u);
    for (ozni_index k = 0; k < ozni_table_count(s->config.kentries); k++) {
      const kentry *e = ozni_table_get(s->config.kentries, k);
      bool seen = e->name != pu->entry;
      for (uint32_t j = 0; j < ndone && !seen; j++) {
        seen = done[j] == e;
      }
      if (!seen) {
        done[ndone++] = e;
        plate_capacity(s, item, f, e, per);
      }
    }
  }
  if (info->nunits > 0) {
    return;
  }
  for (ozni_index vs = on != 0 ? nd(s, s->eval.file, on)->first : 0; vs != 0; vs = nd(s, s->eval.file, vs)->next) {
    const ozni_node *vn = nd(s, s->eval.file, vs);
    ozni_index df, dn;
    if (vn->kind != OZNI_N_TypeRef || !ozni_sema_find_def(s, vn->text, &df, &dn) ||
        !ozni_ref_allowed(s->pr, s->eval.mod, OZNI_REF_PLATE_ON, vn->text)) {
      continue;
    }
    for (ozni_index k = 0; k < ozni_table_count(s->config.kentries); k++) {
      const kentry *e = ozni_table_get(s->config.kentries, k);
      ozni_qty cap;
      if (nd(s, e->kfile, e->knode)->text == vn->text && ozni_sema_entry_field(s, e, "capacity", &cap)) {
        plate_capacity(s, item, f, e, per);
        return;
      }
    }
    return;
  }
}

static void liquid_diag(sema *s, ozni_diag_id id, const ozni_node *item, ozni_index vessel) {
  if (s->asks.flow_record != 0) {
    ozni_sema_push_record(s, &(ozni_step_record){.kind = OZNI_RECORD_PLACEMENT,
                                                 .file = s->eval.file,
                                                 .at = item,
                                                 .flow = s->asks.flow_record - 1,
                                                 .vessel = vessel});
    return;
  }
  ozni_str args[2] = {src_text(s, s->eval.file, item), S(s, vessel)};
  diag_node(s, id, s->eval.file, item, args, 2);
}

bool ozni_sema_runny(sema *s, const food *f) {
  if (!ozni_sema_food_has(s, f, named(s, LANG(Liquid)))) {
    return false;
  }
  for (uint32_t a = 0; a < f->naxes; a++) {
    const axis_state *st = &f->axes[a];
    if ((str_is(S(s, st->axis), LANG(form)) && str_is(S(s, st->value), LANG_OF(form, foam))) ||
        (st->kind != AX_SET && str_is(S(s, st->value), LANG_OF(temp, frozen)))) {
      return false;
    }
  }
  return true;
}

static uint32_t flow_record(sema *s, const food *f) {
  const food *plated = ozni_sema_food_snapshot(s, f);
  return plated != nullptr ? ozni_sema_push_record(s, &(ozni_step_record){.kind = OZNI_RECORD_FLOW, .plated = plated}) : 0;
}

static void liquid_order(sema *s, const ozni_node *item, ozni_index pf, ozni_index pn, ozni_index name,
                         ozni_index hold, ozni_diag_id id) {
  const ozni_node *body = nd(s, pf, pn)->first != 0 ? nd(s, pf, nd(s, pf, pn)->first) : nullptr;
  if (body == nullptr || body->kind != OZNI_N_Call || body->first == 0 ||
      !str_is(S(s, nd(s, pf, body->first)->text), "vesselOrder")) {
    return;
  }
  for (ozni_index a = nd(s, pf, body->first)->next; a != 0; a = nd(s, pf, a)->next) {
    const ozni_node *an = nd(s, pf, a);
    if (an->kind == OZNI_N_NamedArg && str_is(S(s, an->text), "dryOnly") && an->first != 0 &&
        str_is(S(s, nd(s, pf, an->first)->text), "true")) {
      liquid_diag(s, id, item, name);
      return;
    }
  }
  for (ozni_index a = nd(s, pf, body->first)->next; a != 0; a = nd(s, pf, a)->next) {
    const ozni_node *an = nd(s, pf, a);
    ozni_index vf, vd;
    if ((an->kind == OZNI_N_Name || an->kind == OZNI_N_TypeRef) && ozni_sema_find_from(s, pf, an->text, &vf, &vd) &&
        !ozni_sema_decl_has_trait(s, vf, vd, hold, 0)) {
      liquid_diag(s, id, item, an->text);
    }
  }
}

static bool dish_of(sema *s, const food *f, ozni_index *df, ozni_index *dn) {
  if (f->made_node == 0) {
    return false;
  }
  ozni_index output = 0;
  for (ozni_index c = nd(s, f->made_file, f->made_node)->first; c != 0; c = nd(s, f->made_file, c)->next) {
    output = nd(s, f->made_file, c)->kind == OZNI_N_Output ? nd(s, f->made_file, c)->first : output;
  }
  return output != 0 && nd(s, f->made_file, output)->kind == OZNI_N_TypeRef &&
         ozni_sema_find_from(s, f->made_file, nd(s, f->made_file, output)->text, df, dn) &&
         nd(s, *df, *dn)->kind == OZNI_N_Dish;
}

static const ozni_node *dish_field(sema *s, ozni_index df, ozni_index dn, ozni_field_id id) {
  for (ozni_index c = nd(s, df, dn)->first; c != 0; c = nd(s, df, c)->next) {
    const ozni_node *cn = nd(s, df, c);
    if (cn->kind == OZNI_N_Field && str_is(S(s, cn->text), ozni_field_name(id)) && cn->first != 0) {
      return nd(s, df, cn->first);
    }
  }
  return nullptr;
}

static bool ozni_sema_dish_liquid(sema *s, const food *f) {
  ozni_index df, dn;
  const ozni_node *v = dish_of(s, f, &df, &dn) ? dish_field(s, df, dn, OZNI_F_dish_liquid) : nullptr;
  return v != nullptr && v->kind == OZNI_N_Bool && str_is(S(s, v->text), "true");
}

static ozni_index ozni_sema_dish_serve(sema *s, const food *f) {
  ozni_index df, dn;
  const ozni_node *v = dish_of(s, f, &df, &dn) ? dish_field(s, df, dn, OZNI_F_dish_serve) : nullptr;
  return v != nullptr && v->kind == OZNI_N_Name &&
                 (str_is(S(s, v->text), LANG_OF(temp, chilled)) || str_is(S(s, v->text), LANG_OF(temp, frozen)))
             ? v->text
             : 0;
}

static ozni_str plated_text(const sema *s, const ozni_node *item) {
  ozni_str all = src_text(s, s->eval.file, item);
  for (ozni_index c = item->first; c != 0; c = nd(s, s->eval.file, c)->next) {
    const ozni_node *an = nd(s, s->eval.file, c);
    if (an->kind == OZNI_N_Annotation && an->span.start > item->span.start) {
      all.len = an->span.start - item->span.start;
      break;
    }
  }
  while (all.len > 0 && (all.p[all.len - 1] == ' ' || all.p[all.len - 1] == '\t')) {
    all.len--;
  }
  return all;
}

void ozni_sema_check_serve_temp(sema *s, const ozni_node *item, const food *f) {
  ozni_index want = ozni_sema_dish_serve(s, f), seasoning = named(s, LANG(Seasoning));
  for (uint32_t k = 0; want != 0 && k < leaves(f); k++) {
    const food *one = leaf(f, k);
    uint32_t naxes = ozni_sema_food_has(s, one, seasoning) ? 0 : one->naxes;
    for (uint32_t a = 0; a < naxes; a++) {
      const axis_state *st = &one->axes[a];
      int limit = st->kind == AX_SET ? -1 : ozni_sema_axis_value_index(s, st, want);
      if (limit < 0 || ozni_sema_axis_value_index(s, st, st->value) <= limit) {
        continue;
      }
      ozni_str args[4] = {plated_text(s, item), S(s, want), S(s, st->value), {"food", 4}};
      ozni_sema_diag_once(s, OZNI_D_TYP_serveTemperature, s->eval.file, item, args, 4);
    }
  }
}

uint8_t ozni_sema_dish_hold(sema *s, const food *f) {
  ozni_index serve = ozni_sema_dish_serve(s, f);
  return serve == 0                                     ? TIMING_NONE
         : str_is(S(s, serve), LANG_OF(temp, chilled)) ? TIMING_CHILLED
                                                        : TIMING_FROZEN;
}

static void hold_disagrees(sema *s, ozni_index holder, const ozni_node *item, ozni_index serve, uint8_t want) {
  for (ozni_index c = nd(s, s->eval.file, holder)->first; c != 0; c = nd(s, s->eval.file, c)->next) {
    ozni_rat limit;
    ozni_index on = 0;
    uint8_t timing = ozni_sema_annotation_timing(s, s->eval.file, c, &limit, &on);
    const char *held = timing == TIMING_CHILLED  ? LANG_OF(temp, chilled)
                       : timing == TIMING_FROZEN ? LANG_OF(temp, frozen)
                       : timing == TIMING_WARM   ? LANG_OF(temp, warm)
                                                 : nullptr;
    if (held != nullptr && timing != want) {
      ozni_str args[4] = {plated_text(s, item), S(s, serve), {held, (uint32_t)strlen(held)},
                          {"annotation", 10}};
      ozni_sema_diag_once(s, OZNI_D_TYP_serveTemperature, s->eval.file, nd(s, s->eval.file, c), args, 4);
    }
  }
}

void ozni_sema_check_serve_hold(sema *s, ozni_index plate, ozni_index item, const food *f) {
  ozni_index serve = ozni_sema_dish_serve(s, f);
  if (serve != 0) {
    uint8_t want = ozni_sema_dish_hold(s, f);
    hold_disagrees(s, plate, nd(s, s->eval.file, item), serve, want);
    hold_disagrees(s, item, nd(s, s->eval.file, item), serve, want);
  }
}

static bool put_share(ozni_buf *b, ozni_rat share) {
  ozni_rat scaled, half;
  if (ozni_rat_mul(share, ozni_rat_int(100000), &scaled) != OZNI_OK || ozni_rat_make(1, 2, &half) != OZNI_OK ||
      ozni_rat_add(scaled, half, &scaled) != OZNI_OK) {
    return false;
  }
  ozni_rat thousandths = ozni_rat_floor(scaled), shown;
  if (ozni_rat_div(thousandths, ozni_rat_int(1000), &shown) != OZNI_OK) {
    return false;
  }
  ozni_sema_put_rat(b, shown);
  return true;
}

static bool share_of(ozni_ival n, ozni_ival maybe, ozni_ival rest, ozni_ival *out) {
  ozni_rat low_all, high_n, high_all;
  if (ozni_rat_add(n.lo, maybe.hi, &low_all) != OZNI_OK || ozni_rat_add(low_all, rest.hi, &low_all) != OZNI_OK ||
      ozni_rat_add(n.hi, maybe.hi, &high_n) != OZNI_OK || ozni_rat_add(high_n, rest.lo, &high_all) != OZNI_OK ||
      ozni_rat_cmp(low_all, ozni_rat_int(0)) <= 0 || ozni_rat_cmp(high_all, ozni_rat_int(0)) <= 0) {
    return false;
  }
  return ozni_rat_div(n.lo, low_all, &out->lo) == OZNI_OK && ozni_rat_div(high_n, high_all, &out->hi) == OZNI_OK;
}

static void judge_share(sema *s, ozni_index name, ozni_index dfile, const ozni_node *key, ozni_ival share,
                        ozni_ival want, ozni_index file, const ozni_node *at) {
  bool apart = ozni_rat_cmp(share.hi, want.lo) < 0 || ozni_rat_cmp(share.lo, want.hi) > 0;
  bool inside = ozni_rat_cmp(share.lo, want.lo) >= 0 && ozni_rat_cmp(share.hi, want.hi) <= 0;
  if (inside) {
    return;
  }
  ozni_buf b = {.a = s->c->allocator};
  bool shown = put_share(&b, share.lo);
  if (shown && ozni_rat_cmp(share.lo, share.hi) != 0) {
    ozni_buf_puts(&b, "..");
    shown = put_share(&b, share.hi);
  }
  ozni_buf_puts(&b, " %");
  if (b.failed) {
    s->c->oom = true;
  } else if (shown) {
    ozni_index from = ozni_table_count(s->c->diags);
    ozni_str args[5] = {S(s, name), S(s, key->text), src_text(s, dfile, nd(s, dfile, key->first)),
                        {b.p, (uint32_t)b.len}, apart ? (ozni_str){"definite", 8} : (ozni_str){"possible", 8}};
    ozni_sema_diag_once(s, OZNI_D_TYP_concentrationMismatch, file, at, args, 5);
    if (!apart) {
      ozni_sema_possible_since(s, from);
    }
  }
  ozni_buf_discard(&b);
}

static bool concentration_key(sema *s, ozni_index dfile, const ozni_node *key, ozni_qty *want) {
  ozni_index kf, kn;
  if (key->kind != OZNI_N_Field || key->first == 0 || nd(s, dfile, key->first)->kind != OZNI_N_Quantity ||
      !ozni_sema_find_from(s, dfile, key->text, &kf, &kn)) {
    return false;
  }
  ozni_node_kind kind = nd(s, kf, kn)->kind;
  return (kind == OZNI_N_Ingredient || kind == OZNI_N_Alias || kind == OZNI_N_Trait) &&
         ozni_sema_value_qty(s, dfile, key->first, want) && want->known && ozni_sema_dimensionless(want->d);
}

typedef struct mass_walk {
  ozni_index kfile;
  ozni_index key;
  ozni_ival *sums;
  ozni_index name;
  ozni_index file;
  const ozni_node *at;
} mass_walk;

static bool has_held_mass(const food *f) {
  for (ozni_index i = 0; f->inner != nullptr && i < ozni_table_count(f->inner); i++) {
    if ((*(food *const *)ozni_table_get(f->inner, i))->adds_mass) {
      return true;
    }
  }
  return false;
}

static bool mass_part(sema *s, const food *f, bool known, ozni_ival m, const mass_walk *w) {
  if (!known) {
    if (w->at != nullptr) {
      ozni_str args[2] = {S(s, f->type), S(s, w->name)};
      ozni_sema_diag_once(s, OZNI_D_ASM_massUnknown, w->file, w->at, args, 2);
    }
    return false;
  }
  if (w->sums == nullptr) {
    return true;
  }
  match_verdict v = w->key == 0     ? MATCH_HOLDS
                    : f->file == NONE ? MATCH_FAILS
                                      : ozni_sema_matches(s, f, f, w->kfile, w->key, MATCH_NAME, 0);
  ozni_ival *into = &w->sums[v == MATCH_HOLDS ? 0 : v == MATCH_SOME ? 1 : 2];
  return ozni_ival_add(*into, m, into) == OZNI_OK;
}

static bool walk_masses(sema *s, const food *f, ozni_ival scale, const mass_walk *w) {
  bool known = true;
  if (composite(f) || has_held_mass(f)) {
    ozni_ival ratio = scale;
    bool same = f->amount.known && f->sum_amount.known && ozni_rat_cmp(f->amount.v.lo, f->sum_amount.v.lo) == 0 &&
                ozni_rat_cmp(f->amount.v.hi, f->sum_amount.v.hi) == 0;
    ozni_ival part;
    if (!composite(f) && !same &&
        (!f->amount.known || !f->sum_amount.known || !dims_equal(f->amount.d, f->sum_amount.d) ||
         !ival_divide(f->amount.v, f->sum_amount.v, &part) || !ozni_sema_ival_mul(scale, part, &ratio))) {
      return mass_part(s, f, false, scale, w);
    }
    for (uint32_t k = 0; composite(f) && k < leaves(f); k++) {
      known = walk_masses(s, leaf(f, k), ratio, w) && known;
    }
    if (!composite(f)) {
      ozni_ival own;
      bool weighed = f->own_mass.known && ozni_sema_ival_mul(f->own_mass.v, ratio, &own);
      known = mass_part(s, f, weighed, weighed ? own : ratio, w) && known;
    }
    for (ozni_index i = 0; f->inner != nullptr && i < ozni_table_count(f->inner); i++) {
      const food *held = *(food *const *)ozni_table_get(f->inner, i);
      if (held->adds_mass) {
        known = walk_masses(s, held, ratio, w) && known;
      }
    }
    return known;
  }
  ozni_qty m;
  ozni_ival v;
  bool weighed = ozni_sema_to_mass(s, f, &m) && ozni_sema_ival_mul(m.v, scale, &v);
  return mass_part(s, f, weighed, weighed ? v : scale, w);
}

bool ozni_sema_dish_weighed(sema *s, const food *f, bool volume, ozni_index name, ozni_index file,
                            const ozni_node *at) {
  if (!volume) {
    mass_walk w = {0, 0, nullptr, name, file, at};
    return walk_masses(s, f, (ozni_ival){ozni_rat_int(1), ozni_rat_int(1)}, &w);
  }
  bool known = true;
  for (uint32_t k = 0; k < leaves(f); k++) {
    ozni_qty q;
    if (!ozni_sema_to_volume(s, leaf(f, k), &q, nullptr)) {
      ozni_str args[2] = {S(s, leaf(f, k)->type), S(s, name)};
      ozni_sema_diag_once(s, OZNI_D_ASM_volumeUnknown, file, at, args, 2);
      known = false;
    }
  }
  return known;
}

bool ozni_sema_mass_split(sema *s, const food *f, ozni_index kfile, ozni_index key, ozni_ival sums[3]) {
  for (uint32_t k = 0; k < 3; k++) {
    sums[k] = (ozni_ival){ozni_rat_int(0), ozni_rat_int(0)};
  }
  mass_walk w = {kfile, key, sums, 0, 0, nullptr};
  return walk_masses(s, f, (ozni_ival){ozni_rat_int(1), ozni_rat_int(1)}, &w);
}

void ozni_sema_check_concentration(sema *s, ozni_index name, ozni_index dfile, ozni_index dish, const food *f,
                                   ozni_index file, const ozni_node *at) {
  ozni_index section = 0;
  for (ozni_index c = nd(s, dfile, dish)->first; c != 0 && section == 0; c = nd(s, dfile, c)->next) {
    const ozni_node *cn = nd(s, dfile, c);
    section = cn->kind == OZNI_N_Section && str_is(S(s, cn->text), FIELD(dish_concentration)) ? c : 0;
  }
  if (section == 0 || nd(s, dfile, section)->first == 0 || f == nullptr) {
    return;
  }
  bool weighed = ozni_sema_dish_weighed(s, f, false, name, file, at);
  for (ozni_index c = weighed ? nd(s, dfile, section)->first : 0; c != 0; c = nd(s, dfile, c)->next) {
    const ozni_node *key = nd(s, dfile, c);
    ozni_qty want;
    ozni_ival sums[3], share;
    if (ozni_key_first(s->pr, dfile, nd(s, dfile, section)->first, c) && concentration_key(s, dfile, key, &want) &&
        ozni_sema_mass_split(s, f, dfile, c, sums) && share_of(sums[0], sums[1], sums[2], &share)) {
      judge_share(s, name, dfile, key, share, want.v, file, at);
    }
  }
}

void ozni_sema_check_vessels(sema *s, const ozni_node *item, ozni_index on, const food *f, ozni_index hold) {
  bool single = !composite(f), declared = ozni_sema_dish_liquid(s, f);
  bool liquid = declared || (single && ozni_sema_runny(s, f));
  s->asks.flow_record = !single && !declared ? flow_record(s, f) : 0;
  liquid = liquid || s->asks.flow_record != 0;
  ozni_diag_id id = OZNI_D_TYP_vesselLiquid;
  for (ozni_index vs = on != 0 ? nd(s, s->eval.file, on)->first : 0; vs != 0; vs = nd(s, s->eval.file, vs)->next) {
    const ozni_node *vn = nd(s, s->eval.file, vs);
    ozni_index df, dn;
    if (vn->kind != OZNI_N_TypeRef || !ozni_sema_find_def(s, vn->text, &df, &dn) ||
        !ozni_ref_allowed(s->pr, s->eval.mod, OZNI_REF_PLATE_ON, vn->text)) {
      continue;
    }
    if (liquid && vn->text != hold && nd(s, df, dn)->kind == OZNI_N_Property) {
      liquid_order(s, item, df, dn, vn->text, hold, id);
    } else if (liquid && vn->text != hold && !ozni_sema_decl_has_trait(s, df, dn, hold, 0)) {
      liquid_diag(s, id, item, vn->text);
    }
  }
  s->asks.flow_record = 0;
}

static const ozni_node *decl_node(const checker *k, ozni_index file, ozni_index i) {
  return ozni_project_node(k->pr, file, i);
}

static bool doneness_axis(checker *k, ozni_index mod, decl_ref *axis) {
  ozni_index name = ozni_defcheck_intern(k, LANG(doneness));
  if (ozni_defcheck_find_decl(k, mod, name, axis) && decl_node(k, axis->file, axis->node)->kind == OZNI_N_Axis) {
    return true;
  }
  return k->pr->prelude != NONE && ozni_defcheck_find_decl(k, k->pr->prelude, name, axis) &&
         decl_node(k, axis->file, axis->node)->kind == OZNI_N_Axis;
}

static int doneness_rank(checker *k, ozni_index mod, ozni_index name) {
  decl_ref axis;
  if (name == 0 || !doneness_axis(k, mod, &axis)) {
    return -1;
  }
  int rank = 0;
  for (ozni_index v = decl_node(k, axis.file, axis.node)->first; v != 0; v = decl_node(k, axis.file, v)->next) {
    if (decl_node(k, axis.file, v)->kind != OZNI_N_Value) {
      continue;
    }
    if (decl_node(k, axis.file, v)->text == name) {
      return rank;
    }
    rank++;
  }
  return -1;
}

static ozni_index decl_child(const checker *k, decl_ref d, ozni_index holder, ozni_node_kind kind, ozni_field_id id) {
  const char *name = ozni_field_name(id);
  for (ozni_index c = decl_node(k, d.file, holder)->first; c != 0; c = decl_node(k, d.file, c)->next) {
    const ozni_node *cn = decl_node(k, d.file, c);
    if (cn->kind == kind && ozni_strcmp(ozni_intern_get(k->pr->c->names, cn->text).p, name) == 0) {
      return c;
    }
  }
  return 0;
}

ozni_index ozni_decl_written_doneness(const checker *k, decl_ref holder, bool part) {
  ozni_index props =
      decl_child(k, holder, holder.node, OZNI_N_Section, part ? OZNI_F_part_props : OZNI_F_ingredient_props);
  ozni_index field =
      props != 0 ? decl_child(k, holder, props, OZNI_N_Field,
                              part ? OZNI_F_part_props_minDoneness : OZNI_F_ingredient_props_minDoneness)
                 : 0;
  ozni_index given = field != 0 ? decl_node(k, holder.file, field)->first : 0;
  return given != 0 && decl_node(k, holder.file, given)->kind == OZNI_N_Name ? given : 0;
}

static int written_rank(checker *k, decl_ref holder, bool part) {
  ozni_index given = ozni_decl_written_doneness(k, holder, part);
  return given != 0 ? doneness_rank(k, holder.mod, decl_node(k, holder.file, given)->text) : -1;
}

static bool part_named(checker *k, decl_ref ing, ozni_index name, decl_ref *out, uint32_t depth) {
  if (depth > OZNI_LV_typeDepth) {
    ozni_limit_hit(k->pr->c, OZNI_LI_typeDepth);
    return false;
  }
  ozni_index parts = decl_child(k, ing, ing.node, OZNI_N_Section, OZNI_F_ingredient_parts);
  for (ozni_index p = parts != 0 ? decl_node(k, ing.file, parts)->first : 0; p != 0;
       p = decl_node(k, ing.file, p)->next) {
    const ozni_node *pn = decl_node(k, ing.file, p);
    if ((pn->kind == OZNI_N_Marker || pn->kind == OZNI_N_Section) && pn->text == name) {
      *out = (decl_ref){ing.mod, ing.file, p};
      return true;
    }
  }
  for (ozni_index c = decl_node(k, ing.file, ing.node)->first; c != 0; c = decl_node(k, ing.file, c)->next) {
    decl_ref trait;
    if (decl_node(k, ing.file, c)->kind == OZNI_N_TypeRef && !ozni_project_cyclic(k->pr, ing.file, ing.node) &&
        ozni_defcheck_find_decl(k, ing.mod, decl_node(k, ing.file, c)->text, &trait) &&
        decl_node(k, trait.file, trait.node)->kind == OZNI_N_Trait && part_named(k, trait, name, out, depth + 1)) {
      return true;
    }
  }
  return false;
}

static bool has_trait(checker *k, decl_ref d, ozni_index name, uint32_t depth) {
  if (depth > OZNI_LV_typeDepth) {
    ozni_limit_hit(k->pr->c, OZNI_LI_typeDepth);
    return false;
  }
  for (ozni_index c = decl_node(k, d.file, d.node)->first; c != 0; c = decl_node(k, d.file, c)->next) {
    const ozni_node *cn = decl_node(k, d.file, c);
    decl_ref parent;
    if (cn->kind == OZNI_N_TypeRef &&
        (cn->text == name || (!ozni_project_cyclic(k->pr, d.file, d.node) &&
                              ozni_defcheck_find_decl(k, d.mod, cn->text, &parent) &&
                              decl_node(k, parent.file, parent.node)->kind == OZNI_N_Trait &&
                              has_trait(k, parent, name, depth + 1)))) {
      return true;
    }
  }
  return false;
}

static bool part_has_trait(checker *k, decl_ref ing, decl_ref part, ozni_index name, uint32_t depth) {
  if (depth > OZNI_LV_typeDepth) {
    ozni_limit_hit(k->pr->c, OZNI_LI_typeDepth);
    return false;
  }
  if (decl_node(k, part.file, part.node)->text == name) {
    return true;
  }
  ozni_index traits = decl_child(k, part, part.node, OZNI_N_Field, OZNI_F_part_traits);
  for (ozni_index v = traits != 0 ? decl_node(k, part.file, traits)->first : 0; v != 0;
       v = decl_node(k, part.file, v)->next) {
    ozni_index written = decl_node(k, part.file, v)->text;
    decl_ref held;
    if (written == name || (ozni_defcheck_find_decl(k, part.mod, written, &held) &&
                            decl_node(k, held.file, held.node)->kind == OZNI_N_Trait &&
                            has_trait(k, held, name, 0))) {
      return true;
    }
  }
  ozni_index extends = decl_child(k, part, part.node, OZNI_N_Field, OZNI_F_part_extends);
  ozni_index base = extends != 0 ? decl_node(k, part.file, extends)->first : 0;
  decl_ref other;
  return base != 0 && part_named(k, ing, decl_node(k, part.file, base)->text, &other, 0) &&
         part_has_trait(k, ing, other, name, depth + 1);
}

static int min_rank(checker *k, decl_ref ing, decl_ref part, uint32_t depth, bool *written) {
  int rank = part.node != 0 ? written_rank(k, part, true) : -1;
  if (rank < 0) {
    rank = written_rank(k, ing, false);
  }
  if (rank >= 0) {
    *written = true;
    return rank;
  }
  rank = 0;
  ozni_index hazard = ozni_defcheck_intern(k, LANG(Hazard));
  if ((part.node != 0 && part_has_trait(k, ing, part, hazard, 0)) || has_trait(k, ing, hazard, 0)) {
    int done = doneness_rank(k, ing.mod, ozni_defcheck_intern(k, LANG_OF(doneness, done)));
    rank = done > 0 ? done : 0;
  }
  if (depth > OZNI_LV_containsDepth) {
    ozni_limit_hit(k->pr->c, OZNI_LI_containsDepth);
    return rank;
  }
  ozni_index field = decl_child(k, ing, ing.node, OZNI_N_Field, OZNI_F_ingredient_contains);
  ozni_index rec = field != 0 ? decl_node(k, ing.file, field)->first : 0;
  bool inner = false;
  for (ozni_index entry = rec != 0 && decl_node(k, ing.file, rec)->kind == OZNI_N_Record
                              ? decl_node(k, ing.file, rec)->first
                              : 0;
       entry != 0; entry = decl_node(k, ing.file, entry)->next) {
    decl_ref held;
    if (ozni_defcheck_find_decl(k, ing.mod, decl_node(k, ing.file, entry)->text, &held) &&
        decl_node(k, held.file, held.node)->kind == OZNI_N_Ingredient) {
      int most = min_rank(k, held, (decl_ref){0, 0, 0}, depth + 1, &inner);
      rank = most > rank ? most : rank;
    }
  }
  return rank;
}

int ozni_decl_min_doneness(checker *k, decl_ref ing, decl_ref part, bool *written) {
  bool own = false;
  int rank = min_rank(k, ing, part, 0, &own);
  if (written != nullptr) {
    *written = own;
  }
  return rank;
}

static int cand_min_doneness(sema *s, const cand *c, bool *written) {
  if (c->file == NONE) {
    *written = false;
    return 0;
  }
  checker k = {.pr = s->pr};
  decl_ref ing = {ozni_sema_mod_at_node(s, c->file, c->node), c->file, c->node};
  decl_ref part = {0, 0, 0};
  if (c->pnode != 0) {
    part = (decl_ref){ozni_sema_mod_at_node(s, c->pfile, c->pnode), c->pfile, c->pnode};
  }
  return ozni_decl_min_doneness(&k, ing, part, written);
}

int ozni_sema_min_doneness(sema *s, const food *f) {
  int most = 0;
  for (ozni_index comp = 0; f->comps != nullptr && comp < ozni_table_count(f->comps); comp++) {
    int rank = ozni_sema_min_doneness(s, *(food *const *)ozni_table_get(f->comps, comp));
    most = rank > most ? rank : most;
  }
  if (f->comps != nullptr) {
    return f->inputs_min_doneness > most ? f->inputs_min_doneness : most;
  }
  cand self = self_cand(f);
  bool written = false;
  if (f->ncands == 0) {
    most = cand_min_doneness(s, &self, &written);
    if (f->converted && written) {
      return most;
    }
  }
  for (uint32_t alt = 0; alt < f->ncands; alt++) {
    int rank = cand_min_doneness(s, &f->cands[alt], &written);
    most = rank > most ? rank : most;
  }
  if (str_is(S(s, f->type), LANG(Beef))) {
    for (uint32_t k = 0; k < f->naxes; k++) {
      if (!str_is(S(s, f->axes[k].axis), LANG(form)) || !str_is(S(s, f->axes[k].value), LANG_OF(form, pieces)) ||
          f->axes[k].args == nullptr || f->axes[k].args->n == 0 || f->axes[k].args->at[0].v.kind != V_ENUM ||
          !str_is(S(s, f->axes[k].args->at[0].v.name), LANG_OF(CutStyle, mince))) {
        continue;
      }
      int done = 0;
      ozni_index afile, anode;
      if (ozni_sema_find_from(s, f->file, named(s, LANG(doneness)), &afile, &anode)) {
        axis_state st = {.axis = named(s, LANG(doneness)), .file = afile, .node = anode, .kind = AX_ORDERED};
        done = ozni_sema_axis_value_index(s, &st, named(s, LANG_OF(doneness, done)));
      }
      if (done > most) {
        most = done;
      }
    }
  }
  return f->inputs_min_doneness > most ? f->inputs_min_doneness : most;
}

static ozni_index soil_of(sema *s, const food *f) {
  for (uint32_t k = 0; k < leaves(f); k++) {
    const food *one = leaf(f, k);
    if (ozni_sema_soiled(s, one)) {
      return one->type;
    }
    if (one->soil_from != 0) {
      return one->soil_from;
    }
  }
  return f->soil_from;
}

static void carry_into(food *into, int rank, ozni_index soil) {
  into->inputs_min_doneness = rank > into->inputs_min_doneness ? rank : into->inputs_min_doneness;
  into->soil_from = into->soil_from == 0 ? soil : into->soil_from;
  for (ozni_index i = 0; into->comps != nullptr && i < ozni_table_count(into->comps); i++) {
    carry_into(*(food **)ozni_table_at(into->comps, i), rank, soil);
  }
}

void ozni_sema_carry_input(sema *s, food *into, const food *from) {
  carry_into(into, ozni_sema_min_doneness(s, from), soil_of(s, from));
}

static void hold_one(sema *s, food *holder, const food *f, bool adds_mass) {
  food *copy = ozni_sema_food_copy(s, f);
  if (holder->inner == nullptr) {
    holder->inner = ozni_table_new(s->c->arena, sizeof(food *));
  }
  if (copy == nullptr || holder->inner == nullptr || !ozni_table_push(holder->inner, &copy, nullptr)) {
    s->c->oom = true;
    return;
  }
  copy->adds_mass = adds_mass;
}

static void hold_food(sema *s, food *holder, const food *f, bool absorbed) {
  if (!composite(f)) {
    hold_one(s, holder, f, absorbed);
    return;
  }
  for (uint32_t k = 0; k < leaves(f); k++) {
    hold_one(s, holder, leaf(f, k), absorbed);
  }
  for (ozni_index i = 0; f->inner != nullptr && i < ozni_table_count(f->inner); i++) {
    const food *held = *(food *const *)ozni_table_get(f->inner, i);
    hold_one(s, holder, held, absorbed && held->adds_mass);
  }
}

static int doneness_at(sema *s, const food *f, ozni_index *named_value) {
  for (uint32_t k = 0; k < f->naxes; k++) {
    if (str_is(S(s, f->axes[k].axis), LANG(doneness))) {
      *named_value = f->axes[k].value;
      return ozni_sema_axis_value_index(s, &f->axes[k], f->axes[k].value);
    }
  }
  return -1;
}

static void raise_held(sema *s, food *f, ozni_index level) {
  for (ozni_index i = 0; f->inner != nullptr && i < ozni_table_count(f->inner); i++) {
    food *held = *(food **)ozni_table_at(f->inner, i);
    for (uint32_t k = 0; k < held->naxes; k++) {
      axis_state *st = &held->axes[k];
      if (str_is(S(s, st->axis), LANG(doneness)) &&
          ozni_sema_axis_value_index(s, st, level) > ozni_sema_axis_value_index(s, st, st->value)) {
        st->value = level;
      }
    }
    raise_held(s, held, level);
  }
  for (ozni_index i = 0; f->comps != nullptr && i < ozni_table_count(f->comps); i++) {
    raise_held(s, *(food **)ozni_table_at(f->comps, i), level);
  }
}

void ozni_sema_keep_held_mass(sema *s, food *into, const food *f) {
  for (ozni_index i = 0; composite(f) && f->inner != nullptr && i < ozni_table_count(f->inner); i++) {
    const food *held = *(food *const *)ozni_table_get(f->inner, i);
    if (held->adds_mass) {
      hold_one(s, into, held, true);
    }
  }
}

bool ozni_sema_joined(sema *s, uint32_t k, uint32_t from, ozni_index afile, ozni_index anode, const value *params,
                      const ozni_index *pnames, const ozni_index *pnodes) {
  return k != from && params[k].kind == V_FOOD && params[k].f != nullptr &&
         field_on(s, afile, anode, OZNI_F_action_joins) &&
         (ozni_sema_food_param(s, afile, pnodes[k]) || ozni_sema_food_optional_param(s, afile, pnodes[k])) &&
         !field_names(s, afile, anode, OZNI_F_action_separates, pnames[k]) &&
         !field_names(s, afile, anode, OZNI_F_action_absorbs, pnames[k]);
}

void ozni_sema_hold_inputs(sema *s, food *out, const food *before, uint32_t from, ozni_index afile, ozni_index anode,
                           const value *params, const ozni_index *pnames, const ozni_index *pnodes, uint32_t np) {
  for (uint32_t k = 0; k < np; k++) {
    if (k != from && params[k].kind == V_FOOD && params[k].f != nullptr && ozni_sema_food_param(s, afile, pnodes[k]) &&
        !field_names(s, afile, anode, OZNI_F_action_separates, pnames[k]) &&
        !ozni_sema_joined(s, k, from, afile, anode, params, pnames, pnodes)) {
      hold_food(s, out, params[k].f, field_names(s, afile, anode, OZNI_F_action_absorbs, pnames[k]));
    }
  }
  for (uint32_t k = 0; k < leaves(out) && k < leaves(before); k++) {
    ozni_index now = 0, then = 0;
    int raised = doneness_at(s, leaf(out, k), &now);
    if (raised >= 0 && raised > doneness_at(s, leaf(before, k), &then)) {
      raise_held(s, out, now);
      return;
    }
  }
}

static void check_cooked_one(sema *s, const food *f, ozni_index node) {
  int need = ozni_sema_min_doneness(s, f);
  bool has = false;
  for (uint32_t k = 0; k < f->naxes; k++) {
    if (!str_is(S(s, f->axes[k].axis), LANG(doneness))) {
      continue;
    }
    has = true;
    int cur = ozni_sema_axis_value_index(s, &f->axes[k], f->axes[k].value);
    int done = ozni_sema_axis_value_index(s, &f->axes[k], named(s, LANG_OF(doneness, done)));
    if (cur >= 0 && cur < need) {
      ozni_str args[2] = {S(s, f->type), S(s, f->axes[k].value)};
      diag_node(s, OZNI_D_SAF_undercooked, s->eval.file, nd(s, s->eval.file, node), args, 2);
    } else if (cur >= 0 && need > 0 && done >= 0 && cur < done) {
      ozni_str arg = S(s, f->type);
      diag_node(s, OZNI_D_SAF_lightlyCooked, s->eval.file, nd(s, s->eval.file, node), &arg, 1);
    }
  }
  ozni_index xf, xn;
  if (!has && f->converted && need > 0 && f->file != NONE &&
      ozni_sema_find_axis(s, f->file, named(s, LANG(doneness)), &xf, &xn)) {
    ozni_index lowest = nd(s, xf, xn)->first;
    while (lowest != 0 && nd(s, xf, lowest)->kind != OZNI_N_Value) {
      lowest = nd(s, xf, lowest)->next;
    }
    if (lowest != 0) {
      ozni_str args[2] = {S(s, f->type), S(s, nd(s, xf, lowest)->text)};
      diag_node(s, OZNI_D_SAF_undercooked, s->eval.file, nd(s, s->eval.file, node), args, 2);
    }
  }
}

static ozni_index doneness_of(sema *s, const food *f) {
  for (uint32_t k = 0; k < f->naxes; k++) {
    if (str_is(S(s, f->axes[k].axis), LANG(doneness))) {
      return f->axes[k].value;
    }
  }
  return 0;
}

static bool same_leaf(sema *s, const food *a, const food *b) {
  return a->inner == nullptr && b->inner == nullptr && a->type == b->type && doneness_of(s, a) == doneness_of(s, b) &&
         ozni_sema_min_doneness(s, a) == ozni_sema_min_doneness(s, b) &&
         ozni_sema_soiled(s, a) == ozni_sema_soiled(s, b) && a->soil_from == b->soil_from;
}

static void check_held(sema *s, const food *f, ozni_index node) {
  for (ozni_index i = 0; f->inner != nullptr && i < ozni_table_count(f->inner); i++) {
    const food *held = *(food *const *)ozni_table_get(f->inner, i);
    check_cooked_one(s, held, node);
    check_held(s, held, node);
  }
  for (ozni_index i = 0; f->comps != nullptr && i < ozni_table_count(f->comps); i++) {
    check_held(s, *(food *const *)ozni_table_get(f->comps, i), node);
  }
}

void ozni_sema_check_cooked(sema *s, const food *f, ozni_index node) {
  check_held(s, f, node);
  if (f->comps == nullptr) {
    check_cooked_one(s, f, node);
    return;
  }
  for (ozni_index i = 0; i < ozni_table_count(f->comps); i++) {
    const food *c = *(food *const *)ozni_table_get(f->comps, i);
    bool seen = false;
    for (ozni_index j = 0; j < i && !seen; j++) {
      seen = same_leaf(s, *(food *const *)ozni_table_get(f->comps, j), c);
    }
    if (!seen) {
      check_cooked_one(s, c, node);
    }
  }
}

bool ozni_sema_soiled(sema *s, const food *f) {
  for (uint32_t k = 0; k < f->naxes; k++) {
    const axis_state *st = &f->axes[k];
    for (ozni_index i = 0; st->kind == AX_SET && str_is(S(s, st->axis), LANG(surface)) && st->set != nullptr &&
                           i < ozni_table_count(st->set);
         i++) {
      if (str_is(S(s, ((const set_item *)ozni_table_get(st->set, i))->item), LANG_OF(surface, soil))) {
        return true;
      }
    }
  }
  return false;
}

static ozni_index leaf_soil(sema *s, const food *f, uint32_t slot) {
  return slot == 0 ? (ozni_sema_soiled(s, f) ? f->type : 0) : f->soil_from;
}

static void push_soil(sema *s, ozni_table *types, ozni_index soil) {
  if (soil != 0 && !ozni_table_push(types, &soil, nullptr)) {
    s->c->oom = true;
  }
}

static void held_soil(sema *s, const food *f, ozni_table *types) {
  for (ozni_index i = 0; f->inner != nullptr && i < ozni_table_count(f->inner); i++) {
    const food *held = *(food *const *)ozni_table_get(f->inner, i);
    for (uint32_t slot = 0; slot < 2; slot++) {
      push_soil(s, types, leaf_soil(s, held, slot));
    }
    held_soil(s, held, types);
  }
  for (ozni_index i = 0; f->comps != nullptr && i < ozni_table_count(f->comps); i++) {
    held_soil(s, *(food *const *)ozni_table_get(f->comps, i), types);
  }
}

void ozni_sema_check_soil(sema *s, const food *f, ozni_index node) {
  ozni_table *types = ozni_table_new(s->c->arena, sizeof(ozni_index));
  if (types == nullptr) {
    s->c->oom = true;
    return;
  }
  for (uint32_t k = 0; k < leaves(f) * 2; k++) {
    push_soil(s, types, leaf_soil(s, leaf(f, k / 2), k % 2));
  }
  held_soil(s, f, types);
  ozni_index n = ozni_table_count(types);
  for (uint32_t k = 0; k < n; k++) {
    ozni_index type = *(const ozni_index *)ozni_table_get(types, k);
    bool said = false;
    for (uint32_t j = 0; j < k && !said; j++) {
      said = *(const ozni_index *)ozni_table_get(types, j) == type;
    }
    if (!said) {
      ozni_str arg = S(s, type);
      diag_node(s, OZNI_D_SAF_soilServed, s->eval.file, nd(s, s->eval.file, node), &arg, 1);
    }
  }
}

static bool is_output(const sema *s, const food *f) {
  bool output = s->eval.last.kind == V_FOOD && s->eval.last.f == f;
  bool items = s->eval.last.kind == V_TUPLE || s->eval.last.kind == V_LIST;
  for (ozni_index i = 0; items && s->eval.last.items != nullptr && i < ozni_table_count(s->eval.last.items); i++) {
    output = output || ((const value *)ozni_table_get(s->eval.last.items, i))->f == f;
  }
  return output;
}

static void report_unused(sema *s) {
  for (ozni_index k = 0; s->eval.values != nullptr && k < ozni_table_count(s->eval.values); k++) {
    const tracked *t = ozni_table_get(s->eval.values, k);
    const food *f = t->f;
    if (f->consumed || f->mentioned || f->portion || is_output(s, f)) {
      continue;
    }
    ozni_buf tb = {.a = s->c->allocator};
    ozni_sema_put_food_type(s, &tb, f);
    if (tb.failed) {
      s->c->oom = true;
    } else {
      const ozni_source *src = &s->c->srcs[t->span.file];
      ozni_str what = t->name != 0 ? S(s, t->name)
                                   : (ozni_str){src->text + t->span.start, t->span.end - t->span.start};
      ozni_str args[2] = {what, {tb.p != nullptr ? tb.p : "", (uint32_t)tb.len}};
      ozni_index saved_trail = s->eval.trail;
      s->eval.trail = t->trail;
      ozni_sema_diag(s, OZNI_D_LIN_unended, t->span.file, t->span.start, t->span.end, args, 2);
      s->eval.trail = saved_trail;
    }
    ozni_buf_discard(&tb);
  }
}

void ozni_sema_report_left(sema *s) {
  report_unused(s);
  for (ozni_index k = 0; k < ozni_table_count(s->eval.portions); k++) {
    food *f = *(food *const *)ozni_table_get(s->eval.portions, k);
    bool output = is_output(s, f);
    if (f->consumed || f->mentioned || f->discard || output || f->label == 0) {
      continue;
    }
    ozni_buf tb = {.a = s->c->allocator};
    ozni_sema_put_food_type(s, &tb, f);
    if (tb.failed) {
      s->c->oom = true;
    } else {
      ozni_str args[2] = {S(s, f->label), {tb.p != nullptr ? tb.p : "", (uint32_t)tb.len}};
      ozni_sema_diag(s, OZNI_D_LIN_unended, f->label_span.file, f->label_span.start, f->label_span.end, args, 2);
    }
    ozni_buf_discard(&tb);
  }
}

void ozni_sema_finish_entry(sema *s) {
  if (s->eval.last.kind == V_FOOD && s->eval.last.f != nullptr && !s->eval.last.f->consumed) {
    ozni_sema_check_cooked(s, s->eval.last.f, s->eval.last_node);
    ozni_sema_check_soil(s, s->eval.last.f, s->eval.last_node);
  }
  bool items = s->eval.last.kind == V_LIST || s->eval.last.kind == V_TUPLE;
  for (ozni_index i = 0; items && s->eval.last.items != nullptr && i < ozni_table_count(s->eval.last.items); i++) {
    const value *item = ozni_table_get(s->eval.last.items, i);
    if (item->kind == V_FOOD && item->f != nullptr && !item->f->consumed && !item->f->discard) {
      ozni_sema_check_cooked(s, item->f, s->eval.last_node);
      ozni_sema_check_soil(s, item->f, s->eval.last_node);
    }
  }
  ozni_sema_report_left(s);
}

bool ozni_sema_lookup_local(const sema *s, ozni_index name, value *out) {
  for (ozni_index k = s->eval.scope != nullptr ? ozni_table_count(s->eval.scope) : 0; k > 0; k--) {
    const binding *b = ozni_table_get(s->eval.scope, k - 1);
    if (b->name == name) {
      *out = b->v;
      return true;
    }
  }
  return false;
}

void ozni_sema_bind(sema *s, ozni_index name, value v) {
  binding b = {name, v};
  if (!ozni_table_push(s->eval.scope, &b, nullptr)) {
    s->c->oom = true;
  }
}

bool ozni_sema_first_name(const ozni_index *names, uint32_t k) {
  for (uint32_t j = 0; j < k; j++) {
    if (names[j] == names[k]) {
      return false;
    }
  }
  return true;
}

bool ozni_sema_amount_left(const food *f, ozni_qty *out) {
  ozni_rat left;
  *out = f->amount;
  return !f->divided || (ozni_rat_sub(ozni_rat_int(1), f->used, &left) == OZNI_OK &&
                         ozni_ival_scale(f->amount.v, left, &out->v) == OZNI_OK);
}

void ozni_sema_insufficient(sema *s, ozni_str name, ozni_qty need, ozni_qty have, ozni_index file,
                            const ozni_node *at) {
  ozni_buf nb = {.a = s->c->allocator}, hb = {.a = s->c->allocator};
  ozni_sema_put_qty_arg(s, &nb, need);
  ozni_sema_put_qty_arg(s, &hb, have);
  if (nb.failed || hb.failed) {
    s->c->oom = true;
  } else {
    ozni_str args[3] = {name, {nb.p, (uint32_t)nb.len}, {hb.p, (uint32_t)hb.len}};
    diag_node(s, OZNI_D_LIN_insufficient, file, at, args, 3);
  }
  ozni_buf_discard(&nb);
  ozni_buf_discard(&hb);
}

ozni_table *ozni_sema_list_new(sema *s) { return ozni_table_new(s->c->arena, sizeof(list_item)); }

void ozni_sema_list_push(sema *s, ozni_table *items, const value *v, ozni_index file, ozni_index node) {
  list_item it = {.v = *v, .file = file, .node = node};
  if (!ozni_table_push(items, &it, nullptr)) {
    s->c->oom = true;
  }
}

bool ozni_sema_use_food(sema *s, const value *v, ozni_index file, const ozni_node *at, ozni_index nfile,
                        const ozni_node *name) {
  if (v->kind != V_FOOD || v->f == nullptr) {
    return false;
  }
  food *f = v->f;
  if (f->divided) {
    ozni_qty have;
    bool shown = at != nullptr && ozni_sema_amount_left(f, &have);
    if (shown) {
      ozni_sema_insufficient(s, src_text(s, nfile, name), f->amount, have, file, at);
    }
    f->used = ozni_rat_int(1);
    f->consumed = true;
    return shown;
  }
  if (f->consumed) {
    if (at == nullptr) {
      return false;
    }
    ozni_str arg = src_text(s, nfile, name);
    ozni_index outer = s->eval.trail, related = 0;
    if (f->used_at.end > f->used_at.start &&
        ozni_table_push(s->c->trails, &(ozni_trail){f->used_at, s->eval.trail, OZNI_REL_FIRST_USE}, &related)) {
      s->eval.trail = related + 1;
    }
    diag_node(s, OZNI_D_LIN_doubleUse, file, at, &arg, 1);
    s->eval.trail = outer;
    return true;
  }
  f->consumed = true;
  if (at != nullptr) {
    f->used_at = (ozni_span){file, at->span.start, at->span.end};
  }
  return false;
}

void ozni_sema_consume(sema *s, const value *v, ozni_index file, ozni_index argnode) {
  const ozni_node *at = argnode != 0 ? nd(s, file, argnode) : nullptr;
  ozni_sema_use_food(s, v, file, at, file, at);
}

void ozni_sema_report_ended_items(sema *s, ozni_index list_node, const value *v) {
  if (list_node == 0 || nd(s, s->eval.file, list_node)->kind != OZNI_N_List || v->kind != V_LIST ||
      v->items == nullptr) {
    return;
  }
  for (ozni_index k = 0; k < ozni_table_count(v->items); k++) {
    list_item *item = ozni_table_at(v->items, k);
    if (item->node != 0 && item->v.kind == V_FOOD && item->v.f != nullptr && item->v.f->consumed &&
        !item->v.f->divided) {
      const ozni_node *at = nd(s, item->file, item->node);
      ozni_str arg = src_text(s, item->file, at);
      ozni_index outer = s->eval.trail, related = 0;
      if (item->v.f->used_at.end > item->v.f->used_at.start &&
          ozni_table_push(s->c->trails, &(ozni_trail){item->v.f->used_at, s->eval.trail, OZNI_REL_FIRST_USE},
                          &related)) {
        s->eval.trail = related + 1;
      }
      diag_node(s, OZNI_D_LIN_doubleUse, item->file, at, &arg, 1);
      s->eval.trail = outer;
      item->reported = true;
    }
  }
}

void ozni_sema_track(sema *s, const value *v, ozni_span span, ozni_index name) {
  if (v->kind != V_FOOD || v->f == nullptr || s->eval.values == nullptr || s->eval.untracked > 0) {
    return;
  }
  for (ozni_index k = 0; k < ozni_table_count(s->eval.values); k++) {
    if (((const tracked *)ozni_table_get(s->eval.values, k))->f == v->f) {
      return;
    }
  }
  tracked t = {v->f, span, name, s->eval.trail};
  if (!ozni_table_push(s->eval.values, &t, nullptr)) {
    s->c->oom = true;
  }
}

void ozni_sema_add_once(sema *s, ozni_table **set, ozni_index item) {
  if (*set == nullptr) {
    *set = ozni_table_new(s->c->arena, sizeof(ozni_index));
    if (*set == nullptr) {
      s->c->oom = true;
      return;
    }
  }
  for (ozni_index k = 0; k < ozni_table_count(*set); k++) {
    if (*(const ozni_index *)ozni_table_get(*set, k) == item) {
      return;
    }
  }
  if (!ozni_table_push(*set, &item, nullptr)) {
    s->c->oom = true;
  }
}

void ozni_sema_add_derived(sema *s, food *f, ozni_index trait) { ozni_sema_add_once(s, &f->derived, trait); }
