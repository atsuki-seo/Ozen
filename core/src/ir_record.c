/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include "keys.h"
#include "sema_int.h"

ozni_index ozni_sema_step_ref(sema *s) {
  char buf[24];
  size_t n = 0;
  char rev[24];
  uint32_t v = s->eval.step_no;
  do {
    rev[n++] = (char)('0' + v % 10);
    v /= 10;
  } while (v != 0);
  buf[0] = '%';
  for (size_t k = 0; k < n; k++) {
    buf[k + 1] = rev[n - 1 - k];
  }
  return ozni_sema_intern(s, buf, n + 1);
}

ozni_index ozni_sema_record_step(sema *s, ozni_index action, const value *args, uint32_t nargs, const ozni_index *names,
                                 const food *out, food *const *outs, uint32_t nouts) {
  s->eval.step_no++;
  ozni_index ref = ozni_sema_step_ref(s);
  if (ozni_sema_narrating(s)) {
    ozni_buf *b = &s->narration;
    ozni_buf_puts(b, "  ");
    ozni_str r = S(s, ref);
    ozni_buf_put(b, r.p, r.len);
    ozni_buf_puts(b, " = ");
    ozni_str a = S(s, action);
    ozni_buf_put(b, a.p, a.len);
    ozni_buf_puts(b, "(");
    for (uint32_t k = 0; k < nargs; k++) {
      ozni_buf_puts(b, k == 0 ? "" : ", ");
      if (names != nullptr && names[k] != 0) {
        ozni_str nm = S(s, names[k]);
        ozni_buf_put(b, nm.p, nm.len);
        ozni_buf_puts(b, ": ");
      }
      ozni_sema_put_value(s, b, &args[k]);
    }
    ozni_buf_puts(b, ")");
    if (out != nullptr) {
      ozni_buf_puts(b, " : ");
      ozni_sema_put_food_line(s, b, out);
    } else if (nouts > 0) {
      ozni_buf_puts(b, " : (");
      for (uint32_t k = 0; k < nouts; k++) {
        ozni_buf_puts(b, k == 0 ? "" : ", ");
        ozni_sema_put_food_line(s, b, outs[k]);
      }
      ozni_buf_puts(b, ")");
    }
    ozni_buf_puts(b, "\n");
  }
  return ref;
}

ozni_index ozni_sema_ir_add(sema *s, ozni_ir_node node) {
  ozni_index at;
  if (node.kind != OZNI_IR_WAVE) {
    node.number = ++s->irb.ir_count;
  }
  if (!ozni_table_push(s->irb.graph.nodes, &node, &at)) {
    s->c->oom = true;
    return 0;
  }
  for (ozni_index k = s->irb.time_slots != nullptr ? ozni_table_count(s->irb.time_slots) : 0; k > 0; k--) {
    ir_slot *t = ozni_table_at(s->irb.time_slots, k - 1);
    if (t->node != NONE) {
      break;
    }
    t->node = at;
  }
  ir_group g = {at + 1, s->irb.group_key};
  if (s->irb.group_key != 0 && s->irb.ir_groups != nullptr &&
      (node.kind == OZNI_IR_OP || node.kind == OZNI_IR_CHOOSE) && !ozni_table_push(s->irb.ir_groups, &g, nullptr)) {
    s->c->oom = true;
  }
  return at + 1;
}

ozni_index ozni_sema_ir_text(sema *s, ozni_buf *b) {
  ozni_index id = 0;
  if (b->failed) {
    s->c->oom = true;
  } else {
    id = ozni_sema_intern(s, b->p != nullptr ? b->p : "", b->len);
  }
  ozni_buf_discard(b);
  return id;
}

const cont_mark *ozni_sema_cont_of(const sema *s, ozni_index irn) {
  const cont_mark *cm = nullptr;
  for (ozni_index m = 0; s->irb.cont_marks != nullptr && m < ozni_table_count(s->irb.cont_marks); m++) {
    const cont_mark *mm = ozni_table_get(s->irb.cont_marks, m);
    cm = mm->irn == irn ? mm : cm;
  }
  return cm;
}

static bool name_after(ozni_str a, ozni_str b) {
  uint32_t n = a.len < b.len ? a.len : b.len;
  int c = n > 0 ? memcmp(a.p, b.p, n) : 0;
  return c > 0 || (c == 0 && a.len > b.len);
}

