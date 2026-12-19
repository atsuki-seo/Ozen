/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include <string.h>

#include "estimate.h"
#include "lang.h"
#include "sema.h"
#include "sema_int.h"
#include "text.h"

static const char *const origin_names[] = {"null",     "stated",     "statedVague", "unstated",
                                            "supplied", "definition", "estimate"};

static void put_location(sema *s, ozni_buf *b, ozni_index file, ozni_index loc) {
  if (loc != 0 && nd(s, file, loc)->kind == OZNI_N_String) {
    ozni_str text = src_text(s, file, nd(s, file, loc));
    ozni_buf_puts(b, " location=");
    ozni_buf_put(b, text.p, text.len);
  }
}

static void put_positions(sema *s, ozni_buf *b, ozni_index file, ozni_index node, ozni_index dsrc, bool header) {
  uint32_t n;
  const position *ps = ozni_sema_positions(s, file, node, &n);
  for (uint32_t i = 0; i < n; i++) {
    ozni_buf_puts(b, i == 0 ? " at " : ",");
    if (ps[i].src != 0 && ps[i].src != dsrc) {
      ozni_str sn = S(s, ps[i].src);
      ozni_buf_put(b, sn.p, sn.len);
      ozni_buf_puts(b, ".");
    }
    ozni_buf_puts(b, ozni_sema_part_names[ps[i].part]);
    ozni_buf_puts(b, ":");
    ozni_buf_putu(b, ps[i].lo);
    if (ps[i].hi != ps[i].lo) {
      ozni_buf_puts(b, "..");
      ozni_buf_putu(b, ps[i].hi);
    }
  }
  for (ozni_index c = header ? 0 : nd(s, file, node)->first; c != 0; c = nd(s, file, c)->next) {
    for (ozni_index a = is_annotation(s, file, c, "source") ? nd(s, file, c)->first : 0; a != 0;
         a = nd(s, file, a)->next) {
      if (nd(s, file, a)->kind == OZNI_N_NamedArg && str_is(S(s, nd(s, file, a)->text), "location")) {
        put_location(s, b, file, nd(s, file, a)->first);
      }
    }
  }
}

static uint8_t slot_origin(sema *s, ozni_index k, const rslot *r, ozni_index *ann, int *kind) {
  *ann = 0;
  uint8_t origin = ozni_estimate_slot(s, k) ? RO_ESTIMATE : r->origin;
  if (r->src == 0) {
    return origin;
  }
  bool allowed = false;
  ozni_index found = 0;
  if (r->slot == RS_SERVINGS) {
    found = ozni_sema_supplied_mark(s, r->file, r->src, ST_HEADER, kind);
    allowed = found != 0 && *kind == SK_SERVINGS && origin == RO_STATED;
  } else if (r->slot == RS_INGREDIENT) {
    found = ozni_sema_supplied_mark(s, r->file, r->src, ST_LINE, kind);
    allowed = found != 0 && (*kind == SK_INGREDIENT || *kind == SK_OTHER);
  } else if (r->slot == RS_AMOUNT) {
    found = ozni_sema_supplied_mark(s, r->file, r->src, ST_LINE, kind);
    allowed = found != 0 && origin == RO_STATED;
  } else if (r->slot == RS_STEP) {
    found = ozni_sema_supplied_mark(s, r->file, r->src, ST_STEP, kind);
    allowed = found != 0 && (*kind == SK_IMPLIED || *kind == SK_OTHER);
  }
  if (!allowed) {
    return origin;
  }
  *ann = found;
  return RO_SUPPLIED;
}

static void put_not_recorded(sema *s, ozni_buf *b, ozni_index file, ozni_index ann) {
  ozni_index kind = 0, reason = 0;
  for (ozni_index a = nd(s, file, ann)->first; a != 0; a = nd(s, file, a)->next) {
    const ozni_node *an = nd(s, file, a);
    if (an->kind == OZNI_N_NamedArg && str_is(S(s, an->text), "kind") && an->first != 0) {
      kind = an->first;
    } else if (an->kind == OZNI_N_NamedArg && str_is(S(s, an->text), "reason") && an->first != 0) {
      reason = an->first;
    }
  }
  ozni_buf_puts(b, " ");
  if (kind != 0) {
    ozni_str k = src_text(s, file, nd(s, file, kind));
    ozni_buf_put(b, k.p, k.len);
  } else {
    ozni_buf_puts(b, "-");
  }
  if (reason != 0) {
    ozni_str r = src_text(s, file, nd(s, file, reason));
    ozni_buf_puts(b, " reason=");
    ozni_buf_put(b, r.p, r.len);
  }
}

