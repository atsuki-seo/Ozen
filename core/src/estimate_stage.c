/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include "estimate.h"
#include "sema_int.h"

static bool emit(sema *s, const ozni_step_record *r, ozni_diag_id id, const ozni_str *args, uint16_t nargs) {
  ozni_index from = ozni_table_count(s->c->diags);
  sema_site was = ozni_sema_site_enter(s, (sema_site){s->eval.mod, s->eval.file, r->trail, r->quiet ? 1 : 0});
  diag_node(s, id, r->file, r->at, args, nargs);
  ozni_sema_site_leave(s, was);
  return ozni_table_count(s->c->diags) > from;
}

static ozni_est_result *result_of(sema *s, uint32_t record) { return ozni_table_at(s->settled->results, record); }

static const value_arg *size_arg(const value_args *args) {
  for (uint32_t pos = 0; args != nullptr && pos < args->n; pos++) {
    if (args->at[pos].v.kind == V_QTY) {
      return &args->at[pos];
    }
  }
  return nullptr;
}

/* What the models read of a leaf: its cut, whether it is whole, its doneness, its heat against boiling, whether it
   is a liquid, an oil or a solid, and its volume and mass. */
static ozni_est_part part_of(sema *s, const food *c) {
  ozni_est_part part = {.file = c->comps == nullptr ? c->file : NONE, .node = c->node};
  for (uint32_t k = 0; k < c->naxes; k++) {
    const axis_state *st = &c->axes[k];
    if (str_is(S(s, st->axis), LANG(form)) && str_is(S(s, st->value), LANG_OF(form, pieces))) {
      const value_arg *size = size_arg(st->args);
      part.cut = true;
      part.size = size != nullptr ? size->v.q : (ozni_qty){0};
    } else if (str_is(S(s, st->axis), LANG(form)) && str_is(S(s, st->value), ITEM_OF(form, whole))) {
      part.whole = true;
    } else if (str_is(S(s, st->axis), LANG(doneness))) {
      part.doneness = true;
      part.heated = ozni_sema_axis_value_index(s, st, st->value) > 0;
    }
    bool temp = st->kind != AX_SET && str_is(S(s, st->axis), ITEM_OWNER(temp, boiling));
    int boil = temp ? ozni_sema_axis_value_index(s, st, named(s, ITEM_OF(temp, boiling))) : -1;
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

static ozni_est_part *parts_of(sema *s, const food *in, uint32_t n) {
  ozni_est_part *parts = ozni_arena_alloc(s->c->arena, (n + 1) * sizeof *parts);
  if (parts == nullptr) {
    s->c->oom = true;
    return nullptr;
  }
  for (uint32_t i = 0; i < n; i++) {
    parts[i] = part_of(s, in->comps != nullptr ? *(food *const *)ozni_table_get(in->comps, i) : in);
  }
  return parts;
}

static bool std_enum(sema *s, ozni_index afile, ozni_index type, const char *name) {
  ozni_index df, dn;
  return type != 0 && ozni_sema_find_from(s, afile, nd(s, afile, type)->text, &df, &dn) &&
         nd(s, df, dn)->kind == OZNI_N_Enum && str_is(S(s, nd(s, df, dn)->text), name) &&
         mod_at(s, ozni_sema_mod_of_file(s, df))->is_std;
}

/* The step's heat: the argument whose parameter has the std's type Heat. */
static ozni_index heat_argument(sema *s, const ozni_step_record *r) {
  for (uint32_t k = 0; k < r->nargs; k++) {
    if (r->args[k].kind == V_ENUM &&
        std_enum(s, r->afile, field_type_node(s, r->afile, r->args[k].param), ITEM_OWNER(Heat, low))) {
      return r->args[k].name;
    }
  }
  return 0;
}

/* Whether the step leaves the std's Lid uncovered, which lets a liquid boil away. */
static bool uncovered_lid(sema *s, const ozni_step_record *r) {
  for (uint32_t k = 0; k < r->nargs; k++) {
    ozni_index type = field_type_node(s, r->afile, r->args[k].param), range;
    if (r->args[k].kind == V_ENUM && type != 0 &&
        std_enum(s, r->afile, ozni_sema_base_type(s, r->afile, type, &range), ITEM_OWNER(Lid, uncovered)) &&
        str_is(S(s, r->args[k].name), ITEM_OF(Lid, uncovered))) {
      return true;
    }
  }
  return false;
}

static void keep_estimate(sema *s, const ozni_step_record *r, const ozni_est_until *e) {
  if (s->settled->estimated_steps == nullptr) {
    s->settled->estimated_steps = ozni_table_new(s->c->arena, sizeof(ozni_est_step));
  }
  ozni_est_step step = {r->irn, r->rslot, e->range};
  if (s->settled->estimated_steps == nullptr || !ozni_table_push(s->settled->estimated_steps, &step, nullptr)) {
    s->c->oom = true;
  }
}

static const ozni_est_step *estimated_step(const sema *s, ozni_index irn) {
  for (ozni_index k = 0; s->settled->estimated_steps != nullptr && k < ozni_table_count(s->settled->estimated_steps);
       k++) {
    const ozni_est_step *e = ozni_table_get(s->settled->estimated_steps, k);
    if (e->irn == irn) {
      return e;
    }
  }
  return nullptr;
}

/* Whether the check left the time of the node, or of its variant, to the estimate of its until: target: a slot of the
   time that waits for the target and that the definition's takes does not give. */
static bool left_to_estimate(const sema *s, ozni_index irn, uint32_t variant) {
  for (ozni_index k = 0; s->irb.time_slots != nullptr && k < ozni_table_count(s->irb.time_slots); k++) {
    const ir_slot *t = ozni_table_get(s->irb.time_slots, k);
    if (t->node == irn - 1 && t->variant == variant && t->pending && !t->timed) {
      return true;
    }
  }
  return false;
}

bool ozni_estimate_step_time(const sema *s, ozni_index irn, uint32_t variant, ozni_rat *lo, ozni_rat *hi) {
  const ozni_ir_node *node = ozni_table_get(s->irb.graph.nodes, irn - 1);
  const ozni_ir_variant *var = variant != NONE ? ozni_table_get(s->irb.graph.variants, variant) : nullptr;
  const ozni_est_step *e = estimated_step(s, irn);
  bool estimated = e != nullptr && left_to_estimate(s, irn, variant);
  *lo = estimated ? e->range.lo : var != nullptr ? var->time_lo : node->time_lo;
  *hi = estimated ? e->range.hi : var != nullptr ? var->time_hi : node->time_hi;
  return e != nullptr || !node->time_unknown;
}

bool ozni_estimate_slot(const sema *s, uint32_t slot) {
  for (ozni_index k = s->settled->entry_steps;
       s->settled->estimated_steps != nullptr && k < ozni_table_count(s->settled->estimated_steps); k++) {
    if (((const ozni_est_step *)ozni_table_get(s->settled->estimated_steps, k))->rslot == slot) {
      return true;
    }
  }
  return false;
}

/* The food an until: target is read on: the first food argument, or the one the output is made from when the
   action joins its inputs. */
static const food *until_input(sema *s, const ozni_step_record *r) {
  const food *in = nullptr;
  for (uint32_t k = 0; k < r->nargs; k++) {
    in = in == nullptr && r->args[k].kind == V_FOOD ? r->args[k].food : in;
  }
  return r->heated != UINT32_MAX && field_on(s, r->afile, r->anode, OZNI_F_action_joins) ? r->args[r->heated].food
                                                                                          : in;
}

static void estimate_until(sema *s, const ozni_step_record *r, ozni_est_result *res) {
  const food *in = r->until != 0 && r->has_time ? until_input(s, r) : nullptr;
  if (in == nullptr) {
    return;
  }
  ozni_est_until e = {.first = UINT32_MAX};
  if (s->c->est.on) {
    uint32_t n = in->comps != nullptr ? ozni_table_count(in->comps) : 1;
    ozni_est_part *parts = parts_of(s, in, n);
    if (parts == nullptr) {
      return;
    }
    ozni_estimate_until(s, s->c, s->pr, r->action, r->until, heat_argument(s, r), parts, n, &e);
  }
  res->estimated = !r->timed && e.found && s->c->est.on && !r->record;
  if (res->estimated) {
    ozni_str args[3];
    uint16_t nargs = ozni_estimate_used(s->c, &e, S(s, r->action), args);
    emit(s, r, OZNI_D_ASM_estimatedDuration, args, nargs);
    keep_estimate(s, r, &e);
  }
}

/* EST001: for each list the step combined, a heated leaf added with a raw one that takes longer. */
static void estimate_order(sema *s, const ozni_step_record *r) {
  if (ozni_sema_ordered_output_arg(s, r->afile, r->anode, named(s, LANG(doneness))) == nullptr) {
    return;
  }
  for (uint32_t k = 0; k < r->nargs; k++) {
    const ozni_step_arg *a = &r->args[k];
    uint32_t m = 0;
    for (uint32_t i = 0; a->items != nullptr && i < a->nitems; i++) {
      m += a->items[i] != nullptr ? leaves(a->items[i]) : 0;
    }
    ozni_est_part *parts = a->items != nullptr ? ozni_arena_alloc(s->c->arena, (m + 1) * sizeof *parts) : nullptr;
    ozni_index *types = parts != nullptr ? ozni_arena_alloc(s->c->arena, (m + 1) * sizeof *types) : nullptr;
    if (types == nullptr) {
      s->c->oom = s->c->oom || a->items != nullptr;
      continue;
    }
    uint32_t j = 0;
    for (uint32_t i = 0; i < a->nitems; i++) {
      for (uint32_t l = 0; a->items[i] != nullptr && l < leaves(a->items[i]); l++) {
        parts[j] = part_of(s, leaf(a->items[i], l));
        types[j++] = leaf(a->items[i], l)->type;
      }
    }
    ozni_est_order order;
    ozni_estimate_order(s, s->c, s->pr, r->action, named(s, LANG_OF(doneness, done)), parts, m, &order);
    if (!order.found) {
      continue;
    }
    ozni_str args[2] = {S(s, types[order.heated]), S(s, types[order.raw])};
    if (emit(s, r, OZNI_D_EST_unevenAddition, args, 2)) {
      ozni_estimates_note(s->c, &order.used);
    }
  }
}

/* The leaves of a step's food with the value of doneness the step raises each to as its stage (0 where it raises
   none), or nullptr when the step changes the number of its leaves or raises none. */
static ozni_est_part *raised_parts(sema *s, const ozni_step_record *r, const food *in, ozni_index **types) {
  const food *out = r->out;
  if (leaves(in) != leaves(out) || composite(in) != composite(out)) {
    return nullptr;
  }
  uint32_t n = leaves(in);
  ozni_est_part *parts = parts_of(s, in, n);
  *types = ozni_arena_alloc(s->c->arena, (n + 1) * sizeof **types);
  if (parts == nullptr || *types == nullptr) {
    s->c->oom = true;
    return nullptr;
  }
  bool any = false;
  for (uint32_t i = 0; i < n; i++) {
    const food *before = leaf(in, i), *after = leaf(out, i);
    (*types)[i] = before->type;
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
  return any ? parts : nullptr;
}

/* EST013: a written time shorter than the time a leaf whose doneness the step raises needs. */
static void estimate_written(sema *s, const ozni_step_record *r, const ozni_est_part *parts, const ozni_index *types,
                             uint32_t n, ozni_ival time) {
  ozni_est_written w;
  ozni_estimate_written(s, s->c, s->pr, r->action, parts, n, time, &w);
  if (!w.found) {
    return;
  }
  ozni_str args[4] = {S(s, r->action), S(s, types[w.leaf]), ozni_estimate_seconds(s->c, time),
                      ozni_estimate_seconds(s->c, w.range)};
  if (emit(s, r, OZNI_D_EST_shortHeating, args, 4)) {
    ozni_estimates_note(s->c, &w.used);
  }
}

/* EST016: a leaf whose doneness a step with a written time raises to a value the estimates give no time for. Two
   leaves of one type and value say the same at the same place, and ozni_sema_report_once keeps one. */
static void estimate_not_judged(sema *s, const ozni_step_record *r, const ozni_est_part *parts,
                                const ozni_index *types, uint32_t n) {
  for (uint32_t i = 0; i < n; i++) {
    if (parts[i].stage == 0 || ozni_estimate_heating_known(s, s->c, s->pr, r->action, &parts[i])) {
      continue;
    }
    ozni_str args[3] = {S(s, r->action), S(s, types[i]), S(s, parts[i].stage)};
    emit(s, r, OZNI_D_EST_heatingNotJudged, args, 3);
  }
}

/* EST015: an uncovered step whose written time boils its liquid away. */
static void estimate_evaporation(sema *s, const ozni_step_record *r, const food *in, ozni_ival time) {
  uint32_t n = leaves(in);
  ozni_est_part *parts = parts_of(s, in, n);
  if (parts == nullptr) {
    return;
  }
  ozni_est_evaporation e;
  ozni_estimate_evaporation(s, s->c, s->pr, heat_argument(s, r), parts, n, time, &e);
  if (!e.found) {
    return;
  }
  ozni_str args[3] = {S(s, r->action), ozni_estimate_seconds(s->c, time), ozni_estimate_minutes(s->c, e.range)};
  if (emit(s, r, OZNI_D_EST_liquidBoilsAway, args, 3)) {
    ozni_estimates_note(s->c, &e.used);
  }
}

/* The chain of waits on a food: a waiting step adds its time to the wait of the step that made its food, if that
   step waited too; a wait of a hazardous food is judged at the last step of its chain. */
static void chain_wait(sema *s, const ozni_step_record *r, uint32_t at) {
  const food *in = r->kind == OZNI_RECORD_STEP && r->heated != UINT32_MAX ? r->args[r->heated].food : nullptr;
  if (in == nullptr || r->out == nullptr || !field_on(s, r->afile, r->anode, OZNI_F_action_waits)) {
    return;
  }
  ozni_est_result *res = result_of(s, at);
  ozni_est_result *made = in->made_by != 0 && in->made_by - 1 < at ? result_of(s, in->made_by - 1) : nullptr;
  bool known = r->ntimes > 0;
  res->waited = known ? r->times[0] : (ozni_ival){0};
  res->waiting =
      known && (made == nullptr || !made->waiting || ozni_ival_add(made->waited, res->waited, &res->waited) == OZNI_OK);
  if (!res->waiting) {
    return;
  }
  if (made != nullptr && made->hazard) {
    made->continued = true;
  }
  ozni_index hazard = named(s, LANG(Hazard));
  for (uint32_t i = 0; s->c->est.on && !res->hazard && i < leaves(r->out); i++) {
    res->hazard = ozni_sema_food_has(s, leaf(r->out, i), hazard);
    res->type = leaf(r->out, i)->type;
  }
}

/* EST014: the wait of a hazardous food longer than the limit. */
static void estimate_wait(sema *s, const ozni_step_record *r, const ozni_est_result *res) {
  ozni_est_wait w;
  if (!res->hazard || res->continued || !ozni_estimate_wait(s, s->c, s->pr, res->waited, &w)) {
    return;
  }
  ozni_str args[3] = {S(s, res->type), ozni_estimate_seconds(s->c, res->waited), ozni_estimate_seconds(s->c, w.limit)};
  if (emit(s, r, OZNI_D_EST_hazardWait, args, 3)) {
    ozni_estimates_note(s->c, &w.used);
  }
}

static void estimate_step(sema *s, const ozni_step_record *r, ozni_est_result *res) {
  if (s->c->est.on) {
    estimate_order(s, r);
  }
  estimate_until(s, r, res);
  const food *in = r->heated != UINT32_MAX ? r->args[r->heated].food : nullptr;
  if (!s->c->est.on || in == nullptr || r->out == nullptr) {
    return;
  }
  bool uncovered = uncovered_lid(s, r);
  ozni_index *types = nullptr;
  ozni_est_part *raised = r->ntimes > 0 ? raised_parts(s, r, in, &types) : nullptr;
  for (uint32_t k = 0; k < r->ntimes; k++) {
    if (raised != nullptr) {
      estimate_written(s, r, raised, types, leaves(in), r->times[k]);
    }
    if (uncovered) {
      estimate_evaporation(s, r, in, r->times[k]);
      uncovered = false;
    }
  }
  if (raised != nullptr) {
    estimate_not_judged(s, r, raised, types, leaves(in));
  }
  estimate_wait(s, r, res);
}

/* A plated mixture's liquid: whether its runny leaves may or must flow over its solid ones. */
static void estimate_flow(sema *s, const ozni_step_record *r, ozni_est_result *res) {
  uint32_t n = leaves(r->plated);
  ozni_est_volume *parts = ozni_arena_alloc(s->c->arena, (n + 1) * sizeof *parts);
  if (parts == nullptr) {
    s->c->oom = true;
    return;
  }
  for (uint32_t k = 0; k < n; k++) {
    ozni_qty q = {0};
    bool known = ozni_sema_to_volume(s, leaf(r->plated, k), &q, nullptr);
    parts[k] = (ozni_est_volume){q.v, known, ozni_sema_runny(s, leaf(r->plated, k))};
  }
  res->flow = ozni_estimate_flow(parts, n);
}

/* EST002: a mixture whose liquid flows, plated on a vessel that does not hold a liquid. */
static void estimate_liquid(sema *s, const ozni_step_record *r) {
  const ozni_est_result *f = result_of(s, r->flow);
  if (f->flow == OZNI_EST_FLOW_NONE) {
    return;
  }
  ozni_str args[2] = {src_text(s, r->file, r->at), S(s, r->vessel)};
  ozni_index from = ozni_table_count(s->c->diags);
  if (emit(s, r, OZNI_D_EST_liquidOnDryVessel, args, 2) && f->flow == OZNI_EST_FLOW_MAY) {
    ((ozni_diag *)ozni_table_at(s->c->diags, from))->lowered = true;
  }
}

void ozni_sema_estimate_stage(sema *s) {
  uint32_t count = s->asks.step_records != nullptr ? ozni_table_count(s->asks.step_records) : 0;
  s->settled->entry_steps = s->settled->estimated_steps != nullptr ? ozni_table_count(s->settled->estimated_steps) : 0;
  if (s->settled->results == nullptr) {
    s->settled->results = ozni_table_new(s->c->arena, sizeof(ozni_est_result));
  }
  for (uint32_t i = s->settled->results != nullptr ? ozni_table_count(s->settled->results) : 0;
       s->settled->results != nullptr && i < count; i++) {
    if (!ozni_table_push(s->settled->results, &(ozni_est_result){0}, nullptr)) {
      break;
    }
  }
  // A record whose result cannot be kept is not judged, here or at a later entry.
  uint32_t kept = s->settled->results != nullptr ? ozni_table_count(s->settled->results) : 0;
  uint32_t judged = kept < count ? kept : count;
  s->c->oom = s->c->oom || judged < count;
  for (uint32_t i = s->settled->est_done; i < judged; i++) {
    chain_wait(s, ozni_table_get(s->asks.step_records, i), i);
  }
  sema_site was = {s->eval.mod, s->eval.file, s->eval.trail, s->eval.quiet};
  for (; s->settled->est_done < judged; s->settled->est_done++) {
    const ozni_step_record *r = ozni_table_get(s->asks.step_records, s->settled->est_done);
    ozni_sema_site_enter(s, (sema_site){r->mod, r->scope, was.trail, was.quiet});
    if (r->kind == OZNI_RECORD_STEP) {
      estimate_step(s, r, result_of(s, s->settled->est_done));
    } else if (r->kind == OZNI_RECORD_FLOW && s->c->est.on) {
      estimate_flow(s, r, result_of(s, s->settled->est_done));
    } else if (r->kind == OZNI_RECORD_PLACEMENT && s->c->est.on) {
      estimate_liquid(s, r);
    }
  }
  ozni_sema_site_leave(s, was);
  s->settled->est_done = count;
}
