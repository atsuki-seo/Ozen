/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include <string.h>

#include "estimate.h"
#include "lang.h"
#include "text.h"

static bool ozni_estimates_code(ozni_diag_id id) {
  return ozni_diag_layer(id) == OZNI_LAYER_ANALYSIS;
}

static bool own_code(const ozni_diag *d) { return d->code_text == 0 && ozni_estimates_code(d->id); }

static bool reported(const ozni_ctx *c) {
  for (ozni_index i = 0; i < ozni_table_count(c->diags); i++) {
    const ozni_diag *d = ozni_table_get(c->diags, i);
    if (!d->hidden && own_code(d)) {
      return true;
    }
  }
  return false;
}

static bool before(ozni_str a, ozni_str b) {
  size_t n = a.len < b.len ? a.len : b.len;
  int r = n == 0 ? 0 : memcmp(a.p, b.p, n);
  return r < 0 || (r == 0 && a.len < b.len);
}

static size_t sorted_sources(const ozni_ctx *c, ozni_buf *b, ozni_str **out) {
  size_t n = c->est.sources != nullptr ? ozni_table_count(c->est.sources) : 0;
  ozni_str *v = ozni_arena_alloc(c->arena, (n + 1) * sizeof *v);
  if (v == nullptr) {
    b->failed = true;
    return 0;
  }
  for (size_t i = 0; i < n; i++) {
    ozni_str s = ozni_intern_get(c->names, *(const ozni_index *)ozni_table_get(c->est.sources, (ozni_index)i));
    size_t j = i;
    for (; j > 0 && before(s, v[j - 1]); j--) {
      v[j] = v[j - 1];
    }
    v[j] = s;
  }
  *out = v;
  return n;
}

static ozni_str version(const ozni_ctx *c) {
  return c->est.version != 0 ? ozni_intern_get(c->names, c->est.version) : (ozni_str){"", 0};
}

void ozni_estimates_line(const ozni_ctx *c, ozni_buf *b) {
  if (!c->est.on || !reported(c)) {
    return;
  }
  ozni_str v = version(c), *names = nullptr;
  size_t n = sorted_sources(c, b, &names);
  ozni_buf_puts(b, "estimates version=");
  ozni_buf_put(b, v.p, v.len);
  ozni_buf_puts(b, " sources=");
  for (size_t i = 0; i < n; i++) {
    ozni_buf_puts(b, i == 0 ? "" : ",");
    ozni_buf_put(b, names[i].p, names[i].len);
  }
  ozni_buf_puts(b, "\n");
}

void ozni_estimates_json(const ozni_ctx *c, ozni_buf *b) {
  ozni_str v = version(c), *names = nullptr;
  size_t n = sorted_sources(c, b, &names);
  ozni_buf_puts(b, c->est.on ? "{\"on\":true,\"version\":" : "{\"on\":false,\"version\":");
  ozni_buf_json(b, v.p, v.len);
  ozni_buf_puts(b, ",\"sources\":[");
  for (size_t i = 0; i < n; i++) {
    ozni_buf_puts(b, i == 0 ? "" : ",");
    ozni_buf_json(b, names[i].p, names[i].len);
  }
  ozni_buf_puts(b, "]}");
}

typedef struct reading {
  struct sema *s;
  ozni_ctx *c;
  const ozni_project *pr;
  ozni_est_sources *used;
} reading;

static const ozni_node *node_at(const reading *r, ozni_index file, ozni_index i) {
  return ozni_project_node(r->pr, file, i);
}

static bool text_is(const reading *r, ozni_index id, const char *z) {
  ozni_str t = ozni_intern_get(r->c->names, id);
  return t.len == strlen(z) && memcmp(t.p, z, t.len) == 0;
}

static ozni_index child(const reading *r, ozni_index file, ozni_index parent, ozni_node_kind kind, ozni_index name) {
  for (ozni_index k = node_at(r, file, parent)->first; k != 0; k = node_at(r, file, k)->next) {
    if (node_at(r, file, k)->kind == kind && node_at(r, file, k)->text == name) {
      return k;
    }
  }
  return 0;
}

