/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include <string.h>

#include "estimate.h"
#include "render.h"
#include "resolve.h"
#include "sema.h"
#include "stdembed.h"
#include "suggest.h"
#include "text.h"

static bool any_error(const ozni_ctx *c) {
  for (ozni_index i = 0; i < ozni_table_count(c->diags); i++) {
    const ozni_diag *d = ozni_table_get(c->diags, i);
    if (d->severity == OZNI_SEV_ERROR) {
      return true;
    }
  }
  return false;
}

static void embedded(ozni_buf *b, const ozni_std_file *files, size_t n) {
  for (size_t k = 0; k < n; k++) {
    ozni_buf_puts(b, "// file: ");
    ozni_buf_puts(b, files[k].path);
    ozni_buf_puts(b, "\n");
    ozni_buf_put(b, files[k].text, files[k].len);
  }
}

char *ozni_run_text(const ozni_allocator *a, const ozni_limits *lim, const ozni_settings *set,
                    const ozni_source *srcs, size_t n, ozni_mode mode, const char *entry, int *has_errors) {
  *has_errors = 0;
  ozni_buf b = {.a = a};
  if (mode == OZNI_MODE_EMBEDDED_STD) {
    embedded(&b, ozni_std_files, ozni_std_file_count);
    return ozni_buf_finish(&b);
  }
  if (mode == OZNI_MODE_EMBEDDED_ESTIMATES) {
    embedded(&b, ozni_estimates_files, ozni_estimates_file_count);
    return ozni_buf_finish(&b);
  }
  if (mode == OZNI_MODE_ANNOTATIONS) {
    ozni_annotation_lines(&b);
    return ozni_buf_finish(&b);
  }
  if (mode == OZNI_MODE_FIELDS) {
    ozni_field_lines(&b);
    return ozni_buf_finish(&b);
  }
  size_t given = mode == OZNI_MODE_STD_CHECK ? 0 : n;
  ozni_ctx c;
  if (!ozni_ctx_init(&c, a, lim, srcs, given)) {
    return nullptr;
  }
  if (set != nullptr) {
    c.set = *set;
  }
  if (entry != nullptr) {
    c.set.entry = entry;
  }
  if (mode == OZNI_MODE_DEFINITIONS) {
    c.set.entry = nullptr;
  }
  bool plain = c.set.entry == nullptr && c.set.target == nullptr;
  bool picks = mode == OZNI_MODE_ENTRY || (mode == OZNI_MODE_ENTRIES && c.set.pick);
  bool strict = mode == OZNI_MODE_ENTRY || (picks && plain);
  ozni_project pr;
  bool loaded = ozni_project_load(&c, srcs, given, &pr);
  if (mode == OZNI_MODE_ENTRIES && plain && !picks) {
    c.set.entry = nullptr;
  }
  if (loaded && !c.oom && !pr.syntax_errors && !c.limit_hit && mode == OZNI_MODE_STD_CHECK) {
    ozni_defcheck(&pr, true);
    ozni_estimate_check(&pr, true);
    loaded = ozni_sema_std(&pr) && ozni_level_names_std(&pr);
  }
  bool steps = mode == OZNI_MODE_STEPS || mode == OZNI_MODE_REQUIRES || mode == OZNI_MODE_IR ||
               mode == OZNI_MODE_SCHEDULE || mode == OZNI_MODE_RECORD;
  bool parsed = loaded && !c.oom && !pr.syntax_errors && !c.limit_hit;
  bool resolved = true;
  if (parsed && (mode == OZNI_MODE_CHECK || steps || mode == OZNI_MODE_DEFINITIONS ||
                 (mode == OZNI_MODE_ENTRIES && !strict) || (strict && !any_error(&c)))) {
    resolved = ozni_project_entry(&pr, picks);
  }
  if (parsed && resolved && (mode == OZNI_MODE_CHECK || steps)) {
    ozni_sema_out what = mode == OZNI_MODE_STEPS      ? OZNI_OUT_STEPS
                         : mode == OZNI_MODE_REQUIRES ? OZNI_OUT_REQUIRES
                         : mode == OZNI_MODE_IR       ? OZNI_OUT_IR
                         : mode == OZNI_MODE_SCHEDULE ? OZNI_OUT_SCHEDULE
                         : mode == OZNI_MODE_RECORD   ? OZNI_OUT_RECORD
                         : c.set.schedule             ? OZNI_OUT_SCHEDULE
                                                      : OZNI_OUT_NONE;
    loaded = ozni_sema_run(&pr, what, steps || c.set.schedule ? &b : nullptr, nullptr);
  }
  if (loaded && !c.oom && (mode == OZNI_MODE_CHECK || steps) && !ozni_apply_levels(&pr)) {
    c.oom = true;
  }
  if (loaded && !c.oom) {
    ozni_suggest_names(&pr);
  }
  if (!loaded || c.oom || ozni_arena_failures(c.arena) > 0 || c.alloc_failures > 0) {
    c.oom = true;
    ozni_diag_add(&c, OZNI_D_MAC_outOfMemory, (ozni_span){0, 0, 0}, 0, nullptr, 0);
  }
  char *out = nullptr;
  bool errors = false;
  bool done = false;
  if (!c.oom && mode == OZNI_MODE_MODULES && !any_error(&c)) {
    done = ozni_render_modules(&pr, &b);
  } else if (!c.oom && mode == OZNI_MODE_DEFINITIONS && !any_error(&c)) {
    done = ozni_render_definitions(&pr, &b);
  } else if (!c.oom && mode == OZNI_MODE_ENTRY && parsed && resolved && !any_error(&c)) {
    done = ozni_render_entry(&pr, &b);
  } else if (!c.oom && mode == OZNI_MODE_ENTRIES && parsed && resolved && (!strict || !any_error(&c))) {
    done = ozni_render_entries(&pr, &b);
  }
  if (done) {
    errors = mode != OZNI_MODE_ENTRIES && any_error(&c);
    out = ozni_buf_finish(&b);
  } else {
    if (!steps || c.oom) {
      ozni_buf_discard(&b);
    }
    if (ozni_render_check(&c, &b, &errors)) {
      out = ozni_buf_finish(&b);
    } else {
      ozni_buf_discard(&b);
    }
  }
  *has_errors = errors;
  ozni_ctx_free(&c);
  return out;
}

