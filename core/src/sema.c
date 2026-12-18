/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include <string.h>

#include "keys.h"
#include "lang.h"
#include "limit.h"
#include "safety.h"
#include "sema.h"
#include "sema_int.h"
#include "text.h"

ozni_str ozni_sema_after_head(ozni_str x, const char *name, char open) {
  size_t n = strlen(name);
  if (!str_starts(x, name) || x.len == n || x.p[n] != open) {
    return (ozni_str){nullptr, 0};
  }
  return (ozni_str){x.p + n + 1, x.len - (uint32_t)n - 1};
}

ozni_index ozni_sema_intern(sema *s, const char *p, size_t n) {
  ozni_index id = 0;
  if (!ozni_intern_put(s->c->names, p, n, &id)) {
    s->c->oom = true;
  }
  return id;
}

void ozni_sema_diag(sema *s, ozni_diag_id id, ozni_index file, uint32_t start, uint32_t end, const ozni_str *args,
                    uint16_t nargs) {
  if (s->quiet > 0) {
    return;
  }
  if (!ozni_diag_add(s->c, id, (ozni_span){file, start, end}, s->trail, args, nargs)) {
    s->c->oom = true;
    return;
  }
}

void ozni_sema_possible_since(sema *s, ozni_index from) {
  for (ozni_index k = from; k < ozni_table_count(s->c->diags); k++) {
    ((ozni_diag *)ozni_table_at(s->c->diags, k))->possible = true;
  }
}

void ozni_sema_diag_once_at(sema *s, ozni_diag_id id, ozni_index file, uint32_t start, uint32_t end,
                            const ozni_str *args, uint16_t nargs) {
  for (ozni_index k = 0; k < ozni_table_count(s->c->diags); k++) {
    const ozni_diag *d = ozni_table_get(s->c->diags, k);
    bool same = d->id == id && d->span.file == file && d->span.start == start && d->span.end == end &&
                d->nargs == nargs;
    for (uint16_t a = 0; same && a < nargs; a++) {
      ozni_str shown = ozni_diag_arg(s->c, d, a);
      same = shown.len == args[a].len && memcmp(shown.p, args[a].p, shown.len) == 0;
    }
    if (same) {
      return;
    }
  }
  ozni_sema_diag(s, id, file, start, end, args, nargs);
}

ozni_est_request *ozni_sema_est_request(sema *s, uint8_t kind) {
  if (s->est_requests == nullptr) {
    s->est_requests = ozni_table_new(s->c->arena, sizeof(ozni_est_request));
  }
  ozni_est_request r = {.kind = kind,
                        .quiet = s->quiet > 0,
                        .trail = s->trail,
                        .mod = s->mod,
                        .scope = s->file,
                        .rslot = UINT32_MAX,
                        .flow = UINT32_MAX};
  ozni_index at;
  if (s->est_requests == nullptr || !ozni_table_push(s->est_requests, &r, &at)) {
    return nullptr;
  }
  return ozni_table_at(s->est_requests, at);
}

bool ozni_sema_narrating(const sema *s) { return s->quiet == 0 && s->make_depth == 0; }

void ozni_sema_limit_diag_at(sema *s, ozni_diag_id id, ozni_index file, uint32_t start, uint32_t end, uint64_t limit) {
  char num[24], rev[24];
  size_t len = 0;
  do {
    rev[len++] = (char)('0' + limit % 10);
    limit /= 10;
  } while (limit != 0);
  for (size_t k = 0; k < len; k++) {
    num[k] = rev[len - 1 - k];
  }
  ozni_str arg = {num, (uint32_t)len};
  if (!ozni_diag_add(s->c, id, (ozni_span){file, start, end}, s->trail, &arg, 1)) {
    s->c->oom = true;
  }
  s->c->limit_hit = true;
}

static void limit_diag(sema *s, ozni_diag_id id, ozni_index file, const ozni_node *n, uint64_t limit) {
  ozni_sema_limit_diag_at(s, id, file, n->span.start, n->span.end, limit);
}

bool ozni_sema_tick(sema *s, ozni_index file, const ozni_node *n) {
  if (s->c->limit_hit || s->c->oom) {
    return false;
  }
  if (file >= s->c->nuser) {
    return true;
  }
  if (++s->c->steps_used > s->c->lim.steps) {
    limit_diag(s, OZNI_D_MAC_fuelExhausted, file, n, s->c->lim.steps);
    return false;
  }
  return true;
}

bool ozni_sema_enter(sema *s, ozni_index file, const ozni_node *n) {
  if (++s->depth > s->c->lim.depth && file < s->c->nuser) {
    limit_diag(s, OZNI_D_MAC_depthExceeded, file, n, s->c->lim.depth);
    return false;
  }
  return !s->c->limit_hit;
}

void ozni_sema_level_assumptions(sema *s, ozni_index file, const ozni_node *entry) {
  uint32_t start, end;
  name_span(entry, S(s, entry->text), &start, &end);
  if (s->level < 2) {
    ozni_sema_diag(s, OZNI_D_ASM_unlimitedEquipment, file, start, end, nullptr, 0);
  }
  for (ozni_index c = entry->first; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *cn = nd(s, file, c);
    ozni_index def = cn->kind == OZNI_N_Param && str_is(S(s, cn->text), "servings") ? field_default(s, file, c) : 0;
    ozni_index of;
    bool given = s->onode != 0 && options_value(s, cn->text, &of) != 0;
    if (def != 0 && nd(s, file, def)->kind != OZNI_N_Unstated && !given) {
      ozni_str arg = src_text(s, file, nd(s, file, def));
      ozni_sema_diag(s, OZNI_D_ASM_defaultServings, file, start, end, &arg, 1);
    }
  }
}

bool ozni_sema_record_on(const sema *s, const ozni_module *m) {
  const ozni_project *pr = s->pr;
  if (m->is_std || m->pkg != pr->root_pkg) {
    return false;
  }
  return s->c->set.record ||
         (pr->root_pkg != NONE && ((const ozni_package *)ozni_table_get(pr->packages, pr->root_pkg))->record);
}

void ozni_sema_servings_missing(sema *s, ozni_index file, const ozni_node *rec) {
  for (ozni_index c = rec->first; c != 0; c = nd(s, file, c)->next) {
    if (nd(s, file, c)->kind == OZNI_N_Param && str_is(S(s, nd(s, file, c)->text), "servings")) {
      return;
    }
  }
  uint32_t start, end;
  ozni_str name = S(s, rec->text);
  name_span(rec, name, &start, &end);
  ozni_sema_diag(s, OZNI_D_REC_servingsMissing, file, start, end, &name, 1);
}

uint8_t ozni_sema_servings_origin(sema *s, ozni_index file, const ozni_node *rec) {
  for (ozni_index c = rec->first; c != 0; c = nd(s, file, c)->next) {
    if (nd(s, file, c)->kind != OZNI_N_Param || !str_is(S(s, nd(s, file, c)->text), "servings")) {
      continue;
    }
    for (ozni_index v = nd(s, file, c)->first; v != 0; v = nd(s, file, v)->next) {
      if (nd(s, file, v)->kind == OZNI_N_Default && nd(s, file, v)->first != 0) {
        return nd(s, file, nd(s, file, v)->first)->kind == OZNI_N_Unstated ? RO_UNSTATED : RO_STATED;
      }
    }
  }
  return RO_NULL;
}

const char *const ozni_sema_part_names[] = {"heading", "ingredient", "step", "note"};
static const char *const not_recorded_kinds[] = {"toolPreparation", "pictureCaption", "purpose",       "advice",
                                                 "alternative",     "crossReference", "parallelAction", "other"};

int ozni_sema_not_recorded_kind(ozni_str name) {
  for (int k = 0; k < 8; k++) {
    if (name.len == strlen(not_recorded_kinds[k]) && memcmp(name.p, not_recorded_kinds[k], name.len) == 0) {
      return k;
    }
  }
  return -1;
}

static int part_index(ozni_str name) {
  for (int k = 0; k < 4; k++) {
    if (name.len == strlen(ozni_sema_part_names[k]) && memcmp(name.p, ozni_sema_part_names[k], name.len) == 0) {
      return k;
    }
  }
  return -1;
}

static bool whole_text(ozni_str t, uint64_t *out) {
  *out = 0;
  if (t.len == 0 || t.len > 9) {
    return false;
  }
  for (uint32_t k = 0; k < t.len; k++) {
    if (t.p[k] < '0' || t.p[k] > '9') {
      return false;
    }
    *out = *out * 10 + (uint64_t)(t.p[k] - '0');
  }
  return true;
}

