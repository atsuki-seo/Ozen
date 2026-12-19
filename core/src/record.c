/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include "keys.h"
#include "sema_int.h"

void ozni_sema_level_assumptions(sema *s, ozni_index file, const ozni_node *entry) {
  uint32_t start, end;
  name_span(entry, S(s, entry->text), &start, &end);
  if (s->config.level < 2) {
    ozni_sema_diag(s, OZNI_D_ASM_unlimitedEquipment, file, start, end, nullptr, 0);
  }
  for (ozni_index c = entry->first; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *cn = nd(s, file, c);
    ozni_index def = cn->kind == OZNI_N_Param && str_is(S(s, cn->text), "servings") ? field_default(s, file, c) : 0;
    ozni_index of;
    bool given = s->config.onode != 0 && ozni_sema_options_value(s, cn->text, &of) != 0;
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
      } else if (an->kind == OZNI_N_NamedArg && str_is(S(s, an->text), FIELD(source_location))) {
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
      if (n++ < cap) {
        out[n - 1] = (position){src, k, lo, hi};
      }
    }
  }
  return n;
}

position *ozni_sema_positions(sema *s, ozni_index file, ozni_index node, uint32_t *n) {
  uint32_t total = ozni_sema_positions_of(s, file, node, nullptr, 0);
  position *ps = ozni_sema_array(s, total, sizeof *ps);
  *n = ps != nullptr ? ozni_sema_positions_of(s, file, node, ps, total) : 0;
  return ps;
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

void ozni_sema_mark_problem(sema *s, ozni_index file, const ozni_node *at, const char *annotation,
                            const char *problem) {
  ozni_str args[2] = {{annotation, (uint32_t)strlen(annotation)}, {problem, (uint32_t)strlen(problem)}};
  diag_node(s, OZNI_D_TYP_recordMark, file, at, args, 2);
}

static bool makes_step(const sema *s, ozni_index file, ozni_index node) {
  for (ozni_index k = 0; s->recs.rslots != nullptr && k < ozni_table_count(s->recs.rslots); k++) {
    const rslot *r = ozni_table_get(s->recs.rslots, k);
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
    uint32_t no;
    const position *other = ozni_sema_positions(s, file, root, &no);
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
  for (ozni_index k = 0; s->recs.rslots != nullptr && k < ozni_table_count(s->recs.rslots); k++) {
    const rslot *r = ozni_table_get(s->recs.rslots, k);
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

cover_line *ozni_sema_cover_lines(sema *s, ozni_index file, ozni_index recnode, uint32_t *n) {
  uint32_t nslots = s->recs.rslots != nullptr ? ozni_table_count(s->recs.rslots) : 0;
  cover_line *out = ozni_sema_array(s, nslots + 1, sizeof *out);
  *n = 0;
  if (out == nullptr) {
    return nullptr;
  }
  out[(*n)++] = (cover_line){file, recnode, nullptr, 0};
  for (ozni_index k = 0; k < nslots; k++) {
    const rslot *r = ozni_table_get(s->recs.rslots, k);
    bool seen = r->src == 0 || r->slot == RS_DURATION;
    for (uint32_t i = 0; !seen && i < *n; i++) {
      seen = out[i].file == r->file && out[i].node == r->src;
    }
    if (!seen) {
      out[(*n)++] = (cover_line){r->file, r->src, nullptr, 0};
    }
  }
  for (uint32_t i = 0; i < *n; i++) {
    out[i].ps = ozni_sema_positions(s, out[i].file, out[i].node, &out[i].nps);
  }
  return out;
}

uint32_t ozni_sema_line_refs(const cover_line *lines, uint32_t nlines, ozni_index dsrc, int part,
                             uint64_t line) {
  uint32_t refs = 0;
  for (uint32_t i = 0; i < nlines; i++) {
    const position *ps = lines[i].ps;
    bool hit = false;
    for (uint32_t j = 0; j < lines[i].nps; j++) {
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
    if (hit && n++ < cap) {
      anns[n - 1] = c;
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
  cv->lines = ozni_sema_cover_lines(s, file, recnode, &cv->nlines);
  return cv->lines != nullptr;
}

void ozni_sema_check_coverage(sema *s, ozni_index file, ozni_index recnode) {
  coverage cv;
  if (!ozni_sema_coverage_of(s, file, recnode, &cv)) {
    return;
  }
  for (int part = 0; part < 4; part++) {
    for (uint64_t line = 1; line <= cv.counts[part] && line <= 10000; line++) {
      uint32_t refs = ozni_sema_line_refs(cv.lines, cv.nlines, cv.dsrc, part, line);
      if (refs > 0 || ozni_sema_not_recorded_at(s, file, cv.rec, part, line, nullptr, 0) > 0) {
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
      uint32_t nmine;
      const position *mine = ozni_sema_positions(s, file, node, &nmine);
      if (!shares_position(s, file, recnode, node, mine, nmine, 0)) {
        problem = "split";
      }
    }
    if (problem != nullptr) {
      ozni_sema_mark_problem(s, file, an, "supplied", problem);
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
        ozni_sema_mark_problem(s, file, an, "lines", "part");
      } else if (an->first == 0 || nd(s, file, an->first)->kind != OZNI_N_Number ||
                 !line_range(s, file, nd(s, file, an->first), &lo, &hi)) {
        ozni_sema_mark_problem(s, file, an->first != 0 ? nd(s, file, an->first) : an, "lines", "number");
      }
    }
  } else if (n->kind == OZNI_N_Annotation && str_is(S(s, n->text), "notRecorded") && header) {
    bool has_kind = false, has_reason = false, other = false;
    for (ozni_index a = n->first; a != 0; a = nd(s, file, a)->next) {
      const ozni_node *an = nd(s, file, a);
      ozni_str arg = an->kind == OZNI_N_NamedArg ? S(s, an->text) : (ozni_str){"", 0};
      uint64_t lo, hi;
      if (an->kind == OZNI_N_NamedArg && str_is(arg, FIELD(source_kind))) {
        has_kind = an->first != 0 && nd(s, file, an->first)->kind == OZNI_N_Name &&
                   ozni_sema_not_recorded_kind(S(s, nd(s, file, an->first)->text)) >= 0;
        other = has_kind && str_is(S(s, nd(s, file, an->first)->text), "other");
      } else if (an->kind == OZNI_N_NamedArg && str_is(arg, "reason")) {
        has_reason = an->first != 0 && nd(s, file, an->first)->kind == OZNI_N_String &&
                     S(s, nd(s, file, an->first)->text).len > 0;
      } else if (an->kind != OZNI_N_NamedArg || part_index(arg) < 0) {
        ozni_sema_mark_problem(s, file, an, "notRecorded", "part");
      } else if (an->first == 0 || !line_range(s, file, nd(s, file, an->first), &lo, &hi) || lo < 1) {
        ozni_sema_mark_problem(s, file, an->first != 0 ? nd(s, file, an->first) : an, "notRecorded", "number");
      } else if (lo > hi) {
        ozni_sema_mark_problem(s, file, nd(s, file, an->first), "notRecorded", "range");
      }
    }
    if (!has_kind) {
      ozni_sema_mark_problem(s, file, n, "notRecorded", "kind");
    } else if (other && !has_reason) {
      ozni_sema_mark_problem(s, file, n, "notRecorded", "reason");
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
      if (an->kind == OZNI_N_NamedArg && str_is(S(s, an->text), FIELD(source_location))) {
        continue;
      }
      uint64_t lo, hi;
      if (an->kind != OZNI_N_NamedArg || part_index(S(s, an->text)) < 0) {
        ozni_sema_mark_problem(s, file, an, "source", "part");
      } else if (an->first == 0 || !line_range(s, file, nd(s, file, an->first), &lo, &hi) || lo < 1) {
        ozni_sema_mark_problem(s, file, an->first != 0 ? nd(s, file, an->first) : an, "source", "number");
      } else if (lo > hi) {
        ozni_sema_mark_problem(s, file, nd(s, file, an->first), "source", "range");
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
