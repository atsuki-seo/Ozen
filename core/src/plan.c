/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include <string.h>

#include "estimate.h"
#include "lang.h"
#include "plan.h"
#include "sema.h"
#include "sema_int.h"
#include "text.h"

static const until_mark *until_of(const sema *s, ozni_index irn) {
  const until_mark *um = nullptr;
  for (ozni_index m = 0; s->irb.until_marks != nullptr && m < ozni_table_count(s->irb.until_marks); m++) {
    const until_mark *mm = ozni_table_get(s->irb.until_marks, m);
    um = mm->irn == irn ? mm : um;
  }
  return um;
}

static bool until_marked(const sema *s, ozni_index irn) {
  const until_mark *um = until_of(s, irn);
  return um != nullptr && um->value != 0;
}

static ozni_index capitalized(sema *s, ozni_index name) {
  ozni_str nm = S(s, name);
  char buf[256];
  if (nm.len == 0 || nm.len >= sizeof buf) {
    return name;
  }
  ozni_copy(buf, nm.p, nm.len);
  if (buf[0] >= 'a' && buf[0] <= 'z') {
    buf[0] = (char)(buf[0] - 'a' + 'A');
  }
  return ozni_sema_intern(s, buf, nm.len);
}

static_assert(OZNI_LANG_N_cleaning == 4 && OZNI_CLEAN_NONE == 0 &&
              LANG_INDEX(cleaning, none, rinse) == OZNI_CLEAN_RINSE &&
              LANG_INDEX(cleaning, none, wash) == OZNI_CLEAN_WASH &&
              LANG_INDEX(cleaning, none, soakThenWash) == OZNI_CLEAN_SOAK_WASH);

static_assert(OZNI_LANG_N_Cleanup == 3 && OZNI_CLEANUP_NONE == 0 &&
              LANG_INDEX(Cleanup, none, beforeMeal) == OZNI_CLEANUP_BEFORE_MEAL &&
              LANG_INDEX(Cleanup, none, afterMeal) == OZNI_CLEANUP_AFTER_MEAL);

static ozni_index unit_label(sema *s, ozni_index entry, uint32_t number) {
  ozni_str en = S(s, entry);
  char buf[160];
  if (en.len + 12 > sizeof buf) {
    return entry;
  }
  ozni_copy(buf, en.p, en.len);
  size_t len = en.len;
  buf[len++] = '#';
  char rev[12];
  size_t nd_len = 0;
  do {
    rev[nd_len++] = (char)('0' + number % 10);
    number /= 10;
  } while (number != 0);
  while (nd_len > 0) {
    buf[len++] = rev[--nd_len];
  }
  return ozni_sema_intern(s, buf, len);
}

static bool kind_prop(sema *s, ozni_index kfile, ozni_index knode, ozni_field_id key, ozni_qty *out, uint32_t depth) {
  if (depth > 16) {
    return false;
  }
  if (ozni_sema_prop_at(s, kfile, ozni_sema_section_field(s, kfile, knode, OZNI_F_kind_props, key), out)) {
    return true;
  }
  for (ozni_index c = nd(s, kfile, knode)->first; c != 0; c = nd(s, kfile, c)->next) {
    ozni_index tf, tn;
    if (nd(s, kfile, c)->kind == OZNI_N_TypeRef && ozni_sema_find_from(s, kfile, nd(s, kfile, c)->text, &tf, &tn) &&
        nd(s, tf, tn)->kind == OZNI_N_Kind && kind_prop(s, tf, tn, key, out, depth + 1)) {
      return true;
    }
  }
  return false;
}

static const kentry *unit_entry(sema *s, const sched_unit *su) {
  for (ozni_index k = 0; k < ozni_table_count(s->config.kentries); k++) {
    const kentry *e = ozni_table_get(s->config.kentries, k);
    if (e->name == su->entry) {
      return e;
    }
  }
  return nullptr;
}

static uint32_t fitting_units(sema *s, const ozni_table *units, ozni_table *lists, ozni_index first, uint32_t n,
                              uint32_t same, const ozni_ir_req *req, const ozni_ir_node *node) {
  uint32_t holding = 0, best = UINT32_MAX;
  ozni_qty load = {0}, cap = {0}, best_cap = {0}, best_load = {0};
  for (uint32_t i = 0; i < n; i++) {
    const sched_unit *su = ozni_table_get(units, *(const uint32_t *)ozni_table_get(lists, first + i));
    if (ozni_sema_unit_holds(s, unit_entry(s, su), req, &load, &cap)) {
      holding++;
    } else if (best == UINT32_MAX || ozni_rat_cmp(cap.v.lo, best_cap.v.lo) > 0) {
      best = i;
      best_cap = cap;
      best_load = load;
    }
  }
  if (best == UINT32_MAX || (holding > 0 && holding <= same)) {
    return n;
  }
  uint32_t kept = 0;
  for (uint32_t i = 0; i < n; i++) {
    uint32_t u = *(const uint32_t *)ozni_table_get(lists, first + i);
    const sched_unit *su = ozni_table_get(units, u);
    bool holds = ozni_sema_unit_holds(s, unit_entry(s, su), req, &load, &cap);
    if (holding > 0 ? holds : ozni_rat_cmp(cap.v.lo, best_cap.v.lo) == 0) {
      *(uint32_t *)ozni_table_at(lists, first + kept) = u;
      kept++;
    }
  }
  ozni_table_truncate(lists, first + kept);
  if (holding == 0 && node->src != 0) {
    const sched_unit *su = ozni_table_get(units, *(const uint32_t *)ozni_table_get(lists, first));
    ozni_buf lb = {.a = s->c->allocator}, cb = {.a = s->c->allocator};
    ozni_sema_put_qty_arg(s, &lb, best_load);
    ozni_sema_put_qty_arg(s, &cb, best_cap);
    if (lb.failed || cb.failed) {
      s->c->oom = true;
    } else {
      ozni_str args[3] = {S(s, nd(s, su->kfile, su->knode)->text), {lb.p, (uint32_t)lb.len}, {cb.p, (uint32_t)cb.len}};
      diag_node(s, OZNI_D_SCH_equipmentOverflow, node->file, nd(s, node->file, node->src), args, 3);
    }
    ozni_buf_discard(&lb);
    ozni_buf_discard(&cb);
  }
  return kept;
}

static ozni_sched_unit unit_info_for(sema *s, const sched_unit *su) {
  ozni_sched_unit ui = {.clean_lo = ozni_rat_int(0),
                        .clean_hi = ozni_rat_int(0),
                        .category = OZNI_UNIT_OTHER,
                        .preheat_lo = ozni_rat_int(0),
                        .preheat_hi = ozni_rat_int(0),
                        .soak_lo = ozni_rat_int(0),
                        .soak_hi = ozni_rat_int(0)};
  ozni_qty q;
  bool has = false;
  const kentry *e = unit_entry(s, su);
  if (e != nullptr && ozni_sema_entry_field(s, e, "soakTime", &q)) {
    ui.soak_lo = q.v.lo;
    ui.soak_hi = q.v.hi;
  }
  if (nd(s, su->kfile, su->knode)->kind == OZNI_N_Vessel) {
    ui.category = OZNI_UNIT_VESSEL;
    has = e != nullptr && ozni_sema_entry_field(s, e, "washTime", &q);
  } else if (ozni_sema_kind_is(s, su->kfile, su->knode, named(s, LANG(Tool)), 0)) {
    ui.category = OZNI_UNIT_TOOL;
    has = kind_prop(s, su->kfile, su->knode, OZNI_F_kind_props_washTime, &q, 0);
  } else if (ozni_sema_kind_is(s, su->kfile, su->knode, named(s, LANG(Dishwasher)), 0)) {
    ui.dishwasher = true;
    has = kind_prop(s, su->kfile, su->knode, OZNI_F_kind_props_runTime, &q, 0);
  } else if (ozni_sema_kind_is(s, su->kfile, su->knode, named(s, LANG(Place)), 0)) {
    ui.category = OZNI_UNIT_PLACE;
    ui.sink = ozni_sema_kind_is(s, su->kfile, su->knode, named(s, LANG(Sink)), 0);
    has = kind_prop(s, su->kfile, su->knode, OZNI_F_kind_props_wipeTime, &q, 0);
  }
  if (has) {
    ui.clean_lo = q.v.lo;
    ui.clean_hi = q.v.hi;
  }
  if (kind_prop(s, su->kfile, su->knode, OZNI_F_kind_props_preheatTime, &q, 0)) {
    ui.preheat_lo = q.v.lo;
    ui.preheat_hi = q.v.hi;
  }
  return ui;
}

static uint32_t target_bit(ozni_table *targets, sched_target target) {
  for (ozni_index k = 0; k < ozni_table_count(targets); k++) {
    const sched_target *t = ozni_table_get(targets, k);
    if (t->name == target.name && t->allergy == target.allergy) {
      return k;
    }
  }
  if (ozni_table_count(targets) >= 64 || !ozni_table_push(targets, &target, nullptr)) {
    return UINT32_MAX;
  }
  return ozni_table_count(targets) - 1;
}

static ozni_str with_kind(sema *s, ozni_index name, ozni_index kind) {
  if (kind == 0) {
    return S(s, name);
  }
  ozni_buf b = {.a = s->c->allocator};
  ozni_str n = S(s, name), k = S(s, kind);
  ozni_buf_put(&b, n.p, n.len);
  ozni_buf_puts(&b, "(");
  ozni_buf_put(&b, k.p, k.len);
  ozni_buf_puts(&b, ")");
  ozni_index id = b.failed ? 0 : ozni_sema_intern(s, b.p, b.len);
  s->c->oom = s->c->oom || b.failed;
  ozni_buf_discard(&b);
  return S(s, id);
}

ozni_str ozni_sema_dirt_text(sema *s, const sched_out *o, uint32_t dirt) {
  if (dirt == UINT32_MAX) {
    return (ozni_str){"use", 3};
  }
  const sched_dirt *d = ozni_table_get(o->dirts, dirt);
  return with_kind(s, d->name, d->allergy);
}

