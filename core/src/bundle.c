/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include <string.h>

#include "fields.h"
#include "render.h"
#include "resolve.h"
#include "sema.h"
#include "text.h"

constexpr ozni_index NONE = UINT32_MAX;

typedef struct item {
  ozni_index mod;
  ozni_index node;
} item;

typedef struct bundler {
  ozni_project *pr;
  ozni_ctx *c;
  bool **marked;
  item *work;
  size_t nwork;
  size_t cap;
  ozni_index *stack;
  size_t stack_cap;
} bundler;

static ozni_str str_of(const ozni_ctx *c, ozni_index id) { return ozni_intern_get(c->names, id); }

static ozni_index intern(ozni_ctx *c, const char *s, size_t n) {
  ozni_index id = 0;
  if (!ozni_intern_put(c->names, s, n, &id)) {
    c->oom = true;
  }
  return id;
}

static const ozni_node *nd(const bundler *b, ozni_index file, ozni_index i) {
  return ozni_project_node(b->pr, file, i);
}

static const ozni_module *mod(const bundler *b, ozni_index mi) { return ozni_project_module(b->pr, mi); }

static bool user_module(const bundler *b, ozni_index mi) { return !mod(b, mi)->is_std; }

static ozni_index top_item(const bundler *b, ozni_index mi, ozni_index at) {
  const ozni_module *m = mod(b, mi);
  const ozni_node *n = nd(b, m->file, at);
  for (ozni_index i = nd(b, m->file, m->root)->first; i != 0; i = nd(b, m->file, i)->next) {
    const ozni_node *t = nd(b, m->file, i);
    if (t->span.start <= n->span.start && n->span.end <= t->span.end) {
      return i;
    }
  }
  return 0;
}

static void take(bundler *b, ozni_index mi, ozni_index top) {
  ozni_index file = mod(b, mi)->file;
  if (top == 0 || !user_module(b, mi) || b->marked[file][top] || nd(b, file, top)->kind == OZNI_N_Kitchen ||
      nd(b, file, top)->kind == OZNI_N_Options) {
    return;
  }
  b->marked[file][top] = true;
  if (b->nwork < b->cap) {
    b->work[b->nwork++] = (item){mi, top};
  }
}

static void take_name(bundler *b, ozni_index mi, ozni_index name) {
  size_t n = ozni_project_candidates(b->pr, mi, name, nullptr, nullptr, 0);
  if (n == 0) {
    return;
  }
  ozni_index *mods = ozni_arena_alloc(b->pr->c->arena, (n + 1) * sizeof *mods);
  ozni_index *defs = ozni_arena_alloc(b->pr->c->arena, (n + 1) * sizeof *defs);
  if (mods == nullptr || defs == nullptr) {
    b->pr->c->oom = true;
    return;
  }
  ozni_project_candidates(b->pr, mi, name, mods, defs, n);
  for (size_t k = 0; k < n; k++) {
    const ozni_module *m = mod(b, mods[k]);
    const ozni_def *d = ozni_table_get(m->defs, defs[k]);
    take(b, mods[k], top_item(b, mods[k], d->node));
  }
}

static void scan(bundler *b, item it) {
  ozni_index file = mod(b, it.mod)->file;
  size_t sp = 0;
  b->stack[sp++] = it.node;
  while (sp > 0) {
    const ozni_node *n = nd(b, file, b->stack[--sp]);
    const ozni_index texts[3] = {n->text, n->text2, n->text3};
    for (int k = 0; k < 3; k++) {
      if (texts[k] != 0) {
        take_name(b, it.mod, texts[k]);
      }
    }
    for (ozni_index ch = n->first; ch != 0 && sp < b->stack_cap; ch = nd(b, file, ch)->next) {
      b->stack[sp++] = ch;
    }
  }
}

static bool module_used(const bundler *b, ozni_index mi) {
  const ozni_module *m = mod(b, mi);
  for (ozni_index i = nd(b, m->file, m->root)->first; i != 0; i = nd(b, m->file, i)->next) {
    if (b->marked[m->file][i]) {
      return true;
    }
  }
  return false;
}

/* Extensions, washing rules and checks act on the whole project wherever they are written, so a
   bundle keeps every one of them instead of following names to them. */