static void coverage_text(sema *s, ozni_index file, ozni_index recnode, ozni_buf *out) {
  coverage cv;
  if (!ozni_sema_coverage_of(s, file, recnode, &cv)) {
    return;
  }
  for (int part = 0; part < 4; part++) {
    for (uint64_t line = 1; line <= cv.counts[part] && line <= 10000; line++) {
      uint32_t refs = ozni_sema_line_refs(cv.lines, cv.nlines, cv.dsrc, part, line);
      uint32_t nann = ozni_sema_not_recorded_at(s, file, cv.rec, part, line, nullptr, 0);
      ozni_index *anns = nann != 0 ? ozni_sema_array(s, nann, sizeof *anns) : nullptr;
      nann = anns != nullptr ? ozni_sema_not_recorded_at(s, file, cv.rec, part, line, anns, nann) : 0;
      const char *status = refs > 0 ? "referred" : nann > 0 ? "notRecorded" : "uncovered";
      ozni_buf_puts(out, "  coverage ");
      ozni_buf_puts(out, ozni_sema_part_names[part]);
      ozni_buf_puts(out, " ");
      ozni_buf_putu(out, line);
      ozni_buf_puts(out, " ");
      ozni_buf_puts(out, status);
      ozni_buf_puts(out, " refs=");
      ozni_buf_putu(out, refs);
      for (uint32_t i = 0; i < nann; i++) {
        put_not_recorded(s, out, file, anns[i]);
      }
      ozni_buf_puts(out, "\n");
    }
  }
}

static const char *const slot_names[] = {"servings", "ingredient", "amount", "step", "argument", "duration"};

void ozni_sema_record_dump(sema *s, const ozni_module *m, const ozni_node *n, ozni_buf *b) {
  ozni_str name = S(s, n->text);
  ozni_buf_puts(b, "record ");
  ozni_buf_put(b, name.p, name.len);
  ozni_buf_puts(b, ozni_sema_record_on(s, m) ? " checks=on\n" : " checks=off\n");
  ozni_index dsrc = 0, dloc = 0;
  ozni_sema_default_source(s, m->file, n, &dsrc, &dloc);
  ozni_buf_puts(b, "  source ");
  if (dsrc == 0) {
    ozni_buf_puts(b, "-");
  } else {
    ozni_str sn = S(s, dsrc);
    ozni_buf_put(b, sn.p, sn.len);
    put_location(s, b, m->file, dloc);
  }
  ozni_buf_puts(b, "\n  lines ");
  uint64_t counts[4];
  if (ozni_sema_declared_lines(s, m->file, n, counts)) {
    for (int k = 0; k < 4; k++) {
      ozni_buf_puts(b, k == 0 ? "" : " ");
      ozni_buf_puts(b, ozni_sema_part_names[k]);
      ozni_buf_puts(b, "=");
      ozni_buf_putu(b, counts[k]);
    }
  } else {
    ozni_buf_puts(b, "-");
  }
  ozni_buf_puts(b, "\n");
  for (ozni_index k = 0; k < ozni_table_count(s->recs.rslots); k++) {
    const rslot *r = ozni_table_get(s->recs.rslots, k);
    ozni_buf_puts(b, "  ");
    ozni_buf_puts(b, slot_names[r->slot]);
    if (r->slot == RS_STEP || r->slot == RS_ARGUMENT || r->slot == RS_DURATION) {
      ozni_buf_puts(b, " %");
      ozni_buf_putu(b, r->node);
    }
    ozni_str label = S(s, r->label), pname = S(s, r->name);
    if (r->slot == RS_STEP || r->slot == RS_INGREDIENT || r->slot == RS_AMOUNT) {
      ozni_buf_puts(b, " ");
      ozni_buf_put(b, label.p, label.len);
    } else if (r->slot == RS_ARGUMENT) {
      ozni_buf_puts(b, " ");
      ozni_buf_put(b, pname.p, pname.len);
    }
    ozni_index ann;
    int kind = 0;
    uint8_t origin = slot_origin(s, k, r, &ann, &kind);
    ozni_buf_puts(b, " ");
    ozni_buf_puts(b, origin_names[origin]);
    if (ann != 0) {
      ozni_buf_puts(b, " kind=");
      ozni_buf_puts(b, ozni_sema_supplied_kinds[kind]);
      ozni_str reason =
          src_text(s, r->file, nd(s, r->file, ozni_sema_supplied_reason(s, r->file, nd(s, r->file, ann))));
      ozni_buf_puts(b, " reason=");
      ozni_buf_put(b, reason.p, reason.len);
    }
    if (r->slot != RS_DURATION && r->src != 0) {
      put_positions(s, b, r->file, r->src, dsrc, r->slot == RS_SERVINGS);
    }
    ozni_buf_puts(b, "\n");
  }
  coverage_text(s, m->file, s->eval.entry_node, b);
}

