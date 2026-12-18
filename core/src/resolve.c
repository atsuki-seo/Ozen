/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include <string.h>

#include "keys.h"
#include "lang.h"
#include "resolve.h"
#include "stdembed.h"
#include "text.h"

typedef struct binding {
  ozni_index name;
  ozni_index module;
  ozni_index def;
  ozni_index target;
} binding;

constexpr ozni_index NONE = UINT32_MAX;

typedef struct scope_entry {
  ozni_index name;
} scope_entry;

typedef ozni_resolver walker;

static ozni_str str_of(const ozni_ctx *c, ozni_index id) { return ozni_intern_get(c->names, id); }

static bool str_eq(ozni_str s, const char *z) {
  size_t n = strlen(z);
  return s.len == n && memcmp(s.p, z, n) == 0;
}

static ozni_index intern(ozni_ctx *c, const char *s, size_t n) {
  ozni_index id = 0;
  if (!ozni_intern_put(c->names, s, n, &id)) {
    c->oom = true;
  }
  return id;
}

static const ozni_node *node(const ozni_project *pr, ozni_index file, ozni_index i) {
  return ozni_node_get(&pr->asts[file], i);
}

static ozni_module *M(ozni_project *pr, ozni_index i) { return ozni_table_at(pr->modules, i); }
static ozni_package *P(ozni_project *pr, ozni_index i) { return ozni_table_at(pr->packages, i); }

const ozni_module *ozni_project_module(const ozni_project *pr, ozni_index i) { return ozni_table_get(pr->modules, i); }

static void diag(ozni_project *pr, ozni_diag_id id, ozni_index file, uint32_t start, uint32_t end,
                 const ozni_str *args, uint16_t nargs) {
  if (!ozni_diag_add(pr->c, id, (ozni_span){file, start, end}, 0, args, nargs)) {
    pr->c->oom = true;
  }
}

static void diag_node(ozni_project *pr, ozni_diag_id id, ozni_index file, const ozni_node *n, const ozni_str *args,
                      uint16_t nargs) {
  diag(pr, id, file, n->span.start, n->span.end, args, nargs);
}

static void diag_name(ozni_project *pr, ozni_diag_id id, ozni_index file, const ozni_node *n, const ozni_str *args,
                      uint16_t nargs) {
  if (n->name_end > n->name_start) {
    diag(pr, id, file, n->name_start, n->name_end, args, nargs);
  } else {
    diag_node(pr, id, file, n, args, nargs);
  }
}

/* Definitions of a module, looked up by interned name. */

static bool defs_insert(ozni_project *pr, ozni_module *m, ozni_index name, ozni_index def) {
  if (m->slots == nullptr || (uint64_t)ozni_table_count(m->defs) * 2 >= m->cap) {
    uint32_t cap = m->cap == 0 ? 64 : m->cap * 2;
    ozni_index *slots = ozni_arena_alloc(pr->c->arena, cap * sizeof *slots);
    if (slots == nullptr) {
      pr->c->oom = true;
      return false;
    }
    for (uint32_t k = 0; k < cap; k++) {
      slots[k] = NONE;
    }
    for (ozni_index d = 0; d < ozni_table_count(m->defs); d++) {
      if (d == def) {
        continue;
      }
      const ozni_def *e = ozni_table_get(m->defs, d);
      uint32_t k = (e->name * 2654435761u) & (cap - 1);
      while (slots[k] != NONE) {
        k = (k + 1) & (cap - 1);
      }
      slots[k] = d;
    }
    m->slots = slots;
    m->cap = cap;
  }
  uint32_t k = (name * 2654435761u) & (m->cap - 1);
  while (m->slots[k] != NONE) {
    k = (k + 1) & (m->cap - 1);
  }
  m->slots[k] = def;
  return true;
}

static ozni_index defs_find(const ozni_module *m, ozni_index name) {
  if (m->slots == nullptr) {
    return NONE;
  }
  uint32_t k = (name * 2654435761u) & (m->cap - 1);
  while (m->slots[k] != NONE) {
    const ozni_def *e = ozni_table_get(m->defs, m->slots[k]);
    if (e->name == name) {
      return m->slots[k];
    }
    k = (k + 1) & (m->cap - 1);
  }
  return NONE;
}

static const ozni_def *def_at(const ozni_module *m, ozni_index d) { return ozni_table_get(m->defs, d); }

/* Sources, packages and modules */

static bool starts_with(const char *s, const char *prefix) { return ozni_strncmp(s, prefix, strlen(prefix)) == 0; }

static bool admit(ozni_ctx *c, ozni_index file) {
  const ozni_source *s = &c->srcs[file];
  if (file < c->nuser && s->len > c->lim.input_bytes) {
    char a[24], b[24];
    size_t na = 0, nb = 0;
    uint64_t v = s->len, w = c->lim.input_bytes;
    char rev[24];
    do {
      rev[na++] = (char)('0' + v % 10);
      v /= 10;
    } while (v != 0);
    for (size_t i = 0; i < na; i++) {
      a[i] = rev[na - 1 - i];
    }
    do {
      rev[nb++] = (char)('0' + w % 10);
      w /= 10;
    } while (w != 0);
    for (size_t i = 0; i < nb; i++) {
      b[i] = rev[nb - 1 - i];
    }
    ozni_str args[2] = {{a, (uint32_t)na}, {b, (uint32_t)nb}};
    ozni_diag_add(c, OZNI_D_SYN_inputTooLarge, (ozni_span){file, 0, 0}, 0, args, 2);
    return false;
  }
  size_t bad = 0;
  if (!ozni_check_utf8(s->text, s->len, &bad)) {
    ozni_diag_add(c, OZNI_D_SYN_invalidUtf8, (ozni_span){file, (uint32_t)bad, (uint32_t)bad + 1}, 0, nullptr, 0);
    return false;
  }
  return true;
}

typedef struct version {
  uint64_t part[3];
  int n;
} version;

static bool parse_version(ozni_str s, version *v, int min_parts, int max_parts) {
  *v = (version){{0, 0, 0}, 0};
  size_t i = 0;
  while (i < s.len) {
    if (v->n == max_parts || s.p[i] < '0' || s.p[i] > '9') {
      return false;
    }
    uint64_t x = 0;
    while (i < s.len && s.p[i] >= '0' && s.p[i] <= '9') {
      x = x * 10 + (uint64_t)(s.p[i] - '0');
      if (x > 1000000000u) {
        return false;
      }
      i++;
    }
    v->part[v->n++] = x;
    if (i < s.len) {
      if (s.p[i] != '.' || i + 1 == s.len) {
        return false;
      }
      i++;
    }
  }
  return v->n >= min_parts;
}

static int version_cmp(const version *a, const version *b) {
  for (int k = 0; k < 3; k++) {
    if (a->part[k] != b->part[k]) {
      return a->part[k] < b->part[k] ? -1 : 1;
    }
  }
  return 0;
}

static ozni_index string_value(const ozni_project *pr, ozni_index file, ozni_index field) {
  const ozni_node *f = node(pr, file, field);
  const ozni_node *v = f->first != 0 ? node(pr, file, f->first) : nullptr;
  return v != nullptr && v->kind == OZNI_N_String ? v->text : 0;
}

static ozni_index package_version(const ozni_project *pr, ozni_index file) {
  const ozni_node *root = node(pr, file, pr->asts[file].root);
  for (ozni_index i = root->first; i != 0; i = node(pr, file, i)->next) {
    const ozni_node *d = node(pr, file, i);
    for (ozni_index f = d->kind == OZNI_N_Package ? d->first : 0; f != 0; f = node(pr, file, f)->next) {
      if (node(pr, file, f)->kind == OZNI_N_Field && str_eq(str_of(pr->c, node(pr, file, f)->text), "version")) {
        return string_value(pr, file, f);
      }
    }
  }
  return 0;
}

static bool reserved_package(ozni_str name) {
  static const char *const names[] = {"std", "estimates"};
  for (size_t k = 0; k < sizeof names / sizeof names[0]; k++) {
    size_t n = strlen(names[k]);
    if (name.len >= n && memcmp(name.p, names[k], n) == 0 && (name.len == n || name.p[n] == '.')) {
      return true;
    }
  }
  return false;
}

static void load_manifest(ozni_project *pr, ozni_index file, const char *prefix, size_t prefix_len, bool is_std) {
  ozni_ctx *c = pr->c;
  const ozni_node *root = node(pr, file, pr->asts[file].root);
  ozni_index decl = 0;
  for (ozni_index i = root->first; i != 0; i = node(pr, file, i)->next) {
    if (node(pr, file, i)->kind == OZNI_N_Package) {
      decl = i;
      break;
    }
  }
  if (decl == 0) {
    return;
  }
  const ozni_node *d = node(pr, file, decl);
  ozni_package pkg = {d->text, 0, file, decl, prefix, prefix_len, is_std, false, false};
  if (!is_std && reserved_package(str_of(c, d->text))) {
    ozni_str arg = str_of(c, d->text);
    diag_node(pr, OZNI_D_PKG_stdReserved, file, d, &arg, 1);
  }
  for (ozni_index i = d->first; i != 0; i = node(pr, file, i)->next) {
    const ozni_node *f = node(pr, file, i);
    ozni_str name = str_of(c, f->text);
    if (f->kind == OZNI_N_Field && !ozni_key_first(pr, file, d->first, i)) {
      continue;
    }
    if (f->kind == OZNI_N_Field && str_eq(name, "version")) {
      pkg.version = string_value(pr, file, i);
      version v;
      if (pkg.version == 0 || !parse_version(str_of(c, pkg.version), &v, 3, 3)) {
        ozni_str arg = pkg.version != 0 ? str_of(c, pkg.version) : (ozni_str){"", 0};
        diag_node(pr, OZNI_D_PKG_badVersion, file, f, &arg, 1);
        pkg.version = 0;
      }
    } else if (f->kind == OZNI_N_Field && (str_eq(name, "requires") || str_eq(name, "license"))) {
      continue;
    } else if (f->kind == OZNI_N_Field && str_eq(name, "record")) {
      const ozni_node *v = f->first != 0 ? node(pr, file, f->first) : nullptr;
      ozni_str word = v != nullptr && v->kind == OZNI_N_Name ? str_of(c, v->text) : (ozni_str){"", 0};
      if (str_eq(word, "on") || str_eq(word, "off")) {
        pkg.record = str_eq(word, "on");
      } else {
        ozni_str args[2] = {{"record", 6}, {"value", 5}};
        diag_node(pr, OZNI_D_TYP_recordMark, file, v != nullptr ? v : f, args, 2);
      }
    } else {
      diag_node(pr, OZNI_D_PKG_unknownPackageField, file, f, &name, 1);
    }
  }
  if (pkg.version == 0) {
    bool has_field = false;
    for (ozni_index i = d->first; i != 0; i = node(pr, file, i)->next) {
      has_field = has_field || str_eq(str_of(c, node(pr, file, i)->text), "version");
    }
    if (!has_field) {
      ozni_str arg = {"version", 7};
      diag_node(pr, OZNI_D_PKG_missingPackageField, file, d, &arg, 1);
    }
  }
  if (!ozni_table_push(pr->packages, &pkg, nullptr)) {
    c->oom = true;
  }
}

/* Packages named by a bundle's `from` own no folder, so their prefix starts with a byte no path has. */
static const char bundle_prefix[] = "\x01bundle/";

static void check_std_version(ozni_project *pr, ozni_index file, const ozni_node *at, ozni_index want_text,
                              ozni_index pkg) {
  ozni_ctx *c = pr->c;
  ozni_str want = str_of(c, want_text);
  version wv, hv;
  if (!parse_version(want, &wv, 2, 3)) {
    diag_node(pr, OZNI_D_PKG_badVersion, file, at, &want, 1);
    return;
  }
  if (pkg == NONE) {
    return;
  }
  const ozni_package *sp = ozni_table_get(pr->packages, pkg);
  ozni_str have = sp->version != 0 ? str_of(c, sp->version) : (ozni_str){"", 0};
  if (sp->version == 0 || !parse_version(have, &hv, 3, 3)) {
    return;
  }
  ozni_str args[3] = {str_of(c, sp->name), want, have};
  if (wv.part[0] != hv.part[0]) {
    diag_node(pr, OZNI_D_PKG_requiresIncompatible, file, at, args, 3);
  } else if (version_cmp(&wv, &hv) > 0) {
    diag_node(pr, OZNI_D_PKG_requiresNewer, file, at, args, 3);
  }
}