static ozni_index child_named(const reading *r, ozni_index file, ozni_index parent, ozni_node_kind kind,
                              const char *name) {
  for (ozni_index k = node_at(r, file, parent)->first; k != 0; k = node_at(r, file, k)->next) {
    if (node_at(r, file, k)->kind == kind && text_is(r, node_at(r, file, k)->text, name)) {
      return k;
    }
  }
  return 0;
}

static uint32_t source_count(const ozni_est_sources *used) {
  return used->names != nullptr ? ozni_table_count(used->names) : 0;
}

static ozni_index source_at(const ozni_est_sources *used, uint32_t k) {
  return *(const ozni_index *)ozni_table_get(used->names, k);
}

/* Drops the names added after the first kept, when the value that cited them is not used. */
static void keep_sources(ozni_est_sources *used, uint32_t kept) {
  if (used->names != nullptr) {
    ozni_table_truncate(used->names, kept);
  }
}

static void add_source(ozni_ctx *c, ozni_est_sources *used, ozni_index name) {
  for (uint32_t k = 0; k < source_count(used); k++) {
    if (source_at(used, k) == name) {
      return;
    }
  }
  if (used->names == nullptr) {
    used->names = ozni_table_new(c->arena, sizeof(ozni_index));
  }
  if (used->names == nullptr || !ozni_table_push(used->names, &name, nullptr)) {
    c->oom = true;
  }
}

static void add_sources(ozni_ctx *c, ozni_est_sources *into, const ozni_est_sources *from) {
  for (uint32_t k = 0; k < source_count(from); k++) {
    add_source(c, into, source_at(from, k));
  }
}

static void note_source(const reading *r, ozni_index file, ozni_index owner) {
  ozni_index ann = child_named(r, file, owner, OZNI_N_Annotation, "source");
  ozni_index name = ann != 0 ? node_at(r, file, ann)->first : 0;
  if (name != 0 && node_at(r, file, name)->kind == OZNI_N_Name) {
    add_source(r->c, r->used, node_at(r, file, name)->text);
    return;
  }
  ozni_index unsourced;
  if (!ozni_intern_put(r->c->names, "unsourced", 9, &unsourced)) {
    r->c->oom = true;
    return;
  }
  add_source(r->c, r->used, unsourced);
}

static bool field_qty(const reading *r, ozni_index file, ozni_index field, ozni_qty *out) {
  if (field == 0 || !ozni_sema_quantity(r->s, file, field, out) || !out->known) {
    return false;
  }
  note_source(r, file, field);
  return true;
}

static bool thickness(const reading *r, ozni_index file, ozni_index section, const ozni_est_part *p, ozni_qty *out) {
  if (p->cut) {
    *out = p->size;
    return p->size.known;
  }
  return p->whole &&
         field_qty(r, file, child_named(r, file, section, OZNI_N_Field, EST_FIELD(ingredient_estimates_thickness)),
                   out);
}

static bool ival_mul(ozni_ival a, ozni_ival b, ozni_ival *out) {
  ozni_rat c[4];
  if (ozni_rat_mul(a.lo, b.lo, &c[0]) != OZNI_OK || ozni_rat_mul(a.lo, b.hi, &c[1]) != OZNI_OK ||
      ozni_rat_mul(a.hi, b.lo, &c[2]) != OZNI_OK || ozni_rat_mul(a.hi, b.hi, &c[3]) != OZNI_OK) {
    return false;
  }
  *out = (ozni_ival){c[0], c[0]};
  for (int k = 1; k < 4; k++) {
    out->lo = ozni_rat_cmp(c[k], out->lo) < 0 ? c[k] : out->lo;
    out->hi = ozni_rat_cmp(c[k], out->hi) > 0 ? c[k] : out->hi;
  }
  return true;
}