void ozni_sema_meta_push(sema *s, ozni_index irn, const food *out, const value *params, const ozni_index *pnames,
                         uint32_t np) {
  if (s->irb.ir_meta == nullptr || irn == 0) {
    return;
  }
  ir_meta m = {.irn = irn, .first_arg = ozni_table_count(s->irb.ir_args)};
  if (out != nullptr && out->amount.known) {
    m.qty = out->amount;
    m.has_qty = true;
  }
  m.nallergens = out != nullptr ? ozni_sema_food_allergens(s, out, m.allergens, OZNI_LV_allergens) : 0;
  m.type = out != nullptr ? out->type : 0;
  m.part = out != nullptr ? out->part : 0;
  m.unstated_amount = out != nullptr && out->unstated;
  for (uint32_t i = 1; i < m.nallergens; i++) {
    for (uint32_t j = i; j > 0 && name_after(S(s, m.allergens[j - 1]), S(s, m.allergens[j])); j--) {
      ozni_index t = m.allergens[j];
      m.allergens[j] = m.allergens[j - 1];
      m.allergens[j - 1] = t;
    }
  }
  for (uint32_t k = 0; k < np; k++) {
    if (params[k].kind != V_QTY && params[k].kind != V_ENUM && params[k].kind != V_STR && params[k].kind != V_BOOL) {
      continue;
    }
    ozni_buf b = {.a = s->c->allocator};
    ozni_sema_put_value(s, &b, &params[k]);
    ir_arg a = {pnames[k], b.failed ? 0 : ozni_sema_intern(s, b.p != nullptr ? b.p : "", b.len)};
    ozni_buf_discard(&b);
    if (!ozni_table_push(s->irb.ir_args, &a, nullptr)) {
      s->c->oom = true;
    }
    m.nargs++;
  }
  for (uint32_t k = 0; k < np; k++) {
    ir_arg a = {pnames[k], 0};
    if (params[k].unstated && !ozni_table_push(s->irb.ir_args, &a, nullptr)) {
      s->c->oom = true;
    }
    m.nunstated += params[k].unstated ? 1 : 0;
  }
  bool record = ozni_sema_record_on(s, mod_at(s, s->eval.mod));
  for (uint32_t k = 0; record && k < np; k++) {
    ir_arg a = {pnames[k], 0};
    if (params[k].vague && !ozni_table_push(s->irb.ir_args, &a, nullptr)) {
      s->c->oom = true;
    }
    m.nvague += params[k].vague ? 1 : 0;
  }
  if (!ozni_table_push(s->irb.ir_meta, &m, nullptr)) {
    s->c->oom = true;
  }
}

ozni_index ozni_sema_ir_source(sema *s, food *f) {
  if (f == nullptr || f->irn != 0) {
    return f != nullptr ? f->irn : 0;
  }
  ozni_buf b = {.a = s->c->allocator};
  ozni_buf_puts(&b, " : ");
  ozni_sema_put_food_line(s, &b, f);
  ozni_ir_node node = {.kind = OZNI_IR_IN, .label = f->in_label != 0 ? f->in_label : f->type, .text = ozni_sema_ir_text(s, &b)};
  f->irn = ozni_sema_ir_add(s, node);
  ozni_sema_meta_push(s, f->irn, f, nullptr, nullptr, 0);
  return f->irn;
}

void ozni_sema_ir_put_ref(sema *s, ozni_buf *b, food *f) {
  ozni_index n = ozni_sema_ir_source(s, f);
  const ozni_ir_node *src = n != 0 ? ozni_table_get(s->irb.graph.nodes, n - 1) : nullptr;
  ozni_buf_puts(b, "%");
  ozni_buf_putu(b, src != nullptr ? src->number : 0);
  if (f->irpart != 0) {
    ozni_buf_puts(b, ".");
    ozni_buf_putu(b, f->irpart);
  }
  if (f->irdiv != 0) {
    ozni_str d = S(s, f->irdiv);
    ozni_buf_puts(b, "/");
    ozni_buf_put(b, d.p, d.len);
  }
  ozni_ir_input in = {n, f->irpart, f->irdiv, 0, 0};
  if (!ozni_table_push(s->irb.graph.inputs, &in, nullptr)) {
    s->c->oom = true;
    return;
  }
  ozni_buf t = {.a = s->c->allocator};
  ozni_sema_put_food_type(s, &t, f);
  ozni_index type = ozni_sema_ir_text(s, &t);
  if (!ozni_table_push(s->irb.input_types, &type, nullptr)) {
    s->c->oom = true;
  }
}