static void load_bundle(ozni_project *pr, ozni_index file) {
  ozni_ctx *c = pr->c;
  const ozni_node *root = node(pr, file, pr->asts[file].root);
  for (ozni_index i = root->first; i != 0; i = node(pr, file, i)->next) {
    const ozni_node *b = node(pr, file, i);
    if (b->kind != OZNI_N_Bundle) {
      continue;
    }
    for (ozni_index k = b->first; k != 0; k = node(pr, file, k)->next) {
      const ozni_node *f = node(pr, file, k);
      ozni_str name = str_of(c, f->text);
      if (!ozni_key_first(pr, file, b->first, k)) {
        continue;
      }
      if (f->kind == OZNI_N_BundleFrom) {
        version v;
        ozni_str ver = f->text2 != 0 ? str_of(c, f->text2) : (ozni_str){"", 0};
        bool ok = f->text2 != 0 && parse_version(ver, &v, 3, 3);
        if (!ok) {
          diag_node(pr, OZNI_D_PKG_badVersion, file, f, &ver, 1);
        }
        ozni_package pkg = {f->text, ok ? f->text2 : 0, file, k, bundle_prefix, sizeof bundle_prefix - 1, false, true, false};
        if (!ozni_table_push(pr->packages, &pkg, nullptr)) {
          c->oom = true;
        }
      } else if (f->kind == OZNI_N_Field && (str_eq(name, "std") || str_eq(name, "estimates"))) {
        ozni_index want = string_value(pr, file, k);
        if (want == 0) {
          ozni_str none = {"", 0};
          diag_node(pr, OZNI_D_PKG_badVersion, file, f, &none, 1);
        } else {
          check_std_version(pr, file, f, want, str_eq(name, "std") ? pr->std_pkg : pr->estimates_pkg);
        }
      } else if (f->kind == OZNI_N_Field && str_eq(name, "entry")) {
        const ozni_node *v = f->first != 0 ? node(pr, file, f->first) : nullptr;
        if (v != nullptr && v->text != 0 && pr->root_pkg == NONE && c->set.entry == nullptr && c->set.target == nullptr) {
          ozni_str e = str_of(c, v->text);
          char *copy = ozni_arena_alloc(c->arena, e.len + 1);
          if (copy == nullptr) {
            c->oom = true;
            return;
          }
          ozni_copy(copy, e.p, e.len);
          copy[e.len] = '\0';
          c->set.entry = copy;
        }
      } else if (!(f->kind == OZNI_N_Field && str_eq(name, "license"))) {
        diag_node(pr, OZNI_D_PKG_unknownPackageField, file, f, &name, 1);
      }
    }
  }
}

static ozni_index bundle_package(const ozni_project *pr, ozni_index file, ozni_str module) {
  size_t head = 0;
  while (head < module.len && module.p[head] != '.') {
    head++;
  }
  for (ozni_index i = 0; i < ozni_table_count(pr->packages); i++) {
    const ozni_package *p = ozni_table_get(pr->packages, i);
    if (p->bundle && p->file == file) {
      ozni_str pn = str_of(pr->c, p->name);
      if (pn.len == head && memcmp(pn.p, module.p, head) == 0) {
        return i;
      }
    }
  }
  return NONE;
}

static ozni_index package_of(const ozni_project *pr, const char *path) {
  ozni_index best = NONE;
  size_t best_len = 0;
  for (ozni_index i = 0; i < ozni_table_count(pr->packages); i++) {
    const ozni_package *p = ozni_table_get(pr->packages, i);
    if (i != pr->estimates_pkg && ozni_strncmp(path, p->prefix, p->prefix_len) == 0 &&
        (best == NONE || p->prefix_len > best_len)) {
      best = i;
      best_len = p->prefix_len;
    }
  }
  return best;
}

static ozni_index module_name_for(ozni_project *pr, ozni_index file, ozni_index pkg) {
  ozni_ctx *c = pr->c;
  const char *path = c->srcs[file].path;
  size_t skip = 0;
  char buf[1024];
  size_t n = 0;
  if (pkg != NONE) {
    const ozni_package *p = ozni_table_get(pr->packages, pkg);
    skip = p->prefix_len;
    ozni_str pn = str_of(c, p->name);
    if (pn.len + 1 >= sizeof buf) {
      return 0;
    }
    ozni_copy(buf, pn.p, pn.len);
    n = pn.len;
    buf[n++] = '.';
  }
  size_t len = strlen(path);
  if (len >= 5 && ozni_strcmp(path + len - 5, ".ozen") == 0) {
    len -= 5;
  }
  for (size_t i = skip; i < len && n < sizeof buf; i++) {
    buf[n++] = path[i] == '/' ? '.' : path[i];
  }
  return intern(c, buf, n);
}

static ozni_index add_module(ozni_project *pr, ozni_index name, ozni_index file, ozni_index pkg, ozni_index root,
                             bool is_std) {
  ozni_module m = {name, file, pkg, root, is_std, false, false, nullptr, nullptr, nullptr, 0};
  m.defs = ozni_table_new(pr->c->arena, sizeof(ozni_def));
  m.bindings = ozni_table_new(pr->c->arena, sizeof(binding));
  ozni_index i = 0;
  if (m.defs == nullptr || m.bindings == nullptr || !ozni_table_push(pr->modules, &m, &i)) {
    pr->c->oom = true;
    return NONE;
  }
  return i;
}

static bool names_decl(ozni_node_kind k) {
  static const ozni_node_kind kinds[] = {
      OZNI_N_Unit,   OZNI_N_Axis, OZNI_N_Enum,    OZNI_N_Trait,    OZNI_N_Ingredient, OZNI_N_Kind,
      OZNI_N_Vessel, OZNI_N_Dirt, OZNI_N_Alias,   OZNI_N_Property, OZNI_N_Source,     OZNI_N_Action,
      OZNI_N_Recipe, OZNI_N_Menu, OZNI_N_Kitchen, OZNI_N_Options,  OZNI_N_Type,       OZNI_N_Rule,
      OZNI_N_Dish,
  };
  for (size_t i = 0; i < sizeof kinds / sizeof kinds[0]; i++) {
    if (kinds[i] == k) {
      return true;
    }
  }
  return false;
}

static bool extends_group(const ozni_project *pr, ozni_index file, const ozni_node *decl) {
  const ozni_node *value = decl->kind == OZNI_N_Property && decl->first != 0 ? node(pr, file, decl->first) : nullptr;
  return value != nullptr && value->kind == OZNI_N_Call && value->first != 0 &&
         str_eq(str_of(pr->c, node(pr, file, value->first)->text), "diagnostics");
}

static void add_def(ozni_project *pr, ozni_index mi, ozni_index name, ozni_index at, bool local) {
  ozni_module *m = M(pr, mi);
  ozni_index prev = defs_find(m, name);
  if (prev != NONE) {
    ozni_str arg = str_of(pr->c, name);
    diag_node(pr, OZNI_D_NAM_duplicateDefinition, m->file, node(pr, m->file, at), &arg, 1);
    return;
  }
  ozni_def d = {name, at, local};
  ozni_index di = 0;
  if (!ozni_table_push(m->defs, &d, &di) || !defs_insert(pr, M(pr, mi), name, di)) {
    pr->c->oom = true;
  }
}

static bool reserved_name(const ozni_project *pr, const ozni_module *m, ozni_index name) {
  return !m->is_std && ozni_lang_reserved(str_of(pr->c, name));
}

bool ozni_project_reserved(const ozni_project *pr, const ozni_module *m, const ozni_node *decl) {
  if (!names_decl(decl->kind) || decl->text == 0 || !reserved_name(pr, m, decl->text)) {
    return false;
  }
  return !str_eq(str_of(pr->c, decl->text), LANG(strict)) || !extends_group(pr, m->file, decl);
}

static void report_reserved(ozni_project *pr, ozni_index file, const ozni_node *n) {
  ozni_str name = str_of(pr->c, n->text);
  diag_node(pr, OZNI_D_NAM_reservedName, file, n, &name, 1);
}

bool ozni_project_packaged(const ozni_project *pr, ozni_index mod) {
  return pr->estimates_from != NONE && mod >= pr->estimates_from &&
         (pr->estimates_to == NONE || mod < pr->estimates_to);
}

static void collect_values(ozni_project *pr, ozni_index mi, ozni_index file, const ozni_node *decl) {
  ozni_table *to = ozni_project_packaged(pr, mi) ? pr->packaged_values : pr->values;
  for (ozni_index v = decl->first; v != 0; v = node(pr, file, v)->next) {
    const ozni_node *vn = node(pr, file, v);
    if (vn->kind == OZNI_N_Value && !ozni_table_push(to, &vn->text, nullptr)) {
      pr->c->oom = true;
    }
  }
}

static void collect_items(ozni_project *pr, ozni_index mi, ozni_index file, ozni_index root);

static void collect_item(ozni_project *pr, ozni_index mi, ozni_index file, ozni_index item) {
  const ozni_node *n = node(pr, file, item);
  if (n->kind == OZNI_N_Module) {
    ozni_str name = str_of(pr->c, n->text);
    if (reserved_package(name) && !M(pr, mi)->is_std) {
      diag_node(pr, OZNI_D_PKG_stdReserved, file, n, &name, 1);
      return;
    }
    ozni_index pkg = bundle_package(pr, file, name);
    ozni_index inner = add_module(pr, n->text, file, pkg != NONE ? pkg : M(pr, mi)->pkg, item, M(pr, mi)->is_std);
    if (inner != NONE) {
      collect_items(pr, inner, file, item);
    }
    return;
  }
  if (n->kind == OZNI_N_Dimension) {
    for (ozni_index c = n->first; c != 0; c = node(pr, file, c)->next) {
      const ozni_node *cn = node(pr, file, c);
      if (cn->kind == OZNI_N_Name && reserved_name(pr, M(pr, mi), cn->text)) {
        report_reserved(pr, file, cn);
      } else if (cn->kind == OZNI_N_Name) {
        add_def(pr, mi, cn->text, c, n->local);
      }
    }
    return;
  }
  if (ozni_project_reserved(pr, M(pr, mi), n)) {
    report_reserved(pr, file, n);
    return;
  }
  if (n->kind == OZNI_N_Recipe) {
    M(pr, mi)->has_recipe = true;
  } else if (n->kind == OZNI_N_Menu) {
    M(pr, mi)->has_menu = true;
  }
  if (n->kind == OZNI_N_Axis || n->kind == OZNI_N_Enum) {
    collect_values(pr, mi, file, n);
  }
  if (names_decl(n->kind) && n->text != 0) {
    add_def(pr, mi, n->text, item, n->local);
  }
}

static void collect_items(ozni_project *pr, ozni_index mi, ozni_index file, ozni_index root) {
  for (ozni_index i = node(pr, file, root)->first; i != 0; i = node(pr, file, i)->next) {
    collect_item(pr, mi, file, i);
  }
}

static ozni_index find_module(const ozni_project *pr, ozni_index name) {
  for (ozni_index i = 0; i < ozni_table_count(pr->modules); i++) {
    if (((const ozni_module *)ozni_table_get(pr->modules, i))->name == name) {
      return i;
    }
  }
  return NONE;
}

static ozni_index resolve_module_name(ozni_project *pr, ozni_index from, ozni_str q) {
  ozni_ctx *c = pr->c;
  const ozni_module *m = ozni_table_get(pr->modules, from);
  char buf[1024];
  if (m->pkg != NONE) {
    ozni_str pn = str_of(c, ((const ozni_package *)ozni_table_get(pr->packages, m->pkg))->name);
    if (pn.len + 1 + q.len < sizeof buf) {
      ozni_copy(buf, pn.p, pn.len);
      buf[pn.len] = '.';
      ozni_copy(buf + pn.len + 1, q.p, q.len);
      ozni_index r = find_module(pr, intern(c, buf, pn.len + 1 + q.len));
      if (r != NONE) {
        return r;
      }
    }
  }
  return find_module(pr, intern(c, q.p, q.len));
}

static void add_binding(ozni_project *pr, ozni_index mi, binding b) {
  if (!ozni_table_push(M(pr, mi)->bindings, &b, nullptr)) {
    pr->c->oom = true;
  }
}

