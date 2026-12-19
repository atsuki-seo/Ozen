/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include <string.h>

#include "keys.h"
#include "lang.h"
#include "resolve.h"
#include "text.h"

constexpr ozni_index NONE = UINT32_MAX;

typedef struct note {
  ozni_index file;
  uint32_t start;
  uint32_t end;
  uint8_t level;
  ozni_index sel;
  ozni_index node;
  bool used;
  bool fixed;
} note;

typedef struct member {
  ozni_index group;
  ozni_index name;
  ozni_span at;
  bool checked;
} member;

typedef struct check {
  ozni_index name;
  ozni_index code;
} check;

typedef struct levels {
  ozni_project *pr;
  ozni_ctx *c;
  ozni_table *groups;
  ozni_table *notes;
  ozni_table *checks;
} levels;

static ozni_str text_of(const ozni_ctx *c, ozni_index i) { return ozni_intern_get(c->names, i); }

static const ozni_node *nd(const levels *l, ozni_index file, ozni_index i) {
  return ozni_project_node(l->pr, file, i);
}

static bool same(ozni_str a, const char *b) {
  size_t n = strlen(b);
  return n == a.len && ozni_strncmp(a.p, b, n) == 0;
}

static bool str_equal(ozni_str a, ozni_str b) { return a.len == b.len && ozni_strncmp(a.p, b.p, a.len) == 0; }

static ozni_str diag_name(const levels *l, const ozni_diag *d) {
  if (d->name_text != 0) {
    return text_of(l->c, d->name_text - 1);
  }
  const char *n = ozni_diag_name(d->id);
  return (ozni_str){n, (uint32_t)strlen(n)};
}

static ozni_str diag_code(const levels *l, const ozni_diag *d) {
  if (d->code_text != 0) {
    ozni_str code = text_of(l->c, d->code_text - 1);
    const char *colon = ozni_memchr(code.p, ':', code.len);
    if (colon != nullptr) {
      return (ozni_str){colon + 1, (uint32_t)(code.len - (size_t)(colon + 1 - code.p))};
    }
    return code;
  }
  const char *n = ozni_diag_code(d->id);
  return (ozni_str){n, (uint32_t)strlen(n)};
}

static bool fixed_code(ozni_str code) {
  static const char *const rows[] = {
#define OZNI_DIAG_FIXED(code, reason) #code,
#define OZNI_DIAG_FIXED_CATEGORY(category, reason) #category,
#include "diag_fixed.def"
#undef OZNI_DIAG_FIXED_CATEGORY
#undef OZNI_DIAG_FIXED
  };
  for (size_t k = 0; k < sizeof rows / sizeof rows[0]; k++) {
    size_t n = strlen(rows[k]);
    if (same(code, rows[k]) || (n == 3 && code.len >= 3 && ozni_strncmp(code.p, rows[k], 3) == 0)) {
      return true;
    }
  }
  return false;
}

static bool is_category(ozni_str s) {
  if (s.len != 3) {
    return false;
  }
  for (uint32_t k = 0; k < 3; k++) {
    if (s.p[k] < 'A' || s.p[k] > 'Z') {
      return false;
    }
  }
  return true;
}

static bool known(const levels *l, ozni_str sel) {
  for (int id = 0; id < OZNI_D_COUNT; id++) {
    if (ozni_diag_retired((ozni_diag_id)id)) {
      continue;
    }
    if (same(sel, ozni_diag_name((ozni_diag_id)id)) ||
        (is_category(sel) && ozni_strncmp(ozni_diag_code((ozni_diag_id)id), sel.p, 3) == 0)) {
      return true;
    }
  }
  for (ozni_index k = 0; k < ozni_table_count(l->groups); k++) {
    if (str_equal(text_of(l->c, ((const member *)ozni_table_get(l->groups, k))->group), sel)) {
      return true;
    }
  }
  for (ozni_index k = 0; k < ozni_table_count(l->checks); k++) {
    const check *e = ozni_table_get(l->checks, k);
    ozni_str code = e->code != 0 ? text_of(l->c, e->code) : (ozni_str){"", 0};
    if (str_equal(text_of(l->c, e->name), sel) ||
        (is_category(sel) && code.len >= 3 && ozni_strncmp(code.p, sel.p, 3) == 0)) {
      return true;
    }
  }
  return false;
}