char *ozni_run_json(const ozni_allocator *a, const ozni_limits *lim, const ozni_settings *set,
                    const ozni_source *srcs, size_t n, unsigned emit, int *has_errors) {
  *has_errors = 0;
  ozni_ctx c;
  if (!ozni_ctx_init(&c, a, lim, srcs, n)) {
    return nullptr;
  }
  if (set != nullptr) {
    c.set = *set;
  }
  c.set.json = true;
  c.set.api = true;
  ozni_project pr;
  ozni_buf sched = {.a = a}, ir = {.a = a}, steps = {.a = a}, record = {.a = a}, values = {.a = a};
  c.ir_json = (emit & OZNI_EMIT_ir) != 0 ? &ir : nullptr;
  c.steps_json = (emit & OZNI_EMIT_steps) != 0 ? &steps : nullptr;
  c.record_json = (emit & OZNI_EMIT_record) != 0 ? &record : nullptr;
  c.values_json = (emit & OZNI_EMIT_types) != 0 ? &values : nullptr;
  bool loaded = ozni_project_load(&c, srcs, n, &pr);
  if (loaded && !c.oom && !pr.syntax_errors && !c.limit_hit && ozni_project_entry(&pr, c.set.pick)) {
    loaded = ozni_sema_run(&pr, (emit & (OZNI_EMIT_schedule | OZNI_EMIT_steps)) != 0 ? OZNI_OUT_SCHEDULE : OZNI_OUT_NONE, &sched, nullptr);
  }
  if (loaded && !c.oom && !ozni_apply_levels(&pr)) {
    c.oom = true;
  }
  if (loaded && !c.oom) {
    ozni_suggest_names(&pr);
  }
  if (!loaded || c.oom || ozni_arena_failures(c.arena) > 0 || c.alloc_failures > 0) {
    c.oom = true;
    ozni_diag_add(&c, OZNI_D_MAC_outOfMemory, (ozni_span){0, 0, 0}, 0, nullptr, 0);
  }
  ozni_buf b = {.a = a};
  bool errors = false;
  char *out = nullptr;
  if (ozni_render_result_head(&c, &b, &errors)) {
    static const struct {
      ozni_emit bit;
      const char *key;
    } kinds[] = {
#define OZNI_EMIT(name, bit, key) {OZNI_EMIT_##name, key},
#include "emit.def"
#undef OZNI_EMIT
    };
    const ozni_buf *parts[sizeof kinds / sizeof kinds[0]] = {&ir, &sched, &steps, nullptr, nullptr, nullptr, &record};
    for (size_t k = 0; k < sizeof kinds / sizeof kinds[0]; k++) {
      if (parts[k] != nullptr && (emit & kinds[k].bit) != 0) {
        ozni_buf_puts(&b, ",\"");
        ozni_buf_puts(&b, kinds[k].key);
        ozni_buf_puts(&b, "\":[");
        bool ok = !c.oom && !parts[k]->failed && parts[k]->p != nullptr;
        ozni_buf_put(&b, ok ? parts[k]->p : "", ok ? parts[k]->len : 0);
        ozni_buf_puts(&b, "]");
      }
    }
    if (loaded && !c.oom && !pr.syntax_errors && (emit & (OZNI_EMIT_signatures | OZNI_EMIT_definitions | OZNI_EMIT_types)) != 0 &&
        !ozni_render_public(&pr, &b, emit)) {
      b.failed = true;
    }
    if ((emit & OZNI_EMIT_types) != 0) {
      ozni_buf_puts(&b, ",\"values\":[");
      bool ok = !c.oom && !values.failed && values.p != nullptr;
      ozni_buf_put(&b, ok ? values.p : "", ok ? values.len : 0);
      ozni_buf_puts(&b, "]");
    }
    ozni_buf_puts(&b, "}\n");
    out = ozni_buf_finish(&b);
  } else {
    ozni_buf_discard(&b);
  }
  ozni_buf_discard(&sched);
  ozni_buf_discard(&ir);
  ozni_buf_discard(&steps);
  ozni_buf_discard(&record);
  ozni_buf_discard(&values);
  *has_errors = errors;
  ozni_ctx_free(&c);
  return out;
}