static ozni_index last_segment(ozni_ctx *c, ozni_str q) {
  size_t k = q.len;
  while (k > 0 && q.p[k - 1] != '.') {
    k--;
  }
  return intern(c, q.p + k, q.len - k);
}

static void resolve_imports(ozni_project *pr, ozni_index mi) {
  ozni_ctx *c = pr->c;
  ozni_index file = M(pr, mi)->file;
  for (ozni_index i = node(pr, file, M(pr, mi)->root)->first; i != 0; i = node(pr, file, i)->next) {
    const ozni_node *imp = node(pr, file, i);
    if (imp->kind != OZNI_N_Import) {
      continue;
    }
    ozni_str q = str_of(c, imp->text);
    ozni_index target = resolve_module_name(pr, mi, q);
    if (target != NONE && ozni_project_packaged(pr, target) && !ozni_project_packaged(pr, mi)) {
      target = NONE;
    }
    if (target == NONE) {
      diag_node(pr, OZNI_D_NAM_unknownModule, file, imp, &q, 1);
      continue;
    }
    bool names = false;
    for (ozni_index k = imp->first; k != 0; k = node(pr, file, k)->next) {
      const ozni_node *in = node(pr, file, k);
      if (in->kind == OZNI_N_ImportName) {
        names = true;
        ozni_index d = defs_find(M(pr, target), in->text);
        if (d == NONE) {
          ozni_str arg = str_of(c, in->text);
          diag_node(pr, OZNI_D_NAM_undefined, file, in, &arg, 1);
        } else if (def_at(M(pr, target), d)->local) {
          ozni_str args[2] = {str_of(c, in->text), str_of(c, M(pr, target)->name)};
          diag_node(pr, OZNI_D_NAM_importLocal, file, in, args, 2);
        } else {
          add_binding(pr, mi, (binding){in->text, target, d, i});
        }
      } else if (in->kind == OZNI_N_ImportAlias) {
        names = true;
        add_binding(pr, mi, (binding){in->text, target, NONE, i});
      }
    }
    if (!names) {
      add_binding(pr, mi, (binding){last_segment(c, q), target, NONE, i});
    }
  }
}

static ozni_index packaged_def(const ozni_project *pr, ozni_index from_mod, ozni_index name, ozni_index *out_def) {
  for (ozni_index e = pr->estimates_from; e != NONE && e < pr->estimates_to; e++) {
    ozni_index d = e != from_mod ? defs_find(ozni_table_get(pr->modules, e), name) : NONE;
    if (d != NONE) {
      *out_def = d;
      return e;
    }
  }
  return NONE;
}

static bool is_unit(const ozni_project *pr, ozni_index mod, ozni_index def) {
  const ozni_module *m = ozni_table_get(pr->modules, mod);
  return node(pr, m->file, def_at(m, def)->node)->kind == OZNI_N_Unit;
}

static bool is_std_ingredient(const ozni_project *pr, ozni_index mod, ozni_index def) {
  const ozni_module *m = ozni_table_get(pr->modules, mod);
  return m->is_std && node(pr, m->file, def_at(m, def)->node)->kind == OZNI_N_Ingredient;
}

static void check_overrides(ozni_project *pr, ozni_index mi) {
  ozni_module *m = M(pr, mi);
  if (m->is_std) {
    return;
  }
  const ozni_module *prelude = pr->prelude != NONE ? ozni_table_get(pr->modules, pr->prelude) : nullptr;
  for (ozni_index d = 0; d < ozni_table_count(m->defs); d++) {
    const ozni_def *e = def_at(m, d);
    ozni_index from = NONE, from_def = NONE;
    for (ozni_index b = 0; b < ozni_table_count(m->bindings) && from == NONE; b++) {
      const binding *bd = ozni_table_get(m->bindings, b);
      if (bd->name == e->name && bd->def != NONE) {
        from = bd->module;
        from_def = bd->def;
      }
    }
    if (from == NONE && prelude != nullptr && defs_find(prelude, e->name) != NONE) {
      from = pr->prelude;
      from_def = defs_find(prelude, e->name);
    }
    bool unit_kept = from != NONE && is_unit(pr, from, from_def) && !is_unit(pr, mi, d);
    if (from != NONE && is_std_ingredient(pr, from, from_def)) {
      report_reserved(pr, m->file, node(pr, m->file, e->node));
    } else if (from != NONE && !unit_kept && !extends_group(pr, m->file, node(pr, m->file, e->node))) {
      ozni_str args[2] = {str_of(pr->c, e->name), str_of(pr->c, M(pr, from)->name)};
      diag_node(pr, OZNI_D_NAM_localOverride, m->file, node(pr, m->file, e->node), args, 2);
    }
  }
}

/* Import graph checks */

static void import_edges(ozni_project *pr, ozni_index mi, ozni_table *out) {
  ozni_module *m = M(pr, mi);
  for (ozni_index b = 0; b < ozni_table_count(m->bindings); b++) {
    const binding *bd = ozni_table_get(m->bindings, b);
    bool dup = false;
    for (ozni_index k = 0; k < ozni_table_count(out); k++) {
      const binding *o = ozni_table_get(out, k);
      dup = dup || o->module == bd->module;
    }
    if (!dup && !ozni_table_push(out, bd, nullptr)) {
      pr->c->oom = true;
    }
  }
}

static int name_cmp(const ozni_project *pr, ozni_index a, ozni_index b) {
  ozni_str x = str_of(pr->c, ((const ozni_module *)ozni_table_get(pr->modules, a))->name);
  ozni_str y = str_of(pr->c, ((const ozni_module *)ozni_table_get(pr->modules, b))->name);
  size_t n = x.len < y.len ? x.len : y.len;
  int r = n == 0 ? 0 : memcmp(x.p, y.p, n);
  return r != 0 ? r : (x.len < y.len ? -1 : x.len > y.len ? 1 : 0);
}

typedef struct cycle_state {
  ozni_project *pr;
  uint8_t *color;
  ozni_index *stack;
  uint32_t depth;
  ozni_table *reported;
} cycle_state;

static void report_cycle(cycle_state *st, uint32_t from) {
  ozni_project *pr = st->pr;
  uint32_t len = st->depth - from;
  uint32_t best = from;
  for (uint32_t k = from; k < st->depth; k++) {
    if (name_cmp(pr, st->stack[k], st->stack[best]) < 0) {
      best = k;
    }
  }
  ozni_index first = st->stack[best];
  for (ozni_index r = 0; r < ozni_table_count(st->reported); r++) {
    if (*(const ozni_index *)ozni_table_get(st->reported, r) == first) {
      return;
    }
  }
  if (!ozni_table_push(st->reported, &first, nullptr)) {
    pr->c->oom = true;
    return;
  }
  ozni_index next = st->stack[from + (best - from + 1) % len];
  ozni_str args[32];
  uint16_t nargs = 0;
  for (uint32_t k = 0; k <= len && nargs < 32; k++) {
    args[nargs++] = str_of(pr->c, M(pr, st->stack[from + (best - from + k) % len])->name);
  }
  ozni_module *m = M(pr, first);
  for (ozni_index b = 0; b < ozni_table_count(m->bindings); b++) {
    const binding *bd = ozni_table_get(m->bindings, b);
    if (bd->module == next) {
      diag_node(pr, OZNI_D_PKG_importCycle, m->file, node(pr, m->file, bd->target), args, nargs);
      return;
    }
  }
}

static void visit(cycle_state *st, ozni_index mi) {
  ozni_project *pr = st->pr;
  st->color[mi] = 1;
  st->stack[st->depth++] = mi;
  ozni_table *edges = ozni_table_new(pr->c->arena, sizeof(binding));
  if (edges == nullptr) {
    pr->c->oom = true;
    return;
  }
  import_edges(pr, mi, edges);
  for (ozni_index k = 0; k < ozni_table_count(edges); k++) {
    ozni_index t = ((const binding *)ozni_table_get(edges, k))->module;
    if (M(pr, t)->is_std) {
      continue;
    }
    if (st->color[t] == 1) {
      for (uint32_t s = 0; s < st->depth; s++) {
        if (st->stack[s] == t) {
          report_cycle(st, s);
        }
      }
    } else if (st->color[t] == 0) {
      visit(st, t);
    }
  }
  st->depth--;
  st->color[mi] = 2;
}

static void check_graph(ozni_project *pr) {
  ozni_index n = ozni_table_count(pr->modules);
  cycle_state st = {pr, ozni_arena_alloc(pr->c->arena, n + 1), ozni_arena_alloc(pr->c->arena, (n + 1) * sizeof(ozni_index)),
                    0, ozni_table_new(pr->c->arena, sizeof(ozni_index))};
  ozni_index *order = ozni_arena_alloc(pr->c->arena, (n + 1) * sizeof(ozni_index));
  if (st.color == nullptr || st.stack == nullptr || st.reported == nullptr || order == nullptr) {
    pr->c->oom = true;
    return;
  }
  for (ozni_index i = 0; i < n; i++) {
    order[i] = i;
    ozni_index j = i;
    while (j > 0 && name_cmp(pr, order[j - 1], i) > 0) {
      order[j] = order[j - 1];
      j--;
    }
    order[j] = i;
  }
  for (ozni_index k = 0; k < n; k++) {
    if (!M(pr, order[k])->is_std && st.color[order[k]] == 0) {
      visit(&st, order[k]);
    }
  }
  for (ozni_index mi = 0; mi < n; mi++) {
    ozni_module *m = M(pr, mi);
    if (!m->has_recipe || m->has_menu) {
      continue;
    }
    for (ozni_index b = 0; b < ozni_table_count(m->bindings); b++) {
      const binding *bd = ozni_table_get(m->bindings, b);
      if (M(pr, bd->module)->has_menu) {
        ozni_str args[2] = {str_of(pr->c, m->name), str_of(pr->c, M(pr, bd->module)->name)};
        diag_node(pr, OZNI_D_PKG_recipeImportsMenu, m->file, node(pr, m->file, bd->target), args, 2);
      }
    }
  }
}

/* Package-level checks */

static ozni_index requires_field(ozni_project *pr, const ozni_package *p) {
  for (ozni_index i = node(pr, p->file, p->decl)->first; i != 0; i = node(pr, p->file, i)->next) {
    const ozni_node *f = node(pr, p->file, i);
    if (f->kind == OZNI_N_Field && str_eq(str_of(pr->c, f->text), "requires") && f->first != 0 &&
        node(pr, p->file, f->first)->kind == OZNI_N_Record) {
      return f->first;
    }
  }
  return 0;
}

static ozni_index package_named(const ozni_project *pr, ozni_index name, bool want_std) {
  for (ozni_index i = 0; i < ozni_table_count(pr->packages); i++) {
    const ozni_package *p = ozni_table_get(pr->packages, i);
    if (p->name == name && p->is_std == want_std && !p->bundle && i != pr->root_pkg) {
      return i;
    }
  }
  return NONE;
}