static void take_global(bundler *b) {
  for (ozni_index mi = 0; mi < ozni_table_count(b->pr->modules); mi++) {
    const ozni_module *m = mod(b, mi);
    if (!user_module(b, mi)) {
      continue;
    }
    for (ozni_index i = nd(b, m->file, m->root)->first; i != 0; i = nd(b, m->file, i)->next) {
      ozni_node_kind k = nd(b, m->file, i)->kind;
      if (k == OZNI_N_Extend || k == OZNI_N_Rule || k == OZNI_N_Check) {
        take(b, mi, i);
      }
    }
  }
  while (b->nwork > 0) {
    scan(b, b->work[--b->nwork]);
  }
}

#define OZNI_LANG(name, kind, owner, use) static const char *const ITEM_##name = #name;
#include "estimate_items.def"
#undef OZNI_LANG

/* The estimates read their properties by name from the module of each step, so no name in a recipe
   leads to a module's own property; a bundle keeps the ones each kept module would read. */
static void take_estimates(bundler *b) {
  const char *const read[] = {ITEM_riseTime, ITEM_evaporationRate, ITEM_waitLimit};
  for (ozni_index mi = 0; mi < ozni_table_count(b->pr->modules); mi++) {
    if (!user_module(b, mi) || !module_used(b, mi)) {
      continue;
    }
    for (size_t k = 0; k < sizeof read / sizeof read[0]; k++) {
      take_name(b, mi, intern(b->c, read[k], strlen(read[k])));
    }
  }
  while (b->nwork > 0) {
    scan(b, b->work[--b->nwork]);
  }
}

static ozni_index def_top(const bundler *b, ozni_index mi, ozni_index name) {
  ozni_index mods[1], defs[1];
  size_t n = ozni_project_candidates(b->pr, mi, name, mods, defs, 1);
  if (n == 0 || mods[0] != mi) {
    return 0;
  }
  const ozni_def *d = ozni_table_get(mod(b, mi)->defs, defs[0]);
  return top_item(b, mi, d->node);
}

static void put_str(ozni_buf *out, ozni_str s) { ozni_buf_put(out, s.p, s.len); }

static void put_imports(bundler *b, ozni_buf *out, ozni_index mi, const bool *used) {
  const ozni_module *m = mod(b, mi);
  for (ozni_index i = nd(b, m->file, m->root)->first; i != 0; i = nd(b, m->file, i)->next) {
    const ozni_node *imp = nd(b, m->file, i);
    if (imp->kind != OZNI_N_Import) {
      continue;
    }
    ozni_index target = ozni_project_import_target(b->pr, mi, i);
    if (target == NONE || !(mod(b, target)->is_std || used[target])) {
      continue;
    }
    bool names = false, any = false, alias = false;
    for (ozni_index k = imp->first; k != 0; k = nd(b, m->file, k)->next) {
      const ozni_node *in = nd(b, m->file, k);
      names = names || in->kind == OZNI_N_ImportName;
      alias = alias || in->kind == OZNI_N_ImportAlias;
      if (in->kind == OZNI_N_ImportName) {
        ozni_index top = mod(b, target)->is_std ? 1 : def_top(b, target, in->text);
        any = any || (top != 0 && (mod(b, target)->is_std || b->marked[mod(b, target)->file][top]));
      }
    }
    if (names && !any) {
      continue;
    }
    ozni_buf_puts(out, "import ");
    put_str(out, str_of(b->c, imp->text));
    if (names) {
      ozni_buf_puts(out, ".{");
      bool first = true;
      for (ozni_index k = imp->first; k != 0; k = nd(b, m->file, k)->next) {
        const ozni_node *in = nd(b, m->file, k);
        if (in->kind != OZNI_N_ImportName) {
          continue;
        }
        ozni_index top = mod(b, target)->is_std ? 1 : def_top(b, target, in->text);
        if (top == 0 || (!mod(b, target)->is_std && !b->marked[mod(b, target)->file][top])) {
          continue;
        }
        ozni_buf_puts(out, first ? "" : ", ");
        put_str(out, str_of(b->c, in->text));
        first = false;
      }
      ozni_buf_puts(out, "}");
    }
    for (ozni_index k = imp->first; alias && k != 0; k = nd(b, m->file, k)->next) {
      const ozni_node *in = nd(b, m->file, k);
      if (in->kind == OZNI_N_ImportAlias) {
        ozni_buf_puts(out, " as ");
        put_str(out, str_of(b->c, in->text));
      }
    }
    ozni_buf_puts(out, "\n");
  }
}