static bool matches_within(const levels *l, ozni_str sel, const ozni_diag *d, uint32_t depth) {
  ozni_str code = diag_code(l, d);
  uint32_t at = ozni_diag_code_start(code.p, code.len);
  code = (ozni_str){code.p + at, code.len - at};
  if (str_equal(sel, diag_name(l, d)) ||
      (is_category(sel) && code.len >= 3 && ozni_strncmp(code.p, sel.p, 3) == 0)) {
    return true;
  }
  for (ozni_index k = 0; depth < 8 && k < ozni_table_count(l->groups); k++) {
    const member *m = ozni_table_get(l->groups, k);
    if (str_equal(text_of(l->c, m->group), sel) && matches_within(l, text_of(l->c, m->name), d, depth + 1)) {
      return true;
    }
  }
  return false;
}

static bool matches(const levels *l, ozni_str sel, const ozni_diag *d) { return matches_within(l, sel, d, 0); }

static bool names_estimate(const levels *l, ozni_str sel) {
  bool analysis = false;
  for (int id = 0; id < OZNI_D_COUNT; id++) {
    ozni_diag d = {.id = (ozni_diag_id)id};
    if (matches(l, sel, &d)) {
      if (ozni_diag_layer(d.id) != OZNI_LAYER_ANALYSIS) {
        return false;
      }
      analysis = true;
    }
  }
  return analysis;
}

static void collect_groups(levels *l, bool std) {
  for (ozni_index mi = 0; mi < ozni_table_count(l->pr->modules); mi++) {
    const ozni_module *m = ozni_project_module(l->pr, mi);
    for (ozni_index c = nd(l, m->file, m->root)->first; c != 0; c = nd(l, m->file, c)->next) {
      const ozni_node *n = nd(l, m->file, c);
      if (n->kind == OZNI_N_Type || n->kind == OZNI_N_Dish) {
        for (ozni_index k = n->first; k != 0; k = nd(l, m->file, k)->next) {
          check e = {nd(l, m->file, k)->text, nd(l, m->file, k)->text2};
          if (nd(l, m->file, k)->kind == OZNI_N_Check && !ozni_table_push(l->checks, &e, nullptr)) {
            l->c->oom = true;
          }
        }
      }
      const ozni_node *v = n->kind == OZNI_N_Property && n->first != 0 ? nd(l, m->file, n->first) : nullptr;
      if (v == nullptr || v->kind != OZNI_N_Call || v->first == 0 ||
          !same(text_of(l->c, nd(l, m->file, v->first)->text), "diagnostics")) {
        continue;
      }
      for (ozni_index a = nd(l, m->file, v->first)->next; a != 0; a = nd(l, m->file, a)->next) {
        member e = {n->text, nd(l, m->file, a)->text, nd(l, m->file, a)->span, m->is_std == std};
        if (nd(l, m->file, a)->kind == OZNI_N_Name && !ozni_table_push(l->groups, &e, nullptr)) {
          l->c->oom = true;
        }
      }
    }
  }
}

static void add_diag(levels *l, ozni_diag_id id, ozni_index file, uint32_t start, uint32_t end, ozni_str arg) {
  if (!ozni_diag_add(l->c, id, (ozni_span){file, start, end}, 0, &arg, 1)) {
    l->c->oom = true;
  }
}

static void collect_notes(levels *l, ozni_index mod, ozni_index file, ozni_index node, ozni_index parent) {
  const ozni_node *n = nd(l, file, node);
  if (n->kind == OZNI_N_Annotation && parent != 0) {
    if (!ozni_annotation_first(l->pr, mod, file, parent, node)) {
      return;
    }
    ozni_str name = text_of(l->c, n->text);
    int level = same(name, "allow") ? OZNI_LEVEL_ALLOW : same(name, "warn") ? OZNI_LEVEL_WARN
              : same(name, "deny")  ? OZNI_LEVEL_DENY  : same(name, "expect") ? OZNI_LEVEL_EXPECT : -1;
    const ozni_node *pn = nd(l, file, parent);
    for (ozni_index a = n->first; level >= 0 && a != 0; a = nd(l, file, a)->next) {
      const ozni_node *an = nd(l, file, a);
      ozni_str written = {l->c->srcs[file].text + an->span.start, an->span.end - an->span.start};
      if (an->kind == OZNI_N_NamedArg || (an->kind == OZNI_N_Name && !ozni_key_first(l->pr, file, n->first, a))) {
        continue;
      }
      if (an->kind != OZNI_N_Name || !known(l, written)) {
        add_diag(l, OZNI_D_NAM_unknownDiagnostic, file, an->span.start, an->span.end, written);
        continue;
      }
      note e = {file, pn->span.start, pn->span.end, (uint8_t)level, an->text, node, false, false};
      if (!ozni_table_push(l->notes, &e, nullptr)) {
        l->c->oom = true;
      }
    }
    return;
  }
  for (ozni_index c = n->first; c != 0; c = nd(l, file, c)->next) {
    if (nd(l, file, c)->kind != OZNI_N_Module) {
      collect_notes(l, mod, file, c, node);
    }
  }
}