char *ozni_format_text(const ozni_allocator *a, const ozni_limits *lim, const ozni_source *src, int *has_errors) {
  ozni_ctx c;
  *has_errors = 0;
  if (!ozni_ctx_init(&c, a, lim, src, 1)) {
    return nullptr;
  }
  ozni_ast ast = {0};
  size_t bad = 0;
  bool admitted = src->len <= lim->input_bytes && ozni_check_utf8(src->text, src->len, &bad);
  bool ok = admitted && ozni_parse(&c, 0, &ast);
  ozni_buf b = {.a = a};
  char *out = nullptr;
  if (ok && ozni_format_ast(&c, &ast, &b)) {
    out = ozni_buf_finish(&b);
  } else {
    ozni_buf_discard(&b);
  }
  *has_errors = !ok || any_error(&c);
  ozni_ctx_free(&c);
  return out;
}

char *ozni_debug_ast_text(const ozni_allocator *a, const ozni_limits *lim, const ozni_source *src,
                          unsigned flags, int *has_errors) {
  ozni_ctx c;
  *has_errors = 0;
  if (!ozni_ctx_init(&c, a, lim, src, 1)) {
    return nullptr;
  }
  ozni_ast ast = {0};
  size_t bad = 0;
  bool admitted = src->len <= lim->input_bytes && ozni_check_utf8(src->text, src->len, &bad);
  if (src->len > lim->input_bytes) {
    ozni_diag_add(&c, OZNI_D_SYN_inputTooLarge, (ozni_span){0, 0, 0}, 0, nullptr, 0);
  } else if (!admitted) {
    ozni_diag_add(&c, OZNI_D_SYN_invalidUtf8, (ozni_span){0, (uint32_t)bad, (uint32_t)bad + 1}, 0, nullptr, 0);
  }
  bool ok = admitted && ozni_parse(&c, 0, &ast);
  ozni_buf b = {.a = a};
  char *out = nullptr;
  if (ok && ozni_render_ast(&c, &ast, flags, &b)) {
    out = ozni_buf_finish(&b);
  } else if (!c.oom && (flags & OZNI_AST_RULES) != 0) {
    ozni_buf_discard(&b);
    out = ozni_buf_finish(&b);
  } else if (!c.oom) {
    ozni_buf_discard(&b);
    bool errors = false;
    if (ozni_render_check(&c, &b, &errors)) {
      out = ozni_buf_finish(&b);
    }
  } else {
    ozni_buf_discard(&b);
  }
  *has_errors = any_error(&c);
  ozni_ctx_free(&c);
  return out;
}