ozni_str ozni_sema_target_text(sema *s, const sched_out *o, uint32_t bit) {
  if (bit >= ozni_table_count(o->targets)) {
    return (ozni_str){"", 0};
  }
  const sched_target *t = ozni_table_get(o->targets, bit);
  return with_kind(s, t->name, t->allergy);
}

static void dirt_cases(sema *s, const sched_dirt *d, ozni_table *cases, ozni_table *targets,
                       ozni_sched_dirt *out) {
  out->first_case = ozni_table_count(cases);
  out->ncases = 0;
  for (ozni_index t = nd(s, d->dfile, d->dnode)->first; t != 0; t = nd(s, d->dfile, t)->next) {
    if (nd(s, d->dfile, t)->kind != OZNI_N_TypeRef) {
      continue;
    }
    for (ozni_index r = 0; s->washing.wrules != nullptr && r < ozni_table_count(s->washing.wrules); r++) {
      const wrule *w = ozni_table_get(s->washing.wrules, r);
      if (w->after != nd(s, d->dfile, t)->text) {
        continue;
      }
      for (ozni_index c = nd(s, w->file, w->node)->first; c != 0; c = nd(s, w->file, c)->next) {
        const ozni_node *rc = nd(s, w->file, c);
        if (rc->kind != OZNI_N_RuleCase) {
          continue;
        }
        ozni_sched_case k = {.rule = r, .when = OZNI_WHEN_DEFAULT};
        for (uint8_t l = 0; l < OZNI_LANG_N_cleaning; l++) {
          k.level = str_is(S(s, rc->text), clean_word(l)) ? l : k.level;
        }
        const ozni_node *target = rc->first != 0 ? nd(s, w->file, rc->first) : nullptr;
        if (target != nullptr && target->kind == OZNI_N_TypeRef) {
          ozni_str tn = S(s, target->text);
          if (str_is(tn, LANG(sameFoodSameState))) {
            k.when = OZNI_WHEN_SAME_FOOD;
          } else if (str_is(tn, LANG(sameTool))) {
            k.when = OZNI_WHEN_SAME_TOOL;
          } else {
            k.when = OZNI_WHEN_TARGET;
            bool allergic = str_is(tn, LANG(allergicPerson));
            sched_target want = {target->text, allergic ? d->allergy : 0};
            uint32_t bit = !allergic || d->allergy != 0 ? target_bit(targets, want) : UINT32_MAX;
            k.bits = bit < 64 ? (uint64_t)1 << bit : 0;
          }
        }
        if (!ozni_table_push(cases, &k, nullptr)) {
          s->c->oom = true;
        }
        out->ncases++;
      }
    }
  }
}

static uint32_t dirt_id(sema *s, ozni_table *dirts, const wmark *m) {
  for (ozni_index k = 0; k < ozni_table_count(dirts); k++) {
    const sched_dirt *d = ozni_table_get(dirts, k);
    if (d->name == m->dirt && d->allergy == m->allergy) {
      return k;
    }
  }
  sched_dirt d = {m->dirt, m->dfile, m->dnode, m->allergy,
                  ozni_sema_decl_has_trait(s, m->dfile, m->dnode, named(s, LANG(Staining)), 0)};
  if (!ozni_table_push(dirts, &d, nullptr)) {
    s->c->oom = true;
    return 0;
  }
  return ozni_table_count(dirts) - 1;
}

static const wnode *wnode_for(const sema *s, ozni_index irn) {
  for (ozni_index k = 0; s->washing.wnodes != nullptr && k < ozni_table_count(s->washing.wnodes); k++) {
    const wnode *w = ozni_table_get(s->washing.wnodes, k);
    if (w->irn == irn) {
      return w;
    }
  }
  return nullptr;
}

static bool wnode_has(sema *s, const wnode *w, ozni_index name) {
  if (w == nullptr || w->ffile == NONE) {
    return false;
  }
  if (str_is(S(s, name), LANG(RawEdible))) {
    return w->raw_edible;
  }
  if (ozni_sema_decl_has_trait(s, w->ffile, w->fnode, name, 0)) {
    return true;
  }
  for (ozni_index d = 0; w->derived != nullptr && d < ozni_table_count(w->derived); d++) {
    if (*(const ozni_index *)ozni_table_get(w->derived, d) == name) {
      return true;
    }
  }
  return false;
}

static uint64_t task_targets(sema *s, const ozni_table *targets, ozni_index table_index, const wnode *w,
                             ozni_index people) {
  uint64_t mask = 0, out = 0;
  for (ozni_index k = 0; s->plates.picks != nullptr && k < ozni_table_count(s->plates.picks); k++) {
    const pick_range *r = ozni_table_get(s->plates.picks, k);
    mask |= table_index >= r->first && table_index < r->end ? r->people : 0;
  }
  for (ozni_index b = 0; b < ozni_table_count(targets); b++) {
    const sched_target *t = ozni_table_get(targets, b);
    bool hit = false;
    if (t->allergy != 0) {
      uint32_t who = 0;
      for (ozni_index p = people != 0 ? ozni_sema_diner_next(s, people, 0) : 0; p != 0 && !hit;
           p = ozni_sema_diner_next(s, people, p), who++) {
        hit = who < 64 && (mask >> who & 1) != 0 && ozni_sema_person_allergic(s, s->config.ofile, p, t->allergy);
      }
    } else {
      hit = wnode_has(s, w, t->name) || wnode_has(s, w, capitalized(s, t->name));
    }
    out |= hit ? (uint64_t)1 << b : 0;
  }
  return out;
}

const plate_info *ozni_sema_plate_info_for(const sema *s, ozni_index irn) {
  for (ozni_index k = 0; s->plates.plate_infos != nullptr && k < ozni_table_count(s->plates.plate_infos); k++) {
    const plate_info *pi = ozni_table_get(s->plates.plate_infos, k);
    if (pi->irn == irn) {
      return pi;
    }
  }
  return nullptr;
}

typedef struct cut_id {
  const ozni_ir_node *node;
  const ir_meta *meta;
  const until_mark *until;
  bool slot;
} cut_id;

// The range start keyed a cut by its label and its text without references and output in 512 bytes, and gave a
// longer one no key; the identity keeps that limit, which the schedule shows (I8-9, plan E).
static uint32_t text_key_len(sema *s, const ozni_ir_node *node) {
  ozni_str text = S(s, node->text);
  uint32_t len = S(s, node->label).len;
  bool output = false;
  for (size_t i = 0; i < text.len; i++) {
    if (text.p[i] == '%') {
      while (i + 1 < text.len && ((text.p[i + 1] >= '0' && text.p[i + 1] <= '9') || text.p[i + 1] == '.')) {
        i++;
      }
      continue;
    }
    if (i + 4 <= text.len && memcmp(text.p + i, " -> ", 4) == 0) {
      output = true;
    }
    if (text.p[i] == '[') {
      output = false;
    }
    len += output ? 0 : 1;
  }
  return len;
}

static cut_id cut_identity(sema *s, ozni_index irn, const ozni_ir_node *node) {
  bool cutting = false;
  for (uint32_t r = 0; r < node->nreqs; r++) {
    cutting =
        cutting || str_is(S(s, ((const ozni_ir_req *)ozni_table_get(s->irb.graph.reqs, node->first_req + r))->text),
                          LANG(CuttingSurface));
  }
  if (!cutting || node->kind != OZNI_IR_OP || text_key_len(s, node) >= 512) {
    return (cut_id){0};
  }
  cut_id id = {.node = node, .until = until_of(s, irn)};
  for (ozni_index m = 0; s->irb.ir_meta != nullptr && m < ozni_table_count(s->irb.ir_meta); m++) {
    const ir_meta *mm = ozni_table_get(s->irb.ir_meta, m);
    id.meta = mm->irn == irn ? mm : id.meta;
  }
  for (ozni_index k = 0; s->irb.time_slots != nullptr && k < ozni_table_count(s->irb.time_slots); k++) {
    const ir_slot *t = ozni_table_get(s->irb.time_slots, k);
    id.slot = id.slot || (t->node == irn - 1 && t->variant == NONE);
  }
  return id;
}

static bool same_ir_args(const sema *s, const ir_meta *a, const ir_meta *b) {
  uint32_t na = a != nullptr ? a->nargs + a->nunstated : 0, nb = b != nullptr ? b->nargs + b->nunstated : 0;
  if (na != nb || (a != nullptr && b != nullptr && a->nargs != b->nargs)) {
    return false;
  }
  for (uint32_t k = 0; k < na; k++) {
    const ir_arg *x = ozni_table_get(s->irb.ir_args, a->first_arg + k);
    const ir_arg *y = ozni_table_get(s->irb.ir_args, b->first_arg + k);
    if (x->name != y->name || x->value != y->value) {
      return false;
    }
  }
  return true;
}

static ozni_index input_type(const sema *s, const ozni_ir_node *node, uint32_t k) {
  return *(const ozni_index *)ozni_table_get(s->irb.input_types, node->first_input + k);
}

static bool same_cut(const sema *s, const cut_id *a, const cut_id *b) {
  const ozni_ir_node *x = a->node, *y = b->node;
  if (x->label != y->label || x->ninputs != y->ninputs || x->nreqs != y->nreqs || x->unattended != y->unattended ||
      a->slot != b->slot ||
      (!a->slot && (ozni_rat_cmp(x->time_lo, y->time_lo) != 0 || ozni_rat_cmp(x->time_hi, y->time_hi) != 0))) {
    return false;
  }
  for (uint32_t k = 0; k < x->ninputs; k++) {
    const ozni_ir_input *ix = ozni_table_get(s->irb.graph.inputs, x->first_input + k);
    const ozni_ir_input *iy = ozni_table_get(s->irb.graph.inputs, y->first_input + k);
    if (ix->divisor != iy->divisor || input_type(s, x, k) != input_type(s, y, k)) {
      return false;
    }
  }
  for (uint32_t r = 0; r < x->nreqs; r++) {
    if (((const ozni_ir_req *)ozni_table_get(s->irb.graph.reqs, x->first_req + r))->text !=
        ((const ozni_ir_req *)ozni_table_get(s->irb.graph.reqs, y->first_req + r))->text) {
      return false;
    }
  }
  const until_mark none = {0}, *ux = a->until != nullptr ? a->until : &none, *uy = b->until != nullptr ? b->until : &none;
  return ux->axis == uy->axis && ux->value == uy->value && same_ir_args(s, a->meta, b->meta);
}