static ozni_index dependency_at(const levels *l, ozni_span at) {
  /* A diagnostic with no place is reported at the start of the first file loaded, which may be a dependency's. */
  if (at.file == 0 && at.start == 0 && at.end == 0) {
    return NONE;
  }
  const ozni_module *best = nullptr;
  uint32_t width = UINT32_MAX;
  for (ozni_index mi = 0; mi < ozni_table_count(l->pr->modules); mi++) {
    const ozni_module *m = ozni_project_module(l->pr, mi);
    if (m->file != at.file) {
      continue;
    }
    const ozni_node *r = nd(l, m->file, m->root);
    bool inside = r->span.start <= at.start && at.end <= r->span.end;
    if (best == nullptr || (inside && r->span.end - r->span.start < width)) {
      best = m;
      width = inside ? r->span.end - r->span.start : UINT32_MAX;
    }
  }
  bool dep = best != nullptr && !best->is_std && l->pr->root_pkg != NONE && best->pkg != NONE &&
             best->pkg != l->pr->root_pkg;
  return dep ? best->pkg : NONE;
}

static int apply_level(int level, ozni_severity *sev) {
  if (level == OZNI_LEVEL_WARN) {
    *sev = OZNI_SEV_WARNING;
  } else if (level == OZNI_LEVEL_DENY) {
    *sev = OZNI_SEV_ERROR;
  }
  return level == OZNI_LEVEL_ALLOW || level == OZNI_LEVEL_EXPECT;
}

static void check_level_names(levels *l, ozni_index file, ozni_index list) {
  for (ozni_index v = nd(l, file, list)->first; v != 0; v = nd(l, file, v)->next) {
    const ozni_node *vn = nd(l, file, v);
    if (vn->kind == OZNI_N_Name && !known(l, text_of(l->c, vn->text))) {
      add_diag(l, OZNI_D_NAM_unknownDiagnostic, file, vn->span.start, vn->span.end, text_of(l->c, vn->text));
    } else if (vn->kind == OZNI_N_String) {
      ozni_removed_row_args removed = ozni_removed_args(OZNI_RM_OPTIONS_STRING);
      if (!ozni_diag_add(l->c, OZNI_D_SYN_removedSyntax, vn->span, 0, removed.args, 2)) {
        l->c->oom = true;
      }
    }
  }
}

static bool level_field(const levels *l, const ozni_node *fn) {
  ozni_str field = text_of(l->c, fn->text);
  return same(field, "allow") || same(field, "warn") || same(field, "deny");
}

/* The names of an options block's allow, warn and deny, and of a type's default of those fields written as a list of
   DiagnosticName, which an options block of the type reads when it does not write the field. */
static void check_option_names(levels *l, ozni_index file, ozni_index options) {
  for (ozni_index f = nd(l, file, options)->first; f != 0; f = nd(l, file, f)->next) {
    const ozni_node *fn = nd(l, file, f);
    if (fn->kind == OZNI_N_Field && fn->first != 0 && nd(l, file, fn->first)->kind == OZNI_N_List &&
        level_field(l, fn)) {
      check_level_names(l, file, fn->first);
    }
    if (fn->kind != OZNI_N_TypeField || !level_field(l, fn) || fn->first == 0) {
      continue;
    }
    const ozni_node *type = nd(l, file, fn->first);
    if (type->kind != OZNI_N_ListType || type->first == 0 ||
        !same(text_of(l->c, nd(l, file, type->first)->text), LANG(DiagnosticName))) {
      continue;
    }
    for (ozni_index c = type->next; c != 0; c = nd(l, file, c)->next) {
      const ozni_node *dn = nd(l, file, c);
      if (dn->kind == OZNI_N_Default && dn->first != 0 && nd(l, file, dn->first)->kind == OZNI_N_List) {
        check_level_names(l, file, dn->first);
      }
    }
  }
}