char *ozni_config_text(const ozni_allocator *a, const ozni_limits *lim, const ozni_source *srcs, size_t n,
                       bool options, const char *name, ozni_config_ref *ref) {
  *ref = (ozni_config_ref){0};
  ozni_ctx c;
  if (!ozni_ctx_init(&c, a, lim, srcs, n)) {
    return nullptr;
  }
  ozni_node_kind kind = options ? OZNI_N_Options : OZNI_N_Kitchen;
  size_t want = name != nullptr ? strlen(name) : 0;
  ozni_span span = {0};
  bool partial = false;
  for (ozni_index f = 0; f < n && !c.oom; f++) {
    ozni_ast ast = {0};
    size_t bad = 0;
    if (srcs[f].len > lim->input_bytes || !ozni_check_utf8(srcs[f].text, srcs[f].len, &bad)) {
      partial = true;
      continue;
    }
    if (!ozni_parse(&c, f, &ast)) {
      break;
    }
    for (ozni_index i = ast.root != 0 ? ozni_node_get(&ast, ast.root)->first : 0; i != 0;
         i = ozni_node_get(&ast, i)->next) {
      ozni_index decl = ozni_config_decl(&c, &ast, i, kind);
      if (decl == 0) {
        continue;
      }
      const ozni_node *d = ozni_node_get(&ast, decl);
      ozni_str text = ozni_intern_get(c.names, d->text);
      if (name != nullptr && (text.len != want || memcmp(text.p, name, want) != 0)) {
        continue;
      }
      if (ref->count == 0) {
        ref->file = f;
        span = d->span;
      } else if (ref->count == 1) {
        ref->other = f;
      }
      ref->count++;
    }
  }
  partial = partial || c.limit_hit || ozni_table_count(c.diags) > 0;
  ref->unread = ref->count == 0 && partial;
  ozni_buf b = {.a = a};
  if (!c.oom && ref->count == 1) {
    const char *t = srcs[ref->file].text;
    size_t line = span.start;
    while (line > 0 && t[line - 1] != '\n') {
      line--;
    }
    for (size_t i = 0; i < line; i++) {
      if (t[i] == '\n') {
        ozni_buf_put(&b, "\n", 1);
      }
    }
    for (size_t i = line; i < span.start; i++) {
      ozni_buf_put(&b, " ", 1);
    }
    ozni_buf_put(&b, t + span.start, span.end - span.start);
    ref->len = b.len;
  }
  bool failed = c.oom;
  ozni_ctx_free(&c);
  if (failed) {
    ozni_buf_discard(&b);
    return nullptr;
  }
  return ozni_buf_finish(&b);
}

void ozni_free_text(const ozni_allocator *a, char *text) {
  if (text != nullptr) {
    a->release(a->ctx, text, strlen(text) + 1);
  }
}