static ozni_str held_text(sema *s, ozni_index file, ozni_index holder) {
  const ozni_node *h = nd(s, file, holder);
  uint32_t end = h->span.end;
  for (ozni_index c = h->first; c != 0; c = nd(s, file, c)->next) {
    if (nd(s, file, c)->kind == OZNI_N_Annotation && nd(s, file, c)->span.start < end) {
      end = nd(s, file, c)->span.start;
    }
  }
  const char *text = s->c->srcs[file].text;
  while (end > h->span.start && (text[end - 1] == ' ' || text[end - 1] == '\t')) {
    end--;
  }
  return (ozni_str){text + h->span.start, end - h->span.start};
}

static bool use_producer(const sema *s, const sched_out *o, const use_limit *lim, uint32_t i, uint32_t *producer) {
  uint32_t total = ozni_table_count(s->irb.graph.nodes) - s->irb.ir_base;
  if (lim->irn <= s->irb.ir_base || lim->irn - 1 - s->irb.ir_base >= total) {
    return false;
  }
  uint32_t r = o->task_of[lim->irn - 1 - s->irb.ir_base];
  if (r == UINT32_MAX || r == i) {
    return false;
  }
  const ozni_ir_node *node = task_node(s, o, i);
  for (uint32_t j = 0; j < node->ninputs; j++) {
    if (((const ozni_ir_input *)ozni_table_get(s->irb.graph.inputs, node->first_input + j))->node == lim->irn) {
      *producer = r;
      return true;
    }
  }
  return false;
}

bool ozni_sema_use_wait(const sema *s, const sched_out *o, const use_limit *lim, uint32_t i, uint32_t *producer,
                        ozni_rat *wait) {
  return use_producer(s, o, lim, i, producer) &&
         ozni_rat_sub(o->plan.tasks[i].start, o->plan.tasks[*producer].end_hi, wait) == OZNI_OK;
}

static uint32_t use_pairs(const sema *s, const sched_out *o, ozni_sched_use *out) {
  uint32_t n = 0;
  for (ozni_index k = 0; k < ozni_table_count(s->plates.use_limits); k++) {
    const use_limit *lim = ozni_table_get(s->plates.use_limits, k);
    for (uint32_t i = 0; i < o->plan.ntasks; i++) {
      uint32_t r;
      if (use_producer(s, o, lim, i, &r)) {
        if (out != nullptr) {
          out[n] = (ozni_sched_use){i, r, lim->limit};
        }
        n++;
      }
    }
  }
  return n;
}

static uint32_t plate_waits(const sema *s, const sched_out *o, uint32_t nwaves, uint32_t *plate_wave,
                            ozni_sched_wait *out) {
  uint32_t n = 0;
  for (uint32_t i = 0; i < o->plan.ntasks; i++) {
    const ozni_ir_node *node = task_node(s, o, i);
    if (plate_wave != nullptr) {
      plate_wave[i] = node->kind == OZNI_IR_PLATE ? node->wave : 0;
    }
    const plate_info *pi =
        node->kind == OZNI_IR_PLATE ? ozni_sema_plate_info_for(s, s->irb.ir_base + o->node_of[i] + 1) : nullptr;
    if (pi == nullptr || node->wave == 0 || node->wave > nwaves) {
      continue;
    }
    bool limited =
        pi->timing == TIMING_WITHIN || (pi->timing == TIMING_WARM && ozni_rat_cmp(pi->limit, ozni_rat_int(0)) > 0);
    for (uint32_t j = 0; (limited || pi->timing == TIMING_WARM) && j < node->ninputs; j++) {
      ozni_index src = ((const ozni_ir_input *)ozni_table_get(s->irb.graph.inputs, node->first_input + j))->node;
      uint32_t r = src > s->irb.ir_base ? o->task_of[src - 1 - s->irb.ir_base] : UINT32_MAX;
      if (r != UINT32_MAX && out != nullptr) {
        out[n] = (ozni_sched_wait){r, node->wave, pi->limit, limited, pi->timing == TIMING_WARM};
      }
      n += r != UINT32_MAX ? 1 : 0;
    }
  }
  return n;
}

static ozni_index calibration_for(sema *s, const ozni_ir_req *req) {
  const ozni_node *rn = nd(s, req->file, req->type);
  if (!str_is(S(s, rn->text), LANG(HeatSource))) {
    return 0;
  }
  ozni_index section = ozni_sema_child_section(s, s->config.kfile, s->config.knode, OZNI_F_kitchen_calibration);
  for (ozni_index ta = rn->first; section != 0 && ta != 0; ta = nd(s, req->file, ta)->next) {
    ozni_index alt = nd(s, req->file, ta)->kind == OZNI_N_TypeArgs ? nd(s, req->file, ta)->first : 0;
    for (ozni_index a = alt != 0 ? nd(s, req->file, alt)->first : 0; a != 0; a = nd(s, req->file, a)->next) {
      for (ozni_index f = nd(s, s->config.kfile, section)->first; f != 0; f = nd(s, s->config.kfile, f)->next) {
        if (nd(s, s->config.kfile, f)->kind == OZNI_N_Field &&
            nd(s, s->config.kfile, f)->text == nd(s, req->file, a)->text) {
          return nd(s, s->config.kfile, f)->first;
        }
      }
    }
  }
  return 0;
}

static void put_count(char *buf, size_t *len, uint32_t x) {
  char rev[16];
  size_t n = 0;
  do {
    rev[n++] = (char)('0' + x % 10);
    x /= 10;
  } while (x != 0);
  *len = 0;
  while (n > 0) {
    buf[(*len)++] = rev[--n];
  }
}

static void schedule_order(sema *s, sched_out *o) {
  const ozni_sched *p = &o->plan;
  uint32_t total = p->ntasks + p->nextras + o->nholds;
  uint32_t *order = ozni_arena_alloc(s->c->arena, (total + 1) * sizeof *order);
  if (order == nullptr) {
    s->c->oom = true;
    return;
  }
  ozni_rat end = ozni_rat_int(0);
  uint32_t nt = p->ntasks, nx = p->ntasks + p->nextras;
  for (uint32_t i = 0; i < total; i++) {
    ozni_rat si = i < nt ? p->tasks[i].start : i < nx ? p->extras[i - nt].start : o->holds[i - nx].start;
    ozni_rat ei = i < nt ? p->tasks[i].end_hi : i < nx ? p->extras[i - nt].end_hi : o->holds[i - nx].end;
    uint32_t ci = i < nt ? 0 : i < nx ? 1 : 2;
    uint32_t j = i;
    while (j > 0) {
      uint32_t a = order[j - 1];
      ozni_rat sa = a < nt ? p->tasks[a].start : a < nx ? p->extras[a - nt].start : o->holds[a - nx].start;
      uint32_t ca = a < nt ? 0 : a < nx ? 1 : 2;
      int r = ozni_rat_cmp(sa, si);
      bool before = r < 0 || (r == 0 && ca < ci) ||
                    (r == 0 && ca == 0 && ci == 0 && p->tasks[a].order < p->tasks[i].order) ||
                    (r == 0 && ca == ci && ca != 0 && a < i);
      if (before) {
        break;
      }
      order[j] = a;
      j--;
    }
    order[j] = i;
    end = i == 0 || ozni_rat_cmp(ei, end) > 0 ? ei : end;
  }
  o->order = order;
  o->norder = total;
  o->end = end;
}

static void schedule_checks(sema *s, const sched_out *o) {
  const ozni_sched *p = &o->plan;
  bool *stained = ozni_arena_alloc(s->c->arena, (ozni_table_count(o->units) + 1) * sizeof *stained);
  ozni_table *seen = ozni_table_new(s->c->arena, sizeof(ozni_index));
  if (stained == nullptr || seen == nullptr) {
    s->c->oom = true;
    return;
  }
  for (ozni_index u = 0; u < ozni_table_count(o->units); u++) {
    stained[u] = false;
  }
  uint32_t nt = p->ntasks, nx = p->ntasks + p->nextras;
  for (uint32_t k = 0; k < o->norder; k++) {
    uint32_t i = o->order[k];
    if ((i < nt && o->merged[i] != UINT32_MAX) || i >= nx) {
      continue;
    }
    if (i >= nt) {
      const ozni_sched_extra *e = &p->extras[i - nt];
      if (e->task != UINT32_MAX && e->kind != OZNI_EXTRA_SOAK && e->kind != OZNI_EXTRA_WIPE &&
          e->kind != OZNI_EXTRA_PREHEAT) {
        const ozni_ir_node *served = task_node(s, o, e->task);
        ozni_str args[2] = {S(s, unit_at(o, e->unit)->label), ozni_sema_dirt_text(s, o, e->dirt)};
        if (served->src != 0) {
          diag_node(s, OZNI_D_SCH_washInserted, served->file, nd(s, served->file, served->src), args, 2);
        }
      }
      continue;
    }
    const ozni_sched_task *t = &p->tasks[i];
    const ozni_ir_node *node = task_node(s, o, i);
    const ozni_sched_alt *alt = &p->alts[t->first_alt + t->chosen];
    uint32_t vindex = *(const uint32_t *)ozni_table_get(o->alt_variant, t->first_alt + t->chosen);
    const ozni_ir_variant *var =
        vindex != UINT32_MAX ? ozni_table_get(s->irb.graph.variants, node->first_variant + vindex) : nullptr;
    if (var != nullptr && vindex != 0 && node->src != 0) {
      const ozni_ir_variant *first = ozni_table_get(s->irb.graph.variants, node->first_variant);
      bool first_usable = *(const uint32_t *)ozni_table_get(o->alt_variant, t->first_alt) == 0;
      const char *why = first_usable ? "earlier" : "unavailable";
      ozni_str args[4] = {S(s, node->label), S(s, var->name), S(s, first->name), {why, (uint32_t)strlen(why)}};
      diag_node(s, OZNI_D_SCH_variantChosen, node->file, nd(s, node->file, node->src), args, 4);
    }
    for (uint32_t m = 0; m < alt->nmarks && node->src != 0; m++) {
      const ozni_sched_mark *mk = &p->marks[alt->first_mark + m];
      uint32_t unit = p->groups[alt->first_group + mk->group].pick;
      if (((const sched_dirt *)ozni_table_get(o->dirts, mk->dirt))->stain && !stained[unit]) {
        stained[unit] = true;
        ozni_str args[2] = {S(s, unit_at(o, unit)->label), ozni_sema_dirt_text(s, o, mk->dirt)};
        diag_node(s, OZNI_D_SCH_stainLeft, node->file, nd(s, node->file, node->src), args, 2);
      }
    }
    ozni_index what = node->kind == OZNI_IR_PLATE ? named(s, LANG(plate)) : node->label;
    if (s->eval.is_entry && (node->provisional || (var != nullptr && var->provisional))) {
      bool dup = false;
      for (ozni_index q = 0; q < ozni_table_count(seen); q++) {
        dup = dup || *(const ozni_index *)ozni_table_get(seen, q) == what;
      }
      if (!dup && node->src != 0) {
        ozni_str arg = S(s, what);
        diag_node(s, OZNI_D_ASM_provisionalValue, node->file, nd(s, node->file, node->src), &arg, 1);
      }
      if (!dup && !ozni_table_push(seen, &what, nullptr)) {
        s->c->oom = true;
      }
    }
  }
}