static bool line_range(sema *s, ozni_index file, const ozni_node *v, uint64_t *lo, uint64_t *hi) {
  ozni_str text = S(s, v->text);
  if (v->kind == OZNI_N_Number) {
    bool ok = whole_text(text, lo);
    *hi = *lo;
    return ok;
  }
  if (v->kind != OZNI_N_NumberRange) {
    return false;
  }
  for (uint32_t k = 0; k + 1 < text.len; k++) {
    if (text.p[k] == '.' && text.p[k + 1] == '.') {
      return whole_text((ozni_str){text.p, k}, lo) && whole_text((ozni_str){text.p + k + 2, text.len - k - 2}, hi);
    }
  }
  (void)file;
  return false;
}

void ozni_sema_default_source(sema *s, ozni_index file, const ozni_node *rec, ozni_index *name, ozni_index *loc) {
  for (ozni_index c = rec->first; c != 0 && *name == 0; c = nd(s, file, c)->next) {
    if (!is_annotation(s, file, c, "source")) {
      continue;
    }
    for (ozni_index a = nd(s, file, c)->first; a != 0; a = nd(s, file, a)->next) {
      const ozni_node *an = nd(s, file, a);
      if (an->kind == OZNI_N_Name && a == nd(s, file, c)->first) {
        *name = an->text;
      } else if (an->kind == OZNI_N_NamedArg && str_is(S(s, an->text), "location")) {
        *loc = an->first;
      }
    }
    *loc = *name != 0 ? *loc : 0;
  }
}

bool ozni_sema_declared_lines(sema *s, ozni_index file, const ozni_node *rec, uint64_t counts[4]) {
  for (ozni_index c = rec->first; c != 0; c = nd(s, file, c)->next) {
    if (!is_annotation(s, file, c, "lines")) {
      continue;
    }
    counts[0] = counts[1] = counts[2] = counts[3] = 0;
    for (ozni_index a = nd(s, file, c)->first; a != 0; a = nd(s, file, a)->next) {
      const ozni_node *an = nd(s, file, a);
      int k = an->kind == OZNI_N_NamedArg ? part_index(S(s, an->text)) : -1;
      uint64_t lo, hi;
      if (k >= 0 && an->first != 0 && nd(s, file, an->first)->kind == OZNI_N_Number &&
          line_range(s, file, nd(s, file, an->first), &lo, &hi)) {
        counts[k] = lo;
      }
    }
    return true;
  }
  return false;
}

uint32_t ozni_sema_positions_of(sema *s, ozni_index file, ozni_index node, position *out, uint32_t cap) {
  uint32_t n = 0;
  for (ozni_index c = nd(s, file, node)->first; c != 0; c = nd(s, file, c)->next) {
    if (!is_annotation(s, file, c, "source") ||
        !ozni_annotation_first(s->pr, ozni_sema_mod_at_node(s, file, node), file, node, c)) {
      continue;
    }
    ozni_index src = 0;
    for (ozni_index a = nd(s, file, c)->first; a != 0; a = nd(s, file, a)->next) {
      const ozni_node *an = nd(s, file, a);
      if (an->kind == OZNI_N_Name && a == nd(s, file, c)->first) {
        src = an->text;
        continue;
      }
      uint64_t lo, hi;
      int k = an->kind == OZNI_N_NamedArg && an->first != 0 ? part_index(S(s, an->text)) : -1;
      if (k < 0 || !line_range(s, file, nd(s, file, an->first), &lo, &hi) || lo < 1 || lo > hi) {
        continue;
      }
      if (n < cap) {
        out[n++] = (position){src, k, lo, hi};
      }
    }
  }
  return n;
}

const char *const ozni_sema_supplied_kinds[] = {"ingredient", "amount", "split", "servings", "impliedStep", "other"};

static bool supplied_fits(int kind, supply_target target) {
  switch (kind) {
  case SK_INGREDIENT:
  case SK_AMOUNT:
  case SK_SPLIT:
    return target == ST_LINE;
  case SK_SERVINGS:
    return target == ST_HEADER;
  case SK_IMPLIED:
    return target == ST_STEP;
  default:
    return target != ST_OTHER;
  }
}

static bool written_amount(sema *s, ozni_index file, const ozni_node *item) {
  for (ozni_index c = item->first; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *cn = nd(s, file, c);
    if (cn->kind == OZNI_N_PerServing && cn->first != 0) {
      cn = nd(s, file, cn->first);
    }
    if (cn->kind == OZNI_N_Quantity || cn->kind == OZNI_N_Number || cn->kind == OZNI_N_NumberRange) {
      return true;
    }
  }
  return false;
}

static int supplied_kind(sema *s, ozni_index file, const ozni_node *ann) {
  if (ann->first == 0 || nd(s, file, ann->first)->kind != OZNI_N_Name) {
    return -1;
  }
  ozni_str name = S(s, nd(s, file, ann->first)->text);
  for (int k = 0; k < 6; k++) {
    if (name.len == strlen(ozni_sema_supplied_kinds[k]) && memcmp(name.p, ozni_sema_supplied_kinds[k], name.len) == 0) {
      return k;
    }
  }
  return -1;
}

ozni_index ozni_sema_supplied_reason(sema *s, ozni_index file, const ozni_node *ann) {
  for (ozni_index a = ann->first; a != 0; a = nd(s, file, a)->next) {
    const ozni_node *an = nd(s, file, a);
    if (an->kind == OZNI_N_NamedArg && str_is(S(s, an->text), "reason") && an->first != 0 &&
        nd(s, file, an->first)->kind == OZNI_N_String && S(s, nd(s, file, an->first)->text).len > 0) {
      return an->first;
    }
  }
  return 0;
}

static const char *supplied_problem(sema *s, ozni_index file, const ozni_node *ann, const ozni_node *target_node,
                                    supply_target target) {
  int kind = supplied_kind(s, file, ann);
  if (kind < 0) {
    return "kind";
  }
  if (ozni_sema_supplied_reason(s, file, ann) == 0) {
    return "reason";
  }
  if (!supplied_fits(kind, target)) {
    return "target";
  }
  if ((kind == SK_AMOUNT || kind == SK_SPLIT) && !written_amount(s, file, target_node)) {
    return "amount";
  }
  return nullptr;
}

ozni_index ozni_sema_supplied_mark(sema *s, ozni_index file, ozni_index node, supply_target target, int *kind) {
  ozni_index found = 0;
  uint32_t count = 0;
  for (ozni_index c = nd(s, file, node)->first; c != 0; c = nd(s, file, c)->next) {
    if (is_annotation(s, file, c, "supplied")) {
      found = c;
      count++;
    }
  }
  if (count != 1 || supplied_problem(s, file, nd(s, file, found), nd(s, file, node), target) != nullptr) {
    return 0;
  }
  *kind = supplied_kind(s, file, nd(s, file, found));
  return found;
}

static void mark_problem(sema *s, ozni_index file, const ozni_node *at, const char *annotation, const char *problem) {
  ozni_str args[2] = {{annotation, (uint32_t)strlen(annotation)}, {problem, (uint32_t)strlen(problem)}};
  diag_node(s, OZNI_D_TYP_recordMark, file, at, args, 2);
}

static bool makes_step(const sema *s, ozni_index file, ozni_index node) {
  for (ozni_index k = 0; s->rslots != nullptr && k < ozni_table_count(s->rslots); k++) {
    const rslot *r = ozni_table_get(s->rslots, k);
    if (r->slot == RS_STEP && r->file == file && r->src == node) {
      return true;
    }
  }
  return false;
}

static bool shares_position(sema *s, ozni_index file, ozni_index root, ozni_index item, const position *mine,
                            uint32_t nmine, uint32_t depth) {
  const ozni_node *n = nd(s, file, root);
  if (n->kind == OZNI_N_Item && root != item) {
    position other[64];
    uint32_t no = ozni_sema_positions_of(s, file, root, other, 64);
    for (uint32_t i = 0; i < nmine; i++) {
      for (uint32_t j = 0; j < no; j++) {
        if (mine[i].src == other[j].src && mine[i].part == other[j].part && mine[i].lo <= other[j].hi &&
            other[j].lo <= mine[i].hi) {
          return true;
        }
      }
    }
  }
  for (ozni_index c = n->first; depth < 64 && c != 0; c = nd(s, file, c)->next) {
    if (nd(s, file, c)->kind != OZNI_N_Annotation && shares_position(s, file, c, item, mine, nmine, depth + 1)) {
      return true;
    }
  }
  return false;
}

static void name_diag(sema *s, ozni_diag_id id, ozni_index file, const ozni_node *rec, ozni_str *args, uint16_t n) {
  uint32_t start, end;
  name_span(rec, S(s, rec->text), &start, &end);
  ozni_sema_diag(s, id, file, start, end, args, n);
}