static bool ival_divide(ozni_ival a, ozni_ival b, ozni_ival *out) {
  ozni_ival inv;
  if (ozni_rat_cmp(b.lo, ozni_rat_int(0)) <= 0 || ozni_rat_div(ozni_rat_int(1), b.hi, &inv.lo) != OZNI_OK ||
      ozni_rat_div(ozni_rat_int(1), b.lo, &inv.hi) != OZNI_OK) {
    return false;
  }
  return ival_mul(a, inv, out);
}

static bool heating_model(const reading *r, ozni_index file, ozni_index section, ozni_index m, const ozni_est_part *p,
                          ozni_ival *out) {
  ozni_qty up, at, soften, thick;
  if (!field_qty(r, file, child_named(r, file, m, OZNI_N_Field, EST_FIELD(ingredient_heating_heatUp)), &up) ||
      !field_qty(r, file, child_named(r, file, m, OZNI_N_Field, EST_FIELD(ingredient_heating_at)), &at) ||
      !field_qty(r, file, child_named(r, file, m, OZNI_N_Field, EST_FIELD(ingredient_heating_soften)), &soften)) {
    return false;
  }
  uint32_t kept = source_count(r->used);
  if (!thickness(r, file, section, p, &thick) || memcmp(thick.d.e, at.d.e, sizeof at.d.e) != 0) {
    keep_sources(r->used, kept);
    thick = at;
  }
  ozni_ival ratio, square, scaled;
  return ival_divide(thick.v, at.v, &ratio) && ival_mul(ratio, ratio, &square) && ival_mul(up.v, square, &scaled) &&
         ozni_ival_add(scaled, soften.v, out) == OZNI_OK;
}

ozni_est_fault ozni_estimate_value(struct sema *s, ozni_index file, ozni_index holder, const ozni_dimvec *want,
                                   ozni_qty *out) {
  if (ozni_sema_reversed(s, file, holder)) {
    return OZNI_EST_FAULT_REVERSED;
  }
  if (!ozni_sema_quantity(s, file, holder, out) || !out->known || memcmp(out->d.e, want->e, sizeof want->e) != 0) {
    return OZNI_EST_FAULT_KIND;
  }
  return ozni_rat_cmp(out->v.lo, ozni_rat_int(0)) > 0 ? OZNI_EST_FAULT_NONE : OZNI_EST_FAULT_RANGE;
}

static ozni_index record_of(const reading *r, ozni_index file, ozni_index property) {
  ozni_index v = node_at(r, file, property)->first;
  while (v != 0 && node_at(r, file, v)->kind == OZNI_N_Annotation) {
    v = node_at(r, file, v)->next;
  }
  return v != 0 && node_at(r, file, v)->kind == OZNI_N_Record ? v : 0;
}

static bool heat_rate(const reading *r, const char *item, const char *over, const char *under, ozni_index heat,
                      ozni_qty *out) {
  ozni_index pf, pn, entry = 0;
  ozni_dimvec rate;
  if (heat == 0 || !ozni_sema_find(r->s, item, &pf, &pn) || node_at(r, pf, pn)->kind != OZNI_N_Property ||
      !ozni_sema_dims(r->s, over, under, &rate)) {
    return false;
  }
  ozni_index record = record_of(r, pf, pn);
  for (ozni_index e = record != 0 ? node_at(r, pf, record)->first : 0; e != 0; e = node_at(r, pf, e)->next) {
    if (node_at(r, pf, e)->kind == OZNI_N_Entry && node_at(r, pf, e)->text == heat) {
      if (entry != 0) {
        return false;
      }
      entry = e;
    }
  }
  if (entry == 0 || ozni_estimate_value(r->s, pf, entry, &rate, out) != OZNI_EST_FAULT_NONE) {
    return false;
  }
  note_source(r, pf, pn);
  return true;
}

typedef enum rise_kind { RISE_NONE, RISE_FOUND, RISE_OVERFLOW } rise_kind;