static_assert((int)OZNI_LANG_N_Preference == OZNI_PREFER_COUNT && OZNI_PREFER_FEWER_WASHES == 0 &&
              LANG_INDEX(Preference, fewerWashes, lessWaiting) == OZNI_PREFER_LESS_WAITING &&
              LANG_INDEX(Preference, fewerWashes, fewerTools) == OZNI_PREFER_FEWER_TOOLS &&
              LANG_INDEX(Preference, fewerWashes, steadyPace) == OZNI_PREFER_STEADY_PACE);

static bool burner_mode(sema *s, const ozni_ir_req *req) {
  const ozni_node *ref = nd(s, req->file, req->type);
  const ozni_node *args = ref->first != 0 ? nd(s, req->file, ref->first) : nullptr;
  const ozni_node *alt =
      args != nullptr && args->kind == OZNI_N_TypeArgs && args->first != 0 ? nd(s, req->file, args->first) : nullptr;
  const ozni_node *mode = alt != nullptr && alt->next == 0 && alt->first != 0 ? nd(s, req->file, alt->first) : nullptr;
  return str_is(S(s, ref->text), LANG(HeatSource)) && mode != nullptr && mode->next == 0 &&
         mode->kind == OZNI_N_BareArg && str_is(S(s, mode->text), LANG_OF(HeatSource, stovetop));
}

static bool hot_enough(sema *s, const sched_unit *su, const ozni_ir_req *req) {
  for (ozni_index k = 0; req->heated && req->level == 0 && k < ozni_table_count(s->config.kentries); k++) {
    const kentry *e = ozni_table_get(s->config.kentries, k);
    ozni_qty max;
    if (e->name == su->entry && ozni_sema_entry_field(s, e, "maxTemp", &max) && ozni_rat_cmp(max.v.hi, req->temp) < 0) {
      return false;
    }
  }
  return true;
}

static bool unknown_times(const sema *s) {
  uint32_t total = ozni_table_count(s->irb.graph.nodes) - s->irb.ir_base;
  for (uint32_t k = 0; k < total; k++) {
    if (((const ozni_ir_node *)ozni_table_get(s->irb.graph.nodes, s->irb.ir_base + k))->time_unknown) {
      return true;
    }
  }
  return false;
}

typedef struct plan_build {
  uint32_t total;
  ozni_sched_task *tasks;
  uint32_t *task_of;
  uint32_t *node_of;
  ozni_table *deps;
  ozni_table *groups;
  ozni_table *lists;
  ozni_table *units;
  ozni_table *alts;
  ozni_table *alt_variant;
  ozni_table *marks;
  ozni_table *dirts;
  ozni_table *cases;
  ozni_table *targets;
  cut_id *cuts;
  uint32_t *merged;
  ozni_sched_dirt *dirt_array;
  uint32_t *dep_array;
  ozni_sched_group *group_array;
  uint32_t *list_array;
  ozni_sched_alt *alt_array;
  ozni_sched_mark *mark_array;
  ozni_sched_case *case_array;
  ozni_sched_unit *unit_array;
  uint32_t nunit;
} plan_build;

static bool alloc_build(sema *s, plan_build *pb) {
  uint32_t total = ozni_table_count(s->irb.graph.nodes) - s->irb.ir_base;
  *pb = (plan_build){.total = total};
  pb->tasks = ozni_arena_alloc(s->c->arena, (total + 1) * sizeof *pb->tasks);
  pb->task_of = ozni_arena_alloc(s->c->arena, (total + 1) * sizeof *pb->task_of);
  pb->node_of = ozni_arena_alloc(s->c->arena, (total + 1) * sizeof *pb->node_of);
  pb->deps = ozni_table_new(s->c->arena, sizeof(uint32_t));
  pb->groups = ozni_table_new(s->c->arena, sizeof(ozni_sched_group));
  pb->lists = ozni_table_new(s->c->arena, sizeof(uint32_t));
  pb->units = ozni_table_new(s->c->arena, sizeof(sched_unit));
  pb->alts = ozni_table_new(s->c->arena, sizeof(ozni_sched_alt));
  pb->alt_variant = ozni_table_new(s->c->arena, sizeof(uint32_t));
  pb->marks = ozni_table_new(s->c->arena, sizeof(ozni_sched_mark));
  pb->dirts = ozni_table_new(s->c->arena, sizeof(sched_dirt));
  pb->cases = ozni_table_new(s->c->arena, sizeof(ozni_sched_case));
  pb->targets = ozni_table_new(s->c->arena, sizeof(sched_target));
  pb->cuts = ozni_arena_alloc(s->c->arena, (total + 1) * sizeof *pb->cuts);
  pb->merged = ozni_arena_alloc(s->c->arena, (total + 1) * sizeof *pb->merged);
  if (pb->cuts == nullptr || pb->merged == nullptr) {
    s->c->oom = true;
    return false;
  }
  if (pb->tasks == nullptr || pb->task_of == nullptr || pb->node_of == nullptr || pb->deps == nullptr ||
      pb->groups == nullptr || pb->lists == nullptr || pb->units == nullptr || pb->alts == nullptr ||
      pb->alt_variant == nullptr || pb->marks == nullptr || pb->dirts == nullptr || pb->cases == nullptr ||
      pb->targets == nullptr) {
    s->c->oom = true;
    return false;
  }
  return true;
}

static void add_kitchen_units(sema *s, ozni_table *units) {
  for (ozni_index k = 0; s->config.level == 2 && k < ozni_table_count(s->config.kentries); k++) {
    const kentry *e = ozni_table_get(s->config.kentries, k);
    ozni_qty count, burners;
    uint32_t n = ozni_sema_entry_field(s, e, "count", &count) && count.v.lo.den == 1 ? (uint32_t)count.v.lo.num : 1;
    if (ozni_sema_entry_field(s, e, "burners", &burners) && burners.v.lo.den == 1) {
      n *= (uint32_t)burners.v.lo.num;
    }
    for (uint32_t u = 1; u <= n && u < 100; u++) {
      sched_unit su = {e->name, u, e->kfile, e->knode, unit_label(s, e->name, u)};
      if (!ozni_table_push(units, &su, nullptr)) {
        s->c->oom = true;
      }
    }
  }
}

static uint32_t count_cooks(sema *s, ozni_qty *q) {
  uint32_t cooks = 0;
  if (s->config.level >= 1) {
    ozni_index cf = s->config.ofile;
    ozni_index cv = s->config.onode != 0 ? options_value(s, ozni_sema_intern(s, "cooks", 5), &cf) : 0;
    cooks =
        cv != 0 && ozni_sema_value_qty(s, cf, cv, q) && q->v.lo.den == 1 && q->v.lo.num > 0 ? (uint32_t)q->v.lo.num : 1;
  }
  return cooks;
}

static uint8_t cleanup_kind_of(sema *s) {
  ozni_index cf = s->config.ofile;
  ozni_index cleanup = s->config.onode != 0 ? options_value(s, ozni_sema_intern(s, "cleanup", 7), &cf) : 0;
  uint8_t cleanup_kind = OZNI_CLEANUP_NONE;
  for (uint8_t k = 0; cleanup != 0 && k < OZNI_LANG_N_Cleanup; k++) {
    cleanup_kind = str_is(S(s, nd(s, cf, cleanup)->text), LANG_NTH(Cleanup, none, k)) ? k : cleanup_kind;
  }
  return cleanup_kind;
}

