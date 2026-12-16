/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include <string.h>

#include "defcheck.h"
#include "estimate.h"
#include "lang.h"
#include "text.h"

#define OZNI_LANG(name, kind, owner, use) [[maybe_unused]] static const char *const ITEM_##name = #name;
#include "estimate_items.def"
#undef OZNI_LANG

typedef enum est_sort : uint8_t { EST_SORT_HEATING, EST_SORT_QUANTITY } est_sort;

typedef struct est_row {
  const char *owner;
  const char *name;
  est_sort sort;
  const char *type;
  const char *inside;
} est_row;

static const est_row est_rows[] = {
#define OZNI_FIELD(owner, name, sort, type, inside) {owner, name, EST_SORT_##sort, type, inside},
#include "estimate_fields.def"
#undef OZNI_FIELD
};

typedef struct est_check {
  checker k;
  decl_ref levels;
  ozni_str ingredient;
  bool known;
  bool bad;
} est_check;

static const ozni_node *own(const est_check *e, ozni_index i) { return ozni_project_node(e->k.pr, e->k.file, i); }

static ozni_str text(const est_check *e, ozni_index id) { return ozni_intern_get(e->k.pr->c->names, id); }

static ozni_str word(const char *z) { return (ozni_str){z, (uint32_t)strlen(z)}; }

static bool is(ozni_str s, const char *z) { return s.len == strlen(z) && memcmp(s.p, z, s.len) == 0; }

static ozni_str source_text(const est_check *e, const ozni_node *v) {
  const ozni_source *src = &e->k.pr->c->srcs[e->k.file];
  return (ozni_str){src->text + v->span.start, v->span.end - v->span.start};
}

static const est_row *row_of(const char *owner, ozni_str name) {
  for (size_t i = 0; i < sizeof est_rows / sizeof est_rows[0]; i++) {
    if (ozni_strcmp(est_rows[i].owner, owner) == 0 && is(name, est_rows[i].name)) {
      return &est_rows[i];
    }
  }
  return nullptr;
}

static void report(est_check *e, ozni_diag_id id, uint32_t start, uint32_t end, const ozni_str *args, uint16_t nargs) {
  e->bad = true;
  if (!ozni_diag_add(e->k.pr->c, id, (ozni_span){e->k.file, start, end}, 0, args, nargs)) {
    e->k.pr->c->oom = true;
  }
}

static void unknown(est_check *e, const char *owner, const ozni_node *at, ozni_str name) {
  ozni_str args[2] = {word(owner), name};
  report(e, OZNI_D_EST_unknownEstimatesField, at->span.start, at->span.start + name.len, args, 2);
}

static void mistyped(est_check *e, ozni_str field, const char *want, ozni_str got, const ozni_node *at, uint32_t end) {
  ozni_str args[3] = {field, word(want), got};
  report(e, OZNI_D_EST_estimatesFieldType, at->span.start, end, args, 3);
}

static ozni_str name_of(const est_check *e, const ozni_node *n) {
  return n->kind == OZNI_N_Uses      ? word("uses")
         : n->kind == OZNI_N_Takes   ? word("takes")
         : n->kind == OZNI_N_Variant ? word("variant")
         : n->kind == OZNI_N_Steps   ? word("steps")
                                     : text(e, n->text);
}

static bool member(const ozni_node *n) {
  return n->kind == OZNI_N_Field || n->kind == OZNI_N_Section || n->kind == OZNI_N_Marker || n->kind == OZNI_N_Uses ||
         n->kind == OZNI_N_Takes || n->kind == OZNI_N_Variant || n->kind == OZNI_N_Steps;
}

static bool cut_size(const ozni_qty *q, const ozni_dimvec *length) {
  return q->known && memcmp(q->d.e, length->e, sizeof length->e) == 0 && ozni_rat_cmp(q->v.lo, ozni_rat_int(0)) > 0 &&
         ozni_rat_cmp(q->v.lo, q->v.hi) <= 0;
}

static bool zero_amount(ozni_str amount) {
  for (uint32_t i = 0; i < amount.len && amount.p[i] != '/' && !(amount.p[i] == '.' && i + 1 < amount.len &&
                                                               amount.p[i + 1] == '.');
       i++) {
    if (amount.p[i] >= '1' && amount.p[i] <= '9') {
      return false;
    }
  }
  return true;
}