static rise_kind rise_of(const reading *r, ozni_index heat, const ozni_est_part *parts, uint32_t n, ozni_ival *out) {
  ozni_ival volume = {ozni_rat_int(0), ozni_rat_int(0)};
  bool any = false;
  for (uint32_t i = 0; i < n; i++) {
    if (parts[i].heated) {
      return RISE_NONE;
    }
    if (!parts[i].liquid || parts[i].hot) {
      continue;
    }
    if (!parts[i].cold || !parts[i].volume.known) {
      return RISE_NONE;
    }
    if (ozni_ival_add(volume, parts[i].volume.v, &volume) != OZNI_OK) {
      return RISE_OVERFLOW;
    }
    any = true;
  }
  uint32_t kept = source_count(r->used);
  ozni_qty rate;
  if (!any || !heat_rate(r, ITEM(riseTime), LANG(Time), LANG(Volume), heat, &rate)) {
    keep_sources(r->used, kept);
    return RISE_NONE;
  }
  if (!ival_mul(volume, rate.v, out)) {
    keep_sources(r->used, kept);
    return RISE_OVERFLOW;
  }
  return RISE_FOUND;
}

static bool ozni_estimate_leaf_time(struct sema *s, ozni_ctx *c, const ozni_project *pr, ozni_index action,
                                    ozni_index stage, const ozni_est_part *part, ozni_est_sources *used,
                                    ozni_ival *out) {
  reading r = {s, c, pr, used};
  ozni_index file, section;
  if (part->file == UINT32_MAX || !ozni_project_estimates(pr, part->file, part->node, &file, &section)) {
    return false;
  }
  ozni_index heat = child_named(&r, file, section, OZNI_N_Section, EST_FIELD(ingredient_estimates_heating));
  ozni_index m = heat != 0 ? child(&r, file, heat, OZNI_N_Section, action) : 0;
  if (m == 0) {
    return false;
  }
  uint32_t kept = source_count(used);
  ozni_qty at_stage;
  if (field_qty(&r, file, child(&r, file, m, OZNI_N_Field, stage), &at_stage)) {
    *out = at_stage.v;
    return true;
  }
  keep_sources(used, kept);
  if (text_is(&r, stage, LANG_OF(doneness, done)) && heating_model(&r, file, section, m, part, out)) {
    return true;
  }
  keep_sources(used, kept);
  return false;
}

void ozni_estimate_until(struct sema *s, ozni_ctx *c, const ozni_project *pr, ozni_index action, ozni_index stage,
                         ozni_index heat, const ozni_est_part *parts, uint32_t n, ozni_est_until *out) {
  *out = (ozni_est_until){.first = UINT32_MAX};
  ozni_est_sources risen = {0};
  reading r = {s, c, pr, &risen};
  ozni_ival rise;
  bool rising = rise_of(&r, heat, parts, n, &rise) == RISE_FOUND;
  for (uint32_t i = 0; i < n; i++) {
    ozni_ival v;
    if (!ozni_estimate_leaf_time(s, c, pr, action, stage, &parts[i], &out->used, &v)) {
      continue;
    }
    ozni_ival with;
    if (rising && ozni_ival_add(v, rise, &with) == OZNI_OK) {
      v = with;
      add_sources(c, &out->used, &risen);
    }
    if (!out->found) {
      out->range = v;
      out->first = i;
      out->found = true;
    } else {
      out->range.lo = ozni_rat_cmp(v.lo, out->range.lo) < 0 ? v.lo : out->range.lo;
      out->range.hi = ozni_rat_cmp(v.hi, out->range.hi) > 0 ? v.hi : out->range.hi;
    }
  }
}

void ozni_estimate_written(struct sema *s, ozni_ctx *c, const ozni_project *pr, ozni_index action,
                           const ozni_est_part *parts, uint32_t n, ozni_ival time, ozni_est_written *out) {
  *out = (ozni_est_written){0};
  for (uint32_t i = 0; i < n; i++) {
    ozni_est_sources used = {0};
    ozni_ival v;
    if (parts[i].stage == 0 || !ozni_estimate_leaf_time(s, c, pr, action, parts[i].stage, &parts[i], &used, &v) ||
        ozni_rat_cmp(ozni_rat_ceil(time.hi), ozni_rat_floor(v.lo)) >= 0 ||
        (out->found && ozni_rat_cmp(v.lo, out->range.lo) <= 0)) {
      continue;
    }
    *out = (ozni_est_written){.found = true, .leaf = i, .range = v, .used = used};
  }
}

