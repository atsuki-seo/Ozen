/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include <string.h>

#include "lang.h"
#include "sema.h"
#include "sema_int.h"
#include "text.h"

void ozni_sema_put_requirements(sema *s, ozni_buf *b) {
  uint32_t n = ozni_table_count(s->eval.reqs);
  ozni_index *order = ozni_sema_array(s, n, sizeof *order);
  for (uint32_t k = 0; order != nullptr && k < n; k++) {
    order[k] = *(const ozni_index *)ozni_table_get(s->eval.reqs, k);
    for (uint32_t j = k; j > 0 && str_order(S(s, order[j - 1]), S(s, order[j])) > 0; j--) {
      ozni_index tmp = order[j - 1];
      order[j - 1] = order[j];
      order[j] = tmp;
    }
  }
  for (uint32_t k = 0; order != nullptr && k < n; k++) {
    ozni_buf_puts(b, k == 0 ? "  requires " : ", ");
    ozni_str r = S(s, order[k]);
    ozni_buf_put(b, r.p, r.len);
  }
  if (n > 0) {
    ozni_buf_puts(b, "\n");
  }
  for (ozni_index k = 0; k < ozni_table_count(s->eval.variant_acts); k++) {
    const act_ref *r = ozni_table_get(s->eval.variant_acts, k);
    ozni_buf_puts(b, "  variants ");
    ozni_str name = S(s, nd(s, r->file, r->node)->text);
    ozni_buf_put(b, name.p, name.len);
    ozni_buf_puts(b, ": ");
    act_ref vars[OZNI_LV_actionVariants];
    uint32_t nv = ozni_sema_variant_list(s, r->file, r->node, vars, OZNI_LV_actionVariants);
    bool first = true;
    for (uint32_t v = 0; v < nv; v++) {
      if ((r->usable & (1u << v)) == 0) {
        continue;
      }
      ozni_buf_puts(b, first ? "" : " | ");
      ozni_str vn = S(s, nd(s, vars[v].file, vars[v].node)->text);
      ozni_buf_put(b, vn.p, vn.len);
      first = false;
    }
    ozni_buf_puts(b, "\n");
  }
}

static void put_json_range(ozni_buf *b, ozni_rat lo, ozni_rat hi) {
  ozni_buf_puts(b, "{\"lo\":");
  ozni_sema_put_json_rat(b, lo);
  ozni_buf_puts(b, ",\"hi\":");
  ozni_sema_put_json_rat(b, hi);
  ozni_buf_puts(b, "}");
}

static void put_json_qty(sema *s, ozni_buf *b, ozni_qty q) {
  ozni_buf_puts(b, "{\"value\":");
  if (ozni_rat_cmp(q.v.lo, q.v.hi) == 0) {
    ozni_sema_put_json_rat(b, q.v.lo);
  } else {
    put_json_range(b, q.v.lo, q.v.hi);
  }
  ozni_buf_puts(b, ",\"unit\":");
  if (ozni_sema_dimensionless(q.d)) {
    ozni_buf_puts(b, "\"1\"");
  } else {
    ozni_buf ub = {.a = s->c->allocator};
    ozni_sema_put_dims(s, &ub, q.d);
    ozni_buf_json(b, ub.p != nullptr ? ub.p : "", ub.failed ? 0 : ub.len);
    ozni_buf_discard(&ub);
  }
  ozni_buf_puts(b, "}");
}

static void put_json_reqs(sema *s, ozni_buf *b, uint32_t first, uint32_t n) {
  ozni_buf_puts(b, "[");
  for (uint32_t r = 0; r < n; r++) {
    const ozni_ir_req *req = ozni_table_get(s->irb.graph.reqs, first + r);
    ozni_str t = req->type != 0 ? src_text(s, req->file, nd(s, req->file, req->type)) : S(s, req->text);
    ozni_buf_puts(b, r == 0 ? "" : ",");
    ozni_buf_json(b, t.p, t.len);
  }
  ozni_buf_puts(b, "]");
}

void ozni_out_json_name(sema *s, ozni_buf *b, ozni_index name) {
  if (name == 0) {
    ozni_buf_puts(b, "null");
    return;
  }
  ozni_str t = S(s, name);
  ozni_buf_json(b, t.p, t.len);
}

