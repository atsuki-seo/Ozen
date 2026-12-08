/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include <string.h>

#include "defcheck.h"
#include "estimate.h"
#include "lang.h"
#include "text.h"

#define OZNI_LANG(name, kind, owner, use) [[maybe_unused]] static const char *const ITEM_##name = #name;
#include "estimate_items.def"
#undef OZNI_LANG

typedef enum est_sort : uint8_t { EST_SORT_HEATING, EST_SORT_VALUE, EST_SORT_QUANTITY } est_sort;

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

static void value(est_check *e, est_sort sort, const char *type, ozni_index field) {
  ozni_str name = text(e, own(e, field)->text);
  for (ozni_index c = own(e, field)->first; c != 0; c = own(e, c)->next) {
    const ozni_node *v = own(e, c);
    if (v->kind == OZNI_N_Annotation) {
      continue;
    }
    ozni_buf b = {.a = e->k.pr->c->allocator};
    ozni_str got;
    ozni_value_fault fault = sort == EST_SORT_QUANTITY ? ozni_defcheck_quantity(&e->k, type, c, true, &b, &got)
                                                       : ozni_defcheck_one_of(&e->k, type, c, &got);
    if (fault != OZNI_FAULT_NONE) {
      mistyped(e, name, type, got, v, v->span.end);
    } else if (sort == EST_SORT_QUANTITY && not_positive(e, v)) {
      ozni_str args[2] = {name, source_text(e, v)};
      report(e, OZNI_D_EST_estimatesValueRange, v->span.start, v->span.end, args, 2);
    }
    ozni_buf_discard(&b);
  }
}

static void cut_size(est_check *e, ozni_str style, ozni_index value) {
  const ozni_node *v = own(e, value);
  ozni_buf b = {.a = e->k.pr->c->allocator};
  ozni_str got;
  if (v->kind != OZNI_N_Quantity || ozni_defcheck_quantity(&e->k, "Length", value, false, &b, &got) != OZNI_FAULT_NONE ||
      not_positive(e, v)) {
    ozni_str args[2] = {style, source_text(e, v)};
    report(e, OZNI_D_EST_cutSizeValue, v->span.start, v->span.end, args, 2);
  }
  ozni_buf_discard(&b);
}

static ozni_index value_of(const est_check *e, ozni_index holder) {
  ozni_index c = own(e, holder)->first;
  while (c != 0 && own(e, c)->kind == OZNI_N_Annotation) {
    c = own(e, c)->next;
  }
  return c;
}

static void cut_sizes(est_check *e, ozni_index property) {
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
    ozni_index v = own(e, c)->kind == OZNI_N_Entry ? value_of(e, c) : 0;
    if (v != 0) {
      cut_size(e, text(e, own(e, c)->text), v);
    }
  }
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
      value(e, EST_SORT_QUANTITY, LANG(Time), c);
    } else if (row == nullptr) {
      unknown(e, owner, n, name);
    } else if (n->kind == OZNI_N_Field && row->sort == EST_SORT_HEATING) {
      const ozni_node *v = own(e, n->first);
      mistyped(e, name, row->type, word(ozni_defcheck_sort_word(v->kind)), v, v->span.end);
    } else if (n->kind == OZNI_N_Field) {
      value(e, row->sort, row->type, c);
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
      if (n->kind == OZNI_N_Ingredient || (n->kind == OZNI_N_Extend && n->text2 != 0)) {
        e.ingredient = text(&e, n->text);
        sections(&e, d);
      } else if (n->kind == OZNI_N_Property && is(text(&e, n->text), ITEM_nominalCutSize)) {
        cut_sizes(&e, d);
      }
    }
  }
  origins(pr);
}