bool ozni_estimate_heating_known(struct sema *s, ozni_ctx *c, const ozni_project *pr, ozni_index action,
                                 const ozni_est_part *part) {
  ozni_est_sources used = {0};
  ozni_ival v;
  return ozni_estimate_leaf_time(s, c, pr, action, part->stage, part, &used, &v);
}

void ozni_estimate_evaporation(struct sema *s, ozni_ctx *c, const ozni_project *pr, ozni_index heat,
                               const ozni_est_part *parts, uint32_t n, ozni_ival time, ozni_est_evaporation *out) {
  *out = (ozni_est_evaporation){0};
  ozni_ival volume = {ozni_rat_int(0), ozni_rat_int(0)}, mass = volume;
  bool any = false;
  for (uint32_t i = 0; i < n; i++) {
    if (parts[i].solid && parts[i].mass.known && ozni_ival_add(mass, parts[i].mass.v, &mass) != OZNI_OK) {
      return;
    }
    if (!parts[i].liquid || parts[i].oil) {
      continue;
    }
    if (!parts[i].volume.known || ozni_ival_add(volume, parts[i].volume.v, &volume) != OZNI_OK) {
      return;
    }
    any = true;
  }
  // The std's base units are g and ml, so the two values compare a gram with a millilitre.
  if (!any || ozni_rat_cmp(mass.hi, volume.lo) > 0) {
    return;
  }
  reading r = {s, c, pr, &out->used};
  ozni_qty rate;
  ozni_ival away;
  if (!any || !heat_rate(&r, ITEM(evaporationRate), LANG(Volume), LANG(Time), heat, &rate) ||
      !ival_divide(volume, rate.v, &away)) {
    return;
  }
  ozni_ival added;
  rise_kind risen = rise_of(&r, heat, parts, n, &added);
  if (risen == RISE_OVERFLOW || (risen == RISE_FOUND && ozni_ival_add(away, added, &away) != OZNI_OK) ||
      ozni_rat_cmp(ozni_rat_floor(time.lo), ozni_rat_ceil(away.hi)) <= 0) {
    return;
  }
  out->found = true;
  out->range = away;
}

bool ozni_estimate_wait(struct sema *s, ozni_ctx *c, const ozni_project *pr, ozni_ival wait, ozni_est_wait *out) {
  *out = (ozni_est_wait){0};
  reading r = {s, c, pr, &out->used};
  ozni_index pf, pn;
  ozni_dimvec time;
  ozni_qty limit;
  if (!ozni_sema_find(s, ITEM(waitLimit), &pf, &pn) || node_at(&r, pf, pn)->kind != OZNI_N_Property ||
      !ozni_sema_dims(s, LANG(Time), nullptr, &time) ||
      ozni_estimate_value(s, pf, pn, &time, &limit) != OZNI_EST_FAULT_NONE || ozni_rat_cmp(wait.lo, limit.v.hi) <= 0) {
    return false;
  }
  note_source(&r, pf, pn);
  out->limit = limit.v;
  return true;
}