static void add_req_groups(sema *s, plan_build *pb, const ozni_ir_node *node, uint32_t k, uint32_t first_req,
                           uint32_t nreqs, bool unattended, ozni_sched_alt *alt) {
  for (uint32_t r = 0; r < nreqs; r++) {
    const ozni_ir_req *req = ozni_table_get(s->irb.graph.reqs, first_req + r);
    ozni_str text = S(s, req->text);
    if (str_is(text, LANG(hands))) {
      alt->hands = !unattended;
      continue;
    }
    ozni_index cal = s->config.knode != 0 ? calibration_for(s, req) : 0;
    ozni_qty factor;
    ozni_ival scaled;
    if (cal != 0 && ozni_sema_value_qty(s, s->config.kfile, cal, &factor) &&
        ozni_sema_ival_mul((ozni_ival){alt->lo, alt->hi}, factor.v, &scaled)) {
      alt->lo = scaled.lo;
      alt->hi = scaled.hi;
    }
    if (s->config.level < 2) {
      continue;
    }
    uint32_t same = 0;
    for (uint32_t r2 = 0; r2 < r; r2++) {
      same += ((const ozni_ir_req *)ozni_table_get(s->irb.graph.reqs, first_req + r2))->text == req->text ? 1 : 0;
    }
    if (node->kind == OZNI_IR_PLATE && str_is(text, LANG(Vessel))) {
      const plate_info *pi = ozni_sema_plate_info_for(s, s->irb.ir_base + k + 1);
      for (uint32_t a = 0; pi != nullptr && a < pi->nunits; a++) {
        const plate_unit *pu = ozni_table_get(s->plates.plate_units, pi->first_unit + a);
        for (ozni_index u = 0; u < ozni_table_count(pb->units); u++) {
          const sched_unit *su = ozni_table_get(pb->units, u);
          ozni_sched_group one = {.first_unit = ozni_table_count(pb->lists), .nunits = 1};
          if (su->entry == pu->entry && su->number == pu->number &&
              (!ozni_table_push(pb->lists, &u, nullptr) || !ozni_table_push(pb->groups, &one, nullptr))) {
            s->c->oom = true;
          }
          alt->ngroups += su->entry == pu->entry && su->number == pu->number ? 1 : 0;
        }
      }
      continue;
    }
    ozni_sched_group g = {.first_unit = ozni_table_count(pb->lists)};
    g.heated = req->heated;
    g.temp = req->temp;
    g.level = req->level;
    ozni_str rt = S(s, req->text);
    g.on_burner = req->heated && !str_starts(rt, LANG(HeatSource));
    g.burner = burner_mode(s, req);
    g.kind = nd(s, req->file, req->type)->text;
    ozni_index washer = named(s, LANG(Dishwasher));
    for (ozni_index u = 0; u < ozni_table_count(pb->units); u++) {
      const sched_unit *su = ozni_table_get(pb->units, u);
      bool runs_only = req->text != washer && ozni_sema_kind_is(s, su->kfile, su->knode, washer, 0);
      if (!runs_only && ozni_sema_kind_has(s, su->kfile, su->knode, req->file, nd(s, req->file, req->type), 0) &&
          hot_enough(s, su, req)) {
        if (!ozni_table_push(pb->lists, &u, nullptr)) {
          s->c->oom = true;
        }
        g.nunits++;
      }
    }
    g.nunits = fitting_units(s, pb->units, pb->lists, g.first_unit, g.nunits, same, req, node);
    if (g.nunits > 0 && same >= g.nunits) {
      if (same == g.nunits && node->src != 0) {
        uint32_t needed = same + 1;
        for (uint32_t r2 = r + 1; r2 < nreqs; r2++) {
          needed += ((const ozni_ir_req *)ozni_table_get(s->irb.graph.reqs, first_req + r2))->text == req->text;
        }
        char need_txt[16], have_txt[16];
        size_t nl, hl;
        put_count(need_txt, &nl, needed);
        put_count(have_txt, &hl, g.nunits);
        ozni_str args[3] = {text, {need_txt, (uint32_t)nl}, {have_txt, (uint32_t)hl}};
        diag_node(s, OZNI_D_SCH_capacityShortage, node->file, nd(s, node->file, node->src), args, 3);
      }
      continue;
    }
    if (g.nunits > 0 && !ozni_table_push(pb->groups, &g, nullptr)) {
      s->c->oom = true;
    }
    alt->ngroups += g.nunits > 0 ? 1 : 0;
  }
}

static void add_marks(sema *s, plan_build *pb, uint32_t k, const ozni_ir_variant *var, uint32_t v,
                      ozni_sched_alt *alt) {
  alt->first_mark = ozni_table_count(pb->marks);
  for (ozni_index mi = 0; s->washing.wmarks != nullptr && mi < ozni_table_count(s->washing.wmarks); mi++) {
    const wmark *wm = ozni_table_get(s->washing.wmarks, mi);
    if (wm->irn != s->irb.ir_base + k + 1 || (wm->variant != UINT32_MAX && (var == nullptr || wm->variant != v))) {
      continue;
    }
    for (uint32_t gi = 0; gi < alt->ngroups; gi++) {
      const ozni_sched_group *grp = ozni_table_get(pb->groups, alt->first_group + gi);
      const sched_unit *su = ozni_table_get(pb->units, *(const uint32_t *)ozni_table_get(pb->lists, grp->first_unit));
      if (ozni_sema_kind_has(s, su->kfile, su->knode, wm->cfile, nd(s, wm->cfile, wm->cnode), 0)) {
        ozni_sched_mark mk = {dirt_id(s, pb->dirts, wm), gi, {wm->food.type, wm->food.state}};
        if (!ozni_table_push(pb->marks, &mk, nullptr)) {
          s->c->oom = true;
        }
        alt->nmarks++;
        break;
      }
    }
  }
}

static void add_alts(sema *s, plan_build *pb, const ozni_ir_node *node, uint32_t k, ozni_sched_task *t) {
  uint32_t nvar = node->kind == OZNI_IR_CHOOSE ? node->nvariants : 1;
  bool any_usable = false;
  for (uint32_t pass = 0; pass < 2 && !any_usable; pass++) {
    for (uint32_t v = 0; v < nvar; v++) {
      const ozni_ir_variant *var =
          node->kind == OZNI_IR_CHOOSE ? ozni_table_get(s->irb.graph.variants, node->first_variant + v) : nullptr;
      uint32_t first_req = var != nullptr ? var->first_req : node->first_req;
      uint32_t nreqs = var != nullptr ? var->nreqs : node->nreqs;
      bool usable = true;
      for (uint32_t r = 0; pass == 0 && var != nullptr && s->config.knode != 0 && r < nreqs && usable; r++) {
        const ozni_ir_req *req = ozni_table_get(s->irb.graph.reqs, first_req + r);
        usable = str_is(S(s, req->text), LANG(hands)) ||
                 ozni_sema_req_met(s, req->file, req->type, nullptr, nullptr, 0, &(need_note){0});
      }
      if (!usable) {
        continue;
      }
      any_usable = true;
      ozni_sched_alt alt = {.lo = node->time_unknown ? s->sched->unknown_time
                                  : var != nullptr   ? var->time_lo
                                                     : node->time_lo,
                            .hi = node->time_unknown ? s->sched->unknown_time
                                  : var != nullptr   ? var->time_hi
                                                     : node->time_hi,
                            .first_group = ozni_table_count(pb->groups)};
      bool unattended = var != nullptr ? var->unattended : node->unattended;
      alt.hands = !unattended && until_marked(s, s->irb.ir_base + k + 1);
      add_req_groups(s, pb, node, k, first_req, nreqs, unattended, &alt);
      add_marks(s, pb, k, var, v, &alt);
      uint32_t vindex = var != nullptr ? v : UINT32_MAX;
      if (!ozni_table_push(pb->alts, &alt, nullptr) || !ozni_table_push(pb->alt_variant, &vindex, nullptr)) {
        s->c->oom = true;
      }
      t->nalts++;
    }
  }
}

static void add_deps(sema *s, plan_build *pb, const ozni_ir_node *node, ozni_sched_task *t) {
  for (uint32_t i = 0; i < node->ninputs; i++) {
    ozni_index src = ((const ozni_ir_input *)ozni_table_get(s->irb.graph.inputs, node->first_input + i))->node;
    if (src > s->irb.ir_base && pb->task_of[src - 1 - s->irb.ir_base] != UINT32_MAX) {
      uint32_t d = pb->task_of[src - 1 - s->irb.ir_base];
      if (!ozni_table_push(pb->deps, &d, nullptr)) {
        s->c->oom = true;
      }
      t->ndeps++;
    }
  }
}

static void merge_cut(sema *s, plan_build *pb, ozni_index irn, const ozni_ir_node *node, ozni_sched_task *t,
                      uint32_t ntasks) {
  cut_id key = t->ndeps == 0 ? cut_identity(s, irn, node) : (cut_id){0};
  pb->merged[ntasks] = UINT32_MAX;
  for (uint32_t i = 0; key.node != nullptr && i < ntasks; i++) {
    if (pb->cuts[i].node == nullptr || pb->merged[i] != UINT32_MAX || !same_cut(s, &pb->cuts[i], &key)) {
      continue;
    }
    ozni_sched_alt *only = ozni_table_at(pb->alts, t->first_alt);
    *only = (ozni_sched_alt){.lo = ozni_rat_int(0),
                             .hi = ozni_rat_int(0),
                             .first_group = ozni_table_count(pb->groups),
                             .first_mark = ozni_table_count(pb->marks)};
    t->nalts = 1;
    if (!ozni_table_push(pb->deps, &i, nullptr)) {
      s->c->oom = true;
    }
    t->ndeps = 1;
    pb->merged[ntasks] = i;
    key = (cut_id){0};
    break;
  }
  pb->cuts[ntasks] = key;
}

static uint32_t make_tasks(sema *s, plan_build *pb, uint32_t *last_number_out) {
  uint32_t ntasks = 0, last_number = 0;
  for (uint32_t k = 0; k < pb->total; k++) {
    const ozni_ir_node *node = ozni_table_get(s->irb.graph.nodes, s->irb.ir_base + k);
    pb->task_of[k] = UINT32_MAX;
    last_number = node->number > last_number ? node->number : last_number;
    if (node->kind != OZNI_IR_OP && node->kind != OZNI_IR_CHOOSE && node->kind != OZNI_IR_PLATE) {
      continue;
    }
    const wnode *wn = wnode_for(s, s->irb.ir_base + k + 1);
    ozni_sched_task *t = &pb->tasks[ntasks];
    *t = (ozni_sched_task){.first_dep = ozni_table_count(pb->deps),
                           .first_alt = ozni_table_count(pb->alts),
                           .order = node->number,
                           .food = wn != nullptr ? (ozni_sched_food){wn->food.type, wn->food.state} : (ozni_sched_food){0},
                           .cleanup = node->kind == OZNI_IR_OP && str_is(S(s, node->label), LANG(store))};
    add_alts(s, pb, node, k, t);
    add_deps(s, pb, node, t);
    merge_cut(s, pb, s->irb.ir_base + k + 1, node, t, ntasks);
    pb->task_of[k] = ntasks;
    pb->node_of[ntasks++] = k;
  }
  *last_number_out = last_number;
  return ntasks;
}

