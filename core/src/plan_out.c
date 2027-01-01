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

static const char *extra_word(uint8_t kind) {
  return kind == OZNI_EXTRA_WASH    ? clean_word(OZNI_CLEAN_WASH)
         : kind == OZNI_EXTRA_RINSE ? clean_word(OZNI_CLEAN_RINSE)
         : kind == OZNI_EXTRA_SOAK  ? "soak"
         : kind == OZNI_EXTRA_WIPE  ? LANG(wipe)
         : kind == OZNI_EXTRA_RUN   ? "run"
                                    : "preheat";
}

static void put_json_food(sema *s, ozni_buf *b, ozni_sched_food f) {
  if (f.type == 0) {
    ozni_buf_puts(b, "null");
    return;
  }
  ozni_str parts[3] = {S(s, f.type), {"/", 1}, f.state != 0 ? S(s, f.state) : (ozni_str){"-", 1}};
  ozni_out_json_name(s, b, ozni_sema_intern_join(s, parts, 3));
}

static void put_json_rules(sema *s, const sched_out *o, ozni_buf *b) {
  const ozni_sched *p = &o->plan;
  for (ozni_index d = 0; d < ozni_table_count(o->dirts); d++) {
    const ozni_sched_dirt *sd = &p->dirts[d];
    ozni_buf_puts(b, d == 0 ? "{\"dirt\":" : ",{\"dirt\":");
    ozni_str dirt = ozni_sema_dirt_text(s, o, d);
    ozni_buf_json(b, dirt.p, dirt.len);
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
      } else {
        uint32_t bit = 0;
        while (bit < 64 && (k->bits >> bit & 1) == 0) {
          bit++;
        }
        ozni_str when = k->when == OZNI_WHEN_SAME_FOOD   ? LANG_STR(sameFoodSameState)
                        : k->when == OZNI_WHEN_SAME_TOOL ? LANG_STR(sameTool)
                                                         : ozni_sema_target_text(s, o, bit);
        ozni_buf_json(b, when.p, when.len);
      }
      ozni_buf_puts(b, "}");
    }
    ozni_buf_puts(b, "]}");
  }
}

static void put_json_waves(const sched_out *o, ozni_buf *b) {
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
}