static void put_json_inputs(sema *s, ozni_buf *b, const ozni_ir_node *node) {
  for (uint32_t i = 0, group = 0; i < node->ninputs; i++) {
    const ozni_ir_input *in = ozni_table_get(s->irb.graph.inputs, node->first_input + i);
    const ozni_ir_node *src = in->node != 0 ? ozni_table_get(s->irb.graph.nodes, in->node - 1) : nullptr;
    bool repeated = in->choice != 0 && in->choice == group;
    group = in->choice;
    if (in->choice != 0) {
      if (!repeated) {
        ozni_buf_puts(b, i == 0 ? "{\"choice\":" : ",{\"choice\":");
        ozni_buf_putu(b, in->choice - 1);
        ozni_buf_puts(b, "}");
      }
      continue;
    }
    ozni_buf_puts(b, i == 0 ? "{\"node\":" : ",{\"node\":");
    ozni_buf_putu(b, src != nullptr ? src->number : 0);
    ozni_buf_puts(b, ",\"part\":");
    if (in->part != 0) {
      ozni_buf_putu(b, in->part);
    } else {
      ozni_buf_puts(b, "null");
    }
    if (in->dish != 0) {
      ozni_str dish = S(s, in->dish);
      ozni_buf_puts(b, ",\"dish\":");
      ozni_buf_json(b, dish.p, dish.len);
    }
    ozni_buf_puts(b, "}");
  }
}

static void put_json_marks(sema *s, ozni_buf *b, ozni_index k) {
  const until_mark *um = nullptr;
  for (ozni_index m = 0; s->irb.until_marks != nullptr && m < ozni_table_count(s->irb.until_marks); m++) {
    const until_mark *mm = ozni_table_get(s->irb.until_marks, m);
    um = mm->irn == k + 1 ? mm : um;
  }
  const cont_mark *cm = ozni_sema_cont_of(s, k + 1);
  if (cm != nullptr && cm->prev != 0 && !cm->fresh) {
    ozni_buf_puts(b, ",\"continues\":");
    ozni_buf_putu(b, ((const ozni_ir_node *)ozni_table_get(s->irb.graph.nodes, cm->prev - 1))->number);
  }
  if (um != nullptr && um->value != 0) {
    ozni_str ua = S(s, um->axis), uv = S(s, um->value);
    ozni_buf_puts(b, ",\"until\":{");
    if (um->axis != 0) {
      ozni_buf_puts(b, "\"axis\":");
      ozni_buf_json(b, ua.p, ua.len);
      ozni_buf_puts(b, ",\"value\":");
      ozni_buf_json(b, uv.p, uv.len);
      ozni_buf_puts(b, ",\"food\":");
      ozni_out_json_name(s, b, um->food);
    } else {
      ozni_buf_puts(b, "\"cue\":");
      ozni_buf_json(b, uv.p, uv.len);
    }
    ozni_buf_puts(b, "}");
  }
}

static void put_json_variants(sema *s, ozni_buf *b, const ozni_ir_node *node) {
  for (uint32_t v = 0; node->kind == OZNI_IR_CHOOSE && v < node->nvariants; v++) {
    const ozni_ir_variant *var = ozni_table_get(s->irb.graph.variants, node->first_variant + v);
    ozni_str vn = S(s, var->name);
    ozni_buf_puts(b, v == 0 ? "{\"name\":" : ",{\"name\":");
    ozni_buf_json(b, vn.p, vn.len);
    ozni_buf_puts(b, ",\"requires\":");
    put_json_reqs(s, b, var->first_req, var->nreqs);
    ozni_buf_puts(b, ",\"time\":");
    put_json_range(b, var->time_lo, var->time_hi);
    ozni_buf_puts(b, var->unattended ? ",\"unattended\":true}" : ",\"unattended\":false}");
  }
}

static const ir_meta *meta_of(sema *s, ozni_index k) {
  const ir_meta *meta = nullptr;
  for (ozni_index m = 0; s->irb.ir_meta != nullptr && m < ozni_table_count(s->irb.ir_meta); m++) {
    const ir_meta *mm = ozni_table_get(s->irb.ir_meta, m);
    meta = mm->irn == k + 1 ? mm : meta;
  }
  return meta;
}