static void check_requires(ozni_project *pr) {
  ozni_ctx *c = pr->c;
  if (pr->root_pkg == NONE) {
    return;
  }
  const ozni_package *root = P(pr, pr->root_pkg);
  ozni_index rec = requires_field(pr, root);
  ozni_index std_name = intern(c, "std", 3);
  for (ozni_index e = rec != 0 ? node(pr, root->file, rec)->first : 0; e != 0; e = node(pr, root->file, e)->next) {
    const ozni_node *en = node(pr, root->file, e);
    const ozni_node *val = en->first != 0 ? node(pr, root->file, en->first) : nullptr;
    if (en->kind != OZNI_N_Entry || val == nullptr || val->kind != OZNI_N_String ||
        !ozni_key_first(pr, root->file, node(pr, root->file, rec)->first, e)) {
      continue;
    }
    ozni_str want = str_of(c, val->text);
    ozni_str name = str_of(c, en->text);
    bool range = false;
    for (size_t k = 0; k < want.len; k++) {
      range = range || ozni_strchr("<>=~^* ", want.p[k]) != nullptr;
    }
    if (range) {
      ozni_str args[2] = {name, want};
      diag_node(pr, OZNI_D_PKG_requiresRange, root->file, en, args, 2);
      continue;
    }
    version wv;
    if (!parse_version(want, &wv, 2, 3)) {
      diag_node(pr, OZNI_D_PKG_badVersion, root->file, en, &want, 1);
      continue;
    }
    ozni_index dep = package_named(pr, en->text, en->text == std_name);
    if (dep == NONE || P(pr, dep)->version == 0) {
      continue;
    }
    ozni_str have = str_of(c, P(pr, dep)->version);
    version hv;
    if (!parse_version(have, &hv, 3, 3)) {
      continue;
    }
    ozni_str args[3] = {name, want, have};
    if (wv.part[0] != hv.part[0]) {
      diag_node(pr, OZNI_D_PKG_requiresIncompatible, root->file, en, args, 3);
    } else if (version_cmp(&wv, &hv) > 0) {
      diag_node(pr, OZNI_D_PKG_requiresNewer, root->file, en, args, 3);
    }
  }
  for (ozni_index i = 0; i < ozni_table_count(pr->packages); i++) {
    const ozni_package *p = P(pr, i);
    if (p->is_std || i == pr->root_pkg) {
      continue;
    }
    for (ozni_index j = 0; j < i; j++) {
      const ozni_package *q = P(pr, j);
      if (q->is_std || j == pr->root_pkg || q->name != p->name) {
        continue;
      }
      if ((p->bundle || q->bundle) && p->version == q->version) {
        continue;
      }
      version a, b;
      bool pa = p->version != 0 && parse_version(str_of(c, p->version), &a, 3, 3);
      bool pb = q->version != 0 && parse_version(str_of(c, q->version), &b, 3, 3);
      ozni_str lo = str_of(c, q->version), hi = str_of(c, p->version);
      if (pa && pb && version_cmp(&a, &b) < 0) {
        lo = str_of(c, p->version);
        hi = str_of(c, q->version);
      }
      ozni_str args[3] = {str_of(c, p->name), lo, hi};
      diag_node(pr, OZNI_D_PKG_twoVersions, p->file, node(pr, p->file, p->decl), args, 3);
      break;
    }
  }
  for (ozni_index i = 0; i < pr->nuser; i++) {
    const char *path = c->srcs[i].path;
    const char *slash = ozni_strchr(path, '/');
    if (slash == nullptr || starts_with(path, "deps/") || package_of(pr, path) != pr->root_pkg) {
      continue;
    }
    ozni_index top = intern(c, path, (size_t)(slash - path));
    ozni_index dep = package_named(pr, top, false);
    if (dep == NONE) {
      continue;
    }
    bool seen = false;
    for (ozni_index k = 0; k < i && !seen; k++) {
      const char *other = c->srcs[k].path;
      seen = ozni_strncmp(other, path, (size_t)(slash - path) + 1) == 0 && package_of(pr, other) == pr->root_pkg;
    }
    if (seen) {
      continue;
    }
    ozni_str arg = str_of(c, top);
    const ozni_node *where = node(pr, P(pr, dep)->file, P(pr, dep)->decl);
    ozni_index file = P(pr, dep)->file;
    for (ozni_index e = rec != 0 ? node(pr, root->file, rec)->first : 0; e != 0; e = node(pr, root->file, e)->next) {
      if (node(pr, root->file, e)->text == top) {
        where = node(pr, root->file, e);
        file = root->file;
      }
    }
    diag_node(pr, OZNI_D_PKG_topFolderClash, file, where, &arg, 1);
  }
}

/* Name references */

typedef enum found_kind : uint8_t { F_NONE, F_LOCAL, F_DEF, F_MODULE, F_OTHER, F_AMBIGUOUS } found_kind;

typedef struct found {
  found_kind kind;
  ozni_index module;
  ozni_index def;
} found;

static bool is_builtin(ozni_str s) {
  static const char *const names[] = {
#define OZNI_BUILTIN(n, count, first, second) #n,
#include "builtins.def"
#undef OZNI_BUILTIN
      "kitchen"};
  for (size_t k = 0; k < sizeof names / sizeof names[0]; k++) {
    if (str_eq(s, names[k])) {
      return true;
    }
  }
  return str_eq(s, LANG(hands));
}

static bool scope_has(const walker *w, ozni_index name) {
  for (ozni_index k = 0; k < ozni_table_count(w->scope); k++) {
    if (((const scope_entry *)ozni_table_get(w->scope, k))->name == name) {
      return true;
    }
  }
  return false;
}

static bool has_value(const ozni_table *values, ozni_index name) {
  for (ozni_index v = 0; v < ozni_table_count(values); v++) {
    if (*(const ozni_index *)ozni_table_get(values, v) == name) {
      return true;
    }
  }
  return false;
}

static found find_global(const walker *w, ozni_index name, ozni_index *other_mod) {
  const ozni_project *pr = w->pr;
  const ozni_module *m = ozni_table_get(pr->modules, w->mod);
  *other_mod = NONE;
  ozni_index d = defs_find(m, name);
  if (d != NONE) {
    return (found){F_DEF, w->mod, d};
  }
  found hit = {F_NONE, NONE, NONE};
  for (ozni_index b = 0; b < ozni_table_count(m->bindings); b++) {
    const binding *bd = ozni_table_get(m->bindings, b);
    if (bd->name != name) {
      continue;
    }
    found f = bd->def == NONE ? (found){F_MODULE, bd->module, NONE} : (found){F_DEF, bd->module, bd->def};
    if (hit.kind == F_NONE) {
      hit = f;
    } else if (hit.module != f.module || hit.def != f.def) {
      *other_mod = f.module;
    }
  }
  if (*other_mod != NONE) {
    return (found){F_AMBIGUOUS, hit.module, NONE};
  }
  if (hit.kind != F_NONE) {
    return hit;
  }
  if (pr->prelude != NONE && w->mod != pr->prelude) {
    d = defs_find(ozni_table_get(pr->modules, pr->prelude), name);
    if (d != NONE) {
      return (found){F_DEF, pr->prelude, d};
    }
  }
  bool estimates = w->estimates || ozni_project_packaged(pr, w->mod);
  ozni_index em = estimates ? packaged_def(pr, w->mod, name, &d) : NONE;
  if (em != NONE) {
    return (found){F_DEF, em, d};
  }
  if (is_builtin(str_of(pr->c, name))) {
    return (found){F_OTHER, NONE, NONE};
  }
  if (has_value(pr->values, name) || (estimates && has_value(pr->packaged_values, name))) {
    return (found){F_OTHER, NONE, NONE};
  }
  return (found){F_NONE, NONE, NONE};
}

static found lookup_global(walker *w, ozni_index name, ozni_index file, const ozni_node *at) {
  ozni_project *pr = w->pr;
  ozni_module *m = M(pr, w->mod);
  if (!m->is_std) {
    if (pr->c->limit_hit) {
      return (found){F_OTHER, NONE, NONE};
    }
    if (++pr->c->steps_used > pr->c->lim.steps) {
      char num[24], rev[24];
      size_t n = 0;
      uint64_t v = pr->c->lim.steps;
      do {
        rev[n++] = (char)('0' + v % 10);
        v /= 10;
      } while (v != 0);
      for (size_t k = 0; k < n; k++) {
        num[k] = rev[n - 1 - k];
      }
      ozni_str arg = {num, (uint32_t)n};
      diag_node(pr, OZNI_D_MAC_fuelExhausted, file, at, &arg, 1);
      pr->c->limit_hit = true;
      return (found){F_OTHER, NONE, NONE};
    }
  }
  ozni_index other_mod;
  found f = find_global(w, name, &other_mod);
  if (f.kind == F_AMBIGUOUS) {
    ozni_index a = f.module, b = other_mod;
    if (name_cmp(pr, a, b) > 0) {
      ozni_index t = a;
      a = b;
      b = t;
    }
    ozni_str args[3] = {str_of(pr->c, name), str_of(pr->c, M(pr, a)->name), str_of(pr->c, M(pr, b)->name)};
    diag_node(pr, OZNI_D_NAM_ambiguous, file, at, args, 3);
    return (found){F_AMBIGUOUS, NONE, NONE};
  }
  return f;
}

static void report_undefined(walker *w, ozni_index name, ozni_index file, const ozni_node *at, bool use_name_span) {
  ozni_str arg = str_of(w->pr->c, name), removed[2];
  if (ozni_removed_named(OZNI_RK_AXIS, arg, removed)) {
    uint32_t start = use_name_span && at->name_end > at->name_start ? at->name_start : at->span.start;
    diag(w->pr, OZNI_D_SYN_removedSyntax, file, start, start + arg.len, removed, 2);
  } else if (use_name_span) {
    diag_name(w->pr, OZNI_D_NAM_undefined, file, at, &arg, 1);
  } else {
    diag_node(w->pr, OZNI_D_NAM_undefined, file, at, &arg, 1);
  }
}

static found resolve_name(walker *w, ozni_index name, ozni_index file, const ozni_node *at) {
  if (scope_has(w, name)) {
    return (found){F_LOCAL, NONE, NONE};
  }
  found f = lookup_global(w, name, file, at);
  if (f.kind == F_NONE) {
    report_undefined(w, name, file, at, false);
  } else if (f.kind == F_DEF && w->in_entry) {
    const ozni_def *d = def_at(M(w->pr, f.module), f.def);
    ozni_node_kind k = node(w->pr, M(w->pr, f.module)->file, d->node)->kind;
    if (k == OZNI_N_Kitchen || k == OZNI_N_Options) {
      ozni_str arg = str_of(w->pr->c, name);
      diag_node(w->pr, OZNI_D_NAM_kitchenReference, file, at, &arg, 1);
    }
  }
  return f;
}

static void resolve_type_name(walker *w, ozni_index file, ozni_index i) {
  const ozni_node *t = node(w->pr, file, i);
  ozni_str q = str_of(w->pr->c, t->text);
  const char *dot = ozni_memchr(q.p, '.', q.len);
  if (dot != nullptr) {
    ozni_index head = intern(w->pr->c, q.p, (size_t)(dot - q.p));
    found f = lookup_global(w, head, file, t);
    if (f.kind == F_MODULE) {
      ozni_index rest = intern(w->pr->c, dot + 1, q.len - (size_t)(dot - q.p) - 1);
      ozni_index d = defs_find(M(w->pr, f.module), rest);
      if (d == NONE) {
        report_undefined(w, t->text, file, t, false);
      } else if (def_at(M(w->pr, f.module), d)->local) {
        ozni_str args[2] = {str_of(w->pr->c, rest), str_of(w->pr->c, M(w->pr, f.module)->name)};
        diag_node(w->pr, OZNI_D_NAM_importLocal, file, t, args, 2);
      }
    } else if (f.kind != F_AMBIGUOUS) {
      report_undefined(w, t->text, file, t, false);
    }
    return;
  }
  found f = lookup_global(w, t->text, file, t);
  if (f.kind == F_NONE && !str_eq(q, LANG(Food))) {
    report_undefined(w, t->text, file, t, false);
  }
}

static void resolve_type_ref(walker *w, ozni_index file, ozni_index i);

static void resolve_contains(walker *w, ozni_index file, ozni_index i) {
  for (ozni_index ta = node(w->pr, file, i)->first; ta != 0; ta = node(w->pr, file, ta)->next) {
    if (node(w->pr, file, ta)->kind != OZNI_N_TypeArgs) {
      continue;
    }
    for (ozni_index alt = node(w->pr, file, ta)->first; alt != 0; alt = node(w->pr, file, alt)->next) {
      for (ozni_index a = node(w->pr, file, alt)->first; a != 0; a = node(w->pr, file, a)->next) {
        const ozni_node *an = node(w->pr, file, a);
        if (an->kind == OZNI_N_ContainsArg && an->first != 0) {
          resolve_type_ref(w, file, an->first);
        }
      }
    }
  }
}

static void resolve_type_ref(walker *w, ozni_index file, ozni_index i) {
  resolve_type_name(w, file, i);
  resolve_contains(w, file, i);
}

static const struct {
  const char *words;
  ozni_node_kind kinds[7];
} ref_places[] = {
#define OZNI_REF_ROW(place, text, ...) [OZNI_REF_##place] = {text, {__VA_ARGS__}},
    OZNI_REF_PLACES(OZNI_REF_ROW)
#undef OZNI_REF_ROW
};