static void json_string_node(sema *s, ozni_buf *b, ozni_index file, ozni_index node) {
  if (node == 0 || nd(s, file, node)->kind != OZNI_N_String) {
    ozni_buf_puts(b, "null");
    return;
  }
  ozni_str v = S(s, nd(s, file, node)->text);
  ozni_buf_json(b, v.p, v.len);
}

static ozni_index line_location(sema *s, ozni_index file, ozni_index node) {
  ozni_index loc = 0;
  for (ozni_index c = nd(s, file, node)->first; c != 0; c = nd(s, file, c)->next) {
    for (ozni_index a = is_annotation(s, file, c, "source") ? nd(s, file, c)->first : 0; a != 0;
         a = nd(s, file, a)->next) {
      if (nd(s, file, a)->kind == OZNI_N_NamedArg && str_is(S(s, nd(s, file, a)->text), "location") && loc == 0) {
        loc = nd(s, file, a)->first;
      }
    }
  }
  return loc;
}

static void json_not_recorded(sema *s, ozni_buf *b, ozni_index file, ozni_index ann) {
  ozni_index kind = 0, reason = 0;
  for (ozni_index a = nd(s, file, ann)->first; a != 0; a = nd(s, file, a)->next) {
    const ozni_node *an = nd(s, file, a);
    if (an->kind == OZNI_N_NamedArg && str_is(S(s, an->text), "kind") && an->first != 0 &&
        nd(s, file, an->first)->kind == OZNI_N_Name &&
        ozni_sema_not_recorded_kind(S(s, nd(s, file, an->first)->text)) >= 0) {
      kind = nd(s, file, an->first)->text;
    } else if (an->kind == OZNI_N_NamedArg && str_is(S(s, an->text), "reason") && an->first != 0) {
      reason = an->first;
    }
  }
  ozni_buf_puts(b, "{\"kind\":");
  ozni_out_json_name(s, b, kind);
  ozni_buf_puts(b, ",\"reason\":");
  json_string_node(s, b, file, reason);
  ozni_buf_puts(b, "}");
}