static void link_continuations(sema *s, plan_build *pb, uint32_t ntasks) {
  for (uint32_t i = 0; i < ntasks; i++) {
    const cont_mark *cm = ozni_sema_cont_of(s, s->irb.ir_base + pb->node_of[i] + 1);
    uint32_t kp = cm != nullptr && cm->prev > s->irb.ir_base ? cm->prev - s->irb.ir_base - 1 : UINT32_MAX;
    uint32_t tp = kp < pb->total ? pb->task_of[kp] : UINT32_MAX;
    if (tp == UINT32_MAX || tp == i || pb->tasks[i].nalts != 1 || pb->tasks[tp].nalts != 1) {
      continue;
    }
    const ozni_sched_alt *ai = ozni_table_get(pb->alts, pb->tasks[i].first_alt);
    const ozni_sched_alt *ap = ozni_table_get(pb->alts, pb->tasks[tp].first_alt);
    for (uint32_t g = 0; g < ai->ngroups; g++) {
      ozni_sched_group *gi = ozni_table_at(pb->groups, ai->first_group + g);
      for (uint32_t h = 0; gi->kind == cm->kind && h < ap->ngroups; h++) {
        ozni_sched_group *gp = ozni_table_at(pb->groups, ap->first_group + h);
        if (gp->kind != cm->kind) {
          continue;
        }
        if (cm->fresh) {
          gi->ban = tp + 1;
          gi->ban_group = h;
        } else {
          gi->partner = tp + 1;
          gi->partner_group = h;
          gi->cont_after = true;
          gp->partner = i + 1;
          gp->partner_group = g;
        }
      }
    }
  }
}

static bool make_dirts(sema *s, plan_build *pb) {
  uint32_t ndirt = ozni_table_count(pb->dirts);
  pb->dirt_array = ozni_arena_alloc(s->c->arena, (ndirt + 1) * sizeof *pb->dirt_array);
  if (pb->dirt_array == nullptr) {
    s->c->oom = true;
    return false;
  }
  for (uint32_t d = 0; d < ndirt; d++) {
    dirt_cases(s, ozni_table_get(pb->dirts, d), pb->cases, pb->targets, &pb->dirt_array[d]);
  }
  return true;
}

static bool copy_tables(sema *s, plan_build *pb) {
  uint32_t ndep = ozni_table_count(pb->deps), ngroup = ozni_table_count(pb->groups),
           nlist = ozni_table_count(pb->lists);
  uint32_t nalt = ozni_table_count(pb->alts), nmark = ozni_table_count(pb->marks), ncase = ozni_table_count(pb->cases);
  uint32_t nunit = ozni_table_count(pb->units);
  pb->nunit = nunit;
  pb->dep_array = ozni_arena_alloc(s->c->arena, (ndep + 1) * sizeof *pb->dep_array);
  pb->group_array = ozni_arena_alloc(s->c->arena, (ngroup + 1) * sizeof *pb->group_array);
  pb->list_array = ozni_arena_alloc(s->c->arena, (nlist + 1) * sizeof *pb->list_array);
  pb->alt_array = ozni_arena_alloc(s->c->arena, (nalt + 1) * sizeof *pb->alt_array);
  pb->mark_array = ozni_arena_alloc(s->c->arena, (nmark + 1) * sizeof *pb->mark_array);
  pb->case_array = ozni_arena_alloc(s->c->arena, (ncase + 1) * sizeof *pb->case_array);
  pb->unit_array = ozni_arena_alloc(s->c->arena, (nunit + 1) * sizeof *pb->unit_array);
  if (pb->dep_array == nullptr || pb->group_array == nullptr || pb->list_array == nullptr || pb->alt_array == nullptr ||
      pb->mark_array == nullptr || pb->case_array == nullptr || pb->unit_array == nullptr) {
    s->c->oom = true;
    return false;
  }
  for (uint32_t k = 0; k < ndep; k++) {
    pb->dep_array[k] = *(const uint32_t *)ozni_table_get(pb->deps, k);
  }
  for (uint32_t k = 0; k < ngroup; k++) {
    pb->group_array[k] = *(const ozni_sched_group *)ozni_table_get(pb->groups, k);
  }
  for (uint32_t k = 0; k < nlist; k++) {
    pb->list_array[k] = *(const uint32_t *)ozni_table_get(pb->lists, k);
  }
  for (uint32_t k = 0; k < nalt; k++) {
    pb->alt_array[k] = *(const ozni_sched_alt *)ozni_table_get(pb->alts, k);
  }
  for (uint32_t k = 0; k < nmark; k++) {
    pb->mark_array[k] = *(const ozni_sched_mark *)ozni_table_get(pb->marks, k);
  }
  for (uint32_t k = 0; k < ncase; k++) {
    pb->case_array[k] = *(const ozni_sched_case *)ozni_table_get(pb->cases, k);
  }
  for (uint32_t k = 0; k < nunit; k++) {
    pb->unit_array[k] = unit_info_for(s, ozni_table_get(pb->units, k));
  }
  return true;
}

static uint32_t name_waves(sema *s, uint32_t total, sched_out *o) {
  ozni_rat *gaps = o->gaps, *serves = o->serves;
  ozni_index *wave_names = o->wave_names;
  uint32_t nwaves = 0;
  for (uint32_t w = 0; w < 64; w++) {
    gaps[w] = serves[w] = ozni_rat_int(0);
    wave_names[w] = 0;
  }
  for (uint32_t k = 0; k < total; k++) {
    const ozni_ir_node *node = ozni_table_get(s->irb.graph.nodes, s->irb.ir_base + k);
    if (node->kind != OZNI_IR_WAVE || node->wave == 0 || node->wave > 64) {
      continue;
    }
    wave_names[node->wave - 1] = node->label;
    nwaves = node->wave > nwaves ? node->wave : nwaves;
    for (ozni_index w = 0; s->plates.wave_infos != nullptr && w < ozni_table_count(s->plates.wave_infos); w++) {
      const wave_info *wi = ozni_table_get(s->plates.wave_infos, w);
      gaps[node->wave - 1] = wi->irn == s->irb.ir_base + k + 1 ? wi->gap : gaps[node->wave - 1];
    }
  }
  return nwaves;
}

static ozni_sched_task *mark_warm_holds(sema *s, const plan_build *pb, const sched_out *o, uint32_t ntasks) {
  ozni_sched_task *tmpl = ozni_arena_alloc(s->c->arena, (ntasks + 1) * sizeof *tmpl);
  if (tmpl == nullptr) {
    s->c->oom = true;
    return nullptr;
  }
  for (uint32_t i = 0; i < ntasks; i++) {
    tmpl[i] = pb->tasks[i];
  }
  for (uint32_t i = 0; i < ntasks; i++) {
    const ozni_ir_node *node = task_node(s, o, i);
    const plate_info *pi =
        node->kind == OZNI_IR_PLATE ? ozni_sema_plate_info_for(s, s->irb.ir_base + pb->node_of[i] + 1) : nullptr;
    for (uint32_t j = 0; pi != nullptr && pi->timing == TIMING_WARM && pi->on != 0 && j < node->ninputs; j++) {
      ozni_index src = ((const ozni_ir_input *)ozni_table_get(s->irb.graph.inputs, node->first_input + j))->node;
      uint32_t r = src > s->irb.ir_base ? pb->task_of[src - 1 - s->irb.ir_base] : UINT32_MAX;
      for (uint32_t a = 0; r != UINT32_MAX && a < tmpl[r].nalts; a++) {
        ozni_sched_alt *alt = &pb->alt_array[tmpl[r].first_alt + a];
        for (uint32_t g = 0; g < alt->ngroups && g < 64; g++) {
          const sched_unit *su =
              ozni_table_get(pb->units, pb->list_array[pb->group_array[alt->first_group + g].first_unit]);
          alt->hold_mask |= ozni_sema_kind_is(s, su->kfile, su->knode, pi->on, 0) ? (uint64_t)1 << g : 0;
        }
      }
    }
  }
  return tmpl;
}

static bool plan_best(sema *s, sched_out *o, uint32_t ntasks, uint32_t nwaves, ozni_sched_task *tmpl) {
  bool constrained = false;
  for (ozni_index k = 0; s->plates.plate_infos != nullptr && k < ozni_table_count(s->plates.plate_infos); k++) {
    const plate_info *pi = ozni_table_get(s->plates.plate_infos, k);
    constrained = constrained || (pi->irn > s->irb.ir_base && pi->timing != TIMING_NONE);
  }
  uint32_t nwait = plate_waits(s, o, nwaves, nullptr, nullptr), nuse = use_pairs(s, o, nullptr);
  uint32_t *plate_wave = ozni_arena_alloc(s->c->arena, (ntasks + 1) * sizeof *plate_wave);
  ozni_sched_wait *waits = ozni_arena_alloc(s->c->arena, (nwait + 1) * sizeof *waits);
  ozni_sched_use *uses = ozni_arena_alloc(s->c->arena, (nuse + 1) * sizeof *uses);
  if (plate_wave == nullptr || waits == nullptr || uses == nullptr) {
    s->c->oom = true;
    return false;
  }
  ozni_sched_policy pol = {.tmpl = tmpl,
                           .plate_wave = plate_wave,
                           .waits = waits,
                           .nwaits = plate_waits(s, o, nwaves, plate_wave, waits),
                           .uses = uses,
                           .nuses = use_pairs(s, o, uses),
                           .gaps = o->gaps,
                           .serves = o->serves,
                           .nwaves = nwaves,
                           .constrained = constrained,
                           .oom = &s->c->oom};
  ozni_index pf = s->config.ofile;
  ozni_index prefer = s->config.onode != 0 ? options_value(s, ozni_sema_intern(s, "prefer", 6), &pf) : 0;
  for (ozni_index v = prefer != 0 && nd(s, pf, prefer)->kind == OZNI_N_List ? nd(s, pf, prefer)->first : 0;
       v != 0 && pol.nprefer < OZNI_PREFER_COUNT; v = nd(s, pf, v)->next) {
    for (uint8_t k = 0; k < OZNI_PREFER_COUNT; k++) {
      if (str_is(S(s, nd(s, pf, v)->text), LANG_NTH(Preference, fewerWashes, k))) {
        pol.prefer[pol.nprefer++] = k;
      }
    }
  }
  return ozni_schedule_best(s->c->arena, &o->plan, &pol) == OZNI_SCHED_PLANNED;
}