static ozni_node_kind kind_refused(const ozni_project *pr, ozni_index mod, ozni_ref_place place, ozni_index name) {
  ozni_index m, d;
  if (!ozni_project_find(pr, mod, name, &m, &d)) {
    return OZNI_N_Error;
  }
  const ozni_module *dm = ozni_table_get(pr->modules, m);
  const ozni_node *decl = node(pr, dm->file, def_at(dm, d)->node);
  for (size_t k = 0; k < sizeof ref_places[place].kinds / sizeof ref_places[place].kinds[0]; k++) {
    if (ref_places[place].kinds[k] != OZNI_N_Error && ref_places[place].kinds[k] == decl->kind) {
      return OZNI_N_Error;
    }
  }
  const ozni_node *made = decl->kind == OZNI_N_Property && decl->first != 0 ? node(pr, dm->file, decl->first) : nullptr;
  if (place == OZNI_REF_PLATE_ON && made != nullptr && made->kind == OZNI_N_Call && made->first != 0 &&
      str_eq(str_of(pr->c, node(pr, dm->file, made->first)->text), "vesselOrder")) {
    return OZNI_N_Error;
  }
  return decl->kind;
}

bool ozni_ref_allowed(const ozni_project *pr, ozni_index mod, ozni_ref_place place, ozni_index name) {
  return kind_refused(pr, mod, place, name) == OZNI_N_Error;
}

const char *ozni_ref_words(ozni_ref_place place) { return ref_places[place].words; }

void ozni_resolve_kind(ozni_resolver *r, ozni_ref_place place, ozni_index name, uint32_t start, uint32_t end) {
  ozni_node_kind refused = kind_refused(r->pr, r->mod, place, name);
  if (refused != OZNI_N_Error) {
    const char *allowed = ref_places[place].words, *word = ozni_decl_word(refused);
    ozni_str args[3] = {str_of(r->pr->c, name), {allowed, (uint32_t)strlen(allowed)}, {word, (uint32_t)strlen(word)}};
    diag(r->pr, OZNI_D_TYP_declarationKind, M(r->pr, r->mod)->file, start, end, args, 3);
  }
}

static void resolve_ref(walker *w, ozni_index file, ozni_index i, ozni_ref_place place) {
  const ozni_node *t = node(w->pr, file, i);
  resolve_type_ref(w, file, i);
  ozni_resolve_kind(w, place, t->text, t->span.start, t->span.start + str_of(w->pr->c, t->text).len);
}

static void resolve_types(walker *w, ozni_index file, ozni_index i) {
  const ozni_node *n = node(w->pr, file, i);
  if (n->kind == OZNI_N_TypeRef) {
    resolve_type_ref(w, file, i);
  } else if (n->kind == OZNI_N_RangedType) {
    if (n->first != 0) {
      resolve_types(w, file, n->first);
    }
  } else if (n->kind == OZNI_N_UnionType || n->kind == OZNI_N_OptionalType || n->kind == OZNI_N_ListType ||
             n->kind == OZNI_N_TupleType || n->kind == OZNI_N_RecordType || n->kind == OZNI_N_TypeField) {
    for (ozni_index c = n->first; c != 0; c = node(w->pr, file, c)->next) {
      if (node(w->pr, file, c)->kind != OZNI_N_Default) {
        resolve_types(w, file, c);
      }
    }
  }
}

static bool push_scope(walker *w, ozni_table **saved) {
  *saved = w->scope;
  ozni_table *copy = ozni_table_new(w->pr->c->arena, sizeof(scope_entry));
  if (copy == nullptr) {
    w->pr->c->oom = true;
    return false;
  }
  for (ozni_index k = 0; k < ozni_table_count(*saved); k++) {
    if (!ozni_table_push(copy, ozni_table_get(*saved, k), nullptr)) {
      w->pr->c->oom = true;
      return false;
    }
  }
  w->scope = copy;
  return true;
}

static void bind(walker *w, ozni_index name, ozni_index file, const ozni_node *at, bool name_span) {
  if (scope_has(w, name)) {
    ozni_str arg = str_of(w->pr->c, name);
    if (name_span) {
      diag_name(w->pr, OZNI_D_NAM_rebind, file, at, &arg, 1);
    } else {
      diag_node(w->pr, OZNI_D_NAM_rebind, file, at, &arg, 1);
    }
    return;
  }
  scope_entry e = {name};
  if (!ozni_table_push(w->scope, &e, nullptr)) {
    w->pr->c->oom = true;
  }
}

static void resolve_expr(walker *w, ozni_index file, ozni_index i);

static void resolve_children(walker *w, ozni_index file, ozni_index i) {
  for (ozni_index c = node(w->pr, file, i)->first; c != 0; c = node(w->pr, file, c)->next) {
    resolve_expr(w, file, c);
  }
}

static void resolve_member(walker *w, ozni_index file, ozni_index i) {
  const ozni_node *n = node(w->pr, file, i);
  const ozni_node *base = n->first != 0 ? node(w->pr, file, n->first) : nullptr;
  if (base == nullptr || base->kind != OZNI_N_Name || scope_has(w, base->text)) {
    resolve_children(w, file, i);
    return;
  }
  found f = lookup_global(w, base->text, file, base);
  if (f.kind == F_MODULE) {
    ozni_index d = defs_find(M(w->pr, f.module), n->text);
    if (d == NONE) {
      report_undefined(w, n->text, file, n, false);
    } else if (def_at(M(w->pr, f.module), d)->local) {
      ozni_str args[2] = {str_of(w->pr->c, n->text), str_of(w->pr->c, M(w->pr, f.module)->name)};
      diag_node(w->pr, OZNI_D_NAM_importLocal, file, n, args, 2);
    }
  } else if (f.kind == F_NONE) {
    report_undefined(w, base->text, file, base, false);
  }
}

static bool enter_depth(walker *w, ozni_index file, const ozni_node *n) {
  ozni_ctx *c = w->pr->c;
  uint32_t limit = M(w->pr, w->mod)->is_std ? ozni_default_limits().depth : c->lim.depth;
  if (c->limit_hit) {
    return false;
  }
  if (++w->depth > limit) {
    char num[24], rev[24];
    size_t len = 0;
    uint32_t v = limit;
    do {
      rev[len++] = (char)('0' + v % 10);
      v /= 10;
    } while (v != 0);
    for (size_t k = 0; k < len; k++) {
      num[k] = rev[len - 1 - k];
    }
    ozni_str arg = {num, (uint32_t)len};
    diag_node(w->pr, OZNI_D_MAC_depthExceeded, file, n, &arg, 1);
    c->limit_hit = true;
    w->depth--;
    return false;
  }
  return true;
}

static void resolve_expr_inner(walker *w, ozni_index file, ozni_index i);

static void resolve_expr(walker *w, ozni_index file, ozni_index i) {
  if (enter_depth(w, file, node(w->pr, file, i))) {
    resolve_expr_inner(w, file, i);
    w->depth--;
  }
}

static void resolve_expr_inner(walker *w, ozni_index file, ozni_index i) {
  const ozni_node *n = node(w->pr, file, i);
  ozni_node_kind k = n->kind;
  if (k == OZNI_N_Name) {
    resolve_name(w, n->text, file, n);
  } else if (k == OZNI_N_Member) {
    resolve_member(w, file, i);
  } else if (k == OZNI_N_TypeRef) {
    resolve_type_ref(w, file, i);
  } else if (k == OZNI_N_Buy) {
    for (ozni_index c = n->first; c != 0; c = node(w->pr, file, c)->next) {
      if (node(w->pr, file, c)->kind == OZNI_N_TypeRef) {
        resolve_ref(w, file, c, OZNI_REF_FOOD);
      } else {
        resolve_expr(w, file, c);
      }
    }
  } else if (k == OZNI_N_Construct) {
    resolve_name(w, n->text, file, n);
    resolve_children(w, file, i);
  } else if (k == OZNI_N_Annotation || k == OZNI_N_Quantity || k == OZNI_N_Number || k == OZNI_N_NumberRange ||
             k == OZNI_N_String || k == OZNI_N_MlString || k == OZNI_N_Bool || k == OZNI_N_Vague ||
             k == OZNI_N_Unstated) {
    return;
  } else {
    resolve_children(w, file, i);
  }
}

static void resolve_block(walker *w, ozni_index file, ozni_index block, bool new_scope);

// A line whose name an earlier line of the recipe's ingredients blocks wrote is a key written twice, which the walk
// of keys.c reports; it is not bound again.
static bool line_before(const walker *w, ozni_index file, ozni_index first, ozni_index line) {
  for (ozni_index s = first; s != 0; s = node(w->pr, file, s)->next) {
    if (node(w->pr, file, s)->kind != OZNI_N_Ingredients) {
      continue;
    }
    for (ozni_index it = node(w->pr, file, s)->first; it != 0; it = node(w->pr, file, it)->next) {
      if (it == line) {
        return false;
      }
      if (node(w->pr, file, it)->text == node(w->pr, file, line)->text) {
        return true;
      }
    }
  }
  return false;
}

static void resolve_ingredients(walker *w, ozni_index file, ozni_index first, const ozni_node *n) {
  for (ozni_index it = n->first; it != 0; it = node(w->pr, file, it)->next) {
    const ozni_node *item = node(w->pr, file, it);
    bool typed = false;
    for (ozni_index c = item->first; c != 0; c = node(w->pr, file, c)->next) {
      if (node(w->pr, file, c)->kind == OZNI_N_TypeRef) {
        typed = true;
        resolve_ref(w, file, c, OZNI_REF_FOOD);
      } else {
        resolve_expr(w, file, c);
      }
    }
    ozni_str s = str_of(w->pr->c, item->text);
    char buf[256];
    if (!typed && s.len > 0 && s.len < sizeof buf) {
      ozni_copy(buf, s.p, s.len);
      if (buf[0] >= 'a' && buf[0] <= 'z') {
        buf[0] = (char)(buf[0] - 'a' + 'A');
      }
      ozni_index tname = intern(w->pr->c, buf, s.len);
      if (lookup_global(w, tname, file, item).kind == F_NONE) {
        report_undefined(w, tname, file, item, true);
      }
      ozni_resolve_kind(w, OZNI_REF_FOOD, tname, item->name_start, item->name_end);
    }
    if (!line_before(w, file, first, it)) {
      bind(w, item->text, file, item, true);
    }
  }
}

static void resolve_serve(walker *w, ozni_index file, const ozni_node *n) {
  for (ozni_index c = n->first; c != 0; c = node(w->pr, file, c)->next) {
    const ozni_node *cn = node(w->pr, file, c);
    if (cn->kind == OZNI_N_After) {
      resolve_children(w, file, c);
      continue;
    }
    if (cn->kind != OZNI_N_Plate) {
      continue;
    }
    for (ozni_index pc = cn->first; pc != 0; pc = node(w->pr, file, pc)->next) {
      const ozni_node *pn = node(w->pr, file, pc);
      if (pn->kind == OZNI_N_On) {
        for (ozni_index t = pn->first; t != 0; t = node(w->pr, file, t)->next) {
          resolve_ref(w, file, t, OZNI_REF_PLATE_ON);
        }
      } else {
        resolve_expr(w, file, pc);
      }
    }
  }
}

static void resolve_stmt(walker *w, ozni_index file, ozni_index i) {
  const ozni_node *n = node(w->pr, file, i);
  ozni_node_kind k = n->kind;
  if (k == OZNI_N_Let) {
    resolve_children(w, file, i);
    bind(w, n->text, file, n, true);
  } else if (k == OZNI_N_LetTuple) {
    for (ozni_index c = n->first; c != 0; c = node(w->pr, file, c)->next) {
      if (node(w->pr, file, c)->kind != OZNI_N_BindName) {
        resolve_expr(w, file, c);
      }
    }
    for (ozni_index c = n->first; c != 0; c = node(w->pr, file, c)->next) {
      if (node(w->pr, file, c)->kind == OZNI_N_BindName && ozni_key_first(w->pr, file, n->first, c)) {
        bind(w, node(w->pr, file, c)->text, file, node(w->pr, file, c), false);
      }
    }
  } else if (k == OZNI_N_If || k == OZNI_N_Repeat) {
    for (ozni_index c = n->first; c != 0; c = node(w->pr, file, c)->next) {
      ozni_node_kind ck = node(w->pr, file, c)->kind;
      if (ck == OZNI_N_Block) {
        resolve_block(w, file, c, true);
      } else if (ck == OZNI_N_If) {
        resolve_stmt(w, file, c);
      } else {
        resolve_expr(w, file, c);
      }
    }
  } else if (k == OZNI_N_Ingredients) {
    resolve_ingredients(w, file, i, n);
  } else if (k == OZNI_N_Serve) {
    resolve_serve(w, file, n);
  } else {
    resolve_expr(w, file, i);
  }
}