void ozni_sema_record_json(sema *s, const ozni_module *m, const ozni_node *n) {
  ozni_buf *b = s->c->record_json;
  if (b->len > 0) {
    ozni_buf_puts(b, ",");
  }
  ozni_index file = m->file;
  ozni_buf_puts(b, "{\"dish\":");
  ozni_out_json_name(s, b, n->text);
  ozni_buf_puts(b, ozni_sema_record_on(s, m) ? ",\"checks\":true,\"source\":" : ",\"checks\":false,\"source\":");
  ozni_index dsrc = 0, dloc = 0;
  ozni_sema_default_source(s, file, n, &dsrc, &dloc);
  if (dsrc == 0) {
    ozni_buf_puts(b, "null");
  } else {
    ozni_buf_puts(b, "{\"name\":");
    ozni_out_json_name(s, b, dsrc);
    ozni_buf_puts(b, ",\"location\":");
    json_string_node(s, b, file, dloc);
    ozni_buf_puts(b, "}");
  }
  ozni_buf_puts(b, ",\"lines\":");
  uint64_t counts[4];
  bool lines = ozni_sema_declared_lines(s, file, n, counts);
  for (int k = 0; k < 4; k++) {
    ozni_buf_puts(b, !lines ? (k == 0 ? "null" : "") : k == 0 ? "{\"" : ",\"");
    if (lines) {
      ozni_buf_puts(b, ozni_sema_part_names[k]);
      ozni_buf_puts(b, "\":");
      ozni_buf_putu(b, counts[k]);
    }
  }
  ozni_buf_puts(b, lines ? "},\"slots\":[" : ",\"slots\":[");
  for (ozni_index k = 0; k < ozni_table_count(s->recs.rslots); k++) {
    const rslot *r = ozni_table_get(s->recs.rslots, k);
    ozni_index ann;
    int kind = 0;
    uint8_t origin = slot_origin(s, k, r, &ann, &kind);
    ozni_buf_puts(b, k == 0 ? "{\"slot\":\"" : ",{\"slot\":\"");
    ozni_buf_puts(b, slot_names[r->slot]);
    ozni_buf_puts(b, "\",\"origin\":");
    if (origin == RO_NULL) {
      ozni_buf_puts(b, "null");
    } else {
      ozni_buf_puts(b, "\"");
      ozni_buf_puts(b, origin_names[origin]);
      ozni_buf_puts(b, "\"");
    }
    ozni_buf_puts(b, ",\"positions\":[");
    uint32_t np = 0;
    const position *ps = r->slot != RS_DURATION && r->src != 0 ? ozni_sema_positions(s, r->file, r->src, &np) : nullptr;
    for (uint32_t i = 0; i < np; i++) {
      ozni_buf_puts(b, i == 0 ? "{\"source\":" : ",{\"source\":");
      ozni_out_json_name(s, b, ps[i].src != 0 ? ps[i].src : dsrc);
      ozni_buf_puts(b, ",\"part\":\"");
      ozni_buf_puts(b, ozni_sema_part_names[ps[i].part]);
      ozni_buf_puts(b, "\",\"from\":");
      ozni_buf_putu(b, ps[i].lo);
      ozni_buf_puts(b, ",\"to\":");
      ozni_buf_putu(b, ps[i].hi);
      ozni_buf_puts(b, "}");
    }
    ozni_buf_puts(b, "]");
    if (r->slot != RS_SERVINGS) {
      ozni_buf_puts(b, ",\"label\":");
      ozni_out_json_name(s, b, r->label);
    }
    if (r->slot == RS_STEP || r->slot == RS_ARGUMENT || r->slot == RS_DURATION) {
      ozni_buf_puts(b, ",\"node\":");
      ozni_buf_putu(b, r->node);
    }
    if (r->slot == RS_ARGUMENT) {
      ozni_buf_puts(b, ",\"name\":");
      ozni_out_json_name(s, b, r->name);
    }
    if (ann != 0) {
      ozni_buf_puts(b, ",\"kind\":\"");
      ozni_buf_puts(b, ozni_sema_supplied_kinds[kind]);
      ozni_buf_puts(b, "\",\"reason\":");
      json_string_node(s, b, r->file, ozni_sema_supplied_reason(s, r->file, nd(s, r->file, ann)));
    }
    ozni_index loc = r->slot != RS_DURATION && r->slot != RS_SERVINGS && r->src != 0 ? line_location(s, r->file, r->src) : 0;
    if (loc != 0) {
      ozni_buf_puts(b, ",\"location\":");
      json_string_node(s, b, r->file, loc);
    }
    ozni_buf_puts(b, "}");
  }
  ozni_buf_puts(b, "],\"coverage\":[");
  uint32_t nlines = 0;
  const cover_line *clines = lines ? ozni_sema_cover_lines(s, file, s->eval.entry_node, &nlines) : nullptr;
  bool first = true;
  for (int part = 0; lines && part < 4; part++) {
    for (uint64_t line = 1; line <= counts[part] && line <= 10000; line++) {
      uint32_t refs = ozni_sema_line_refs(clines, nlines, dsrc, part, line);
      uint32_t nann = ozni_sema_not_recorded_at(s, file, n, part, line, nullptr, 0);
      ozni_index *anns = nann != 0 ? ozni_sema_array(s, nann, sizeof *anns) : nullptr;
      nann = anns != nullptr ? ozni_sema_not_recorded_at(s, file, n, part, line, anns, nann) : 0;
      ozni_buf_puts(b, first ? "{\"part\":\"" : ",{\"part\":\"");
      first = false;
      ozni_buf_puts(b, ozni_sema_part_names[part]);
      ozni_buf_puts(b, "\",\"line\":");
      ozni_buf_putu(b, line);
      ozni_buf_puts(b, ",\"refs\":");
      ozni_buf_putu(b, refs);
      ozni_buf_puts(b, refs > 0 ? ",\"status\":\"referred\"" : nann > 0 ? ",\"status\":\"notRecorded\"" : ",\"status\":\"uncovered\"");
      ozni_buf_puts(b, ",\"notRecorded\":[");
      for (uint32_t i = 0; i < nann; i++) {
        ozni_buf_puts(b, i == 0 ? "" : ",");
        json_not_recorded(s, b, file, anns[i]);
      }
      ozni_buf_puts(b, "]}");
    }
  }
  ozni_buf_puts(b, "]}");
}
