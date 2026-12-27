/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include <string.h>

#include "estimate.h"
#include "render.h"
#include "text.h"

enum { OZNI_DUMP_DEPTH = 1024 };

typedef struct pos {
  uint32_t line;
  uint32_t col;
} pos;

static pos pos_of(const ozni_ctx *c, ozni_index file, uint32_t offset) {
  pos r = {1, 1};
  if (file >= c->nsrcs) {
    return r;
  }
  const ozni_source *s = &c->srcs[file];
  for (uint32_t i = 0; i < offset && i < s->len; i++) {
    if (s->text[i] == '\n') {
      r.line++;
      r.col = 1;
    } else {
      r.col++;
    }
  }
  return r;
}

static void put_span(ozni_buf *b, const ozni_ctx *c, ozni_span sp) {
  pos a = pos_of(c, sp.file, sp.start), e = pos_of(c, sp.file, sp.end);
  ozni_buf_putu(b, a.line);
  ozni_buf_puts(b, ":");
  ozni_buf_putu(b, a.col);
  ozni_buf_puts(b, "-");
  ozni_buf_putu(b, e.line);
  ozni_buf_puts(b, ":");
  ozni_buf_putu(b, e.col);
}

static void put_path(ozni_buf *b, const ozni_ctx *c, ozni_index file) {
  ozni_buf_puts(b, file < c->nsrcs ? c->srcs[file].path : "?");
}

static void put_english(ozni_buf *b, ozni_str name) {
  for (uint32_t i = 0; i < name.len; i++) {
    if (name.p[i] >= 'A' && name.p[i] <= 'Z') {
      char ch = (char)(name.p[i] - 'A' + 'a');
      ozni_buf_put(b, " ", 1);
      ozni_buf_put(b, &ch, 1);
    } else {
      ozni_buf_put(b, name.p + i, 1);
    }
  }
}

static int cmp_str(ozni_str a, ozni_str b) {
  size_t n = a.len < b.len ? a.len : b.len;
  int r = n == 0 ? 0 : memcmp(a.p, b.p, n);
  if (r != 0) {
    return r;
  }
  return a.len < b.len ? -1 : a.len > b.len ? 1 : 0;
}

static int cmp_diag(const ozni_ctx *c, const ozni_diag *x, const ozni_diag *y) {
  if (x->span.file != y->span.file) {
    return x->span.file < y->span.file ? -1 : 1;
  }
  if (x->span.start != y->span.start) {
    return x->span.start < y->span.start ? -1 : 1;
  }
  int r = ozni_strcmp(ozni_diag_code(x->id), ozni_diag_code(y->id));
  if (r != 0) {
    return r;
  }
  for (uint16_t i = 0; i < x->nargs && i < y->nargs; i++) {
    r = cmp_str(ozni_diag_arg(c, x, i), ozni_diag_arg(c, y, i));
    if (r != 0) {
      return r;
    }
  }
  return x->nargs < y->nargs ? -1 : x->nargs > y->nargs ? 1 : 0;
}

static void sort_diags(const ozni_ctx *c, const ozni_diag **v, const ozni_diag **tmp, size_t n) {
  if (n < 2) {
    return;
  }
  size_t h = n / 2;
  sort_diags(c, v, tmp, h);
  sort_diags(c, v + h, tmp, n - h);
  size_t i = 0, j = h, k = 0;
  while (i < h || j < n) {
    if (j >= n || (i < h && cmp_diag(c, v[i], v[j]) <= 0)) {
      tmp[k++] = v[i++];
    } else {
      tmp[k++] = v[j++];
    }
  }
  memcpy(v, tmp, n * sizeof *v);
}

static void put_text(ozni_buf *b, const ozni_ctx *c, ozni_index text);

