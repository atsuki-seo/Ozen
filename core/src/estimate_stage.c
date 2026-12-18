/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include "estimate.h"
#include "sema_int.h"

static bool emit(sema *s, const ozni_est_request *r, ozni_diag_id id, const ozni_str *args, uint16_t nargs) {
  ozni_index from = ozni_table_count(s->c->diags);
  sema_site was = ozni_sema_site_enter(s, (sema_site){s->eval.mod, s->eval.file, r->trail, r->quiet ? 1 : 0});
  diag_node(s, id, r->file, r->at, args, nargs);
  ozni_sema_site_leave(s, was);
  return ozni_table_count(s->c->diags) > from;
}

static void place_time(sema *s, const ozni_est_request *r, const ozni_est_until *e) {
  ozni_ir_node *node = ozni_table_at(s->irb.graph.nodes, r->irn - 1);
  node->time_unknown = !r->estimated && r->unstated;
  for (ozni_index k = 0; s->irb.time_slots != nullptr && k < ozni_table_count(s->irb.time_slots); k++) {
    ir_slot *t = ozni_table_at(s->irb.time_slots, k);
    if (t->node != r->irn - 1 || !t->pending) {
      continue;
    }
    t->unknown = node->time_unknown;
    if (!r->estimated || t->timed) {
      continue;
    }
    if (t->variant != NONE) {
      ozni_ir_variant *v = ozni_table_at(s->irb.graph.variants, t->variant);
      v->time_lo = e->range.lo;
      v->time_hi = e->range.hi;
    } else {
      node->time_lo = e->range.lo;
      node->time_hi = e->range.hi;
    }
  }
  if (!r->estimated) {
    return;
  }
  if (s->settled->estimated_steps == nullptr) {
    s->settled->estimated_steps = ozni_table_new(s->c->arena, sizeof(ozni_index));
  }
  if (s->settled->estimated_steps == nullptr || !ozni_table_push(s->settled->estimated_steps, &r->irn, nullptr)) {
    s->c->oom = true;
  }
}

static void estimate_until(sema *s, ozni_est_request *r) {
  ozni_est_until e;
  ozni_estimate_until(s, s->c, s->pr, r->action, r->stage, r->heat, r->parts, r->n, &e);
  r->found = e.found;
  r->first = e.first;
  r->estimated = !r->timed && e.found && s->c->est.on && !r->record;
  if (r->estimated) {
    ozni_str args[3];
    uint16_t nargs = ozni_estimate_used(s->c, &e, S(s, r->action), args);
    emit(s, r, OZNI_D_ASM_estimatedDuration, args, nargs);
  }
  if (!r->timed && r->irn != 0) {
    place_time(s, r, &e);
  }
  if (r->estimated && r->rslot != UINT32_MAX) {
    ((rslot *)ozni_table_at(s->recs.rslots, r->rslot))->origin = RO_ESTIMATE;
  }
}

static void estimate_order(sema *s, ozni_est_request *r) {
  ozni_est_order order;
  ozni_estimate_order(s, s->c, s->pr, r->action, r->stage, r->parts, r->n, &order);
  r->found = order.found;
  if (!order.found) {
    return;
  }
  ozni_str args[2] = {S(s, r->types[order.heated]), S(s, r->types[order.raw])};
  if (emit(s, r, OZNI_D_EST_unevenAddition, args, 2)) {
    ozni_estimates_note(s->c, &order.used);
  }
}

static void estimate_written(sema *s, ozni_est_request *r) {
  ozni_est_written w;
  ozni_estimate_written(s, s->c, s->pr, r->action, r->parts, r->n, r->time, &w);
  r->found = w.found;
  if (!w.found) {
    return;
  }
  ozni_str args[4] = {S(s, r->action), S(s, r->types[w.leaf]), ozni_estimate_seconds(s->c, r->time),
                      ozni_estimate_seconds(s->c, w.range)};
  if (emit(s, r, OZNI_D_EST_shortHeating, args, 4)) {
    ozni_estimates_note(s->c, &w.used);
  }
}

static void estimate_wait(sema *s, ozni_est_request *r) {
  ozni_est_wait w;
  r->found = !r->continued && ozni_estimate_wait(s, s->c, s->pr, r->time, &w);
  if (!r->found) {
    return;
  }
  ozni_str args[3] = {S(s, r->types[0]), ozni_estimate_seconds(s->c, r->time), ozni_estimate_seconds(s->c, w.limit)};
  if (emit(s, r, OZNI_D_EST_hazardWait, args, 3)) {
    ozni_estimates_note(s->c, &w.used);
  }
}

static void estimate_evaporation(sema *s, ozni_est_request *r) {
  ozni_est_evaporation e;
  ozni_estimate_evaporation(s, s->c, s->pr, r->heat, r->parts, r->n, r->time, &e);
  r->found = e.found;
  if (!e.found) {
    return;
  }
  ozni_str args[3] = {S(s, r->action), ozni_estimate_seconds(s->c, r->time), ozni_estimate_minutes(s->c, e.range)};
  if (emit(s, r, OZNI_D_EST_liquidBoilsAway, args, 3)) {
    ozni_estimates_note(s->c, &e.used);
  }
}

static void estimate_liquid(sema *s, const ozni_est_request *r) {
  const ozni_est_request *f = ozni_table_get(s->asks.est_requests, r->flow);
  if (!f->found) {
    return;
  }
  ozni_str args[2] = {src_text(s, r->file, r->at), S(s, r->vessel)};
  ozni_index from = ozni_table_count(s->c->diags);
  if (emit(s, r, OZNI_D_EST_liquidOnDryVessel, args, 2) && f->lowered) {
    ((ozni_diag *)ozni_table_at(s->c->diags, from))->lowered = true;
  }
}

void ozni_sema_estimate_stage(sema *s) {
  sema_site was = {s->eval.mod, s->eval.file, s->eval.trail, s->eval.quiet};
  for (; s->asks.est_requests != nullptr && s->settled->est_done < ozni_table_count(s->asks.est_requests);
       s->settled->est_done++) {
    ozni_est_request *r = ozni_table_at(s->asks.est_requests, s->settled->est_done);
    ozni_sema_site_enter(s, (sema_site){r->mod, r->scope, was.trail, was.quiet});
    if (r->kind == OZNI_EST_UNTIL) {
      estimate_until(s, r);
    } else if (r->kind == OZNI_EST_ORDER) {
      estimate_order(s, r);
    } else if (r->kind == OZNI_EST_FLOW) {
      ozni_est_flow flow = ozni_estimate_flow(r->volumes, r->n);
      r->found = flow != OZNI_EST_FLOW_NONE;
      r->lowered = flow == OZNI_EST_FLOW_MAY;
    } else if (r->kind == OZNI_EST_WRITTEN) {
      estimate_written(s, r);
    } else if (r->kind == OZNI_EST_WAIT) {
      estimate_wait(s, r);
    } else if (r->kind == OZNI_EST_EVAPORATION) {
      estimate_evaporation(s, r);
    } else {
      estimate_liquid(s, r);
    }
  }
  ozni_sema_site_leave(s, was);
}
