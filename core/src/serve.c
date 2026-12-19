/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include "keys.h"
#include "sema_int.h"

static void put_serve_header(sema *s, const ozni_node *serve) {
  ozni_buf *b = &s->narration;
  ozni_buf_puts(b, "  serve ");
  ozni_str name = S(s, serve->text);
  ozni_buf_put(b, name.p, name.len);
  for (ozni_index c = serve->first; c != 0; c = nd(s, s->eval.file, c)->next) {
    const ozni_node *cn = nd(s, s->eval.file, c);
    if (cn->kind != OZNI_N_After) {
      continue;
    }
    ozni_buf_puts(b, " after ");
    ozni_str prev = S(s, cn->text);
    ozni_buf_put(b, prev.p, prev.len);
    ozni_qty gap;
    if (cn->first != 0 && ozni_sema_qty_of(s, s->eval.mod, s->eval.file, cn->first, &gap, true)) {
      ozni_buf_puts(b, " + ");
      ozni_sema_put_qty(s, b, gap);
    }
  }
  ozni_buf_puts(b, "\n");
}

static void plate_annotations(sema *s, const ozni_node *plate) {
  for (ozni_index c = plate->first; c != 0; c = nd(s, s->eval.file, c)->next) {
    const ozni_node *cn = nd(s, s->eval.file, c);
    ozni_index pf, pnode;
    if (cn->kind != OZNI_N_Annotation || !ozni_sema_find_def(s, cn->text, &pf, &pnode) ||
        nd(s, pf, pnode)->kind != OZNI_N_Property) {
      continue;
    }
    const ozni_node *body = nd(s, pf, pnode)->first != 0 ? nd(s, pf, nd(s, pf, pnode)->first) : nullptr;
    if (body == nullptr || body->kind != OZNI_N_Call) {
      continue;
    }
  }
}

uint8_t ozni_sema_annotation_timing(sema *s, ozni_index file, ozni_index annotation, ozni_rat *limit, ozni_index *on) {
  const ozni_node *an = nd(s, file, annotation);
  if (an->kind == OZNI_N_Annotation) {
    ozni_str name = S(s, an->text);
    ozni_index af = file, first = an->first, pf, pn;
    bool direct = str_is(name, "chilled") || str_is(name, "frozen") || str_is(name, "serveWithin") ||
                  str_is(name, "keepWarm");
    const ozni_node *made = !direct && ozni_sema_find_from(s, file, an->text, &pf, &pn) &&
                                    nd(s, pf, pn)->kind == OZNI_N_Property && nd(s, pf, pn)->first != 0
                                ? nd(s, pf, nd(s, pf, pn)->first)
                                : nullptr;
    if (made != nullptr && made->kind == OZNI_N_Call && made->first != 0) {
      name = S(s, nd(s, pf, made->first)->text);
      af = pf;
      first = nd(s, pf, made->first)->next;
      while (first != 0 && nd(s, af, first)->kind == OZNI_N_CallArgs) {
        first = nd(s, af, first)->first;
      }
    }
    ozni_qty q;
    if (str_is(name, "chilled")) {
      return TIMING_CHILLED;
    }
    if (str_is(name, "frozen")) {
      return TIMING_FROZEN;
    }
    if (str_is(name, "serveWithin") && first != 0 &&
        ozni_sema_qty_of(s, ozni_sema_mod_at_node(s, af, first), af, first, &q, false)) {
      *limit = q.v.hi;
      return TIMING_WITHIN;
    }
    if (str_is(name, "keepWarm")) {
      *limit = ozni_rat_int(0);
      for (ozni_index a = first; a != 0; a = nd(s, af, a)->next) {
        const ozni_node *na = nd(s, af, a);
        if (!ozni_key_first(s->pr, af, first, a)) {
          continue;
        }
        if (na->kind == OZNI_N_NamedArg && na->first != 0 && str_is(S(s, na->text), "on")) {
          *on = nd(s, af, na->first)->text;
        } else if (na->kind == OZNI_N_NamedArg && na->first != 0 && str_is(S(s, na->text), "max") &&
                   ozni_sema_qty_of(s, ozni_sema_mod_at_node(s, af, na->first), af, na->first, &q, false)) {
          *limit = q.v.hi;
        }
      }
      return TIMING_WARM;
    }
  }
  return TIMING_NONE;
}

uint8_t ozni_sema_timing_of(sema *s, ozni_index file, ozni_index holder, ozni_rat *limit, ozni_index *on) {
  for (ozni_index c = nd(s, file, holder)->first; c != 0; c = nd(s, file, c)->next) {
    uint8_t timing = ozni_sema_annotation_timing(s, file, c, limit, on);
    if (timing != TIMING_NONE) {
      return timing;
    }
  }
  return TIMING_NONE;
}

static bool options_servings(sema *s, ozni_qty *q, count_at *at) {
  ozni_index sf = s->config.ofile, name = ozni_sema_intern(s, "servings", 8);
  ozni_index sv = s->config.onode != 0 ? ozni_sema_options_value(s, name, &sf) : 0;
  *at = (count_at){.file = sf, .node = sv, .field = name};
  return sv != 0 && ozni_sema_value_qty(s, sf, sv, q);
}

static bool node_in_block(const sema *s, ozni_index file, ozni_index block, const ozni_node *n) {
  const ozni_node *b = block != 0 ? nd(s, file, block) : nullptr;
  return b != nullptr && b->span.start <= n->span.start && n->span.end <= b->span.end;
}