static void put_source(ozni_buf *b, const ozni_ctx *c, ozni_span sp) {
  if (sp.file >= c->nsrcs || sp.end < sp.start) {
    return;
  }
  const ozni_source *src = &c->srcs[sp.file];
  uint32_t line_start = sp.start;
  while (line_start > 0 && src->text[line_start - 1] != '\n') {
    line_start--;
  }
  uint32_t line_end = sp.start;
  while (line_end < src->len && src->text[line_end] != '\n') {
    line_end++;
  }
  pos a = pos_of(c, sp.file, sp.start);
  ozni_buf_puts(b, "--> ");
  put_path(b, c, sp.file);
  ozni_buf_puts(b, ":");
  ozni_buf_putu(b, a.line);
  ozni_buf_puts(b, "\n | ");
  ozni_buf_put(b, src->text + line_start, line_end - line_start);
  ozni_buf_puts(b, "\n | ");
  for (uint32_t i = line_start; i < sp.start && i < src->len; i++) {
    ozni_buf_puts(b, src->text[i] == '\t' ? "\t" : " ");
  }
  uint32_t width = sp.end > sp.start ? sp.end - sp.start : 1;
  if (sp.end > line_end) {
    width = line_end > sp.start ? line_end - sp.start : 1;
  }
  ozni_buf_puts(b, "^");
  for (uint32_t i = 1; i < width; i++) {
    ozni_buf_puts(b, "~");
  }
  ozni_buf_puts(b, "\n");
}

static const char *severity_word(ozni_severity s) {
  switch (s) {
  case OZNI_SEV_ERROR:
    return "error";
  case OZNI_SEV_WARNING:
    return "warning";
  case OZNI_SEV_INFO:
    return "info";
  }
  return "error";
}

bool ozni_render_check(ozni_ctx *c, ozni_buf *b, bool *has_errors) {
  ozni_index n = ozni_table_count(c->diags);
  const ozni_diag **v = ozni_arena_alloc(c->arena, (n + 1) * sizeof *v * 2);
  if (v == nullptr) {
    return false;
  }
  for (ozni_index i = 0; i < n; i++) {
    v[i] = ozni_table_get(c->diags, i);
  }
  sort_diags(c, v, v + n, n);
  uint64_t counts[3] = {0, 0, 0};
  for (ozni_index i = 0; i < n; i++) {
    const ozni_diag *d = v[i];
    if (d->hidden) {
      continue;
    }
    counts[d->severity]++;
    ozni_buf_puts(b, severity_word(d->severity));
    ozni_buf_puts(b, " ");
    if (d->code_text != 0) {
      put_text(b, c, d->code_text - 1);
      ozni_buf_puts(b, " ");
      put_text(b, c, d->name_text - 1);
    } else {
      ozni_buf_puts(b, ozni_diag_code(d->id));
      ozni_buf_puts(b, " ");
      ozni_buf_puts(b, ozni_diag_name(d->id));
    }
    ozni_buf_puts(b, " ");
    put_path(b, c, d->span.file);
    ozni_buf_puts(b, ":");
    put_span(b, c, d->span);
    if (d->nargs > 0) {
      ozni_buf_puts(b, " args=[");
      for (uint16_t k = 0; k < d->nargs; k++) {
        ozni_str s = ozni_diag_arg(c, d, k);
        if (k > 0) {
          ozni_buf_puts(b, ", ");
        }
        ozni_buf_json(b, s.p, s.len);
      }
      ozni_buf_puts(b, "]");
    }
    for (ozni_index t = d->trail; t != 0;) {
      const ozni_trail *e = ozni_table_get(c->trails, t - 1);
      if (e == nullptr) {
        break;
      }
      if (t == d->trail) {
        ozni_buf_puts(b, e->kind == OZNI_REL_FIRST_USE ? " firstUse " : " via ");
      } else {
        ozni_buf_puts(b, ", ");
      }
      put_path(b, c, e->span.file);
      ozni_buf_puts(b, ":");
      put_span(b, c, e->span);
      t = e->prev;
    }
    if (c->set.fixes && d->fix != 0) {
      ozni_buf_puts(b, " fixes=[");
      ozni_str fx = ozni_intern_get(c->names, d->fix - 1);
      ozni_buf_json(b, fx.p, fx.len);
      ozni_buf_puts(b, "]");
    }
    ozni_buf_puts(b, ": ");
    const char *name = ozni_diag_name(d->id);
    put_english(b, d->name_text != 0 ? ozni_intern_get(c->names, d->name_text - 1)
                                     : (ozni_str){name, (uint32_t)strlen(name)});
    ozni_buf_puts(b, "\n");
    put_source(b, c, d->span);
  }
  *has_errors = counts[OZNI_SEV_ERROR] > 0;
  ozni_estimates_line(c, b);
  ozni_buf_puts(b, *has_errors ? "result error errors=" : "result ok errors=");
  ozni_buf_putu(b, counts[OZNI_SEV_ERROR]);
  ozni_buf_puts(b, " warnings=");
  ozni_buf_putu(b, counts[OZNI_SEV_WARNING]);
  ozni_buf_puts(b, " infos=");
  ozni_buf_putu(b, counts[OZNI_SEV_INFO]);
  ozni_buf_puts(b, "\n");
  return !b->failed;
}