static void put_json_meta(sema *s, ozni_buf *b, const ozni_ir_node *node, const ir_meta *meta) {
  ozni_buf_puts(b, "],\"args\":[");
  for (uint32_t a = 0; meta != nullptr && a < meta->nargs; a++) {
    const ir_arg *arg = ozni_table_get(s->irb.ir_args, meta->first_arg + a);
    ozni_str an = S(s, arg->name), av = S(s, arg->value);
    ozni_buf_puts(b, a == 0 ? "{\"name\":" : ",{\"name\":");
    ozni_buf_json(b, an.p, an.len);
    ozni_buf_puts(b, ",\"value\":");
    ozni_buf_json(b, av.p, av.len);
    ozni_buf_puts(b, "}");
  }
  ozni_buf_puts(b, "],\"quantity\":");
  if (meta != nullptr && meta->has_qty) {
    put_json_qty(s, b, meta->qty);
  } else {
    ozni_buf_puts(b, "null");
  }
  if (meta != nullptr && node->kind == OZNI_IR_IN && meta->unstated_amount) {
    ozni_buf_puts(b, ",\"unstated\":true");
  }
  for (uint32_t a = 0; meta != nullptr && a < meta->nunstated; a++) {
    const ir_arg *arg = ozni_table_get(s->irb.ir_args, meta->first_arg + meta->nargs + a);
    ozni_str an = S(s, arg->name);
    ozni_buf_puts(b, a == 0 ? ",\"unstated\":[" : ",");
    ozni_buf_json(b, an.p, an.len);
    ozni_buf_puts(b, a + 1 == meta->nunstated ? "]" : "");
  }
  for (uint32_t a = 0; meta != nullptr && a < meta->nvague; a++) {
    const ir_arg *arg = ozni_table_get(s->irb.ir_args, meta->first_arg + meta->nargs + meta->nunstated + a);
    ozni_str an = S(s, arg->name);
    ozni_buf_puts(b, a == 0 ? ",\"vague\":[" : ",");
    ozni_buf_json(b, an.p, an.len);
    ozni_buf_puts(b, a + 1 == meta->nvague ? "]" : "");
  }
  ozni_buf_puts(b, ",\"allergens\":[");
  for (uint32_t a = 0; meta != nullptr && a < meta->nallergens; a++) {
    ozni_str an = S(s, meta->allergens[a]);
    ozni_buf_puts(b, a == 0 ? "" : ",");
    ozni_buf_json(b, an.p, an.len);
  }
  ozni_buf_puts(b, "],\"type\":");
  ozni_out_json_name(s, b, meta != nullptr ? meta->type : 0);
  ozni_buf_puts(b, ",\"part\":");
  ozni_out_json_name(s, b, meta != nullptr ? meta->part : 0);
}

static void put_json_group(sema *s, ozni_buf *b, ozni_index k) {
  ozni_index key = 0;
  for (ozni_index g = 0; s->irb.ir_groups != nullptr && g < ozni_table_count(s->irb.ir_groups); g++) {
    const ir_group *ig = ozni_table_get(s->irb.ir_groups, g);
    key = ig->irn == k + 1 ? ig->key : key;
  }
  ozni_buf_puts(b, ",\"group\":");
  ozni_out_json_name(s, b, key);
}

static void put_json_notes(sema *s, ozni_buf *b, const ozni_ir_node *node) {
  bool first_note = true;
  for (ozni_index c = node->kind == OZNI_IR_PLATE && node->src != 0 ? nd(s, node->file, node->src)->first : 0;
       c != 0 && nd(s, node->file, node->src)->kind == OZNI_N_Plate; c = nd(s, node->file, c)->next) {
    const ozni_node *an = nd(s, node->file, c);
    if (an->kind != OZNI_N_Annotation) {
      continue;
    }
    ozni_str note = S(s, an->text);
    ozni_buf_puts(b, first_note ? "{\"name\":" : ",{\"name\":");
    first_note = false;
    ozni_buf_json(b, note.p, note.len);
    ozni_buf_puts(b, ",\"args\":[");
    for (ozni_index a = an->first; a != 0; a = nd(s, node->file, a)->next) {
      ozni_str at = src_text(s, node->file, nd(s, node->file, a));
      ozni_buf_puts(b, a == an->first ? "" : ",");
      ozni_buf_json(b, at.p, at.len);
    }
    ozni_buf_puts(b, "]}");
  }
}