static bool counts_things(sema *s, ozni_dimvec d) {
  int dim = dim_named(s, LANG(Count));
  ozni_dimvec pcs = {{0}};
  if (dim >= 0) {
    pcs.e[dim] = 1;
  }
  return ozni_sema_dimensionless(d) || (dim >= 0 && dims_equal(d, pcs));
}

bool ozni_sema_count(sema *s, ozni_qty amount, ozni_limit_id row, count_at at, uint32_t *out) {
  *out = 0;
  if (!amount.known || !counts_things(s, amount.d)) {
    return false;
  }
  if (amount.v.lo.den != 1 || amount.v.hi.den != 1) {
    if (at.node != 0) {
      const ozni_node *n = nd(s, at.file, at.node);
      ozni_str args[2] = {S(s, at.field), src_text(s, at.file, n)};
      bool flags = s->config.offile == s->config.ofile && node_in_block(s, at.file, s->config.oflags, n);
      if (at.file == s->config.ofile && (flags || node_in_block(s, at.file, s->config.onode, n))) {
        ozni_sema_diag_options(s, OZNI_D_TYP_wholeCount, n, args, 2);
      } else {
        ozni_index trail = s->eval.trail;
        s->eval.trail = at.own_trail ? at.trail : trail;
        diag_node(s, OZNI_D_TYP_wholeCount, at.file, n, args, 2);
        s->eval.trail = trail;
      }
    }
    return false;
  }
  if (ozni_rat_cmp(amount.v.hi, ozni_rat_int(ozni_limit_value(row))) > 0) {
    ozni_limit_hit(s->c, row);
    return false;
  }
  *out = amount.v.lo.num > 0 ? (uint32_t)amount.v.lo.num : 0;
  return true;
}

people_source ozni_sema_people(sema *s, ozni_qty *out, uint32_t *count) {
  value pv;
  uint32_t diners;
  people_source from = PEOPLE_STATED;
  ozni_qty q = {0};
  count_at at = {0};
  if (ozni_sema_lookup_local(s, ozni_sema_intern(s, "people", 6), &pv) && pv.kind == V_QTY && pv.q.known) {
    q = pv.q;
    at = s->eval.people_at;
  } else if (s->eval.servings.known) {
    q = s->eval.servings;
    at = s->eval.servings_at;
  } else if (!options_servings(s, &q, &at)) {
    from = ozni_sema_diners_list(s, &diners) != 0 ? PEOPLE_DINERS : PEOPLE_NONE;
    q = from == PEOPLE_DINERS ? ozni_sema_count_qty(diners) : (ozni_qty){0};
  }
  uint32_t n = 0;
  if (q.known && !ozni_sema_count(s, q, OZNI_LI_people, at, &n)) {
    q = (ozni_qty){0};
  }
  *out = q;
  if (count != nullptr) {
    *count = n != 0 ? n : from == PEOPLE_NONE || q.known ? 1 : 0;
  }
  return from;
}

static void vessel_names(sema *s, ozni_index file, ozni_index node, ozni_table *out, uint32_t depth) {
  const ozni_node *vn = nd(s, file, node);
  if (depth > OZNI_LV_typeDepth) {
    ozni_limit_hit(s->c, OZNI_LI_typeDepth);
    return;
  }
  if (vn->kind == OZNI_N_Name || vn->kind == OZNI_N_TypeRef) {
    ozni_index pf, pn;
    const ozni_node *body = ozni_sema_find_from(s, file, vn->text, &pf, &pn) &&
                                    nd(s, pf, pn)->kind == OZNI_N_Property && nd(s, pf, pn)->first != 0
                                ? nd(s, pf, nd(s, pf, pn)->first)
                                : nullptr;
    if (body != nullptr && body->kind == OZNI_N_Call && body->first != 0 &&
        str_is(S(s, nd(s, pf, body->first)->text), "vesselOrder")) {
      for (ozni_index a = nd(s, pf, body->first)->next; a != 0; a = nd(s, pf, a)->next) {
        vessel_names(s, pf, a, out, depth + 1);
      }
      return;
    }
    if (!ozni_table_push(out, &vn->text, nullptr)) {
      s->c->oom = true;
    }
    return;
  }
  for (ozni_index c = vn->kind == OZNI_N_NamedArg ? 0 : vn->first; c != 0; c = nd(s, file, c)->next) {
    vessel_names(s, file, c, out, depth + 1);
  }
}

static ozni_index name_at(const ozni_table *names, uint32_t i) { return *(const ozni_index *)ozni_table_get(names, i); }