static void put_text(ozni_buf *b, const ozni_ctx *c, ozni_index text) {
  ozni_str s = ozni_intern_get(c->names, text);
  ozni_buf_put(b, s.p, s.len);
}

#ifndef OZEN_VERSION
#define OZEN_VERSION "0.0.0"
#endif

static void put_json_pos(ozni_buf *b, pos p) {
  ozni_buf_puts(b, "{\"line\":");
  ozni_buf_putu(b, p.line);
  ozni_buf_puts(b, ",\"column\":");
  ozni_buf_putu(b, p.col);
  ozni_buf_puts(b, "}");
}

static void put_json_span(ozni_buf *b, const ozni_ctx *c, ozni_span sp) {
  ozni_buf_puts(b, "{\"file\":");
  ozni_buf_putu(b, sp.file);
  ozni_buf_puts(b, ",\"start\":");
  put_json_pos(b, pos_of(c, sp.file, sp.start));
  ozni_buf_puts(b, ",\"end\":");
  put_json_pos(b, pos_of(c, sp.file, sp.end));
  ozni_buf_puts(b, "}");
}

bool ozni_render_result_head(ozni_ctx *c, ozni_buf *b, bool *has_errors) {
  ozni_index n = ozni_table_count(c->diags);
  const ozni_diag **v = ozni_arena_alloc(c->arena, (n + 1) * sizeof *v * 2);
  if (v == nullptr) {
    return false;
  }
  for (ozni_index i = 0; i < n; i++) {
    v[i] = ozni_table_get(c->diags, i);
  }
  sort_diags(c, v, v + n, n);
  uint64_t counts[3] = {0, 0, 0};
  for (ozni_index i = 0; i < n; i++) {
    counts[v[i]->severity] += v[i]->hidden ? 0 : 1;
  }
  *has_errors = counts[OZNI_SEV_ERROR] > 0;
  ozni_buf_puts(b, "{\"schemaVersion\":3,\"ozenVersion\":\"" OZEN_VERSION "\",\"level\":");
  ozni_buf_putu(b, (uint64_t)(c->level < 0 ? 0 : c->level));
  ozni_buf_puts(b, ",\"entry\":");
  if (c->set.entry != nullptr) {
    ozni_buf_json(b, c->set.entry, strlen(c->set.entry));
  } else {
    ozni_buf_puts(b, "null");
  }
  ozni_buf_puts(b, ",\"files\":[");
  for (size_t f = 0; f < c->nuser; f++) {
    ozni_buf_puts(b, f == 0 ? "" : ",");
    ozni_buf_json(b, c->srcs[f].path, strlen(c->srcs[f].path));
  }
  ozni_buf_puts(b, "],\"estimates\":");
  ozni_estimates_json(c, b);
  ozni_buf_puts(b, *has_errors ? ",\"outcome\":{\"status\":\"error\",\"errors\":" : ",\"outcome\":{\"status\":\"ok\",\"errors\":");
  ozni_buf_putu(b, counts[OZNI_SEV_ERROR]);
  ozni_buf_puts(b, ",\"warnings\":");
  ozni_buf_putu(b, counts[OZNI_SEV_WARNING]);
  ozni_buf_puts(b, ",\"infos\":");
  ozni_buf_putu(b, counts[OZNI_SEV_INFO]);
  ozni_buf_puts(b, "},\"diagnostics\":[");
  bool first = true;
  for (ozni_index i = 0; i < n; i++) {
    const ozni_diag *d = v[i];
    if (d->hidden) {
      continue;
    }
    ozni_buf_puts(b, first ? "{\"code\":\"" : ",{\"code\":\"");
    first = false;
    if (d->code_text != 0) {
      put_text(b, c, d->code_text - 1);
    } else {
      ozni_buf_puts(b, ozni_diag_code(d->id));
    }
    ozni_buf_puts(b, "\",\"name\":\"");
    if (d->name_text != 0) {
      put_text(b, c, d->name_text - 1);
    } else {
      ozni_buf_puts(b, ozni_diag_name(d->id));
    }
    ozni_buf_puts(b, "\",\"category\":\"");
    const char *code = d->code_text != 0 ? nullptr : ozni_diag_code(d->id);
    if (code != nullptr) {
      ozni_buf_put(b, code, 3);
    } else {
      ozni_str ct = ozni_intern_get(c->names, d->code_text - 1);
      uint32_t at = ozni_diag_code_start(ct.p, ct.len);
      ozni_buf_put(b, ct.p + at, ct.len - at < 3 ? ct.len - at : 3);
    }
    ozni_buf_puts(b, "\",\"severity\":\"");
    ozni_buf_puts(b, severity_word(d->severity));
    ozni_buf_puts(b, "\",\"defaultSeverity\":\"");
    ozni_buf_puts(b, severity_word(d->code_text != 0 ? d->severity : ozni_diag_default_severity(d->id)));
    ozni_buf_puts(b, "\",\"span\":");
    put_json_span(b, c, d->span);
    ozni_buf_puts(b, ",\"args\":[");
    for (uint16_t k = 0; k < d->nargs; k++) {
      ozni_str s = ozni_diag_arg(c, d, k);
      ozni_buf_puts(b, k == 0 ? "" : ",");
      ozni_buf_json(b, s.p, s.len);
    }
    ozni_buf_puts(b, "],\"related\":[");
    for (ozni_index t = d->trail; t != 0;) {
      const ozni_trail *e = ozni_table_get(c->trails, t - 1);
      if (e == nullptr) {
        break;
      }
      ozni_buf_puts(b, t == d->trail ? "{\"kind\":\"" : ",{\"kind\":\"");
      ozni_buf_puts(b, e->kind == OZNI_REL_FIRST_USE ? "firstUse" : "via");
      ozni_buf_puts(b, "\",\"span\":");
      put_json_span(b, c, e->span);
      ozni_buf_puts(b, "}");
      t = e->prev;
    }
    ozni_buf_puts(b, "],\"fixes\":[");
    if (d->fix != 0) {
      ozni_str fx = ozni_intern_get(c->names, d->fix - 1);
      ozni_span at = d->fix_span.end > d->fix_span.start ? d->fix_span : d->span;
      ozni_buf_puts(b, "{\"span\":");
      put_json_span(b, c, at);
      ozni_buf_puts(b, ",\"replacement\":");
      ozni_buf_json(b, fx.p, fx.len);
      ozni_buf_puts(b, "}");
    }
    ozni_buf_puts(b, "]}");
  }
  ozni_buf_puts(b, "]");
  return !b->failed;
}