static bool supplied_as(sema *s, ozni_index file, ozni_index node, supply_target target, int a, int b) {
  int kind = -1;
  return ozni_sema_supplied_mark(s, file, node, target, &kind) != 0 && (kind == a || kind == b);
}

static ozni_index first_step_label(const sema *s, ozni_index file, ozni_index node) {
  for (ozni_index k = 0; s->rslots != nullptr && k < ozni_table_count(s->rslots); k++) {
    const rslot *r = ozni_table_get(s->rslots, k);
    if (r->slot == RS_STEP && r->file == file && r->src == node) {
      return r->label;
    }
  }
  return 0;
}

static void missing_positions(sema *s, ozni_index file, ozni_index node, bool statement, uint32_t depth) {
  const ozni_node *n = nd(s, file, node);
  position ps[1];
  bool positioned = ozni_sema_positions_of(s, file, node, ps, 1) > 0;
  if (n->kind == OZNI_N_Item && !positioned && !supplied_as(s, file, node, ST_LINE, SK_INGREDIENT, SK_OTHER)) {
    ozni_str arg = S(s, n->text);
    diag_node(s, OZNI_D_REC_positionMissing, file, n, &arg, 1);
  } else if (n->kind == OZNI_N_Plate && !positioned && !supplied_as(s, file, node, ST_STEP, SK_IMPLIED, SK_OTHER)) {
    ozni_str arg = LANG_STR(plate);
    diag_node(s, OZNI_D_REC_positionMissing, file, n, &arg, 1);
  } else if (statement && n->kind != OZNI_N_Plate && !positioned && first_step_label(s, file, node) != 0 &&
             !supplied_as(s, file, node, ST_STEP, SK_IMPLIED, SK_OTHER)) {
    ozni_str arg = S(s, first_step_label(s, file, node));
    for (uint32_t k = ozni_sema_statement_count(s, file, node); k > 0; k--) {
      diag_node(s, OZNI_D_REC_positionMissing, file, n, &arg, 1);
    }
  }
  for (ozni_index c = n->first; depth < 64 && c != 0; c = nd(s, file, c)->next) {
    if (nd(s, file, c)->kind != OZNI_N_Annotation) {
      missing_positions(s, file, c, n->kind == OZNI_N_Block, depth + 1);
    }
  }
}

static void unknown_positions(sema *s, ozni_index file, ozni_index node, ozni_index dsrc, const uint64_t counts[4],
                              uint32_t depth) {
  const ozni_node *n = nd(s, file, node);
  if (is_annotation(s, file, node, "source") || is_annotation(s, file, node, "notRecorded")) {
    ozni_index src = is_annotation(s, file, node, "source") && n->first != 0 && nd(s, file, n->first)->kind == OZNI_N_Name
                         ? nd(s, file, n->first)->text
                         : 0;
    for (ozni_index a = n->first; (src == 0 || src == dsrc) && a != 0; a = nd(s, file, a)->next) {
      const ozni_node *an = nd(s, file, a);
      uint64_t lo, hi;
      int k = an->kind == OZNI_N_NamedArg && an->first != 0 ? part_index(S(s, an->text)) : -1;
      if (k < 0 || !line_range(s, file, nd(s, file, an->first), &lo, &hi) || lo < 1 || lo > hi || hi <= counts[k]) {
        continue;
      }
      uint64_t line = lo > counts[k] ? lo : counts[k] + 1;
      ozni_buf lb = {.a = s->c->allocator}, cb = {.a = s->c->allocator};
      ozni_buf_putu(&lb, line);
      ozni_buf_putu(&cb, counts[k]);
      ozni_str args[3] = {{ozni_sema_part_names[k], (uint32_t)strlen(ozni_sema_part_names[k])},
                          S(s, lb.failed ? 0 : ozni_sema_intern(s, lb.p != nullptr ? lb.p : "", lb.len)),
                          S(s, cb.failed ? 0 : ozni_sema_intern(s, cb.p != nullptr ? cb.p : "", cb.len))};
      ozni_buf_discard(&lb);
      ozni_buf_discard(&cb);
      diag_node(s, OZNI_D_REC_unknownPosition, file, nd(s, file, an->first), args, 3);
    }
    return;
  }
  for (ozni_index c = n->first; depth < 64 && c != 0; c = nd(s, file, c)->next) {
    unknown_positions(s, file, c, dsrc, counts, depth + 1);
  }
}

uint32_t ozni_sema_cover_lines(const sema *s, ozni_index file, ozni_index recnode, cover_line *out, uint32_t cap) {
  uint32_t n = 0;
  out[n++] = (cover_line){file, recnode};
  for (ozni_index k = 0; s->rslots != nullptr && k < ozni_table_count(s->rslots); k++) {
    const rslot *r = ozni_table_get(s->rslots, k);
    bool seen = r->src == 0 || r->slot == RS_DURATION;
    for (uint32_t i = 0; !seen && i < n; i++) {
      seen = out[i].file == r->file && out[i].node == r->src;
    }
    if (!seen && n < cap) {
      out[n++] = (cover_line){r->file, r->src};
    }
  }
  return n;
}

uint32_t ozni_sema_line_refs(sema *s, const cover_line *lines, uint32_t nlines, ozni_index dsrc, int part,
                             uint64_t line) {
  uint32_t refs = 0;
  for (uint32_t i = 0; i < nlines; i++) {
    position ps[64];
    uint32_t np = ozni_sema_positions_of(s, lines[i].file, lines[i].node, ps, 64);
    bool hit = false;
    for (uint32_t j = 0; j < np; j++) {
      hit = hit || ((ps[j].src == 0 || ps[j].src == dsrc) && ps[j].part == part && ps[j].lo <= line && line <= ps[j].hi);
    }
    refs += hit ? 1 : 0;
  }
  return refs;
}

uint32_t ozni_sema_not_recorded_at(sema *s, ozni_index file, const ozni_node *rec, int part, uint64_t line,
                                   ozni_index *anns, uint32_t cap) {
  uint32_t n = 0;
  for (ozni_index c = rec->first; c != 0; c = nd(s, file, c)->next) {
    if (!is_annotation(s, file, c, "notRecorded")) {
      continue;
    }
    bool hit = false;
    for (ozni_index a = nd(s, file, c)->first; a != 0; a = nd(s, file, a)->next) {
      const ozni_node *an = nd(s, file, a);
      uint64_t lo, hi;
      hit = hit || (an->kind == OZNI_N_NamedArg && an->first != 0 && part_index(S(s, an->text)) == part &&
                    line_range(s, file, nd(s, file, an->first), &lo, &hi) && lo <= line && line <= hi);
    }
    if (hit && n < cap) {
      anns[n++] = c;
    }
  }
  return n;
}

bool ozni_sema_coverage_of(sema *s, ozni_index file, ozni_index recnode, coverage *cv) {
  cv->rec = nd(s, file, recnode);
  ozni_index dloc = 0;
  cv->dsrc = 0;
  ozni_sema_default_source(s, file, cv->rec, &cv->dsrc, &dloc);
  if (!ozni_sema_declared_lines(s, file, cv->rec, cv->counts)) {
    return false;
  }
  cv->nlines = ozni_sema_cover_lines(s, file, recnode, cv->lines, 512);
  return true;
}

void ozni_sema_check_coverage(sema *s, ozni_index file, ozni_index recnode) {
  coverage cv;
  if (!ozni_sema_coverage_of(s, file, recnode, &cv)) {
    return;
  }
  for (int part = 0; part < 4; part++) {
    for (uint64_t line = 1; line <= cv.counts[part] && line <= 10000; line++) {
      uint32_t refs = ozni_sema_line_refs(s, cv.lines, cv.nlines, cv.dsrc, part, line);
      ozni_index anns[16];
      if (refs > 0 || ozni_sema_not_recorded_at(s, file, cv.rec, part, line, anns, 16) > 0) {
        continue;
      }
      ozni_buf lb = {.a = s->c->allocator};
      ozni_buf_putu(&lb, line);
      ozni_str args[2] = {{ozni_sema_part_names[part], (uint32_t)strlen(ozni_sema_part_names[part])},
                          S(s, lb.failed ? 0 : ozni_sema_intern(s, lb.p != nullptr ? lb.p : "", lb.len))};
      ozni_buf_discard(&lb);
      name_diag(s, OZNI_D_REC_uncoveredLine, file, cv.rec, args, 2);
    }
  }
}