static void resolve_block(walker *w, ozni_index file, ozni_index block, bool new_scope) {
  ozni_table *saved = w->scope;
  if (new_scope && !push_scope(w, &saved)) {
    return;
  }
  ozni_index first = node(w->pr, file, block)->first;
  for (ozni_index s = first; s != 0 && !w->pr->c->oom; s = node(w->pr, file, s)->next) {
    if (node(w->pr, file, s)->kind == OZNI_N_Ingredients) {
      resolve_ingredients(w, file, first, node(w->pr, file, s));
    } else {
      resolve_stmt(w, file, s);
    }
  }
  w->scope = saved;
}

static bool food_param_type(const walker *w, ozni_index file, ozni_index type) {
  const ozni_project *pr = w->pr;
  const ozni_node *t = node(pr, file, type);
  if (t->kind != OZNI_N_TypeRef) {
    return false;
  }
  ozni_index m, d, other;
  if (ozni_project_find(pr, w->mod, t->text, &m, &d)) {
    const ozni_module *dm = ozni_table_get(pr->modules, m);
    ozni_node_kind k = node(pr, dm->file, def_at(dm, d)->node)->kind;
    return k == OZNI_N_Ingredient || k == OZNI_N_Alias;
  }
  found_kind fk = find_global(w, t->text, &other).kind;
  return fk == F_NONE || fk == F_AMBIGUOUS;
}

static void resolve_action_output(walker *w, ozni_index file, ozni_index action, ozni_index out) {
  ozni_project *pr = w->pr;
  const ozni_node *on = node(pr, file, out);
  if (on->kind == OZNI_N_TupleType) {
    for (ozni_index c = on->first; c != 0; c = node(pr, file, c)->next) {
      resolve_action_output(w, file, action, c);
    }
    return;
  }
  if (on->kind != OZNI_N_TypeRef) {
    resolve_types(w, file, out);
    return;
  }
  for (ozni_index c = node(pr, file, action)->first; c != 0; c = node(pr, file, c)->next) {
    const ozni_node *cn = node(pr, file, c);
    if (cn->kind != OZNI_N_Param || cn->text != on->text) {
      continue;
    }
    if (cn->first == 0 || !food_param_type(w, file, cn->first)) {
      report_undefined(w, on->text, file, on, false);
    }
    resolve_contains(w, file, out);
    return;
  }
  uint32_t before = ozni_table_count(pr->c->diags);
  resolve_type_ref(w, file, out);
  ozni_index m, d;
  if (ozni_table_count(pr->c->diags) != before || pr->c->limit_hit) {
    return;
  }
  const ozni_module *dm = ozni_project_find(pr, w->mod, on->text, &m, &d) ? ozni_table_get(pr->modules, m) : nullptr;
  ozni_node_kind k = dm != nullptr ? node(pr, dm->file, def_at(dm, d)->node)->kind : OZNI_N_File;
  if (k == OZNI_N_Dish) {
    ozni_resolve_kind(w, OZNI_REF_FOOD, on->text, on->span.start, on->span.start + str_of(pr->c, on->text).len);
  } else if (k != OZNI_N_Ingredient && k != OZNI_N_Alias) {
    report_undefined(w, on->text, file, on, false);
  }
}

static void resolve_decl_types(walker *w, ozni_index file, ozni_index d) {
  const ozni_node *n = node(w->pr, file, d);
  for (ozni_index c = n->first; c != 0; c = node(w->pr, file, c)->next) {
    const ozni_node *cn = node(w->pr, file, c);
    ozni_node_kind k = cn->kind;
    if (k == OZNI_N_TypeRef) {
      if (n->kind != OZNI_N_Rule || c == n->first) {
        resolve_type_ref(w, file, c);
      }
    } else if (k == OZNI_N_Output && n->kind == OZNI_N_Action) {
      for (ozni_index t = cn->first; t != 0; t = node(w->pr, file, t)->next) {
        resolve_action_output(w, file, d, t);
      }
    } else if (k == OZNI_N_Param || k == OZNI_N_Output || k == OZNI_N_TypeField) {
      for (ozni_index t = cn->first; t != 0; t = node(w->pr, file, t)->next) {
        if (node(w->pr, file, t)->kind != OZNI_N_Default) {
          resolve_types(w, file, t);
        }
      }
    } else if (k == OZNI_N_Value || k == OZNI_N_Variant) {
      resolve_decl_types(w, file, c);
    } else if (k == OZNI_N_UnionType || k == OZNI_N_OptionalType || k == OZNI_N_ListType || k == OZNI_N_TupleType ||
               k == OZNI_N_RecordType || k == OZNI_N_RangedType) {
      resolve_types(w, file, c);
    } else if (k == OZNI_N_Uses) {
      for (ozni_index t = cn->first; t != 0; t = node(w->pr, file, t)->next) {
        if (node(w->pr, file, t)->kind == OZNI_N_TypeRef) {
          resolve_type_ref(w, file, t);
        }
      }
    } else if (k == OZNI_N_Takes && cn->first != 0) {
      resolve_expr(w, file, cn->first);
    } else if (k == OZNI_N_Steps && cn->first != 0) {
      resolve_block(w, file, cn->first, true);
    }
  }
}

static void bind_params(walker *w, ozni_index file, ozni_index d) {
  for (ozni_index c = node(w->pr, file, d)->first; c != 0; c = node(w->pr, file, c)->next) {
    const ozni_node *cn = node(w->pr, file, c);
    if (cn->kind == OZNI_N_Param && ozni_key_first(w->pr, file, node(w->pr, file, d)->first, c)) {
      bind(w, cn->text, file, cn, true);
    }
  }
}

static void bind_extended(walker *w, const ozni_node *n) {
  ozni_index name = n->text;
  ozni_project *pr = w->pr;
  ozni_str q = str_of(pr->c, name);
  const char *dot = ozni_memchr(q.p, '.', q.len);
  ozni_index other, d = NONE;
  found f = find_global(w, dot != nullptr ? intern(pr->c, q.p, (size_t)(dot - q.p)) : name, &other);
  if (dot != nullptr && f.kind == F_MODULE) {
    d = defs_find(M(pr, f.module), intern(pr->c, dot + 1, q.len - (size_t)(dot - q.p) - 1));
  } else if (dot == nullptr && f.kind == F_DEF) {
    d = f.def;
  }
  if (d == NONE) {
    if (dot != nullptr ? f.kind != F_AMBIGUOUS : f.kind == F_NONE) {
      ozni_resolve_undefined(w, name, n->name_start, n->name_end);
    }
    return;
  }
  const ozni_module *tm = M(pr, f.module);
  ozni_index target = def_at(tm, d)->node;
  for (ozni_index c = node(pr, tm->file, target)->first; c != 0; c = node(pr, tm->file, c)->next) {
    const ozni_node *cn = node(pr, tm->file, c);
    if (cn->kind == OZNI_N_Param && !scope_has(w, cn->text)) {
      bind(w, cn->text, tm->file, cn, true);
    }
  }
}

static void resolve_bodies(ozni_project *pr, ozni_index mi) {
  ozni_module *m = M(pr, mi);
  walker w = {pr, mi, &pr->asts[m->file], nullptr, false, 0, false};
  for (ozni_index d = 0; d < ozni_table_count(m->defs) && !pr->c->oom; d++) {
    ozni_index dn = def_at(m, d)->node;
    const ozni_node *n = node(pr, m->file, dn);
    w.scope = ozni_table_new(pr->c->arena, sizeof(scope_entry));
    if (w.scope == nullptr) {
      pr->c->oom = true;
      return;
    }
    w.in_entry = n->kind == OZNI_N_Recipe || n->kind == OZNI_N_Menu;
    bind_params(&w, m->file, dn);
    resolve_decl_types(&w, m->file, dn);
    if (w.in_entry) {
      for (ozni_index c = n->first; c != 0; c = node(pr, m->file, c)->next) {
        if (node(pr, m->file, c)->kind == OZNI_N_Block) {
          resolve_block(&w, m->file, c, false);
        }
      }
    }
  }
  for (ozni_index i = node(pr, m->file, m->root)->first; i != 0; i = node(pr, m->file, i)->next) {
    const ozni_node *n = node(pr, m->file, i);
    if (n->kind == OZNI_N_Extend || (n->kind == OZNI_N_Rule && n->text == 0)) {
      w.scope = ozni_table_new(pr->c->arena, sizeof(scope_entry));
      if (w.scope == nullptr) {
        pr->c->oom = true;
        return;
      }
      w.in_entry = false;
      if (n->kind == OZNI_N_Extend) {
        bind_extended(&w, n);
      }
      resolve_decl_types(&w, m->file, i);
    }
  }
}

bool ozni_resolver_init(ozni_project *pr, ozni_index mod, ozni_resolver *r) {
  ozni_table *scope = ozni_table_new(pr->c->arena, sizeof(scope_entry));
  *r = (ozni_resolver){pr, mod, &pr->asts[M(pr, mod)->file], scope, false, 0, false};
  if (scope == nullptr) {
    pr->c->oom = true;
  }
  return scope != nullptr;
}

void ozni_resolver_forget(ozni_resolver *r) { ozni_table_truncate(r->scope, 0); }

void ozni_resolver_know(ozni_resolver *r, ozni_index name) {
  scope_entry e = {name};
  if (!scope_has(r, name) && !ozni_table_push(r->scope, &e, nullptr)) {
    r->pr->c->oom = true;
  }
}

bool ozni_resolve_name(ozni_resolver *r, ozni_index name, uint32_t start, uint32_t end) {
  ozni_index file = M(r->pr, r->mod)->file;
  const ozni_node at = {.span = {file, start, end}};
  return resolve_name(r, name, file, &at).kind != F_NONE;
}

void ozni_resolve_expr(ozni_resolver *r, ozni_index expr) { resolve_expr(r, M(r->pr, r->mod)->file, expr); }

void ozni_resolve_type(ozni_resolver *r, ozni_index type) { resolve_types(r, M(r->pr, r->mod)->file, type); }

void ozni_resolve_undefined(ozni_resolver *r, ozni_index name, uint32_t start, uint32_t end) {
  ozni_str arg = str_of(r->pr->c, name), removed[2];
  if (ozni_removed_named(OZNI_RK_AXIS, arg, removed)) {
    diag(r->pr, OZNI_D_SYN_removedSyntax, M(r->pr, r->mod)->file, start, start + arg.len, removed, 2);
    return;
  }
  diag(r->pr, OZNI_D_NAM_undefined, M(r->pr, r->mod)->file, start, end, &arg, 1);
}

static bool is_estimates(const ozni_project *pr, const ozni_node *n) {
  return n->kind == OZNI_N_Section && str_eq(str_of(pr->c, n->text), "estimates");
}

static void add_section(ozni_project *pr, ozni_estimates_section s, ozni_index name) {
  s.name = name;
  for (ozni_index k = 0; k < ozni_table_count(pr->sections); k++) {
    ozni_estimates_section *e = ozni_table_at(pr->sections, k);
    if (e->target_file == s.target_file && e->target_node == s.target_node && e->packaged != s.packaged) {
      e->shadowed = e->shadowed || e->packaged;
      s.shadowed = s.shadowed || s.packaged;
    }
  }
  if (!ozni_table_push(pr->sections, &s, nullptr)) {
    pr->c->oom = true;
  }
}