static void put_json_dishes(sema *s, const sched_out *o, ozni_buf *b) {
  const ozni_sched *p = &o->plan;
  bool first_dish = true;
  for (uint32_t i = 0; i < p->ntasks; i++) {
    const ozni_ir_node *node = task_node(s, o, i);
    const plate_info *pi =
        node->kind == OZNI_IR_PLATE ? ozni_sema_plate_info_for(s, s->irb.ir_base + o->node_of[i] + 1) : nullptr;
    bool limited = pi != nullptr && (pi->timing == TIMING_WITHIN ||
                                     (pi->timing == TIMING_WARM && ozni_rat_cmp(pi->limit, ozni_rat_int(0)) > 0));
    for (uint32_t j = 0; limited && j < node->ninputs; j++) {
      ozni_index src = ((const ozni_ir_input *)ozni_table_get(s->irb.graph.inputs, node->first_input + j))->node;
      uint32_t r = src > s->irb.ir_base ? o->task_of[src - 1 - s->irb.ir_base] : UINT32_MAX;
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
}

static void put_json_resources(sema *s, const sched_out *o, ozni_buf *b) {
  const ozni_sched *p = &o->plan;
  static const char *const categories[] = {"other", "tool", "place", "vessel"};
  for (ozni_index u = 0; u < ozni_table_count(o->units); u++) {
    const sched_unit *su = unit_at(o, u);
    ozni_buf_puts(b, u == 0 ? "{\"id\":" : ",{\"id\":");
    ozni_out_json_name(s, b, su->label);
    ozni_buf_puts(b, ",\"kind\":");
    ozni_out_json_name(s, b, nd(s, su->kfile, su->knode)->text);
    const ozni_sched_unit *ui = &p->unit_info[u];
    bool fixture = ui->category == OZNI_UNIT_PLACE && ozni_rat_cmp(ui->clean_hi, ozni_rat_int(0)) == 0;
    ozni_buf_puts(b, ",\"capacity\":1,\"category\":\"");
    ozni_buf_puts(b, fixture ? "fixture" : categories[ui->category]);
    ozni_buf_puts(b, "\"}");
  }
}

static bool pick_seen(const ozni_sched *p, const ozni_sched_alt *alt, uint32_t g) {
  uint32_t pick = p->groups[alt->first_group + g].pick;
  for (uint32_t h = 0; h < g; h++) {
    if (p->groups[alt->first_group + h].pick == pick) {
      return true;
    }
  }
  return false;
}

static void put_json_task_uses(sema *s, const sched_out *o, ozni_buf *b, const ozni_sched_alt *alt) {
  const ozni_sched *p = &o->plan;
  bool needs = false, first = true;
  for (uint32_t g = 0; g < alt->ngroups; g++) {
    needs = needs || p->groups[alt->first_group + g].heated;
    if (pick_seen(p, alt, g)) {
      continue;
    }
    ozni_buf_puts(b, first ? "" : ",");
    ozni_out_json_name(s, b, unit_at(o, p->groups[alt->first_group + g].pick)->label);
    first = false;
  }
  for (uint32_t g = 0, n = 0; needs && g < alt->ngroups; g++) {
    const ozni_sched_group *grp = &p->groups[alt->first_group + g];
    if (!grp->heated) {
      continue;
    }
    ozni_buf_puts(b, n++ == 0 ? "],\"needs\":[{\"resource\":" : ",{\"resource\":");
    ozni_out_json_name(s, b, unit_at(o, grp->pick)->label);
    if (grp->level != 0) {
      ozni_buf_puts(b, ",\"level\":");
      ozni_out_json_name(s, b, grp->level);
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
    ozni_out_json_name(s, b, unit_at(o, p->groups[alt->first_group + mk->group].pick)->label);
    ozni_buf_puts(b, ",\"dirt\":");
    ozni_str dirt = ozni_sema_dirt_text(s, o, mk->dirt);
    ozni_buf_json(b, dirt.p, dirt.len);
    ozni_buf_puts(b, ",\"food\":");
    put_json_food(s, b, mk->food);
    ozni_buf_puts(b, "}");
  }
}

static void put_json_task(sema *s, const sched_out *o, ozni_buf *b, uint32_t i) {
  const ozni_sched *p = &o->plan;
  const ozni_sched_task *t = &p->tasks[i];
  const ozni_ir_node *node = task_node(s, o, i);
  const ozni_sched_alt *alt = &p->alts[t->first_alt + t->chosen];
  ozni_buf_puts(b, i == 0 ? "{\"id\":" : ",{\"id\":");
  ozni_buf_putu(b, node->number);
  ozni_buf_puts(b, node->kind == OZNI_IR_PLATE ? ",\"kind\":\"plate\",\"op\":" : ",\"kind\":\"op\",\"op\":");
  ozni_out_json_name(s, b, node->label);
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
  put_json_task_uses(s, o, b, alt);
  ozni_buf_puts(b, "],\"food\":");
  put_json_food(s, b, t->food);
  ozni_buf_puts(b, ",\"targets\":[");
  bool first = true;
  for (ozni_index k = 0; k < ozni_table_count(o->targets); k++) {
    if ((t->targets >> k & 1) != 0) {
      ozni_buf_puts(b, first ? "" : ",");
      ozni_str target = ozni_sema_target_text(s, o, k);
      ozni_buf_json(b, target.p, target.len);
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

static void put_json_extra(sema *s, const sched_out *o, ozni_buf *b, uint32_t k) {
  const ozni_sched *p = &o->plan;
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
    ozni_out_json_name(s, b, unit_at(o, e->sink)->label);
    ozni_buf_puts(b, ",");
  }
  ozni_out_json_name(s, b, unit_at(o, e->unit)->label);
  if (e->kind == OZNI_EXTRA_PREHEAT && e->burner != UINT32_MAX) {
    ozni_buf_puts(b, ",");
    ozni_out_json_name(s, b, unit_at(o, e->burner)->label);
  }
  for (uint32_t q = 0; e->kind == OZNI_EXTRA_RUN && q < e->ntools; q++) {
    ozni_buf_puts(b, ",");
    ozni_out_json_name(s, b, unit_at(o, p->tools[e->first_tool + q])->label);
  }
  ozni_buf_puts(b, "],\"leaves\":[],\"food\":null,\"targets\":[]");
  if (e->kind == OZNI_EXTRA_RUN) {
    ozni_buf_puts(b, ",\"cleans\":[");
    for (uint32_t q = 0; q < e->ntools; q++) {
      ozni_buf_puts(b, q == 0 ? "{\"resource\":" : ",{\"resource\":");
      ozni_out_json_name(s, b, unit_at(o, p->tools[e->first_tool + q])->label);
      ozni_buf_puts(b, ",\"level\":\"");
      ozni_buf_puts(b, clean_word(OZNI_CLEAN_WASH));
      ozni_buf_puts(b, "\"}");
    }
    ozni_buf_puts(b, "]");
  } else if (e->kind == OZNI_EXTRA_PREHEAT) {
    ozni_buf_puts(b, ",\"heats\":{\"resource\":");
    ozni_out_json_name(s, b, unit_at(o, e->unit)->label);
    if (e->heat_level != 0) {
      ozni_buf_puts(b, ",\"level\":");
      ozni_out_json_name(s, b, e->heat_level);
    } else {
      ozni_buf_puts(b, ",\"temp\":");
      ozni_sema_put_json_rat(b, e->temp);
    }
    ozni_buf_puts(b, "}");
  } else if (e->kind != OZNI_EXTRA_SOAK) {
    ozni_buf_puts(b, ",\"cleans\":{\"resource\":");
    ozni_out_json_name(s, b, unit_at(o, e->unit)->label);
    ozni_buf_puts(b, ",\"level\":\"");
    ozni_buf_puts(b, e->kind == OZNI_EXTRA_WIPE ? LANG(wipe) : clean_word(e->level));
    ozni_buf_puts(b, "\"}");
  }
  ozni_buf_puts(b, e->cook != 0 ? ",\"unattended\":false,\"wave\":null}" : ",\"unattended\":true,\"wave\":null}");
}

static void put_json_holds(sema *s, const sched_out *o, ozni_buf *b) {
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
      ozni_buf_putu(b, ((const ozni_ir_node *)ozni_table_get(s->irb.graph.nodes, hd->irn - 1))->number);
    } else {
      ozni_buf_puts(b, "null");
    }
    ozni_buf_puts(b, ",\"resource\":");
    ozni_out_json_name(s, b, unit_at(o, hd->unit)->label);
    ozni_buf_puts(b, "}");
  }
}

static bool put_json_limits(sema *s, const sched_out *o, ozni_buf *b) {
  const ozni_sched *p = &o->plan;
  bool any = false;
  for (ozni_index k = 0; k < ozni_table_count(s->plates.use_limits); k++) {
    const use_limit *lim = ozni_table_get(s->plates.use_limits, k);
    for (uint32_t i = 0; i < p->ntasks; i++) {
      uint32_t r;
      ozni_rat wait;
      if (!ozni_sema_use_wait(s, o, lim, i, &r, &wait)) {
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
  return any;
}

void ozni_sema_schedule_json(sema *s, const sched_out *o, ozni_buf *b) {
  const ozni_sched *p = &o->plan;
  ozni_buf_puts(b, "{\"schemaVersion\":1,\"cooks\":");
  ozni_buf_putu(b, o->cooks);
  ozni_buf_puts(b, ",\"cleanup\":\"");
  ozni_buf_puts(b, LANG_NTH(Cleanup, none, p->cleanup));
  ozni_buf_puts(b, "\",\"rules\":[");
  put_json_rules(s, o, b);
  ozni_buf_puts(b, "],\"waves\":[");
  put_json_waves(o, b);
  ozni_buf_puts(b, "],\"dishes\":[");
  put_json_dishes(s, o, b);
  ozni_buf_puts(b, "],\"resources\":[");
  put_json_resources(s, o, b);
  ozni_buf_puts(b, "],\"tasks\":[");
  for (uint32_t i = 0; i < p->ntasks; i++) {
    put_json_task(s, o, b, i);
  }
  for (uint32_t k = 0; k < p->nextras; k++) {
    put_json_extra(s, o, b, k);
  }
  ozni_buf_puts(b, "],\"holds\":[");
  put_json_holds(s, o, b);
  ozni_buf_puts(b, "]");
  bool any = put_json_limits(s, o, b);
  ozni_buf_puts(b, any ? "]}\n" : "}\n");
}

void ozni_sema_schedule_text(sema *s, const sched_out *o, ozni_index name, ozni_buf *b) {
  const ozni_sched *p = &o->plan;
  ozni_str nm = S(s, name);
  ozni_buf_puts(b, "schedule ");
  ozni_buf_put(b, nm.p, nm.len);
  ozni_buf_puts(b, " level=");
  ozni_buf_putu(b, (uint64_t)s->config.level);
  if (s->config.level >= 1) {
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
      ozni_str ul = S(s, unit_at(o, e->unit)->label), dt = ozni_sema_dirt_text(s, o, e->dirt);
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
        vindex != UINT32_MAX ? ozni_table_get(s->irb.graph.variants, node->first_variant + vindex) : nullptr;
    if (var != nullptr) {
      ozni_str vn = S(s, var->name);
      ozni_buf_puts(b, "/");
      ozni_buf_put(b, vn.p, vn.len);
    }
    if (s->config.level >= 1) {
      if (t->cook != 0) {
        ozni_buf_puts(b, " by cook");
        ozni_buf_putu(b, t->cook);
      } else {
        ozni_buf_puts(b, " unattended");
      }
    }
    bool first_use = true;
    for (uint32_t g = 0; g < alt->ngroups; g++) {
      if (pick_seen(p, alt, g)) {
        continue;
      }
      ozni_str ul = S(s, unit_at(o, p->groups[alt->first_group + g].pick)->label);
      ozni_buf_puts(b, first_use ? " [" : ", ");
      ozni_buf_put(b, ul.p, ul.len);
      first_use = false;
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

static ozni_index root_label(const sema *s, ozni_index irn) {
  for (uint32_t guard = 0; irn != 0 && guard < 1000; guard++) {
    const ozni_ir_node *node = ozni_table_get(s->irb.graph.nodes, irn - 1);
    if ((node->kind != OZNI_IR_OP && node->kind != OZNI_IR_CHOOSE) || node->ninputs == 0) {
      return node->label;
    }
    irn = ((const ozni_ir_input *)ozni_table_get(s->irb.graph.inputs, node->first_input))->node;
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
      for (ozni_index m = 0; s->irb.ir_meta != nullptr && m < ozni_table_count(s->irb.ir_meta); m++) {
        const ir_meta *mm = ozni_table_get(s->irb.ir_meta, m);
        meta = mm->irn == s->irb.ir_base + o->node_of[i] + 1 ? mm : meta;
      }
      ozni_buf_puts(b, ",\"args\":[");
      for (uint32_t a = 0; meta != nullptr && a < meta->nargs; a++) {
        const ir_arg *arg = ozni_table_get(s->irb.ir_args, meta->first_arg + a);
        ozni_str an = S(s, arg->name), av = S(s, arg->value);
        ozni_buf_puts(b, a == 0 ? "{\"name\":" : ",{\"name\":");
        ozni_buf_json(b, an.p, an.len);
        ozni_buf_puts(b, ",\"value\":");
        ozni_buf_json(b, av.p, av.len);
        ozni_buf_puts(b, "}");
      }
      ozni_buf_puts(b, "],\"foods\":[");
      for (uint32_t f = 0; f < node->ninputs; f++) {
        const ozni_ir_input *in = ozni_table_get(s->irb.graph.inputs, node->first_input + f);
        ozni_str fl = S(s, root_label(s, in->node));
        ozni_buf_puts(b, f == 0 ? "" : ",");
        ozni_buf_json(b, fl.p, fl.len);
      }
      ozni_buf_puts(b, "],\"resources\":[");
      bool first_res = true;
      for (uint32_t g = 0; g < alt->ngroups; g++) {
        if (pick_seen(p, alt, g)) {
          continue;
        }
        ozni_str ul = S(s, unit_at(o, p->groups[alt->first_group + g].pick)->label);
        ozni_buf_puts(b, first_res ? "" : ",");
        ozni_buf_json(b, ul.p, ul.len);
        first_res = false;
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
      ozni_str why = ozni_sema_dirt_text(s, o, e->dirt);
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