static void allocate_vessels(sema *s, const ozni_node *pn, ozni_index on, const food *dish, plate_info *info) {
  ozni_table *names = ozni_table_new(s->c->arena, sizeof(ozni_index));
  if (names == nullptr) {
    s->c->oom = true;
    return;
  }
  if (on != 0) {
    for (ozni_index v = nd(s, s->eval.file, on)->first; v != 0; v = nd(s, s->eval.file, v)->next) {
      if (ozni_ref_allowed(s->pr, s->eval.mod, OZNI_REF_PLATE_ON, nd(s, s->eval.file, v)->text)) {
        vessel_names(s, s->eval.file, v, names, 0);
      }
    }
  } else if (dish != nullptr && dish->made_node != 0) {
    for (ozni_index c = nd(s, dish->made_file, dish->made_node)->first; c != 0;
         c = nd(s, dish->made_file, c)->next) {
      const ozni_node *an = nd(s, dish->made_file, c);
      for (ozni_index a = an->kind == OZNI_N_Annotation && str_is(S(s, an->text), "vessel") ? an->first : 0; a != 0;
           a = nd(s, dish->made_file, a)->next) {
        vessel_names(s, dish->made_file, a, names, 0);
      }
    }
  }
  uint32_t nn = ozni_table_count(names);
  bool any = false;
  for (ozni_index k = 0; s->config.kentries != nullptr && k < ozni_table_count(s->config.kentries); k++) {
    const kentry *e = ozni_table_get(s->config.kentries, k);
    any = any || nd(s, e->kfile, e->knode)->kind == OZNI_N_Vessel;
  }
  if (!any || nn == 0 || s->plates.vessel_used == nullptr) {
    return;
  }
  uint32_t need = 1, got = 0, have = 0;
  ozni_qty people;
  if (!str_is(S(s, pn->text), "shared")) {
    ozni_sema_people(s, &people, &need);
  }
  if (need == 0) {
    return;
  }
  info->first_unit = ozni_table_count(s->plates.plate_units);
  for (uint32_t i = 0; i < nn; i++) {
    uint32_t from_this = 0;
    for (ozni_index k = 0; k < ozni_table_count(s->config.kentries); k++) {
      const kentry *e = ozni_table_get(s->config.kentries, k);
      if (nd(s, e->kfile, e->knode)->kind != OZNI_N_Vessel || !ozni_sema_kind_is(s, e->kfile, e->knode, name_at(names, i), 0)) {
        continue;
      }
      uint32_t total = ozni_sema_entry_units(s, e);
      uint32_t *used = nullptr;
      for (ozni_index u = 0; u + 1 < ozni_table_count(s->plates.vessel_used); u += 2) {
        if (*(const uint32_t *)ozni_table_get(s->plates.vessel_used, u) == k) {
          used = ozni_table_at(s->plates.vessel_used, u + 1);
        }
      }
      if (used == nullptr) {
        uint32_t pair[2] = {k, 0};
        if (!ozni_table_push(s->plates.vessel_used, &pair[0], nullptr) ||
            !ozni_table_push(s->plates.vessel_used, &pair[1], nullptr)) {
          s->c->oom = true;
          return;
        }
        used = ozni_table_at(s->plates.vessel_used, ozni_table_count(s->plates.vessel_used) - 1);
      }
      bool seen = false;
      for (uint32_t j = 0; j < i; j++) {
        seen = seen || ozni_sema_kind_is(s, e->kfile, e->knode, name_at(names, j), 0);
      }
      if (seen) {
        continue;
      }
      have += total;
      while (got < need && *used < total) {
        plate_unit pu = {e->name, ++*used};
        if (!ozni_table_push(s->plates.plate_units, &pu, nullptr)) {
          s->c->oom = true;
        }
        got++;
        from_this++;
        info->nunits++;
      }
    }
    if (i > 0 && from_this > 0) {
      char num[OZNI_U64_DIGITS];
      ozni_str args[2] = {S(s, name_at(names, i)), {num, ozni_u64_digits(num, from_this)}};
      diag_node(s, OZNI_D_KIT_vesselSubstituted, s->eval.file, pn, args, 2);
    }
  }
  if (got < need) {
    ozni_buf b = {.a = s->c->allocator};
    for (uint32_t i = 0; i < nn; i++) {
      ozni_str nm = S(s, name_at(names, i));
      ozni_buf_puts(&b, i == 0 ? "" : " or ");
      ozni_buf_put(&b, nm.p, nm.len);
    }
    char need_txt[OZNI_U64_DIGITS], have_txt[OZNI_U64_DIGITS];
    uint32_t nl = ozni_u64_digits(need_txt, need), hl = ozni_u64_digits(have_txt, have);
    if (b.failed) {
      s->c->oom = true;
    } else {
      ozni_str args[3] = {{b.p != nullptr ? b.p : "", (uint32_t)b.len}, {need_txt, nl}, {have_txt, hl}};
      diag_node(s, OZNI_D_KIT_vesselShortage, s->eval.file, pn, args, 3);
    }
    ozni_buf_discard(&b);
  }
}

static void ir_main_wave(sema *s) {
  ozni_index pair[2] = {ozni_sema_intern(s, "main", 4), ++s->irb.wave_no};
  if (!ozni_table_push(s->irb.wave_names, pair, nullptr) || !ozni_table_push(s->irb.wave_names, pair + 1, nullptr)) {
    s->c->oom = true;
  }
  ozni_buf b = {.a = s->c->allocator};
  ozni_buf_putu(&b, s->irb.wave_no);
  ozni_ir_node node = {
      .kind = OZNI_IR_WAVE, .label = pair[0], .wave = s->irb.wave_no, .text = ozni_sema_ir_text(s, &b)};
  wave_info w = {ozni_sema_ir_add(s, node), ozni_rat_int(0)};
  if (s->plates.wave_infos != nullptr && !ozni_table_push(s->plates.wave_infos, &w, nullptr)) {
    s->c->oom = true;
  }
}

