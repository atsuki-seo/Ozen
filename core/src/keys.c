/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include <string.h>

#include "keys.h"
#include "lang.h"
#include "text.h"

typedef enum key_rule : uint8_t {
  KEY_NAME,
  KEY_AXIS,
  KEY_ONCE_ARGUMENT,
  KEY_LINE_NAME,
  KEY_KIND,
  KEY_KITCHEN_ENTRY,
  KEY_CALIBRATION_KEY,
  KEY_CHECK_NAME,
  KEY_CONCENTRATION_KEY,
  KEY_PART_NAME,
  KEY_NAMES_ITEM,
  KEY_WRITTEN,
  KEY_OPTIONS_LIST_ITEM,
  KEY_DINER_LIST_ITEM,
  KEY_SMALL_TOOL,
  KEY_LEVEL_NAME,
  KEY_RULE_CASE
} key_rule;

typedef enum key_owner : uint8_t {
  OWNER_DECLARATION,
  OWNER_PROPERTY,
  OWNER_CONTAINER,
  OWNER_TYPE_REF,
  OWNER_CALLEE,
  OWNER_ANNOTATION,
  OWNER_RECIPE,
  OWNER_OPTIONS_TYPE,
  OWNER_KITCHEN,
  OWNER_MODULE,
  OWNER_FIELD,
  OWNER_BUNDLE,
  OWNER_RULE
} key_owner;

typedef struct key_row {
  const char *name;
  ozni_node_kind container;
  ozni_node_kind child;
  key_rule key;
  key_owner owner;
} key_row;