static void collect_sections(ozni_project *pr) {
  for (ozni_index mi = 0; mi < ozni_table_count(pr->modules) && !pr->c->oom; mi++) {
    const ozni_module *m = M(pr, mi);
    bool packaged = pr->estimates_pkg != NONE && m->pkg == pr->estimates_pkg;
    for (ozni_index d = 0; d < ozni_table_count(m->defs); d++) {
      const ozni_def *def = def_at(m, d);
      if (node(pr, m->file, def->node)->kind != OZNI_N_Ingredient) {
        continue;
      }
      for (ozni_index c = node(pr, m->file, def->node)->first; c != 0; c = node(pr, m->file, c)->next) {
        if (is_estimates(pr, node(pr, m->file, c))) {
          add_section(pr, (ozni_estimates_section){m->file, def->node, m->file, c, mi, c, 0, packaged, false, false}, def->name);
        }
      }
    }
  }
  for (ozni_index mi = 0; mi < ozni_table_count(pr->modules) && !pr->c->oom; mi++) {
    const ozni_module *m = M(pr, mi);
    bool packaged = pr->estimates_pkg != NONE && m->pkg == pr->estimates_pkg;
    for (ozni_index i = node(pr, m->file, m->root)->first; i != 0; i = node(pr, m->file, i)->next) {
      const ozni_node *n = node(pr, m->file, i);
      ozni_index tm, td;
      if (n->kind != OZNI_N_Extend || n->text2 == 0 || !ozni_project_find(pr, mi, n->text, &tm, &td)) {
        continue;
      }
      const ozni_module *target = M(pr, tm);
      ozni_index tn = def_at(target, td)->node;
      if (node(pr, target->file, tn)->kind != OZNI_N_Ingredient) {
        ozni_str arg = str_of(pr->c, n->text);
        diag_name(pr, OZNI_D_NAM_undefined, m->file, n, &arg, 1);
        continue;
      }
      for (ozni_index c = n->first; c != 0; c = node(pr, m->file, c)->next) {
        if (is_estimates(pr, node(pr, m->file, c))) {
          add_section(pr, (ozni_estimates_section){target->file, tn, m->file, c, mi, i, 0, packaged, false, false}, n->text);
        }
      }
    }
  }
}

bool ozni_project_estimates(const ozni_project *pr, ozni_index file, ozni_index node, ozni_index *out_file,
                            ozni_index *out_node) {
  for (ozni_index k = 0; pr->sections != nullptr && k < ozni_table_count(pr->sections); k++) {
    const ozni_estimates_section *e = ozni_table_get(pr->sections, k);
    if (e->target_file == file && e->target_node == node && !e->shadowed && !e->unusable) {
      *out_file = e->file;
      *out_node = e->node;
      return true;
    }
  }
  return false;
}

/* Loading */

static bool embed(ozni_ctx *c, ozni_source *to, const ozni_std_file *files, size_t n, const char *prefix) {
  size_t np = strlen(prefix);
  for (size_t k = 0; k < n; k++) {
    size_t len = strlen(files[k].path);
    char *path = ozni_arena_alloc(c->arena, np + len + 1);
    if (path == nullptr) {
      return false;
    }
    ozni_copy(path, prefix, np);
    ozni_copy(path + np, files[k].path, len + 1);
    to[k] = (ozni_source){path, files[k].text, files[k].len};
  }
  return true;
}

bool ozni_project_load(ozni_ctx *c, const ozni_source *user, size_t nuser, ozni_project *pr) {
  size_t packaged_from = nuser + ozni_std_file_count;
  size_t total = packaged_from + ozni_estimates_file_count;
  ozni_source *all = ozni_arena_alloc(c->arena, (total + 1) * sizeof *all);
  *pr = (ozni_project){.c = c,
                       .nuser = nuser,
                       .root_pkg = NONE,
                       .std_pkg = NONE,
                       .estimates_pkg = NONE,
                       .estimates_from = NONE,
                       .estimates_to = NONE,
                       .prelude = NONE,
                       .entry_mod = NONE};
  pr->asts = ozni_arena_alloc(c->arena, (total + 1) * sizeof *pr->asts);
  pr->modules = ozni_table_new(c->arena, sizeof(ozni_module));
  pr->packages = ozni_table_new(c->arena, sizeof(ozni_package));
  pr->values = ozni_table_new(c->arena, sizeof(ozni_index));
  pr->packaged_values = ozni_table_new(c->arena, sizeof(ozni_index));
  pr->sections = ozni_table_new(c->arena, sizeof(ozni_estimates_section));
  if (all == nullptr || pr->asts == nullptr || pr->modules == nullptr || pr->packages == nullptr ||
      pr->values == nullptr || pr->packaged_values == nullptr || pr->sections == nullptr) {
    return false;
  }
  for (size_t i = 0; i < nuser; i++) {
    all[i] = user[i];
  }
  if (!embed(c, all + nuser, ozni_std_files, ozni_std_file_count, "std/") ||
      !embed(c, all + packaged_from, ozni_estimates_files, ozni_estimates_file_count, "estimates/")) {
    return false;
  }
  c->srcs = all;
  c->nsrcs = total;
  c->nuser = nuser;
  c->est.on = c->set.estimates != OZNI_ESTIMATES_OFF;
  bool *parsed = ozni_arena_alloc(c->arena, total + 1);
  if (parsed == nullptr) {
    return false;
  }
  for (ozni_index f = 0; f < total && !c->limit_hit; f++) {
    if (admit(c, f)) {
      if (!ozni_parse(c, f, &pr->asts[f])) {
        return false;
      }
      parsed[f] = true;
    }
  }
  for (ozni_index f = (ozni_index)packaged_from; f < total; f++) {
    if (parsed[f] && ozni_strcmp(all[f].path, "estimates/package.ozen") == 0) {
      c->est.version = package_version(pr, f);
    }
  }
  if (ozni_table_count(c->diags) > 0) {
    pr->syntax_errors = true;
    return !c->oom;
  }
  for (ozni_index f = 0; f < total; f++) {
    const char *path = all[f].path;
    if (ozni_strcmp(path, "package.ozen") == 0) {
      pr->root_pkg = ozni_table_count(pr->packages);
      load_manifest(pr, f, "", 0, false);
      if (pr->root_pkg == ozni_table_count(pr->packages)) {
        pr->root_pkg = NONE;
      }
    } else if (ozni_strcmp(path, "std/package.ozen") == 0) {
      pr->std_pkg = ozni_table_count(pr->packages);
      load_manifest(pr, f, "std/", 4, true);
    } else if (f >= packaged_from && ozni_strcmp(path, "estimates/package.ozen") == 0) {
      pr->estimates_pkg = ozni_table_count(pr->packages);
      load_manifest(pr, f, "estimates/", 10, true);
      if (pr->estimates_pkg == ozni_table_count(pr->packages)) {
        pr->estimates_pkg = NONE;
      }
    } else if (starts_with(path, "deps/")) {
      const char *slash = ozni_strchr(path + 5, '/');
      if (slash != nullptr && ozni_strcmp(slash, "/package.ozen") == 0) {
        load_manifest(pr, f, path, (size_t)(slash - path) + 1, false);
      }
    }
  }
  for (ozni_index f = 0; f < nuser && !c->oom; f++) {
    if (parsed[f]) {
      load_bundle(pr, f);
    }
  }
  for (ozni_index f = 0; f < total && !c->oom; f++) {
    const char *path = all[f].path;
    size_t len = strlen(path);
    bool manifest = (len >= 12 && ozni_strcmp(path + len - 12, "package.ozen") == 0 &&
                     (len == 12 || path[len - 13] == '/'));
    if (!parsed[f] || manifest) {
      continue;
    }
    bool packaged = f >= packaged_from;
    ozni_index pkg = packaged ? pr->estimates_pkg : package_of(pr, path);
    bool is_std = packaged || starts_with(path, "std/");
    ozni_index name = module_name_for(pr, f, pkg);
    ozni_index mi = add_module(pr, name, f, pkg, pr->asts[f].root, is_std);
    if (mi == NONE) {
      break;
    }
    if (packaged && pr->estimates_from == NONE) {
      pr->estimates_from = mi;
    }
    if (is_std && str_eq(str_of(c, name), "std.prelude")) {
      pr->prelude = mi;
    }
    collect_items(pr, mi, f, pr->asts[f].root);
  }
  if (pr->estimates_from != NONE) {
    pr->estimates_to = ozni_table_count(pr->modules);
  }
  for (ozni_index mi = 0; mi < ozni_table_count(pr->modules) && !c->oom; mi++) {
    resolve_imports(pr, mi);
  }
  for (ozni_index mi = 0; mi < ozni_table_count(pr->modules) && !c->oom; mi++) {
    check_overrides(pr, mi);
  }
  if (!c->oom) {
    check_graph(pr);
    check_requires(pr);
  }
  for (ozni_index mi = 0; mi < ozni_table_count(pr->modules) && !c->oom; mi++) {
    resolve_bodies(pr, mi);
  }
  if (!c->oom) {
    collect_sections(pr);
  }
  if (!c->oom) {
    ozni_check_keys(pr, parsed);
  }
  if (!c->oom) {
    ozni_defcheck(pr, false);
  }
  return !c->oom;
}

/* Lookups for later phases */

static bool find_qualified(const ozni_project *pr, const ozni_module *m, ozni_str q, ozni_index *out_mod,
                           ozni_index *out_def) {
  uint32_t dot = 0;
  while (dot < q.len && q.p[dot] != '.') {
    dot++;
  }
  if (dot == 0 || dot + 1 >= q.len) {
    return false;
  }
  ozni_index last = intern(pr->c, q.p + dot + 1, q.len - dot - 1);
  for (ozni_index b = 0; b < ozni_table_count(m->bindings); b++) {
    const binding *bd = ozni_table_get(m->bindings, b);
    ozni_str bn = str_of(pr->c, bd->name);
    if (bd->def != NONE || bn.len != dot || memcmp(bn.p, q.p, dot) != 0) {
      continue;
    }
    ozni_index d = defs_find(ozni_table_get(pr->modules, bd->module), last);
    if (d != NONE) {
      *out_mod = bd->module;
      *out_def = d;
      return true;
    }
  }
  return false;
}

static bool find_named(const ozni_project *pr, ozni_index mod, ozni_index name, bool unit, bool estimates,
                       ozni_index *out_mod, ozni_index *out_def) {
  const ozni_module *m = ozni_table_get(pr->modules, mod);
  ozni_str q = str_of(pr->c, name);
  if (ozni_memchr(q.p, '.', q.len) != nullptr) {
    return find_qualified(pr, m, q, out_mod, out_def);
  }
  ozni_index d = defs_find(m, name);
  if (d != NONE && (!unit || is_unit(pr, mod, d))) {
    *out_mod = mod;
    *out_def = d;
    return true;
  }
  ozni_index hit_mod = NONE, hit_def = NONE;
  for (ozni_index b = 0; b < ozni_table_count(m->bindings); b++) {
    const binding *bd = ozni_table_get(m->bindings, b);
    if (bd->name == name && bd->def != NONE && (!unit || is_unit(pr, bd->module, bd->def))) {
      if (hit_mod != NONE && (hit_mod != bd->module || hit_def != bd->def)) {
        return false;
      }
      hit_mod = bd->module;
      hit_def = bd->def;
    }
  }
  if (hit_mod != NONE) {
    *out_mod = hit_mod;
    *out_def = hit_def;
    return true;
  }
  if (pr->prelude != NONE && mod != pr->prelude) {
    d = defs_find(ozni_table_get(pr->modules, pr->prelude), name);
    if (d != NONE && (!unit || is_unit(pr, pr->prelude, d))) {
      *out_mod = pr->prelude;
      *out_def = d;
      return true;
    }
  }
  ozni_index em = estimates || ozni_project_packaged(pr, mod) ? packaged_def(pr, mod, name, &d) : NONE;
  if (em != NONE && (!unit || is_unit(pr, em, d))) {
    *out_mod = em;
    *out_def = d;
    return true;
  }
  return false;
}

bool ozni_project_find(const ozni_project *pr, ozni_index mod, ozni_index name, ozni_index *out_mod,
                       ozni_index *out_def) {
  return find_named(pr, mod, name, false, false, out_mod, out_def);
}

bool ozni_project_find_estimates(const ozni_project *pr, ozni_index mod, ozni_index name, ozni_index *out_mod,
                                 ozni_index *out_def) {
  return find_named(pr, mod, name, false, true, out_mod, out_def);
}

bool ozni_project_find_unit(const ozni_project *pr, ozni_index mod, ozni_index name, ozni_index *out_mod,
                            ozni_index *out_def) {
  return find_named(pr, mod, name, true, false, out_mod, out_def);
}