static void ir_wave(sema *s, const ozni_node *serve) {
  ozni_index pair[2] = {serve->text, ++s->irb.wave_no};
  if (!ozni_table_push(s->irb.wave_names, pair, nullptr) || !ozni_table_push(s->irb.wave_names, pair + 1, nullptr)) {
    s->c->oom = true;
  }
  ozni_buf b = {.a = s->c->allocator};
  ozni_buf_putu(&b, s->irb.wave_no);
  for (ozni_index c = serve->first; c != 0; c = nd(s, s->eval.file, c)->next) {
    const ozni_node *cn = nd(s, s->eval.file, c);
    if (cn->kind != OZNI_N_After) {
      continue;
    }
    uint32_t prev = 0;
    for (ozni_index k = 0; k + 1 < ozni_table_count(s->irb.wave_names); k += 2) {
      if (*(const ozni_index *)ozni_table_get(s->irb.wave_names, k) == cn->text) {
        prev = *(const ozni_index *)ozni_table_get(s->irb.wave_names, k + 1);
      }
    }
    ozni_buf_puts(&b, " after ");
    ozni_buf_putu(&b, prev);
    ozni_qty gap;
    if (cn->first != 0 && ozni_sema_qty_of(s, s->eval.mod, s->eval.file, cn->first, &gap, false)) {
      ozni_buf_puts(&b, " + ");
      ozni_sema_put_qty(s, &b, gap);
    }
  }
  ozni_ir_node node = {
      .kind = OZNI_IR_WAVE, .label = serve->text, .wave = s->irb.wave_no, .text = ozni_sema_ir_text(s, &b)};
  wave_info w = {ozni_sema_ir_add(s, node), ozni_rat_int(0)};
  for (ozni_index c = serve->first; c != 0; c = nd(s, s->eval.file, c)->next) {
    ozni_qty gap;
    if (nd(s, s->eval.file, c)->kind == OZNI_N_After && nd(s, s->eval.file, c)->first != 0 &&
        ozni_sema_qty_of(s, s->eval.mod, s->eval.file, nd(s, s->eval.file, c)->first, &gap, false)) {
      w.gap = gap.v.lo;
    }
  }
  if (s->plates.wave_infos != nullptr && !ozni_table_push(s->plates.wave_infos, &w, nullptr)) {
    s->c->oom = true;
  }
}

static void put_vessels(sema *s, ozni_buf *b, ozni_index file, ozni_index node);

typedef struct plating {
  food **plated;
  uint32_t *choices, *counts;
  ozni_index *items;
  uint8_t *served;
  uint32_t n, cap;
} plating;

static bool plating_room(sema *s, plating *pl) {
  if (pl->n < pl->cap) {
    return true;
  }
  uint32_t cap = pl->cap == 0 ? 8 : pl->cap * 2;
  plating more = {ozni_sema_array(s, cap, sizeof *more.plated), ozni_sema_array(s, cap, sizeof *more.choices),
                  ozni_sema_array(s, cap, sizeof *more.counts),  ozni_sema_array(s, cap, sizeof *more.items),
                  ozni_sema_array(s, cap, sizeof *more.served),  pl->n,
                  cap};
  if (more.plated == nullptr || more.choices == nullptr || more.counts == nullptr || more.items == nullptr ||
      more.served == nullptr) {
    return false;
  }
  for (uint32_t k = 0; k < pl->n; k++) {
    more.plated[k] = pl->plated[k];
    more.choices[k] = pl->choices[k];
    more.counts[k] = pl->counts[k];
    more.items[k] = pl->items[k];
    more.served[k] = pl->served[k];
  }
  *pl = more;
  return true;
}

static ozni_index ir_plate(sema *s, ozni_index label, ozni_index pidx, ozni_index on, ozni_index vessel,
                           food *const *items, const uint32_t *choices, const uint32_t *counts, uint32_t n) {
  ozni_ir_node node = {.kind = OZNI_IR_PLATE,
                       .label = label,
                       .wave = s->irb.wave_no,
                       .ninputs = n,
                       .first_input = ozni_table_count(s->irb.graph.inputs),
                       .first_req = ozni_table_count(s->irb.graph.reqs),
                       .file = s->eval.file,
                       .src = pidx};
  ozni_buf b = {.a = s->c->allocator};
  for (uint32_t k = 0; k < n; k++) {
    uint32_t among = choices != nullptr ? choices[k] : 0;
    ozni_buf_puts(&b, k == 0 ? " " : ", ");
    if (among != 0 && (k == 0 || choices[k - 1] != among)) {
      ozni_buf_puts(&b, "choice { ");
    }
    ozni_sema_ir_put_ref(s, &b, items[k]);
    ozni_ir_input *in = ozni_table_at(s->irb.graph.inputs, ozni_table_count(s->irb.graph.inputs) - 1);
    if (in != nullptr) {
      in->choice = among;
    }
    if (items[k]->made_node != 0 && in != nullptr) {
      in->dish = nd(s, items[k]->made_file, items[k]->made_node)->text;
      ozni_str dish = S(s, in->dish);
      ozni_buf_puts(&b, " dish=");
      ozni_buf_put(&b, dish.p, dish.len);
    }
    if (among != 0) {
      ozni_buf_puts(&b, ": ");
      ozni_buf_putu(&b, counts[k]);
      ozni_buf_puts(&b, k + 1 == n || choices[k + 1] != among ? " }" : "");
    }
  }
  bool first = true;
  for (ozni_index vs = on != 0 ? nd(s, s->eval.file, on)->first : 0; vs != 0; vs = nd(s, s->eval.file, vs)->next) {
    ozni_str vname = S(s, nd(s, s->eval.file, vs)->text);
    ozni_buf_puts(&b, first ? " on " : " or ");
    ozni_buf_put(&b, vname.p, vname.len);
    first = false;
  }
  if (on == 0 && vessel != 0) {
    ozni_buf_puts(&b, " on ");
    put_vessels(s, &b, s->eval.file, vessel);
  }
  ozni_index pf, pd;
  ozni_buf_puts(&b, " [");
  if (ozni_sema_find_def(s, named(s, LANG(plate)), &pf, &pd) && nd(s, pf, pd)->kind == OZNI_N_Action) {
    ozni_sema_ir_put_uses(s, &b, pf, pd, 0, 0, nullptr, nullptr, 0, NONE, &node.time_lo, &node.time_hi,
                          &node.unattended, &node.nreqs, &node.provisional, &(until_note){0});
  }
  ozni_buf_puts(&b, "]");
  node.text = ozni_sema_ir_text(s, &b);
  ozni_index irn = ozni_sema_ir_add(s, node);
  bool seen = false;
  for (ozni_index k = 0; s->recs.rslots != nullptr && k < ozni_table_count(s->recs.rslots); k++) {
    const rslot *r = ozni_table_get(s->recs.rslots, k);
    seen = seen || (r->slot == RS_STEP && r->file == s->eval.file && r->src == pidx);
  }
  if (!seen) {
    ozni_sema_rslot_add(
        s, (rslot){RS_STEP, RO_STATED, named(s, LANG(plate)), 0, ozni_sema_ir_number(s, irn), s->eval.file, pidx});
  }
  return irn;
}

