/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include <string.h>

#include "keys.h"
#include "lang.h"
#include "limit.h"
#include "safety.h"
#include "sema.h"
#include "sema_int.h"
#include "text.h"

ozni_str ozni_sema_after_head(ozni_str x, const char *name, char open) {
  size_t n = strlen(name);
  if (!str_starts(x, name) || x.len == n || x.p[n] != open) {
    return (ozni_str){nullptr, 0};
  }
  return (ozni_str){x.p + n + 1, x.len - (uint32_t)n - 1};
}

ozni_index ozni_sema_intern(sema *s, const char *p, size_t n) {
  ozni_index id = 0;
  if (!ozni_intern_put(s->c->names, p, n, &id)) {
    s->c->oom = true;
  }
  return id;
}

void ozni_sema_diag(sema *s, ozni_diag_id id, ozni_index file, uint32_t start, uint32_t end, const ozni_str *args,
                    uint16_t nargs) {
  if (s->quiet > 0) {
    return;
  }
  if (!ozni_diag_add(s->c, id, (ozni_span){file, start, end}, s->trail, args, nargs)) {
    s->c->oom = true;
    return;
  }
}

void ozni_sema_possible_since(sema *s, ozni_index from) {
  for (ozni_index k = from; k < ozni_table_count(s->c->diags); k++) {
    ((ozni_diag *)ozni_table_at(s->c->diags, k))->possible = true;
  }
}

void ozni_sema_diag_once_at(sema *s, ozni_diag_id id, ozni_index file, uint32_t start, uint32_t end,
                            const ozni_str *args, uint16_t nargs) {
  for (ozni_index k = 0; k < ozni_table_count(s->c->diags); k++) {
    const ozni_diag *d = ozni_table_get(s->c->diags, k);
    bool same = d->id == id && d->span.file == file && d->span.start == start && d->span.end == end &&
                d->nargs == nargs;
    for (uint16_t a = 0; same && a < nargs; a++) {
      ozni_str shown = ozni_diag_arg(s->c, d, a);
      same = shown.len == args[a].len && memcmp(shown.p, args[a].p, shown.len) == 0;
    }
    if (same) {
      return;
    }
  }
  ozni_sema_diag(s, id, file, start, end, args, nargs);
}

ozni_est_request *ozni_sema_est_request(sema *s, uint8_t kind) {
  if (s->est_requests == nullptr) {
    s->est_requests = ozni_table_new(s->c->arena, sizeof(ozni_est_request));
  }
  ozni_est_request r = {.kind = kind,
                        .quiet = s->quiet > 0,
                        .trail = s->trail,
                        .mod = s->mod,
                        .scope = s->file,
                        .rslot = UINT32_MAX,
                        .flow = UINT32_MAX};
  ozni_index at;
  if (s->est_requests == nullptr || !ozni_table_push(s->est_requests, &r, &at)) {
    return nullptr;
  }
  return ozni_table_at(s->est_requests, at);
}

bool ozni_sema_narrating(const sema *s) { return s->quiet == 0 && s->make_depth == 0; }

void ozni_sema_limit_diag_at(sema *s, ozni_diag_id id, ozni_index file, uint32_t start, uint32_t end, uint64_t limit) {
  char num[24], rev[24];
  size_t len = 0;
  do {
    rev[len++] = (char)('0' + limit % 10);
    limit /= 10;
  } while (limit != 0);
  for (size_t k = 0; k < len; k++) {
    num[k] = rev[len - 1 - k];
  }
  ozni_str arg = {num, (uint32_t)len};
  if (!ozni_diag_add(s->c, id, (ozni_span){file, start, end}, s->trail, &arg, 1)) {
    s->c->oom = true;
  }
  s->c->limit_hit = true;
}

static void limit_diag(sema *s, ozni_diag_id id, ozni_index file, const ozni_node *n, uint64_t limit) {
  ozni_sema_limit_diag_at(s, id, file, n->span.start, n->span.end, limit);
}

bool ozni_sema_tick(sema *s, ozni_index file, const ozni_node *n) {
  if (s->c->limit_hit || s->c->oom) {
    return false;
  }
  if (file >= s->c->nuser) {
    return true;
  }
  if (++s->c->steps_used > s->c->lim.steps) {
    limit_diag(s, OZNI_D_MAC_fuelExhausted, file, n, s->c->lim.steps);
    return false;
  }
  return true;
}

bool ozni_sema_enter(sema *s, ozni_index file, const ozni_node *n) {
  if (++s->depth > s->c->lim.depth && file < s->c->nuser) {
    limit_diag(s, OZNI_D_MAC_depthExceeded, file, n, s->c->lim.depth);
    return false;
  }
  return !s->c->limit_hit;
}

static void put_serve_header(sema *s, const ozni_node *serve) {
  ozni_buf *b = &s->narration;
  ozni_buf_puts(b, "  serve ");
  ozni_str name = S(s, serve->text);
  ozni_buf_put(b, name.p, name.len);
  for (ozni_index c = serve->first; c != 0; c = nd(s, s->file, c)->next) {
    const ozni_node *cn = nd(s, s->file, c);
    if (cn->kind != OZNI_N_After) {
      continue;
    }
    ozni_buf_puts(b, " after ");
    ozni_str prev = S(s, cn->text);
    ozni_buf_put(b, prev.p, prev.len);
    ozni_qty gap;
    if (cn->first != 0 && ozni_sema_qty_of(s, s->mod, s->file, cn->first, &gap, true)) {
      ozni_buf_puts(b, " + ");
      ozni_sema_put_qty(s, b, gap);
    }
  }
  ozni_buf_puts(b, "\n");
}

static void plate_annotations(sema *s, const ozni_node *plate) {
  for (ozni_index c = plate->first; c != 0; c = nd(s, s->file, c)->next) {
    const ozni_node *cn = nd(s, s->file, c);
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

static uint32_t plate_people(sema *s) {
  value pv;
  ozni_qty q;
  if (ozni_sema_lookup_local(s, ozni_sema_intern(s, "people", 6), &pv) && pv.kind == V_QTY && pv.q.known &&
      pv.q.v.lo.den == 1 && pv.q.v.lo.num > 0 && pv.q.v.lo.num < 10000) {
    return (uint32_t)pv.q.v.lo.num;
  }
  if (s->servings.known && s->servings.v.lo.den == 1 && s->servings.v.lo.num > 0 && s->servings.v.lo.num < 10000) {
    return (uint32_t)s->servings.v.lo.num;
  }
  ozni_index sf = s->ofile;
  ozni_index sv = s->onode != 0 ? options_value(s, ozni_sema_intern(s, "servings", 8), &sf) : 0;
  if (sv != 0 && ozni_sema_value_qty(s, sf, sv, &q) && q.v.lo.den == 1 && q.v.lo.num > 0 && q.v.lo.num < 10000) {
    return (uint32_t)q.v.lo.num;
  }
  uint32_t diners;
  return ozni_sema_diners_list(s, &diners) != 0 && diners < 10000 ? diners : 1;
}

static uint32_t vessel_names(sema *s, ozni_index file, ozni_index node, ozni_index *out, uint32_t n, uint32_t cap) {
  const ozni_node *vn = nd(s, file, node);
  if (n >= cap) {
    return n;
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
        n = vessel_names(s, pf, a, out, n, cap);
      }
      return n;
    }
    out[n++] = vn->text;
    return n;
  }
  for (ozni_index c = vn->kind == OZNI_N_NamedArg ? 0 : vn->first; c != 0; c = nd(s, file, c)->next) {
    n = vessel_names(s, file, c, out, n, cap);
  }
  return n;
}

static void allocate_vessels(sema *s, const ozni_node *pn, ozni_index on, const food *dish, plate_info *info) {
  ozni_index names[16];
  uint32_t nn = 0;
  if (on != 0) {
    for (ozni_index v = nd(s, s->file, on)->first; v != 0; v = nd(s, s->file, v)->next) {
      if (ozni_ref_allowed(s->pr, s->mod, OZNI_REF_PLATE_ON, nd(s, s->file, v)->text)) {
        nn = vessel_names(s, s->file, v, names, nn, 16);
      }
    }
  } else if (dish != nullptr && dish->made_node != 0) {
    for (ozni_index c = nd(s, dish->made_file, dish->made_node)->first; c != 0;
         c = nd(s, dish->made_file, c)->next) {
      const ozni_node *an = nd(s, dish->made_file, c);
      for (ozni_index a = an->kind == OZNI_N_Annotation && str_is(S(s, an->text), "vessel") ? an->first : 0; a != 0;
           a = nd(s, dish->made_file, a)->next) {
        nn = vessel_names(s, dish->made_file, a, names, nn, 16);
      }
    }
  }
  bool any = false;
  for (ozni_index k = 0; s->kentries != nullptr && k < ozni_table_count(s->kentries); k++) {
    const kentry *e = ozni_table_get(s->kentries, k);
    any = any || nd(s, e->kfile, e->knode)->kind == OZNI_N_Vessel;
  }
  if (!any || nn == 0 || s->vessel_used == nullptr) {
    return;
  }
  uint32_t need = str_is(S(s, pn->text), "shared") ? 1 : plate_people(s), got = 0, have = 0;
  info->first_unit = ozni_table_count(s->plate_units);
  for (uint32_t i = 0; i < nn; i++) {
    uint32_t from_this = 0;
    for (ozni_index k = 0; k < ozni_table_count(s->kentries); k++) {
      const kentry *e = ozni_table_get(s->kentries, k);
      if (nd(s, e->kfile, e->knode)->kind != OZNI_N_Vessel || !ozni_sema_kind_is(s, e->kfile, e->knode, names[i], 0)) {
        continue;
      }
      ozni_qty count;
      uint32_t total =
          ozni_sema_entry_field(s, e, "count", &count) && count.v.lo.den == 1 ? (uint32_t)count.v.lo.num : 1;
      uint32_t *used = nullptr;
      for (ozni_index u = 0; u + 1 < ozni_table_count(s->vessel_used); u += 2) {
        if (*(const uint32_t *)ozni_table_get(s->vessel_used, u) == k) {
          used = ozni_table_at(s->vessel_used, u + 1);
        }
      }
      if (used == nullptr) {
        uint32_t pair[2] = {k, 0};
        if (!ozni_table_push(s->vessel_used, &pair[0], nullptr) || !ozni_table_push(s->vessel_used, &pair[1], nullptr)) {
          s->c->oom = true;
          return;
        }
        used = ozni_table_at(s->vessel_used, ozni_table_count(s->vessel_used) - 1);
      }
      bool seen = false;
      for (uint32_t j = 0; j < i; j++) {
        seen = seen || ozni_sema_kind_is(s, e->kfile, e->knode, names[j], 0);
      }
      if (seen) {
        continue;
      }
      have += total;
      while (got < need && *used < total) {
        plate_unit pu = {e->name, ++*used};
        if (!ozni_table_push(s->plate_units, &pu, nullptr)) {
          s->c->oom = true;
        }
        got++;
        from_this++;
        info->nunits++;
      }
    }
    if (i > 0 && from_this > 0) {
      char num[16];
      size_t len = 0;
      char rev[16];
      for (uint32_t x = from_this; len == 0 || x != 0; x /= 10) {
        rev[len++] = (char)('0' + x % 10);
      }
      for (size_t j = 0; j < len; j++) {
        num[j] = rev[len - 1 - j];
      }
      ozni_str args[2] = {S(s, names[i]), {num, (uint32_t)len}};
      diag_node(s, OZNI_D_KIT_vesselSubstituted, s->file, pn, args, 2);
    }
  }
  if (got < need) {
    ozni_buf b = {.a = s->c->allocator};
    for (uint32_t i = 0; i < nn; i++) {
      ozni_str nm = S(s, names[i]);
      ozni_buf_puts(&b, i == 0 ? "" : " or ");
      ozni_buf_put(&b, nm.p, nm.len);
    }
    char need_txt[16], have_txt[16], rev[16];
    size_t nl = 0, hl = 0, len = 0;
    for (uint32_t x = need; len == 0 || x != 0; x /= 10) {
      rev[len++] = (char)('0' + x % 10);
    }
    while (len > 0) {
      need_txt[nl++] = rev[--len];
    }
    for (uint32_t x = have; len == 0 || x != 0; x /= 10) {
      rev[len++] = (char)('0' + x % 10);
    }
    while (len > 0) {
      have_txt[hl++] = rev[--len];
    }
    if (b.failed) {
      s->c->oom = true;
    } else {
      ozni_str args[3] = {{b.p != nullptr ? b.p : "", (uint32_t)b.len}, {need_txt, (uint32_t)nl},
                          {have_txt, (uint32_t)hl}};
      diag_node(s, OZNI_D_KIT_vesselShortage, s->file, pn, args, 3);
    }
    ozni_buf_discard(&b);
  }
}