void ozni_sema_check_positions(sema *s, ozni_index file, ozni_index recnode) {
  const ozni_node *rec = nd(s, file, recnode);
  ozni_index dsrc = 0, dloc = 0;
  ozni_sema_default_source(s, file, rec, &dsrc, &dloc);
  uint64_t counts[4];
  bool lines = ozni_sema_declared_lines(s, file, rec, counts);
  ozni_str name = S(s, rec->text);
  if (dsrc == 0 || !lines) {
    name_diag(s, OZNI_D_REC_sourceMissing, file, rec, &name, 1);
  }
  position ps[1];
  if (ozni_sema_servings_origin(s, file, rec) == RO_STATED && ozni_sema_positions_of(s, file, recnode, ps, 1) == 0 &&
      !supplied_as(s, file, recnode, ST_HEADER, SK_SERVINGS, SK_SERVINGS)) {
    ozni_str arg = {"servings", 8};
    name_diag(s, OZNI_D_REC_positionMissing, file, rec, &arg, 1);
  }
  for (ozni_index c = rec->first; c != 0; c = nd(s, file, c)->next) {
    if (nd(s, file, c)->kind != OZNI_N_Annotation) {
      missing_positions(s, file, c, false, 0);
    }
  }
  if (lines) {
    unknown_positions(s, file, recnode, dsrc, counts, 0);
  }
}

void ozni_sema_check_supplied_marks(sema *s, ozni_index file, ozni_index recnode, ozni_index node, bool statement,
                                    uint32_t depth) {
  const ozni_node *n = nd(s, file, node);
  supply_target target = node == recnode               ? ST_HEADER
                         : n->kind == OZNI_N_Item      ? ST_LINE
                         : n->kind == OZNI_N_Plate || statement ? ST_STEP
                                                        : ST_OTHER;
  uint32_t count = 0;
  for (ozni_index c = n->first; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *an = nd(s, file, c);
    if (!is_annotation(s, file, c, "supplied")) {
      continue;
    }
    if (++count > 1) {
      continue;
    }
    const char *problem = supplied_problem(s, file, an, n, target);
    int kind = supplied_kind(s, file, an);
    if (problem == nullptr && kind == SK_IMPLIED && n->kind != OZNI_N_Plate && !makes_step(s, file, node)) {
      problem = "target";
    }
    if (problem == nullptr && kind == SK_SPLIT) {
      position mine[64];
      uint32_t nmine = ozni_sema_positions_of(s, file, node, mine, 64);
      if (!shares_position(s, file, recnode, node, mine, nmine, 0)) {
        problem = "split";
      }
    }
    if (problem != nullptr) {
      mark_problem(s, file, an, "supplied", problem);
    }
  }
  for (ozni_index c = n->first; depth < 64 && c != 0; c = nd(s, file, c)->next) {
    if (nd(s, file, c)->kind != OZNI_N_Annotation) {
      ozni_sema_check_supplied_marks(s, file, recnode, c, n->kind == OZNI_N_Block, depth + 1);
    }
  }
}

void ozni_sema_check_source_marks(sema *s, ozni_index file, ozni_index node, bool header) {
  const ozni_node *n = nd(s, file, node);
  if (n->kind == OZNI_N_Annotation && str_is(S(s, n->text), "lines") && header) {
    for (ozni_index a = n->first; a != 0; a = nd(s, file, a)->next) {
      const ozni_node *an = nd(s, file, a);
      uint64_t lo, hi;
      if (an->kind != OZNI_N_NamedArg || part_index(S(s, an->text)) < 0) {
        mark_problem(s, file, an, "lines", "part");
      } else if (an->first == 0 || nd(s, file, an->first)->kind != OZNI_N_Number ||
                 !line_range(s, file, nd(s, file, an->first), &lo, &hi)) {
        mark_problem(s, file, an->first != 0 ? nd(s, file, an->first) : an, "lines", "number");
      }
    }
  } else if (n->kind == OZNI_N_Annotation && str_is(S(s, n->text), "notRecorded") && header) {
    bool has_kind = false, has_reason = false, other = false;
    for (ozni_index a = n->first; a != 0; a = nd(s, file, a)->next) {
      const ozni_node *an = nd(s, file, a);
      ozni_str arg = an->kind == OZNI_N_NamedArg ? S(s, an->text) : (ozni_str){"", 0};
      uint64_t lo, hi;
      if (an->kind == OZNI_N_NamedArg && str_is(arg, "kind")) {
        has_kind = an->first != 0 && nd(s, file, an->first)->kind == OZNI_N_Name &&
                   ozni_sema_not_recorded_kind(S(s, nd(s, file, an->first)->text)) >= 0;
        other = has_kind && str_is(S(s, nd(s, file, an->first)->text), "other");
      } else if (an->kind == OZNI_N_NamedArg && str_is(arg, "reason")) {
        has_reason = an->first != 0 && nd(s, file, an->first)->kind == OZNI_N_String &&
                     S(s, nd(s, file, an->first)->text).len > 0;
      } else if (an->kind != OZNI_N_NamedArg || part_index(arg) < 0) {
        mark_problem(s, file, an, "notRecorded", "part");
      } else if (an->first == 0 || !line_range(s, file, nd(s, file, an->first), &lo, &hi) || lo < 1) {
        mark_problem(s, file, an->first != 0 ? nd(s, file, an->first) : an, "notRecorded", "number");
      } else if (lo > hi) {
        mark_problem(s, file, nd(s, file, an->first), "notRecorded", "range");
      }
    }
    if (!has_kind) {
      mark_problem(s, file, n, "notRecorded", "kind");
    } else if (other && !has_reason) {
      mark_problem(s, file, n, "notRecorded", "reason");
    }
  } else if (n->kind == OZNI_N_Annotation && str_is(S(s, n->text), "source")) {
    bool placed = false;
    for (ozni_index a = n->first; a != 0; a = nd(s, file, a)->next) {
      placed = placed || nd(s, file, a)->kind == OZNI_N_NamedArg;
    }
    for (ozni_index a = n->first; a != 0; a = nd(s, file, a)->next) {
      const ozni_node *an = nd(s, file, a);
      ozni_index sf, sn;
      if (an->kind == OZNI_N_Name && a == n->first) {
        if (placed && (!ozni_sema_find_def(s, an->text, &sf, &sn) || nd(s, sf, sn)->kind != OZNI_N_Source)) {
          ozni_str arg = S(s, an->text);
          diag_node(s, OZNI_D_NAM_undefined, file, an, &arg, 1);
        }
        continue;
      }
      if (an->kind == OZNI_N_NamedArg && str_is(S(s, an->text), "location")) {
        continue;
      }
      uint64_t lo, hi;
      if (an->kind != OZNI_N_NamedArg || part_index(S(s, an->text)) < 0) {
        mark_problem(s, file, an, "source", "part");
      } else if (an->first == 0 || !line_range(s, file, nd(s, file, an->first), &lo, &hi) || lo < 1) {
        mark_problem(s, file, an->first != 0 ? nd(s, file, an->first) : an, "source", "number");
      } else if (lo > hi) {
        mark_problem(s, file, nd(s, file, an->first), "source", "range");
      }
    }
  }
  if (n->kind == OZNI_N_Annotation) {
    return;
  }
  for (ozni_index c = n->first; c != 0; c = nd(s, file, c)->next) {
    ozni_sema_check_source_marks(s, file, c, header && nd(s, file, c)->kind == OZNI_N_Annotation);
  }
}

typedef enum takes_kind { TT_DIM, TT_OTHER, TT_SILENT } takes_kind;

typedef struct takes_type {
  takes_kind kind;
  ozni_dimvec d;
  ozni_str other;
} takes_type;

static takes_type takes_type_of(sema *s, ozni_index file, ozni_index e, ozni_index afile, ozni_index anode);

static takes_type takes_same(sema *s, ozni_index file, ozni_index a0, ozni_index a1, ozni_index afile,
                             ozni_index anode) {
  takes_type l = takes_type_of(s, file, a0, afile, anode), r = takes_type_of(s, file, a1, afile, anode);
  if (l.kind != TT_DIM || r.kind != TT_DIM) {
    return l.kind != TT_DIM ? l : r;
  }
  if (!dims_equal(l.d, r.d)) {
    ozni_str args[2] = {S(s, ozni_sema_dim_name_text(s, l.d)), S(s, ozni_sema_dim_name_text(s, r.d))};
    diag_node(s, OZNI_D_TYP_dimension, file, nd(s, file, a1), args, 2);
    l.kind = TT_SILENT;
  }
  return l;
}

