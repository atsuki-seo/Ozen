/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include <string.h>

#include "estimate.h"
#include "lang.h"
#include "limit.h"
#include "plan.h"
#include "safety.h"
#include "sema.h"
#include "sema_int.h"
#include "text.h"

struct sema_outputs {
  ozni_buf *out;
  bool steps;
  bool requires;
  bool ir_print;
  bool schedule;
  bool record_print;
  ozni_ir *ir_keep;
};

static void write_schedule(sema *s, const sched_out *o, ozni_index name) {
  if (s->c->steps_json != nullptr) {
    ozni_sema_steps_json(s, o, name);
  }
  if (s->c->set.json) {
    if (s->c->set.api) {
      ozni_str nm = S(s, name);
      ozni_buf_puts(s->outputs->out, s->outputs->out->len > 0 ? ",{\"name\":" : "{\"name\":");
      ozni_buf_json(s->outputs->out, nm.p, nm.len);
      ozni_buf_puts(s->outputs->out, ",\"schedule\":");
    }
    ozni_sema_schedule_json(s, o, s->outputs->out);
    if (s->c->set.api) {
      ozni_buf_puts(s->outputs->out, "}");
    }
    return;
  }
  ozni_sema_schedule_text(s, o, name, s->outputs->out);
}

static void settle_estimates(sema *s) {
  ozni_sema_estimate_stage(s);
  ozni_sema_unknown_times(s);
}