uint32_t ozni_sema_held_allergens(sema *s, const value *v, ozni_index *kinds, uint32_t nk) {
  if (v->kind == V_FOOD && v->f != nullptr) {
    ozni_index own[OZNI_LV_allergens];
    uint32_t n = ozni_sema_food_allergens(s, v->f, own, OZNI_LV_allergens);
    for (uint32_t a = 0; a < n; a++) {
      bool seen = false;
      for (uint32_t b = 0; b < nk && !seen; b++) {
        seen = kinds[b] == own[a];
      }
      if (!seen && nk < OZNI_LV_allergens) {
        kinds[nk++] = own[a];
      }
    }
  }
  bool list = v->kind == V_LIST;
  for (ozni_index k = 0; (list || v->kind == V_TUPLE) && v->items != nullptr && k < ozni_table_count(v->items); k++) {
    const value *item = list ? &((const list_item *)ozni_table_get(v->items, k))->v : ozni_table_get(v->items, k);
    nk = ozni_sema_held_allergens(s, item, kinds, nk);
  }
  return nk;
}

static bool dish_vessel(const sema *s, const food *f) {
  for (ozni_index c = f->made_node != 0 ? nd(s, f->made_file, f->made_node)->first : 0; c != 0;
       c = nd(s, f->made_file, c)->next) {
    const ozni_node *an = nd(s, f->made_file, c);
    if (an->kind == OZNI_N_Annotation && str_is(S(s, an->text), "vessel") && an->first != 0) {
      return true;
    }
  }
  return false;
}

