/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include <string.h>

#include "lang.h"
#include "plan.h"
#include "sema.h"
#include "sema_int.h"
#include "text.h"

static void put_temp(sema *s, ozni_buf *b, ozni_rat temp) {
  ozni_qty q = {.v = {temp, temp}, .known = true};
  int dim = ozni_sema_dim_index(s, named(s, LANG(Temperature)));
  if (dim >= 0) {
    q.d.e[dim] = 1;
  }
  ozni_sema_put_qty(s, b, q);
}

static bool until_marked(const sema *s, ozni_index irn) {
  const until_mark *um = nullptr;
  for (ozni_index m = 0; s->until_marks != nullptr && m < ozni_table_count(s->until_marks); m++) {
    const until_mark *mm = ozni_table_get(s->until_marks, m);
    um = mm->irn == irn ? mm : um;
  }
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

typedef struct sched_unit {
  ozni_index entry;
  uint32_t number;
  ozni_index kfile;
  ozni_index knode;
  ozni_index label;
} sched_unit;

typedef struct sched_dirt {
  ozni_index name;
  ozni_index dfile;
  ozni_index dnode;
  ozni_index allergy;
  bool stain;
} sched_dirt;

static_assert(OZNI_LANG_N_cleaning == 4 && OZNI_CLEAN_NONE == 0 &&
              LANG_INDEX(cleaning, none, rinse) == OZNI_CLEAN_RINSE &&
              LANG_INDEX(cleaning, none, wash) == OZNI_CLEAN_WASH &&
              LANG_INDEX(cleaning, none, soakThenWash) == OZNI_CLEAN_SOAK_WASH);

static_assert(OZNI_LANG_N_Cleanup == 3 && OZNI_CLEANUP_NONE == 0 &&
              LANG_INDEX(Cleanup, none, beforeMeal) == OZNI_CLEANUP_BEFORE_MEAL &&
              LANG_INDEX(Cleanup, none, afterMeal) == OZNI_CLEANUP_AFTER_MEAL);

static const char *clean_word(uint8_t level) { return LANG_NTH(cleaning, none, level); }

static const char *extra_word(uint8_t kind) {
  return kind == OZNI_EXTRA_WASH    ? clean_word(OZNI_CLEAN_WASH)
         : kind == OZNI_EXTRA_RINSE ? clean_word(OZNI_CLEAN_RINSE)
         : kind == OZNI_EXTRA_SOAK  ? "soak"
         : kind == OZNI_EXTRA_WIPE  ? LANG(wipe)
         : kind == OZNI_EXTRA_RUN   ? "run"
                                    : "preheat";
}

static void put_json_str(ozni_buf *b, ozni_str v) {
  ozni_buf_puts(b, "\"");
  ozni_buf_put(b, v.p, v.len);
  ozni_buf_puts(b, "\"");
}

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

static const sched_unit *unit_at(const sched_out *o, uint32_t u) { return ozni_table_get(o->units, u); }

static bool kind_prop(sema *s, ozni_index kfile, ozni_index knode, const char *key, ozni_qty *out, uint32_t depth) {
  if (depth > 16) {
    return false;
  }
  if (ozni_sema_prop_at(s, kfile, ozni_sema_section_field(s, kfile, knode, "props", key), out)) {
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

static bool std_qty(sema *s, const char *name, ozni_qty *out) {
  ozni_index pf, pn;
  return ozni_sema_find_def(s, ozni_sema_intern(s, name, strlen(name)), &pf, &pn) && nd(s, pf, pn)->first != 0 &&
         ozni_sema_value_qty(s, pf, nd(s, pf, pn)->first, out);
}

static ozni_rat later_rat(ozni_rat a, ozni_rat b) { return ozni_rat_cmp(a, b) > 0 ? a : b; }

static ozni_sched_unit unit_info_for(sema *s, const sched_unit *su) {
  ozni_sched_unit ui = {.clean_lo = ozni_rat_int(0),
                        .clean_hi = ozni_rat_int(0),
                        .category = OZNI_UNIT_OTHER,
                        .preheat_lo = ozni_rat_int(0),
                        .preheat_hi = ozni_rat_int(0)};
  ozni_qty q;
  bool has = false;
  if (nd(s, su->kfile, su->knode)->kind == OZNI_N_Vessel) {
    ui.category = OZNI_UNIT_VESSEL;
    has = std_qty(s, LANG(tablewareWashTime), &q);
  } else if (ozni_sema_kind_is(s, su->kfile, su->knode, named(s, LANG(Tool)), 0)) {
    ui.category = OZNI_UNIT_TOOL;
    has = kind_prop(s, su->kfile, su->knode, "washTime", &q, 0);
  } else if (ozni_sema_kind_is(s, su->kfile, su->knode, named(s, LANG(Dishwasher)), 0)) {
    ui.dishwasher = true;
    has = kind_prop(s, su->kfile, su->knode, "runTime", &q, 0);
  } else if (ozni_sema_kind_is(s, su->kfile, su->knode, named(s, LANG(Place)), 0)) {
    ui.category = OZNI_UNIT_PLACE;
    ui.sink = ozni_sema_kind_is(s, su->kfile, su->knode, named(s, LANG(Sink)), 0);
    has = kind_prop(s, su->kfile, su->knode, "wipeTime", &q, 0);
  }
  if (has) {
    ui.clean_lo = q.v.lo;
    ui.clean_hi = q.v.hi;
  }
  if (kind_prop(s, su->kfile, su->knode, "preheatTime", &q, 0)) {
    ui.preheat_lo = q.v.lo;
    ui.preheat_hi = q.v.hi;
  }
  return ui;
}

static uint32_t target_bit(ozni_table *targets, ozni_index name) {
  for (ozni_index k = 0; k < ozni_table_count(targets); k++) {
    if (*(const ozni_index *)ozni_table_get(targets, k) == name) {
      return k;
    }
  }
  if (ozni_table_count(targets) >= 64 || !ozni_table_push(targets, &name, nullptr)) {
    return UINT32_MAX;
  }
  return ozni_table_count(targets) - 1;
}

static ozni_index prefixed_allergy(sema *s, ozni_index allergy) {
  ozni_str k = S(s, allergy), who = LANG_STR(allergicPerson);
  char buf[160];
  if (who.len + k.len + 2 > sizeof buf) {
    return 0;
  }
  ozni_copy(buf, who.p, who.len);
  buf[who.len] = '(';
  ozni_copy(buf + who.len + 1, k.p, k.len);
  buf[who.len + 1 + k.len] = ')';
  return ozni_sema_intern(s, buf, who.len + k.len + 2);
}

static void dirt_cases(sema *s, const sched_dirt *d, ozni_table *cases, ozni_table *targets,
                       ozni_sched_dirt *out) {
  out->first_case = ozni_table_count(cases);
  out->ncases = 0;
  for (ozni_index t = nd(s, d->dfile, d->dnode)->first; t != 0; t = nd(s, d->dfile, t)->next) {
    if (nd(s, d->dfile, t)->kind != OZNI_N_TypeRef) {
      continue;
    }
    for (ozni_index r = 0; s->wrules != nullptr && r < ozni_table_count(s->wrules); r++) {
      const wrule *w = ozni_table_get(s->wrules, r);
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
            ozni_index name = str_is(tn, LANG(allergicPerson)) ? (d->allergy != 0 ? prefixed_allergy(s, d->allergy) : 0)
                                                           : target->text;
            uint32_t bit = name != 0 ? target_bit(targets, name) : UINT32_MAX;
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
    if (((const sched_dirt *)ozni_table_get(dirts, k))->name == m->dirt) {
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
  for (ozni_index k = 0; s->wnodes != nullptr && k < ozni_table_count(s->wnodes); k++) {
    const wnode *w = ozni_table_get(s->wnodes, k);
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
  for (ozni_index k = 0; s->picks != nullptr && k < ozni_table_count(s->picks); k++) {
    const pick_range *r = ozni_table_get(s->picks, k);
    mask |= table_index >= r->first && table_index < r->end ? r->people : 0;
  }
  for (ozni_index b = 0; b < ozni_table_count(targets); b++) {
    ozni_index name = *(const ozni_index *)ozni_table_get(targets, b);
    ozni_str text = S(s, name);
    bool hit = false;
    if (ozni_sema_after_head(text, LANG(allergicPerson), '(').len > 0) {
      ozni_index kind = ozni_sema_allergen_kind(s, text);
      uint32_t who = 0;
      for (ozni_index p = people != 0 && nd(s, s->ofile, people)->kind == OZNI_N_List
                              ? nd(s, s->ofile, people)->first
                              : 0;
           p != 0 && !hit; p = nd(s, s->ofile, p)->next, who++) {
        hit = who < 64 && (mask >> who & 1) != 0 && ozni_sema_person_allergic(s, s->ofile, p, kind);
      }
    } else {
      hit = wnode_has(s, w, name) || wnode_has(s, w, capitalized(s, name));
    }
    out |= hit ? (uint64_t)1 << b : 0;
  }
  return out;
}

static const plate_info *plate_info_for(const sema *s, ozni_index irn) {
  for (ozni_index k = 0; s->plate_infos != nullptr && k < ozni_table_count(s->plate_infos); k++) {
    const plate_info *pi = ozni_table_get(s->plate_infos, k);
    if (pi->irn == irn) {
      return pi;
    }
  }
  return nullptr;
}

static ozni_index cut_key(sema *s, const ozni_ir_node *node) {
  bool cutting = false;
  for (uint32_t r = 0; r < node->nreqs; r++) {
    cutting = cutting || str_is(S(s, ((const ozni_ir_req *)ozni_table_get(s->ir.reqs, node->first_req + r))->text),
                                LANG(CuttingSurface));
  }
  if (!cutting || node->kind != OZNI_IR_OP) {
    return 0;
  }
  ozni_str label = S(s, node->label), text = S(s, node->text);
  char buf[512];
  size_t len = 0;
  for (size_t i = 0; i < label.len && len < sizeof buf; i++) {
    buf[len++] = label.p[i];
  }
  bool output = false;
  for (size_t i = 0; i < text.len && len < sizeof buf; i++) {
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
    if (!output) {
      buf[len++] = text.p[i];
    }
  }
  return len < sizeof buf ? ozni_sema_intern(s, buf, len) : 0;
}

static const ozni_ir_node *task_node(const sema *s, const sched_out *o, uint32_t i) {
  return ozni_table_get(s->ir.nodes, s->ir_base + o->node_of[i]);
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

static bool use_wait(const sema *s, const sched_out *o, const use_limit *lim, uint32_t i, uint32_t *producer,
                     ozni_rat *wait) {
  uint32_t total = ozni_table_count(s->ir.nodes) - s->ir_base;
  if (lim->irn <= s->ir_base || lim->irn - 1 - s->ir_base >= total) {
    return false;
  }
  uint32_t r = o->task_of[lim->irn - 1 - s->ir_base];
  if (r == UINT32_MAX || r == i) {
    return false;
  }
  const ozni_ir_node *node = task_node(s, o, i);
  for (uint32_t j = 0; j < node->ninputs; j++) {
    if (((const ozni_ir_input *)ozni_table_get(s->ir.inputs, node->first_input + j))->node == lim->irn) {
      *producer = r;
      return ozni_rat_sub(o->plan.tasks[i].start, o->plan.tasks[r].end_hi, wait) == OZNI_OK;
    }
  }
  return false;
}

static ozni_str dirt_text(sema *s, const sched_out *o, uint32_t dirt) {
  return dirt != UINT32_MAX ? S(s, ((const sched_dirt *)ozni_table_get(o->dirts, dirt))->name)
                            : (ozni_str){"use", 3};
}

void ozni_sema_schedule_json(sema *s, const sched_out *o) {
  ozni_buf *b = s->out;
  const ozni_sched *p = &o->plan;
  static const char *const categories[] = {"other", "tool", "place", "vessel"};
  ozni_buf_puts(b, "{\"schemaVersion\":1,\"cooks\":");
  ozni_buf_putu(b, o->cooks);
  ozni_buf_puts(b, ",\"cleanup\":\"");
  ozni_buf_puts(b, LANG_NTH(Cleanup, none, p->cleanup));
  ozni_buf_puts(b, "\",\"rules\":[");
  for (ozni_index d = 0; d < ozni_table_count(o->dirts); d++) {
    const ozni_sched_dirt *sd = &p->dirts[d];
    ozni_buf_puts(b, d == 0 ? "{\"dirt\":" : ",{\"dirt\":");
    put_json_str(b, dirt_text(s, o, d));
    ozni_buf_puts(b, ",\"cases\":[");
    for (uint32_t c = 0; c < sd->ncases; c++) {
      const ozni_sched_case *k = &p->cases[sd->first_case + c];
      ozni_buf_puts(b, c == 0 ? "{\"rule\":" : ",{\"rule\":");
      ozni_buf_putu(b, k->rule);
      ozni_buf_puts(b, ",\"level\":\"");
      ozni_buf_puts(b, clean_word(k->level));
      ozni_buf_puts(b, "\",\"when\":");
      if (k->when == OZNI_WHEN_DEFAULT) {
        ozni_buf_puts(b, "null");
      } else if (k->when == OZNI_WHEN_SAME_FOOD) {
        put_json_str(b, LANG_STR(sameFoodSameState));
      } else if (k->when == OZNI_WHEN_SAME_TOOL) {
        put_json_str(b, LANG_STR(sameTool));
      } else {
        uint32_t bit = 0;
        while (bit < 64 && (k->bits >> bit & 1) == 0) {
          bit++;
        }
        put_json_str(b, bit < ozni_table_count(o->targets)
                            ? S(s, *(const ozni_index *)ozni_table_get(o->targets, bit))
                            : (ozni_str){"", 0});
      }
      ozni_buf_puts(b, "}");
    }
    ozni_buf_puts(b, "]}");
  }
  ozni_buf_puts(b, "],\"waves\":[");
  for (uint32_t w = 0; w < o->nwaves; w++) {
    ozni_buf_puts(b, w == 0 ? "{\"id\":" : ",{\"id\":");
    ozni_buf_putu(b, w + 1);
    ozni_buf_puts(b, ",\"serveAt\":");
    ozni_sema_put_json_rat(b, o->serves[w]);
    ozni_buf_puts(b, ",\"after\":");
    if (w > 0) {
      ozni_buf_putu(b, w);
    } else {
      ozni_buf_puts(b, "null");
    }
    ozni_buf_puts(b, ",\"gap\":");
    ozni_sema_put_json_rat(b, o->gaps[w]);
    ozni_buf_puts(b, "}");
  }
  ozni_buf_puts(b, "],\"dishes\":[");
  bool first_dish = true;
  for (uint32_t i = 0; i < p->ntasks; i++) {
    const ozni_ir_node *node = task_node(s, o, i);
    const plate_info *pi = node->kind == OZNI_IR_PLATE ? plate_info_for(s, s->ir_base + o->node_of[i] + 1) : nullptr;
    bool limited = pi != nullptr && (pi->timing == TIMING_WITHIN ||
                                     (pi->timing == TIMING_WARM && ozni_rat_cmp(pi->limit, ozni_rat_int(0)) > 0));
    for (uint32_t j = 0; limited && j < node->ninputs; j++) {
      ozni_index src = ((const ozni_ir_input *)ozni_table_get(s->ir.inputs, node->first_input + j))->node;
      uint32_t r = src > s->ir_base ? o->task_of[src - 1 - s->ir_base] : UINT32_MAX;
      if (r == UINT32_MAX) {
        continue;
      }
      ozni_buf_puts(b, first_dish ? "{\"id\":" : ",{\"id\":");
      first_dish = false;
      ozni_buf_putu(b, task_node(s, o, r)->number);
      ozni_buf_puts(b, ",\"serveWithin\":");
      ozni_sema_put_json_rat(b, pi->limit);
      ozni_buf_puts(b, ",\"wave\":");
      ozni_buf_putu(b, node->wave);
      ozni_buf_puts(b, ",\"ready\":");
      ozni_buf_putu(b, task_node(s, o, r)->number);
      ozni_rat late;
      bool missed = node->wave >= 1 && node->wave <= o->nwaves &&
                    ozni_rat_sub(o->serves[node->wave - 1], p->tasks[r].end_hi, &late) == OZNI_OK &&
                    ozni_rat_cmp(late, pi->limit) > 0;
      ozni_buf_puts(b, missed ? ",\"missed\":true}" : ",\"missed\":false}");
    }
  }
  ozni_buf_puts(b, "],\"resources\":[");
  for (ozni_index u = 0; u < ozni_table_count(o->units); u++) {
    const sched_unit *su = unit_at(o, u);
    ozni_buf_puts(b, u == 0 ? "{\"id\":" : ",{\"id\":");
    put_json_str(b, S(s, su->label));
    ozni_buf_puts(b, ",\"kind\":");
    put_json_str(b, S(s, nd(s, su->kfile, su->knode)->text));
    const ozni_sched_unit *ui = &p->unit_info[u];
    bool fixture = ui->category == OZNI_UNIT_PLACE && ozni_rat_cmp(ui->clean_hi, ozni_rat_int(0)) == 0;
    ozni_buf_puts(b, ",\"capacity\":1,\"category\":\"");
    ozni_buf_puts(b, fixture ? "fixture" : categories[ui->category]);
    ozni_buf_puts(b, "\"}");
  }
  ozni_buf_puts(b, "],\"tasks\":[");
  for (uint32_t i = 0; i < p->ntasks; i++) {
    const ozni_sched_task *t = &p->tasks[i];
    const ozni_ir_node *node = task_node(s, o, i);
    const ozni_sched_alt *alt = &p->alts[t->first_alt + t->chosen];
    ozni_buf_puts(b, i == 0 ? "{\"id\":" : ",{\"id\":");
    ozni_buf_putu(b, node->number);
    ozni_buf_puts(b, node->kind == OZNI_IR_PLATE ? ",\"kind\":\"plate\",\"op\":" : ",\"kind\":\"op\",\"op\":");
    put_json_str(b, S(s, node->label));
    ozni_buf_puts(b, ",\"deps\":[");
    for (uint32_t d = 0; d < t->ndeps; d++) {
      ozni_buf_puts(b, d == 0 ? "" : ",");
      ozni_buf_putu(b, task_node(s, o, p->deps[t->first_dep + d])->number);
    }
    ozni_buf_puts(b, "],\"start\":");
    ozni_sema_put_json_rat(b, t->start);
    ozni_buf_puts(b, ",\"endHi\":");
    ozni_sema_put_json_rat(b, t->end_hi);
    ozni_buf_puts(b, ",\"endLo\":");
    ozni_sema_put_json_rat(b, t->end_lo);
    ozni_buf_puts(b, ",\"cook\":");
    if (t->cook != 0) {
      ozni_buf_putu(b, t->cook);
    } else {
      ozni_buf_puts(b, "null");
    }
    ozni_buf_puts(b, ",\"uses\":[");
    bool needs = false;
    for (uint32_t g = 0; g < alt->ngroups; g++) {
      ozni_buf_puts(b, g == 0 ? "" : ",");
      put_json_str(b, S(s, unit_at(o, p->groups[alt->first_group + g].pick)->label));
      needs = needs || p->groups[alt->first_group + g].heated;
    }
    for (uint32_t g = 0, n = 0; needs && g < alt->ngroups; g++) {
      const ozni_sched_group *grp = &p->groups[alt->first_group + g];
      if (!grp->heated) {
        continue;
      }
      ozni_buf_puts(b, n++ == 0 ? "],\"needs\":[{\"resource\":" : ",{\"resource\":");
      put_json_str(b, S(s, unit_at(o, grp->pick)->label));
      if (grp->level != 0) {
        ozni_buf_puts(b, ",\"level\":");
        put_json_str(b, S(s, grp->level));
      } else {
        ozni_buf_puts(b, ",\"temp\":");
        ozni_sema_put_json_rat(b, grp->temp);
      }
      ozni_buf_puts(b, "}");
    }
    ozni_buf_puts(b, "],\"leaves\":[");
    for (uint32_t m = 0; m < alt->nmarks; m++) {
      const ozni_sched_mark *mk = &p->marks[alt->first_mark + m];
      ozni_buf_puts(b, m == 0 ? "{\"resource\":" : ",{\"resource\":");
      put_json_str(b, S(s, unit_at(o, p->groups[alt->first_group + mk->group].pick)->label));
      ozni_buf_puts(b, ",\"dirt\":");
      put_json_str(b, dirt_text(s, o, mk->dirt));
      ozni_buf_puts(b, ",\"food\":");
      if (mk->food != 0) {
        put_json_str(b, S(s, mk->food));
      } else {
        ozni_buf_puts(b, "null");
      }
      ozni_buf_puts(b, "}");
    }
    ozni_buf_puts(b, "],\"food\":");
    if (t->food != 0) {
      put_json_str(b, S(s, t->food));
    } else {
      ozni_buf_puts(b, "null");
    }
    ozni_buf_puts(b, ",\"targets\":[");
    bool first = true;
    for (ozni_index k = 0; k < ozni_table_count(o->targets); k++) {
      if ((t->targets >> k & 1) != 0) {
        ozni_buf_puts(b, first ? "" : ",");
        put_json_str(b, S(s, *(const ozni_index *)ozni_table_get(o->targets, k)));
        first = false;
      }
    }
    ozni_buf_puts(b, "]");
    for (uint32_t g = 0; g < alt->ngroups; g++) {
      const ozni_sched_group *grp = &p->groups[alt->first_group + g];
      if (grp->cont_after && grp->partner != 0 && grp->partner <= p->ntasks) {
        ozni_buf_puts(b, ",\"continues\":");
        ozni_buf_putu(b, task_node(s, o, grp->partner - 1)->number);
        break;
      }
    }
    ozni_buf_puts(b, alt->hands ? ",\"unattended\":false,\"wave\":" : ",\"unattended\":true,\"wave\":");
    if (node->kind == OZNI_IR_PLATE && node->wave != 0) {
      ozni_buf_putu(b, node->wave);
    } else {
      ozni_buf_puts(b, "null");
    }
    ozni_buf_puts(b, "}");
  }
  for (uint32_t k = 0; k < p->nextras; k++) {
    const ozni_sched_extra *e = &p->extras[k];
    ozni_buf_puts(b, p->ntasks + k == 0 ? "{\"id\":" : ",{\"id\":");
    ozni_buf_putu(b, o->last_number + 1 + k);
    ozni_buf_puts(b, ",\"kind\":\"");
    ozni_buf_puts(b, extra_word(e->kind));
    ozni_buf_puts(b, "\",\"op\":\"");
    ozni_buf_puts(b, extra_word(e->kind));
    ozni_buf_puts(b, "\",\"deps\":[],\"start\":");
    ozni_sema_put_json_rat(b, e->start);
    ozni_buf_puts(b, ",\"endHi\":");
    ozni_sema_put_json_rat(b, e->end_hi);
    ozni_buf_puts(b, ",\"endLo\":");
    ozni_sema_put_json_rat(b, e->end_lo);
    ozni_buf_puts(b, ",\"cook\":");
    if (e->cook != 0) {
      ozni_buf_putu(b, e->cook);
    } else {
      ozni_buf_puts(b, "null");
    }
    ozni_buf_puts(b, ",\"uses\":[");
    if (e->sink != UINT32_MAX) {
      put_json_str(b, S(s, unit_at(o, e->sink)->label));
      ozni_buf_puts(b, ",");
    }
    put_json_str(b, S(s, unit_at(o, e->unit)->label));
    if (e->kind == OZNI_EXTRA_PREHEAT && e->burner != UINT32_MAX) {
      ozni_buf_puts(b, ",");
      put_json_str(b, S(s, unit_at(o, e->burner)->label));
    }
    for (uint32_t q = 0; e->kind == OZNI_EXTRA_RUN && q < e->ntools; q++) {
      ozni_buf_puts(b, ",");
      put_json_str(b, S(s, unit_at(o, p->tools[e->first_tool + q])->label));
    }
    ozni_buf_puts(b, "],\"leaves\":[],\"food\":null,\"targets\":[]");
    if (e->kind == OZNI_EXTRA_RUN) {
      ozni_buf_puts(b, ",\"cleans\":[");
      for (uint32_t q = 0; q < e->ntools; q++) {
        ozni_buf_puts(b, q == 0 ? "{\"resource\":" : ",{\"resource\":");
        put_json_str(b, S(s, unit_at(o, p->tools[e->first_tool + q])->label));
        ozni_buf_puts(b, ",\"level\":\"");
        ozni_buf_puts(b, clean_word(OZNI_CLEAN_WASH));
        ozni_buf_puts(b, "\"}");
      }
      ozni_buf_puts(b, "]");
    } else if (e->kind == OZNI_EXTRA_PREHEAT) {
      ozni_buf_puts(b, ",\"heats\":{\"resource\":");
      put_json_str(b, S(s, unit_at(o, e->unit)->label));
      if (e->heat_level != 0) {
        ozni_buf_puts(b, ",\"level\":");
        put_json_str(b, S(s, e->heat_level));
      } else {
        ozni_buf_puts(b, ",\"temp\":");
        ozni_sema_put_json_rat(b, e->temp);
      }
      ozni_buf_puts(b, "}");
    } else if (e->kind != OZNI_EXTRA_SOAK) {
      ozni_buf_puts(b, ",\"cleans\":{\"resource\":");
      put_json_str(b, S(s, unit_at(o, e->unit)->label));
      ozni_buf_puts(b, ",\"level\":\"");
      ozni_buf_puts(b, e->kind == OZNI_EXTRA_WIPE ? LANG(wipe) : clean_word(e->level));
      ozni_buf_puts(b, "\"}");
    }
    ozni_buf_puts(b, e->cook != 0 ? ",\"unattended\":false,\"wave\":null}" : ",\"unattended\":true,\"wave\":null}");
  }
  ozni_buf_puts(b, "],\"holds\":[");
  for (uint32_t h = 0; h < o->nholds; h++) {
    const sched_hold *hd = &o->holds[h];
    ozni_buf_puts(b, h == 0 ? "{\"start\":" : ",{\"start\":");
    ozni_sema_put_json_rat(b, hd->start);
    ozni_buf_puts(b, ",\"end\":");
    ozni_sema_put_json_rat(b, hd->end);
    ozni_buf_puts(b, ",\"item\":");
    ozni_str item = src_text(s, hd->file, nd(s, hd->file, hd->item));
    ozni_buf_json(b, item.p, item.len);
    ozni_buf_puts(b, ",\"node\":");
    if (hd->irn != 0) {
      ozni_buf_putu(b, ((const ozni_ir_node *)ozni_table_get(s->ir.nodes, hd->irn - 1))->number);
    } else {
      ozni_buf_puts(b, "null");
    }
    ozni_buf_puts(b, ",\"resource\":");
    put_json_str(b, S(s, unit_at(o, hd->unit)->label));
    ozni_buf_puts(b, "}");
  }
  ozni_buf_puts(b, "]");
  bool any = false;
  for (ozni_index k = 0; k < ozni_table_count(s->use_limits); k++) {
    const use_limit *lim = ozni_table_get(s->use_limits, k);
    for (uint32_t i = 0; i < p->ntasks; i++) {
      uint32_t r;
      ozni_rat wait;
      if (!use_wait(s, o, lim, i, &r, &wait)) {
        continue;
      }
      ozni_buf_puts(b, any ? ",{\"producer\":" : ",\"limits\":[{\"producer\":");
      any = true;
      ozni_buf_putu(b, task_node(s, o, r)->number);
      ozni_buf_puts(b, ",\"consumer\":");
      ozni_buf_putu(b, task_node(s, o, i)->number);
      ozni_buf_puts(b, ",\"within\":");
      ozni_sema_put_json_rat(b, lim->limit);
      ozni_buf_puts(b, ozni_rat_cmp(wait, lim->limit) > 0 ? ",\"missed\":true}" : ",\"missed\":false}");
    }
  }
  ozni_buf_puts(b, any ? "]}\n" : "}\n");
}

static ozni_index calibration_for(sema *s, const ozni_ir_req *req) {
  const ozni_node *rn = nd(s, req->file, req->type);
  if (!str_is(S(s, rn->text), LANG(HeatSource))) {
    return 0;
  }
  ozni_index section = ozni_sema_child_section(s, s->kfile, s->knode, "calibration");
  for (ozni_index ta = rn->first; section != 0 && ta != 0; ta = nd(s, req->file, ta)->next) {
    ozni_index alt = nd(s, req->file, ta)->kind == OZNI_N_TypeArgs ? nd(s, req->file, ta)->first : 0;
    for (ozni_index a = alt != 0 ? nd(s, req->file, alt)->first : 0; a != 0; a = nd(s, req->file, a)->next) {
      for (ozni_index f = nd(s, s->kfile, section)->first; f != 0; f = nd(s, s->kfile, f)->next) {
        if (nd(s, s->kfile, f)->kind == OZNI_N_Field && nd(s, s->kfile, f)->text == nd(s, req->file, a)->text) {
          return nd(s, s->kfile, f)->first;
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
        ozni_str args[2] = {S(s, unit_at(o, e->unit)->label), dirt_text(s, o, e->dirt)};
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
        vindex != UINT32_MAX ? ozni_table_get(s->ir.variants, node->first_variant + vindex) : nullptr;
    if (var != nullptr && vindex != 0 && node->src != 0) {
      const ozni_ir_variant *first = ozni_table_get(s->ir.variants, node->first_variant);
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
        ozni_str args[2] = {S(s, unit_at(o, unit)->label), dirt_text(s, o, mk->dirt)};
        diag_node(s, OZNI_D_SCH_stainLeft, node->file, nd(s, node->file, node->src), args, 2);
      }
    }
    ozni_index what = node->kind == OZNI_IR_PLATE ? named(s, LANG(plate)) : node->label;
    if (s->entry_dish && (node->provisional || (var != nullptr && var->provisional))) {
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

void ozni_sema_schedule_text(sema *s, const sched_out *o, ozni_index name, ozni_buf *b) {
  const ozni_sched *p = &o->plan;
  ozni_str nm = S(s, name);
  ozni_buf_puts(b, "schedule ");
  ozni_buf_put(b, nm.p, nm.len);
  ozni_buf_puts(b, " level=");
  ozni_buf_putu(b, (uint64_t)s->level);
  if (s->level >= 1) {
    ozni_buf_puts(b, " cooks=");
    ozni_buf_putu(b, o->cooks);
  }
  ozni_buf_puts(b, "\n");
  if (o->order == nullptr) {
    return;
  }
  uint32_t nt = p->ntasks, nx = p->ntasks + p->nextras;
  for (uint32_t k = 0; k < o->norder; k++) {
    uint32_t i = o->order[k];
    if (i < nt && o->merged[i] != UINT32_MAX) {
      continue;
    }
    ozni_buf_puts(b, "  ");
    if (i >= nx) {
      const sched_hold *h = &o->holds[i - nx];
      ozni_sema_put_rat(b, h->start);
      ozni_buf_puts(b, "..");
      ozni_sema_put_rat(b, h->end);
      ozni_buf_puts(b, " hold ");
      ozni_str it = src_text(s, h->file, nd(s, h->file, h->item)), ul = S(s, unit_at(o, h->unit)->label);
      ozni_buf_put(b, it.p, it.len);
      ozni_buf_puts(b, " [");
      ozni_buf_put(b, ul.p, ul.len);
      ozni_buf_puts(b, "]\n");
      continue;
    }
    if (i >= p->ntasks) {
      const ozni_sched_extra *e = &p->extras[i - p->ntasks];
      ozni_sema_put_rat(b, e->start);
      ozni_buf_puts(b, "..");
      ozni_sema_put_rat(b, e->end_hi);
      ozni_buf_puts(b, " (");
      ozni_sema_put_rat(b, e->end_lo);
      ozni_buf_puts(b, ") ");
      ozni_buf_puts(b, extra_word(e->kind));
      ozni_buf_puts(b, " ");
      ozni_str ul = S(s, unit_at(o, e->unit)->label), dt = dirt_text(s, o, e->dirt);
      ozni_buf_put(b, ul.p, ul.len);
      if (e->kind == OZNI_EXTRA_PREHEAT && e->heat_level != 0) {
        ozni_str lv = S(s, e->heat_level);
        ozni_buf_puts(b, " to ");
        ozni_buf_put(b, lv.p, lv.len);
      } else if (e->kind == OZNI_EXTRA_PREHEAT) {
        ozni_buf_puts(b, " to ");
        put_temp(s, b, e->temp);
      } else {
        ozni_buf_puts(b, " after ");
        ozni_buf_put(b, dt.p, dt.len);
      }
      if (e->cook != 0) {
        ozni_buf_puts(b, " by cook");
        ozni_buf_putu(b, e->cook);
      } else {
        ozni_buf_puts(b, " unattended");
      }
      ozni_buf_puts(b, " [");
      if (e->sink != UINT32_MAX) {
        ozni_str sl = S(s, unit_at(o, e->sink)->label);
        ozni_buf_put(b, sl.p, sl.len);
        ozni_buf_puts(b, ", ");
      }
      ozni_buf_put(b, ul.p, ul.len);
      if (e->kind == OZNI_EXTRA_PREHEAT && e->burner != UINT32_MAX) {
        ozni_str bl = S(s, unit_at(o, e->burner)->label);
        ozni_buf_puts(b, ", ");
        ozni_buf_put(b, bl.p, bl.len);
      }
      for (uint32_t q = 0; e->kind == OZNI_EXTRA_RUN && q < e->ntools; q++) {
        ozni_str tl = S(s, unit_at(o, p->tools[e->first_tool + q])->label);
        ozni_buf_puts(b, ", ");
        ozni_buf_put(b, tl.p, tl.len);
      }
      ozni_buf_puts(b, "]\n");
      continue;
    }
    const ozni_sched_task *t = &p->tasks[i];
    const ozni_ir_node *node = task_node(s, o, i);
    ozni_str label = S(s, node->label);
    ozni_sema_put_rat(b, t->start);
    ozni_buf_puts(b, "..");
    ozni_sema_put_rat(b, t->end_hi);
    ozni_buf_puts(b, " (");
    ozni_sema_put_rat(b, t->end_lo);
    ozni_buf_puts(b, ") %");
    ozni_buf_putu(b, node->number);
    for (uint32_t m = 0; m < nt; m++) {
      if (o->merged[m] == i) {
        ozni_buf_puts(b, "+%");
        ozni_buf_putu(b, task_node(s, o, m)->number);
      }
    }
    ozni_buf_puts(b, node->kind == OZNI_IR_PLATE ? " plate " : " ");
    ozni_buf_put(b, label.p, label.len);
    const ozni_sched_alt *alt = &p->alts[t->first_alt + t->chosen];
    uint32_t vindex = *(const uint32_t *)ozni_table_get(o->alt_variant, t->first_alt + t->chosen);
    const ozni_ir_variant *var =
        vindex != UINT32_MAX ? ozni_table_get(s->ir.variants, node->first_variant + vindex) : nullptr;
    if (var != nullptr) {
      ozni_str vn = S(s, var->name);
      ozni_buf_puts(b, "/");
      ozni_buf_put(b, vn.p, vn.len);
    }
    if (s->level >= 1) {
      if (t->cook != 0) {
        ozni_buf_puts(b, " by cook");
        ozni_buf_putu(b, t->cook);
      } else {
        ozni_buf_puts(b, " unattended");
      }
    }
    for (uint32_t g = 0; g < alt->ngroups; g++) {
      ozni_str ul = S(s, unit_at(o, p->groups[alt->first_group + g].pick)->label);
      ozni_buf_puts(b, g == 0 ? " [" : ", ");
      ozni_buf_put(b, ul.p, ul.len);
    }
    ozni_buf_puts(b, alt->ngroups > 0 ? "]\n" : "\n");
  }
  for (uint32_t w = 0; w < o->nwaves; w++) {
    ozni_str wn = S(s, o->wave_names[w]);
    ozni_buf_puts(b, "  serve ");
    ozni_buf_put(b, wn.p, wn.len);
    ozni_buf_puts(b, " at ");
    ozni_sema_put_rat(b, o->serves[w]);
    ozni_buf_puts(b, "\n");
  }
  ozni_buf_puts(b, "  total ");
  ozni_sema_put_rat(b, o->end);
  ozni_buf_puts(b, "\n");
}

enum { PREFER_FEWER_WASHES, PREFER_LESS_WAITING, PREFER_FEWER_TOOLS, PREFER_STEADY_PACE, PREFER_COUNT };

static_assert((int)OZNI_LANG_N_Preference == PREFER_COUNT && PREFER_FEWER_WASHES == 0 &&
              LANG_INDEX(Preference, fewerWashes, lessWaiting) == PREFER_LESS_WAITING &&
              LANG_INDEX(Preference, fewerWashes, fewerTools) == PREFER_FEWER_TOOLS &&
              LANG_INDEX(Preference, fewerWashes, steadyPace) == PREFER_STEADY_PACE);

typedef struct sched_score {
  bool feasible;
  ozni_rat total;
  ozni_rat metric[PREFER_COUNT];
  uint8_t order[PREFER_COUNT];
  uint32_t norder;
} sched_score;

static ozni_rat sched_total(const ozni_sched *p) {
  ozni_rat end = ozni_rat_int(0);
  for (uint32_t i = 0; i < p->ntasks; i++) {
    end = later_rat(end, p->tasks[i].end_hi);
  }
  for (uint32_t k = 0; k < p->nextras; k++) {
    end = later_rat(end, p->extras[k].end_hi);
  }
  return end;
}

static ozni_rat sched_start(const ozni_sched *p) {
  ozni_rat start = p->ntasks > 0 ? p->tasks[0].start : ozni_rat_int(0);
  for (uint32_t i = 0; i < p->ntasks; i++) {
    start = ozni_rat_cmp(p->tasks[i].start, start) < 0 ? p->tasks[i].start : start;
  }
  for (uint32_t k = 0; k < p->nextras; k++) {
    start = ozni_rat_cmp(p->extras[k].start, start) < 0 ? p->extras[k].start : start;
  }
  return start;
}

static ozni_rat busy_overlap(sema *s, const ozni_sched *p, uint32_t cook, bool waiting) {
  uint32_t n = p->ntasks + p->nextras;
  ozni_rat *pts = ozni_arena_alloc(s->c->arena, (2 * n + 1) * sizeof *pts);
  ozni_rat sum = ozni_rat_int(0);
  if (pts == nullptr) {
    s->c->oom = true;
    return sum;
  }
  uint32_t np = 0;
  for (uint32_t i = 0; i < n; i++) {
    bool task = i < p->ntasks;
    uint32_t c = task ? p->tasks[i].cook : p->extras[i - p->ntasks].cook;
    if (waiting && c != cook) {
      continue;
    }
    pts[np++] = task ? p->tasks[i].start : p->extras[i - p->ntasks].start;
    pts[np++] = task ? p->tasks[i].end_hi : p->extras[i - p->ntasks].end_hi;
  }
  for (uint32_t i = 1; i < np; i++) {
    for (uint32_t j = i; j > 0 && ozni_rat_cmp(pts[j - 1], pts[j]) > 0; j--) {
      ozni_rat x = pts[j - 1];
      pts[j - 1] = pts[j];
      pts[j] = x;
    }
  }
  for (uint32_t k = 0; k + 1 < np; k++) {
    ozni_rat mid, len;
    if (ozni_rat_add(pts[k], pts[k + 1], &mid) != OZNI_OK || ozni_rat_cmp(pts[k], pts[k + 1]) == 0) {
      continue;
    }
    uint32_t active = 0;
    for (uint32_t i = 0; i < n; i++) {
      bool task = i < p->ntasks;
      uint32_t c = task ? p->tasks[i].cook : p->extras[i - p->ntasks].cook;
      ozni_rat a = task ? p->tasks[i].start : p->extras[i - p->ntasks].start;
      ozni_rat b = task ? p->tasks[i].end_hi : p->extras[i - p->ntasks].end_hi;
      ozni_rat a2, b2;
      if ((waiting && c != cook) || ozni_rat_add(a, a, &a2) != OZNI_OK || ozni_rat_add(b, b, &b2) != OZNI_OK) {
        continue;
      }
      active += ozni_rat_cmp(a2, mid) < 0 && ozni_rat_cmp(mid, b2) < 0 ? 1 : 0;
    }
    if ((waiting ? active == 0 : active >= 2) && ozni_rat_sub(pts[k + 1], pts[k], &len) == OZNI_OK &&
        ozni_rat_add(sum, len, &len) == OZNI_OK) {
      sum = len;
    }
  }
  return sum;
}

static sched_score score_schedule(sema *s, const sched_out *o, const ozni_table *units, const ozni_rat *serves,
                                  uint32_t nwaves, bool enforce) {
  const ozni_sched *p = &o->plan;
  sched_score sc = {.feasible = true, .total = sched_total(p)};
  if (p->backward) {
    ozni_rat start = sched_start(p);
    if (ozni_rat_sub(ozni_rat_int(0), start, &sc.total) != OZNI_OK) {
      sc.total = ozni_rat_int(0);
    }
  }
  for (uint32_t i = 0; i < p->ntasks; i++) {
    const ozni_ir_node *node = task_node(s, o, i);
    const plate_info *pi = node->kind == OZNI_IR_PLATE ? plate_info_for(s, s->ir_base + o->node_of[i] + 1) : nullptr;
    bool limited = pi != nullptr && (pi->timing == TIMING_WITHIN ||
                                     (pi->timing == TIMING_WARM && ozni_rat_cmp(pi->limit, ozni_rat_int(0)) > 0));
    for (uint32_t j = 0; limited && node->wave >= 1 && node->wave <= nwaves && j < node->ninputs; j++) {
      ozni_index src = ((const ozni_ir_input *)ozni_table_get(s->ir.inputs, node->first_input + j))->node;
      uint32_t r = src > s->ir_base ? o->task_of[src - 1 - s->ir_base] : UINT32_MAX;
      ozni_rat wait;
      if (r != UINT32_MAX && ozni_rat_sub(serves[node->wave - 1], p->tasks[r].end_hi, &wait) == OZNI_OK &&
          ozni_rat_cmp(wait, pi->limit) > 0) {
        sc.feasible = false;
      }
    }
  }
  for (ozni_index k = 0; k < ozni_table_count(s->use_limits); k++) {
    const use_limit *lim = ozni_table_get(s->use_limits, k);
    for (uint32_t i = 0; i < p->ntasks; i++) {
      uint32_t r;
      ozni_rat wait;
      if (use_wait(s, o, lim, i, &r, &wait) && ozni_rat_cmp(wait, lim->limit) > 0) {
        sc.feasible = false;
      }
    }
  }
  (void)enforce;
  ozni_index pf = s->ofile;
  ozni_index prefer = s->onode != 0 ? options_value(s, ozni_sema_intern(s, "prefer", 6), &pf) : 0;
  for (ozni_index v = prefer != 0 && nd(s, pf, prefer)->kind == OZNI_N_List ? nd(s, pf, prefer)->first : 0;
       v != 0 && sc.norder < PREFER_COUNT; v = nd(s, pf, v)->next) {
    for (uint8_t k = 0; k < PREFER_COUNT; k++) {
      if (str_is(S(s, nd(s, pf, v)->text), LANG_NTH(Preference, fewerWashes, k))) {
        sc.order[sc.norder++] = k;
      }
    }
  }
  uint32_t washes = 0, tools = 0;
  for (uint32_t k = 0; k < p->nextras; k++) {
    washes += p->extras[k].task != UINT32_MAX && p->extras[k].kind != OZNI_EXTRA_WIPE &&
                      p->extras[k].kind != OZNI_EXTRA_PREHEAT
                  ? 1
                  : 0;
  }
  sc.metric[PREFER_FEWER_WASHES] = ozni_rat_int(washes);
  ozni_rat idle = ozni_rat_int(0);
  for (uint32_t c = 1; c <= p->cooks; c++) {
    bool any = false;
    ozni_rat first = ozni_rat_int(0), last = ozni_rat_int(0);
    for (uint32_t i = 0; i < p->ntasks + p->nextras; i++) {
      bool task = i < p->ntasks;
      if ((task ? p->tasks[i].cook : p->extras[i - p->ntasks].cook) != c) {
        continue;
      }
      ozni_rat a = task ? p->tasks[i].start : p->extras[i - p->ntasks].start;
      ozni_rat b = task ? p->tasks[i].end_hi : p->extras[i - p->ntasks].end_hi;
      first = !any || ozni_rat_cmp(a, first) < 0 ? a : first;
      last = !any || ozni_rat_cmp(b, last) > 0 ? b : last;
      any = true;
    }
    ozni_rat gap = busy_overlap(s, p, c, true), sum;
    if (any && ozni_rat_cmp(first, last) < 0 && ozni_rat_add(idle, gap, &sum) == OZNI_OK) {
      idle = sum;
    }
  }
  sc.metric[PREFER_LESS_WAITING] = idle;
  for (ozni_index u = 0; u < ozni_table_count(units); u++) {
    bool used = false;
    for (uint32_t i = 0; i < p->ntasks && !used && p->unit_info != nullptr; i++) {
      const ozni_sched_alt *alt = &p->alts[p->tasks[i].first_alt + p->tasks[i].chosen];
      for (uint32_t g = 0; g < alt->ngroups; g++) {
        used = used || p->groups[alt->first_group + g].pick == u;
      }
    }
    tools += used && p->unit_info[u].category == OZNI_UNIT_TOOL ? 1 : 0;
  }
  sc.metric[PREFER_FEWER_TOOLS] = ozni_rat_int(tools);
  sc.metric[PREFER_STEADY_PACE] = busy_overlap(s, p, 0, false);
  return sc;
}

static bool better_score(const sched_score *a, const sched_score *b) {
  if (a->feasible != b->feasible) {
    return a->feasible;
  }
  int r = ozni_rat_cmp(a->total, b->total);
  if (r != 0) {
    return r < 0;
  }
  for (uint32_t k = 0; k < a->norder; k++) {
    int m = ozni_rat_cmp(a->metric[a->order[k]], b->metric[a->order[k]]);
    if (m != 0) {
      return m < 0;
    }
  }
  return false;
}

static ozni_index root_label(const sema *s, ozni_index irn) {
  for (uint32_t guard = 0; irn != 0 && guard < 1000; guard++) {
    const ozni_ir_node *node = ozni_table_get(s->ir.nodes, irn - 1);
    if ((node->kind != OZNI_IR_OP && node->kind != OZNI_IR_CHOOSE) || node->ninputs == 0) {
      return node->label;
    }
    irn = ((const ozni_ir_input *)ozni_table_get(s->ir.inputs, node->first_input))->node;
  }
  return 0;
}

void ozni_sema_steps_json(sema *s, const sched_out *o, ozni_index name) {
  const ozni_sched *p = &o->plan;
  ozni_buf *b = s->c->steps_json;
  uint32_t nt = p->ntasks, nx = nt + p->nextras, total = nx + o->nholds;
  uint32_t *order = ozni_arena_alloc(s->c->arena, (total + 1) * sizeof *order);
  if (order == nullptr) {
    s->c->oom = true;
    return;
  }
  for (uint32_t i = 0; i < total; i++) {
    ozni_rat si = i < nt ? p->tasks[i].start : i < nx ? p->extras[i - nt].start : o->holds[i - nx].start;
    uint32_t ci = i < nt ? 0 : i < nx ? 1 : 2, j = i;
    while (j > 0) {
      uint32_t a = order[j - 1];
      ozni_rat sa = a < nt ? p->tasks[a].start : a < nx ? p->extras[a - nt].start : o->holds[a - nx].start;
      uint32_t ca = a < nt ? 0 : a < nx ? 1 : 2;
      int r = ozni_rat_cmp(sa, si);
      if (r < 0 || (r == 0 && ca < ci) || (r == 0 && ca == 0 && ci == 0 && p->tasks[a].order < p->tasks[i].order) ||
          (r == 0 && ca == ci && ca != 0 && a < i)) {
        break;
      }
      order[j] = a;
      j--;
    }
    order[j] = i;
  }
  ozni_str nm = S(s, name);
  ozni_buf_puts(b, b->len > 0 ? ",{\"name\":" : "{\"name\":");
  ozni_buf_json(b, nm.p, nm.len);
  ozni_buf_puts(b, ",\"steps\":[");
  bool first = true;
  for (uint32_t k = 0; k < total; k++) {
    uint32_t i = order[k];
    if (i < nt && o->merged[i] != UINT32_MAX) {
      continue;
    }
    ozni_buf_puts(b, first ? "{\"start\":" : ",{\"start\":");
    first = false;
    if (i < nt) {
      const ozni_sched_task *t = &p->tasks[i];
      const ozni_ir_node *node = task_node(s, o, i);
      const ozni_sched_alt *alt = &p->alts[t->first_alt + t->chosen];
      ozni_sema_put_json_rat(b, t->start);
      ozni_buf_puts(b, ",\"end\":");
      ozni_sema_put_json_rat(b, t->end_hi);
      ozni_buf_puts(b, node->kind == OZNI_IR_PLATE ? ",\"kind\":\"plate\",\"action\":" : ",\"kind\":\"op\",\"action\":");
      ozni_str label = S(s, node->kind == OZNI_IR_PLATE ? named(s, LANG(plate)) : node->label);
      ozni_buf_json(b, label.p, label.len);
      const ir_meta *meta = nullptr;
      for (ozni_index m = 0; s->ir_meta != nullptr && m < ozni_table_count(s->ir_meta); m++) {
        const ir_meta *mm = ozni_table_get(s->ir_meta, m);
        meta = mm->irn == s->ir_base + o->node_of[i] + 1 ? mm : meta;
      }
      ozni_buf_puts(b, ",\"args\":[");
      for (uint32_t a = 0; meta != nullptr && a < meta->nargs; a++) {
        const ir_arg *arg = ozni_table_get(s->ir_args, meta->first_arg + a);
        ozni_str an = S(s, arg->name), av = S(s, arg->value);
        ozni_buf_puts(b, a == 0 ? "{\"name\":" : ",{\"name\":");
        ozni_buf_json(b, an.p, an.len);
        ozni_buf_puts(b, ",\"value\":");
        ozni_buf_json(b, av.p, av.len);
        ozni_buf_puts(b, "}");
      }
      ozni_buf_puts(b, "],\"foods\":[");
      for (uint32_t f = 0; f < node->ninputs; f++) {
        const ozni_ir_input *in = ozni_table_get(s->ir.inputs, node->first_input + f);
        ozni_str fl = S(s, root_label(s, in->node));
        ozni_buf_puts(b, f == 0 ? "" : ",");
        ozni_buf_json(b, fl.p, fl.len);
      }
      ozni_buf_puts(b, "],\"resources\":[");
      for (uint32_t g = 0; g < alt->ngroups; g++) {
        ozni_str ul = S(s, unit_at(o, p->groups[alt->first_group + g].pick)->label);
        ozni_buf_puts(b, g == 0 ? "" : ",");
        ozni_buf_json(b, ul.p, ul.len);
      }
      ozni_buf_puts(b, "],\"reason\":null,\"cook\":");
      if (t->cook != 0) {
        ozni_buf_putu(b, t->cook);
      } else {
        ozni_buf_puts(b, "null");
      }
    } else if (i < nx) {
      const ozni_sched_extra *e = &p->extras[i - nt];
      ozni_sema_put_json_rat(b, e->start);
      ozni_buf_puts(b, ",\"end\":");
      ozni_sema_put_json_rat(b, e->end_hi);
      ozni_buf_puts(b, ",\"kind\":\"");
      ozni_buf_puts(b, extra_word(e->kind));
      ozni_buf_puts(b, "\",\"action\":\"");
      ozni_buf_puts(b, extra_word(e->kind));
      if (e->kind == OZNI_EXTRA_PREHEAT) {
        ozni_buf tb = {.a = s->c->allocator};
        put_temp(s, &tb, e->temp);
        ozni_buf_puts(b, "\",\"args\":[{\"name\":\"temp\",\"value\":");
        ozni_buf_json(b, tb.p != nullptr ? tb.p : "", tb.len);
        ozni_buf_puts(b, "}],\"foods\":[],\"resources\":[");
        s->c->oom = s->c->oom || tb.failed;
        ozni_buf_discard(&tb);
      } else {
        ozni_buf_puts(b, "\",\"args\":[],\"foods\":[],\"resources\":[");
      }
      if (e->sink != UINT32_MAX) {
        ozni_str sl = S(s, unit_at(o, e->sink)->label);
        ozni_buf_json(b, sl.p, sl.len);
        ozni_buf_puts(b, ",");
      }
      ozni_str ul = S(s, unit_at(o, e->unit)->label);
      ozni_buf_json(b, ul.p, ul.len);
      for (uint32_t q = 0; e->kind == OZNI_EXTRA_RUN && q < e->ntools; q++) {
        ozni_str tl = S(s, unit_at(o, p->tools[e->first_tool + q])->label);
        ozni_buf_puts(b, ",");
        ozni_buf_json(b, tl.p, tl.len);
      }
      ozni_buf_puts(b, "],\"reason\":");
      ozni_str why = dirt_text(s, o, e->dirt);
      if (e->kind == OZNI_EXTRA_PREHEAT) {
        ozni_buf_puts(b, "null");
      } else {
        ozni_buf_json(b, why.p, why.len);
      }
      ozni_buf_puts(b, ",\"cook\":");
      if (e->cook != 0) {
        ozni_buf_putu(b, e->cook);
      } else {
        ozni_buf_puts(b, "null");
      }
    } else {
      const sched_hold *h = &o->holds[i - nx];
      ozni_sema_put_json_rat(b, h->start);
      ozni_buf_puts(b, ",\"end\":");
      ozni_sema_put_json_rat(b, h->end);
      ozni_buf_puts(b, ",\"kind\":\"hold\",\"action\":\"hold\",\"args\":[],\"foods\":[");
      ozni_str it = src_text(s, h->file, nd(s, h->file, h->item));
      ozni_buf_json(b, it.p, it.len);
      ozni_buf_puts(b, "],\"resources\":[");
      ozni_str ul = S(s, unit_at(o, h->unit)->label);
      ozni_buf_json(b, ul.p, ul.len);
      ozni_buf_puts(b, "],\"reason\":null,\"cook\":null");
    }
    ozni_buf_puts(b, "}");
  }
  ozni_buf_puts(b, "]}");
}

static bool hot_enough(sema *s, const sched_unit *su, const ozni_ir_req *req) {
  for (ozni_index k = 0; req->heated && req->level == 0 && k < ozni_table_count(s->kentries); k++) {
    const kentry *e = ozni_table_get(s->kentries, k);
    ozni_qty max;
    if (e->name == su->entry && ozni_sema_entry_field(s, e, "maxTemp", &max) && ozni_rat_cmp(max.v.hi, req->temp) < 0) {
      return false;
    }
  }
  return true;
}

static void sched_fuel_diag(sema *s) {
  if (s->c->limit_hit || s->c->steps_used <= s->c->lim.steps || s->dish_node == 0) {
    return;
  }
  const ozni_node *dish = nd(s, s->dish_file, s->dish_node);
  uint32_t start, end;
  name_span(dish, S(s, dish->text), &start, &end);
  ozni_sema_limit_diag_at(s, OZNI_D_MAC_fuelExhausted, s->dish_file, start, end, s->c->lim.steps);
}

static bool schedule_steps(sema *s, sched_out *out) {
  uint32_t total = ozni_table_count(s->ir.nodes) - s->ir_base;
  for (uint32_t k = 0; k < total; k++) {
    if (((const ozni_ir_node *)ozni_table_get(s->ir.nodes, s->ir_base + k))->time_unknown) {
      return false;
    }
  }
  ozni_sched_task *tasks = ozni_arena_alloc(s->c->arena, (total + 1) * sizeof *tasks);
  uint32_t *task_of = ozni_arena_alloc(s->c->arena, (total + 1) * sizeof *task_of);
  uint32_t *node_of = ozni_arena_alloc(s->c->arena, (total + 1) * sizeof *node_of);
  ozni_table *deps = ozni_table_new(s->c->arena, sizeof(uint32_t));
  ozni_table *groups = ozni_table_new(s->c->arena, sizeof(ozni_sched_group));
  ozni_table *lists = ozni_table_new(s->c->arena, sizeof(uint32_t));
  ozni_table *units = ozni_table_new(s->c->arena, sizeof(sched_unit));
  ozni_table *alts = ozni_table_new(s->c->arena, sizeof(ozni_sched_alt));
  ozni_table *alt_variant = ozni_table_new(s->c->arena, sizeof(uint32_t));
  ozni_table *marks = ozni_table_new(s->c->arena, sizeof(ozni_sched_mark));
  ozni_table *dirts = ozni_table_new(s->c->arena, sizeof(sched_dirt));
  ozni_table *cases = ozni_table_new(s->c->arena, sizeof(ozni_sched_case));
  ozni_table *targets = ozni_table_new(s->c->arena, sizeof(ozni_index));
  ozni_index *cut_keys = ozni_arena_alloc(s->c->arena, (total + 1) * sizeof *cut_keys);
  uint32_t *merged = ozni_arena_alloc(s->c->arena, (total + 1) * sizeof *merged);
  if (cut_keys == nullptr || merged == nullptr) {
    s->c->oom = true;
    return false;
  }
  if (tasks == nullptr || task_of == nullptr || node_of == nullptr || deps == nullptr || groups == nullptr ||
      lists == nullptr || units == nullptr || alts == nullptr || alt_variant == nullptr || marks == nullptr ||
      dirts == nullptr || cases == nullptr || targets == nullptr) {
    s->c->oom = true;
    return false;
  }
  for (ozni_index k = 0; s->level == 2 && k < ozni_table_count(s->kentries); k++) {
    const kentry *e = ozni_table_get(s->kentries, k);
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
  uint32_t cooks = 0;
  ozni_qty q;
  if (s->level >= 1) {
    ozni_index cf = s->ofile;
    ozni_index cv = s->onode != 0 ? options_value(s, ozni_sema_intern(s, "cooks", 5), &cf) : 0;
    cooks =
        cv != 0 && ozni_sema_value_qty(s, cf, cv, &q) && q.v.lo.den == 1 && q.v.lo.num > 0 ? (uint32_t)q.v.lo.num : 1;
  }
  uint32_t diners;
  ozni_index people = ozni_sema_diners_list(s, &diners), cf = s->ofile;
  ozni_index cleanup = s->onode != 0 ? options_value(s, ozni_sema_intern(s, "cleanup", 7), &cf) : 0;
  uint8_t cleanup_kind = OZNI_CLEANUP_NONE;
  for (uint8_t k = 0; cleanup != 0 && k < OZNI_LANG_N_Cleanup; k++) {
    cleanup_kind = str_is(S(s, nd(s, cf, cleanup)->text), LANG_NTH(Cleanup, none, k)) ? k : cleanup_kind;
  }
  uint32_t ntasks = 0, last_number = 0;
  for (uint32_t k = 0; k < total; k++) {
    const ozni_ir_node *node = ozni_table_get(s->ir.nodes, s->ir_base + k);
    task_of[k] = UINT32_MAX;
    last_number = node->number > last_number ? node->number : last_number;
    if (node->kind != OZNI_IR_OP && node->kind != OZNI_IR_CHOOSE && node->kind != OZNI_IR_PLATE) {
      continue;
    }
    const wnode *wn = wnode_for(s, s->ir_base + k + 1);
    ozni_sched_task *t = &tasks[ntasks];
    *t = (ozni_sched_task){.first_dep = ozni_table_count(deps),
                           .first_alt = ozni_table_count(alts),
                           .order = node->number,
                           .food = wn != nullptr ? wn->food : 0,
                           .cleanup = node->kind == OZNI_IR_OP && str_is(S(s, node->label), LANG(store))};
    uint32_t nvar = node->kind == OZNI_IR_CHOOSE ? node->nvariants : 1;
    bool any_usable = false;
    for (uint32_t pass = 0; pass < 2 && !any_usable; pass++) {
      for (uint32_t v = 0; v < nvar; v++) {
        const ozni_ir_variant *var = node->kind == OZNI_IR_CHOOSE
                                         ? ozni_table_get(s->ir.variants, node->first_variant + v)
                                         : nullptr;
        uint32_t first_req = var != nullptr ? var->first_req : node->first_req;
        uint32_t nreqs = var != nullptr ? var->nreqs : node->nreqs;
        bool usable = true;
        for (uint32_t r = 0; pass == 0 && var != nullptr && s->knode != 0 && r < nreqs && usable; r++) {
          const ozni_ir_req *req = ozni_table_get(s->ir.reqs, first_req + r);
          usable =
              str_is(S(s, req->text), LANG(hands)) || ozni_sema_req_met(s, req->file, req->type, nullptr, nullptr, 0);
        }
        if (!usable) {
          continue;
        }
        any_usable = true;
        ozni_sched_alt alt = {.lo = var != nullptr ? var->time_lo : node->time_lo,
                              .hi = var != nullptr ? var->time_hi : node->time_hi,
                              .first_group = ozni_table_count(groups)};
        bool unattended = var != nullptr ? var->unattended : node->unattended;
        alt.hands = !unattended && until_marked(s, s->ir_base + k + 1);
        for (uint32_t r = 0; r < nreqs; r++) {
          const ozni_ir_req *req = ozni_table_get(s->ir.reqs, first_req + r);
          ozni_str text = S(s, req->text);
          if (str_is(text, LANG(hands))) {
            alt.hands = !unattended;
            continue;
          }
          ozni_index cal = s->knode != 0 ? calibration_for(s, req) : 0;
          ozni_qty factor;
          ozni_ival scaled;
          if (cal != 0 && ozni_sema_value_qty(s, s->kfile, cal, &factor) &&
              ozni_sema_ival_mul((ozni_ival){alt.lo, alt.hi}, factor.v, &scaled)) {
            alt.lo = scaled.lo;
            alt.hi = scaled.hi;
          }
          if (s->level < 2) {
            continue;
          }
          uint32_t same = 0;
          for (uint32_t r2 = 0; r2 < r; r2++) {
            same += ((const ozni_ir_req *)ozni_table_get(s->ir.reqs, first_req + r2))->text == req->text ? 1 : 0;
          }
          if (node->kind == OZNI_IR_PLATE && str_is(text, LANG(Vessel))) {
            const plate_info *pi = plate_info_for(s, s->ir_base + k + 1);
            for (uint32_t a = 0; pi != nullptr && a < pi->nunits; a++) {
              const plate_unit *pu = ozni_table_get(s->plate_units, pi->first_unit + a);
              for (ozni_index u = 0; u < ozni_table_count(units); u++) {
                const sched_unit *su = ozni_table_get(units, u);
                ozni_sched_group one = {.first_unit = ozni_table_count(lists), .nunits = 1};
                if (su->entry == pu->entry && su->number == pu->number &&
                    (!ozni_table_push(lists, &u, nullptr) || !ozni_table_push(groups, &one, nullptr))) {
                  s->c->oom = true;
                }
                alt.ngroups += su->entry == pu->entry && su->number == pu->number ? 1 : 0;
              }
            }
            continue;
          }
          ozni_sched_group g = {.first_unit = ozni_table_count(lists)};
          g.heated = req->heated;
          g.temp = req->temp;
          g.level = req->level;
          ozni_str rt = S(s, req->text);
          g.on_burner = req->heated && !str_starts(rt, LANG(HeatSource));
          ozni_str mode = ozni_sema_after_head(rt, LANG(HeatSource), '<');
          g.burner = mode.len >= 9 && memcmp(mode.p, "stovetop>", 9) == 0;
          g.kind = nd(s, req->file, req->type)->text;
          ozni_index washer = named(s, LANG(Dishwasher));
          for (ozni_index u = 0; u < ozni_table_count(units); u++) {
            const sched_unit *su = ozni_table_get(units, u);
            bool runs_only = req->text != washer && ozni_sema_kind_is(s, su->kfile, su->knode, washer, 0);
            if (!runs_only && ozni_sema_kind_has(s, su->kfile, su->knode, req->file, nd(s, req->file, req->type), 0) &&
                hot_enough(s, su, req)) {
              if (!ozni_table_push(lists, &u, nullptr)) {
                s->c->oom = true;
              }
              g.nunits++;
            }
          }
          if (g.nunits > 0 && same >= g.nunits) {
            if (same == g.nunits && node->src != 0) {
              uint32_t needed = same + 1;
              for (uint32_t r2 = r + 1; r2 < nreqs; r2++) {
                needed += ((const ozni_ir_req *)ozni_table_get(s->ir.reqs, first_req + r2))->text == req->text;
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
          if (g.nunits > 0 && !ozni_table_push(groups, &g, nullptr)) {
            s->c->oom = true;
          }
          alt.ngroups += g.nunits > 0 ? 1 : 0;
        }
        alt.first_mark = ozni_table_count(marks);
        for (ozni_index mi = 0; s->wmarks != nullptr && mi < ozni_table_count(s->wmarks); mi++) {
          const wmark *wm = ozni_table_get(s->wmarks, mi);
          if (wm->irn != s->ir_base + k + 1 || (wm->variant != UINT32_MAX && (var == nullptr || wm->variant != v))) {
            continue;
          }
          for (uint32_t gi = 0; gi < alt.ngroups; gi++) {
            const ozni_sched_group *grp = ozni_table_get(groups, alt.first_group + gi);
            const sched_unit *su = ozni_table_get(units, *(const uint32_t *)ozni_table_get(lists, grp->first_unit));
            if (ozni_sema_kind_has(s, su->kfile, su->knode, wm->cfile, nd(s, wm->cfile, wm->cnode), 0)) {
              ozni_sched_mark mk = {dirt_id(s, dirts, wm), gi, wm->food};
              if (!ozni_table_push(marks, &mk, nullptr)) {
                s->c->oom = true;
              }
              alt.nmarks++;
              break;
            }
          }
        }
        uint32_t vindex = var != nullptr ? v : UINT32_MAX;
        if (!ozni_table_push(alts, &alt, nullptr) || !ozni_table_push(alt_variant, &vindex, nullptr)) {
          s->c->oom = true;
        }
        t->nalts++;
      }
    }
    for (uint32_t i = 0; i < node->ninputs; i++) {
      ozni_index src = ((const ozni_ir_input *)ozni_table_get(s->ir.inputs, node->first_input + i))->node;
      if (src > s->ir_base && task_of[src - 1 - s->ir_base] != UINT32_MAX) {
        uint32_t d = task_of[src - 1 - s->ir_base];
        if (!ozni_table_push(deps, &d, nullptr)) {
          s->c->oom = true;
        }
        t->ndeps++;
      }
    }
    ozni_index key = t->ndeps == 0 ? cut_key(s, node) : 0;
    merged[ntasks] = UINT32_MAX;
    for (uint32_t i = 0; key != 0 && i < ntasks; i++) {
      if (cut_keys[i] != key || merged[i] != UINT32_MAX) {
        continue;
      }
      ozni_sched_alt *only = ozni_table_at(alts, t->first_alt);
      *only = (ozni_sched_alt){.lo = ozni_rat_int(0), .hi = ozni_rat_int(0), .first_group = ozni_table_count(groups),
                               .first_mark = ozni_table_count(marks)};
      t->nalts = 1;
      if (!ozni_table_push(deps, &i, nullptr)) {
        s->c->oom = true;
      }
      t->ndeps = 1;
      merged[ntasks] = i;
      key = 0;
      break;
    }
    cut_keys[ntasks] = key;
    task_of[k] = ntasks;
    node_of[ntasks++] = k;
  }
  if (s->c->oom) {
    return false;
  }
  for (uint32_t i = 0; i < ntasks; i++) {
    const cont_mark *cm = ozni_sema_cont_of(s, s->ir_base + node_of[i] + 1);
    uint32_t kp = cm != nullptr && cm->prev > s->ir_base ? cm->prev - s->ir_base - 1 : UINT32_MAX;
    uint32_t tp = kp < total ? task_of[kp] : UINT32_MAX;
    if (tp == UINT32_MAX || tp == i || tasks[i].nalts != 1 || tasks[tp].nalts != 1) {
      continue;
    }
    const ozni_sched_alt *ai = ozni_table_get(alts, tasks[i].first_alt);
    const ozni_sched_alt *ap = ozni_table_get(alts, tasks[tp].first_alt);
    for (uint32_t g = 0; g < ai->ngroups; g++) {
      ozni_sched_group *gi = ozni_table_at(groups, ai->first_group + g);
      for (uint32_t h = 0; gi->kind == cm->kind && h < ap->ngroups; h++) {
        ozni_sched_group *gp = ozni_table_at(groups, ap->first_group + h);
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
  uint32_t ndirt = ozni_table_count(dirts);
  ozni_sched_dirt *dirt_array = ozni_arena_alloc(s->c->arena, (ndirt + 1) * sizeof *dirt_array);
  if (dirt_array == nullptr) {
    s->c->oom = true;
    return false;
  }
  for (uint32_t d = 0; d < ndirt; d++) {
    dirt_cases(s, ozni_table_get(dirts, d), cases, targets, &dirt_array[d]);
  }
  for (uint32_t i = 0; i < ntasks; i++) {
    tasks[i].targets =
        task_targets(s, targets, s->ir_base + node_of[i], wnode_for(s, s->ir_base + node_of[i] + 1), people);
  }
  uint32_t ndep = ozni_table_count(deps), ngroup = ozni_table_count(groups), nlist = ozni_table_count(lists);
  uint32_t nalt = ozni_table_count(alts), nmark = ozni_table_count(marks), ncase = ozni_table_count(cases);
  uint32_t nunit = ozni_table_count(units);
  uint32_t *dep_array = ozni_arena_alloc(s->c->arena, (ndep + 1) * sizeof *dep_array);
  ozni_sched_group *group_array = ozni_arena_alloc(s->c->arena, (ngroup + 1) * sizeof *group_array);
  uint32_t *list_array = ozni_arena_alloc(s->c->arena, (nlist + 1) * sizeof *list_array);
  ozni_sched_alt *alt_array = ozni_arena_alloc(s->c->arena, (nalt + 1) * sizeof *alt_array);
  ozni_sched_mark *mark_array = ozni_arena_alloc(s->c->arena, (nmark + 1) * sizeof *mark_array);
  ozni_sched_case *case_array = ozni_arena_alloc(s->c->arena, (ncase + 1) * sizeof *case_array);
  ozni_sched_unit *unit_array = ozni_arena_alloc(s->c->arena, (nunit + 1) * sizeof *unit_array);
  if (dep_array == nullptr || group_array == nullptr || list_array == nullptr || alt_array == nullptr ||
      mark_array == nullptr || case_array == nullptr || unit_array == nullptr) {
    s->c->oom = true;
    return false;
  }
  for (uint32_t k = 0; k < ndep; k++) {
    dep_array[k] = *(const uint32_t *)ozni_table_get(deps, k);
  }
  for (uint32_t k = 0; k < ngroup; k++) {
    group_array[k] = *(const ozni_sched_group *)ozni_table_get(groups, k);
  }
  for (uint32_t k = 0; k < nlist; k++) {
    list_array[k] = *(const uint32_t *)ozni_table_get(lists, k);
  }
  for (uint32_t k = 0; k < nalt; k++) {
    alt_array[k] = *(const ozni_sched_alt *)ozni_table_get(alts, k);
  }
  for (uint32_t k = 0; k < nmark; k++) {
    mark_array[k] = *(const ozni_sched_mark *)ozni_table_get(marks, k);
  }
  for (uint32_t k = 0; k < ncase; k++) {
    case_array[k] = *(const ozni_sched_case *)ozni_table_get(cases, k);
  }
  for (uint32_t k = 0; k < nunit; k++) {
    unit_array[k] = unit_info_for(s, ozni_table_get(units, k));
  }
  ozni_index sf = s->ofile;
  ozni_index serve = s->onode != 0 ? options_value(s, ozni_sema_intern(s, "serveAt", 7), &sf) : 0;
  ozni_qty soak = {0};
  bool has_soak = std_qty(s, LANG(soakTime), &soak);
  sched_out o = {.plan = {.tasks = tasks,
                          .ntasks = ntasks,
                          .deps = dep_array,
                          .alts = alt_array,
                          .groups = group_array,
                          .units = list_array,
                          .nunits = nunit,
                          .cooks = cooks,
                          .backward = serve != 0 && ozni_sema_value_qty(s, sf, serve, &q),
                          .serve_at = serve != 0 ? q.v.lo : ozni_rat_int(0),
                          .marks = mark_array,
                          .cases = case_array,
                          .dirts = s->level == 2 ? dirt_array : nullptr,
                          .unit_info = s->level == 2 ? unit_array : nullptr,
                          .soak_lo = has_soak ? soak.v.lo : ozni_rat_int(0),
                          .soak_hi = has_soak ? soak.v.hi : ozni_rat_int(0),
                          .cleanup = cleanup_kind,
                          .steps_used = s->dish_file < s->c->nuser ? &s->c->steps_used : nullptr,
                          .max_steps = s->c->lim.steps},
                 .node_of = node_of,
                 .units = units,
                 .alt_variant = alt_variant,
                 .dirts = dirts,
                 .cases = cases,
                 .targets = targets,
                 .cooks = cooks,
                 .last_number = last_number};
  o.merged = merged;
  o.task_of = task_of;
  ozni_rat gaps[64], serves[64], fresh[64], blocks[128];
  ozni_index wave_names[64];
  uint32_t nwaves = 0, nblocks = 0;
  for (uint32_t w = 0; w < 64; w++) {
    gaps[w] = serves[w] = ozni_rat_int(0);
    wave_names[w] = 0;
  }
  for (uint32_t k = 0; k < total; k++) {
    const ozni_ir_node *node = ozni_table_get(s->ir.nodes, s->ir_base + k);
    if (node->kind != OZNI_IR_WAVE || node->wave == 0 || node->wave > 64) {
      continue;
    }
    wave_names[node->wave - 1] = node->label;
    nwaves = node->wave > nwaves ? node->wave : nwaves;
    for (ozni_index w = 0; s->wave_infos != nullptr && w < ozni_table_count(s->wave_infos); w++) {
      const wave_info *wi = ozni_table_get(s->wave_infos, w);
      gaps[node->wave - 1] = wi->irn == s->ir_base + k + 1 ? wi->gap : gaps[node->wave - 1];
    }
  }
  ozni_sched_task *tmpl = ozni_arena_alloc(s->c->arena, (ntasks + 1) * sizeof *tmpl);
  if (tmpl == nullptr) {
    s->c->oom = true;
    return false;
  }
  for (uint32_t i = 0; i < ntasks; i++) {
    tmpl[i] = tasks[i];
  }
  for (uint32_t i = 0; i < ntasks; i++) {
    const ozni_ir_node *node = task_node(s, &o, i);
    const plate_info *pi = node->kind == OZNI_IR_PLATE ? plate_info_for(s, s->ir_base + node_of[i] + 1) : nullptr;
    for (uint32_t j = 0; pi != nullptr && pi->timing == TIMING_WARM && pi->on != 0 && j < node->ninputs; j++) {
      ozni_index src = ((const ozni_ir_input *)ozni_table_get(s->ir.inputs, node->first_input + j))->node;
      uint32_t r = src > s->ir_base ? task_of[src - 1 - s->ir_base] : UINT32_MAX;
      for (uint32_t a = 0; r != UINT32_MAX && a < tmpl[r].nalts; a++) {
        ozni_sched_alt *alt = &alt_array[tmpl[r].first_alt + a];
        for (uint32_t g = 0; g < alt->ngroups && g < 64; g++) {
          const sched_unit *su = ozni_table_get(units, list_array[group_array[alt->first_group + g].first_unit]);
          alt->hold_mask |= ozni_sema_kind_is(s, su->kfile, su->knode, pi->on, 0) ? (uint64_t)1 << g : 0;
        }
      }
    }
  }
  bool constrained = false;
  for (ozni_index k = 0; s->plate_infos != nullptr && k < ozni_table_count(s->plate_infos); k++) {
    const plate_info *pi = ozni_table_get(s->plate_infos, k);
    constrained = constrained || (pi->irn > s->ir_base && pi->timing != TIMING_NONE);
  }
  ozni_rat *rank = ozni_arena_alloc(s->c->arena, (ntasks + 1) * sizeof *rank);
  ozni_rat *prev_rank = ozni_arena_alloc(s->c->arena, (ntasks + 1) * sizeof *prev_rank);
  if (rank == nullptr || prev_rank == nullptr) {
    s->c->oom = true;
    return false;
  }
  sched_score best_score = {0};
  uint32_t best = 0;
  for (uint32_t attempt = 0; attempt <= 6; attempt++) {
    uint32_t pick = attempt == 6 ? best : attempt;
    bool enforce = pick != 5;
    o.plan.tie_reverse = pick == 1 || pick == 3;
    o.plan.reuse_units = pick == 2 || pick == 3;
    o.plan.rank = nullptr;
    if (pick == 4 && (nwaves > 1 || constrained || o.plan.backward)) {
      continue;
    }
    for (uint32_t i = 0; i < ntasks; i++) {
      tasks[i] = tmpl[i];
    }
    nblocks = 0;
    bool known = false;
    bool rank_valid = false, prev_valid = false, reverting = false;
    ozni_rat prev_total = ozni_rat_int(0);
    for (uint32_t round = 0;; round++) {
      o.plan.rank = rank_valid ? rank : nullptr;
      for (uint32_t i = 0; i < ntasks; i++) {
        tasks[i] = tmpl[i];
      }
      known = false;
      nblocks = 0;
    for (uint32_t iter = 0; iter < 8; iter++) {
      for (uint32_t i = 0; i < ntasks; i++) {
        ozni_sched_task keep = tasks[i];
        tasks[i] = tmpl[i];
        tasks[i].release = keep.release;
        tasks[i].has_release = keep.has_release;
        tasks[i].hold_until = keep.hold_until;
        tasks[i].has_hold = keep.has_hold;
      }
      o.plan.blocks = blocks;
      o.plan.nblocks = nblocks;
      o.plan.serves_known = known && nwaves > 0;
      o.plan.first_serve = serves[0];
      o.plan.last_serve = nwaves > 0 ? serves[nwaves - 1] : ozni_rat_int(0);
      if (!ozni_schedule(s->c->arena, &o.plan)) {
        sched_fuel_diag(s);
        return false;
      }
      bool changed = !known;
      for (uint32_t w = 1; w <= nwaves; w++) {
        bool any = false;
        ozni_rat at = ozni_rat_int(0), after;
        for (uint32_t i = 0; i < ntasks; i++) {
          const ozni_ir_node *node = task_node(s, &o, i);
          if (node->kind == OZNI_IR_PLATE && node->wave == w) {
            at = any ? later_rat(at, tasks[i].end_hi) : tasks[i].end_hi;
            any = true;
          }
        }
        if (w > 1 && ozni_rat_add(fresh[w - 2], gaps[w - 1], &after) == OZNI_OK) {
          at = any ? later_rat(at, after) : after;
        }
        if (o.plan.backward && w == nwaves) {
          at = o.plan.serve_at;
        }
        fresh[w - 1] = at;
      }
      if (nwaves > 0 && o.plan.cleanup == OZNI_CLEANUP_BEFORE_MEAL) {
        for (uint32_t e = 0; e < o.plan.nextras; e++) {
          if (o.plan.extras[e].task == UINT32_MAX) {
            fresh[nwaves - 1] = later_rat(fresh[nwaves - 1], o.plan.extras[e].end_hi);
          }
        }
      }
      for (uint32_t w = 0; w < nwaves; w++) {
        changed = changed || ozni_rat_cmp(fresh[w], serves[w]) != 0;
        serves[w] = fresh[w];
      }
      known = true;
      uint32_t nb = 0;
      for (uint32_t w = 0; !o.plan.backward && w + 1 < nwaves && nb < 64; w++) {
        ozni_rat end;
        if (ozni_rat_cmp(gaps[w + 1], ozni_rat_int(0)) > 0 && ozni_rat_add(serves[w], gaps[w + 1], &end) == OZNI_OK) {
          changed = changed || nb >= nblocks || ozni_rat_cmp(blocks[2 * nb], serves[w]) != 0 ||
                    ozni_rat_cmp(blocks[2 * nb + 1], end) != 0;
          blocks[2 * nb] = serves[w];
          blocks[2 * nb + 1] = end;
          nb++;
        }
      }
      changed = changed || nb != nblocks;
      nblocks = nb;
      for (uint32_t i = 0; i < ntasks; i++) {
        const ozni_ir_node *node = task_node(s, &o, i);
        const plate_info *pi = node->kind == OZNI_IR_PLATE ? plate_info_for(s, s->ir_base + node_of[i] + 1) : nullptr;
        if (pi == nullptr || node->wave == 0 || node->wave > nwaves) {
          continue;
        }
        ozni_rat at = serves[node->wave - 1];
        for (uint32_t j = 0; j < node->ninputs; j++) {
          ozni_index src = ((const ozni_ir_input *)ozni_table_get(s->ir.inputs, node->first_input + j))->node;
          uint32_t r = src > s->ir_base ? task_of[src - 1 - s->ir_base] : UINT32_MAX;
          if (r == UINT32_MAX) {
            continue;
          }
          ozni_rat wait, excess, rel;
          bool limited = pi->timing == TIMING_WITHIN ||
                         (pi->timing == TIMING_WARM && ozni_rat_cmp(pi->limit, ozni_rat_int(0)) > 0);
          if (enforce && limited && ozni_rat_sub(at, tasks[r].end_hi, &wait) == OZNI_OK && ozni_rat_cmp(wait, pi->limit) > 0 &&
              ozni_rat_sub(wait, pi->limit, &excess) == OZNI_OK &&
              ozni_rat_add(tasks[r].start, excess, &rel) == OZNI_OK &&
              (!tasks[r].has_release || ozni_rat_cmp(rel, tasks[r].release) > 0)) {
            tasks[r].release = rel;
            tasks[r].has_release = true;
            changed = true;
          }
          if (pi->timing == TIMING_WARM && (!tasks[r].has_hold || ozni_rat_cmp(tasks[r].hold_until, at) != 0)) {
            tasks[r].hold_until = at;
            tasks[r].has_hold = true;
            changed = true;
          }
        }
      }
      for (ozni_index k = 0; enforce && k < ozni_table_count(s->use_limits); k++) {
        const use_limit *lim = ozni_table_get(s->use_limits, k);
        for (uint32_t i = 0; i < ntasks; i++) {
          uint32_t r;
          ozni_rat wait, excess, rel;
          if (use_wait(s, &o, lim, i, &r, &wait) && ozni_rat_cmp(wait, lim->limit) > 0 &&
              ozni_rat_sub(wait, lim->limit, &excess) == OZNI_OK && ozni_rat_add(tasks[r].start, excess, &rel) == OZNI_OK &&
              (!tasks[r].has_release || ozni_rat_cmp(rel, tasks[r].release) > 0)) {
            tasks[r].release = rel;
            tasks[r].has_release = true;
            changed = true;
          }
        }
      }
      if (!changed) {
        break;
      }
    }
      if (pick != 4 || reverting) {
        break;
      }
      ozni_rat now_total = sched_total(&o.plan);
      if (round > 0 && ozni_rat_cmp(now_total, prev_total) >= 0) {
        rank_valid = prev_valid;
        for (uint32_t i = 0; i < ntasks; i++) {
          rank[i] = prev_rank[i];
        }
        reverting = true;
        continue;
      }
      if (round == 8) {
        break;
      }
      prev_total = now_total;
      prev_valid = rank_valid;
      for (uint32_t i = 0; i < ntasks; i++) {
        prev_rank[i] = rank[i];
        rank[i] = tasks[i].end_hi;
      }
      o.plan.rank = rank;
      o.plan.backward = true;
      o.plan.serve_at = now_total;
      o.plan.nblocks = 0;
      for (uint32_t i = 0; i < ntasks; i++) {
        tasks[i] = tmpl[i];
      }
      bool ok = ozni_schedule(s->c->arena, &o.plan);
      o.plan.backward = false;
      o.plan.serve_at = ozni_rat_int(0);
      if (!ok) {
        sched_fuel_diag(s);
        return false;
      }
      for (uint32_t i = 0; i < ntasks; i++) {
        if (ozni_rat_sub(now_total, tasks[i].start, &rank[i]) != OZNI_OK) {
          return false;
        }
      }
      rank_valid = true;
    }
    if (attempt == 6) {
      break;
    }
    sched_score sc = score_schedule(s, &o, units, serves, nwaves, enforce);
    if (attempt == 0 || better_score(&sc, &best_score)) {
      best_score = sc;
      best = pick;
    }
  }
  for (ozni_index k = 0; k < ozni_table_count(s->use_limits); k++) {
    const use_limit *lim = ozni_table_get(s->use_limits, k);
    for (uint32_t i = 0; i < ntasks; i++) {
      uint32_t r;
      ozni_rat wait;
      if (!use_wait(s, &o, lim, i, &r, &wait) || ozni_rat_cmp(wait, lim->limit) <= 0) {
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
  o.serves = serves;
  o.gaps = gaps;
  o.wave_names = wave_names;
  o.nwaves = nwaves;
  sched_hold *holds = ozni_arena_alloc(s->c->arena, (2 * total + 1) * sizeof *holds);
  if (holds == nullptr) {
    s->c->oom = true;
    return false;
  }
  uint32_t nholds = 0;
  ozni_qty long_wait;
  bool has_long = std_qty(s, LANG(longWait), &long_wait);
  for (uint32_t i = 0; i < ntasks; i++) {
    const ozni_ir_node *node = task_node(s, &o, i);
    const plate_info *pi = node->kind == OZNI_IR_PLATE ? plate_info_for(s, s->ir_base + node_of[i] + 1) : nullptr;
    const plate_info *ai = nullptr;
    for (ozni_index a = 0; node->kind == OZNI_IR_OP && s->assemble_infos != nullptr &&
                           a < ozni_table_count(s->assemble_infos);
         a++) {
      const plate_info *info = ozni_table_get(s->assemble_infos, a);
      ai = info->irn == s->ir_base + node_of[i] + 1 ? info : ai;
    }
    if (ai != nullptr) {
      pi = ai;
    } else if (pi == nullptr || node->wave == 0 || node->wave > nwaves) {
      continue;
    }
    ozni_rat at = ai != nullptr ? tasks[i].start : serves[node->wave - 1];
    for (uint32_t j = 0; j < node->ninputs && j < pi->nitems; j++) {
      ozni_index src = ((const ozni_ir_input *)ozni_table_get(s->ir.inputs, node->first_input + j))->node;
      uint32_t r = src > s->ir_base ? task_of[src - 1 - s->ir_base] : UINT32_MAX;
      ozni_rat from = r != UINT32_MAX ? tasks[r].end_hi : ozni_rat_int(0);
      sched_hold h = {from, at, pi->file, pi->items[j], UINT32_MAX, node->src, src};
      ozni_rat item_limit;
      ozni_index item_on = 0;
      uint8_t item_timing = ozni_sema_timing_of(s, pi->file, pi->items[j], &item_limit, &item_on);
      uint8_t timing = item_timing == TIMING_CHILLED || item_timing == TIMING_FROZEN ? item_timing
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
        const ozni_sched_alt *alt = &alt_array[tasks[r].first_alt + tasks[r].chosen];
        for (uint32_t g = 0; g < alt->ngroups && g < 64; g++) {
          h.unit = (alt->hold_mask >> g & 1) != 0 ? group_array[alt->first_group + g].pick : h.unit;
        }
      } else if (timing == TIMING_CHILLED || timing == TIMING_FROZEN) {
        ozni_index cap = named(s, timing == TIMING_CHILLED ? LANG(Chilling) : LANG(Freezing));
        for (uint32_t u = nunit; s->level == 2 && u > 0; u--) {
          const sched_unit *su = ozni_table_get(units, u - 1);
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
  for (uint32_t u = 0; u < nunit; u++) {
    const sched_unit *su = ozni_table_get(units, u);
    ozni_qty capacity;
    const kentry *entry = nullptr;
    for (ozni_index k = 0; k < ozni_table_count(s->kentries); k++) {
      const kentry *e = ozni_table_get(s->kentries, k);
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
  o.holds = holds;
  o.nholds = nholds;
  o.plan.unit_info = unit_array;
  o.plan.dirts = dirt_array;
  if (s->level == 0 && s->dish_node != 0) {
    const ozni_node *dish = nd(s, s->dish_file, s->dish_node);
    uint32_t start, end;
    name_span(dish, S(s, dish->text), &start, &end);
    ozni_buf b = {.a = s->c->allocator};
    ozni_sema_put_rat(&b, sched_total(&o.plan));
    ozni_buf_puts(&b, " s");
    ozni_str arg = {b.p != nullptr ? b.p : "", (uint32_t)b.len};
    if (!b.failed) {
      ozni_sema_diag(s, OZNI_D_SCH_criticalPath, s->dish_file, start, end, &arg, 1);
    }
    ozni_buf_discard(&b);
  }
  schedule_order(s, &o);
  if (o.order != nullptr) {
    schedule_checks(s, &o);
  }
  *out = o;
  return true;
}

bool ozni_sema_schedule_dish(sema *s, sched_out *o) {
  ozni_index from = ozni_table_count(s->c->diags);
  bool made = schedule_steps(s, o);
  bool estimated = false;
  for (ozni_index k = 0; s->estimated_steps != nullptr && k < ozni_table_count(s->estimated_steps); k++) {
    estimated = estimated || *(const ozni_index *)ozni_table_get(s->estimated_steps, k) > s->ir_base;
  }
  for (ozni_index k = from; estimated && k < ozni_table_count(s->c->diags); k++) {
    ozni_diag *d = ozni_table_at(s->c->diags, k);
    d->lowered = strncmp(ozni_diag_code(d->id), "SCH", 3) == 0;
  }
  return made;
}