static bool heat_level(sema *s, ozni_index file, ozni_index holder, ozni_index param, ozni_index value_name,
                       ozni_rat *out) {
  for (ozni_index c = nd(s, file, holder)->first; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *pn = nd(s, file, c);
    ozni_index ptype = pn->kind == OZNI_N_Param ? field_type_node(s, file, c) : 0;
    ozni_index ef, en;
    if (pn->text != param || ptype == 0 || !ozni_sema_find_from(s, file, nd(s, file, ptype)->text, &ef, &en) ||
        nd(s, ef, en)->kind != OZNI_N_Enum || !str_is(S(s, nd(s, ef, en)->text2), "ordered")) {
      continue;
    }
    int64_t k = 0;
    for (ozni_index v = nd(s, ef, en)->first; v != 0; v = nd(s, ef, v)->next) {
      if (nd(s, ef, v)->kind != OZNI_N_Value) {
        continue;
      }
      k++;
      if (nd(s, ef, v)->text == value_name) {
        *out = ozni_rat_int(k);
        return true;
      }
    }
  }
  return false;
}

static void heat_of(sema *s, ozni_index file, ozni_index holder, ozni_index type, const value *params,
                    const ozni_index *pnames, uint32_t np, ozni_ir_req *req) {
  for (ozni_index ta = nd(s, file, type)->first; ta != 0; ta = nd(s, file, ta)->next) {
    ozni_index alt = nd(s, file, ta)->kind == OZNI_N_TypeArgs ? nd(s, file, ta)->first : 0;
    for (ozni_index a = alt != 0 ? nd(s, file, alt)->first : 0; a != 0; a = nd(s, file, a)->next) {
      const ozni_node *an = nd(s, file, a);
      if (an->kind != OZNI_N_StateArg || an->first == 0 || !str_is(S(s, an->text), "heated") ||
          !ozni_key_first(s->pr, file, nd(s, file, alt)->first, a)) {
        continue;
      }
      value v = ozni_sema_eval_in(s, file, an->first, params, pnames, np, nullptr);
      if (v.kind == V_QTY && v.q.known) {
        req->heated = true;
        req->temp = v.q.v.hi;
      } else if (v.kind == V_ENUM && nd(s, file, an->first)->kind == OZNI_N_Name &&
                 heat_level(s, file, holder, nd(s, file, an->first)->text, v.name, &req->temp)) {
        req->heated = true;
        req->level = v.name;
      }
    }
  }
}

ozni_index ozni_sema_takes_in(const sema *s, ozni_index file, ozni_index holder) {
  for (ozni_index c = nd(s, file, holder)->first; c != 0; c = nd(s, file, c)->next) {
    if (nd(s, file, c)->kind == OZNI_N_Takes) {
      return c;
    }
  }
  return 0;
}

bool ozni_sema_takes_time(sema *s, ozni_index file, ozni_index expr, const value *params, const ozni_index *pnames,
                          uint32_t np, ozni_rat *lo, ozni_rat *hi) {
  s->eval.quiet++;
  value v = ozni_sema_eval_in(s, file, expr, params, pnames, np, nullptr);
  s->eval.quiet--;
  if (v.kind != V_QTY || !v.q.known) {
    return false;
  }
  *lo = v.q.v.lo;
  *hi = v.q.v.hi;
  return true;
}

void ozni_sema_put_time(sema *s, ozni_buf *b, ozni_rat lo, ozni_rat hi) {
  int tdim = dim_named(s, LANG(Time));
  ozni_qty shown = {{lo, hi}, {{0}}, true};
  if (tdim >= 0) {
    shown.d.e[tdim] = 1;
  }
  ozni_sema_put_qty(s, b, shown);
}

static void time_slot(sema *s, const ozni_buf *b, uint32_t variant, bool timed, const until_note *note) {
  if (s->irb.time_slots == nullptr) {
    s->irb.time_slots = ozni_table_new(s->c->arena, sizeof(ir_slot));
  }
  ir_slot t = {NONE, variant, (uint32_t)b->len, note->time_unstated, note->pending, timed};
  if (s->irb.time_slots == nullptr || !ozni_table_push(s->irb.time_slots, &t, nullptr)) {
    s->c->oom = true;
  }
}