static takes_type takes_type_of(sema *s, ozni_index file, ozni_index e, ozni_index afile, ozni_index anode) {
  const ozni_node *n = nd(s, file, e);
  takes_type out = {TT_OTHER, {{0}}, src_text(s, file, n)};
  ozni_index a0 = n->first, a1 = a0 != 0 ? nd(s, file, a0)->next : 0;
  ozni_str op = S(s, n->text);
  if (n->kind == OZNI_N_Quantity) {
    ozni_qty q;
    out.kind = ozni_sema_qty_of(s, ozni_sema_mod_at_node(s, file, e), file, e, &q, true) ? TT_DIM : TT_SILENT;
    out.d = q.d;
  } else if (n->kind == OZNI_N_Number || n->kind == OZNI_N_NumberRange) {
    out.kind = TT_DIM;
  } else if (n->kind == OZNI_N_Name) {
    for (ozni_index c = nd(s, afile, anode)->first; c != 0; c = nd(s, afile, c)->next) {
      if (nd(s, afile, c)->kind != OZNI_N_Param || nd(s, afile, c)->text != n->text) {
        continue;
      }
      ozni_index range, ptype = field_type_node(s, afile, c);
      const ozni_node *bn = ptype != 0 ? nd(s, afile, ozni_sema_base_type(s, afile, ptype, &range)) : nullptr;
      int dim = bn != nullptr && bn->kind == OZNI_N_TypeRef ? ozni_sema_dim_index(s, bn->text) : -1;
      if (dim >= 0) {
        out.kind = TT_DIM;
        out.d.e[dim] = 1;
      } else if (ptype != 0) {
        out.other = src_text(s, afile, nd(s, afile, ptype));
      }
      break;
    }
  } else if (n->kind == OZNI_N_Unary && str_is(op, "-") && a0 != 0) {
    return takes_type_of(s, file, a0, afile, anode);
  } else if (a1 != 0 && (n->kind == OZNI_N_Range || (n->kind == OZNI_N_Binary && (str_is(op, "+") || str_is(op, "-"))))) {
    return takes_same(s, file, a0, a1, afile, anode);
  } else if (a1 != 0 && n->kind == OZNI_N_Binary && (str_is(op, "*") || str_is(op, "/"))) {
    takes_type l = takes_type_of(s, file, a0, afile, anode), r = takes_type_of(s, file, a1, afile, anode);
    if (l.kind != TT_DIM || r.kind != TT_DIM) {
      return l.kind != TT_DIM ? l : r;
    }
    out.kind = TT_DIM;
    out.d = dims_combine(l.d, r.d, str_is(op, "*") ? 1 : -1);
  } else if (n->kind == OZNI_N_Call && a1 != 0 && nd(s, file, a0)->kind == OZNI_N_Name) {
    ozni_str fn = S(s, nd(s, file, a0)->text);
    ozni_index a2 = nd(s, file, a1)->next;
    if ((str_is(fn, "min") || str_is(fn, "max")) && a2 != 0) {
      return takes_same(s, file, a1, a2, afile, anode);
    }
    if (str_is(fn, "ceil") || str_is(fn, "floor")) {
      return takes_type_of(s, file, a1, afile, anode);
    }
    int made = str_is(fn, "volume") ? dim_named(s, LANG(Volume)) : -1;
    if (str_is(fn, "len")) {
      out.kind = TT_DIM;
    } else if (made >= 0) {
      out.kind = TT_DIM;
      out.d.e[made] = 1;
    }
  }
  return out;
}

bool ozni_sema_diag_inside(const sema *s, ozni_index file, const ozni_node *n) {
  for (ozni_index k = 0; k < ozni_table_count(s->c->diags); k++) {
    const ozni_diag *d = ozni_table_get(s->c->diags, k);
    if (d->span.file == file && d->span.start >= n->span.start && d->span.end <= n->span.end) {
      return true;
    }
  }
  return false;
}

static void check_takes(sema *s, ozni_index file, ozni_index holder, ozni_index afile, ozni_index anode) {
  int time = dim_named(s, LANG(Time)), count = dim_named(s, LANG(Count));
  for (ozni_index c = nd(s, file, holder)->first; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *cn = nd(s, file, c);
    if (cn->kind == OZNI_N_Variant) {
      check_takes(s, file, c, afile, anode);
    }
    ozni_index e = cn->kind == OZNI_N_Takes ? cn->first : 0;
    if (e == 0 || nd(s, file, e)->kind == OZNI_N_Annotation || time < 0) {
      continue;
    }
    takes_type t = takes_type_of(s, file, e, afile, anode);
    ozni_dimvec want = {{0}}, got = t.d;
    want.e[time] = 1;
    if (count >= 0) {
      got.e[count] = 0;
    }
    if (t.kind == TT_SILENT || (t.kind == TT_DIM && dims_equal(got, want)) ||
        ozni_sema_diag_inside(s, file, nd(s, file, e))) {
      continue;
    }
    ozni_str args[2] = {t.kind == TT_DIM ? S(s, ozni_sema_dim_name_text(s, t.d)) : t.other,
                        S(s, ozni_sema_dim_name_text(s, want))};
    diag_node(s, OZNI_D_TYP_dimension, file, nd(s, file, e), args, 2);
  }
}

static void check_duration(sema *s, ozni_index file, ozni_index anode) {
  const ozni_node *an = nd(s, file, anode);
  ozni_str name = S(s, an->text);
  bool needed = ozni_sema_takes_in(s, file, anode) == 0 && !field_on(s, file, anode, "combine") &&
                !str_is(name, LANG(clean)) && !str_is(name, LANG(wipe));
  for (ozni_index c = an->first; c != 0; c = nd(s, file, c)->next) {
    needed = needed && nd(s, file, c)->kind != OZNI_N_Steps;
  }
  if (!needed) {
    return;
  }
  act_ref vars[32];
  uint32_t start, end, nv = ozni_sema_variant_list(s, file, anode, vars, 32);
  if (nv == 0) {
    name_span(an, name, &start, &end);
    ozni_sema_diag(s, OZNI_D_TYP_durationMissing, file, start, end, &name, 1);
  }
  for (uint32_t k = 0; k < nv; k++) {
    const ozni_node *vn = nd(s, vars[k].file, vars[k].node);
    if (ozni_sema_takes_in(s, vars[k].file, vars[k].node) != 0) {
      continue;
    }
    ozni_str vname = S(s, vn->text);
    ozni_buf b = {.a = s->c->allocator};
    ozni_buf_put(&b, name.p, name.len);
    ozni_buf_puts(&b, "/");
    ozni_buf_put(&b, vname.p, vname.len);
    if (b.failed) {
      s->c->oom = true;
    } else {
      ozni_str arg = S(s, ozni_sema_intern(s, b.p, b.len));
      name_span(vn, vname, &start, &end);
      ozni_sema_diag(s, OZNI_D_TYP_durationMissing, vars[k].file, start, end, &arg, 1);
    }
    ozni_buf_discard(&b);
  }
}

static void check_durations(sema *s) {
  for (ozni_index mi = 0; mi < ozni_table_count(s->pr->modules); mi++) {
    const ozni_module *m = mod_at(s, mi);
    s->mod = mi;
    for (ozni_index d = 0; m->defs != nullptr && d < ozni_table_count(m->defs); d++) {
      ozni_index an = def_at(s, mi, d)->node;
      if (nd(s, m->file, an)->kind == OZNI_N_Action) {
        check_takes(s, m->file, an, m->file, an);
        check_duration(s, m->file, an);
      }
    }
    for (ozni_index c = nd(s, m->file, m->root)->first; c != 0; c = nd(s, m->file, c)->next) {
      ozni_index tf, tn;
      if (nd(s, m->file, c)->kind == OZNI_N_Extend &&
          ozni_sema_find_from(s, m->file, nd(s, m->file, c)->text, &tf, &tn) && nd(s, tf, tn)->kind == OZNI_N_Action) {
        check_takes(s, m->file, c, tf, tn);
      }
    }
  }
}

static void check_part_names(sema *s, ozni_index file, ozni_index decl) {
  ozni_index ps = ozni_sema_child_section(s, file, decl, "parts");
  for (ozni_index p = ps != 0 ? nd(s, file, ps)->first : 0; p != 0; p = nd(s, file, p)->next) {
    const ozni_node *pn = nd(s, file, p);
    ozni_index tf, tn;
    if (ozni_sema_is_part_node(pn) && ozni_sema_find_from(s, file, pn->text, &tf, &tn) &&
        nd(s, tf, tn)->kind == OZNI_N_Trait) {
      ozni_str arg = S(s, pn->text);
      uint32_t end = pn->name_end > pn->name_start ? pn->name_end : pn->span.end;
      uint32_t start = pn->name_end > pn->name_start ? pn->name_start : pn->span.start;
      ozni_sema_diag(s, OZNI_D_NAM_partTraitClash, file, start, end, &arg, 1);
    }
  }
}