static void report_use_limits(sema *s, const sched_out *o, uint32_t ntasks) {
  for (ozni_index k = 0; k < ozni_table_count(s->plates.use_limits); k++) {
    const use_limit *lim = ozni_table_get(s->plates.use_limits, k);
    for (uint32_t i = 0; i < ntasks; i++) {
      uint32_t r;
      ozni_rat wait;
      if (!ozni_sema_use_wait(s, o, lim, i, &r, &wait) || ozni_rat_cmp(wait, lim->limit) <= 0) {
        continue;
      }
      ozni_buf wb = {.a = s->c->allocator}, lb = {.a = s->c->allocator};
      ozni_sema_put_rat(&wb, wait);
      ozni_buf_puts(&wb, " s");
      ozni_sema_put_rat(&lb, lim->limit);
      ozni_buf_puts(&lb, " s");
      ozni_str what = lim->name != 0 ? S(s, lim->name) : held_text(s, lim->file, lim->holder);
      ozni_str args[3] = {what, {wb.p != nullptr ? wb.p : "", (uint32_t)wb.len},
                          {lb.p != nullptr ? lb.p : "", (uint32_t)lb.len}};
      if (!wb.failed && !lb.failed) {
        diag_node(s, OZNI_D_SCH_useWithinMissed, lim->file, nd(s, lim->file, lim->ann), args, 3);
      }
      ozni_buf_discard(&wb);
      ozni_buf_discard(&lb);
    }
  }
}

static sched_hold *collect_holds(sema *s, const plan_build *pb, const sched_out *o, uint32_t ntasks, uint32_t nwaves,
                                 uint32_t *nholds_out) {
  const ozni_sched_task *tasks = pb->tasks;
  const ozni_rat *serves = o->serves;
  sched_hold *holds = ozni_arena_alloc(s->c->arena, (2 * pb->total + 1) * sizeof *holds);
  if (holds == nullptr) {
    s->c->oom = true;
    return nullptr;
  }
  uint32_t nholds = 0;
  ozni_qty long_wait;
  bool has_long = ozni_sema_options_field(s, "longWait", &long_wait);
  for (uint32_t i = 0; i < ntasks; i++) {
    const ozni_ir_node *node = task_node(s, o, i);
    const plate_info *pi =
        node->kind == OZNI_IR_PLATE ? ozni_sema_plate_info_for(s, s->irb.ir_base + pb->node_of[i] + 1) : nullptr;
    const plate_info *ai = nullptr;
    for (ozni_index a = 0; node->kind == OZNI_IR_OP && s->plates.assemble_infos != nullptr &&
                           a < ozni_table_count(s->plates.assemble_infos);
         a++) {
      const plate_info *info = ozni_table_get(s->plates.assemble_infos, a);
      ai = info->irn == s->irb.ir_base + pb->node_of[i] + 1 ? info : ai;
    }
    if (ai != nullptr) {
      pi = ai;
    } else if (pi == nullptr || node->wave == 0 || node->wave > nwaves) {
      continue;
    }
    ozni_rat at = ai != nullptr ? tasks[i].start : serves[node->wave - 1];
    for (uint32_t j = 0; j < node->ninputs && j < pi->nitems; j++) {
      ozni_index src = ((const ozni_ir_input *)ozni_table_get(s->irb.graph.inputs, node->first_input + j))->node;
      uint32_t r = src > s->irb.ir_base ? pb->task_of[src - 1 - s->irb.ir_base] : UINT32_MAX;
      ozni_rat from = r != UINT32_MAX ? tasks[r].end_hi : ozni_rat_int(0);
      sched_hold h = {from, at, pi->file, pi->items[j], UINT32_MAX, node->src, src};
      ozni_rat item_limit;
      ozni_index item_on = 0;
      uint8_t item_timing = ozni_sema_timing_of(s, pi->file, pi->items[j], &item_limit, &item_on);
      uint8_t timing = item_timing == TIMING_CHILLED || item_timing == TIMING_FROZEN ? item_timing
                       : pi->served[j] != TIMING_NONE                               ? pi->served[j]
                       : ai != nullptr                                              ? TIMING_NONE
                                                                                    : pi->timing;
      ozni_rat late;
      if (r != UINT32_MAX && ai == nullptr &&
          (timing == TIMING_WITHIN || (timing == TIMING_WARM && ozni_rat_cmp(pi->limit, ozni_rat_int(0)) > 0)) &&
          ozni_rat_sub(at, tasks[r].end_hi, &late) == OZNI_OK && ozni_rat_cmp(late, pi->limit) > 0) {
        ozni_buf wb = {.a = s->c->allocator}, lb = {.a = s->c->allocator};
        ozni_sema_put_rat(&wb, late);
        ozni_buf_puts(&wb, " s");
        ozni_sema_put_rat(&lb, pi->limit);
        ozni_buf_puts(&lb, " s");
        ozni_str args[3] = {src_text(s, pi->file, nd(s, pi->file, pi->items[j])),
                            {wb.p != nullptr ? wb.p : "", (uint32_t)wb.len},
                            {lb.p != nullptr ? lb.p : "", (uint32_t)lb.len}};
        if (!wb.failed && !lb.failed) {
          diag_node(s, OZNI_D_SCH_serveWithinMissed, pi->file, nd(s, pi->file, pi->items[j]), args, 3);
        }
        ozni_buf_discard(&wb);
        ozni_buf_discard(&lb);
      }
      if (timing == TIMING_WARM && r != UINT32_MAX) {
        const ozni_sched_alt *alt = &pb->alt_array[tasks[r].first_alt + tasks[r].chosen];
        for (uint32_t g = 0; g < alt->ngroups && g < 64; g++) {
          h.unit = (alt->hold_mask >> g & 1) != 0 ? pb->group_array[alt->first_group + g].pick : h.unit;
        }
      } else if (timing == TIMING_CHILLED || timing == TIMING_FROZEN) {
        ozni_index cap = named(s, timing == TIMING_CHILLED ? LANG(Chilling) : LANG(Freezing));
        for (uint32_t u = pb->nunit; s->config.level == 2 && u > 0; u--) {
          const sched_unit *su = ozni_table_get(pb->units, u - 1);
          h.unit = ozni_sema_kind_is(s, su->kfile, su->knode, cap, 0) ? u - 1 : h.unit;
        }
      } else if (timing == TIMING_NONE && ai == nullptr && r != UINT32_MAX && has_long) {
        ozni_rat wait;
        if (ozni_rat_sub(at, tasks[r].end_lo, &wait) == OZNI_OK && ozni_rat_cmp(wait, long_wait.v.hi) > 0) {
          ozni_buf b = {.a = s->c->allocator};
          ozni_sema_put_rat(&b, wait);
          ozni_buf_puts(&b, " s");
          ozni_str args[2] = {src_text(s, pi->file, nd(s, pi->file, pi->items[j])),
                              {b.p != nullptr ? b.p : "", (uint32_t)b.len}};
          if (!b.failed) {
            diag_node(s, OZNI_D_SCH_longWait, pi->file, nd(s, pi->file, pi->items[j]), args, 2);
          }
          ozni_buf_discard(&b);
        }
      }
      if (h.unit != UINT32_MAX) {
        holds[nholds++] = h;
      }
    }
  }
  *nholds_out = nholds;
  return holds;
}

static void report_hold_capacity(sema *s, const plan_build *pb, const sched_hold *holds, uint32_t nholds) {
  for (uint32_t u = 0; u < pb->nunit; u++) {
    const sched_unit *su = ozni_table_get(pb->units, u);
    ozni_qty capacity;
    const kentry *entry = nullptr;
    for (ozni_index k = 0; k < ozni_table_count(s->config.kentries); k++) {
      const kentry *e = ozni_table_get(s->config.kentries, k);
      entry = e->name == su->entry ? e : entry;
    }
    if (entry == nullptr || !ozni_sema_entry_field(s, entry, "capacity", &capacity) || capacity.v.lo.den != 1 ||
        (!ozni_sema_kind_is(s, su->kfile, su->knode, named(s, LANG(Chilling)), 0) &&
         !ozni_sema_kind_is(s, su->kfile, su->knode, named(s, LANG(Freezing)), 0))) {
      continue;
    }
    for (uint32_t h = 0; h < nholds; h++) {
      uint32_t active = 0;
      for (uint32_t g = 0; g < nholds; g++) {
        active += holds[g].unit == u && ozni_rat_cmp(holds[g].start, holds[h].start) <= 0 &&
                          ozni_rat_cmp(holds[h].start, holds[g].end) < 0
                      ? 1
                      : 0;
      }
      if (holds[h].unit == u && active > (uint64_t)capacity.v.lo.num) {
        char need_txt[16], have_txt[16];
        size_t nl, hl;
        put_count(need_txt, &nl, active);
        put_count(have_txt, &hl, (uint32_t)capacity.v.lo.num);
        ozni_str args[3] = {S(s, nd(s, su->kfile, su->knode)->text), {need_txt, (uint32_t)nl},
                            {have_txt, (uint32_t)hl}};
        diag_node(s, OZNI_D_SCH_capacityShortage, holds[h].file, nd(s, holds[h].file, holds[h].plate), args, 3);
        break;
      }
    }
  }
}