static void dump(const ozni_ctx *c, const ozni_ast *ast, ozni_index i, unsigned depth, unsigned flags, ozni_buf *b) {
  const ozni_node *n = ozni_node_get(ast, i);
  if (n == nullptr || b->failed) {
    return;
  }
  if (depth > OZNI_DUMP_DEPTH) {
    for (unsigned k = 0; k < depth; k++) {
      ozni_buf_puts(b, "  ");
    }
    ozni_buf_puts(b, "...\n");
    return;
  }
  for (unsigned k = 0; k < depth; k++) {
    ozni_buf_puts(b, "  ");
  }
  ozni_buf_puts(b, n->local ? "local " : "");
  ozni_buf_puts(b, ozni_node_kind_name(n->kind));
  ozni_index child = n->first;
  if (n->kind == OZNI_N_String || n->kind == OZNI_N_MlString) {
    ozni_str s = ozni_intern_get(c->names, n->text);
    ozni_buf_puts(b, " ");
    ozni_buf_ozen_string(b, s.p, s.len);
  } else if (n->kind == OZNI_N_Check) {
    if (n->text2 != 0) {
      ozni_buf_puts(b, " ");
      put_text(b, c, n->text2);
    }
    ozni_buf_puts(b, " ");
    put_text(b, c, n->text);
    if (n->text3 != 0) {
      ozni_buf_puts(b, " else ");
      put_text(b, c, n->text3);
    }
  } else if (n->kind == OZNI_N_BundleFrom) {
    ozni_buf_puts(b, " ");
    put_text(b, c, n->text);
    ozni_str s = ozni_intern_get(c->names, n->text2);
    ozni_buf_puts(b, " ");
    ozni_buf_ozen_string(b, s.p, s.len);
  } else if (n->kind == OZNI_N_LetTuple) {
    while (child != 0 && ozni_node_get(ast, child)->kind == OZNI_N_BindName) {
      ozni_buf_puts(b, " ");
      put_text(b, c, ozni_node_get(ast, child)->text);
      child = ozni_node_get(ast, child)->next;
    }
  } else if (n->kind == OZNI_N_Quantity) {
    while (child != 0 && ozni_node_get(ast, child)->kind == OZNI_N_QtyPart) {
      const ozni_node *q = ozni_node_get(ast, child);
      ozni_buf_puts(b, " ");
      put_text(b, c, q->text);
      ozni_buf_puts(b, " ");
      put_text(b, c, q->text2);
      child = q->next;
    }
  } else {
    if (n->text != 0) {
      ozni_buf_puts(b, " ");
      put_text(b, c, n->text);
    }
    if (n->text2 != 0) {
      ozni_buf_puts(b, " ");
      put_text(b, c, n->text2);
    }
  }
  if ((flags & OZNI_AST_SPANS) != 0 && n->kind != OZNI_N_File) {
    ozni_buf_puts(b, " ");
    put_span(b, c, n->span);
  }
  ozni_buf_puts(b, "\n");
  for (; child != 0; child = ozni_node_get(ast, child)->next) {
    dump(c, ast, child, depth + 1, flags, b);
  }
}

bool ozni_render_ast(const ozni_ctx *c, const ozni_ast *ast, unsigned flags, ozni_buf *b) {
  if ((flags & OZNI_AST_RULES) != 0) {
    const char *names[OZNI_R_COUNT];
    size_t n = 0;
    for (unsigned r = 0; r < OZNI_R_COUNT; r++) {
      if ((ast->rules[r / 8] & (1u << (r % 8))) != 0) {
        names[n++] = ozni_rule_name((ozni_rule)r);
      }
    }
    for (size_t i = 1; i < n; i++) {
      const char *x = names[i];
      size_t j = i;
      while (j > 0 && ozni_strcmp(names[j - 1], x) > 0) {
        names[j] = names[j - 1];
        j--;
      }
      names[j] = x;
    }
    for (size_t i = 0; i < n; i++) {
      ozni_buf_puts(b, names[i]);
      ozni_buf_puts(b, "\n");
    }
    return !b->failed;
  }
  dump(c, ast, ast->root, 0, flags, b);
  return !b->failed;
}