void ozni_sema_load_rules(sema *s) {
  s->wrules = ozni_table_new(s->c->arena, sizeof(wrule));
  if (s->wrules == nullptr) {
    s->c->oom = true;
    return;
  }
  for (int pass = 0; pass < 2; pass++) {
    for (ozni_index mi = 0; mi < ozni_table_count(s->pr->modules); mi++) {
      const ozni_module *m = mod_at(s, mi);
      if (m->is_std != (pass == 0)) {
        continue;
      }
      for (ozni_index d = nd(s, m->file, m->root)->first; d != 0; d = nd(s, m->file, d)->next) {
        const ozni_node *dn = nd(s, m->file, d);
        ozni_index after = dn->kind == OZNI_N_Rule && !ozni_project_reserved(s->pr, m, dn) ? dn->first : 0;
        if (after == 0 || nd(s, m->file, after)->kind != OZNI_N_TypeRef) {
          continue;
        }
        wrule r = {m->file, d, nd(s, m->file, after)->text, false};
        for (ozni_index c = dn->first; c != 0; c = nd(s, m->file, c)->next) {
          r.fixed = r.fixed || (nd(s, m->file, c)->kind == OZNI_N_Annotation &&
                                str_is(S(s, nd(s, m->file, c)->text), "fixed"));
        }
        bool done = false;
        for (ozni_index k = 0; k < ozni_table_count(s->wrules) && !done; k++) {
          wrule *old = ozni_table_at(s->wrules, k);
          if (old->after != r.after) {
            continue;
          }
          done = true;
          if (old->fixed) {
            ozni_str arg = S(s, r.after);
            bool allergen = str_is(arg, LANG(Allergen));
            diag_node(s, allergen ? OZNI_D_SAF_allergen : OZNI_D_SAF_unwashedHazard, m->file, nd(s, m->file, after),
                      &arg, 1);
          } else {
            *old = r;
          }
        }
        if (!done && !ozni_table_push(s->wrules, &r, nullptr)) {
          s->c->oom = true;
        }
      }
    }
  }
}

ozni_str ozni_sema_check_form(sema *s, ozni_index file, const ozni_node *cn) {
  const ozni_node *expr = cn->first != 0 ? nd(s, file, cn->first) : nullptr;
  if (expr == nullptr) {
    return (ozni_str){"", 0};
  }
  ozni_str op = expr->kind == OZNI_N_Binary ? S(s, expr->text) : src_text(s, file, expr);
  if (!str_is(op, "<") && !str_is(op, "<=") && !str_is(op, ">") && !str_is(op, ">=")) {
    return op;
  }
  ozni_str sev = S(s, cn->text3);
  if (cn->text3 != 0 && !str_is(sev, "warn") && !str_is(sev, "info") && !str_is(sev, "error")) {
    return sev;
  }
  return (ozni_str){nullptr, 0};
}

static void check_codes(sema *s, bool std) {
  ozni_table *seen = ozni_table_new(s->c->arena, sizeof(ozni_index));
  if (seen == nullptr) {
    s->c->oom = true;
    return;
  }
  for (ozni_index mi = 0; mi < ozni_table_count(s->pr->modules); mi++) {
    const ozni_module *m = mod_at(s, mi);
    if (m->is_std != std) {
      continue;
    }
    for (ozni_index d = nd(s, m->file, m->root)->first; d != 0; d = nd(s, m->file, d)->next) {
      ozni_node_kind kind = nd(s, m->file, d)->kind;
      if ((kind != OZNI_N_Type && kind != OZNI_N_Dish) || (!std && ozni_project_reserved(s->pr, m, nd(s, m->file, d)))) {
        continue;
      }
      for (ozni_index c = nd(s, m->file, d)->first; c != 0; c = nd(s, m->file, c)->next) {
        const ozni_node *cn = nd(s, m->file, c);
        if (cn->kind != OZNI_N_Check) {
          continue;
        }
        ozni_diag_id id;
        if (cn->text2 == 0 || (std && !ozni_diag_lookup(S(s, cn->text2).p, S(s, cn->text2).len, &id))) {
          ozni_str args[2] = {S(s, nd(s, m->file, d)->text), cn->text2 != 0 ? S(s, cn->text2) : (ozni_str){"none", 4}};
          diag_node(s, OZNI_D_TYP_checkCode, m->file, cn, args, 2);
          continue;
        }
        ozni_str form = ozni_sema_check_form(s, m->file, cn);
        if (form.p != nullptr) {
          ozni_str args[2] = {S(s, cn->text), form};
          diag_node(s, OZNI_D_TYP_checkForm, m->file, cn, args, 2);
        }
        for (ozni_index o = form.p == nullptr && kind == OZNI_N_Dish ? nd(s, m->file, cn->first)->first : 0; o != 0;
             o = nd(s, m->file, o)->next) {
          if (ozni_sema_dish_operand(s, m->file, o) == READ_NONE) {
            ozni_str args[2] = {S(s, cn->text), src_text(s, m->file, nd(s, m->file, o))};
            diag_node(s, OZNI_D_TYP_checkForm, m->file, cn, args, 2);
          }
        }
        if (std) {
          continue;
        }
        ozni_str code = S(s, cn->text2);
        bool shape = code.len == 6;
        for (uint32_t k = 0; shape && k < 6; k++) {
          shape = k < 3 ? code.p[k] >= 'A' && code.p[k] <= 'Z' : code.p[k] >= '0' && code.p[k] <= '9';
        }
        bool duplicate = false;
        for (ozni_index k = 0; k < ozni_table_count(seen); k++) {
          duplicate = duplicate || *(const ozni_index *)ozni_table_get(seen, k) == cn->text2;
        }
        if (duplicate || ozni_diag_lookup(code.p, code.len, &id)) {
          diag_node(s, OZNI_D_PKG_checkCodeDuplicate, m->file, cn, &code, 1);
        } else if (!shape || code.p[3] != '9') {
          diag_node(s, OZNI_D_PKG_checkCodeRange, m->file, cn, &code, 1);
        }
        if (!duplicate && !ozni_table_push(seen, &cn->text2, nullptr)) {
          s->c->oom = true;
        }
      }
    }
  }
}

bool ozni_sema_quantity_param(sema *s, ozni_index afile, ozni_index pnode) {
  ozni_index ptype = field_type_node(s, afile, pnode), range, ef, en;
  if (ptype == 0) {
    return false;
  }
  const ozni_node *bn = nd(s, afile, ozni_sema_base_type(s, afile, ptype, &range));
  return bn->kind == OZNI_N_TypeRef &&
         (ozni_sema_dim_index(s, bn->text) >= 0 ||
          (ozni_sema_find_from(s, afile, bn->text, &ef, &en) && nd(s, ef, en)->kind == OZNI_N_Enum));
}

static bool unstated_arg_ok(sema *s, ozni_index file, const ozni_node *call, ozni_index arg) {
  ozni_index cname = call->first != 0 ? ozni_sema_callee_name(s, file, call->first) : 0, afile, anode;
  if (cname == 0 || !ozni_sema_find_def(s, cname, &afile, &anode)) {
    return false;
  }
  const ozni_node *act = nd(s, afile, anode);
  if (act->kind != OZNI_N_Action) {
    return false;
  }
  ozni_index pnodes[32];
  bool set[32];
  uint32_t np = 0, pos = 0;
  for (ozni_index c = act->first; c != 0; c = nd(s, afile, c)->next) {
    if (nd(s, afile, c)->kind == OZNI_N_Param && np == OZNI_LV_actionParams) {
      ozni_limit_hit(s->c, OZNI_LI_actionParams);
      break;
    }
    if (nd(s, afile, c)->kind == OZNI_N_Param) {
      set[np] = false;
      pnodes[np++] = c;
    }
  }
  for (ozni_index a = nd(s, file, call->first)->next; a != 0; a = nd(s, file, a)->next) {
    const ozni_node *an = nd(s, file, a);
    if (an->kind == OZNI_N_Annotation) {
      continue;
    }
    uint32_t k = np;
    if (an->kind == OZNI_N_NamedArg) {
      for (uint32_t j = 0; j < np && !str_is(S(s, an->text), "until"); j++) {
        if (k == np && !set[j] && nd(s, afile, pnodes[j])->text == an->text) {
          k = j;
        }
      }
    } else {
      while (pos < np && set[pos]) {
        pos++;
      }
      k = pos < np ? pos++ : np;
    }
    if (k < np) {
      set[k] = true;
    }
    if (a == arg) {
      return k < np && ozni_sema_quantity_param(s, afile, pnodes[k]);
    }
  }
  return false;
}

static bool unstated_ok(sema *s, ozni_index file, ozni_index node, ozni_index parent, ozni_index grand, bool body) {
  const ozni_node *n = nd(s, file, node);
  if (n->kind == OZNI_N_Item) {
    return true;
  }
  if (n->kind == OZNI_N_Default && parent != 0 && grand != 0) {
    const ozni_node *pn = nd(s, file, parent);
    return pn->kind == OZNI_N_Param && str_is(S(s, pn->text), "servings") && nd(s, file, grand)->kind == OZNI_N_Recipe;
  }
  if (!body) {
    return false;
  }
  if (n->kind == OZNI_N_NamedArg && parent != 0 && nd(s, file, parent)->kind == OZNI_N_Call) {
    return !str_is(S(s, n->text), "until") && unstated_arg_ok(s, file, nd(s, file, parent), node);
  }
  return false;
}