static uint32_t leading_comments(const char *t, uint32_t start) {
  uint32_t ls = start;
  while (ls > 0 && t[ls - 1] != '\n') {
    ls--;
  }
  for (uint32_t k = ls; k < start; k++) {
    if (t[k] != ' ' && t[k] != '\t') {
      return start;
    }
  }
  while (ls > 0) {
    uint32_t pe = ls - 1, pls = pe;
    while (pls > 0 && t[pls - 1] != '\n') {
      pls--;
    }
    uint32_t k = pls;
    while (k < pe && (t[k] == ' ' || t[k] == '\t')) {
      k++;
    }
    if (pe - k < 2 || t[k] != '/' || t[k + 1] != '/') {
      break;
    }
    ls = pls;
  }
  return ls;
}

static bool word_char(char ch) {
  return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') || ch == '_' ||
         (unsigned char)ch >= 0x80;
}

static uint32_t local_word(const char *t, uint32_t from, uint32_t to) {
  uint32_t at = to;
  for (uint32_t k = from; k < to; k++) {
    if (to - k >= 2 && t[k] == '/' && t[k + 1] == '/') {
      while (k < to && t[k] != '\n') {
        k++;
      }
    } else if (to - k >= 2 && t[k] == '/' && t[k + 1] == '*') {
      k += 2;
      while (k + 1 < to && (t[k] != '*' || t[k + 1] != '/')) {
        k++;
      }
      k++;
    } else if (to - k >= 5 && memcmp(t + k, "local", 5) == 0 && (k == 0 || !word_char(t[k - 1])) &&
               (k + 5 == to || !word_char(t[k + 5]))) {
      at = k;
    }
  }
  return at;
}

static void put_items(bundler *b, ozni_buf *out, ozni_index mi) {
  const ozni_module *m = mod(b, mi);
  const char *t = b->c->srcs[m->file].text;
  bool first = true;
  uint32_t after = nd(b, m->file, m->root)->span.start;
  for (ozni_index i = nd(b, m->file, m->root)->first; i != 0; i = nd(b, m->file, i)->next) {
    const ozni_node *n = nd(b, m->file, i);
    uint32_t start = n->local ? local_word(t, after, n->span.start) : n->span.start;
    after = n->span.end;
    if (!b->marked[m->file][i]) {
      continue;
    }
    uint32_t from = leading_comments(t, start);
    ozni_buf_puts(out, first ? "" : "\n");
    ozni_buf_put(out, t + from, n->span.end - from);
    ozni_buf_puts(out, "\n");
    first = false;
  }
}

static int str_order(ozni_str a, ozni_str x) {
  size_t n = a.len < x.len ? a.len : x.len;
  int r = memcmp(a.p, x.p, n);
  return r != 0 ? r : (a.len < x.len ? -1 : a.len > x.len ? 1 : 0);
}

static void sort_by_name(const bundler *b, ozni_index *ids, size_t n, bool packages) {
  for (size_t k = 1; k < n; k++) {
    ozni_index x = ids[k];
    size_t j = k;
    while (j > 0) {
      ozni_index y = ids[j - 1];
      ozni_index xn = packages ? ((const ozni_package *)ozni_table_get(b->pr->packages, x))->name : mod(b, x)->name;
      ozni_index yn = packages ? ((const ozni_package *)ozni_table_get(b->pr->packages, y))->name : mod(b, y)->name;
      if (str_order(str_of(b->c, yn), str_of(b->c, xn)) <= 0) {
        break;
      }
      ids[j] = y;
      j--;
    }
    ids[j] = x;
  }
}

static ozni_index field_string(const bundler *b, const ozni_package *p, const char *field) {
  for (ozni_index i = nd(b, p->file, p->decl)->first; i != 0; i = nd(b, p->file, i)->next) {
    const ozni_node *f = nd(b, p->file, i);
    ozni_str name = str_of(b->c, f->text);
    if (f->kind == OZNI_N_Field && name.len == strlen(field) && memcmp(name.p, field, name.len) == 0 &&
        f->first != 0 && nd(b, p->file, f->first)->kind == OZNI_N_String) {
      return nd(b, p->file, f->first)->text;
    }
  }
  return 0;
}

static void put_from(const bundler *b, ozni_buf *out, ozni_index pi) {
  const ozni_package *p = ozni_table_get(b->pr->packages, pi);
  ozni_buf_puts(out, "  from: ");
  put_str(out, str_of(b->c, p->name));
  ozni_buf_puts(out, " ");
  ozni_str v = p->version != 0 ? str_of(b->c, p->version) : (ozni_str){"", 0};
  ozni_buf_ozen_string(out, v.p, v.len);
  ozni_buf_puts(out, "\n");
}