void ozni_sema_eval_serve(sema *s, const ozni_node *serve, vessel_hint *vh, need_note *needs) {
  ozni_index hold = named(s, LANG(HoldsLiquid));
  if (s->plates.vessel_used != nullptr) {
    ozni_table_truncate(s->plates.vessel_used, 0);
  }
  if (ozni_sema_narrating(s)) {
    put_serve_header(s, serve);
  }
  ir_wave(s, serve);
  for (ozni_index p = serve->first; p != 0; p = nd(s, s->eval.file, p)->next) {
    const ozni_node *pn = nd(s, s->eval.file, p);
    if (pn->kind != OZNI_N_Plate) {
      continue;
    }
    if (!ozni_sema_tick(s, s->eval.file, pn)) {
      return;
    }
    plate_annotations(s, pn);
    plating pl = {0};
    plate_info info = {.file = s->eval.file};
    ozni_buf line = {.a = s->c->allocator};
    ozni_buf_puts(&line, "    plate ");
    ozni_str pname = S(s, pn->text);
    ozni_buf_put(&line, pname.p, pname.len);
    bool first_item = true, bad = false;
    ozni_index on = 0;
    for (ozni_index c = pn->first; c != 0; c = nd(s, s->eval.file, c)->next) {
      if (nd(s, s->eval.file, c)->kind == OZNI_N_On) {
        on = c;
      }
    }
    bool vessel = on != 0;
    if (on != 0) {
      bool first_vessel = true;
      ozni_buf_puts(&line, " on");
      for (ozni_index vs = nd(s, s->eval.file, on)->first; vs != 0; vs = nd(s, s->eval.file, vs)->next) {
        ozni_buf_puts(&line, first_vessel ? " " : " or ");
        ozni_str vname = S(s, nd(s, s->eval.file, vs)->text);
        ozni_buf_put(&line, vname.p, vname.len);
        first_vessel = false;
      }
    }
    for (ozni_index c = pn->first; c != 0; c = nd(s, s->eval.file, c)->next) {
      const ozni_node *item = nd(s, s->eval.file, c);
      if (item->kind == OZNI_N_On || item->kind == OZNI_N_Annotation) {
        continue;
      }
      value v = ozni_sema_eval(s, c, vh, needs);
      ozni_buf_puts(&line, first_item ? " { " : ", ");
      first_item = false;
      if (v.kind == V_FOOD || v.kind == V_TUPLE || v.kind == V_CHOICE) {
        ozni_str r = S(s, v.ref);
        ozni_buf_put(&line, r.p, r.len);
      }
      bool each = v.kind == V_CHOICE && !str_is(S(s, pn->text), "shared");
      if (v.kind != V_FOOD && !each) {
        ozni_sema_plate_allergens(s, pn, item, &v);
        bad = bad || ozni_sema_failed(s, &v);
        if (!ozni_sema_one_fits(s, SORT_FOOD, c, &v)) {
          ozni_sema_mention(&v);
          bad = true;
        }
        continue;
      }
      bool reused = false;
      for (ozni_index m = 0; m < (each ? ozni_table_count(v.items) : 1); m++) {
        const chosen *member = each ? ozni_table_get(v.items, m) : nullptr;
        value one = each ? (value){.kind = V_FOOD, .f = member->f} : v;
        bool used = one.f->consumed;
        ozni_sema_consume(s, &one, s->eval.file, reused ? 0 : c);
        reused = reused || used;
        if (one.f->made_node == 0 || one.f->altered) {
          ozni_sema_check_cooked(s, one.f, c);
          ozni_sema_check_soil(s, one.f, c);
        }
        if (!each) {
          ozni_sema_plate_allergens(s, pn, item, &one);
        }
        vessel = vessel || dish_vessel(s, one.f);
        if (plating_room(s, &pl)) {
          pl.items[pl.n] = c;
          pl.choices[pl.n] = each ? v.choice : 0;
          pl.counts[pl.n] = each ? member->count : 0;
          pl.served[pl.n] = ozni_sema_dish_hold(s, one.f);
          pl.plated[pl.n++] = one.f;
        }
        ozni_sema_check_vessels(s, item, on, one.f, hold);
        ozni_sema_check_serve_temp(s, item, one.f);
        ozni_sema_check_serve_hold(s, p, c, one.f);
      }
    }
    if (!vessel && !bad) {
      diag_node(s, OZNI_D_KIT_vesselMissing, s->eval.file, pn, nullptr, 0);
    }
    food **plated = pl.plated;
    uint32_t nplated = pl.n;
    info.items = pl.items;
    info.served = pl.served;
    info.nitems = nplated;
    info.timing = ozni_sema_timing_of(s, s->eval.file, p, &info.limit, &info.on);
    if (info.timing == TIMING_NONE && nplated > 0 && plated[0]->made_node != 0) {
      info.timing = ozni_sema_timing_of(s, plated[0]->made_file, plated[0]->made_node, &info.limit, &info.on);
    }
    allocate_vessels(s, pn, on, nplated > 0 ? plated[0] : nullptr, &info);
    ozni_qty per = {0};
    if (!str_is(S(s, pn->text), "shared")) {
      ozni_sema_people(s, &per, nullptr);
    }
    for (uint32_t k = 0; k < nplated; k++) {
      ozni_sema_plate_capacities(s, nd(s, s->eval.file, info.items[k]), plated[k], on, &info, per);
    }
    info.irn = ir_plate(s, pn->text, p, on, 0, plated, pl.choices, pl.counts, nplated);
    if (s->plates.plate_infos != nullptr && !ozni_table_push(s->plates.plate_infos, &info, nullptr)) {
      s->c->oom = true;
    }
    ozni_buf_puts(&line, first_item ? "\n" : " }\n");
    if (line.failed) {
      s->c->oom = true;
    } else if (ozni_sema_narrating(s)) {
      ozni_buf_put(&s->narration, line.p, line.len);
    }
    ozni_buf_discard(&line);
  }
  s->eval.last = unknown();
}

static bool is_material(sema *s, ozni_index file, ozni_index type) {
  ozni_index range;
  const ozni_node *bn = nd(s, file, ozni_sema_base_type(s, file, type, &range));
  ozni_index df, dn;
  if (bn->kind != OZNI_N_TypeRef || ozni_sema_dim_index(s, bn->text) >= 0 ||
      !ozni_sema_find_from(s, file, bn->text, &df, &dn)) {
    return false;
  }
  ozni_node_kind k = nd(s, df, dn)->kind;
  return k == OZNI_N_Ingredient || k == OZNI_N_Alias || k == OZNI_N_Trait;
}

static void put_vessels(sema *s, ozni_buf *b, ozni_index file, ozni_index node) {
  const ozni_node *n = nd(s, file, node);
  if (n->kind == OZNI_N_Binary && n->first != 0) {
    put_vessels(s, b, file, n->first);
    ozni_buf_puts(b, " or ");
    put_vessels(s, b, file, nd(s, file, n->first)->next);
  } else {
    ozni_str v = S(s, n->text);
    ozni_buf_put(b, v.p, v.len);
  }
}

bool ozni_sema_has_serve(const sema *s, ozni_index file, const ozni_node *entry) {
  for (ozni_index c = entry->first; c != 0; c = nd(s, file, c)->next) {
    for (ozni_index st = nd(s, file, c)->kind == OZNI_N_Block ? nd(s, file, c)->first : 0; st != 0;
         st = nd(s, file, st)->next) {
      if (nd(s, file, st)->kind == OZNI_N_Serve) {
        return true;
      }
    }
  }
  return false;
}