void ozni_sema_ir_put_uses(sema *s, ozni_buf *b, ozni_index file, ozni_index holder, ozni_index ofile, ozni_index outer,
                           const value *params, const ozni_index *pnames, uint32_t np, uint32_t variant, ozni_rat *lo,
                           ozni_rat *hi, bool *unattended, uint32_t *nreqs, bool *provisional, const until_note *note) {
  bool first = true, timed = false;
  *lo = *hi = ozni_rat_int(0);
  for (ozni_index c = nd(s, file, holder)->first; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *cn = nd(s, file, c);
    if (cn->kind == OZNI_N_Annotation && str_is(S(s, cn->text), "unattended")) {
      *unattended = true;
    }
    if (cn->kind != OZNI_N_Uses || !ozni_key_first(s->pr, file, nd(s, file, holder)->first, c)) {
      continue;
    }
    for (ozni_index u = cn->first; u != 0; u = nd(s, file, u)->next) {
      const ozni_node *un = nd(s, file, u);
      if (un->kind == OZNI_N_TypeRef) {
        ozni_str text = src_text(s, file, un);
        ozni_buf_puts(b, first ? "" : ", ");
        ozni_buf_put(b, text.p, text.len);
        first = false;
        ozni_ir_req req = {.text = ozni_sema_intern(s, text.p, text.len), .file = file, .type = u};
        heat_of(s, file, holder, u, params, pnames, np, &req);
        ozni_sema_step_load(s, params, np, &req);
        if (!ozni_table_push(s->irb.graph.reqs, &req, nullptr)) {
          s->c->oom = true;
        }
        (*nreqs)++;
      }
    }
  }
  ozni_index tfile = file, takes = ozni_sema_takes_in(s, file, holder);
  if (takes == 0 && outer != 0) {
    tfile = ofile;
    takes = ozni_sema_takes_in(s, ofile, outer);
  }
  for (ozni_index t = takes != 0 ? nd(s, tfile, takes)->first : 0; t != 0; t = nd(s, tfile, t)->next) {
    const ozni_node *tn = nd(s, tfile, t);
    if (tn->kind != OZNI_N_Annotation) {
      timed = ozni_sema_takes_time(s, tfile, t, params, pnames, np, lo, hi);
    } else if (str_is(S(s, tn->text), "unattended")) {
      *unattended = true;
    } else if (str_is(S(s, tn->text), "source") && tn->first != 0 &&
               str_is(S(s, nd(s, tfile, tn->first)->text), LANG(provisional))) {
      *provisional = true;
    }
  }
  if (note->attend) {
    *unattended = false;
  }
  ozni_buf_puts(b, first ? "" : "; ");
  if (note->time_unstated || (note->pending && !timed)) {
    time_slot(s, b, variant, timed, note);
  } else {
    ozni_sema_put_time(s, b, *lo, *hi);
  }
  if (*unattended) {
    ozni_buf_puts(b, "; unattended");
  }
}