static void report_critical_path(sema *s, const sched_out *o) {
  if (s->config.level == 0 && s->eval.entry_node != 0) {
    const ozni_node *entry = nd(s, s->eval.entry_file, s->eval.entry_node);
    uint32_t start, end;
    name_span(entry, S(s, entry->text), &start, &end);
    ozni_buf b = {.a = s->c->allocator};
    ozni_sema_put_rat(&b, ozni_schedule_end(&o->plan));
    ozni_buf_puts(&b, " s");
    ozni_str arg = {b.p != nullptr ? b.p : "", (uint32_t)b.len};
    if (!b.failed) {
      ozni_sema_diag(s, OZNI_D_SCH_criticalPath, s->eval.entry_file, start, end, &arg, 1);
    }
    ozni_buf_discard(&b);
  }
}

static bool schedule_steps(sema *s, sched_out *out) {
  plan_build pb;
  if (!alloc_build(s, &pb)) {
    return false;
  }
  add_kitchen_units(s, pb.units);
  ozni_qty q;
  uint32_t cooks = count_cooks(s, &q);
  uint32_t diners;
  ozni_index people = ozni_sema_diners_list(s, &diners);
  uint8_t cleanup_kind = cleanup_kind_of(s);
  uint32_t last_number;
  uint32_t ntasks = make_tasks(s, &pb, &last_number);
  if (s->c->oom) {
    return false;
  }
  link_continuations(s, &pb, ntasks);
  if (!make_dirts(s, &pb)) {
    return false;
  }
  for (uint32_t i = 0; i < ntasks; i++) {
    pb.tasks[i].targets = task_targets(s, pb.targets, s->irb.ir_base + pb.node_of[i],
                                       wnode_for(s, s->irb.ir_base + pb.node_of[i] + 1), people);
  }
  if (!copy_tables(s, &pb)) {
    return false;
  }
  ozni_index sf = s->config.ofile;
  ozni_index serve = s->config.onode != 0 ? options_value(s, ozni_sema_intern(s, "serveAt", 7), &sf) : 0;
  sched_out o = {.plan = {.tasks = pb.tasks,
                          .ntasks = ntasks,
                          .deps = pb.dep_array,
                          .alts = pb.alt_array,
                          .groups = pb.group_array,
                          .units = pb.list_array,
                          .nunits = pb.nunit,
                          .cooks = cooks,
                          .backward = serve != 0 && ozni_sema_value_qty(s, sf, serve, &q),
                          .serve_at = serve != 0 ? q.v.lo : ozni_rat_int(0),
                          .marks = pb.mark_array,
                          .cases = pb.case_array,
                          .dirts = s->config.level == 2 ? pb.dirt_array : nullptr,
                          .unit_info = s->config.level == 2 ? pb.unit_array : nullptr,
                          .cleanup = cleanup_kind,
                          .steps_used = s->eval.entry_file < s->c->nuser ? &s->c->steps_used : nullptr,
                          .max_steps = s->c->lim.steps},
                 .node_of = pb.node_of,
                 .units = pb.units,
                 .alt_variant = pb.alt_variant,
                 .dirts = pb.dirts,
                 .cases = pb.cases,
                 .targets = pb.targets,
                 .cooks = cooks,
                 .last_number = last_number};
  o.merged = pb.merged;
  o.task_of = pb.task_of;
  uint32_t nwaves = name_waves(s, pb.total, &o);
  ozni_sched_task *tmpl = mark_warm_holds(s, &pb, &o, ntasks);
  if (tmpl == nullptr) {
    return false;
  }
  if (!plan_best(s, &o, ntasks, nwaves, tmpl)) {
    return false;
  }
  report_use_limits(s, &o, ntasks);
  o.nwaves = nwaves;
  uint32_t nholds;
  sched_hold *holds = collect_holds(s, &pb, &o, ntasks, nwaves, &nholds);
  if (holds == nullptr) {
    return false;
  }
  report_hold_capacity(s, &pb, holds, nholds);
  o.holds = holds;
  o.nholds = nholds;
  o.plan.unit_info = pb.unit_array;
  o.plan.dirts = pb.dirt_array;
  report_critical_path(s, &o);
  schedule_order(s, &o);
  if (o.order != nullptr) {
    schedule_checks(s, &o);
  }
  *out = o;
  return true;
}

void ozni_sema_unknown_times(sema *s) {
  sema_site was = {s->eval.mod, s->eval.file, s->eval.trail, s->eval.quiet};
  for (ozni_index k = 0; s->asks.unstated_times != nullptr && k < ozni_table_count(s->asks.unstated_times); k++) {
    const unstated_time *held = ozni_table_get(s->asks.unstated_times, k);
    ozni_sema_site_enter(s, (sema_site){was.mod, was.file, held->trail, 0});
    ozni_str arg = S(s, held->action);
    diag_node(s, OZNI_D_SCH_durationUnknown, held->file, held->at, &arg, 1);
  }
  if (s->asks.unstated_times != nullptr) {
    ozni_table_truncate(s->asks.unstated_times, 0);
  }
  for (; s->asks.est_requests != nullptr && s->sched->time_done < s->settled->est_done; s->sched->time_done++) {
    const ozni_est_request *r = ozni_table_get(s->asks.est_requests, s->sched->time_done);
    if (r->kind != OZNI_EST_UNTIL || r->timed || r->estimated || !r->unstated) {
      continue;
    }
    ozni_sema_site_enter(s, (sema_site){was.mod, was.file, r->trail, r->quiet ? 1 : 0});
    ozni_str arg = S(s, r->action);
    diag_node(s, OZNI_D_SCH_durationUnknown, r->file, r->at, &arg, 1);
  }
  ozni_sema_site_leave(s, was);
}

static bool same_place(const ozni_diag *a, const ozni_diag *b) {
  return a->id == b->id && a->span.file == b->span.file && a->span.start == b->span.start && a->span.end == b->span.end;
}

static bool same_args(const sema *s, const ozni_diag *a, const ozni_diag *b) {
  bool same = a->nargs == b->nargs;
  for (uint16_t k = 0; same && k < a->nargs; k++) {
    same = *(const ozni_index *)ozni_table_get(s->c->diag_args, a->args + k) ==
           *(const ozni_index *)ozni_table_get(s->c->diag_args, b->args + k);
  }
  return same;
}

static bool judged_in_runs(ozni_diag_id id) {
  return ozni_diag_reads_time(id) || ozni_diag_layer(id) == OZNI_LAYER_SCHEDULE;
}

static bool claimed(const sema *s, const ozni_diag *far, const ozni_diag *near, ozni_index nnear) {
  for (ozni_index k = 0; k < nnear; k++) {
    if (same_place(&near[k], far) && same_args(s, &near[k], far)) {
      return true;
    }
  }
  return false;
}

// An unknown time stands for the interval [0, ∞). The schedule is made once with the unknown times at a bound far
// beyond any written time and once at 0: a diagnostic of both runs holds for every value, one of a single run only
// for some, and the latter is reported as possible (an info, a warning with --strict).
static bool schedule_unknown(sema *s, sched_out *o) {
  ozni_index from = ozni_table_count(s->c->diags);
  ozni_rat far_at = ozni_rat_int(10000000);
  for (uint32_t round = 0;; round++) {
    sched_out far;
    s->sched->unknown_time = far_at;
    schedule_steps(s, &far);
    ozni_index nfar = ozni_table_count(s->c->diags) - from;
    ozni_diag *seen = nfar > 0 ? ozni_arena_alloc(s->c->arena, nfar * sizeof *seen) : nullptr;
    if (nfar > 0 && seen == nullptr) {
      s->c->oom = true;
      return false;
    }
    for (ozni_index k = 0; k < nfar; k++) {
      seen[k] = *(const ozni_diag *)ozni_table_get(s->c->diags, from + k);
    }
    ozni_table_truncate(s->c->diags, from);
    s->sched->unknown_time = ozni_rat_int(0);
    bool made = schedule_steps(s, o);
    ozni_rat twice, next;
    if (made && round == 0 && ozni_rat_add(o->end, o->end, &twice) == OZNI_OK &&
        ozni_rat_cmp(twice, far_at) >= 0 && ozni_rat_add(twice, far_at, &next) == OZNI_OK) {
      far_at = next;
      ozni_table_truncate(s->c->diags, from);
      continue;
    }
    ozni_index nnear = ozni_table_count(s->c->diags) - from;
    const ozni_diag *near = nnear > 0 ? ozni_table_get(s->c->diags, from) : nullptr;
    for (ozni_index k = 0; k < nnear; k++) {
      ozni_diag *d = ozni_table_at(s->c->diags, from + k);
      bool both = false, agree = false, differs = false;
      for (ozni_index j = 0; j < nfar; j++) {
        bool here = same_place(d, &seen[j]);
        both = both || here;
        agree = agree || (here && same_args(s, d, &seen[j]));
        differs = differs || (here && !claimed(s, &seen[j], near, nnear));
      }
      bool timed = ozni_diag_reads_time(d->id);
      d->possible = judged_in_runs(d->id) && (timed ? !agree : !both);
      d->hidden = d->hidden || (timed && !agree && differs);
    }
    for (ozni_index j = 0; j < nfar; j++) {
      bool both = false;
      for (ozni_index k = 0; k < nnear && !both; k++) {
        both = same_place(ozni_table_get(s->c->diags, from + k), &seen[j]);
      }
      seen[j].possible = judged_in_runs(seen[j].id);
      seen[j].hidden = seen[j].hidden || ozni_diag_reads_time(seen[j].id);
      if (!both && !ozni_table_push(s->c->diags, &seen[j], nullptr)) {
        s->c->oom = true;
      }
    }
    return made;
  }
}

bool ozni_sema_schedule_entry(sema *s, sched_out *o) {
  ozni_index from = ozni_table_count(s->c->diags);
  bool made = unknown_times(s) ? schedule_unknown(s, o) : schedule_steps(s, o);
  bool estimated = false;
  for (ozni_index k = 0; s->settled->estimated_steps != nullptr && k < ozni_table_count(s->settled->estimated_steps);
       k++) {
    estimated = estimated || *(const ozni_index *)ozni_table_get(s->settled->estimated_steps, k) > s->irb.ir_base;
  }
  for (ozni_index k = from; estimated && k < ozni_table_count(s->c->diags); k++) {
    ozni_diag *d = ozni_table_at(s->c->diags, k);
    d->lowered = ozni_diag_reads_time(d->id);
  }
  return made;
}