void ozni_sema_wrap_plate(sema *s, ozni_index file, ozni_index entry) {
  ozni_index ann = 0;
  for (ozni_index c = nd(s, file, entry)->first; c != 0; c = nd(s, file, c)->next) {
    if (nd(s, file, c)->kind == OZNI_N_Annotation && str_is(S(s, nd(s, file, c)->text), "vessel") &&
        nd(s, file, c)->first != 0) {
      ann = c;
    }
  }
  if (ann == 0 || s->eval.last.kind != V_FOOD || s->eval.last.f == nullptr) {
    return;
  }
  if (s->plates.vessel_used != nullptr) {
    ozni_table_truncate(s->plates.vessel_used, 0);
  }
  ir_main_wave(s);
  food *plated[1] = {s->eval.last.f};
  food carrier = *s->eval.last.f;
  carrier.made_file = file;
  carrier.made_node = entry;
  plate_info info = {.file = file, .items = ozni_sema_array(s, 1, sizeof *info.items),
                     .served = ozni_sema_array(s, 1, sizeof *info.served), .nitems = 1};
  if (info.items == nullptr || info.served == nullptr) {
    return;
  }
  info.items[0] = ann;
  info.timing = ozni_sema_timing_of(s, file, entry, &info.limit, &info.on);
  allocate_vessels(s, nd(s, file, ann), 0, &carrier, &info);
  info.irn =
      ir_plate(s, ozni_sema_intern(s, "perPerson", 9), ann, 0, nd(s, file, ann)->first, plated, nullptr, nullptr, 1);
  if (s->plates.plate_infos != nullptr && !ozni_table_push(s->plates.plate_infos, &info, nullptr)) {
    s->c->oom = true;
  }
}

void ozni_sema_no_plating(sema *s, ozni_index file, const ozni_node *entry) {
  ozni_str arg = S(s, entry->text);
  uint32_t start, end;
  name_span(entry, arg, &start, &end);
  ozni_sema_diag(s, OZNI_D_ASM_noPlating, file, start, end, &arg, 1);
}

void ozni_sema_wrap_entry(sema *s, ozni_index file, const ozni_node *entry) {
  ozni_index vessel = 0;
  for (ozni_index c = entry->first; c != 0; c = nd(s, file, c)->next) {
    if (nd(s, file, c)->kind == OZNI_N_Annotation && str_is(S(s, nd(s, file, c)->text), "vessel") &&
        nd(s, file, c)->first != 0) {
      vessel = nd(s, file, c)->first;
    }
  }
  if (vessel == 0) {
    ozni_sema_no_plating(s, file, entry);
    return;
  }
  if (!ozni_sema_narrating(s)) {
    return;
  }
  ozni_buf *b = &s->narration;
  ozni_buf_puts(b, "  serve main\n    plate perPerson on ");
  put_vessels(s, b, file, vessel);
  ozni_buf_puts(b, " { ");
  if (s->eval.last.kind == V_FOOD || s->eval.last.kind == V_TUPLE) {
    ozni_str r = S(s, s->eval.last.ref);
    ozni_buf_put(b, r.p, r.len);
  }
  ozni_buf_puts(b, " }\n");
}

static bool own_range(const sema *s, ozni_index file, ozni_index type) {
  return type != 0 && nd(s, file, type)->kind == OZNI_N_RangedType;
}

ozni_index ozni_sema_servings_type(sema *s, ozni_index file, ozni_index type, ozni_index *tfile) {
  ozni_index of, on, ff, fn;
  *tfile = file;
  if (own_range(s, file, type)) {
    return type;
  }
  if (ozni_sema_find_def(s, named(s, LANG(Options)), &of, &on) && nd(s, of, on)->kind == OZNI_N_Type &&
      ozni_sema_type_field(s, of, on, ozni_sema_intern(s, "servings", 8), &ff, &fn, 0) &&
      field_type_node(s, ff, fn) != 0) {
    *tfile = ff;
    return field_type_node(s, ff, fn);
  }
  return type;
}

ozni_qty ozni_sema_count_qty(uint32_t n) { return (ozni_qty){.v = {ozni_rat_int(n), ozni_rat_int(n)}, .known = true}; }

bool ozni_sema_people_differ(uint32_t diners, ozni_qty written) {
  return written.known && (ozni_rat_cmp(written.v.lo, written.v.hi) != 0 ||
                           ozni_rat_cmp(written.v.lo, ozni_rat_int(diners)) != 0);
}

void ozni_sema_people_error(sema *s, ozni_index list, ozni_index node, uint32_t diners, ozni_qty written) {
  ozni_buf db = {.a = s->c->allocator}, wb = {.a = s->c->allocator};
  ozni_buf_putu(&db, diners);
  ozni_sema_put_qty(s, &wb, written);
  if (db.failed || wb.failed) {
    s->c->oom = true;
  } else {
    ozni_str args[2] = {{db.p, (uint32_t)db.len}, {wb.p != nullptr ? wb.p : "", (uint32_t)wb.len}};
    if (node == 0) {
      ozni_sema_diag_diners(s, OZNI_D_TYP_peopleCount, nd(s, s->config.dfile, list), args, 2);
    } else {
      diag_node(s, OZNI_D_TYP_peopleCount, s->eval.file, nd(s, s->eval.file, node), args, 2);
    }
  }
  ozni_buf_discard(&db);
  ozni_buf_discard(&wb);
}