ozni_index ozni_sema_ir_simple(sema *s, const char *label, food *const *ins, uint32_t nin, const char *argname,
                               const value *arg, const food *out, food *const *outs, uint32_t nouts) {
  ozni_ir_node node = {.kind = OZNI_IR_OP,
                       .label = ozni_sema_intern(s, label, strlen(label)),
                       .first_input = ozni_table_count(s->irb.graph.inputs),
                       .first_req = ozni_table_count(s->irb.graph.reqs),
                       .ninputs = nin,
                       .time_lo = ozni_rat_int(0),
                       .time_hi = ozni_rat_int(0)};
  ozni_buf b = {.a = s->c->allocator};
  for (uint32_t k = 0; k < nin; k++) {
    ozni_buf_puts(&b, k == 0 ? " " : ", ");
    ozni_sema_ir_put_ref(s, &b, ins[k]);
  }
  if (argname != nullptr) {
    ozni_buf_puts(&b, " ");
    ozni_buf_puts(&b, argname);
    ozni_buf_puts(&b, "=");
    ozni_sema_put_value(s, &b, arg);
  }
  ozni_buf_puts(&b, " :");
  for (uint32_t k = 0; k < nin; k++) {
    ozni_buf_puts(&b, k == 0 ? " " : ", ");
    ozni_sema_put_food_type(s, &b, ins[k]);
  }
  if (out != nullptr) {
    ozni_buf_puts(&b, " -> ");
    ozni_sema_put_food_line(s, &b, out);
  } else if (nouts > 0) {
    ozni_buf_puts(&b, " -> (");
    for (uint32_t k = 0; k < nouts; k++) {
      ozni_buf_puts(&b, k == 0 ? "" : ", ");
      ozni_sema_put_food_line(s, &b, outs[k]);
    }
    ozni_buf_puts(&b, ")");
  }
  ozni_buf_puts(&b, " [0 s]");
  node.text = ozni_sema_ir_text(s, &b);
  ozni_index irn = ozni_sema_ir_add(s, node);
  ozni_sema_meta_push(s, irn, out, nullptr, nullptr, 0);
  if (s->irb.ir_meta != nullptr && irn != 0 && ozni_table_count(s->irb.ir_meta) > 0) {
    ((ir_meta *)ozni_table_at(s->irb.ir_meta, ozni_table_count(s->irb.ir_meta) - 1))->has_qty = false;
  }
  return irn;
}

ozni_index ozni_sema_ir_record_call(sema *s, const ozni_node *act, ozni_index afile, ozni_index anode,
                                    const value *params, const ozni_index *pnames, uint32_t np, const food *out,
                                    food *const *outs, uint32_t nouts, const until_note *note) {
  act_ref vars[32];
  uint32_t nv = ozni_sema_variant_list(s, afile, anode, vars, 32);
  ozni_ir_node node = {.kind = nv > 0 ? OZNI_IR_CHOOSE : OZNI_IR_OP,
                       .label = act->text,
                       .time_unknown = note->time_unstated,
                       .first_input = ozni_table_count(s->irb.graph.inputs),
                       .first_req = ozni_table_count(s->irb.graph.reqs),
                       .first_variant = ozni_table_count(s->irb.graph.variants),
                       .nvariants = nv};
  ozni_buf b = {.a = s->c->allocator};
  for (uint32_t k = 0; k < np; k++) {
    if (params[k].kind == V_FOOD && params[k].f != nullptr) {
      ozni_buf_puts(&b, node.ninputs == 0 ? " " : ", ");
      ozni_sema_ir_put_ref(s, &b, params[k].f);
      node.ninputs++;
    }
  }
  for (uint32_t k = 0; k < np; k++) {
    if (params[k].kind == V_QTY || params[k].kind == V_ENUM || params[k].kind == V_STR || params[k].kind == V_BOOL ||
        params[k].unstated) {
      ozni_str nm = S(s, pnames[k]);
      ozni_buf_puts(&b, " ");
      ozni_buf_put(&b, nm.p, nm.len);
      ozni_buf_puts(&b, "=");
      ozni_sema_put_value(s, &b, &params[k]);
    }
  }
  if (note->text != 0) {
    ozni_str ut = S(s, note->text);
    ozni_buf_puts(&b, " until=");
    ozni_buf_put(&b, ut.p, ut.len);
  }
  node.file = s->irb.ir_call_file;
  node.src = s->irb.ir_call_node;
  ozni_buf_puts(&b, " :");
  bool first = true;
  for (uint32_t k = 0; k < np; k++) {
    if (params[k].kind == V_FOOD && params[k].f != nullptr) {
      ozni_buf_puts(&b, first ? " " : ", ");
      ozni_sema_put_food_type(s, &b, params[k].f);
      first = false;
    }
  }
  if (out != nullptr) {
    ozni_buf_puts(&b, " -> ");
    ozni_sema_put_food_line(s, &b, out);
  } else if (nouts > 0) {
    ozni_buf_puts(&b, " -> (");
    for (uint32_t k = 0; k < nouts; k++) {
      ozni_buf_puts(&b, k == 0 ? "" : ", ");
      ozni_sema_put_food_line(s, &b, outs[k]);
    }
    ozni_buf_puts(&b, ")");
  }
  if (nv == 0) {
    ozni_buf_puts(&b, " [");
    ozni_sema_ir_put_uses(s, &b, afile, anode, 0, 0, params, pnames, np, NONE, &node.time_lo, &node.time_hi,
                          &node.unattended, &node.nreqs, &node.provisional, note);
    ozni_buf_puts(&b, "]");
  } else {
    ozni_buf_puts(&b, " { ");
    for (uint32_t k = 0; k < nv; k++) {
      ozni_ir_variant v = {.name = nd(s, vars[k].file, vars[k].node)->text,
                           .first_req = ozni_table_count(s->irb.graph.reqs)};
      ozni_str vn = S(s, v.name);
      ozni_buf_puts(&b, k == 0 ? "" : " | ");
      ozni_buf_put(&b, vn.p, vn.len);
      ozni_buf_puts(&b, " [");
      ozni_sema_ir_put_uses(s, &b, vars[k].file, vars[k].node, afile, anode, params, pnames, np,
                            ozni_table_count(s->irb.graph.variants), &v.time_lo, &v.time_hi, &v.unattended, &v.nreqs,
                            &v.provisional, note);
      ozni_buf_puts(&b, "]");
      if (!ozni_table_push(s->irb.graph.variants, &v, nullptr)) {
        s->c->oom = true;
      }
    }
    ozni_buf_puts(&b, " }");
  }
  node.text = ozni_sema_ir_text(s, &b);
  ozni_index at = ozni_sema_ir_add(s, node);
  if (s->irb.until_marks == nullptr) {
    s->irb.until_marks = ozni_table_new(s->c->arena, sizeof(until_mark));
  }
  until_mark um = {at, note->axis, note->text != 0 ? note->value : 0, note->food};
  if (s->irb.until_marks == nullptr || !ozni_table_push(s->irb.until_marks, &um, nullptr)) {
    s->c->oom = true;
  }
  ozni_sema_wash_record(s, at, afile, anode, vars, nv, params, pnames, np);
  ozni_sema_meta_push(s, at, out, params, pnames, np);
  return at;
}