static void put_json_nodes(sema *s, ozni_buf *b) {
  static const char *const words[] = {"in", "buy", "op", "choose", "plate", "wave"};
  bool first = true;
  for (ozni_index k = s->irb.ir_base; k < ozni_table_count(s->irb.graph.nodes); k++) {
    const ozni_ir_node *node = ozni_table_get(s->irb.graph.nodes, k);
    if (node->kind == OZNI_IR_WAVE) {
      continue;
    }
    ozni_buf_puts(b, first ? "{\"id\":" : ",{\"id\":");
    first = false;
    ozni_buf_putu(b, node->number);
    ozni_buf_puts(b, ",\"kind\":\"");
    ozni_buf_puts(b, words[node->kind]);
    ozni_buf_puts(b, "\",\"label\":");
    ozni_str label = S(s, node->label);
    ozni_buf_json(b, label.p, label.len);
    ozni_buf_puts(b, ",\"inputs\":[");
    put_json_inputs(s, b, node);
    ozni_buf_puts(b, "],\"after\":[],\"requires\":");
    put_json_reqs(s, b, node->first_req, node->kind == OZNI_IR_CHOOSE ? 0 : node->nreqs);
    ozni_buf_puts(b, ",\"time\":");
    if (node->time_unknown) {
      ozni_buf_puts(b, "null,\"timeUnknown\":true");
    } else {
      put_json_range(b, node->time_lo, node->time_hi);
    }
    put_json_marks(s, b, k);
    ozni_buf_puts(b, node->unattended ? ",\"unattended\":true,\"wave\":" : ",\"unattended\":false,\"wave\":");
    if (node->kind == OZNI_IR_PLATE && node->wave != 0) {
      ozni_buf_putu(b, node->wave);
    } else {
      ozni_buf_puts(b, "null");
    }
    ozni_buf_puts(b, ",\"variants\":[");
    put_json_variants(s, b, node);
    put_json_meta(s, b, node, meta_of(s, k));
    put_json_group(s, b, k);
    ozni_buf_puts(b, ",\"notes\":[");
    put_json_notes(s, b, node);
    ozni_buf_puts(b, "]}");
  }
}

static void put_json_waves(sema *s, ozni_buf *b) {
  bool first = true;
  uint32_t prev = 0;
  for (ozni_index k = s->irb.ir_base; k < ozni_table_count(s->irb.graph.nodes); k++) {
    const ozni_ir_node *node = ozni_table_get(s->irb.graph.nodes, k);
    if (node->kind != OZNI_IR_WAVE) {
      continue;
    }
    ozni_rat gap = ozni_rat_int(0);
    for (ozni_index w = 0; s->plates.wave_infos != nullptr && w < ozni_table_count(s->plates.wave_infos); w++) {
      const wave_info *wi = ozni_table_get(s->plates.wave_infos, w);
      gap = wi->irn == k + 1 ? wi->gap : gap;
    }
    ozni_str wn = S(s, node->label);
    ozni_buf_puts(b, first ? "{\"id\":" : ",{\"id\":");
    first = false;
    ozni_buf_putu(b, node->wave);
    ozni_buf_puts(b, ",\"name\":");
    ozni_buf_json(b, wn.p, wn.len);
    ozni_buf_puts(b, ",\"after\":");
    if (prev != 0) {
      ozni_buf_putu(b, prev);
    } else {
      ozni_buf_puts(b, "null");
    }
    ozni_buf_puts(b, ",\"gap\":");
    ozni_sema_put_json_rat(b, gap);
    ozni_buf_puts(b, "}");
    prev = node->wave;
  }
}

static void put_json_choices(sema *s, ozni_buf *b) {
  bool first = true;
  for (ozni_index c = 0; s->irb.choices != nullptr && c < ozni_table_count(s->irb.choices); c++) {
    const choice *ch = ozni_table_get(s->irb.choices, c);
    if (ch->at < s->irb.ir_base) {
      continue;
    }
    ozni_str mode = S(s, ch->mode);
    ozni_buf_puts(b, first ? "{\"mode\":" : ",{\"mode\":");
    first = false;
    ozni_buf_json(b, mode.p, mode.len);
    ozni_buf_puts(b, ",\"options\":[");
    for (uint32_t o = 0; o < ch->nopts; o++) {
      const choice_opt *co = ozni_table_get(s->irb.choice_opts, ch->first_opt + o);
      ozni_buf_puts(b, o == 0 ? "{\"node\":" : ",{\"node\":");
      if (co->irn != 0) {
        ozni_buf_putu(b, ((const ozni_ir_node *)ozni_table_get(s->irb.graph.nodes, co->irn - 1))->number);
      } else {
        ozni_buf_puts(b, "null");
      }
      ozni_str lab = S(s, co->label);
      ozni_buf_puts(b, ",\"label\":");
      ozni_buf_json(b, lab.p, lab.len);
      ozni_buf_puts(b, ",\"count\":");
      ozni_buf_putu(b, co->count);
      ozni_buf_puts(b, "}");
    }
    ozni_buf_puts(b, "]}");
  }
}