static ozni_index phrase_package(const bundler *b, const char *path) {
  if (ozni_strncmp(path, "phrases/", 8) == 0) {
    return b->pr->root_pkg;
  }
  for (ozni_index i = 0; i < ozni_table_count(b->pr->packages); i++) {
    const ozni_package *p = ozni_table_get(b->pr->packages, i);
    if (!p->is_std && !p->bundle && p->prefix_len > 0 && ozni_strncmp(path, p->prefix, p->prefix_len) == 0 &&
        ozni_strncmp(path + p->prefix_len, "phrases/", 8) == 0) {
      return i;
    }
  }
  return NONE;
}

static ozni_str phrase_lang(const char *path) {
  const char *base = path;
  for (const char *s = path; *s != '\0'; s++) {
    base = *s == '/' ? s + 1 : base;
  }
  size_t n = strlen(base);
  return (ozni_str){base, (uint32_t)(n > 4 ? n - 4 : n)};
}

static void put_phrases(const bundler *b, ozni_buf *out, const ozni_source *ph, size_t nph, const ozni_index *pkgs,
                        size_t npkg) {
  ozni_str *langs = ozni_arena_alloc(b->pr->c->arena, (nph + 1) * sizeof *langs);
  size_t nl = 0;
  if (langs == nullptr) {
    b->pr->c->oom = true;
    return;
  }
  for (size_t i = 0; i < nph; i++) {
    ozni_index pi = phrase_package(b, ph[i].path);
    bool wanted = false;
    for (size_t k = 0; k < npkg; k++) {
      wanted = wanted || pkgs[k] == pi;
    }
    ozni_str l = phrase_lang(ph[i].path);
    bool seen = false;
    for (size_t k = 0; k < nl; k++) {
      seen = seen || str_order(langs[k], l) == 0;
    }
    if (wanted && !seen) {
      size_t j = nl++;
      while (j > 0 && str_order(langs[j - 1], l) > 0) {
        langs[j] = langs[j - 1];
        j--;
      }
      langs[j] = l;
    }
  }
  for (size_t li = 0; li < nl; li++) {
    ozni_buf_puts(out, "\nphrases ");
    put_str(out, langs[li]);
    ozni_buf_puts(out, " \"\"\"\n");
    for (size_t k = 0; k < npkg; k++) {
      for (size_t i = 0; i < nph; i++) {
        if (phrase_package(b, ph[i].path) != pkgs[k] || str_order(phrase_lang(ph[i].path), langs[li]) != 0) {
          continue;
        }
        ozni_buf_puts(out, "### ");
        put_str(out, str_of(b->c, ((const ozni_package *)ozni_table_get(b->pr->packages, pkgs[k]))->name));
        ozni_buf_puts(out, "\n");
        ozni_buf_put(out, ph[i].text, ph[i].len);
        if (ph[i].len > 0 && ph[i].text[ph[i].len - 1] != '\n') {
          ozni_buf_puts(out, "\n");
        }
      }
    }
    ozni_buf_puts(out, "\"\"\"\n");
  }
}

static bool entry_shared(bundler *b, const bool *used) {
  const ozni_project *pr = b->pr;
  const ozni_module *em = mod(b, pr->entry_mod);
  ozni_index name = 0;
  for (ozni_index d = 0; d < ozni_table_count(em->defs); d++) {
    const ozni_def *e = ozni_table_get(em->defs, d);
    name = e->node == pr->entry_node ? e->name : name;
  }
  size_t n = 0;
  for (ozni_index mi = 0; mi < ozni_table_count(pr->modules); mi++) {
    const ozni_module *m = mod(b, mi);
    for (ozni_index d = 0; used[mi] && d < ozni_table_count(m->defs); d++) {
      const ozni_def *e = ozni_table_get(m->defs, d);
      ozni_node_kind k = nd(b, m->file, e->node)->kind;
      n += e->name == name && (k == OZNI_N_Menu || k == OZNI_N_Recipe) && b->marked[m->file][top_item(b, mi, e->node)] ? 1 : 0;
    }
  }
  return n > 1;
}