static bool collect(levels *l, bool std) {
  ozni_project *pr = l->pr;
  l->groups = ozni_table_new(pr->c->arena, sizeof(member));
  l->notes = ozni_table_new(pr->c->arena, sizeof(note));
  l->checks = ozni_table_new(pr->c->arena, sizeof(check));
  if (l->groups == nullptr || l->notes == nullptr || l->checks == nullptr) {
    return false;
  }
  collect_groups(l, std);
  for (ozni_index mi = 0; mi < ozni_table_count(pr->modules); mi++) {
    const ozni_module *m = ozni_project_module(pr, mi);
    if (m->is_std == std) {
      collect_notes(l, mi, m->file, m->root, 0);
    }
  }
  for (ozni_index k = 0; k < ozni_table_count(l->groups); k++) {
    const member *e = ozni_table_get(l->groups, k);
    if (e->checked && !known(l, text_of(pr->c, e->name))) {
      add_diag(l, OZNI_D_NAM_unknownDiagnostic, e->at.file, e->at.start, e->at.end, text_of(pr->c, e->name));
    }
  }
  for (ozni_index mi = 0; !std && mi < ozni_table_count(pr->modules); mi++) {
    const ozni_module *m = ozni_project_module(pr, mi);
    for (ozni_index c = m->is_std ? 0 : nd(l, m->file, m->root)->first; c != 0; c = nd(l, m->file, c)->next) {
      if (nd(l, m->file, c)->kind == OZNI_N_Options || nd(l, m->file, c)->kind == OZNI_N_Type) {
        check_option_names(l, m->file, c);
      }
    }
  }
  return true;
}

bool ozni_level_names_std(ozni_project *pr) {
  levels l = {pr, pr->c, nullptr, nullptr, nullptr};
  return collect(&l, true) && !pr->c->oom;
}

static note *innermost(const levels *l, const ozni_diag *d) {
  note *best = nullptr;
  for (ozni_index k = 0; k < ozni_table_count(l->notes); k++) {
    note *e = ozni_table_at(l->notes, k);
    if (e->file == d->span.file && e->start <= d->span.start && d->span.end <= e->end &&
        matches(l, text_of(l->c, e->sel), d) && (best == nullptr || e->end - e->start < best->end - best->start)) {
      best = e;
    }
  }
  return best;
}

static bool kept(const levels *l, const ozni_diag *d, ozni_severity base) {
  ozni_str code = diag_code(l, d);
  return ((code.len >= 3 && ozni_strncmp(code.p, "SAF", 3) == 0) || fixed_code(code) || d->fixed) &&
         base != OZNI_SEV_INFO;
}

static bool own_error(const levels *l, const ozni_diag *d) {
  ozni_severity base = d->severity, sev = d->possible ? OZNI_SEV_INFO : base;
  bool hide = false;
  const note *best = innermost(l, d);
  if (best != nullptr) {
    hide = apply_level(best->level, &sev);
  }
  if (kept(l, d, base) && (hide || sev > base)) {
    hide = false;
    sev = base;
  }
  if (d->lowered) {
    sev = sev == OZNI_SEV_ERROR ? OZNI_SEV_WARNING : OZNI_SEV_INFO;
  }
  return !hide && sev == OZNI_SEV_ERROR;
}

static ozni_span requires_entry(const levels *l, ozni_index pkg) {
  const ozni_package *root = ozni_table_get(l->pr->packages, l->pr->root_pkg);
  ozni_index name = ((const ozni_package *)ozni_table_get(l->pr->packages, pkg))->name;
  for (ozni_index f = nd(l, root->file, root->decl)->first; f != 0; f = nd(l, root->file, f)->next) {
    const ozni_node *fn = nd(l, root->file, f);
    if (fn->kind != OZNI_N_Field || !same(text_of(l->c, fn->text), "requires") || fn->first == 0 ||
        nd(l, root->file, fn->first)->kind != OZNI_N_Record) {
      continue;
    }
    for (ozni_index e = nd(l, root->file, fn->first)->first; e != 0; e = nd(l, root->file, e)->next) {
      if (nd(l, root->file, e)->kind == OZNI_N_Entry && nd(l, root->file, e)->text == name) {
        return nd(l, root->file, e)->span;
      }
    }
  }
  return (ozni_span){root->file, 0, 0};
}

static void report_dependencies(levels *l) {
  ozni_project *pr = l->pr;
  ozni_index total = ozni_table_count(pr->c->diags), np = ozni_table_count(pr->packages);
  uint32_t *errors = ozni_arena_alloc(pr->c->arena, ((size_t)np + 1) * sizeof *errors);
  if (errors == nullptr) {
    pr->c->oom = true;
    return;
  }
  for (ozni_index p = 0; p < np; p++) {
    errors[p] = 0;
  }
  for (ozni_index i = 0; i < total; i++) {
    const ozni_diag *d = ozni_table_get(pr->c->diags, i);
    ozni_index pkg = d->hidden ? NONE : dependency_at(l, d->span);
    if (pkg != NONE && own_error(l, d)) {
      errors[pkg]++;
    }
  }
  for (ozni_index p = 0; p < np && !pr->c->oom; p++) {
    if (errors[p] == 0) {
      continue;
    }
    char num[OZNI_U64_DIGITS];
    ozni_str args[2] = {text_of(pr->c, ((const ozni_package *)ozni_table_get(pr->packages, p))->name),
                        {num, ozni_u64_digits(num, errors[p])}};
    if (!ozni_diag_add(pr->c, OZNI_D_PKG_dependencyErrors, requires_entry(l, p), 0, args, 2)) {
      pr->c->oom = true;
    }
  }
}

