/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include "defcheck.h"
#include "estimate.h"
#include "sema_int.h"

static bool emit(sema *s, const ozni_est_request *r, ozni_diag_id id, const ozni_str *args, uint16_t nargs) {
  uint32_t quiet = s->quiet;
  ozni_index trail = s->trail, from = ozni_table_count(s->c->diags);
  s->quiet = r->quiet ? 1 : 0;
  s->trail = r->trail;
  diag_node(s, id, r->file, r->at, args, nargs);
  s->quiet = quiet;
  s->trail = trail;
  return ozni_table_count(s->c->diags) > from;
}

static void place_time(sema *s, const ozni_est_request *r, const ozni_est_until *e) {
  ozni_ir_node *node = ozni_table_at(s->ir.nodes, r->irn - 1);
  node->time_unknown = !r->estimated && r->unstated;
  for (ozni_index k = 0; s->time_slots != nullptr && k < ozni_table_count(s->time_slots); k++) {
    ir_slot *t = ozni_table_at(s->time_slots, k);
    if (t->node != r->irn - 1 || !t->pending) {
      continue;
    }
    t->unknown = node->time_unknown;
    if (!r->estimated || t->timed) {
      continue;
    }
    if (t->variant != NONE) {
      ozni_ir_variant *v = ozni_table_at(s->ir.variants, t->variant);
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
  if (s->estimated_steps == nullptr) {
    s->estimated_steps = ozni_table_new(s->c->arena, sizeof(ozni_index));
  }
  if (s->estimated_steps == nullptr || !ozni_table_push(s->estimated_steps, &r->irn, nullptr)) {
    s->c->oom = true;
  }
}

static void estimate_until(sema *s, ozni_est_request *r) {
  ozni_est_until e;
  ozni_estimate_until(s, s->c, s->pr, r->action, r->stage, r->parts, r->n, &e);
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
    ((rslot *)ozni_table_at(s->rslots, r->rslot))->origin = RO_ESTIMATE;
  }
}

static void estimate_order(sema *s, ozni_est_request *r) {
  ozni_est_order order;
  ozni_estimate_order(s, s->c, s->pr, r->leaves, r->n, &order);
  r->found = order.found;
  if (order.found) {
    ozni_estimates_note(s->c, &order.used);
    ozni_str args[2] = {S(s, r->types[order.heated]), S(s, r->types[order.raw])};
    emit(s, r, OZNI_D_EST_unevenAddition, args, 2);
  }
}

static void estimate_liquid(sema *s, const ozni_est_request *r) {
  const ozni_est_request *f = ozni_table_get(s->est_requests, r->flow);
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
  ozni_index mod = s->mod, file = s->file;
  for (; s->est_requests != nullptr && s->est_done < ozni_table_count(s->est_requests); s->est_done++) {
    ozni_est_request *r = ozni_table_at(s->est_requests, s->est_done);
    s->mod = r->mod;
    s->file = r->scope;
    if (r->kind == OZNI_EST_UNTIL) {
      estimate_until(s, r);
    } else if (r->kind == OZNI_EST_ORDER) {
      estimate_order(s, r);
    } else if (r->kind == OZNI_EST_FLOW) {
      ozni_est_flow flow = ozni_estimate_flow(r->volumes, r->n);
      r->found = flow != OZNI_EST_FLOW_NONE;
      r->lowered = flow == OZNI_EST_FLOW_MAY;
    } else {
      estimate_liquid(s, r);
    }
  }
  s->mod = mod;
  s->file = file;
}

void ozni_estimate_check_heating(checker *k, ozni_index at, const char *owner) {
  decl_ref levels;
  bool known = ozni_defcheck_find_decl(k, k->mod, ozni_defcheck_intern(k, LANG(doneness)), &levels) &&
               ozni_project_node(k->pr, levels.file, levels.node)->kind == OZNI_N_Axis;
  for (ozni_index c = ozni_project_node(k->pr, k->file, at)->first; c != 0;
       c = ozni_project_node(k->pr, k->file, c)->next) {
    const ozni_node *n = ozni_project_node(k->pr, k->file, c);
    ozni_str name = ozni_intern_get(k->pr->c->names, n->text);
    decl_ref named;
    if (n->kind != OZNI_N_Section) {
      ozni_defcheck_unknown_field(k, owner, n, name);
      continue;
    }
    if (!ozni_defcheck_find_decl(k, k->mod, n->text, &named) ||
        ozni_project_node(k->pr, named.file, named.node)->kind != OZNI_N_Action) {
      ozni_resolve_undefined(&k->r, n->text, n->span.start, n->span.start + name.len);
    }
    ozni_defcheck_members(k, c, owner, known ? &levels : nullptr);
  }
}