static bool any_error(const ozni_ctx *c) {
  for (ozni_index i = 0; i < ozni_table_count(c->diags); i++) {
    const ozni_diag *d = ozni_table_get(c->diags, i);
    if (d->severity == OZNI_SEV_ERROR && !d->hidden) {
      return true;
    }
  }
  return false;
}

static bool build(bundler *b, ozni_buf *out, const ozni_source *ph, size_t nph) {
  ozni_project *pr = b->pr;
  ozni_ctx *c = b->c;
  size_t nmod = ozni_table_count(pr->modules), total = 1, biggest = 1;
  b->marked = ozni_arena_alloc(c->arena, (c->nsrcs + 1) * sizeof *b->marked);
  bool *used = ozni_arena_alloc(c->arena, nmod + 1);
  if (b->marked == nullptr || used == nullptr) {
    return false;
  }
  for (size_t f = 0; f < c->nsrcs; f++) {
    size_t n = pr->asts[f].nodes != nullptr ? ozni_table_count(pr->asts[f].nodes) + 1 : 1;
    biggest = n > biggest ? n : biggest;
    total += n;
    b->marked[f] = ozni_arena_alloc(c->arena, n);
    if (b->marked[f] == nullptr) {
      return false;
    }
    memset(b->marked[f], 0, n);
  }
  b->cap = total;
  b->work = ozni_arena_alloc(c->arena, total * sizeof *b->work);
  b->stack_cap = biggest;
  b->stack = ozni_arena_alloc(c->arena, biggest * sizeof *b->stack);
  if (b->work == nullptr || b->stack == nullptr) {
    return false;
  }
  take(b, pr->entry_mod, top_item(b, pr->entry_mod, pr->entry_node));
  while (b->nwork > 0) {
    scan(b, b->work[--b->nwork]);
  }
  take_global(b);
  take_estimates(b);
  ozni_index *mods = ozni_arena_alloc(c->arena, (nmod + 1) * sizeof *mods);
  ozni_index *pkgs = ozni_arena_alloc(c->arena, (ozni_table_count(pr->packages) + 1) * sizeof *pkgs);
  if (mods == nullptr || pkgs == nullptr) {
    return false;
  }
  size_t nm = 0, np = 0;
  for (ozni_index mi = 0; mi < nmod; mi++) {
    used[mi] = user_module(b, mi) && module_used(b, mi);
    if (used[mi]) {
      mods[nm++] = mi;
      ozni_index pi = mod(b, mi)->pkg;
      bool seen = pi == NONE || pi == pr->root_pkg;
      for (size_t k = 0; k < np; k++) {
        seen = seen || pkgs[k] == pi;
      }
      if (!seen) {
        pkgs[np++] = pi;
      }
    }
  }
  sort_by_name(b, mods, nm, false);
  sort_by_name(b, pkgs, np, true);
  ozni_buf_puts(out, "bundle {\n  std: ");
  ozni_str sv = {"", 0};
  if (pr->std_pkg != NONE && ((const ozni_package *)ozni_table_get(pr->packages, pr->std_pkg))->version != 0) {
    sv = str_of(c, ((const ozni_package *)ozni_table_get(pr->packages, pr->std_pkg))->version);
  }
  ozni_buf_ozen_string(out, sv.p, sv.len);
  const ozni_package *estimates = pr->estimates_pkg != NONE ? ozni_table_get(pr->packages, pr->estimates_pkg) : nullptr;
  if (estimates != nullptr && estimates->version != 0) {
    ozni_str ev = str_of(c, estimates->version);
    ozni_buf_puts(out, "\n  estimates: ");
    ozni_buf_ozen_string(out, ev.p, ev.len);
  }
  ozni_buf_puts(out, "\n  entry: ");
  if (entry_shared(b, used)) {
    put_str(out, str_of(c, mod(b, pr->entry_mod)->name));
    ozni_buf_puts(out, ".");
  }
  ozni_buf_puts(out, c->set.entry);
  ozni_buf_puts(out, "\n");
  if (pr->root_pkg != NONE) {
    put_from(b, out, pr->root_pkg);
  }
  for (size_t k = 0; k < np; k++) {
    put_from(b, out, pkgs[k]);
  }
  ozni_index lic =
      pr->root_pkg != NONE ? field_string(b, ozni_table_get(pr->packages, pr->root_pkg), FIELD(package_license)) : 0;
  if (lic != 0) {
    ozni_str l = str_of(c, lic);
    ozni_buf_puts(out, "  license: ");
    ozni_buf_ozen_string(out, l.p, l.len);
    ozni_buf_puts(out, "\n");
  }
  ozni_buf_puts(out, "}\n");
  for (size_t k = 0; k < nm; k++) {
    ozni_buf_puts(out, "\nmodule ");
    put_str(out, str_of(c, mod(b, mods[k])->name));
    ozni_buf_puts(out, " {\n");
    size_t before = out->len;
    put_imports(b, out, mods[k], used);
    if (out->len != before) {
      ozni_buf_puts(out, "\n");
    }
    put_items(b, out, mods[k]);
    ozni_buf_puts(out, "}\n");
  }
  if (pr->root_pkg != NONE) {
    pkgs[np++] = pr->root_pkg;
  }
  put_phrases(b, out, ph, nph, pkgs, np);
  return !out->failed && !c->oom;
}