static const key_row key_rows[] = {
#define OZNI_KEYS(name, container, child, key, owner)                                                                 \
  {name, OZNI_N_##container, OZNI_N_##child, KEY_##key, OWNER_##owner},
#define OZNI_UNKEYED(kind, reason)
#include "keys.def"
#undef OZNI_KEYS
#undef OZNI_UNKEYED
};

[[maybe_unused]] static const ozni_node_kind unkeyed_kinds[] = {
#define OZNI_KEYS(name, container, child, key, owner)
#define OZNI_UNKEYED(kind, reason) OZNI_N_##kind,
#include "keys.def"
#undef OZNI_KEYS
#undef OZNI_UNKEYED
};

typedef struct field_key {
  const char *owner;
  const char *name;
  const char *sort;
  const char *inside;
  const char *repeat;
} field_key;

static const field_key field_keys[] = {
#define OZNI_FIELD(owner, name, sort, type, inside, repeat, id) {owner, name, #sort, inside, #repeat},
#include "fields.def"
#undef OZNI_FIELD
};

typedef struct walk {
  const ozni_project *pr;
  ozni_index file;
  const ozni_ast *ast;
} walk;

typedef struct place {
  const struct place *up;
  ozni_index node;
  ozni_index decl;
  const field_key *row;
  const char *fields;
  ozni_index child;
} place;

typedef struct key {
  ozni_str text;
  bool written;
} key;

static const ozni_node *nd(const walk *w, ozni_index i) { return ozni_node_get(w->ast, i); }

static ozni_str text(const walk *w, ozni_index id) { return ozni_intern_get(w->pr->c->names, id); }

static ozni_str word(const char *z) { return (ozni_str){z, (uint32_t)strlen(z)}; }

static bool is(ozni_str s, const char *z) {
  size_t n = strlen(z);
  return s.len == n && memcmp(s.p, z, n) == 0;
}

static ozni_str written(const walk *w, const ozni_node *n) {
  return (ozni_str){w->pr->c->srcs[w->file].text + n->span.start, n->span.end - n->span.start};
}

static bool blank(char ch) { return ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r'; }

// Written keys compare without their blanks, so `Allergen<egg>` and `Allergen< egg >` are one type.
static bool same_key(key a, key b) {
  if (!a.written && !b.written) {
    return a.text.len == b.text.len && memcmp(a.text.p, b.text.p, a.text.len) == 0;
  }
  uint32_t i = 0, j = 0;
  for (;;) {
    while (i < a.text.len && blank(a.text.p[i])) {
      i++;
    }
    while (j < b.text.len && blank(b.text.p[j])) {
      j++;
    }
    if (i == a.text.len || j == b.text.len) {
      return i == a.text.len && j == b.text.len;
    }
    if (a.text.p[i++] != b.text.p[j++]) {
      return false;
    }
  }
}

void ozni_key_twice(ozni_ctx *c, ozni_span at, ozni_str owner, ozni_str written_key) {
  ozni_str args[2] = {owner, written_key};
  if (!ozni_diag_add(c, OZNI_D_NAM_duplicateArgument, at, 0, args, 2)) {
    c->oom = true;
  }
}

// A type argument is keyed by its axis written with `:` and by its whole text with `has`; `>=`, `<=`, `!=` and
// `lacks` make no key. Any other child is keyed by its kind and name.
static bool sibling_key(const walk *w, ozni_index child, key *out) {
  const ozni_node *c = nd(w, child);
  if (c->kind != OZNI_N_StateArg) {
    *out = (key){text(w, c->text), false};
    return true;
  }
  ozni_str op = text(w, c->text2);
  *out = is(op, "has") ? (key){written(w, c), true} : (key){text(w, c->text), false};
  return is(op, ":") || is(op, "has");
}

bool ozni_key_first(const ozni_project *pr, ozni_index file, ozni_index first, ozni_index child) {
  walk w = {.pr = pr, .file = file, .ast = &pr->asts[file]};
  key k, ek;
  if (!sibling_key(&w, child, &k)) {
    return true;
  }
  for (ozni_index e = first; e != 0 && e != child; e = nd(&w, e)->next) {
    if (nd(&w, e)->kind == nd(&w, child)->kind && sibling_key(&w, e, &ek) && same_key(ek, k)) {
      return false;
    }
  }
  return true;
}

static const field_key *field_row(const char *owner, ozni_str name) {
  for (size_t i = 0; owner != nullptr && i < sizeof field_keys / sizeof field_keys[0]; i++) {
    if (ozni_strcmp(field_keys[i].owner, owner) == 0 && is(name, field_keys[i].name)) {
      return &field_keys[i];
    }
  }
  return nullptr;
}

static bool sort_is(const field_key *row, const char *sort) {
  return row != nullptr && ozni_strcmp(row->sort, sort) == 0;
}

static bool each(const field_key *row) { return row != nullptr && ozni_strcmp(row->repeat, "EACH") == 0; }

static bool keyed_by_row(const field_key *row) {
  return sort_is(row, "PARTS") || sort_is(row, "ENTRIES") || sort_is(row, "FACTORS") ||
         (row != nullptr && ozni_strcmp(row->owner, "dish") == 0 && ozni_strcmp(row->name, "concentration") == 0);
}

static const char *declaration_fields(const ozni_node *n) {
  static const struct {
    ozni_node_kind kind;
    const char *owner;
  } owners[] = {{OZNI_N_Ingredient, "ingredient"}, {OZNI_N_Trait, "trait"},     {OZNI_N_Kind, "kind"},
                {OZNI_N_Vessel, "vessel"},         {OZNI_N_Action, "action"},   {OZNI_N_Kitchen, "kitchen"},
                {OZNI_N_Source, "source"},         {OZNI_N_Package, "package"}, {OZNI_N_Dish, "dish"}};
  if (n->kind == OZNI_N_Extend) {
    return n->text2 != 0 ? "ingredient" : "action";
  }
  for (size_t i = 0; i < sizeof owners / sizeof owners[0]; i++) {
    if (owners[i].kind == n->kind) {
      return owners[i].owner;
    }
  }
  return nullptr;
}

static bool holds_declarations(const ozni_node *n) { return n->kind == OZNI_N_File || n->kind == OZNI_N_Module; }

static place enter(const walk *w, const place *up, ozni_index node) {
  const ozni_node *n = nd(w, node);
  place p = {.up = up, .node = node, .decl = up != nullptr ? up->decl : 0};
  if (up == nullptr) {
    return p;
  }
  const ozni_node *un = nd(w, up->node);
  if (holds_declarations(un)) {
    p.decl = node;
    p.fields = declaration_fields(n);
  } else if (n->kind == OZNI_N_Variant && up->fields != nullptr && ozni_strcmp(up->fields, "action") == 0) {
    p.fields = "variant";
  } else if (n->kind == OZNI_N_Section && sort_is(up->row, "PARTS")) {
    p.fields = up->row->inside;
  } else if ((n->kind == OZNI_N_Section || n->kind == OZNI_N_Field) && up->fields != nullptr) {
    p.row = field_row(up->fields, text(w, n->text));
    if (n->kind == OZNI_N_Section && !keyed_by_row(p.row)) {
      p.fields = p.row != nullptr ? p.row->inside : "";
    }
  }
  return p;
}

static ozni_str options_type(const walk *w, ozni_index decl) {
  const ozni_node *d = nd(w, decl);
  const ozni_node *t = d->first != 0 ? nd(w, d->first) : nullptr;
  return t != nullptr && t->kind == OZNI_N_TypeRef ? text(w, t->text) : word(LANG(Options));
}

static bool named_in(const walk *w, const ozni_node *n, const char *const *names, size_t count) {
  for (size_t i = 0; i < count; i++) {
    if (is(text(w, n->text), names[i])) {
      return true;
    }
  }
  return false;
}

static bool applies(const walk *w, const place *at, const key_row *row) {
  static const char *const levels[] = {"allow", "warn", "deny", "expect"};
  static const char *const lists[] = {"allow", "warn", "deny", "prefer"};
  static const char *const diner[] = {"allergies", "picks"};
  const ozni_node *n = nd(w, at->node);
  const ozni_node *up = at->up != nullptr ? nd(w, at->up->node) : nullptr;
  const ozni_node *up2 = at->up != nullptr && at->up->up != nullptr ? nd(w, at->up->up->node) : nullptr;
  const ozni_node *decl = at->decl != 0 ? nd(w, at->decl) : nullptr;
  if (row->owner == OWNER_PROPERTY || (row->owner == OWNER_DECLARATION && n->kind == OZNI_N_Record)) {
    bool property = decl != nullptr && decl->kind == OZNI_N_Property;
    if (property != (row->owner == OWNER_PROPERTY)) {
      return false;
    }
  }
  switch (row->key) {
  case KEY_KITCHEN_ENTRY:
    return sort_is(at->row, "ENTRIES");
  case KEY_CALIBRATION_KEY:
    return sort_is(at->row, "FACTORS");
  case KEY_PART_NAME:
    return sort_is(at->row, "PARTS");
  case KEY_CONCENTRATION_KEY:
    return keyed_by_row(at->row) && ozni_strcmp(at->row->name, "concentration") == 0;
  case KEY_NAMES_ITEM:
    return sort_is(at->row, "NAMES");
  case KEY_OPTIONS_LIST_ITEM:
    return up != nullptr && up->kind == OZNI_N_Field && up2 != nullptr && up2->kind == OZNI_N_Options &&
           named_in(w, up, lists, 4);
  case KEY_DINER_LIST_ITEM:
    return up != nullptr && up->kind == OZNI_N_Entry && up2 != nullptr &&
           (up2->kind == OZNI_N_Construct ||
            (up2->kind == OZNI_N_Record && decl != nullptr && decl->kind == OZNI_N_Options)) &&
           named_in(w, up, diner, 2);
  case KEY_SMALL_TOOL:
    return up != nullptr && up->kind == OZNI_N_Field && up2 != nullptr && up2->kind == OZNI_N_Kitchen &&
           is(text(w, up->text), "smallTools");
  case KEY_LEVEL_NAME:
    return named_in(w, n, levels, 4);
  case KEY_NAME:
  case KEY_AXIS:
  case KEY_ONCE_ARGUMENT:
  case KEY_LINE_NAME:
  case KEY_KIND:
  case KEY_CHECK_NAME:
  case KEY_WRITTEN:
  case KEY_RULE_CASE:
    return true;
  }
  return false;
}

static bool key_of(const walk *w, const place *at, const key_row *row, ozni_index child, key *out) {
  const ozni_node *c = nd(w, child);
  *out = (key){text(w, c->text), false};
  switch (row->key) {
  case KEY_AXIS: {
    ozni_str op = text(w, c->text2);
    if (is(op, "has")) {
      *out = (key){written(w, c), true};
    }
    return is(op, ":") || is(op, "has");
  }
  case KEY_ONCE_ARGUMENT:
    return ozni_annotation_once_argument(text(w, nd(w, at->node)->text), out->text);
  case KEY_KIND:
    *out = (key){word("ingredients"), false};
    return true;
  case KEY_WRITTEN:
    *out = (key){written(w, c), true};
    return true;
  case KEY_LEVEL_NAME:
    return c->kind == OZNI_N_Name || c->kind == OZNI_N_String;
  case KEY_RULE_CASE:
    *out = c->first != 0 ? (key){written(w, nd(w, c->first)), true} : (key){word(""), false};
    return true;
  case KEY_NAME:
  case KEY_LINE_NAME:
  case KEY_KITCHEN_ENTRY:
  case KEY_CALIBRATION_KEY:
  case KEY_CHECK_NAME:
  case KEY_CONCENTRATION_KEY:
  case KEY_PART_NAME:
  case KEY_NAMES_ITEM:
  case KEY_OPTIONS_LIST_ITEM:
  case KEY_DINER_LIST_ITEM:
  case KEY_SMALL_TOOL:
    return true;
  }
  return false;
}

static ozni_str owner_of(const walk *w, const place *at, const key_row *row) {
  const ozni_node *n = nd(w, at->node);
  const ozni_node *decl = at->decl != 0 ? nd(w, at->decl) : nullptr;
  switch (row->owner) {
  case OWNER_DECLARATION:
  case OWNER_PROPERTY:
  case OWNER_RECIPE:
  case OWNER_KITCHEN:
    return decl != nullptr ? text(w, decl->text) : word("");
  case OWNER_CONTAINER:
  case OWNER_ANNOTATION:
  case OWNER_MODULE:
    return text(w, n->text);
  case OWNER_TYPE_REF: {
    const place *ref = n->kind == OZNI_N_Alt && at->up != nullptr ? at->up->up : at->up;
    return ref != nullptr ? text(w, nd(w, ref->node)->text) : word("");
  }
  case OWNER_CALLEE:
    return n->first != 0 ? text(w, nd(w, n->first)->text) : word("");
  case OWNER_OPTIONS_TYPE:
    return decl != nullptr && decl->kind == OZNI_N_Options ? options_type(w, at->decl) : word(LANG(Options));
  case OWNER_FIELD:
    return n->kind == OZNI_N_Field ? text(w, n->text) : text(w, nd(w, at->up->node)->text);
  case OWNER_BUNDLE:
    return word("bundle");
  case OWNER_RULE:
    return n->text != 0 ? text(w, n->text) : word("rule");
  }
  return word("");
}

static ozni_index items_of(const walk *w, ozni_index container, const key_row *row) {
  ozni_index first = nd(w, container)->first;
  if (row->key == KEY_NAMES_ITEM && first != 0 && nd(w, first)->kind == OZNI_N_List) {
    return nd(w, first)->first;
  }
  return first;
}

static bool same_place(const key_row *a, const key_row *b) {
  return a->container == b->container && ozni_strcmp(a->name, b->name) == 0;
}

static const key_row *row_for(const walk *w, const place *at, const key_row *first, ozni_index child) {
  for (size_t i = (size_t)(first - key_rows); i < sizeof key_rows / sizeof key_rows[0]; i++) {
    if (same_place(&key_rows[i], first) && key_rows[i].child == nd(w, child)->kind && applies(w, at, &key_rows[i])) {
      return &key_rows[i];
    }
  }
  return nullptr;
}

// The ingredients lines of a recipe and the entries of a kitchen are one place over their blocks and sections.
static bool spans_siblings(const key_row *row) { return row->key == KEY_LINE_NAME || row->key == KEY_KITCHEN_ENTRY; }

static bool written_before(const walk *w, const place *at, const key_row *row, ozni_index child, key k) {
  ozni_index from = at->node, until = at->node;
  if (spans_siblings(row) && at->up != nullptr) {
    from = nd(w, at->up->node)->first;
  }
  for (ozni_index s = from; s != 0; s = nd(w, s)->next) {
    place sp = s == at->node ? *at : enter(w, at->up, s);
    if (nd(w, s)->kind == row->container && (s == at->node || applies(w, &sp, row))) {
      for (ozni_index c = items_of(w, s, row); c != 0 && c != child; c = nd(w, c)->next) {
        const key_row *cr = row_for(w, &sp, row, c);
        key ck;
        if (cr != nullptr && key_of(w, &sp, cr, c, &ck) && same_key(ck, k)) {
          return true;
        }
      }
    }
    if (s == until) {
      break;
    }
  }
  return false;
}

// A rule's case without a target is its default level, named by the type the rule comes after.
static ozni_str shown(const walk *w, const place *at, const key_row *row, key k) {
  return row->key == KEY_RULE_CASE && k.text.len == 0 ? written(w, nd(w, nd(w, at->node)->first)) : k.text;
}

static void check_row(const walk *w, const place *at, const key_row *row) {
  for (ozni_index c = items_of(w, at->node, row); c != 0 && !w->pr->c->oom; c = nd(w, c)->next) {
    const key_row *cr = row_for(w, at, row, c);
    key k;
    if (cr != nullptr && key_of(w, at, cr, c, &k) && written_before(w, at, row, c, k)) {
      ozni_key_twice(w->pr->c, (ozni_span){w->file, nd(w, c)->span.start, nd(w, c)->span.end}, owner_of(w, at, cr),
                     shown(w, at, cr, k));
    }
  }
}

static void check_rows(const walk *w, const place *at) {
  ozni_node_kind kind = nd(w, at->node)->kind;
  for (size_t i = 0; i < sizeof key_rows / sizeof key_rows[0]; i++) {
    const key_row *row = &key_rows[i];
    bool first = row->container == kind;
    for (size_t j = 0; j < i && first; j++) {
      first = !same_place(&key_rows[j], row);
    }
    if (first) {
      check_row(w, at, row);
    }
  }
}

static bool field_key_of(const walk *w, const place *at, ozni_index child, ozni_str *space, key *out) {
  static const struct {
    ozni_node_kind kind;
    const char *name;
  } lines[] = {{OZNI_N_Uses, "uses"}, {OZNI_N_Takes, "takes"}, {OZNI_N_Steps, "steps"}, {OZNI_N_Variant, "variant"}};
  const ozni_node *c = nd(w, child);
  if (c->kind == OZNI_N_Field || c->kind == OZNI_N_Section || c->kind == OZNI_N_Marker) {
    *out = (key){text(w, c->text), false};
  } else {
    size_t i = 0;
    while (i < sizeof lines / sizeof lines[0] && lines[i].kind != c->kind) {
      i++;
    }
    if (i == sizeof lines / sizeof lines[0]) {
      return false;
    }
    *out = (key){word(lines[i].name), false};
  }
  *space = out->text;
  const field_key *row = field_row(at->fields, out->text);
  if (each(row) && c->kind == OZNI_N_Variant) {
    *out = (key){text(w, c->text), false};
  } else if (each(row) && c->first != 0) {
    const ozni_node *v = nd(w, c->first);
    const ozni_node *last = v;
    while (last->next != 0) {
      last = nd(w, last->next);
    }
    *out = (key){{w->pr->c->srcs[w->file].text + v->span.start, last->span.end - v->span.start}, true};
  } else {
    *space = word("");
  }
  return true;
}

static void check_fields(const walk *w, const place *at) {
  ozni_str owner = text(w, nd(w, at->decl)->text);
  for (ozni_index c = nd(w, at->node)->first; c != 0 && !w->pr->c->oom; c = nd(w, c)->next) {
    ozni_str space, cs;
    key k, ck;
    if (!field_key_of(w, at, c, &space, &k)) {
      continue;
    }
    for (ozni_index e = nd(w, at->node)->first; e != c; e = nd(w, e)->next) {
      if (field_key_of(w, at, e, &cs, &ck) && same_key((key){cs, false}, (key){space, false}) && same_key(ck, k)) {
        ozni_key_twice(w->pr->c, (ozni_span){w->file, nd(w, c)->span.start, nd(w, c)->span.end}, owner,
                       space.len > 0 ? space : k.text);
        break;
      }
    }
  }
}

static void check_place(const walk *w, const place *at) {
  check_rows(w, at);
  if (at->fields != nullptr && at->decl != 0) {
    check_fields(w, at);
  }
}

// The walk keeps its own stack, one place for each node at most: a chain of operators or a nest of records can be
// deeper than the C stack allows, and a walk that stopped at a depth would leave a key written twice unchecked.
static void visit(const walk *w, place *stack, place top) {
  uint32_t n = 0;
  stack[0] = top;
  stack[0].child = nd(w, top.node)->first;
  check_place(w, &stack[0]);
  while (!w->pr->c->oom) {
    place *at = &stack[n];
    if (at->child == 0) {
      if (n == 0) {
        return;
      }
      n--;
      continue;
    }
    ozni_index c = at->child;
    at->child = nd(w, c)->next;
    stack[++n] = enter(w, at, c);
    stack[n].child = nd(w, c)->first;
    check_place(w, &stack[n]);
  }
}

// The CLI and the bindings add sources: a copy of a kitchen or options block a binding names, and the block the
// condition flags make, which the core reads as its flags whatever its name or place (`find_config` of sema.c).
static bool composed(const ozni_project *pr, ozni_index file, ozni_index decl, bool *seen_options) {
  const char *path = pr->c->srcs[file].path;
  const ozni_node *n = ozni_project_node(pr, file, decl);
  if (path[0] != '<') {
    return false;
  }
  if (ozni_config_copied(pr, file, decl)) {
    return true;
  }
  if (ozni_strcmp(path, "<options>") != 0 || ozni_config_decl(pr->c, &pr->asts[file], decl, OZNI_N_Options) == 0) {
    return false;
  }
  bool flags = *seen_options || is(ozni_intern_get(pr->c->names, n->text), "cli");
  *seen_options = true;
  return flags;
}

void ozni_check_keys(ozni_project *pr, const bool *parsed) {
  size_t most = 0;
  for (ozni_index f = 0; f < pr->c->nsrcs; f++) {
    size_t count = parsed[f] ? ozni_table_count(pr->asts[f].nodes) : 0;
    most = count > most ? count : most;
  }
  place *stack = ozni_arena_alloc(pr->c->arena, (most + 1) * sizeof *stack);
  if (stack == nullptr) {
    pr->c->oom = true;
    return;
  }
  for (ozni_index f = 0; f < pr->c->nsrcs && !pr->c->oom; f++) {
    if (!parsed[f]) {
      continue;
    }
    walk w = {.pr = pr, .file = f, .ast = &pr->asts[f]};
    place root = {.node = w.ast->root};
    bool seen_options = false;
    for (ozni_index d = nd(&w, w.ast->root)->first; d != 0 && !pr->c->oom; d = nd(&w, d)->next) {
      if (!composed(pr, f, d, &seen_options)) {
        visit(&w, stack, enter(&w, &root, d));
      }
    }
  }
}