static void eval_entry(sema *s, ozni_index mi, const ozni_def *d) {
  const ozni_module *m = mod_at(s, mi);
  const ozni_node *n = nd(s, m->file, d->node);
  s->mod = mi;
  s->file = m->file;
  s->step_no = 0;
  s->is_entry = ozni_project_is_entry(s->pr, mi, d->node);
  s->entry_run = s->is_entry;
  if (s->decl_ings != nullptr) {
    ozni_table_truncate(s->decl_ings, 0);
  }
  s->entry_file = m->file;
  s->entry_node = d->node;
  s->small_seen = ozni_table_new(s->c->arena, sizeof(ozni_index));
  s->picks = ozni_table_new(s->c->arena, sizeof(pick_range));
  s->scope = ozni_table_new(s->c->arena, sizeof(binding));
  if (s->scope == nullptr) {
    s->c->oom = true;
    return;
  }
  if ((s->outputs->steps || s->outputs->requires) && s->outputs->out != nullptr) {
    ozni_buf_puts(s->outputs->out, n->kind == OZNI_N_Menu ? "menu " : "recipe ");
    ozni_str name = S(s, n->text);
    ozni_buf_put(s->outputs->out, name.p, name.len);
    ozni_buf_puts(s->outputs->out, "\n");
  }
  s->portions = ozni_table_new(s->c->arena, sizeof(food *));
  s->values = ozni_table_new(s->c->arena, sizeof(tracked));
  s->untracked = 0;
  s->reqs = ozni_table_new(s->c->arena, sizeof(ozni_index));
  s->variant_acts = ozni_table_new(s->c->arena, sizeof(act_ref));
  s->wave_names = ozni_table_new(s->c->arena, sizeof(ozni_index));
  s->wave_no = 0;
  s->choice_no = 0;
  s->ir_count = 0;
  s->ir_base = ozni_table_count(s->ir.nodes);
  s->entry_is_recipe = n->kind == OZNI_N_Recipe;
  if (s->stmt_counts != nullptr) {
    ozni_table_truncate(s->stmt_counts, 0);
  }
  if (s->rslots != nullptr) {
    ozni_table_truncate(s->rslots, 0);
    ozni_sema_rslot_add(s, (rslot){RS_SERVINGS, ozni_sema_servings_origin(s, m->file, n), 0, 0, 0, m->file, d->node});
  }
  if (s->wave_names == nullptr) {
    s->c->oom = true;
    return;
  }
  s->last = unknown();
  s->last_node = 0;
  s->broken = false;
  if (s->portions == nullptr || s->reqs == nullptr || s->variant_acts == nullptr) {
    s->c->oom = true;
    return;
  }
  s->servings = (ozni_qty){0};
  s->servings_bad = s->options_servings_bad;
  for (ozni_index c = n->first; c != 0; c = nd(s, m->file, c)->next) {
    const ozni_node *cn = nd(s, m->file, c);
    if (cn->kind == OZNI_N_Param) {
      ozni_sema_eval_param(s, m->file, c);
    }
  }
  ozni_sema_check_diners(s, n);
  for (ozni_index c = n->first; c != 0; c = nd(s, m->file, c)->next) {
    if (nd(s, m->file, c)->kind == OZNI_N_Block) {
      ozni_sema_eval_block(s, c);
    }
  }
  if (n->kind == OZNI_N_Recipe) {
    ozni_sema_check_recipe_output(s, m->file, n, entry_result(s));
  }
  if (n->kind == OZNI_N_Recipe && ozni_sema_record_on(s, m)) {
    ozni_sema_servings_missing(s, m->file, n);
    ozni_sema_check_source_marks(s, m->file, d->node, true);
    ozni_sema_check_supplied_marks(s, m->file, d->node, d->node, false, 0);
    ozni_sema_check_positions(s, m->file, d->node);
    ozni_sema_check_coverage(s, m->file, d->node);
  }
  if (s->is_entry && n->kind == OZNI_N_Recipe) {
    ozni_sema_wrap_plate(s, m->file, d->node);
  }
  settle_estimates(s);
  if (s->outputs->requires && s->outputs->out != nullptr) {
    ozni_sema_put_requirements(s, s->outputs->out);
  }
  if (s->outputs->ir_print && s->outputs->out != nullptr && (s->c->set.entry == nullptr || s->is_entry)) {
    ozni_sema_ir_dump(s, n->text, s->outputs->out);
  }
  if (s->outputs->record_print && s->entry_is_recipe && s->outputs->out != nullptr &&
      (s->c->set.entry == nullptr || s->is_entry)) {
    ozni_sema_record_dump(s, m, n, s->outputs->out);
  }
  if (s->c->record_json != nullptr && s->entry_is_recipe && (s->c->set.entry == nullptr || s->is_entry)) {
    ozni_sema_record_json(s, m, n);
  }
  if (s->c->ir_json != nullptr && (s->c->set.entry == nullptr || s->is_entry)) {
    ozni_sema_ir_json(s, n->text);
  }
  if ((s->c->set.entry == nullptr || s->is_entry) && !s->c->oom) {
    sched_out o;
    bool made = ozni_sema_schedule_entry(s, &o);
    uint32_t start, end;
    name_span(n, S(s, n->text), &start, &end);
    ozni_limit_steps(s->c, (ozni_span){m->file, start, end}, s->trail);
    if (made && s->outputs->schedule && s->outputs->out != nullptr) {
      write_schedule(s, &o, n->text);
    }
  }
  if (s->is_entry && n->kind == OZNI_N_Recipe) {
    ozni_sema_wrap_entry(s, m->file, n);
  }
  if (s->is_entry && n->kind == OZNI_N_Menu && !ozni_sema_has_serve(s, m->file, n)) {
    ozni_sema_no_plating(s, m->file, n);
  }
  if (s->is_entry) {
    ozni_sema_level_assumptions(s, m->file, n);
  }
  settle_estimates(s);
  ozni_sema_finish_entry(s);
  if (s->narration.failed) {
    s->c->oom = true;
  } else if (s->outputs->steps && s->outputs->out != nullptr && s->narration.len > 0) {
    ozni_buf_put(s->outputs->out, s->narration.p, s->narration.len);
  }
  ozni_buf_discard(&s->narration);
  s->narration = (ozni_buf){.a = s->c->allocator};
  s->is_entry = false;
  s->entry_run = false;
}

static bool ir_tables(sema *s) {
  ozni_arena *a = s->c->arena;
  s->ir = (ozni_ir){ozni_table_new(a, sizeof(ozni_ir_node)), ozni_table_new(a, sizeof(ozni_ir_input)),
                    ozni_table_new(a, sizeof(ozni_ir_req)), ozni_table_new(a, sizeof(ozni_ir_variant))};
  s->ir_meta = ozni_table_new(a, sizeof(ir_meta));
  s->ir_args = ozni_table_new(a, sizeof(ir_arg));
  s->choices = ozni_table_new(a, sizeof(choice));
  s->ir_groups = ozni_table_new(a, sizeof(ir_group));
  s->decl_ings = ozni_table_new(a, sizeof(decl_ing));
  s->choice_opts = ozni_table_new(a, sizeof(choice_opt));
  s->wmarks = ozni_table_new(a, sizeof(wmark));
  s->wnodes = ozni_table_new(a, sizeof(wnode));
  s->narration = (ozni_buf){.a = s->c->allocator};
  return s->ir.nodes != nullptr && s->ir.inputs != nullptr && s->ir.reqs != nullptr && s->ir.variants != nullptr &&
         s->ir_meta != nullptr && s->ir_args != nullptr && s->choices != nullptr && s->ir_groups != nullptr &&
         s->decl_ings != nullptr && s->choice_opts != nullptr && s->wmarks != nullptr && s->wnodes != nullptr;
}