char *ozni_bundle_text(const ozni_allocator *a, const ozni_limits *lim, const ozni_settings *set,
                       const ozni_source *srcs, size_t n, const ozni_source *phrases, size_t nphrases, int *has_errors) {
  *has_errors = 0;
  ozni_ctx c;
  if (!ozni_ctx_init(&c, a, lim, srcs, n)) {
    return nullptr;
  }
  if (set != nullptr) {
    c.set = *set;
  }
  ozni_project pr;
  bool loaded = ozni_project_load(&c, srcs, n, &pr);
  bool picked = loaded && !c.oom && !pr.syntax_errors && !c.limit_hit && !any_error(&c) && ozni_project_entry(&pr, true);
  if (picked) {
    loaded = ozni_sema_run(&pr, OZNI_OUT_NONE, nullptr, nullptr);
  }
  if (loaded && !c.oom && !ozni_apply_levels(&pr)) {
    c.oom = true;
  }
  if (!loaded || c.oom || ozni_arena_failures(c.arena) > 0 || c.alloc_failures > 0) {
    c.oom = true;
    ozni_diag_add(&c, OZNI_D_MAC_outOfMemory, (ozni_span){0, 0, 0}, 0, nullptr, 0);
  }
  ozni_buf out = {.a = a};
  bundler b = {.pr = &pr, .c = &c};
  bool done = picked && !c.oom && !any_error(&c) && build(&b, &out, phrases, nphrases);
  char *text = nullptr;
  if (done) {
    text = ozni_buf_finish(&out);
  } else {
    ozni_buf_discard(&out);
    bool errors = false;
    if (ozni_render_check(&c, &out, &errors)) {
      text = ozni_buf_finish(&out);
    } else {
      ozni_buf_discard(&out);
    }
    *has_errors = 1;
  }
  ozni_ctx_free(&c);
  return text;
}

typedef struct unbundler {
  ozni_ctx *c;
  const ozni_ast *ast;
  const char *text;
  ozni_buf *out;
  ozni_buf *err;
  ozni_index *froms;
  size_t nfrom;
} unbundler;

static const ozni_node *un_nd(const unbundler *u, ozni_index i) { return ozni_node_get(u->ast, i); }

static void un_error(unbundler *u, const char *what, ozni_str detail) {
  ozni_buf_puts(u->err, "unbundle: ");
  ozni_buf_puts(u->err, what);
  if (detail.len > 0) {
    ozni_buf_puts(u->err, ": ");
    put_str(u->err, detail);
  }
  ozni_buf_puts(u->err, "\n");
}

static void un_file(unbundler *u, bool dep, ozni_str pkg, const char *mid, ozni_str module_path, const char *ext,
                    const char *body, size_t len) {
  ozni_buf path = {.a = u->out->a};
  if (dep) {
    ozni_buf_puts(&path, "deps/");
    put_str(&path, pkg);
    ozni_buf_puts(&path, "/");
  }
  ozni_buf_puts(&path, mid);
  for (uint32_t k = 0; k < module_path.len; k++) {
    ozni_buf_put(&path, module_path.p[k] == '.' ? "/" : module_path.p + k, 1);
  }
  ozni_buf_puts(&path, ext);
  if (path.failed || path.p == nullptr) {
    u->out->failed = true;
  } else {
    ozni_buf_put(u->out, path.p, path.len);
  }
  ozni_buf_discard(&path);
  ozni_buf_puts(u->out, "\n");
  ozni_buf_putu(u->out, len);
  ozni_buf_puts(u->out, "\n");
  ozni_buf_put(u->out, body, len);
}