bool ozni_apply_levels(ozni_project *pr) {
  levels l = {pr, pr->c, nullptr, nullptr, nullptr};
  if (!collect(&l, false)) {
    return false;
  }
  report_dependencies(&l);
  ozni_index total = ozni_table_count(pr->c->diags);
  const ozni_settings *set = &pr->c->set;
  for (size_t k = 0; k < set->nlevels; k++) {
    ozni_str sel = {set->level_names[k], (uint32_t)strlen(set->level_names[k])};
    if (!known(&l, sel) && (set->level_named == nullptr || !set->level_named[k])) {
      add_diag(&l, OZNI_D_NAM_unknownDiagnostic, 0, 0, 0, sel);
    }
  }
  bool *fixed_levels = ozni_arena_alloc(pr->c->arena, set->nlevels + 1);
  if (fixed_levels == nullptr) {
    pr->c->oom = true;
    return false;
  }
  for (size_t k = 0; k < set->nlevels; k++) {
    fixed_levels[k] = false;
  }
  for (ozni_index i = 0; i < total && !pr->c->oom; i++) {
    ozni_diag *d = ozni_table_at(pr->c->diags, i);
    if (d->hidden) {
      note *unknown = innermost(&l, d);
      if (unknown != nullptr && unknown->level == OZNI_LEVEL_EXPECT) {
        unknown->used = true;
      }
      continue;
    }
    ozni_severity base = d->severity, sev = d->severity;
    bool hide = false;
    if (d->possible) {
      sev = set->strict && base != OZNI_SEV_INFO ? OZNI_SEV_WARNING : OZNI_SEV_INFO;
    }
    if (set->strict && matches(&l, LANG_STR(strict), d)) {
      sev = OZNI_SEV_ERROR;
    }
    size_t by = set->nlevels;
    for (size_t k = 0; k < set->nlevels; k++) {
      ozni_str sel = {set->level_names[k], (uint32_t)strlen(set->level_names[k])};
      if (matches(&l, sel, d)) {
        hide = apply_level(set->level_kinds[k], &sev);
        by = k;
      }
    }
    note *best = innermost(&l, d);
    if (best != nullptr) {
      hide = apply_level(best->level, &sev);
      best->used = best->used || best->level == OZNI_LEVEL_EXPECT;
    }
    bool saf = kept(&l, d, base);
    if (saf && (hide || sev > base)) {
      hide = false;
      sev = base;
      if (best != nullptr && !best->fixed) {
        best->fixed = true;
        const ozni_node *an = nd(&l, best->file, best->node);
        add_diag(&l, OZNI_D_SAF_fixedSeverity, best->file, an->span.start, an->span.end, text_of(pr->c, best->sel));
        d = ozni_table_at(pr->c->diags, i);
      } else if (best == nullptr && by < set->nlevels && !fixed_levels[by]) {
        fixed_levels[by] = true;
        add_diag(&l, OZNI_D_SAF_fixedSeverity, 0, 0, 0,
                 (ozni_str){set->level_names[by], (uint32_t)strlen(set->level_names[by])});
        d = ozni_table_at(pr->c->diags, i);
      }
    }
    if (d->lowered) {
      sev = sev == OZNI_SEV_ERROR ? OZNI_SEV_WARNING : OZNI_SEV_INFO;
    }
    if (dependency_at(&l, d->span) != NONE && !(saf && sev == OZNI_SEV_ERROR)) {
      hide = true;
    }
    d->severity = sev;
    d->hidden = hide;
  }
  for (ozni_index k = 0; k < ozni_table_count(l.notes); k++) {
    const note *e = ozni_table_get(l.notes, k);
    if (e->level == OZNI_LEVEL_EXPECT && !e->used && !names_estimate(&l, text_of(pr->c, e->sel))) {
      const ozni_node *an = nd(&l, e->file, e->node);
      add_diag(&l, OZNI_D_NAM_expectUnfulfilled, e->file, an->span.start, an->span.end, text_of(pr->c, e->sel));
    }
  }
  return !pr->c->oom;
}
