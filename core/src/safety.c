/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include "safety.h"

#include <string.h>

constexpr ozni_index NONE = UINT32_MAX;

typedef struct mark {
  ozni_index file;
  ozni_index decl;
  ozni_safety_cause cause;
} mark;

struct ozni_safety_table {
  ozni_table *marks;
};

static const ozni_node *node(const ozni_project *pr, ozni_index file, ozni_index i) {
  return ozni_project_node(pr, file, i);
}

static bool material_kind(ozni_node_kind k) {
  return k == OZNI_N_Ingredient || k == OZNI_N_Alias || k == OZNI_N_Trait || k == OZNI_N_Kind || k == OZNI_N_Dirt ||
         k == OZNI_N_Rule;
}

static bool holds(ozni_span outer, ozni_span inner) {
  return outer.file == inner.file && inner.start >= outer.start && inner.end <= outer.end;
}

static bool estimates_part(const ozni_node *n, const ozni_ctx *c) {
  if (n->kind != OZNI_N_Section && n->kind != OZNI_N_Field) {
    return false;
  }
  ozni_str name = ozni_intern_get(c->names, n->text);
  return name.len == 9 && memcmp(name.p, "estimates", 9) == 0;
}

static bool in_estimates(const ozni_project *pr, ozni_index file, ozni_index at, ozni_span span, uint32_t depth) {
  for (ozni_index c = node(pr, file, at)->first; c != 0 && depth < 64; c = node(pr, file, c)->next) {
    const ozni_node *cn = node(pr, file, c);
    if (holds(cn->span, span)) {
      return estimates_part(cn, pr->c) || in_estimates(pr, file, c, span, depth + 1);
    }
  }
  return false;
}

static uint8_t load_class(const ozni_project *pr, ozni_index file) {
  for (ozni_index i = 0; i < ozni_table_count(pr->modules); i++) {
    const ozni_module *m = ozni_project_module(pr, i);
    if (m->file == file) {
      return m->is_std ? 2 : m->pkg == NONE || m->pkg == pr->root_pkg ? 0 : 1;
    }
  }
  return 3;
}

bool ozni_safety_before(const ozni_project *pr, const ozni_safety_cause *a, const ozni_safety_cause *b) {
  if (a->span.file != b->span.file) {
    uint8_t ca = load_class(pr, a->span.file), cb = load_class(pr, b->span.file);
    return ca != cb ? ca < cb : a->span.file < b->span.file;
  }
  return a->span.start != b->span.start ? a->span.start < b->span.start : a->span.end < b->span.end;
}

static bool mark_decl(ozni_project *pr, ozni_index file, ozni_index decl, ozni_safety_cause cause) {
  ozni_table *marks = pr->safety->marks;
  for (ozni_index i = 0; i < ozni_table_count(marks); i++) {
    mark *m = ozni_table_at(marks, i);
    if (m->file == file && m->decl == decl) {
      if (ozni_safety_before(pr, &cause, &m->cause)) {
        m->cause = cause;
      }
      return true;
    }
  }
  return ozni_table_push(marks, &(mark){file, decl, cause}, nullptr);
}

static bool marks_material(const ozni_diag *d) {
  return ozni_diag_default_severity(d->id) == OZNI_SEV_ERROR && ozni_diag_layer(d->id) == OZNI_LAYER_CHECK &&
         memcmp(ozni_diag_code(d->id), "SAF", 3) != 0;
}

static bool mark_one(ozni_project *pr, const ozni_diag *d) {
  ozni_safety_cause cause = {d->id, d->span};
  for (ozni_index mi = 0; mi < ozni_table_count(pr->modules); mi++) {
    const ozni_module *m = ozni_project_module(pr, mi);
    if (m->file != d->span.file || ozni_project_packaged(pr, mi)) {
      continue;
    }
    ozni_str dup = d->id == OZNI_D_NAM_duplicateDefinition && d->nargs == 1 ? ozni_diag_arg(pr->c, d, 0)
                                                                              : (ozni_str){nullptr, 0};
    for (ozni_index i = 0; i < ozni_table_count(m->defs); i++) {
      const ozni_def *def = ozni_table_get(m->defs, i);
      const ozni_node *n = node(pr, m->file, def->node);
      if (!material_kind(n->kind)) {
        continue;
      }
      ozni_str name = ozni_intern_get(pr->c->names, def->name);
      bool named = dup.p != nullptr && name.len == dup.len && memcmp(name.p, dup.p, dup.len) == 0;
      bool inside = holds(n->span, d->span) && !in_estimates(pr, m->file, def->node, d->span, 0);
      if ((named || inside) && !mark_decl(pr, m->file, def->node, cause)) {
        return false;
      }
    }
  }
  return true;
}

bool ozni_safety_marks(ozni_project *pr) {
  if (pr->safety == nullptr) {
    pr->safety = ozni_arena_alloc(pr->c->arena, sizeof *pr->safety);
    if (pr->safety == nullptr) {
      return false;
    }
    pr->safety->marks = ozni_table_new(pr->c->arena, sizeof(mark));
    if (pr->safety->marks == nullptr) {
      return false;
    }
  }
  ozni_table_truncate(pr->safety->marks, 0);
  for (ozni_index i = 0; i < ozni_table_count(pr->c->diags); i++) {
    const ozni_diag *d = ozni_table_get(pr->c->diags, i);
    if (marks_material(d) && !mark_one(pr, d)) {
      return false;
    }
  }
  return true;
}

size_t ozni_safety_count(const ozni_project *pr) {
  return pr->safety != nullptr ? ozni_table_count(pr->safety->marks) : 0;
}

bool ozni_safety_broken(const ozni_project *pr, ozni_index file, ozni_index decl, ozni_safety_cause *cause) {
  for (ozni_index i = 0; i < ozni_safety_count(pr); i++) {
    const mark *m = ozni_table_get(pr->safety->marks, i);
    if (m->file == file && m->decl == decl) {
      *cause = m->cause;
      return true;
    }
  }
  return false;
}

bool ozni_safety_cause_except(const ozni_project *pr, ozni_span within, ozni_safety_skip skip, const void *ctx,
                              ozni_safety_cause *cause) {
  bool found = false;
  for (ozni_index i = 0; i < ozni_table_count(pr->c->diags); i++) {
    const ozni_diag *d = ozni_table_get(pr->c->diags, i);
    ozni_safety_cause here = {d->id, d->span};
    if (marks_material(d) && holds(within, d->span) && (skip == nullptr || !skip(ctx, d->span)) &&
        (!found || ozni_safety_before(pr, &here, cause))) {
      *cause = here;
      found = true;
    }
  }
  return found;
}

bool ozni_safety_cause_in(const ozni_project *pr, ozni_span within, ozni_safety_cause *cause) {
  return ozni_safety_cause_except(pr, within, nullptr, nullptr, cause);
}