static ozni_index un_from(const unbundler *u, ozni_str pkg) {
  for (size_t k = 0; k < u->nfrom; k++) {
    if (str_order(str_of(u->c, un_nd(u, u->froms[k])->text), pkg) == 0) {
      return (ozni_index)k;
    }
  }
  return NONE;
}

static ozni_index un_field(const unbundler *u, ozni_index bundle_node, const char *name) {
  for (ozni_index k = un_nd(u, bundle_node)->first; k != 0; k = un_nd(u, k)->next) {
    const ozni_node *f = un_nd(u, k);
    ozni_str n = str_of(u->c, f->text);
    if (f->kind == OZNI_N_Field && n.len == strlen(name) && memcmp(n.p, name, n.len) == 0 && f->first != 0 &&
        un_nd(u, f->first)->kind == OZNI_N_String) {
      return un_nd(u, f->first)->text;
    }
  }
  return 0;
}

static void un_packages(unbundler *u, ozni_index bundle_node) {
  ozni_buf body = {.a = u->out->a};
  for (size_t k = 0; k < u->nfrom; k++) {
    const ozni_node *f = un_nd(u, u->froms[k]);
    ozni_str name = str_of(u->c, f->text), ver = str_of(u->c, f->text2);
    body.len = 0;
    ozni_buf_puts(&body, "package ");
    put_str(&body, name);
    ozni_buf_puts(&body, " {\n  version: ");
    ozni_buf_ozen_string(&body, ver.p, ver.len);
    ozni_buf_puts(&body, "\n");
    if (k == 0) {
      ozni_index lic = un_field(u, bundle_node, FIELD(package_license)), std = un_field(u, bundle_node, "std");
      if (lic != 0) {
        ozni_str l = str_of(u->c, lic);
        ozni_buf_puts(&body, "  license: ");
        ozni_buf_ozen_string(&body, l.p, l.len);
        ozni_buf_puts(&body, "\n");
      }
      ozni_buf_puts(&body, "  requires: {\n");
      if (std != 0) {
        ozni_str sv = str_of(u->c, std);
        ozni_buf_puts(&body, "    std: ");
        ozni_buf_ozen_string(&body, sv.p, sv.len);
        ozni_buf_puts(&body, "\n");
      }
      for (size_t d = 1; d < u->nfrom; d++) {
        const ozni_node *df = un_nd(u, u->froms[d]);
        ozni_str dv = str_of(u->c, df->text2);
        ozni_buf_puts(&body, "    ");
        put_str(&body, str_of(u->c, df->text));
        ozni_buf_puts(&body, ": ");
        ozni_buf_ozen_string(&body, dv.p, dv.len);
        ozni_buf_puts(&body, "\n");
      }
      ozni_buf_puts(&body, "  }\n");
    }
    ozni_buf_puts(&body, "}\n");
    if (body.failed || body.p == nullptr) {
      u->out->failed = true;
      break;
    }
    un_file(u, k != 0, name, "", (ozni_str){"", 0}, "package.ozen", body.p, body.len);
  }
  ozni_buf_discard(&body);
}

static void un_module(unbundler *u, const ozni_node *m) {
  ozni_str name = str_of(u->c, m->text);
  uint32_t dot = 0;
  while (dot < name.len && name.p[dot] != '.') {
    dot++;
  }
  ozni_str pkg = {name.p, dot};
  ozni_index from = un_from(u, pkg);
  if (from == NONE || dot >= name.len) {
    un_error(u, "a module belongs to no from package", name);
    return;
  }
  uint32_t open = m->span.start, close = m->span.end;
  while (open < close && u->text[open] != '{') {
    open++;
  }
  while (close > open && u->text[close - 1] != '}') {
    close--;
  }
  uint32_t start = open + 1, end = close > 0 ? close - 1 : close;
  start += start < end && u->text[start] == '\n' ? 1 : 0;
  ozni_str rest = {name.p + dot + 1, name.len - dot - 1};
  un_file(u, from != 0, pkg, "", rest, ".ozen", u->text + start, end > start ? end - start : 0);
}