static bool not_positive(const est_check *e, const ozni_node *v) {
  if (v->kind != OZNI_N_Quantity) {
    return false;
  }
  for (ozni_index c = v->first; c != 0; c = own(e, c)->next) {
    if (own(e, c)->kind == OZNI_N_QtyPart && !zero_amount(text(e, own(e, c)->text))) {
      return false;
    }
  }
  return true;
}

static void value(est_check *e, const char *type, ozni_index field) {
  ozni_str name = text(e, own(e, field)->text);
  for (ozni_index c = own(e, field)->first; c != 0; c = own(e, c)->next) {
    const ozni_node *v = own(e, c);
    if (v->kind == OZNI_N_Annotation) {
      continue;
    }
    ozni_buf b = {.a = e->k.pr->c->allocator};
    ozni_str got;
    if (ozni_defcheck_quantity(&e->k, type, c, true, &b, &got) != OZNI_FAULT_NONE) {
      mistyped(e, name, type, got, v, v->span.end);
    } else if (not_positive(e, v)) {
      ozni_str args[2] = {name, source_text(e, v)};
      report(e, OZNI_D_EST_estimatesValueRange, v->span.start, v->span.end, args, 2);
    }
    ozni_buf_discard(&b);
  }
}

static ozni_index value_of(const est_check *e, ozni_index holder) {
  ozni_index c = own(e, holder)->first;
  while (c != 0 && own(e, c)->kind == OZNI_N_Annotation) {
    c = own(e, c)->next;
  }
  return c;
}


static void fields(est_check *e, ozni_index holder, const char *owner, bool stages);

static const char *const model_fields[] = {"heatUp", "at", "soften"};

static void model(est_check *e, const ozni_node *method, ozni_str name) {
  size_t missing = 3, written = 0;
  for (size_t i = 0; i < 3; i++) {
    bool found = false;
    for (ozni_index c = method->first; c != 0 && !found; c = own(e, c)->next) {
      const ozni_node *n = own(e, c);
      found = (n->kind == OZNI_N_Field || n->kind == OZNI_N_Section) && is(text(e, n->text), model_fields[i]);
    }
    written += found;
    missing = !found && missing == 3 ? i : missing;
  }
  if (written > 0 && written < 3) {
    ozni_str args[3] = {e->ingredient, name, word(model_fields[missing])};
    report(e, OZNI_D_EST_incompleteModel, method->span.start, method->span.start + name.len, args, 3);
  }
}

static void heating(est_check *e, ozni_index at, const char *owner) {
  for (ozni_index c = own(e, at)->first; c != 0; c = own(e, c)->next) {
    const ozni_node *n = own(e, c);
    if (!member(n)) {
      continue;
    }
    ozni_str name = name_of(e, n);
    if (n->kind != OZNI_N_Section) {
      unknown(e, owner, n, name);
      continue;
    }
    decl_ref named;
    if (!ozni_defcheck_find_decl(&e->k, e->k.mod, n->text, &named) ||
        ozni_project_node(e->k.pr, named.file, named.node)->kind != OZNI_N_Action) {
      report(e, OZNI_D_EST_unknownEstimatesMethod, n->span.start, n->span.start + name.len, &name, 1);
    } else {
      model(e, n, name);
    }
    fields(e, c, owner, true);
  }
}

static void fields(est_check *e, ozni_index holder, const char *owner, bool stages) {
  for (ozni_index c = own(e, holder)->first; c != 0; c = own(e, c)->next) {
    const ozni_node *n = own(e, c);
    if (!member(n)) {
      continue;
    }
    ozni_str name = name_of(e, n);
    const est_row *row = n->kind == OZNI_N_Field || n->kind == OZNI_N_Section ? row_of(owner, name) : nullptr;
    bool stage = row == nullptr && n->kind == OZNI_N_Field && stages && e->known &&
                 ozni_defcheck_axis_has(&e->k, e->levels, n->text);
    if (stage) {
      value(e, LANG(Time), c);
    } else if (row == nullptr) {
      unknown(e, owner, n, name);
    } else if (n->kind == OZNI_N_Field && row->sort == EST_SORT_HEATING) {
      const ozni_node *v = own(e, n->first);
      mistyped(e, name, row->type, word(ozni_defcheck_sort_word(v->kind)), v, v->span.end);
    } else if (n->kind == OZNI_N_Field) {
      value(e, row->type, c);
    } else if (row->sort != EST_SORT_HEATING) {
      mistyped(e, name, row->type, word("Section"), n, n->span.start + name.len);
    } else {
      heating(e, c, row->inside);
    }
  }
}