bool ozni_sema_std(ozni_project *pr) {
  struct sema_estimates settled = {0};
  struct sema_sched sched = {0};
  struct sema_outputs outputs = {0};
  sema s = {.pr = pr, .c = pr->c, .settled = &settled, .sched = &sched, .outputs = &outputs};
  s.dims = ozni_table_new(pr->c->arena, sizeof(ozni_index));
  s.units = ozni_table_new(pr->c->arena, sizeof(unit_info));
  if (s.dims == nullptr || s.units == nullptr || !ir_tables(&s)) {
    return false;
  }
  ozni_sema_build_units(&s);
  ozni_decl_check(&s, true);
  ozni_estimate_check_sizes(&s, pr, true);
  ozni_buf_discard(&s.narration);
  return !pr->c->oom;
}

bool ozni_sema_run(ozni_project *pr, ozni_sema_out what, ozni_buf *out, ozni_ir *ir) {
  struct sema_estimates settled = {0};
  struct sema_sched sched = {0};
  struct sema_outputs outputs = {.out = out,
                                 .steps = what == OZNI_OUT_STEPS,
                                 .requires = what == OZNI_OUT_REQUIRES,
                                 .ir_print = what == OZNI_OUT_IR,
                                 .schedule = what == OZNI_OUT_SCHEDULE,
                                 .record_print = what == OZNI_OUT_RECORD,
                                 .ir_keep = ir};
  sema s = {.pr = pr, .c = pr->c, .settled = &settled, .sched = &sched, .outputs = &outputs};
  s.dims = ozni_table_new(pr->c->arena, sizeof(ozni_index));
  s.units = ozni_table_new(pr->c->arena, sizeof(unit_info));
  if (s.dims == nullptr || s.units == nullptr) {
    return false;
  }
  s.rslots = ozni_table_new(pr->c->arena, sizeof(rslot));
  s.stmt_counts = ozni_table_new(pr->c->arena, sizeof(stmt_count));
  if (s.rslots == nullptr || s.stmt_counts == nullptr) {
    return false;
  }
  if (!ir_tables(&s)) {
    return false;
  }
  ozni_sema_build_units(&s);
  ozni_sema_check_axes(&s);
  ozni_decl_check(&s, false);
  ozni_sema_check_kitchens(&s);
  ozni_sema_setup_configs(&s);
  if (pr->c->est.on) {
    ozni_estimate_check(pr, false);
    ozni_estimate_check_sizes(&s, pr, false);
  }
  if (!ozni_safety_marks(pr)) {
    return false;
  }
  s.plate_infos = ozni_table_new(pr->c->arena, sizeof(plate_info));
  s.use_limits = ozni_table_new(pr->c->arena, sizeof(use_limit));
  s.assemble_infos = ozni_table_new(pr->c->arena, sizeof(plate_info));
  s.plate_units = ozni_table_new(pr->c->arena, sizeof(plate_unit));
  s.wave_infos = ozni_table_new(pr->c->arena, sizeof(wave_info));
  s.vessel_used = ozni_table_new(pr->c->arena, sizeof(uint32_t));
  if (s.plate_infos == nullptr || s.use_limits == nullptr || s.plate_units == nullptr || s.wave_infos == nullptr || s.vessel_used == nullptr ||
      s.assemble_infos == nullptr) {
    return false;
  }
  ozni_table *reached = pr->c->set.entry != nullptr ? ozni_sema_entry_reached(&s) : nullptr;
  for (ozni_index mi = 0; mi < ozni_table_count(pr->modules) && !pr->c->oom; mi++) {
    const ozni_module *m = mod_at(&s, mi);
    if (m->is_std) {
      continue;
    }
    for (ozni_index d = 0; d < ozni_table_count(m->defs); d++) {
      const ozni_def *e = ozni_table_get(m->defs, d);
      ozni_node_kind k = nd(&s, m->file, e->node)->kind;
      bool entry = reached == nullptr || ozni_project_is_entry(pr, mi, e->node);
      bool alone =
          entry || (ozni_sema_entry_listed(reached, m->file, e->node) && ozni_sema_stands_alone(&s, m->file, e->node));
      if ((k == OZNI_N_Recipe || k == OZNI_N_Menu) && alone) {
        eval_entry(&s, mi, e);
      }
    }
  }
  if (outputs.ir_keep != nullptr) {
    *outputs.ir_keep = s.ir;
  }
  ozni_buf_discard(&s.narration);
  pr->c->level = s.level;
  ozni_sema_report_once(pr->c);
  return !pr->c->oom;
}