bool ozni_sema_small_tool(sema *s, ozni_index name) {
  ozni_index field = named(s, "smallTools"), lf = s->config.kfile, list = 0;
  for (ozni_index c = s->config.knode != 0 ? nd(s, lf, s->config.knode)->first : 0; c != 0 && list == 0;
       c = nd(s, lf, c)->next) {
    list = nd(s, lf, c)->kind == OZNI_N_Field && nd(s, lf, c)->text == field ? c : 0;
  }
  ozni_index tf, tn;
  if (list == 0 && ozni_sema_find_def(s, named(s, LANG(Kitchen)), &tf, &tn) &&
      ozni_sema_type_field(s, tf, tn, field, &lf, &list, 0)) {
    list = field_default(s, lf, list);
  }
  if (list != 0 && nd(s, lf, list)->kind == OZNI_N_Field && nd(s, lf, list)->first != 0 &&
      nd(s, lf, nd(s, lf, list)->first)->kind == OZNI_N_List) {
    list = nd(s, lf, list)->first;
  }
  for (ozni_index v = list != 0 ? nd(s, lf, list)->first : 0; v != 0; v = nd(s, lf, v)->next) {
    if (nd(s, lf, v)->text == name) {
      return true;
    }
  }
  return false;
}

void ozni_sema_assume_small(sema *s, ozni_index name) {
  if (s->plates.small_seen == nullptr || s->eval.entry_node == 0) {
    return;
  }
  for (ozni_index k = 0; k < ozni_table_count(s->plates.small_seen); k++) {
    if (*(const ozni_index *)ozni_table_get(s->plates.small_seen, k) == name) {
      return;
    }
  }
  if (!ozni_table_push(s->plates.small_seen, &name, nullptr)) {
    s->c->oom = true;
    return;
  }
  const ozni_node *entry = nd(s, s->eval.entry_file, s->eval.entry_node);
  uint32_t start, end;
  name_span(entry, S(s, entry->text), &start, &end);
  ozni_str arg = S(s, name);
  ozni_sema_diag(s, OZNI_D_ASM_smallToolsAssumed, s->eval.entry_file, start, end, &arg, 1);
}

void ozni_sema_rslot_add(sema *s, rslot r) {
  if (s->recs.rslots == nullptr || !s->eval.entry_is_recipe || s->eval.make_depth > 0 || s->eval.cframe != nullptr) {
    return;
  }
  if (!ozni_table_push(s->recs.rslots, &r, nullptr)) {
    s->c->oom = true;
  }
}