static void ir_main_wave(sema *s) {
  ozni_index pair[2] = {ozni_sema_intern(s, "main", 4), ++s->wave_no};
  if (!ozni_table_push(s->wave_names, pair, nullptr) || !ozni_table_push(s->wave_names, pair + 1, nullptr)) {
    s->c->oom = true;
  }
  ozni_buf b = {.a = s->c->allocator};
  ozni_buf_putu(&b, s->wave_no);
  ozni_ir_node node = {.kind = OZNI_IR_WAVE, .label = pair[0], .wave = s->wave_no, .text = ozni_sema_ir_text(s, &b)};
  wave_info w = {ozni_sema_ir_add(s, node), ozni_rat_int(0)};
  if (s->wave_infos != nullptr && !ozni_table_push(s->wave_infos, &w, nullptr)) {
    s->c->oom = true;
  }
}

static void ir_wave(sema *s, const ozni_node *serve) {
  ozni_index pair[2] = {serve->text, ++s->wave_no};
  if (!ozni_table_push(s->wave_names, pair, nullptr) || !ozni_table_push(s->wave_names, pair + 1, nullptr)) {
    s->c->oom = true;
  }
  ozni_buf b = {.a = s->c->allocator};
  ozni_buf_putu(&b, s->wave_no);
  for (ozni_index c = serve->first; c != 0; c = nd(s, s->file, c)->next) {
    const ozni_node *cn = nd(s, s->file, c);
    if (cn->kind != OZNI_N_After) {
      continue;
    }
    uint32_t prev = 0;
    for (ozni_index k = 0; k + 1 < ozni_table_count(s->wave_names); k += 2) {
      if (*(const ozni_index *)ozni_table_get(s->wave_names, k) == cn->text) {
        prev = *(const ozni_index *)ozni_table_get(s->wave_names, k + 1);
      }
    }
    ozni_buf_puts(&b, " after ");
    ozni_buf_putu(&b, prev);
    ozni_qty gap;
    if (cn->first != 0 && ozni_sema_qty_of(s, s->mod, s->file, cn->first, &gap, false)) {
      ozni_buf_puts(&b, " + ");
      ozni_sema_put_qty(s, &b, gap);
    }
  }
  ozni_ir_node node = {.kind = OZNI_IR_WAVE, .label = serve->text, .wave = s->wave_no, .text = ozni_sema_ir_text(s, &b)};
  wave_info w = {ozni_sema_ir_add(s, node), ozni_rat_int(0)};
  for (ozni_index c = serve->first; c != 0; c = nd(s, s->file, c)->next) {
    ozni_qty gap;
    if (nd(s, s->file, c)->kind == OZNI_N_After && nd(s, s->file, c)->first != 0 &&
        ozni_sema_qty_of(s, s->mod, s->file, nd(s, s->file, c)->first, &gap, false)) {
      w.gap = gap.v.lo;
    }
  }
  if (s->wave_infos != nullptr && !ozni_table_push(s->wave_infos, &w, nullptr)) {
    s->c->oom = true;
  }
}

static void put_vessels(sema *s, ozni_buf *b, ozni_index file, ozni_index node);