static void un_phrases(unbundler *u, const ozni_node *p) {
  const ozni_node *s = p->first != 0 ? un_nd(u, p->first) : nullptr;
  if (s == nullptr || s->kind != OZNI_N_MlString || s->span.end - s->span.start < 6) {
    un_error(u, "phrases must be a multi-line string", str_of(u->c, p->text));
    return;
  }
  uint32_t at = s->span.start + 3, end = s->span.end - 3;
  at += at < end && u->text[at] == '\n' ? 1 : 0;
  ozni_str lang = str_of(u->c, p->text);
  ozni_buf mid = {.a = u->out->a};
  ozni_buf_puts(&mid, "phrases/");
  put_str(&mid, lang);
  if (mid.failed) {
    u->out->failed = true;
    ozni_buf_discard(&mid);
    return;
  }
  ozni_index cur = NONE;
  uint32_t body = at;
  while (at <= end) {
    uint32_t eol = at;
    while (eol < end && u->text[eol] != '\n') {
      eol++;
    }
    ozni_index marker = NONE;
    if (eol - at > 4 && memcmp(u->text + at, "### ", 4) == 0) {
      marker = un_from(u, (ozni_str){u->text + at + 4, eol - at - 4});
    }
    if (marker != NONE || at == end) {
      if (cur != NONE) {
        ozni_str pkg = str_of(u->c, un_nd(u, u->froms[cur])->text);
        un_file(u, cur != 0, pkg, mid.p, (ozni_str){"", 0}, ".ftl", u->text + body, at - body);
      } else if (at > body) {
        un_error(u, "phrases start before a ### package line", lang);
      }
      cur = marker;
      body = eol < end ? eol + 1 : end;
    }
    if (at == end) {
      break;
    }
    at = eol < end ? eol + 1 : end;
  }
  ozni_buf_discard(&mid);
}

char *ozni_unbundle_text(const ozni_allocator *a, const ozni_limits *lim, const ozni_source *src, int *has_errors) {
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
  bool parsed = admitted && ozni_parse(&c, 0, &ast) && ozni_table_count(c.diags) == 0;
  ozni_buf out = {.a = a}, err = {.a = a};
  unbundler u = {.c = &c, .ast = &ast, .text = src->text, .out = &out, .err = &err};
  ozni_index bundle_node = 0;
  for (ozni_index i = parsed ? un_nd(&u, ast.root)->first : 0; i != 0; i = un_nd(&u, i)->next) {
    const ozni_node *n = un_nd(&u, i);
    if (n->kind == OZNI_N_Bundle && bundle_node == 0) {
      bundle_node = i;
      size_t froms = 0;
      for (ozni_index k = n->first; k != 0; k = un_nd(&u, k)->next) {
        froms += un_nd(&u, k)->kind == OZNI_N_BundleFrom ? 1 : 0;
      }
      u.froms = ozni_arena_alloc(c.arena, (froms + 1) * sizeof *u.froms);
      if (u.froms == nullptr) {
        c.oom = true;
        break;
      }
      for (ozni_index k = n->first; k != 0; k = un_nd(&u, k)->next) {
        if (un_nd(&u, k)->kind == OZNI_N_BundleFrom &&
            un_from(&u, str_of(u.c, un_nd(&u, k)->text)) == NONE) {
          u.froms[u.nfrom++] = k;
        }
      }
    } else if (n->kind != OZNI_N_Module && n->kind != OZNI_N_Phrases) {
      un_error(&u, "a bundle holds only its header, modules and phrases", (ozni_str){"", 0});
      break;
    }
  }
  if (parsed && (bundle_node == 0 || u.nfrom == 0)) {
    un_error(&u, "the file has no bundle header with a from package", (ozni_str){"", 0});
  }
  if (parsed && err.len == 0) {
    un_packages(&u, bundle_node);
    for (ozni_index i = un_nd(&u, ast.root)->first; i != 0; i = un_nd(&u, i)->next) {
      const ozni_node *n = un_nd(&u, i);
      if (n->kind == OZNI_N_Module) {
        un_module(&u, n);
      } else if (n->kind == OZNI_N_Phrases) {
        un_phrases(&u, n);
      }
    }
  }
  char *text = nullptr;
  if (parsed && err.len == 0 && !out.failed && !c.oom) {
    ozni_buf_discard(&err);
    text = ozni_buf_finish(&out);
  } else {
    ozni_buf_discard(&out);
    *has_errors = 1;
    if (!parsed && !c.oom) {
      bool errors = false;
      ozni_buf_discard(&err);
      text = ozni_render_check(&c, &err, &errors) ? ozni_buf_finish(&err) : nullptr;
    } else {
      text = ozni_buf_finish(&err);
    }
  }
  ozni_ctx_free(&c);
  return text;
}