static void mark_unusable(const ozni_project *pr, ozni_index file, ozni_index node) {
  for (ozni_index k = 0; pr->sections != nullptr && k < ozni_table_count(pr->sections); k++) {
    ozni_estimates_section *s = ozni_table_at(pr->sections, k);
    if (s->file == file && s->node == node) {
      s->unusable = true;
    }
  }
}

static void sections(est_check *e, ozni_index holder) {
  for (ozni_index c = own(e, holder)->first; c != 0; c = own(e, c)->next) {
    const ozni_node *n = own(e, c);
    if (n->kind != OZNI_N_Section || !is(text(e, n->text), "estimates")) {
      continue;
    }
    e->bad = false;
    fields(e, c, "ingredient.estimates", false);
    if (e->bad) {
      mark_unusable(e->k.pr, e->k.file, c);
    }
  }
}

static void report_section(ozni_project *pr, ozni_diag_id id, const ozni_estimates_section *s, const ozni_str *args,
                           uint16_t nargs) {
  const ozni_node *n = ozni_project_node(pr, s->file, s->holder);
  if (!ozni_diag_add(pr->c, id, (ozni_span){s->file, n->span.start, n->span.end}, 0, args, nargs)) {
    pr->c->oom = true;
  }
}

static void origins(ozni_project *pr) {
  for (ozni_index k = 0; pr->sections != nullptr && k < ozni_table_count(pr->sections); k++) {
    const ozni_estimates_section *s = ozni_table_get(pr->sections, k);
    for (ozni_index j = 0; j < k; j++) {
      const ozni_estimates_section *e = ozni_table_get(pr->sections, j);
      if (e->target_file != s->target_file || e->target_node != s->target_node) {
        continue;
      }
      ozni_str name = ozni_intern_get(pr->c->names, s->name);
      if (e->packaged == s->packaged) {
        report_section(pr, OZNI_D_EST_duplicateEstimates, s, &name, 1);
        for (ozni_index i = 0; i < ozni_table_count(pr->sections); i++) {
          ozni_estimates_section *t = ozni_table_at(pr->sections, i);
          t->unusable = t->unusable || (t->target_file == s->target_file && t->target_node == s->target_node);
        }
      } else {
        const ozni_estimates_section *own = s->packaged ? e : s, *packaged = s->packaged ? s : e;
        ozni_str args[2] = {name, ozni_intern_get(pr->c->names, ozni_project_module(pr, packaged->mod)->name)};
        report_section(pr, OZNI_D_EST_estimatesOverride, own, args, 2);
      }
      break;
    }
  }
}

static void package_override(est_check *e, const ozni_node *n) {
  ozni_project *pr = e->k.pr;
  for (ozni_index em = pr->estimates_from; em != UINT32_MAX && em < pr->estimates_to; em++) {
    const ozni_module *pm = ozni_project_module(pr, em);
    for (ozni_index d = ozni_project_node(pr, pm->file, pm->root)->first; d != 0;
         d = ozni_project_node(pr, pm->file, d)->next) {
      const ozni_node *pn = ozni_project_node(pr, pm->file, d);
      if (pn->text == n->text && pn->kind != OZNI_N_Extend) {
        ozni_str args[2] = {text(e, n->text), ozni_intern_get(pr->c->names, pm->name)};
        report(e, OZNI_D_EST_estimatesOverride, n->span.start, n->span.end, args, 2);
        return;
      }
    }
  }
}

void ozni_estimate_check(ozni_project *pr, bool bundled) {
  for (ozni_index mi = 0; mi < ozni_table_count(pr->modules) && !pr->c->oom; mi++) {
    const ozni_module *m = ozni_project_module(pr, mi);
    if (m->is_std != bundled) {
      continue;
    }
    est_check e = {.k = {.pr = pr, .mod = mi, .file = m->file}};
    e.known = ozni_defcheck_find_decl(&e.k, mi, ozni_defcheck_intern(&e.k, LANG(doneness)), &e.levels) &&
              ozni_project_node(pr, e.levels.file, e.levels.node)->kind == OZNI_N_Axis;
    for (ozni_index d = own(&e, m->root)->first; d != 0 && !pr->c->oom; d = own(&e, d)->next) {
      const ozni_node *n = own(&e, d);
      if (!bundled && n->kind != OZNI_N_Extend && n->text != 0) {
        package_override(&e, n);
      }
      if (n->kind == OZNI_N_Ingredient || (n->kind == OZNI_N_Extend && n->text2 != 0)) {
        e.ingredient = text(&e, n->text);
        sections(&e, d);
      } else if (n->kind != OZNI_N_Property && n->text != 0 && is(text(&e, n->text), ITEM_nominalCutSize)) {
        ozni_str args[2] = {text(&e, n->text), word("none")};
        report(&e, OZNI_D_EST_cutSizeKey, n->span.start, n->span.start + args[0].len, args, 2);
      }
    }
  }
  origins(pr);
}