static void check_unstated(sema *s, ozni_index file, ozni_index node, ozni_index parent, ozni_index grand, bool body,
                           uint32_t depth) {
  const ozni_node *n = nd(s, file, node);
  if (depth > 512) {
    return;
  }
  for (ozni_index c = n->first; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *cn = nd(s, file, c);
    if (cn->kind == OZNI_N_Module) {
      continue;
    }
    if (cn->kind == OZNI_N_Unstated) {
      bool ok = n->kind == OZNI_N_Call && body ? c != n->first && unstated_arg_ok(s, file, n, c)
                                               : unstated_ok(s, file, node, parent, grand, body);
      if (!ok) {
        diag_node(s, OZNI_D_TYP_unstatedPlace, file, cn, nullptr, 0);
      }
      continue;
    }
    bool inner = body || (n->kind == OZNI_N_Recipe && cn->kind == OZNI_N_Block);
    check_unstated(s, file, c, node, parent, inner, depth + 1);
  }
}

static void check_mark_targets(sema *s, ozni_index file, ozni_index node, ozni_index parent, bool in_recipe,
                               uint32_t depth) {
  const ozni_node *n = nd(s, file, node);
  ozni_node_kind pk = parent != 0 ? nd(s, file, parent)->kind : OZNI_N_File;
  if (n->kind == OZNI_N_Annotation && (str_is(S(s, n->text), "lines") || str_is(S(s, n->text), "notRecorded")) &&
      pk != OZNI_N_Recipe) {
    mark_problem(s, file, n, str_is(S(s, n->text), "lines") ? "lines" : "notRecorded", "target");
  } else if (n->kind == OZNI_N_Annotation && str_is(S(s, n->text), "supplied") && !in_recipe) {
    mark_problem(s, file, n, "supplied", "target");
  } else if (n->kind == OZNI_N_Annotation && str_is(S(s, n->text), "cue") && pk != OZNI_N_Enum) {
    mark_problem(s, file, n, "cue", "target");
  }
  for (ozni_index c = n->first; depth < 256 && c != 0; c = nd(s, file, c)->next) {
    check_mark_targets(s, file, c, node, in_recipe || n->kind == OZNI_N_Recipe, depth + 1);
  }
}

static void check_defaults(sema *s, ozni_index file, ozni_index decl, bool runnable) {
  for (ozni_index c = nd(s, file, decl)->first; c != 0; c = nd(s, file, c)->next) {
    if (nd(s, file, c)->kind == OZNI_N_Param) {
      ozni_sema_default_fits(s, file, c, runnable);
    }
  }
}

static bool serve_listed(const ozni_table *serves, ozni_index name) {
  for (ozni_index k = 0; k < ozni_table_count(serves); k++) {
    if (*(const ozni_index *)ozni_table_get(serves, k) == name) {
      return true;
    }
  }
  return false;
}

static void check_serve(sema *s, ozni_index file, const ozni_node *serve, ozni_table *serves) {
  for (ozni_index c = serve->first; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *an = nd(s, file, c);
    if (an->kind != OZNI_N_After) {
      continue;
    }
    if (!serve_listed(serves, an->text)) {
      ozni_str arg = S(s, an->text);
      ozni_sema_diag(s, OZNI_D_NAM_undefined, file, an->name_start, an->name_end, &arg, 1);
    }
    ozni_qty gap;
    ozni_dimvec time = {{0}};
    int dim = dim_named(s, LANG(Time));
    if (dim >= 0) {
      time.e[dim] = 1;
    }
    if (an->first != 0 && ozni_sema_value_qty(s, file, an->first, &gap) && gap.known && !dims_equal(gap.d, time)) {
      ozni_str args[2] = {S(s, ozni_sema_dim_name_text(s, gap.d)), S(s, named(s, LANG(Time)))};
      diag_node(s, OZNI_D_TYP_dimension, file, nd(s, file, an->first), args, 2);
    }
  }
  if (!serve_listed(serves, serve->text) && !ozni_table_push(serves, &serve->text, nullptr)) {
    s->c->oom = true;
  }
}

static void check_serving(sema *s, ozni_index file, ozni_index node, ozni_table *serves, uint32_t depth) {
  const ozni_node *n = nd(s, file, node);
  ozni_str written = S(s, n->text);
  bool plate = n->kind == OZNI_N_Plate, choose = n->kind == OZNI_N_Choose;
  if (n->kind == OZNI_N_Serve) {
    check_serve(s, file, n, serves);
  } else if ((plate || choose) && !str_is(written, "perPerson") && !(plate && str_is(written, "shared"))) {
    ozni_str args[2] = {ozni_sema_word(plate ? "plate" : "choose"), written};
    ozni_sema_diag(s, OZNI_D_TYP_axisValue, file, n->name_start, n->name_end, args, 2);
  }
  for (ozni_index c = n->first; depth < 256 && c != 0; c = nd(s, file, c)->next) {
    check_serving(s, file, c, serves, depth + 1);
  }
}

static bool reversed_written(sema *s, ozni_index mod, ozni_index file, const ozni_node *n) {
  ozni_ival iv;
  if (n->kind == OZNI_N_NumberRange) {
    ozni_str t = S(s, n->text);
    return ozni_sema_ival_parse(t.p, t.len, &iv) && ozni_rat_cmp(iv.lo, iv.hi) > 0;
  }
  if (n->kind == OZNI_N_Quantity) {
    for (ozni_index c = n->first; c != 0; c = nd(s, file, c)->next) {
      ozni_str t = S(s, nd(s, file, c)->text);
      if (nd(s, file, c)->kind == OZNI_N_QtyPart && ozni_sema_ival_parse(t.p, t.len, &iv) &&
          ozni_rat_cmp(iv.lo, iv.hi) > 0) {
        return true;
      }
    }
    return false;
  }
  if (n->kind != OZNI_N_Range || n->first == 0 || nd(s, file, n->first)->next == 0) {
    return false;
  }
  const ozni_node *lo = nd(s, file, n->first), *hi = nd(s, file, lo->next);
  ozni_qty a = {0}, b = {0};
  if (lo->kind == OZNI_N_Number && hi->kind == OZNI_N_Number) {
    ozni_str x = S(s, lo->text), y = S(s, hi->text);
    return ozni_sema_ival_parse(x.p, x.len, &a.v) && ozni_sema_ival_parse(y.p, y.len, &b.v) &&
           ozni_rat_cmp(a.v.lo, b.v.hi) > 0;
  }
  return lo->kind == OZNI_N_Quantity && hi->kind == OZNI_N_Quantity &&
         ozni_sema_qty_of(s, mod, file, n->first, &a, false) && ozni_sema_qty_of(s, mod, file, lo->next, &b, false) &&
         dims_equal(a.d, b.d) && ozni_rat_cmp(a.v.lo, b.v.hi) > 0;
}

static bool data_of_others(sema *s, ozni_index file, const ozni_node *n) {
  bool table = n->kind == OZNI_N_Property && n->first != 0 && nd(s, file, n->first)->kind == OZNI_N_Record;
  return n->kind == OZNI_N_Annotation || table ||
         (n->kind == OZNI_N_Section && str_is(S(s, n->text), "estimates"));
}

static void reversed_in(sema *s, ozni_index mod, ozni_index file, ozni_index node, uint32_t depth) {
  const ozni_node *n = nd(s, file, node);
  if (depth > 256 || data_of_others(s, file, n)) {
    return;
  }
  if (reversed_written(s, mod, file, n)) {
    ozni_str arg = n->kind == OZNI_N_NumberRange ? S(s, n->text) : src_text(s, file, n);
    ozni_sema_diag_once_at(s, OZNI_D_TYP_reversedRange, file, n->span.start, n->span.end, &arg, 1);
    return;
  }
  for (ozni_index c = n->first; c != 0; c = nd(s, file, c)->next) {
    reversed_in(s, mod, file, c, depth + 1);
  }
}

static void reversed_ranges(sema *s) {
  for (ozni_index mi = 0; mi < ozni_table_count(s->pr->modules); mi++) {
    const ozni_module *m = mod_at(s, mi);
    if (!m->is_std && m->file < s->c->nuser) {
      reversed_in(s, mi, m->file, m->root, 0);
    }
  }
}