void ozni_sema_check_diners(sema *s, const ozni_node *entry) {
  uint32_t diners;
  ozni_index list = ozni_sema_diners_list(s, &diners);
  bool compared = s->c->set.entry != nullptr ? s->eval.is_entry : entry->kind == OZNI_N_Menu;
  if (list == 0 || !compared || s->config.options_servings_bad || !ozni_sema_diners_all_records(s, list)) {
    return;
  }
  ozni_qty written;
  if (ozni_sema_people(s, &written, nullptr) == PEOPLE_STATED && ozni_sema_people_differ(diners, written)) {
    ozni_sema_people_error(s, list, 0, diners, written);
  }
}

void ozni_sema_eval_param(sema *s, ozni_index file, ozni_index param) {
  const ozni_node *pn = nd(s, file, param);
  ozni_index type = field_type_node(s, file, param), def = field_default(s, file, param);
  value bound;
  if (ozni_sema_lookup_local(s, pn->text, &bound)) {
    if (bound.kind == V_QTY && str_is(S(s, pn->text), "servings")) {
      s->eval.servings = bound.q;
    }
    return;
  }
  if (type != 0 && is_material(s, file, type)) {
    food *f = ozni_sema_food_typed(s, file, type, false, 0);
    if (f == nullptr) {
      return;
    }
    f->in_label = pn->text;
    ozni_sema_bind(s, pn->text, (value){.kind = V_FOOD, .f = f, .ref = pn->text});
    if (s->eval.is_entry) {
      ozni_str args[2] = {S(s, pn->text), src_text(s, file, nd(s, file, type))};
      uint32_t start, end;
      name_span(pn, args[0], &start, &end);
      ozni_sema_diag(s, OZNI_D_ASM_externalIngredient, file, start, end, args, 2);
    }
    return;
  }
  ozni_index vfile = file, vnode = def;
  bool servings = str_is(S(s, pn->text), "servings");
  bool people = !s->eval.entry_is_recipe && s->eval.make_depth == 0 && str_is(S(s, pn->text), "people");
  ozni_index of = s->config.ofile;
  ozni_index over =
      s->config.onode != 0 && (servings || people) ? ozni_sema_options_value(s, ozni_sema_intern(s, "servings", 8), &of) : 0;
  if (over != 0) {
    vfile = of;
    vnode = over;
  }
  if (vnode == 0 || nd(s, vfile, vnode)->kind == OZNI_N_Unstated) {
    return;
  }
  ozni_qty q = {0};
  bool ok = true;
  if (over != 0) {
    ok = !s->config.options_servings_bad &&
         (!own_range(s, file, type) || ozni_sema_check_value(s, vfile, vnode, file, type, pn->text));
  } else {
    s->eval.quiet++;
    ok = ozni_decl_default(s, file, param, true);
    s->eval.quiet--;
  }
  if (type != 0) {
    ozni_sema_typed_qty(s, vfile, vnode, file, type, &q);
  } else {
    ozni_sema_value_qty(s, vfile, vnode, &q);
  }
  if (!ok) {
    if (servings) {
      s->eval.servings = (ozni_qty){0};
      s->eval.servings_bad = true;
    }
    return;
  }
  ozni_index field = over != 0 ? ozni_sema_intern(s, "servings", 8) : pn->text;
  count_at at = {.file = vfile, .node = vnode, .field = field};
  if (servings) {
    s->eval.servings = q;
    s->eval.servings_at = at;
  }
  if (str_is(S(s, pn->text), "people")) {
    s->eval.people_at = at;
  }
  if (q.known) {
    ozni_sema_bind(s, pn->text, (value){.kind = V_QTY, .q = q});
  }
}

ozni_index ozni_sema_prefixed(sema *s, const char *prefix, ozni_index name) {
  return ozni_sema_intern_join(s, (ozni_str[]){{prefix, (uint32_t)strlen(prefix)}, S(s, name)}, 2);
}

saved_entry ozni_sema_save_entry(const sema *s) {
  return (saved_entry){s->eval.file,     s->eval.mod,          s->eval.scope,    s->eval.portions,  s->eval.values,
                       s->eval.reqs,     s->eval.variant_acts, s->eval.last,     s->eval.last_node, s->eval.step_no,
                       s->eval.servings, s->eval.servings_at, s->eval.people_at, s->eval.servings_bad,
                       s->eval.is_entry, s->eval.broken};
}

void ozni_sema_restore_entry(sema *s, const saved_entry *d) {
  s->eval.file = d->file;
  s->eval.mod = d->mod;
  s->eval.scope = d->scope;
  s->eval.portions = d->portions;
  s->eval.values = d->values;
  s->eval.reqs = d->reqs;
  s->eval.variant_acts = d->variant_acts;
  s->eval.last = d->last;
  s->eval.last_node = d->last_node;
  s->eval.step_no = d->step_no;
  s->eval.servings = d->servings;
  s->eval.servings_at = d->servings_at;
  s->eval.people_at = d->people_at;
  s->eval.servings_bad = d->servings_bad;
  s->eval.is_entry = d->is_entry;
  s->eval.broken = d->broken;
}