static void put_json_ingredients(sema *s, ozni_buf *b) {
  for (ozni_index i = 0; s->irb.decl_ings != nullptr && i < ozni_table_count(s->irb.decl_ings); i++) {
    const decl_ing *di = ozni_table_get(s->irb.decl_ings, i);
    ozni_str lab = S(s, di->label);
    ozni_buf_puts(b, i == 0 ? "{\"label\":" : ",{\"label\":");
    ozni_buf_json(b, lab.p, lab.len);
    ozni_buf_puts(b, ",\"node\":");
    if (di->f->irn != 0 && di->f->irn > s->irb.ir_base) {
      ozni_buf_putu(b, ((const ozni_ir_node *)ozni_table_get(s->irb.graph.nodes, di->f->irn - 1))->number);
    } else {
      ozni_buf_puts(b, "null");
    }
    ozni_buf_puts(b, ",\"type\":");
    ozni_out_json_name(s, b, di->f->type);
    ozni_buf_puts(b, ",\"part\":");
    ozni_out_json_name(s, b, di->f->part);
    ozni_buf_puts(b, ",\"quantity\":");
    if (di->f->amount.known && !di->f->vague) {
      put_json_qty(s, b, di->f->amount);
    } else {
      ozni_buf_puts(b, "null");
    }
    ozni_buf_puts(b, "}");
  }
}

void ozni_sema_ir_json(sema *s, ozni_index name) {
  ozni_buf *b = s->c->ir_json;
  ozni_str nm = S(s, name);
  ozni_buf_puts(b, b->len > 0 ? ",{\"name\":" : "{\"name\":");
  ozni_buf_json(b, nm.p, nm.len);
  ozni_buf_puts(b, ",\"nodes\":[");
  put_json_nodes(s, b);
  ozni_buf_puts(b, "],\"waves\":[");
  put_json_waves(s, b);
  ozni_buf_puts(b, "],\"choices\":[");
  put_json_choices(s, b);
  ozni_buf_puts(b, "],\"ingredients\":[");
  put_json_ingredients(s, b);
  ozni_buf_puts(b, "]}");
}

static void put_ir_text(sema *s, ozni_buf *b, ozni_index k, ozni_str text, ozni_index *j) {
  uint32_t from = 0;
  for (; s->irb.time_slots != nullptr && *j < ozni_table_count(s->irb.time_slots); (*j)++) {
    const ir_slot *t = ozni_table_get(s->irb.time_slots, *j);
    if (t->node != NONE && t->node > k) {
      break;
    }
    if (t->node != k) {
      continue;
    }
    ozni_buf_put(b, text.p + from, t->at - from);
    if (t->unknown) {
      ozni_buf_puts(b, "?");
    } else if (t->variant != NONE) {
      const ozni_ir_variant *v = ozni_table_get(s->irb.graph.variants, t->variant);
      ozni_sema_put_time(s, b, v->time_lo, v->time_hi);
    } else {
      const ozni_ir_node *node = ozni_table_get(s->irb.graph.nodes, k);
      ozni_sema_put_time(s, b, node->time_lo, node->time_hi);
    }
    from = t->at;
  }
  ozni_buf_put(b, text.p + from, text.len - from);
}

void ozni_sema_ir_dump(sema *s, ozni_index name, ozni_buf *b) {
  static const char *const words[] = {"in", "buy", "op", "choose", "plate", "wave"};
  ozni_str nm = S(s, name);
  ozni_buf_puts(b, "ir ");
  ozni_buf_put(b, nm.p, nm.len);
  ozni_buf_puts(b, "\n");
  ozni_index j = 0;
  for (ozni_index k = s->irb.ir_base; k < ozni_table_count(s->irb.graph.nodes); k++) {
    const ozni_ir_node *node = ozni_table_get(s->irb.graph.nodes, k);
    ozni_str label = S(s, node->label), text = S(s, node->text);
    if (node->kind == OZNI_IR_WAVE) {
      ozni_buf_puts(b, "  wave ");
    } else {
      ozni_buf_puts(b, "  %");
      ozni_buf_putu(b, node->number);
      ozni_buf_puts(b, " = ");
      ozni_buf_puts(b, words[node->kind]);
      ozni_buf_puts(b, " ");
      ozni_buf_put(b, label.p, label.len);
    }
    put_ir_text(s, b, k, text, &j);
    ozni_buf_puts(b, "\n");
  }
}

void ozni_sema_put_json_rat(ozni_buf *b, ozni_rat r) {
  ozni_buf_puts(b, "{\"num\":");
  if (r.num < 0) {
    ozni_buf_puts(b, "-");
  }
  ozni_buf_putu(b, (uint64_t)(r.num < 0 ? -r.num : r.num));
  ozni_buf_puts(b, ",\"den\":");
  ozni_buf_putu(b, r.den == 0 ? 1 : (uint64_t)r.den);
  ozni_buf_puts(b, "}");
}