static bool cut_style(struct sema *s, ozni_index key) {
  ozni_index ef, en;
  if (!ozni_sema_find(s, ITEM_CutStyle, &ef, &en)) {
    return false;
  }
  return ozni_sema_enum_has(s, ef, en, key);
}

static void sizes_of(struct sema *s, est_check *e, ozni_index property, const ozni_dimvec *length) {
  ozni_index record = value_of(e, property);
  if (record == 0) {
    return;
  }
  if (own(e, record)->kind != OZNI_N_Record) {
    ozni_str args[2] = {word(ITEM_nominalCutSize), source_text(e, own(e, record))};
    report(e, OZNI_D_EST_cutSizeValue, own(e, record)->span.start, own(e, record)->span.end, args, 2);
    return;
  }
  for (ozni_index c = own(e, record)->first; c != 0; c = own(e, c)->next) {
    const ozni_node *cn = own(e, c);
    ozni_index v = cn->kind == OZNI_N_Entry ? value_of(e, c) : 0;
    if (v == 0) {
      continue;
    }
    ozni_str key = text(e, cn->text);
    uint32_t key_end = cn->span.start + key.len;
    ozni_index later = 0;
    for (ozni_index d = cn->next; d != 0; d = own(e, d)->next) {
      later = own(e, d)->kind == OZNI_N_Entry && own(e, d)->text == cn->text ? d : later;
    }
    if (later != 0 && value_of(e, later) != 0) {
      ozni_str args[2] = {key, source_text(e, own(e, value_of(e, later)))};
      report(e, OZNI_D_EST_cutSizeKey, cn->span.start, key_end, args, 2);
      continue;
    }
    if (!cut_style(s, cn->text)) {
      ozni_str args[2] = {key, word("none")};
      report(e, OZNI_D_EST_cutSizeKey, cn->span.start, key_end, args, 2);
      continue;
    }
    ozni_qty q;
    if (!ozni_sema_quantity(s, e->k.file, c, &q) || !cut_size(&q, length)) {
      ozni_str args[2] = {key, source_text(e, own(e, v))};
      report(e, OZNI_D_EST_cutSizeValue, own(e, v)->span.start, own(e, v)->span.end, args, 2);
    }
  }
}

static void reversed_in(struct sema *s, est_check *e, ozni_index section, uint32_t depth) {
  for (ozni_index c = own(e, section)->first; c != 0 && depth < 8; c = own(e, c)->next) {
    const ozni_node *cn = own(e, c);
    if (cn->kind == OZNI_N_Section) {
      reversed_in(s, e, c, depth + 1);
    } else if (cn->kind == OZNI_N_Field && value_of(e, c) != 0 && own(e, value_of(e, c))->kind != OZNI_N_Range &&
               ozni_sema_reversed(s, e->k.file, c)) {
      const ozni_node *v = own(e, value_of(e, c));
      ozni_str args[2] = {text(e, cn->text), source_text(e, v)};
      report(e, OZNI_D_EST_reversedData, v->span.start, v->span.end, args, 2);
    }
  }
}

static bool heat_value(ozni_str key) {
  return is(key, LANG_OF(Heat, low)) || is(key, LANG_OF(Heat, medium)) || is(key, LANG_OF(Heat, high));
}