void ozni_estimate_order(struct sema *s, ozni_ctx *c, const ozni_project *pr, ozni_index action, ozni_index stage,
                         const ozni_est_part *parts, uint32_t n, ozni_est_order *out) {
  *out = (ozni_est_order){0};
  ozni_ival *times = ozni_arena_alloc(c->arena, (n + 1) * sizeof *times);
  ozni_est_sources *used = ozni_arena_alloc(c->arena, (n + 1) * sizeof *used);
  bool *timed = ozni_arena_alloc(c->arena, (n + 1) * sizeof *timed);
  if (times == nullptr || used == nullptr || timed == nullptr) {
    c->oom = true;
    return;
  }
  for (uint32_t i = 0; i < n; i++) {
    used[i] = (ozni_est_sources){0};
    timed[i] = parts[i].doneness && ozni_estimate_leaf_time(s, c, pr, action, stage, &parts[i], &used[i], &times[i]);
  }
  for (uint32_t a = 0; a < n; a++) {
    for (uint32_t b = 0; timed[a] && parts[a].heated && b < n; b++) {
      if (!timed[b] || parts[b].heated || ozni_rat_cmp(times[a].hi, times[b].lo) >= 0) {
        continue;
      }
      *out = (ozni_est_order){.found = true, .heated = a, .raw = b, .used = used[a]};
      add_sources(c, &out->used, &used[b]);
      return;
    }
  }
}

static void put_whole(ozni_buf *b, ozni_rat r) {
  if (r.num < 0) {
    ozni_buf_puts(b, "-");
    ozni_buf_putu(b, (uint64_t)-r.num);
  } else {
    ozni_buf_putu(b, (uint64_t)r.num);
  }
}

void ozni_estimates_note(ozni_ctx *c, const ozni_est_sources *used) {
  ozni_est_sources noted = {c->est.sources};
  add_sources(c, &noted, used);
  c->est.sources = noted.names;
}

static ozni_str seconds_text(ozni_ctx *c, ozni_rat lo, ozni_rat hi) {
  ozni_buf b = {.a = c->allocator};
  put_whole(&b, lo);
  if (ozni_rat_cmp(lo, hi) != 0) {
    ozni_buf_puts(&b, "..");
    put_whole(&b, hi);
  }
  ozni_buf_puts(&b, " s");
  ozni_index range = 0;
  if (b.failed || !ozni_intern_put(c->names, b.p, b.len, &range)) {
    c->oom = true;
  }
  ozni_buf_discard(&b);
  return ozni_intern_get(c->names, range);
}

ozni_str ozni_estimate_seconds(ozni_ctx *c, ozni_ival v) {
  return seconds_text(c, ozni_rat_floor(v.lo), ozni_rat_ceil(v.hi));
}

ozni_str ozni_estimate_minutes(ozni_ctx *c, ozni_ival v) {
  ozni_rat lo = ozni_rat_floor(v.lo), hi = ozni_rat_ceil(v.hi);
  if (lo.num >= 60) {
    lo.num -= lo.num % 60;
  }
  if (hi.num >= 60 && hi.num % 60 != 0 && hi.num <= INT64_MAX - 60) {
    hi.num += 60 - hi.num % 60;
  }
  return seconds_text(c, lo, hi);
}

uint16_t ozni_estimate_used(ozni_ctx *c, const ozni_est_until *e, ozni_str action, ozni_str *args) {
  ozni_estimates_note(c, &e->used);
  args[0] = action;
  args[1] = ozni_estimate_seconds(c, e->range);
  args[2] = (ozni_str){"heating", 7};
  return 3;
}

ozni_est_flow ozni_estimate_flow(const ozni_est_volume *leaves, uint32_t n) {
  ozni_ival sum[2] = {{ozni_rat_int(0), ozni_rat_int(0)}, {ozni_rat_int(0), ozni_rat_int(0)}};
  bool any = false;
  for (uint32_t i = 0; i < n; i++) {
    ozni_ival *into = &sum[leaves[i].liquid ? 1 : 0];
    if (!leaves[i].known || ozni_ival_add(*into, leaves[i].v, into) != OZNI_OK) {
      return OZNI_EST_FLOW_NONE;
    }
    any = any || leaves[i].liquid;
  }
  if (!any || ozni_rat_cmp(sum[1].hi, sum[0].lo) < 0) {
    return OZNI_EST_FLOW_NONE;
  }
  return ozni_rat_cmp(sum[1].lo, sum[0].hi) >= 0 ? OZNI_EST_FLOW_SURE : OZNI_EST_FLOW_MAY;
}