uint32_t ozni_sema_ir_number(const sema *s, ozni_index irn) {
  return irn != 0 && irn <= ozni_table_count(s->irb.graph.nodes)
             ? ((const ozni_ir_node *)ozni_table_get(s->irb.graph.nodes, irn - 1))->number
             : 0;
}

static bool param_has_default(sema *s, ozni_index afile, ozni_index pnode) {
  for (ozni_index c = nd(s, afile, pnode)->first; c != 0; c = nd(s, afile, c)->next) {
    if (nd(s, afile, c)->kind == OZNI_N_Default && nd(s, afile, c)->first != 0) {
      return true;
    }
  }
  return false;
}

bool ozni_sema_none_default(sema *s, ozni_index afile, ozni_index pnode) {
  ozni_index ptype = field_type_node(s, afile, pnode);
  if (ptype == 0 || !ozni_sema_optional_type(s, afile, ptype)) {
    return false;
  }
  for (ozni_index c = nd(s, afile, pnode)->first; c != 0; c = nd(s, afile, c)->next) {
    if (nd(s, afile, c)->kind == OZNI_N_Default && nd(s, afile, c)->first != 0) {
      const ozni_node *v = nd(s, afile, nd(s, afile, c)->first);
      return v->kind == OZNI_N_Name && str_is(S(s, v->text), "none");
    }
  }
  return false;
}

static uint8_t arg_origin(bool set, const value *v, bool has_default, bool until_time) {
  if (!set) {
    return has_default ? RO_DEFINITION : until_time ? RO_UNSTATED : RO_NULL;
  }
  return v->unstated ? RO_UNSTATED : v->vague ? RO_VAGUE : RO_STATED;
}

void ozni_sema_rslot_call(sema *s, ozni_index file, const ozni_node *act, ozni_index afile, const value *params,
                          const ozni_index *pnames, const ozni_index *pnodes, const bool *set, uint32_t np,
                          uint32_t dur, const ozni_node *until, ozni_index irn, bool composite, bool variants,
                          const until_note *note) {
  if (s->recs.rslots == nullptr || !s->eval.entry_is_recipe || s->eval.make_depth > 0 || s->eval.cframe != nullptr) {
    return;
  }
  uint32_t number = ozni_sema_ir_number(s, irn);
  ozni_index src = s->recs.stmt_node, sfile = s->recs.stmt_file;
  ozni_sema_rslot_add(s, (rslot){RS_STEP, RO_STATED, act->text, 0, number, sfile, src});
  uint8_t time_origin = RO_NULL;
  bool has_time = false;
  for (uint32_t k = 0; k < np; k++) {
    bool is_time = (dur >> k & 1) != 0;
    if (!ozni_sema_quantity_param(s, afile, pnodes[k]) ||
        (!set[k] && !is_time && ozni_sema_none_default(s, afile, pnodes[k]))) {
      continue;
    }
    uint8_t o = arg_origin(set[k], &params[k], param_has_default(s, afile, pnodes[k]), is_time && until != nullptr);
    ozni_sema_rslot_add(s, (rslot){RS_ARGUMENT, o, act->text, pnames[k], number, sfile, src});
    if (is_time) {
      has_time = true;
      time_origin = o;
    }
  }
  if (until != nullptr) {
    const ozni_node *uv = until->first != 0 ? nd(s, file, until->first) : nullptr;
    uint8_t o = uv == nullptr                 ? RO_NULL
                : uv->kind == OZNI_N_Vague    ? RO_VAGUE
                : uv->kind == OZNI_N_Unstated ? RO_UNSTATED
                                              : RO_STATED;
    ozni_sema_rslot_add(s, (rslot){RS_ARGUMENT, o, act->text, until->text, number, sfile, src});
  }
  uint8_t d = RO_DEFINITION;
  if (!composite && !variants && has_time) {
    d = time_origin;
    if (time_origin == RO_UNSTATED && note->pending && s->recs.rslots != nullptr) {
      ((ozni_est_request *)ozni_table_at(s->asks.est_requests, note->request - 1))->rslot =
          ozni_table_count(s->recs.rslots);
    }
  }
  ozni_sema_rslot_add(s, (rslot){RS_DURATION, d, act->text, 0, number, 0, 0});
}