size_t ozni_project_candidates(const ozni_project *pr, ozni_index mod, ozni_index name, ozni_index *mods,
                               ozni_index *defs, size_t cap) {
  const ozni_module *m = ozni_table_get(pr->modules, mod);
  size_t n = 0;
  ozni_index d = defs_find(m, name);
  if (d != NONE && n < cap) {
    mods[n] = mod;
    defs[n++] = d;
  }
  for (ozni_index b = 0; b < ozni_table_count(m->bindings) && n < cap; b++) {
    const binding *bd = ozni_table_get(m->bindings, b);
    ozni_index hit = bd->def != NONE ? (bd->name == name ? bd->def : NONE)
                                     : defs_find(ozni_table_get(pr->modules, bd->module), name);
    if (hit != NONE) {
      mods[n] = bd->module;
      defs[n++] = hit;
    }
  }
  return n;
}

ozni_index ozni_project_import_target(const ozni_project *pr, ozni_index mod, ozni_index import) {
  const ozni_module *m = ozni_table_get(pr->modules, mod);
  for (ozni_index b = 0; b < ozni_table_count(m->bindings); b++) {
    const binding *bd = ozni_table_get(m->bindings, b);
    if (bd->target == import) {
      return bd->module;
    }
  }
  return NONE;
}

ozni_index ozni_config_decl(const ozni_ctx *c, const ozni_ast *ast, ozni_index item, ozni_node_kind kind) {
  const ozni_node *n = ozni_node_get(ast, item);
  const ozni_node *type = n->kind == OZNI_N_Kitchen && n->first != 0 ? ozni_node_get(ast, n->first) : nullptr;
  bool typed = type != nullptr && type->kind == OZNI_N_TypeRef && !str_eq(str_of(c, type->text), LANG(Kitchen));
  ozni_node_kind is = typed ? OZNI_N_Options : n->kind;
  return is == kind ? item : 0;
}

const ozni_node *ozni_project_node(const ozni_project *pr, ozni_index file, ozni_index i) {
  return ozni_node_get(&pr->asts[file], i);
}

/* Debug output */

bool ozni_render_modules(const ozni_project *pr, ozni_buf *b) {
  ozni_index n = ozni_table_count(pr->modules);
  ozni_index *order = ozni_arena_alloc(pr->c->arena, (n + 1) * sizeof *order);
  if (order == nullptr) {
    return false;
  }
  ozni_index k = 0;
  for (ozni_index i = 0; i < n; i++) {
    if (((const ozni_module *)ozni_table_get(pr->modules, i))->is_std) {
      continue;
    }
    ozni_index j = k++;
    while (j > 0 && name_cmp(pr, order[j - 1], i) > 0) {
      order[j] = order[j - 1];
      j--;
    }
    order[j] = i;
  }
  for (ozni_index i = 0; i < k; i++) {
    const ozni_module *m = ozni_table_get(pr->modules, order[i]);
    ozni_str s = str_of(pr->c, m->name);
    ozni_buf_put(b, s.p, s.len);
    ozni_buf_puts(b, " ");
    ozni_buf_puts(b, pr->c->srcs[m->file].path);
    ozni_buf_puts(b, "\n");
  }
  return !b->failed;
}

typedef struct entry_ref {
  ozni_index mod;
  ozni_index def;
  bool menu;
  ozni_str module;
  ozni_str name;
} entry_ref;

static bool own_module(ozni_project *pr, const ozni_module *m) {
  return !m->is_std && (m->pkg == NONE || m->pkg == pr->root_pkg || P(pr, m->pkg)->bundle);
}

static ozni_str module_path(ozni_project *pr, const ozni_module *m) {
  ozni_str s = str_of(pr->c, m->name);
  if (m->pkg != NONE && m->pkg == pr->root_pkg) {
    ozni_str pn = str_of(pr->c, P(pr, m->pkg)->name);
    if (s.len > pn.len + 1 && memcmp(s.p, pn.p, pn.len) == 0 && s.p[pn.len] == '.') {
      s.p += pn.len + 1;
      s.len -= pn.len + 1;
    }
  }
  return s;
}

static bool str_same(ozni_str a, ozni_str b) { return a.len == b.len && memcmp(a.p, b.p, a.len) == 0; }

static bool is_qualified(ozni_str spec, const entry_ref *e) {
  return spec.len == e->module.len + 1 + e->name.len && memcmp(spec.p, e->module.p, e->module.len) == 0 &&
         spec.p[e->module.len] == '.' && memcmp(spec.p + e->module.len + 1, e->name.p, e->name.len) == 0;
}

static bool names_entry(ozni_str spec, const entry_ref *e) { return str_same(spec, e->name) || is_qualified(spec, e); }

static ozni_table *list_entries(ozni_project *pr) {
  ozni_table *all = ozni_table_new(pr->c->arena, sizeof(entry_ref));
  if (all == nullptr) {
    pr->c->oom = true;
    return nullptr;
  }
  for (ozni_index mi = 0; mi < ozni_table_count(pr->modules); mi++) {
    const ozni_module *m = ozni_table_get(pr->modules, mi);
    if (!own_module(pr, m)) {
      continue;
    }
    for (ozni_index d = 0; d < ozni_table_count(m->defs); d++) {
      const ozni_def *e = ozni_table_get(m->defs, d);
      ozni_node_kind k = node(pr, m->file, e->node)->kind;
      entry_ref r = {mi, d, k == OZNI_N_Menu, module_path(pr, m), str_of(pr->c, e->name)};
      if ((k == OZNI_N_Menu || k == OZNI_N_Recipe) && !ozni_table_push(all, &r, nullptr)) {
        pr->c->oom = true;
        return nullptr;
      }
    }
  }
  return all;
}

static ozni_str qualified(ozni_project *pr, const entry_ref *e) {
  size_t n = e->module.len + 1 + e->name.len;
  char *p = ozni_arena_alloc(pr->c->arena, n + 1);
  if (p == nullptr) {
    pr->c->oom = true;
    return (ozni_str){"", 0};
  }
  ozni_copy(p, e->module.p, e->module.len);
  p[e->module.len] = '.';
  ozni_copy(p + e->module.len + 1, e->name.p, e->name.len);
  p[n] = '\0';
  return (ozni_str){p, (uint32_t)n};
}

static void sort_names(ozni_str *args, uint32_t n) {
  for (uint32_t k = 1; k < n; k++) {
    ozni_str x = args[k];
    uint32_t j = k;
    while (j > 0) {
      ozni_str y = args[j - 1];
      size_t len = x.len < y.len ? x.len : y.len;
      int r = memcmp(y.p, x.p, len);
      if (r < 0 || (r == 0 && y.len <= x.len)) {
        break;
      }
      args[j] = args[j - 1];
      j--;
    }
    args[j] = x;
  }
}

static bool target_names(ozni_project *pr, ozni_str target, const entry_ref *e) {
  const ozni_module *m = ozni_table_get(pr->modules, e->mod);
  const char *path = pr->c->srcs[m->file].path;
  return str_eq(target, path) || str_same(target, e->module) || is_qualified(target, e);
}

static bool resolve_failed(ozni_project *pr, ozni_diag_id id, const ozni_str *args, uint32_t n) {
  ozni_diag_add(pr->c, id, (ozni_span){0, 0, 0}, 0, args, (uint16_t)n);
  return false;
}

bool ozni_project_entry(ozni_project *pr, bool pick) {
  ozni_ctx *c = pr->c;
  pr->entry_mod = NONE;
  pr->entry_node = 0;
  const char *spec = c->set.entry, *target = c->set.target;
  if (spec == nullptr && target == nullptr && !pick) {
    return true;
  }
  ozni_table *all = list_entries(pr);
  if (all == nullptr) {
    return false;
  }
  ozni_str sp = spec != nullptr ? (ozni_str){spec, (uint32_t)strlen(spec)} : (ozni_str){"", 0};
  ozni_str tg = target != nullptr ? (ozni_str){target, (uint32_t)strlen(target)} : (ozni_str){"", 0};
  while (tg.len > 2 && tg.p[0] == '.' && tg.p[1] == '/') {
    tg.p += 2;
    tg.len -= 2;
  }
  bool menus = false;
  for (ozni_index i = 0; spec == nullptr && target == nullptr && i < ozni_table_count(all); i++) {
    menus = menus || ((const entry_ref *)ozni_table_get(all, i))->menu;
  }
  ozni_index count = ozni_table_count(all);
  entry_ref **hits = ozni_arena_alloc(c->arena, (count + 1) * sizeof *hits);
  if (hits == nullptr) {
    c->oom = true;
    return false;
  }
  uint32_t n = 0;
  for (ozni_index i = 0; i < count; i++) {
    entry_ref *e = ozni_table_at(all, i);
    bool hit = target != nullptr  ? target_names(pr, tg, e) && (spec == nullptr || names_entry(sp, e))
               : spec != nullptr ? names_entry(sp, e)
                                 : e->menu == menus;
    if (hit) {
      hits[n++] = e;
    }
  }
  if (n == 0) {
    if (spec == nullptr && target == nullptr) {
      return resolve_failed(pr, OZNI_D_NAM_noEntry, nullptr, 0);
    }
    return resolve_failed(pr, OZNI_D_NAM_noEntry, spec != nullptr ? &sp : &tg, 1);
  }
  if (n > 1) {
    ozni_str *args = ozni_arena_alloc(c->arena, n * sizeof *args);
    if (args == nullptr) {
      c->oom = true;
      return false;
    }
    for (uint32_t k = 0; k < n; k++) {
      args[k] = spec == nullptr && target == nullptr ? hits[k]->name : qualified(pr, hits[k]);
    }
    sort_names(args, n);
    return !c->oom && resolve_failed(pr, OZNI_D_NAM_ambiguousEntry, args, n);
  }
  const ozni_module *m = ozni_table_get(pr->modules, hits[0]->mod);
  pr->entry_mod = hits[0]->mod;
  pr->entry_node = ((const ozni_def *)ozni_table_get(m->defs, hits[0]->def))->node;
  char *copy = ozni_arena_alloc(c->arena, hits[0]->name.len + 1);
  if (copy == nullptr) {
    c->oom = true;
    return false;
  }
  ozni_copy(copy, hits[0]->name.p, hits[0]->name.len);
  copy[hits[0]->name.len] = '\0';
  c->set.entry = copy;
  return true;
}

bool ozni_project_is_entry(const ozni_project *pr, ozni_index mod, ozni_index node_index) {
  return pr->entry_mod != NONE && pr->entry_mod == mod && pr->entry_node == node_index;
}

bool ozni_render_entry(ozni_project *pr, ozni_buf *b) {
  const ozni_module *m = ozni_table_get(pr->modules, pr->entry_mod);
  ozni_buf_puts(b, node(pr, m->file, pr->entry_node)->kind == OZNI_N_Menu ? "entry menu " : "entry recipe ");
  ozni_buf_puts(b, pr->c->set.entry);
  ozni_buf_puts(b, "\n");
  return !b->failed;
}

bool ozni_render_entries(ozni_project *pr, ozni_buf *b) {
  ozni_table *all = list_entries(pr);
  for (ozni_index i = 0; all != nullptr && i < ozni_table_count(all); i++) {
    const entry_ref *e = ozni_table_get(all, i);
    const ozni_module *m = ozni_table_get(pr->modules, e->mod);
    if (pr->entry_mod != NONE &&
        !ozni_project_is_entry(pr, e->mod, ((const ozni_def *)ozni_table_get(m->defs, e->def))->node)) {
      continue;
    }
    ozni_buf_puts(b, e->menu ? "menu " : "recipe ");
    ozni_buf_put(b, e->module.p, e->module.len);
    ozni_buf_puts(b, " ");
    ozni_buf_put(b, e->name.p, e->name.len);
    ozni_buf_puts(b, "\n");
  }
  return all != nullptr && !b->failed;
}

bool ozni_project_entry_shared(ozni_project *pr, const bool *used) {
  ozni_table *all = list_entries(pr);
  uint32_t n = 0;
  ozni_index name = 0;
  if (pr->entry_mod != NONE) {
    const ozni_module *m = ozni_table_get(pr->modules, pr->entry_mod);
    for (ozni_index d = 0; d < ozni_table_count(m->defs); d++) {
      const ozni_def *e = ozni_table_get(m->defs, d);
      name = e->node == pr->entry_node ? e->name : name;
    }
  }
  for (ozni_index i = 0; all != nullptr && i < ozni_table_count(all); i++) {
    const entry_ref *e = ozni_table_get(all, i);
    const ozni_module *m = ozni_table_get(pr->modules, e->mod);
    n += used[e->mod] && ((const ozni_def *)ozni_table_get(m->defs, e->def))->name == name ? 1 : 0;
  }
  return n > 1;
}