static ozni_index ir_plate(sema *s, ozni_index label, ozni_index pidx, ozni_index on, ozni_index vessel,
                           food *const *items, const uint32_t *choices, const uint32_t *counts, uint32_t n) {
  ozni_ir_node node = {.kind = OZNI_IR_PLATE, .label = label, .wave = s->wave_no, .ninputs = n,
                       .first_input = ozni_table_count(s->ir.inputs), .first_req = ozni_table_count(s->ir.reqs),
                       .file = s->file, .src = pidx};
  ozni_buf b = {.a = s->c->allocator};
  for (uint32_t k = 0; k < n; k++) {
    uint32_t among = choices != nullptr ? choices[k] : 0;
    ozni_buf_puts(&b, k == 0 ? " " : ", ");
    if (among != 0 && (k == 0 || choices[k - 1] != among)) {
      ozni_buf_puts(&b, "choice { ");
    }
    ozni_sema_ir_put_ref(s, &b, items[k]);
    ozni_ir_input *in = ozni_table_at(s->ir.inputs, ozni_table_count(s->ir.inputs) - 1);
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
  for (ozni_index vs = on != 0 ? nd(s, s->file, on)->first : 0; vs != 0; vs = nd(s, s->file, vs)->next) {
    ozni_str vname = S(s, nd(s, s->file, vs)->text);
    ozni_buf_puts(&b, first ? " on " : " or ");
    ozni_buf_put(&b, vname.p, vname.len);
    first = false;
  }
  if (on == 0 && vessel != 0) {
    ozni_buf_puts(&b, " on ");
    put_vessels(s, &b, s->file, vessel);
  }
  ozni_index pf, pd;
  ozni_buf_puts(&b, " [");
  if (ozni_sema_find_def(s, named(s, LANG(plate)), &pf, &pd) && nd(s, pf, pd)->kind == OZNI_N_Action) {
    ozni_sema_ir_put_uses(s, &b, pf, pd, 0, 0, nullptr, nullptr, 0, NONE, &node.time_lo, &node.time_hi,
                          &node.unattended, &node.nreqs, &node.provisional);
  }
  ozni_buf_puts(&b, "]");
  node.text = ozni_sema_ir_text(s, &b);
  ozni_index irn = ozni_sema_ir_add(s, node);
  bool seen = false;
  for (ozni_index k = 0; s->rslots != nullptr && k < ozni_table_count(s->rslots); k++) {
    const rslot *r = ozni_table_get(s->rslots, k);
    seen = seen || (r->slot == RS_STEP && r->file == s->file && r->src == pidx);
  }
  if (!seen) {
    ozni_sema_rslot_add(s, (rslot){RS_STEP, RO_STATED, named(s, LANG(plate)), 0, ozni_sema_ir_number(s, irn), s->file, pidx});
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

static ozni_qty plate_share(sema *s, const ozni_node *pn) {
  value pv;
  if (str_is(S(s, pn->text), "shared")) {
    return (ozni_qty){0};
  }
  if (ozni_sema_lookup_local(s, ozni_sema_intern(s, "people", 6), &pv) && pv.kind == V_QTY && pv.q.known) {
    return pv.q;
  }
  return s->servings;
}

void ozni_sema_eval_serve(sema *s, const ozni_node *serve) {
  ozni_index hold = named(s, LANG(HoldsLiquid));
  if (s->vessel_used != nullptr) {
    ozni_table_truncate(s->vessel_used, 0);
  }
  if (ozni_sema_narrating(s)) {
    put_serve_header(s, serve);
  }
  ir_wave(s, serve);
  for (ozni_index p = serve->first; p != 0; p = nd(s, s->file, p)->next) {
    const ozni_node *pn = nd(s, s->file, p);
    if (pn->kind != OZNI_N_Plate) {
      continue;
    }
    if (!ozni_sema_tick(s, s->file, pn)) {
      return;
    }
    plate_annotations(s, pn);
    food *plated[16];
    uint32_t nplated = 0, choices[16], counts[16];
    plate_info info = {.file = s->file};
    ozni_buf line = {.a = s->c->allocator};
    ozni_buf_puts(&line, "    plate ");
    ozni_str pname = S(s, pn->text);
    ozni_buf_put(&line, pname.p, pname.len);
    bool first_item = true, bad = false;
    ozni_index on = 0;
    for (ozni_index c = pn->first; c != 0; c = nd(s, s->file, c)->next) {
      if (nd(s, s->file, c)->kind == OZNI_N_On) {
        on = c;
      }
    }
    bool vessel = on != 0;
    if (on != 0) {
      bool first_vessel = true;
      ozni_buf_puts(&line, " on");
      for (ozni_index vs = nd(s, s->file, on)->first; vs != 0; vs = nd(s, s->file, vs)->next) {
        ozni_buf_puts(&line, first_vessel ? " " : " or ");
        ozni_str vname = S(s, nd(s, s->file, vs)->text);
        ozni_buf_put(&line, vname.p, vname.len);
        first_vessel = false;
      }
    }
    for (ozni_index c = pn->first; c != 0; c = nd(s, s->file, c)->next) {
      const ozni_node *item = nd(s, s->file, c);
      if (item->kind == OZNI_N_On || item->kind == OZNI_N_Annotation) {
        continue;
      }
      value v = ozni_sema_eval(s, c);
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
        ozni_sema_consume(s, &one, s->file, reused ? 0 : c);
        reused = reused || used;
        if (one.f->made_node == 0 || one.f->altered) {
          ozni_sema_check_cooked(s, one.f, c);
          ozni_sema_check_soil(s, one.f, c);
        }
        if (!each) {
          ozni_sema_plate_allergens(s, pn, item, &one);
        }
        vessel = vessel || dish_vessel(s, one.f);
        if (nplated < 16) {
          info.items[nplated] = c;
          choices[nplated] = each ? v.choice : 0;
          counts[nplated] = each ? member->count : 0;
          info.served[nplated] = ozni_sema_dish_hold(s, one.f);
          plated[nplated++] = one.f;
        }
        ozni_sema_check_vessels(s, item, on, one.f, hold);
        ozni_sema_check_serve_temp(s, item, one.f);
        ozni_sema_check_serve_hold(s, p, c, one.f);
      }
    }
    if (!vessel && !bad) {
      diag_node(s, OZNI_D_KIT_vesselMissing, s->file, pn, nullptr, 0);
    }
    info.nitems = nplated;
    info.timing = ozni_sema_timing_of(s, s->file, p, &info.limit, &info.on);
    if (info.timing == TIMING_NONE && nplated > 0 && plated[0]->made_node != 0) {
      info.timing = ozni_sema_timing_of(s, plated[0]->made_file, plated[0]->made_node, &info.limit, &info.on);
    }
    allocate_vessels(s, pn, on, nplated > 0 ? plated[0] : nullptr, &info);
    ozni_qty per = plate_share(s, pn);
    for (uint32_t k = 0; k < nplated; k++) {
      ozni_sema_plate_capacities(s, nd(s, s->file, info.items[k]), plated[k], on, &info, per);
    }
    info.irn = ir_plate(s, pn->text, p, on, 0, plated, choices, counts, nplated);
    if (s->plate_infos != nullptr && !ozni_table_push(s->plate_infos, &info, nullptr)) {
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
  s->last = unknown();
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
  if (ann == 0 || s->last.kind != V_FOOD || s->last.f == nullptr) {
    return;
  }
  if (s->vessel_used != nullptr) {
    ozni_table_truncate(s->vessel_used, 0);
  }
  ir_main_wave(s);
  food *plated[1] = {s->last.f};
  food carrier = *s->last.f;
  carrier.made_file = file;
  carrier.made_node = entry;
  plate_info info = {.file = file, .nitems = 1};
  info.items[0] = ann;
  info.timing = ozni_sema_timing_of(s, file, entry, &info.limit, &info.on);
  allocate_vessels(s, nd(s, file, ann), 0, &carrier, &info);
  info.irn =
      ir_plate(s, ozni_sema_intern(s, "perPerson", 9), ann, 0, nd(s, file, ann)->first, plated, nullptr, nullptr, 1);
  if (s->plate_infos != nullptr && !ozni_table_push(s->plate_infos, &info, nullptr)) {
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
  if (s->last.kind == V_FOOD || s->last.kind == V_TUPLE) {
    ozni_str r = S(s, s->last.ref);
    ozni_buf_put(b, r.p, r.len);
  }
  ozni_buf_puts(b, " }\n");
}

static bool own_range(const sema *s, ozni_index file, ozni_index type) {
  return type != 0 && nd(s, file, type)->kind == OZNI_N_RangedType;
}

static ozni_index servings_type(sema *s, ozni_index file, ozni_index type, ozni_index *tfile) {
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

static bool default_fits(sema *s, ozni_index file, ozni_index param, bool runnable) {
  const ozni_node *pn = nd(s, file, param);
  ozni_index tfile = file, type = field_type_node(s, file, param), def = field_default(s, file, param);
  if (runnable && (str_is(S(s, pn->text), "servings") || str_is(S(s, pn->text), "people"))) {
    type = servings_type(s, file, type, &tfile);
  }
  if (type == 0 || def == 0 || nd(s, file, def)->kind == OZNI_N_Unstated) {
    return true;
  }
  value v = literal_value(s, file, def, true);
  return ozni_sema_sort_fits(s, ozni_sema_type_sort(s, tfile, type, runnable), file, def, &v) &&
         ozni_sema_check_value(s, file, def, tfile, type, pn->text);
}

static ozni_qty count_qty(uint32_t n) {
  return (ozni_qty){.v = {ozni_rat_int(n), ozni_rat_int(n)}, .known = true};
}

static bool people_differ(uint32_t diners, ozni_qty written) {
  return written.known && (ozni_rat_cmp(written.v.lo, written.v.hi) != 0 ||
                           ozni_rat_cmp(written.v.lo, ozni_rat_int(diners)) != 0);
}

static void people_error(sema *s, ozni_index list, ozni_index node, uint32_t diners, ozni_qty written) {
  ozni_buf db = {.a = s->c->allocator}, wb = {.a = s->c->allocator};
  ozni_buf_putu(&db, diners);
  ozni_sema_put_qty(s, &wb, written);
  if (db.failed || wb.failed) {
    s->c->oom = true;
  } else {
    ozni_str args[2] = {{db.p, (uint32_t)db.len}, {wb.p != nullptr ? wb.p : "", (uint32_t)wb.len}};
    if (node == 0) {
      ozni_sema_diag_options(s, OZNI_D_TYP_peopleCount, nd(s, s->ofile, list), args, 2);
    } else {
      diag_node(s, OZNI_D_TYP_peopleCount, s->file, nd(s, s->file, node), args, 2);
    }
  }
  ozni_buf_discard(&db);
  ozni_buf_discard(&wb);
}

void ozni_sema_check_diners(sema *s, const ozni_node *entry) {
  uint32_t diners;
  ozni_index list = ozni_sema_diners_list(s, &diners);
  bool compared = s->c->set.entry != nullptr ? s->is_entry : entry->kind == OZNI_N_Menu;
  if (list == 0 || !compared || s->options_servings_bad || !ozni_sema_diners_all_records(s, list)) {
    return;
  }
  value people;
  ozni_qty written = entry->kind == OZNI_N_Menu ? (ozni_qty){0} : s->servings;
  if (entry->kind == OZNI_N_Menu && ozni_sema_lookup_local(s, ozni_sema_intern(s, "people", 6), &people) &&
      people.kind == V_QTY) {
    written = people.q;
  }
  ozni_index of;
  ozni_index over = options_value(s, ozni_sema_intern(s, "servings", 8), &of);
  ozni_qty stated;
  if (!written.known && over != 0 && ozni_sema_value_qty(s, of, over, &stated)) {
    written = stated;
  }
  if (people_differ(diners, written)) {
    people_error(s, list, 0, diners, written);
  }
}

void ozni_sema_eval_param(sema *s, ozni_index file, ozni_index param) {
  const ozni_node *pn = nd(s, file, param);
  ozni_index type = field_type_node(s, file, param), def = field_default(s, file, param);
  value bound;
  if (ozni_sema_lookup_local(s, pn->text, &bound)) {
    if (bound.kind == V_QTY && str_is(S(s, pn->text), "servings")) {
      s->servings = bound.q;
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
    if (s->is_entry) {
      ozni_str args[2] = {S(s, pn->text), src_text(s, file, nd(s, file, type))};
      uint32_t start, end;
      name_span(pn, args[0], &start, &end);
      ozni_sema_diag(s, OZNI_D_ASM_externalIngredient, file, start, end, args, 2);
    }
    return;
  }
  ozni_index vfile = file, vnode = def;
  bool servings = str_is(S(s, pn->text), "servings");
  bool people = !s->entry_is_recipe && s->make_depth == 0 && str_is(S(s, pn->text), "people");
  ozni_index of = s->ofile;
  ozni_index over =
      s->onode != 0 && (servings || people) ? options_value(s, ozni_sema_intern(s, "servings", 8), &of) : 0;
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
    ok = !s->options_servings_bad &&
         (!own_range(s, file, type) || ozni_sema_check_value(s, vfile, vnode, file, type, pn->text));
  } else {
    s->quiet++;
    ok = default_fits(s, file, param, true);
    s->quiet--;
  }
  if (type != 0) {
    ozni_sema_typed_qty(s, vfile, vnode, file, type, &q);
  } else {
    ozni_sema_value_qty(s, vfile, vnode, &q);
  }
  if (!ok) {
    if (servings) {
      s->servings = (ozni_qty){0};
      s->servings_bad = true;
    }
    return;
  }
  if (servings) {
    s->servings = q;
  }
  if (q.known) {
    ozni_sema_bind(s, pn->text, (value){.kind = V_QTY, .q = q});
  }
}

static ozni_index prefixed(sema *s, const char *prefix, ozni_index name) {
  ozni_str nm = S(s, name);
  char buf[256];
  size_t n = strlen(prefix);
  if (n + nm.len >= sizeof buf) {
    return name;
  }
  ozni_copy(buf, prefix, n);
  ozni_copy(buf + n, nm.p, nm.len);
  return ozni_sema_intern(s, buf, n + nm.len);
}

typedef struct saved_entry {
  ozni_index file, mod;
  ozni_table *scope, *portions, *values, *reqs, *variant_acts;
  value last;
  ozni_index last_node;
  uint32_t step_no;
  ozni_qty servings;
  bool servings_bad;
  bool is_entry;
  bool broken;
} saved_entry;

static saved_entry save_entry(const sema *s) {
  return (saved_entry){s->file,         s->mod,  s->scope,     s->portions, s->values,   s->reqs,
                      s->variant_acts, s->last, s->last_node, s->step_no,  s->servings, s->servings_bad,
                      s->is_entry,   s->broken};
}

static void restore_entry(sema *s, const saved_entry *d) {
  s->file = d->file;
  s->mod = d->mod;
  s->scope = d->scope;
  s->portions = d->portions;
  s->values = d->values;
  s->reqs = d->reqs;
  s->variant_acts = d->variant_acts;
  s->last = d->last;
  s->last_node = d->last_node;
  s->step_no = d->step_no;
  s->servings = d->servings;
  s->servings_bad = d->servings_bad;
  s->is_entry = d->is_entry;
  s->broken = d->broken;
}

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
    if (cn->kind == OZNI_N_Field && str_is(S(s, cn->text), "food") && cn->first != 0 &&
        nd(s, dfile, cn->first)->kind == OZNI_N_TypeRef) {
      return cn->first;
    }
  }
  return 0;
}

typedef enum dish_read : uint8_t { READ_OTHER, READ_SERVINGS, READ_MASS, READ_VOLUME, READ_MASS_OF, READ_NONE } dish_read;

static dish_read dish_operand(const sema *s, ozni_index file, ozni_index node) {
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
  return dish_operand(s, dfile, node) == READ_MASS_OF ? nd(s, dfile, nd(s, dfile, node)->first)->next : 0;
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
  dish_read read = dish_operand(s, dfile, node);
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
    dish_read reads[2] = {dish_operand(s, dfile, expr->first), dish_operand(s, dfile, nd(s, dfile, expr->first)->next)};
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
      if (!s->servings_bad) {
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
  if (made.kind != V_FOOD && made.kind != V_TUPLE && s->broken) {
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
    value item = {.kind = V_FOOD, .f = outs[k], .ref = k < 9 ? ozni_sema_sub_ref(s, ref, (int)k + 1) : ref};
    ozni_sema_list_push(s, out.items, &item, 0, 0);
  }
  return out;
}

value ozni_sema_eval_make(sema *s, const ozni_node *mk) {
  ozni_index ir_from = ozni_table_count(s->ir.nodes);
  bool assigned = s->alt_assigned && s->dry == 0;
  uint32_t diners = s->alt_diners;
  if (s->dry == 0) {
    s->alt_assigned = false;
  }
  const ozni_node *call = mk->first != 0 ? nd(s, s->file, mk->first) : nullptr;
  ozni_index callee = call == nullptr ? 0 : call->kind == OZNI_N_Call ? call->first : mk->first;
  ozni_index rfile, rnode, cname = callee != 0 ? ozni_sema_callee_name(s, s->file, callee) : 0;
  if (s->make_depth > OZNI_LV_makeDepth) {
    ozni_limit_hit(s->c, OZNI_LI_makeDepth);
  }
  if (cname == 0 || s->make_depth > OZNI_LV_makeDepth || !ozni_sema_find_def(s, cname, &rfile, &rnode)) {
    return unknown();
  }
  if (nd(s, rfile, rnode)->kind != OZNI_N_Recipe) {
    ozni_str args[2] = {S(s, cname), ozni_sema_word(ozni_decl_word(nd(s, rfile, rnode)->kind))};
    diag_node(s, OZNI_D_NAM_notCallable, s->file, nd(s, s->file, callee), args, 2);
    for (ozni_index arg = call->kind == OZNI_N_Call ? nd(s, s->file, callee)->next : 0; arg != 0;
         arg = nd(s, s->file, arg)->next) {
      const ozni_node *an = nd(s, s->file, arg);
      ozni_index vnode = an->kind == OZNI_N_NamedArg ? an->first : an->kind == OZNI_N_Annotation ? 0 : arg;
      if (vnode != 0) {
        value v = ozni_sema_eval(s, vnode);
        ozni_sema_refuse(s, &v);
      }
    }
    return unknown();
  }
  const ozni_node *rec = nd(s, rfile, rnode);
  ozni_index pnames[32], pnodes[32];
  value vals[32], shown[32];
  ozni_index shown_names[32];
  bool set[32], bad = false, unfit = false;
  uint32_t np = 0, nshown = 0, pos = 0;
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
  for (ozni_index arg = call->kind == OZNI_N_Call ? nd(s, s->file, callee)->next : 0; arg != 0;
       arg = nd(s, s->file, arg)->next) {
    const ozni_node *an = nd(s, s->file, arg);
    if (an->kind == OZNI_N_Annotation) {
      continue;
    }
    bool named = an->kind == OZNI_N_NamedArg;
    ozni_index vnode = named ? an->first : arg;
    value v = vnode != 0 ? ozni_sema_eval(s, vnode) : unknown();
    uint32_t k = np;
    if (named) {
      bool known = false;
      for (uint32_t j = 0; j < np; j++) {
        known = known || pnames[j] == an->text;
        k = pnames[j] == an->text && !set[j] ? j : k;
      }
      if (k == np && (!known || ozni_key_first(s->pr, s->file, nd(s, s->file, callee)->next, arg))) {
        ozni_str args[2] = {S(s, rec->text), S(s, an->text)};
        diag_node(s, known ? OZNI_D_NAM_duplicateArgument : OZNI_D_NAM_unknownArgument, s->file, an, args, 2);
      }
    } else {
      while (pos < np && set[pos]) {
        pos++;
      }
      k = pos;
      if (k == np) {
        ozni_str arg_name = S(s, rec->text);
        diag_node(s, OZNI_D_NAM_arity, s->file, an, &arg_name, 1);
      }
    }
    if (nshown < 32) {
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
      stype = servings_type(s, rfile, stype, &sfile);
    }
    if (vnode != 0 && !ozni_sema_sort_fits(s, ozni_sema_type_sort(s, sfile, stype, true), s->file, vnode, &v)) {
      ozni_sema_refuse(s, &v);
      bad = true;
      set[k] = true;
      continue;
    }
    if (v.kind == V_FOOD && s->dry == 0) {
      ozni_index ptype = field_type_node(s, rfile, pnodes[k]);
      match_verdict fits =
          ptype != 0 && v.f->file != NONE ? ozni_sema_matches(s, v.f, v.f, rfile, ptype, 0, 0) : MATCH_HOLDS;
      if (fits != MATCH_HOLDS) {
        ozni_index from = ozni_table_count(s->c->diags);
        ozni_str args[3] = {S(s, rec->text), S(s, pnames[k]), src_text(s, s->file, nd(s, s->file, vnode))};
        diag_node(s, OZNI_D_TYP_stateRequired, s->file, nd(s, s->file, vnode), args, 3);
        if (fits == MATCH_SOME) {
          ozni_sema_possible_since(s, from);
        }
        unfit = unfit || fits == MATCH_FAILS;
      }
      ozni_sema_consume(s, &v, s->file, vnode);
      ozni_sema_ir_source(s, v.f);
      food *copy = ozni_sema_food_copy(s, v.f);
      if (copy == nullptr) {
        return unknown();
      }
      copy->irn = v.f->irn;
      copy->irpart = v.f->irpart;
      copy->irdiv = v.f->irdiv;
      v.f = copy;
    }
    ozni_index tfile = rfile, ptype = field_type_node(s, rfile, pnodes[k]);
    if (str_is(S(s, pnames[k]), "servings")) {
      ptype = servings_type(s, rfile, ptype, &tfile);
    }
    if (v.kind == V_QTY && ptype != 0 && ozni_sema_dim_type(s, tfile, ptype)) {
      ozni_index qfile, qnode, qtrail, saved_trail = s->trail;
      bool *reported;
      if (ozni_sema_qty_site(s, s->file, vnode, &qfile, &qnode, &qtrail, &reported)) {
        s->trail = qtrail;
        bool fits = s->dry != 0 ? ozni_sema_check_dim(s, v.q, tfile, ptype, qfile, qnode)
                                : ozni_sema_check_qty(s, v.q, tfile, ptype, pnames[k], qfile, qnode);
        if (!fits) {
          v = unknown();
          unfit = true;
          if (reported != nullptr) {
            *reported = true;
          }
        }
        s->trail = saved_trail;
      }
    }
    if (assigned && v.kind == V_QTY && str_is(S(s, pnames[k]), "servings") && people_differ(diners, v.q)) {
      people_error(s, 0, vnode, diners, v.q);
    }
    vals[k] = v;
    set[k] = true;
  }
  if (bad || s->dry != 0) {
    return unknown();
  }
  value people = {.kind = V_QTY, .q = count_qty(diners)};
  uint32_t everyone;
  bool counted = assigned;
  if (!assigned && !s->entry_is_recipe && s->make_depth == 0) {
    if (ozni_sema_lookup_local(s, ozni_sema_intern(s, "people", 6), &people)) {
      counted = people.kind == V_QTY && people.q.known;
    } else if (ozni_sema_diners_list(s, &everyone) != 0) {
      people = (value){.kind = V_QTY, .q = count_qty(everyone)};
      counted = true;
    }
  }
  for (uint32_t k = 0; counted && k < np; k++) {
    if (set[k] || !str_is(S(s, pnames[k]), "servings")) {
      continue;
    }
    ozni_index tfile, ptype = servings_type(s, rfile, field_type_node(s, rfile, pnodes[k]), &tfile);
    bool fits = ptype == 0 || !ozni_sema_dim_type(s, tfile, ptype) ||
                ozni_sema_check_qty(s, people.q, tfile, ptype, pnames[k], s->file, mk->first);
    vals[k] = fits ? people : unknown();
    unfit = unfit || !fits;
    set[k] = true;
  }
  saved_entry saved = save_entry(s);
  ozni_table *outer_allergens = s->allergens;
  s->allergens = ozni_table_new(s->c->arena, sizeof(ozni_index));
  ozni_index outer_trail = s->trail, via = 0;
  if (ozni_table_push(s->c->trails, &(ozni_trail){{s->file, mk->span.start, mk->span.end}, s->trail}, &via)) {
    s->trail = via + 1;
  } else {
    s->c->oom = true;
  }
  s->quiet += unfit ? 1 : 0;
  s->make_depth++;
  s->file = rfile;
  s->mod = ozni_sema_mod_at_node(s, rfile, rnode);
  s->scope = ozni_table_new(s->c->arena, sizeof(binding));
  s->portions = ozni_table_new(s->c->arena, sizeof(food *));
  bool only_made = s->c->set.entry != nullptr && !ozni_sema_stands_alone(s, rfile, rnode);
  s->values = only_made ? ozni_table_new(s->c->arena, sizeof(tracked)) : nullptr;
  s->reqs = ozni_table_new(s->c->arena, sizeof(ozni_index));
  s->variant_acts = ozni_table_new(s->c->arena, sizeof(act_ref));
  s->last = unknown();
  s->last_node = 0;
  s->servings = (ozni_qty){0};
  s->servings_bad = s->options_servings_bad;
  s->is_entry = false;
  s->broken = false;
  bool outer_missed = s->kitchen_missed;
  s->kitchen_missed = false;
  value last = unknown();
  if (s->scope != nullptr && s->portions != nullptr && s->reqs != nullptr && s->variant_acts != nullptr) {
    for (uint32_t k = 0; k < np; k++) {
      if (set[k] && ozni_sema_first_name(pnames, k)) {
        ozni_sema_bind(s, pnames[k], vals[k]);
      }
    }
    for (ozni_index c = rec->first; c != 0; c = nd(s, rfile, c)->next) {
      if (nd(s, rfile, c)->kind == OZNI_N_Param) {
        ozni_sema_eval_param(s, rfile, c);
      } else if (nd(s, rfile, c)->kind == OZNI_N_Block) {
        ozni_sema_eval_block(s, c);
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
  s->trail = outer_trail;
  s->quiet -= unfit ? 1 : 0;
  s->make_depth--;
  bool nothing = !s->broken && last.kind != V_FOOD && last.kind != V_TUPLE;
  restore_entry(s, &saved);
  bool missed = s->kitchen_missed;
  s->kitchen_missed = outer_missed || missed;
  ozni_table *made_allergens = s->allergens;
  s->allergens = outer_allergens;
  ozni_index action = prefixed(s, "make ", rec->text);
  bool foods = last.kind == V_LIST && last.items != nullptr && ozni_table_count(last.items) > 0;
  for (ozni_index k = 0; foods && k < ozni_table_count(last.items); k++) {
    foods = ((const list_item *)ozni_table_get(last.items, k))->v.kind == V_FOOD;
  }
  if ((last.kind == V_TUPLE && last.items != nullptr) || foods) {
    food *outs[OZNI_LV_combineItems];
    uint32_t n = 0, cap = last.kind == V_TUPLE ? 9 : OZNI_LV_combineItems;
    if (foods && ozni_table_count(last.items) > cap) {
      ozni_limit_hit(s->c, OZNI_LI_combineItems);
    }
    for (ozni_index k = 0; k < ozni_table_count(last.items) && n < cap; k++) {
      const value *item =
          foods ? &((const list_item *)ozni_table_get(last.items, k))->v : ozni_table_get(last.items, k);
      food *o = item->kind == V_FOOD ? ozni_sema_food_copy(s, item->f) : nullptr;
      if (o == nullptr) {
        return unknown();
      }
      o->irn = item->f->irn;
      o->irpart = item->f->irpart;
      o->portion = true;
      made_from(s, o, made_allergens);
      if (!ozni_table_push(s->portions, &o, nullptr)) {
        s->c->oom = true;
      }
      outs[n++] = o;
    }
    ozni_index ref = ozni_sema_record_step(s, action, shown, nshown, shown_names, nullptr, outs, n);
    for (uint32_t k = 0; k < n; k++) {
      outs[k]->ir_from = ir_from;
      outs[k]->ir_to = ozni_table_count(s->ir.nodes);
    }
    return foods ? made_list(s, ref, outs, n) : ozni_sema_make_tuple(s, ref, outs, n);
  }
  if (last.kind != V_FOOD) {
    ozni_sema_record_step(s, action, shown, nshown, shown_names, nullptr, nullptr, 0);
    if (missed) {
      ozni_sema_leave_unevaluated(s);
    }
    return (value){.kind = nothing ? V_NONE : V_UNKNOWN, .skipped = missed};
  }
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
  o->ir_to = ozni_table_count(s->ir.nodes);
  return out;
}

value ozni_sema_eval_assemble(sema *s, const ozni_node *n, ozni_index at) {
  value items[16] = {};
  food *ins[16];
  ozni_index item_nodes[16];
  uint32_t k = 0, nin = 0;
  bool known = true;
  for (ozni_index c = n->first; c != 0 && k < 16; c = nd(s, s->file, c)->next) {
    if (nd(s, s->file, c)->kind == OZNI_N_Annotation) {
      continue;
    }
    items[k] = ozni_sema_eval(s, c);
    if (items[k].kind == V_FOOD && items[k].f != nullptr) {
      ozni_sema_consume(s, &items[k], s->file, c);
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
                       .first_input = ozni_table_count(s->ir.inputs),
                       .first_req = ozni_table_count(s->ir.reqs),
                       .file = s->file,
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
                          &node.unattended, &node.nreqs, &node.provisional);
  }
  ozni_buf_puts(&b, "]");
  node.text = ozni_sema_ir_text(s, &b);
  out->irn = ozni_sema_ir_add(s, node);
  ozni_sema_meta_push(s, out->irn, out, nullptr, nullptr, 0);
  plate_info info = {.irn = out->irn, .file = s->file, .nitems = nin};
  for (uint32_t i = 0; i < nin; i++) {
    info.items[i] = item_nodes[i];
  }
  if (s->assemble_infos != nullptr && out->irn != 0 && !ozni_table_push(s->assemble_infos, &info, nullptr)) {
    s->c->oom = true;
  }
  value v = {.kind = V_FOOD, .f = out};
  v.ref = ozni_sema_record_step(s, ozni_sema_intern(s, "assemble", 8), items, k, nullptr, out, nullptr, 0);
  return v;
}

value ozni_sema_eval_buy(sema *s, const ozni_node *n) {
  ozni_index tnode = n->first, qnode = tnode != 0 ? nd(s, s->file, tnode)->next : 0;
  if (tnode != 0 && ozni_sema_in_recipe_body(s) && ozni_sema_record_on(s, mod_at(s, s->mod))) {
    ozni_str arg = src_text(s, s->file, nd(s, s->file, tnode));
    diag_node(s, OZNI_D_REC_inlineIngredient, s->file, n, &arg, 1);
  }
  food *f = tnode != 0 ? ozni_sema_food_typed(s, s->file, tnode, true, 0) : nullptr;
  if (f == nullptr) {
    return unknown();
  }
  ozni_sema_food_unknown(s, f, nd(s, s->file, tnode)->text, n, nd(s, s->file, tnode)->span);
  if (qnode != 0) {
    value q = ozni_sema_eval(s, qnode);
    if (q.kind == V_QTY && q.q.known && !ozni_sema_amount_dims(s, q.q.d)) {
      ozni_str args[2] = {S(s, ozni_sema_dim_name_text(s, q.q.d)), S(s, named(s, LANG(Mass)))};
      diag_node(s, OZNI_D_TYP_dimension, s->file, nd(s, s->file, qnode), args, 2);
    } else if (q.kind == V_QTY && q.q.known) {
      f->amount = q.q;
    }
  }
  if (s->dry != 0) {
    return unknown();
  }
  s->step_no++;
  value out = {.kind = V_FOOD, .f = f, .ref = ozni_sema_step_ref(s)};
  ozni_buf ib = {.a = s->c->allocator};
  ozni_buf_puts(&ib, " : ");
  ozni_sema_put_food_line(s, &ib, f);
  ozni_str ty = src_text(s, s->file, nd(s, s->file, tnode));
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
      ozni_str q = src_text(s, s->file, nd(s, s->file, qnode));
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
  const ozni_node *an = nd(s, s->file, alt);
  const ozni_node *head = an->first != 0 ? nd(s, s->file, an->first) : nullptr;
  value local;
  if (an->kind == OZNI_N_Make && head != nullptr) {
    return head->kind != OZNI_N_Call ? head->text : head->first != 0 ? nd(s, s->file, head->first)->text : 0;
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
  for (ozni_index e = nd(s, s->ofile, diner)->first; e != 0; e = nd(s, s->ofile, e)->next) {
    const ozni_node *en = nd(s, s->ofile, e);
    if (en->kind != OZNI_N_Entry || !str_is(S(s, en->text), "picks") || en->first == 0 ||
        !ozni_key_first(s->pr, s->ofile, nd(s, s->ofile, diner)->first, e)) {
      continue;
    }
    for (ozni_index v = nd(s, s->ofile, en->first)->first; v != 0; v = nd(s, s->ofile, v)->next) {
      *refused =
          *refused || (nd(s, s->ofile, v)->kind == OZNI_N_Name && !ozni_sema_pickable(s, nd(s, s->ofile, v)->text));
    }
  }
  for (uint32_t j = 0; j < k; j++) {
    if (names[j] != 0 && picks_type(s, s->ofile, diner, names[j])) {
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
    ozni_str args[17] = {{wb.p, (uint32_t)wb.len}};
    for (uint32_t j = 0; j < k; j++) {
      args[j + 1] = names[j] != 0 ? S(s, names[j]) : src_text(s, s->file, nd(s, s->file, onodes[j]));
    }
    diag_node(s, OZNI_D_TYP_pickUnmatched, s->file, n, args, (uint16_t)(k + 1));
  }
  ozni_buf_discard(&wb);
}

value ozni_sema_eval_choose(sema *s, const ozni_node *n) {
  value opts[16];
  ozni_index onodes[16], names[16], ir_from[16], ir_to[16];
  uint64_t masks[16] = {0};
  uint32_t k = 0, counts[16] = {0}, total = 0, diners;
  for (ozni_index c = n->first; c != 0 && k < 16; c = nd(s, s->file, c)->next) {
    if (nd(s, s->file, c)->kind != OZNI_N_Annotation) {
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
    value pv;
    if (ozni_sema_lookup_local(s, ozni_sema_intern(s, "people", 6), &pv) && pv.kind == V_QTY && pv.q.known &&
        pv.q.v.lo.den == 1 && pv.q.v.lo.num > 0 && pv.q.v.lo.num < 100000) {
      total = (uint32_t)pv.q.v.lo.num;
    } else {
      total = 1;
    }
    for (uint32_t j = 0; j < k; j++) {
      counts[j] = total / k + (j < total % k ? 1 : 0);
    }
    if (s->is_entry) {
      char num[24];
      size_t len = 0;
      char rev[24];
      uint32_t v = total;
      do {
        rev[len++] = (char)('0' + v % 10);
        v /= 10;
      } while (v != 0);
      for (size_t i = 0; i < len; i++) {
        num[i] = rev[len - 1 - i];
      }
      ozni_str args[2] = {S(s, n->text), {num, (uint32_t)len}};
      diag_node(s, OZNI_D_ASM_evenChoice, s->file, n, args, 2);
    }
  }
  ozni_index start = ozni_table_count(s->ir.nodes);
  bool made[16];
  for (uint32_t j = 0; j < k; j++) {
    made[j] = people == 0 || counts[j] != 0;
    ir_from[j] = ir_to[j] = ozni_table_count(s->ir.nodes);
    opts[j] = unknown();
    if (!made[j]) {
      s->dry = 1;
      value unpicked = ozni_sema_eval(s, onodes[j]);
      s->dry = 0;
      if (unpicked.kind != V_FOOD) {
        ozni_sema_one_fits(s, SORT_FOOD, onodes[j], &unpicked);
      }
      continue;
    }
    s->alt_assigned = people != 0 && nd(s, s->file, onodes[j])->kind == OZNI_N_Make;
    s->alt_diners = counts[j];
    opts[j] = ozni_sema_eval(s, onodes[j]);
    s->alt_assigned = false;
    ir_to[j] = ozni_table_count(s->ir.nodes);
    if (opts[j].kind != V_FOOD && !ozni_sema_one_fits(s, SORT_FOOD, onodes[j], &opts[j])) {
      ozni_sema_mention(&opts[j]);
    }
  }
  if (people != 0) {
    uint64_t reported[16] = {0};
    for (ozni_index p = ozni_sema_diner_next(s, people, 0); p != 0; p = ozni_sema_diner_next(s, people, p)) {
      bool refused;
      uint32_t pick = diner_pick(s, p, names, k, &refused);
      ozni_index kinds[OZNI_LV_allergens];
      uint32_t nk = pick < k && opts[pick].kind == V_FOOD
                        ? ozni_sema_food_allergens(s, opts[pick].f, kinds, OZNI_LV_allergens)
                        : 0;
      for (uint32_t a = 0; a < nk; a++) {
        if ((reported[pick] >> a & 1) == 0 && ozni_sema_person_allergic(s, s->ofile, p, kinds[a])) {
          reported[pick] |= (uint64_t)1 << a;
          ozni_str args[2] = {S(s, kinds[a]), src_text(s, s->file, nd(s, s->file, onodes[pick]))};
          diag_node(s, OZNI_D_SAF_allergen, s->file, n, args, 2);
        }
      }
    }
    for (uint32_t j = 0; j < k && s->picks != nullptr; j++) {
      pick_range r = {ir_from[j], ir_to[j], masks[j]};
      if (r.end == r.first && opts[j].kind == V_FOOD) {
        r.first = opts[j].f->ir_from;
        r.end = opts[j].f->ir_to;
      }
      if (masks[j] != 0 && r.end > r.first && !ozni_table_push(s->picks, &r, nullptr)) {
        s->c->oom = true;
      }
    }
  }
  if (s->choices != nullptr) {
    choice ch = {start, n->text, ozni_table_count(s->choice_opts), 0};
    for (uint32_t j = 0; j < k; j++) {
      const ozni_node *on = nd(s, s->file, onodes[j]);
      ozni_index lab = on->first != 0 ? nd(s, s->file, on->first)->text : 0;
      if (on->kind == OZNI_N_Make && on->first != 0 && nd(s, s->file, on->first)->kind == OZNI_N_Call &&
          nd(s, s->file, on->first)->first != 0) {
        lab = nd(s, s->file, nd(s, s->file, on->first)->first)->text;
      }
      choice_opt co = {ir_to[j] > ir_from[j] ? ir_to[j] : 0, lab, counts[j]};
      if (opts[j].kind == V_FOOD) {
        co.irn = ozni_sema_ir_source(s, opts[j].f);
      }
      if (made[j]) {
        ch.nopts++;
        if (!ozni_table_push(s->choice_opts, &co, nullptr)) {
          s->c->oom = true;
        }
      }
    }
    if (!ozni_table_push(s->choices, &ch, nullptr)) {
      s->c->oom = true;
    }
  }
  s->step_no++;
  value out = {.kind = V_CHOICE,
               .ref = ozni_sema_step_ref(s),
               .items = ozni_table_new(s->c->arena, sizeof(chosen)),
               .choice = ++s->choice_no};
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
    if (ozni_sema_find_from(s, kfile, nd(s, kfile, c)->text, &tf, &tn) &&
        (nd(s, tf, tn)->kind == OZNI_N_Kind || nd(s, tf, tn)->kind == OZNI_N_Trait ||
         nd(s, tf, tn)->kind == OZNI_N_Vessel) &&
        ozni_sema_kind_is(s, tf, tn, name, depth + 1)) {
      return true;
    }
  }
  return false;
}

void ozni_sema_level_assumptions(sema *s, ozni_index file, const ozni_node *entry) {
  uint32_t start, end;
  name_span(entry, S(s, entry->text), &start, &end);
  if (s->level < 2) {
    ozni_sema_diag(s, OZNI_D_ASM_unlimitedEquipment, file, start, end, nullptr, 0);
  }
  for (ozni_index c = entry->first; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *cn = nd(s, file, c);
    ozni_index def = cn->kind == OZNI_N_Param && str_is(S(s, cn->text), "servings") ? field_default(s, file, c) : 0;
    ozni_index of;
    bool given = s->onode != 0 && options_value(s, cn->text, &of) != 0;
    if (def != 0 && nd(s, file, def)->kind != OZNI_N_Unstated && !given) {
      ozni_str arg = src_text(s, file, nd(s, file, def));
      ozni_sema_diag(s, OZNI_D_ASM_defaultServings, file, start, end, &arg, 1);
    }
  }
}

bool ozni_sema_record_on(const sema *s, const ozni_module *m) {
  const ozni_project *pr = s->pr;
  if (m->is_std || m->pkg != pr->root_pkg) {
    return false;
  }
  return s->c->set.record ||
         (pr->root_pkg != NONE && ((const ozni_package *)ozni_table_get(pr->packages, pr->root_pkg))->record);
}

void ozni_sema_servings_missing(sema *s, ozni_index file, const ozni_node *rec) {
  for (ozni_index c = rec->first; c != 0; c = nd(s, file, c)->next) {
    if (nd(s, file, c)->kind == OZNI_N_Param && str_is(S(s, nd(s, file, c)->text), "servings")) {
      return;
    }
  }
  uint32_t start, end;
  ozni_str name = S(s, rec->text);
  name_span(rec, name, &start, &end);
  ozni_sema_diag(s, OZNI_D_REC_servingsMissing, file, start, end, &name, 1);
}

uint8_t ozni_sema_servings_origin(sema *s, ozni_index file, const ozni_node *rec) {
  for (ozni_index c = rec->first; c != 0; c = nd(s, file, c)->next) {
    if (nd(s, file, c)->kind != OZNI_N_Param || !str_is(S(s, nd(s, file, c)->text), "servings")) {
      continue;
    }
    for (ozni_index v = nd(s, file, c)->first; v != 0; v = nd(s, file, v)->next) {
      if (nd(s, file, v)->kind == OZNI_N_Default && nd(s, file, v)->first != 0) {
        return nd(s, file, nd(s, file, v)->first)->kind == OZNI_N_Unstated ? RO_UNSTATED : RO_STATED;
      }
    }
  }
  return RO_NULL;
}

const char *const ozni_sema_part_names[] = {"heading", "ingredient", "step", "note"};
static const char *const not_recorded_kinds[] = {"toolPreparation", "pictureCaption", "purpose",       "advice",
                                                 "alternative",     "crossReference", "parallelAction", "other"};

int ozni_sema_not_recorded_kind(ozni_str name) {
  for (int k = 0; k < 8; k++) {
    if (name.len == strlen(not_recorded_kinds[k]) && memcmp(name.p, not_recorded_kinds[k], name.len) == 0) {
      return k;
    }
  }
  return -1;
}

static int part_index(ozni_str name) {
  for (int k = 0; k < 4; k++) {
    if (name.len == strlen(ozni_sema_part_names[k]) && memcmp(name.p, ozni_sema_part_names[k], name.len) == 0) {
      return k;
    }
  }
  return -1;
}

static bool whole_text(ozni_str t, uint64_t *out) {
  *out = 0;
  if (t.len == 0 || t.len > 9) {
    return false;
  }
  for (uint32_t k = 0; k < t.len; k++) {
    if (t.p[k] < '0' || t.p[k] > '9') {
      return false;
    }
    *out = *out * 10 + (uint64_t)(t.p[k] - '0');
  }
  return true;
}

static bool line_range(sema *s, ozni_index file, const ozni_node *v, uint64_t *lo, uint64_t *hi) {
  ozni_str text = S(s, v->text);
  if (v->kind == OZNI_N_Number) {
    bool ok = whole_text(text, lo);
    *hi = *lo;
    return ok;
  }
  if (v->kind != OZNI_N_NumberRange) {
    return false;
  }
  for (uint32_t k = 0; k + 1 < text.len; k++) {
    if (text.p[k] == '.' && text.p[k + 1] == '.') {
      return whole_text((ozni_str){text.p, k}, lo) && whole_text((ozni_str){text.p + k + 2, text.len - k - 2}, hi);
    }
  }
  (void)file;
  return false;
}

void ozni_sema_default_source(sema *s, ozni_index file, const ozni_node *rec, ozni_index *name, ozni_index *loc) {
  for (ozni_index c = rec->first; c != 0 && *name == 0; c = nd(s, file, c)->next) {
    if (!is_annotation(s, file, c, "source")) {
      continue;
    }
    for (ozni_index a = nd(s, file, c)->first; a != 0; a = nd(s, file, a)->next) {
      const ozni_node *an = nd(s, file, a);
      if (an->kind == OZNI_N_Name && a == nd(s, file, c)->first) {
        *name = an->text;
      } else if (an->kind == OZNI_N_NamedArg && str_is(S(s, an->text), "location")) {
        *loc = an->first;
      }
    }
    *loc = *name != 0 ? *loc : 0;
  }
}

bool ozni_sema_declared_lines(sema *s, ozni_index file, const ozni_node *rec, uint64_t counts[4]) {
  for (ozni_index c = rec->first; c != 0; c = nd(s, file, c)->next) {
    if (!is_annotation(s, file, c, "lines")) {
      continue;
    }
    counts[0] = counts[1] = counts[2] = counts[3] = 0;
    for (ozni_index a = nd(s, file, c)->first; a != 0; a = nd(s, file, a)->next) {
      const ozni_node *an = nd(s, file, a);
      int k = an->kind == OZNI_N_NamedArg ? part_index(S(s, an->text)) : -1;
      uint64_t lo, hi;
      if (k >= 0 && an->first != 0 && nd(s, file, an->first)->kind == OZNI_N_Number &&
          line_range(s, file, nd(s, file, an->first), &lo, &hi)) {
        counts[k] = lo;
      }
    }
    return true;
  }
  return false;
}

uint32_t ozni_sema_positions_of(sema *s, ozni_index file, ozni_index node, position *out, uint32_t cap) {
  uint32_t n = 0;
  for (ozni_index c = nd(s, file, node)->first; c != 0; c = nd(s, file, c)->next) {
    if (!is_annotation(s, file, c, "source") ||
        !ozni_annotation_first(s->pr, ozni_sema_mod_at_node(s, file, node), file, node, c)) {
      continue;
    }
    ozni_index src = 0;
    for (ozni_index a = nd(s, file, c)->first; a != 0; a = nd(s, file, a)->next) {
      const ozni_node *an = nd(s, file, a);
      if (an->kind == OZNI_N_Name && a == nd(s, file, c)->first) {
        src = an->text;
        continue;
      }
      uint64_t lo, hi;
      int k = an->kind == OZNI_N_NamedArg && an->first != 0 ? part_index(S(s, an->text)) : -1;
      if (k < 0 || !line_range(s, file, nd(s, file, an->first), &lo, &hi) || lo < 1 || lo > hi) {
        continue;
      }
      if (n < cap) {
        out[n++] = (position){src, k, lo, hi};
      }
    }
  }
  return n;
}

const char *const ozni_sema_supplied_kinds[] = {"ingredient", "amount", "split", "servings", "impliedStep", "other"};

static bool supplied_fits(int kind, supply_target target) {
  switch (kind) {
  case SK_INGREDIENT:
  case SK_AMOUNT:
  case SK_SPLIT:
    return target == ST_LINE;
  case SK_SERVINGS:
    return target == ST_HEADER;
  case SK_IMPLIED:
    return target == ST_STEP;
  default:
    return target != ST_OTHER;
  }
}

static bool written_amount(sema *s, ozni_index file, const ozni_node *item) {
  for (ozni_index c = item->first; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *cn = nd(s, file, c);
    if (cn->kind == OZNI_N_PerServing && cn->first != 0) {
      cn = nd(s, file, cn->first);
    }
    if (cn->kind == OZNI_N_Quantity || cn->kind == OZNI_N_Number || cn->kind == OZNI_N_NumberRange) {
      return true;
    }
  }
  return false;
}

static int supplied_kind(sema *s, ozni_index file, const ozni_node *ann) {
  if (ann->first == 0 || nd(s, file, ann->first)->kind != OZNI_N_Name) {
    return -1;
  }
  ozni_str name = S(s, nd(s, file, ann->first)->text);
  for (int k = 0; k < 6; k++) {
    if (name.len == strlen(ozni_sema_supplied_kinds[k]) && memcmp(name.p, ozni_sema_supplied_kinds[k], name.len) == 0) {
      return k;
    }
  }
  return -1;
}

ozni_index ozni_sema_supplied_reason(sema *s, ozni_index file, const ozni_node *ann) {
  for (ozni_index a = ann->first; a != 0; a = nd(s, file, a)->next) {
    const ozni_node *an = nd(s, file, a);
    if (an->kind == OZNI_N_NamedArg && str_is(S(s, an->text), "reason") && an->first != 0 &&
        nd(s, file, an->first)->kind == OZNI_N_String && S(s, nd(s, file, an->first)->text).len > 0) {
      return an->first;
    }
  }
  return 0;
}

static const char *supplied_problem(sema *s, ozni_index file, const ozni_node *ann, const ozni_node *target_node,
                                    supply_target target) {
  int kind = supplied_kind(s, file, ann);
  if (kind < 0) {
    return "kind";
  }
  if (ozni_sema_supplied_reason(s, file, ann) == 0) {
    return "reason";
  }
  if (!supplied_fits(kind, target)) {
    return "target";
  }
  if ((kind == SK_AMOUNT || kind == SK_SPLIT) && !written_amount(s, file, target_node)) {
    return "amount";
  }
  return nullptr;
}

ozni_index ozni_sema_supplied_mark(sema *s, ozni_index file, ozni_index node, supply_target target, int *kind) {
  ozni_index found = 0;
  uint32_t count = 0;
  for (ozni_index c = nd(s, file, node)->first; c != 0; c = nd(s, file, c)->next) {
    if (is_annotation(s, file, c, "supplied")) {
      found = c;
      count++;
    }
  }
  if (count != 1 || supplied_problem(s, file, nd(s, file, found), nd(s, file, node), target) != nullptr) {
    return 0;
  }
  *kind = supplied_kind(s, file, nd(s, file, found));
  return found;
}

static void mark_problem(sema *s, ozni_index file, const ozni_node *at, const char *annotation, const char *problem) {
  ozni_str args[2] = {{annotation, (uint32_t)strlen(annotation)}, {problem, (uint32_t)strlen(problem)}};
  diag_node(s, OZNI_D_TYP_recordMark, file, at, args, 2);
}

static bool makes_step(const sema *s, ozni_index file, ozni_index node) {
  for (ozni_index k = 0; s->rslots != nullptr && k < ozni_table_count(s->rslots); k++) {
    const rslot *r = ozni_table_get(s->rslots, k);
    if (r->slot == RS_STEP && r->file == file && r->src == node) {
      return true;
    }
  }
  return false;
}

static bool shares_position(sema *s, ozni_index file, ozni_index root, ozni_index item, const position *mine,
                            uint32_t nmine, uint32_t depth) {
  const ozni_node *n = nd(s, file, root);
  if (n->kind == OZNI_N_Item && root != item) {
    position other[64];
    uint32_t no = ozni_sema_positions_of(s, file, root, other, 64);
    for (uint32_t i = 0; i < nmine; i++) {
      for (uint32_t j = 0; j < no; j++) {
        if (mine[i].src == other[j].src && mine[i].part == other[j].part && mine[i].lo <= other[j].hi &&
            other[j].lo <= mine[i].hi) {
          return true;
        }
      }
    }
  }
  for (ozni_index c = n->first; depth < 64 && c != 0; c = nd(s, file, c)->next) {
    if (nd(s, file, c)->kind != OZNI_N_Annotation && shares_position(s, file, c, item, mine, nmine, depth + 1)) {
      return true;
    }
  }
  return false;
}

static void name_diag(sema *s, ozni_diag_id id, ozni_index file, const ozni_node *rec, ozni_str *args, uint16_t n) {
  uint32_t start, end;
  name_span(rec, S(s, rec->text), &start, &end);
  ozni_sema_diag(s, id, file, start, end, args, n);
}

static bool supplied_as(sema *s, ozni_index file, ozni_index node, supply_target target, int a, int b) {
  int kind = -1;
  return ozni_sema_supplied_mark(s, file, node, target, &kind) != 0 && (kind == a || kind == b);
}

static ozni_index first_step_label(const sema *s, ozni_index file, ozni_index node) {
  for (ozni_index k = 0; s->rslots != nullptr && k < ozni_table_count(s->rslots); k++) {
    const rslot *r = ozni_table_get(s->rslots, k);
    if (r->slot == RS_STEP && r->file == file && r->src == node) {
      return r->label;
    }
  }
  return 0;
}

static void missing_positions(sema *s, ozni_index file, ozni_index node, bool statement, uint32_t depth) {
  const ozni_node *n = nd(s, file, node);
  position ps[1];
  bool positioned = ozni_sema_positions_of(s, file, node, ps, 1) > 0;
  if (n->kind == OZNI_N_Item && !positioned && !supplied_as(s, file, node, ST_LINE, SK_INGREDIENT, SK_OTHER)) {
    ozni_str arg = S(s, n->text);
    diag_node(s, OZNI_D_REC_positionMissing, file, n, &arg, 1);
  } else if (n->kind == OZNI_N_Plate && !positioned && !supplied_as(s, file, node, ST_STEP, SK_IMPLIED, SK_OTHER)) {
    ozni_str arg = LANG_STR(plate);
    diag_node(s, OZNI_D_REC_positionMissing, file, n, &arg, 1);
  } else if (statement && n->kind != OZNI_N_Plate && !positioned && first_step_label(s, file, node) != 0 &&
             !supplied_as(s, file, node, ST_STEP, SK_IMPLIED, SK_OTHER)) {
    ozni_str arg = S(s, first_step_label(s, file, node));
    for (uint32_t k = ozni_sema_statement_count(s, file, node); k > 0; k--) {
      diag_node(s, OZNI_D_REC_positionMissing, file, n, &arg, 1);
    }
  }
  for (ozni_index c = n->first; depth < 64 && c != 0; c = nd(s, file, c)->next) {
    if (nd(s, file, c)->kind != OZNI_N_Annotation) {
      missing_positions(s, file, c, n->kind == OZNI_N_Block, depth + 1);
    }
  }
}

static void unknown_positions(sema *s, ozni_index file, ozni_index node, ozni_index dsrc, const uint64_t counts[4],
                              uint32_t depth) {
  const ozni_node *n = nd(s, file, node);
  if (is_annotation(s, file, node, "source") || is_annotation(s, file, node, "notRecorded")) {
    ozni_index src = is_annotation(s, file, node, "source") && n->first != 0 && nd(s, file, n->first)->kind == OZNI_N_Name
                         ? nd(s, file, n->first)->text
                         : 0;
    for (ozni_index a = n->first; (src == 0 || src == dsrc) && a != 0; a = nd(s, file, a)->next) {
      const ozni_node *an = nd(s, file, a);
      uint64_t lo, hi;
      int k = an->kind == OZNI_N_NamedArg && an->first != 0 ? part_index(S(s, an->text)) : -1;
      if (k < 0 || !line_range(s, file, nd(s, file, an->first), &lo, &hi) || lo < 1 || lo > hi || hi <= counts[k]) {
        continue;
      }
      uint64_t line = lo > counts[k] ? lo : counts[k] + 1;
      ozni_buf lb = {.a = s->c->allocator}, cb = {.a = s->c->allocator};
      ozni_buf_putu(&lb, line);
      ozni_buf_putu(&cb, counts[k]);
      ozni_str args[3] = {{ozni_sema_part_names[k], (uint32_t)strlen(ozni_sema_part_names[k])},
                          S(s, lb.failed ? 0 : ozni_sema_intern(s, lb.p != nullptr ? lb.p : "", lb.len)),
                          S(s, cb.failed ? 0 : ozni_sema_intern(s, cb.p != nullptr ? cb.p : "", cb.len))};
      ozni_buf_discard(&lb);
      ozni_buf_discard(&cb);
      diag_node(s, OZNI_D_REC_unknownPosition, file, nd(s, file, an->first), args, 3);
    }
    return;
  }
  for (ozni_index c = n->first; depth < 64 && c != 0; c = nd(s, file, c)->next) {
    unknown_positions(s, file, c, dsrc, counts, depth + 1);
  }
}

uint32_t ozni_sema_cover_lines(const sema *s, ozni_index file, ozni_index recnode, cover_line *out, uint32_t cap) {
  uint32_t n = 0;
  out[n++] = (cover_line){file, recnode};
  for (ozni_index k = 0; s->rslots != nullptr && k < ozni_table_count(s->rslots); k++) {
    const rslot *r = ozni_table_get(s->rslots, k);
    bool seen = r->src == 0 || r->slot == RS_DURATION;
    for (uint32_t i = 0; !seen && i < n; i++) {
      seen = out[i].file == r->file && out[i].node == r->src;
    }
    if (!seen && n < cap) {
      out[n++] = (cover_line){r->file, r->src};
    }
  }
  return n;
}

uint32_t ozni_sema_line_refs(sema *s, const cover_line *lines, uint32_t nlines, ozni_index dsrc, int part,
                             uint64_t line) {
  uint32_t refs = 0;
  for (uint32_t i = 0; i < nlines; i++) {
    position ps[64];
    uint32_t np = ozni_sema_positions_of(s, lines[i].file, lines[i].node, ps, 64);
    bool hit = false;
    for (uint32_t j = 0; j < np; j++) {
      hit = hit || ((ps[j].src == 0 || ps[j].src == dsrc) && ps[j].part == part && ps[j].lo <= line && line <= ps[j].hi);
    }
    refs += hit ? 1 : 0;
  }
  return refs;
}

uint32_t ozni_sema_not_recorded_at(sema *s, ozni_index file, const ozni_node *rec, int part, uint64_t line,
                                   ozni_index *anns, uint32_t cap) {
  uint32_t n = 0;
  for (ozni_index c = rec->first; c != 0; c = nd(s, file, c)->next) {
    if (!is_annotation(s, file, c, "notRecorded")) {
      continue;
    }
    bool hit = false;
    for (ozni_index a = nd(s, file, c)->first; a != 0; a = nd(s, file, a)->next) {
      const ozni_node *an = nd(s, file, a);
      uint64_t lo, hi;
      hit = hit || (an->kind == OZNI_N_NamedArg && an->first != 0 && part_index(S(s, an->text)) == part &&
                    line_range(s, file, nd(s, file, an->first), &lo, &hi) && lo <= line && line <= hi);
    }
    if (hit && n < cap) {
      anns[n++] = c;
    }
  }
  return n;
}

bool ozni_sema_coverage_of(sema *s, ozni_index file, ozni_index recnode, coverage *cv) {
  cv->rec = nd(s, file, recnode);
  ozni_index dloc = 0;
  cv->dsrc = 0;
  ozni_sema_default_source(s, file, cv->rec, &cv->dsrc, &dloc);
  if (!ozni_sema_declared_lines(s, file, cv->rec, cv->counts)) {
    return false;
  }
  cv->nlines = ozni_sema_cover_lines(s, file, recnode, cv->lines, 512);
  return true;
}

void ozni_sema_check_coverage(sema *s, ozni_index file, ozni_index recnode) {
  coverage cv;
  if (!ozni_sema_coverage_of(s, file, recnode, &cv)) {
    return;
  }
  for (int part = 0; part < 4; part++) {
    for (uint64_t line = 1; line <= cv.counts[part] && line <= 10000; line++) {
      uint32_t refs = ozni_sema_line_refs(s, cv.lines, cv.nlines, cv.dsrc, part, line);
      ozni_index anns[16];
      if (refs > 0 || ozni_sema_not_recorded_at(s, file, cv.rec, part, line, anns, 16) > 0) {
        continue;
      }
      ozni_buf lb = {.a = s->c->allocator};
      ozni_buf_putu(&lb, line);
      ozni_str args[2] = {{ozni_sema_part_names[part], (uint32_t)strlen(ozni_sema_part_names[part])},
                          S(s, lb.failed ? 0 : ozni_sema_intern(s, lb.p != nullptr ? lb.p : "", lb.len))};
      ozni_buf_discard(&lb);
      name_diag(s, OZNI_D_REC_uncoveredLine, file, cv.rec, args, 2);
    }
  }
}

void ozni_sema_check_positions(sema *s, ozni_index file, ozni_index recnode) {
  const ozni_node *rec = nd(s, file, recnode);
  ozni_index dsrc = 0, dloc = 0;
  ozni_sema_default_source(s, file, rec, &dsrc, &dloc);
  uint64_t counts[4];
  bool lines = ozni_sema_declared_lines(s, file, rec, counts);
  ozni_str name = S(s, rec->text);
  if (dsrc == 0 || !lines) {
    name_diag(s, OZNI_D_REC_sourceMissing, file, rec, &name, 1);
  }
  position ps[1];
  if (ozni_sema_servings_origin(s, file, rec) == RO_STATED && ozni_sema_positions_of(s, file, recnode, ps, 1) == 0 &&
      !supplied_as(s, file, recnode, ST_HEADER, SK_SERVINGS, SK_SERVINGS)) {
    ozni_str arg = {"servings", 8};
    name_diag(s, OZNI_D_REC_positionMissing, file, rec, &arg, 1);
  }
  for (ozni_index c = rec->first; c != 0; c = nd(s, file, c)->next) {
    if (nd(s, file, c)->kind != OZNI_N_Annotation) {
      missing_positions(s, file, c, false, 0);
    }
  }
  if (lines) {
    unknown_positions(s, file, recnode, dsrc, counts, 0);
  }
}

void ozni_sema_check_supplied_marks(sema *s, ozni_index file, ozni_index recnode, ozni_index node, bool statement,
                                    uint32_t depth) {
  const ozni_node *n = nd(s, file, node);
  supply_target target = node == recnode               ? ST_HEADER
                         : n->kind == OZNI_N_Item      ? ST_LINE
                         : n->kind == OZNI_N_Plate || statement ? ST_STEP
                                                        : ST_OTHER;
  uint32_t count = 0;
  for (ozni_index c = n->first; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *an = nd(s, file, c);
    if (!is_annotation(s, file, c, "supplied")) {
      continue;
    }
    if (++count > 1) {
      continue;
    }
    const char *problem = supplied_problem(s, file, an, n, target);
    int kind = supplied_kind(s, file, an);
    if (problem == nullptr && kind == SK_IMPLIED && n->kind != OZNI_N_Plate && !makes_step(s, file, node)) {
      problem = "target";
    }
    if (problem == nullptr && kind == SK_SPLIT) {
      position mine[64];
      uint32_t nmine = ozni_sema_positions_of(s, file, node, mine, 64);
      if (!shares_position(s, file, recnode, node, mine, nmine, 0)) {
        problem = "split";
      }
    }
    if (problem != nullptr) {
      mark_problem(s, file, an, "supplied", problem);
    }
  }
  for (ozni_index c = n->first; depth < 64 && c != 0; c = nd(s, file, c)->next) {
    if (nd(s, file, c)->kind != OZNI_N_Annotation) {
      ozni_sema_check_supplied_marks(s, file, recnode, c, n->kind == OZNI_N_Block, depth + 1);
    }
  }
}

void ozni_sema_check_source_marks(sema *s, ozni_index file, ozni_index node, bool header) {
  const ozni_node *n = nd(s, file, node);
  if (n->kind == OZNI_N_Annotation && str_is(S(s, n->text), "lines") && header) {
    for (ozni_index a = n->first; a != 0; a = nd(s, file, a)->next) {
      const ozni_node *an = nd(s, file, a);
      uint64_t lo, hi;
      if (an->kind != OZNI_N_NamedArg || part_index(S(s, an->text)) < 0) {
        mark_problem(s, file, an, "lines", "part");
      } else if (an->first == 0 || nd(s, file, an->first)->kind != OZNI_N_Number ||
                 !line_range(s, file, nd(s, file, an->first), &lo, &hi)) {
        mark_problem(s, file, an->first != 0 ? nd(s, file, an->first) : an, "lines", "number");
      }
    }
  } else if (n->kind == OZNI_N_Annotation && str_is(S(s, n->text), "notRecorded") && header) {
    bool has_kind = false, has_reason = false, other = false;
    for (ozni_index a = n->first; a != 0; a = nd(s, file, a)->next) {
      const ozni_node *an = nd(s, file, a);
      ozni_str arg = an->kind == OZNI_N_NamedArg ? S(s, an->text) : (ozni_str){"", 0};
      uint64_t lo, hi;
      if (an->kind == OZNI_N_NamedArg && str_is(arg, "kind")) {
        has_kind = an->first != 0 && nd(s, file, an->first)->kind == OZNI_N_Name &&
                   ozni_sema_not_recorded_kind(S(s, nd(s, file, an->first)->text)) >= 0;
        other = has_kind && str_is(S(s, nd(s, file, an->first)->text), "other");
      } else if (an->kind == OZNI_N_NamedArg && str_is(arg, "reason")) {
        has_reason = an->first != 0 && nd(s, file, an->first)->kind == OZNI_N_String &&
                     S(s, nd(s, file, an->first)->text).len > 0;
      } else if (an->kind != OZNI_N_NamedArg || part_index(arg) < 0) {
        mark_problem(s, file, an, "notRecorded", "part");
      } else if (an->first == 0 || !line_range(s, file, nd(s, file, an->first), &lo, &hi) || lo < 1) {
        mark_problem(s, file, an->first != 0 ? nd(s, file, an->first) : an, "notRecorded", "number");
      } else if (lo > hi) {
        mark_problem(s, file, nd(s, file, an->first), "notRecorded", "range");
      }
    }
    if (!has_kind) {
      mark_problem(s, file, n, "notRecorded", "kind");
    } else if (other && !has_reason) {
      mark_problem(s, file, n, "notRecorded", "reason");
    }
  } else if (n->kind == OZNI_N_Annotation && str_is(S(s, n->text), "source")) {
    bool placed = false;
    for (ozni_index a = n->first; a != 0; a = nd(s, file, a)->next) {
      placed = placed || nd(s, file, a)->kind == OZNI_N_NamedArg;
    }
    for (ozni_index a = n->first; a != 0; a = nd(s, file, a)->next) {
      const ozni_node *an = nd(s, file, a);
      ozni_index sf, sn;
      if (an->kind == OZNI_N_Name && a == n->first) {
        if (placed && (!ozni_sema_find_def(s, an->text, &sf, &sn) || nd(s, sf, sn)->kind != OZNI_N_Source)) {
          ozni_str arg = S(s, an->text);
          diag_node(s, OZNI_D_NAM_undefined, file, an, &arg, 1);
        }
        continue;
      }
      if (an->kind == OZNI_N_NamedArg && str_is(S(s, an->text), "location")) {
        continue;
      }
      uint64_t lo, hi;
      if (an->kind != OZNI_N_NamedArg || part_index(S(s, an->text)) < 0) {
        mark_problem(s, file, an, "source", "part");
      } else if (an->first == 0 || !line_range(s, file, nd(s, file, an->first), &lo, &hi) || lo < 1) {
        mark_problem(s, file, an->first != 0 ? nd(s, file, an->first) : an, "source", "number");
      } else if (lo > hi) {
        mark_problem(s, file, nd(s, file, an->first), "source", "range");
      }
    }
  }
  if (n->kind == OZNI_N_Annotation) {
    return;
  }
  for (ozni_index c = n->first; c != 0; c = nd(s, file, c)->next) {
    ozni_sema_check_source_marks(s, file, c, header && nd(s, file, c)->kind == OZNI_N_Annotation);
  }
}

typedef enum takes_kind { TT_DIM, TT_OTHER, TT_SILENT } takes_kind;

typedef struct takes_type {
  takes_kind kind;
  ozni_dimvec d;
  ozni_str other;
} takes_type;

static takes_type takes_type_of(sema *s, ozni_index file, ozni_index e, ozni_index afile, ozni_index anode);

static takes_type takes_same(sema *s, ozni_index file, ozni_index a0, ozni_index a1, ozni_index afile,
                             ozni_index anode) {
  takes_type l = takes_type_of(s, file, a0, afile, anode), r = takes_type_of(s, file, a1, afile, anode);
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

static takes_type takes_type_of(sema *s, ozni_index file, ozni_index e, ozni_index afile, ozni_index anode) {
  const ozni_node *n = nd(s, file, e);
  takes_type out = {TT_OTHER, {{0}}, src_text(s, file, n)};
  ozni_index a0 = n->first, a1 = a0 != 0 ? nd(s, file, a0)->next : 0;
  ozni_str op = S(s, n->text);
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
      }
      break;
    }
  } else if (n->kind == OZNI_N_Unary && str_is(op, "-") && a0 != 0) {
    return takes_type_of(s, file, a0, afile, anode);
  } else if (a1 != 0 && (n->kind == OZNI_N_Range || (n->kind == OZNI_N_Binary && (str_is(op, "+") || str_is(op, "-"))))) {
    return takes_same(s, file, a0, a1, afile, anode);
  } else if (a1 != 0 && n->kind == OZNI_N_Binary && (str_is(op, "*") || str_is(op, "/"))) {
    takes_type l = takes_type_of(s, file, a0, afile, anode), r = takes_type_of(s, file, a1, afile, anode);
    if (l.kind != TT_DIM || r.kind != TT_DIM) {
      return l.kind != TT_DIM ? l : r;
    }
    out.kind = TT_DIM;
    out.d = dims_combine(l.d, r.d, str_is(op, "*") ? 1 : -1);
  } else if (n->kind == OZNI_N_Call && a1 != 0 && nd(s, file, a0)->kind == OZNI_N_Name) {
    ozni_str fn = S(s, nd(s, file, a0)->text);
    ozni_index a2 = nd(s, file, a1)->next;
    if ((str_is(fn, "min") || str_is(fn, "max")) && a2 != 0) {
      return takes_same(s, file, a1, a2, afile, anode);
    }
    if (str_is(fn, "ceil") || str_is(fn, "floor")) {
      return takes_type_of(s, file, a1, afile, anode);
    }
    int made = str_is(fn, "volume") ? dim_named(s, LANG(Volume)) : -1;
    if (str_is(fn, "len")) {
      out.kind = TT_DIM;
    } else if (made >= 0) {
      out.kind = TT_DIM;
      out.d.e[made] = 1;
    }
  }
  return out;
}

bool ozni_sema_diag_inside(const sema *s, ozni_index file, const ozni_node *n) {
  for (ozni_index k = 0; k < ozni_table_count(s->c->diags); k++) {
    const ozni_diag *d = ozni_table_get(s->c->diags, k);
    if (d->span.file == file && d->span.start >= n->span.start && d->span.end <= n->span.end) {
      return true;
    }
  }
  return false;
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
  bool needed = ozni_sema_takes_in(s, file, anode) == 0 && !field_on(s, file, anode, "combine") &&
                !str_is(name, LANG(clean)) && !str_is(name, LANG(wipe));
  for (ozni_index c = an->first; c != 0; c = nd(s, file, c)->next) {
    needed = needed && nd(s, file, c)->kind != OZNI_N_Steps;
  }
  if (!needed) {
    return;
  }
  act_ref vars[32];
  uint32_t start, end, nv = ozni_sema_variant_list(s, file, anode, vars, 32);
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
    s->mod = mi;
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
  ozni_index ps = ozni_sema_child_section(s, file, decl, "parts");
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

void ozni_sema_load_rules(sema *s) {
  s->wrules = ozni_table_new(s->c->arena, sizeof(wrule));
  if (s->wrules == nullptr) {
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
        for (ozni_index k = 0; k < ozni_table_count(s->wrules) && !done; k++) {
          wrule *old = ozni_table_at(s->wrules, k);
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
        if (!done && !ozni_table_push(s->wrules, &r, nullptr)) {
          s->c->oom = true;
        }
      }
    }
  }
}

ozni_str ozni_sema_check_form(sema *s, ozni_index file, const ozni_node *cn) {
  const ozni_node *expr = cn->first != 0 ? nd(s, file, cn->first) : nullptr;
  if (expr == nullptr) {
    return (ozni_str){"", 0};
  }
  ozni_str op = expr->kind == OZNI_N_Binary ? S(s, expr->text) : src_text(s, file, expr);
  if (!str_is(op, "<") && !str_is(op, "<=") && !str_is(op, ">") && !str_is(op, ">=")) {
    return op;
  }
  ozni_str sev = S(s, cn->text3);
  if (cn->text3 != 0 && !str_is(sev, "warn") && !str_is(sev, "info") && !str_is(sev, "error")) {
    return sev;
  }
  return (ozni_str){nullptr, 0};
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
          if (dish_operand(s, m->file, o) == READ_NONE) {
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

bool ozni_sema_quantity_param(sema *s, ozni_index afile, ozni_index pnode) {
  ozni_index ptype = field_type_node(s, afile, pnode), range, ef, en;
  if (ptype == 0) {
    return false;
  }
  const ozni_node *bn = nd(s, afile, ozni_sema_base_type(s, afile, ptype, &range));
  return bn->kind == OZNI_N_TypeRef &&
         (ozni_sema_dim_index(s, bn->text) >= 0 ||
          (ozni_sema_find_from(s, afile, bn->text, &ef, &en) && nd(s, ef, en)->kind == OZNI_N_Enum));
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
  ozni_index pnodes[32];
  bool set[32];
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
    mark_problem(s, file, n, str_is(S(s, n->text), "lines") ? "lines" : "notRecorded", "target");
  } else if (n->kind == OZNI_N_Annotation && str_is(S(s, n->text), "supplied") && !in_recipe) {
    mark_problem(s, file, n, "supplied", "target");
  } else if (n->kind == OZNI_N_Annotation && str_is(S(s, n->text), "cue") && pk != OZNI_N_Enum) {
    mark_problem(s, file, n, "cue", "target");
  }
  for (ozni_index c = n->first; depth < 256 && c != 0; c = nd(s, file, c)->next) {
    check_mark_targets(s, file, c, node, in_recipe || n->kind == OZNI_N_Recipe, depth + 1);
  }
}

static void check_defaults(sema *s, ozni_index file, ozni_index decl, bool runnable) {
  for (ozni_index c = nd(s, file, decl)->first; c != 0; c = nd(s, file, c)->next) {
    if (nd(s, file, c)->kind == OZNI_N_Param) {
      default_fits(s, file, c, runnable);
    }
  }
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
         (n->kind == OZNI_N_Section && str_is(S(s, n->text), "estimates"));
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

void ozni_sema_check_definitions(sema *s, bool std) {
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
    s->mod = mi;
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
      bool runnable = k == OZNI_N_Recipe || k == OZNI_N_Menu;
      if (k == OZNI_N_Action || k == OZNI_N_Alias || runnable) {
        ozni_sema_check_value_args(s, m->file, an);
      }
      if (k == OZNI_N_Action || runnable) {
        check_defaults(s, m->file, an, runnable);
      }
      ozni_table *serves = runnable ? ozni_table_new(s->c->arena, sizeof(ozni_index)) : nullptr;
      if (serves != nullptr) {
        check_serving(s, m->file, an, serves, 0);
      }
    }
  }
  ozni_sema_check_duplicates(s, std);
}

typedef struct {
  ozni_index file, node;
} reached_ref;

bool ozni_sema_entry_listed(ozni_table *refs, ozni_index file, ozni_index node) {
  for (ozni_index i = 0; i < ozni_table_count(refs); i++) {
    const reached_ref *r = ozni_table_get(refs, i);
    if (r->file == file && r->node == node) {
      return true;
    }
  }
  return false;
}

static void entry_makes(sema *s, ozni_table *refs, ozni_index file, ozni_index node, uint32_t depth) {
  if (depth > 256) {
    return;
  }
  for (ozni_index c = nd(s, file, node)->first; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *cn = nd(s, file, c);
    ozni_index call = cn->kind == OZNI_N_Make ? cn->first : 0;
    ozni_index callee = call != 0 && nd(s, file, call)->kind == OZNI_N_Call ? nd(s, file, call)->first : call;
    ozni_index df, dn;
    ozni_index cname = callee != 0 ? ozni_sema_callee_name(s, file, callee) : 0;
    if (cname != 0 && ozni_sema_find_from(s, file, cname, &df, &dn) &&
        (nd(s, df, dn)->kind == OZNI_N_Recipe || nd(s, df, dn)->kind == OZNI_N_Menu) &&
        !ozni_sema_entry_listed(refs, df, dn)) {
      reached_ref r = {df, dn};
      if (!ozni_table_push(refs, &r, nullptr)) {
        s->c->oom = true;
        return;
      }
    }
    entry_makes(s, refs, file, c, depth + 1);
  }
}

ozni_table *ozni_sema_entry_reached(sema *s) {
  ozni_table *refs = ozni_table_new(s->c->arena, sizeof(reached_ref));
  if (refs == nullptr) {
    s->c->oom = true;
    return nullptr;
  }
  for (ozni_index mi = 0; mi < ozni_table_count(s->pr->modules); mi++) {
    const ozni_module *m = mod_at(s, mi);
    for (ozni_index d = 0; !m->is_std && d < ozni_table_count(m->defs); d++) {
      const ozni_def *e = ozni_table_get(m->defs, d);
      ozni_node_kind k = nd(s, m->file, e->node)->kind;
      if ((k == OZNI_N_Recipe || k == OZNI_N_Menu) && ozni_project_is_entry(s->pr, mi, e->node)) {
        reached_ref r = {m->file, e->node};
        if (!ozni_table_push(refs, &r, nullptr)) {
          s->c->oom = true;
          return nullptr;
        }
      }
    }
  }
  for (ozni_index i = 0; i < ozni_table_count(refs) && !s->c->oom; i++) {
    const reached_ref *r = ozni_table_get(refs, i);
    entry_makes(s, refs, r->file, r->node, 0);
  }
  return refs;
}

static int trail_order(const ozni_ctx *c, ozni_index a, ozni_index b) {
  while (a != b && a != 0 && b != 0) {
    const ozni_trail *x = ozni_table_get(c->trails, a - 1), *y = ozni_table_get(c->trails, b - 1);
    if (x->span.file != y->span.file) {
      return x->span.file < y->span.file ? -1 : 1;
    }
    if (x->span.start != y->span.start) {
      return x->span.start < y->span.start ? -1 : 1;
    }
    if (x->span.end != y->span.end) {
      return x->span.end < y->span.end ? -1 : 1;
    }
    a = x->prev;
    b = y->prev;
  }
  return a == b ? 0 : a == 0 ? -1 : 1;
}

static int said_order(const ozni_ctx *c, ozni_index a, ozni_index b) {
  const ozni_diag *x = ozni_table_get(c->diags, a), *y = ozni_table_get(c->diags, b);
  const uint64_t xs[7] = {x->id, x->span.file, x->span.start, x->span.end, x->nargs, x->code_text, x->name_text};
  const uint64_t ys[7] = {y->id, y->span.file, y->span.start, y->span.end, y->nargs, y->code_text, y->name_text};
  for (uint32_t k = 0; k < 7; k++) {
    if (xs[k] != ys[k]) {
      return xs[k] < ys[k] ? -1 : 1;
    }
  }
  for (uint16_t k = 0; k < x->nargs; k++) {
    ozni_index p = *(const ozni_index *)ozni_table_get(c->diag_args, x->args + k);
    ozni_index q = *(const ozni_index *)ozni_table_get(c->diag_args, y->args + k);
    if (p != q) {
      return p < q ? -1 : 1;
    }
  }
  return 0;
}

static void sort_said(const ozni_ctx *c, ozni_index *v, ozni_index *tmp, size_t n) {
  if (n < 2) {
    return;
  }
  size_t h = n / 2, i = 0, j = h, k = 0;
  sort_said(c, v, tmp, h);
  sort_said(c, v + h, tmp, n - h);
  while (i < h || j < n) {
    int order = i == h ? 1 : j == n ? -1 : said_order(c, v[i], v[j]);
    if (order == 0) {
      const ozni_diag *x = ozni_table_get(c->diags, v[i]), *y = ozni_table_get(c->diags, v[j]);
      order = trail_order(c, x->trail, y->trail);
    }
    tmp[k++] = order <= 0 ? v[i++] : v[j++];
  }
  for (k = 0; k < n; k++) {
    v[k] = tmp[k];
  }
}

void ozni_sema_report_once(ozni_ctx *c) {
  ozni_index n = ozni_table_count(c->diags), kept = 0;
  ozni_index *v = ozni_arena_alloc(c->arena, ((size_t)n + 1) * 2 * sizeof *v);
  bool *again = ozni_arena_alloc(c->arena, (size_t)n + 1);
  if (v == nullptr || again == nullptr) {
    c->oom = true;
    return;
  }
  for (ozni_index i = 0; i < n; i++) {
    v[i] = i;
    again[i] = false;
  }
  sort_said(c, v, v + n, n);
  bool plain = false;
  for (ozni_index i = 0; i < n; i++) {
    const ozni_diag *d = ozni_table_get(c->diags, v[i]);
    if (i == 0 || said_order(c, v[i - 1], v[i]) != 0) {
      plain = d->trail == 0;
      continue;
    }
    const ozni_diag *before = ozni_table_get(c->diags, v[i - 1]);
    again[v[i]] = plain || trail_order(c, before->trail, d->trail) == 0;
  }
  for (ozni_index i = 0; i < n; i++) {
    if (!again[i]) {
      *(ozni_diag *)ozni_table_at(c->diags, kept++) = *(const ozni_diag *)ozni_table_get(c->diags, i);
    }
  }
  ozni_table_truncate(c->diags, kept);
}