void ozni_sema_check_definitions(sema *s, bool std) {
  check_codes(s, std);
  if (!std) {
    reversed_ranges(s);
  }
  check_durations(s);
  for (ozni_index mi = 0; mi < ozni_table_count(s->pr->modules); mi++) {
    const ozni_module *m = mod_at(s, mi);
    if (m->is_std != std) {
      continue;
    }
    s->mod = mi;
    check_unstated(s, m->file, m->root, 0, 0, false, 0);
    if (ozni_sema_record_on(s, m)) {
      check_mark_targets(s, m->file, m->root, 0, false, 0);
    }
    for (ozni_index c = nd(s, m->file, m->root)->first; c != 0; c = nd(s, m->file, c)->next) {
      ozni_node_kind k = nd(s, m->file, c)->kind;
      if (k == OZNI_N_Ingredient || k == OZNI_N_Trait) {
        check_part_names(s, m->file, c);
      }
    }
    for (ozni_index d = 0; d < ozni_table_count(m->defs); d++) {
      ozni_index an = def_at(s, mi, d)->node;
      ozni_node_kind k = nd(s, m->file, an)->kind;
      if (k == OZNI_N_Action) {
        ozni_sema_check_list_params(s, m->file, an);
        ozni_sema_check_medium_fields(s, m->file, an);
        ozni_sema_check_effect_shown(s, m->file, an);
      }
      for (ozni_index c = k == OZNI_N_Action ? nd(s, m->file, an)->first : 0; c != 0; c = nd(s, m->file, c)->next) {
        if (nd(s, m->file, c)->kind == OZNI_N_Output && nd(s, m->file, c)->first != 0) {
          ozni_sema_check_output(s, m->file, an, nd(s, m->file, c)->first);
        }
      }
      bool runnable = k == OZNI_N_Recipe || k == OZNI_N_Menu;
      if (k == OZNI_N_Action || k == OZNI_N_Alias || runnable) {
        ozni_sema_check_value_args(s, m->file, an);
      }
      if (k == OZNI_N_Action || runnable) {
        check_defaults(s, m->file, an, runnable);
      }
      ozni_table *serves = runnable ? ozni_table_new(s->c->arena, sizeof(ozni_index)) : nullptr;
      if (serves != nullptr) {
        check_serving(s, m->file, an, serves, 0);
      }
    }
  }
  ozni_sema_check_duplicates(s, std);
}

typedef struct {
  ozni_index file, node;
} reached_ref;

bool ozni_sema_entry_listed(ozni_table *refs, ozni_index file, ozni_index node) {
  for (ozni_index i = 0; i < ozni_table_count(refs); i++) {
    const reached_ref *r = ozni_table_get(refs, i);
    if (r->file == file && r->node == node) {
      return true;
    }
  }
  return false;
}

static void entry_makes(sema *s, ozni_table *refs, ozni_index file, ozni_index node, uint32_t depth) {
  if (depth > 256) {
    return;
  }
  for (ozni_index c = nd(s, file, node)->first; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *cn = nd(s, file, c);
    ozni_index call = cn->kind == OZNI_N_Make ? cn->first : 0;
    ozni_index callee = call != 0 && nd(s, file, call)->kind == OZNI_N_Call ? nd(s, file, call)->first : call;
    ozni_index df, dn;
    ozni_index cname = callee != 0 ? ozni_sema_callee_name(s, file, callee) : 0;
    if (cname != 0 && ozni_sema_find_from(s, file, cname, &df, &dn) &&
        (nd(s, df, dn)->kind == OZNI_N_Recipe || nd(s, df, dn)->kind == OZNI_N_Menu) &&
        !ozni_sema_entry_listed(refs, df, dn)) {
      reached_ref r = {df, dn};
      if (!ozni_table_push(refs, &r, nullptr)) {
        s->c->oom = true;
        return;
      }
    }
    entry_makes(s, refs, file, c, depth + 1);
  }
}

ozni_table *ozni_sema_entry_reached(sema *s) {
  ozni_table *refs = ozni_table_new(s->c->arena, sizeof(reached_ref));
  if (refs == nullptr) {
    s->c->oom = true;
    return nullptr;
  }
  for (ozni_index mi = 0; mi < ozni_table_count(s->pr->modules); mi++) {
    const ozni_module *m = mod_at(s, mi);
    for (ozni_index d = 0; !m->is_std && d < ozni_table_count(m->defs); d++) {
      const ozni_def *e = ozni_table_get(m->defs, d);
      ozni_node_kind k = nd(s, m->file, e->node)->kind;
      if ((k == OZNI_N_Recipe || k == OZNI_N_Menu) && ozni_project_is_entry(s->pr, mi, e->node)) {
        reached_ref r = {m->file, e->node};
        if (!ozni_table_push(refs, &r, nullptr)) {
          s->c->oom = true;
          return nullptr;
        }
      }
    }
  }
  for (ozni_index i = 0; i < ozni_table_count(refs) && !s->c->oom; i++) {
    const reached_ref *r = ozni_table_get(refs, i);
    entry_makes(s, refs, r->file, r->node, 0);
  }
  return refs;
}

static int trail_order(const ozni_ctx *c, ozni_index a, ozni_index b) {
  while (a != b && a != 0 && b != 0) {
    const ozni_trail *x = ozni_table_get(c->trails, a - 1), *y = ozni_table_get(c->trails, b - 1);
    if (x->span.file != y->span.file) {
      return x->span.file < y->span.file ? -1 : 1;
    }
    if (x->span.start != y->span.start) {
      return x->span.start < y->span.start ? -1 : 1;
    }
    if (x->span.end != y->span.end) {
      return x->span.end < y->span.end ? -1 : 1;
    }
    a = x->prev;
    b = y->prev;
  }
  return a == b ? 0 : a == 0 ? -1 : 1;
}

static int said_order(const ozni_ctx *c, ozni_index a, ozni_index b) {
  const ozni_diag *x = ozni_table_get(c->diags, a), *y = ozni_table_get(c->diags, b);
  const uint64_t xs[7] = {x->id, x->span.file, x->span.start, x->span.end, x->nargs, x->code_text, x->name_text};
  const uint64_t ys[7] = {y->id, y->span.file, y->span.start, y->span.end, y->nargs, y->code_text, y->name_text};
  for (uint32_t k = 0; k < 7; k++) {
    if (xs[k] != ys[k]) {
      return xs[k] < ys[k] ? -1 : 1;
    }
  }
  for (uint16_t k = 0; k < x->nargs; k++) {
    ozni_index p = *(const ozni_index *)ozni_table_get(c->diag_args, x->args + k);
    ozni_index q = *(const ozni_index *)ozni_table_get(c->diag_args, y->args + k);
    if (p != q) {
      return p < q ? -1 : 1;
    }
  }
  return 0;
}

static void sort_said(const ozni_ctx *c, ozni_index *v, ozni_index *tmp, size_t n) {
  if (n < 2) {
    return;
  }
  size_t h = n / 2, i = 0, j = h, k = 0;
  sort_said(c, v, tmp, h);
  sort_said(c, v + h, tmp, n - h);
  while (i < h || j < n) {
    int order = i == h ? 1 : j == n ? -1 : said_order(c, v[i], v[j]);
    if (order == 0) {
      const ozni_diag *x = ozni_table_get(c->diags, v[i]), *y = ozni_table_get(c->diags, v[j]);
      order = trail_order(c, x->trail, y->trail);
    }
    tmp[k++] = order <= 0 ? v[i++] : v[j++];
  }
  for (k = 0; k < n; k++) {
    v[k] = tmp[k];
  }
}

void ozni_sema_report_once(ozni_ctx *c) {
  ozni_index n = ozni_table_count(c->diags), kept = 0;
  ozni_index *v = ozni_arena_alloc(c->arena, ((size_t)n + 1) * 2 * sizeof *v);
  bool *again = ozni_arena_alloc(c->arena, (size_t)n + 1);
  if (v == nullptr || again == nullptr) {
    c->oom = true;
    return;
  }
  for (ozni_index i = 0; i < n; i++) {
    v[i] = i;
    again[i] = false;
  }
  sort_said(c, v, v + n, n);
  bool plain = false;
  for (ozni_index i = 0; i < n; i++) {
    const ozni_diag *d = ozni_table_get(c->diags, v[i]);
    if (i == 0 || said_order(c, v[i - 1], v[i]) != 0) {
      plain = d->trail == 0;
      continue;
    }
    const ozni_diag *before = ozni_table_get(c->diags, v[i - 1]);
    again[v[i]] = plain || trail_order(c, before->trail, d->trail) == 0;
  }
  for (ozni_index i = 0; i < n; i++) {
    if (!again[i]) {
      *(ozni_diag *)ozni_table_at(c->diags, kept++) = *(const ozni_diag *)ozni_table_get(c->diags, i);
    }
  }
  ozni_table_truncate(c->diags, kept);
}