static void property_value(struct sema *s, est_check *e, ozni_index holder, ozni_str key, const char *over,
                           const char *under, const ozni_dimvec *want) {
  const ozni_node *v = own(e, value_of(e, holder));
  ozni_qty q;
  ozni_est_fault fault = ozni_estimate_value(s, e->k.file, holder, want, &q);
  if (fault == OZNI_EST_FAULT_KIND) {
    ozni_buf type = {.a = e->k.pr->c->allocator}, b = {.a = e->k.pr->c->allocator};
    ozni_buf_puts(&type, over);
    if (under != nullptr) {
      ozni_buf_puts(&type, "/");
      ozni_buf_puts(&type, under);
    }
    ozni_buf_put(&type, "", 1);
    ozni_str got = word(ozni_defcheck_sort_word(v->kind));
    if (!type.failed) {
      ozni_defcheck_quantity(&e->k, type.p, value_of(e, holder), true, &b, &got);
      mistyped(e, key, type.p, got, v, v->span.end);
    } else {
      e->k.pr->c->oom = true;
    }
    ozni_buf_discard(&b);
    ozni_buf_discard(&type);
  } else if (fault != OZNI_EST_FAULT_NONE) {
    ozni_str args[2] = {key, source_text(e, v)};
    report(e, fault == OZNI_EST_FAULT_RANGE ? OZNI_D_EST_estimatesValueRange : OZNI_D_EST_reversedData, v->span.start,
           v->span.end, args, 2);
  }
}

static void rates_of(struct sema *s, est_check *e, ozni_index property, const char *name, const char *over,
                     const char *under) {
  ozni_index record = value_of(e, property);
  ozni_dimvec rate;
  if (record == 0 || !ozni_sema_dims(s, over, under, &rate)) {
    return;
  }
  const ozni_node *rn = own(e, record);
  if (rn->kind != OZNI_N_Record) {
    mistyped(e, word(name), "Record", word(ozni_defcheck_sort_word(rn->kind)), rn, rn->span.end);
    return;
  }
  for (ozni_index c = rn->first; c != 0; c = own(e, c)->next) {
    const ozni_node *cn = own(e, c);
    if (cn->kind != OZNI_N_Entry || value_of(e, c) == 0) {
      continue;
    }
    ozni_str key = text(e, cn->text);
    bool again = false;
    for (ozni_index d = rn->first; d != c && !again; d = own(e, d)->next) {
      again = own(e, d)->kind == OZNI_N_Entry && own(e, d)->text == cn->text;
    }
    if (again || !heat_value(key)) {
      ozni_str args[2] = {word(name), key};
      report(e, OZNI_D_EST_unknownEstimatesField, cn->span.start, cn->span.start + key.len, args, 2);
      continue;
    }
    property_value(s, e, c, key, over, under, &rate);
  }
}

static void limit_of(struct sema *s, est_check *e, ozni_index property) {
  ozni_dimvec time;
  if (value_of(e, property) != 0 && ozni_sema_dims(s, LANG(Time), nullptr, &time)) {
    property_value(s, e, property, word(ITEM_waitLimit), LANG(Time), nullptr, &time);
  }
}

void ozni_estimate_check_sizes(struct sema *s, ozni_project *pr, bool bundled) {
  ozni_dimvec length;
  if (!ozni_sema_length(s, &length)) {
    return;
  }
  for (ozni_index mi = 0; mi < ozni_table_count(pr->modules) && !pr->c->oom; mi++) {
    const ozni_module *m = ozni_project_module(pr, mi);
    if (m->is_std != bundled) {
      continue;
    }
    est_check e = {.k = {.pr = pr, .mod = mi, .file = m->file}};
    for (ozni_index d = own(&e, m->root)->first; d != 0 && !pr->c->oom; d = own(&e, d)->next) {
      const ozni_node *n = own(&e, d);
      if (n->kind == OZNI_N_Property && is(text(&e, n->text), ITEM_nominalCutSize)) {
        sizes_of(s, &e, d, &length);
      } else if (n->kind == OZNI_N_Property && is(text(&e, n->text), ITEM_riseTime)) {
        rates_of(s, &e, d, ITEM_riseTime, LANG(Time), LANG(Volume));
      } else if (n->kind == OZNI_N_Property && is(text(&e, n->text), ITEM_evaporationRate)) {
        rates_of(s, &e, d, ITEM_evaporationRate, LANG(Volume), LANG(Time));
      } else if (n->kind == OZNI_N_Property && is(text(&e, n->text), ITEM_waitLimit)) {
        limit_of(s, &e, d);
      }
      for (ozni_index c = n->kind == OZNI_N_Ingredient || n->kind == OZNI_N_Extend ? n->first : 0; c != 0;
           c = own(&e, c)->next) {
        if (own(&e, c)->kind == OZNI_N_Section && is(text(&e, own(&e, c)->text), "estimates")) {
          reversed_in(s, &e, c, 0);
        }
      }
    }
  }
}
