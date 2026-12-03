/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include <string.h>

#include "lang.h"
#include "resolve.h"
#include "text.h"

typedef struct checker {
  ozni_project *pr;
  ozni_index mod;
  ozni_index file;
  ozni_resolver r;
} checker;

typedef struct decl_ref {
  ozni_index mod;
  ozni_index file;
  ozni_index node;
} decl_ref;

static const ozni_node *nd(const checker *k, ozni_index file, ozni_index i) {
  return ozni_project_node(k->pr, file, i);
}

static const ozni_node *own(const checker *k, ozni_index i) { return nd(k, k->file, i); }

static ozni_str text(const checker *k, ozni_index id) { return ozni_intern_get(k->pr->c->names, id); }

static bool is(ozni_str s, const char *z) {
  size_t n = strlen(z);
  return s.len == n && memcmp(s.p, z, n) == 0;
}

static ozni_index intern(checker *k, const char *z) {
  ozni_index id = 0;
  if (!ozni_intern_put(k->pr->c->names, z, strlen(z), &id)) {
    k->pr->c->oom = true;
  }
  return id;
}

static bool find_decl(const checker *k, ozni_index from, ozni_index name, decl_ref *out) {
  ozni_index m, d;
  if (!ozni_project_find(k->pr, from, name, &m, &d)) {
    return false;
  }
  const ozni_module *dm = ozni_project_module(k->pr, m);
  *out = (decl_ref){m, dm->file, ((const ozni_def *)ozni_table_get(dm->defs, d))->node};
  return true;
}

static ozni_index child_named(const checker *k, ozni_index holder, ozni_node_kind kind, const char *name) {
  for (ozni_index c = own(k, holder)->first; c != 0; c = own(k, c)->next) {
    if (own(k, c)->kind == kind && is(text(k, own(k, c)->text), name)) {
      return c;
    }
  }
  return 0;
}

static void each_expr(checker *k, ozni_index list) {
  for (ozni_index c = list != 0 ? own(k, list)->first : 0; c != 0; c = own(k, c)->next) {
    ozni_resolve_expr(&k->r, c);
  }
}

static bool axis_has(const checker *k, decl_ref axis, ozni_index value) {
  for (ozni_index v = nd(k, axis.file, axis.node)->first; v != 0; v = nd(k, axis.file, v)->next) {
    if (nd(k, axis.file, v)->kind == OZNI_N_Value && nd(k, axis.file, v)->text == value) {
      return true;
    }
  }
  return false;
}

static void initial(checker *k, ozni_index decl) {
  ozni_index field = child_named(k, decl, OZNI_N_Field, "initial");
  ozni_index rec = field != 0 ? own(k, field)->first : 0;
  for (ozni_index e = rec != 0 && own(k, rec)->kind == OZNI_N_Record ? own(k, rec)->first : 0; e != 0;
       e = own(k, e)->next) {
    const ozni_node *en = own(k, e);
    decl_ref axis;
    if (en->kind != OZNI_N_Entry ||
        !ozni_resolve_name(&k->r, en->text, en->span.start, en->span.start + text(k, en->text).len) ||
        !find_decl(k, k->mod, en->text, &axis) || nd(k, axis.file, axis.node)->kind != OZNI_N_Axis) {
      continue;
    }
    const ozni_node *v = en->first != 0 ? own(k, en->first) : nullptr;
    if (v != nullptr && v->kind == OZNI_N_Call && v->first != 0) {
      v = own(k, v->first);
    }
    if (v != nullptr && v->kind == OZNI_N_Name && !axis_has(k, axis, v->text)) {
      ozni_resolve_undefined(&k->r, v->text, v->span.start, v->span.end);
    }
  }
}

static void leaves(checker *k, ozni_index holder) {
  ozni_index field = child_named(k, holder, OZNI_N_Field, "leaves");
  for (ozni_index c = field != 0 ? own(k, field)->first : 0; c != 0; c = own(k, c)->next) {
    if (own(k, c)->kind != OZNI_N_On) {
      ozni_resolve_expr(&k->r, c);
      continue;
    }
    for (ozni_index side = own(k, c)->first; side != 0; side = own(k, side)->next) {
      if (own(k, side)->kind == OZNI_N_TypeRef) {
        ozni_resolve_type(&k->r, side);
      } else {
        ozni_resolve_expr(&k->r, side);
      }
    }
  }
}

static bool has_part(const checker *k, decl_ref decl, ozni_index name, uint32_t depth) {
  if (depth > 32) {
    return false;
  }
  for (ozni_index c = nd(k, decl.file, decl.node)->first; c != 0; c = nd(k, decl.file, c)->next) {
    const ozni_node *cn = nd(k, decl.file, c);
    decl_ref parent;
    if (cn->kind == OZNI_N_Section && is(text(k, cn->text), "parts")) {
      for (ozni_index p = cn->first; p != 0; p = nd(k, decl.file, p)->next) {
        const ozni_node *pn = nd(k, decl.file, p);
        if ((pn->kind == OZNI_N_Marker || pn->kind == OZNI_N_Section) && pn->text == name) {
          return true;
        }
      }
    } else if (cn->kind == OZNI_N_TypeRef && find_decl(k, decl.mod, cn->text, &parent) &&
               nd(k, parent.file, parent.node)->kind == OZNI_N_Trait && has_part(k, parent, name, depth + 1)) {
      return true;
    }
  }
  return false;
}

static void parts(checker *k, ozni_index decl) {
  ozni_index section = child_named(k, decl, OZNI_N_Section, "parts");
  for (ozni_index p = section != 0 ? own(k, section)->first : 0; p != 0; p = own(k, p)->next) {
    if (own(k, p)->kind != OZNI_N_Section) {
      continue;
    }
    each_expr(k, child_named(k, p, OZNI_N_Field, "traits"));
    ozni_index extends = child_named(k, p, OZNI_N_Field, "extends");
    const ozni_node *base = extends != 0 && own(k, extends)->first != 0 ? own(k, own(k, extends)->first) : nullptr;
    if (base != nullptr && base->kind == OZNI_N_Name && own(k, decl)->kind == OZNI_N_Ingredient &&
        !has_part(k, (decl_ref){k->mod, k->file, decl}, base->text, 0)) {
      ozni_resolve_undefined(&k->r, base->text, base->span.start, base->span.end);
    }
  }
}

static bool quantity_type(const checker *k, ozni_index type) {
  const ozni_node *t = own(k, type);
  while ((t->kind == OZNI_N_RangedType || t->kind == OZNI_N_OptionalType) && t->first != 0) {
    t = own(k, t->first);
  }
  decl_ref d;
  return t->kind == OZNI_N_TypeRef && find_decl(k, k->mod, t->text, &d) && nd(k, d.file, d.node)->kind == OZNI_N_Name;
}

static void defaults(checker *k, ozni_index holder) {
  for (ozni_index p = own(k, holder)->first; p != 0; p = own(k, p)->next) {
    const ozni_node *pn = own(k, p);
    if (pn->kind == OZNI_N_Value || pn->kind == OZNI_N_Variant) {
      defaults(k, p);
    }
    if ((pn->kind != OZNI_N_Param && pn->kind != OZNI_N_TypeField) || pn->first == 0 ||
        own(k, pn->first)->kind == OZNI_N_Default || !quantity_type(k, pn->first)) {
      continue;
    }
    for (ozni_index c = pn->first; c != 0; c = own(k, c)->next) {
      if (own(k, c)->kind == OZNI_N_Default && own(k, c)->first != 0) {
        ozni_resolve_expr(&k->r, own(k, c)->first);
      }
    }
  }
}

static void know_params(checker *k, decl_ref decl) {
  for (ozni_index c = nd(k, decl.file, decl.node)->first; c != 0; c = nd(k, decl.file, c)->next) {
    if (nd(k, decl.file, c)->kind == OZNI_N_Param) {
      ozni_resolver_know(&k->r, nd(k, decl.file, c)->text);
    }
  }
}

static void action(checker *k, ozni_index decl) {
  decl_ref target = {k->mod, k->file, decl};
  defaults(k, decl);
  if (own(k, decl)->kind == OZNI_N_Action) {
    know_params(k, target);
  } else if (find_decl(k, k->mod, own(k, decl)->text, &target)) {
    know_params(k, target);
  }
  leaves(k, decl);
  for (ozni_index v = own(k, decl)->first; v != 0; v = own(k, v)->next) {
    if (own(k, v)->kind == OZNI_N_Variant) {
      leaves(k, v);
    }
  }
}

static void know_fields(checker *k, decl_ref type, uint32_t depth) {
  if (depth > 32) {
    return;
  }
  for (ozni_index c = nd(k, type.file, type.node)->first; c != 0; c = nd(k, type.file, c)->next) {
    const ozni_node *cn = nd(k, type.file, c);
    decl_ref parent;
    if (cn->kind == OZNI_N_TypeField) {
      ozni_resolver_know(&k->r, cn->text);
    } else if (cn->kind == OZNI_N_TypeRef && find_decl(k, type.mod, cn->text, &parent) &&
               nd(k, parent.file, parent.node)->kind == OZNI_N_Type) {
      know_fields(k, parent, depth + 1);
    }
  }
}

static void checks(checker *k, ozni_index decl) {
  defaults(k, decl);
  know_fields(k, (decl_ref){k->mod, k->file, decl}, 0);
  for (ozni_index c = own(k, decl)->first; c != 0; c = own(k, c)->next) {
    if (own(k, c)->kind == OZNI_N_Check) {
      each_expr(k, c);
    }
  }
}

static void rule(checker *k, ozni_index decl) {
  decl_ref levels;
  bool known = find_decl(k, k->mod, intern(k, LANG(cleaning)), &levels) &&
               nd(k, levels.file, levels.node)->kind == OZNI_N_Axis;
  for (ozni_index c = own(k, decl)->first; c != 0; c = own(k, c)->next) {
    const ozni_node *cn = own(k, c);
    if (cn->kind != OZNI_N_RuleCase) {
      continue;
    }
    if (known && !axis_has(k, levels, cn->text)) {
      ozni_resolve_undefined(&k->r, cn->text, cn->name_start, cn->name_end);
    }
    ozni_str target = cn->first != 0 ? text(k, own(k, cn->first)->text) : (ozni_str){"", 0};
    if (cn->first != 0 && !is(target, LANG(sameFoodSameState)) && !is(target, LANG(sameTool)) &&
        !is(target, LANG(allergicPerson))) {
      ozni_resolve_type(&k->r, cn->first);
    }
  }
}

static void property(checker *k, ozni_index decl) {
  static const char *const constructors[] = {"serveWithin", "keepWarm",    "chilled",    "frozen",
                                             "vessel",      "vesselOrder", "diagnostics"};
  for (size_t i = 0; i < sizeof constructors / sizeof constructors[0]; i++) {
    ozni_resolver_know(&k->r, intern(k, constructors[i]));
  }
  for (ozni_index c = own(k, decl)->first; c != 0; c = own(k, c)->next) {
    const ozni_node *cn = own(k, c);
    bool codes = cn->kind == OZNI_N_Call && cn->first != 0 && is(text(k, own(k, cn->first)->text), "diagnostics");
    if (cn->kind != OZNI_N_Annotation && !codes) {
      ozni_resolve_expr(&k->r, c);
    }
  }
}

// A kitchen chosen by name reaches the API as one more source that holds a copy of its declaration without the
// imports of its file, so the copy is left to the check of the original.
static bool copied(const checker *k, ozni_index decl) {
  const char *chosen = k->pr->c->set.kitchen;
  if (chosen == nullptr || chosen[0] != '<' || ozni_strcmp(chosen, k->pr->c->srcs[k->file].path) != 0) {
    return false;
  }
  for (ozni_index mi = 0; mi < ozni_table_count(k->pr->modules); mi++) {
    const ozni_module *m = ozni_project_module(k->pr, mi);
    for (ozni_index d = 0; !m->is_std && m->file != k->file && d < ozni_table_count(m->defs); d++) {
      const ozni_def *def = ozni_table_get(m->defs, d);
      if (def->name == own(k, decl)->text &&
          ozni_config_decl(k->pr->c, &k->pr->asts[m->file], def->node, OZNI_N_Kitchen) != 0) {
        return true;
      }
    }
  }
  return false;
}

static void kitchen(checker *k, ozni_index decl) {
  if (copied(k, decl)) {
    return;
  }
  for (ozni_index s = own(k, decl)->first; s != 0; s = own(k, s)->next) {
    for (ozni_index f = own(k, s)->kind == OZNI_N_Section ? own(k, s)->first : 0; f != 0; f = own(k, f)->next) {
      ozni_index value = own(k, f)->kind == OZNI_N_Field ? own(k, f)->first : 0;
      const ozni_node *v = value != 0 ? own(k, value) : nullptr;
      if (v != nullptr && v->kind == OZNI_N_Construct) {
        (void)ozni_resolve_name(&k->r, v->text, v->span.start, v->span.start + text(k, v->text).len);
      } else if (v != nullptr && (v->kind == OZNI_N_Name || v->kind == OZNI_N_Member)) {
        ozni_resolve_expr(&k->r, value);
      }
    }
  }
}

static void declaration(checker *k, ozni_index decl) {
  ozni_node_kind kind = own(k, decl)->kind;
  if (kind == OZNI_N_Ingredient || kind == OZNI_N_Trait) {
    defaults(k, decl);
    each_expr(k, child_named(k, decl, OZNI_N_Field, "axes"));
    initial(k, decl);
    leaves(k, decl);
    parts(k, decl);
  } else if (kind == OZNI_N_Action || kind == OZNI_N_Extend) {
    action(k, decl);
  } else if (kind == OZNI_N_Type) {
    checks(k, decl);
  } else if (kind == OZNI_N_Rule) {
    rule(k, decl);
  } else if (kind == OZNI_N_Property) {
    property(k, decl);
  } else if (kind == OZNI_N_Axis || kind == OZNI_N_Recipe || kind == OZNI_N_Menu) {
    defaults(k, decl);
  } else if (ozni_config_decl(k->pr->c, k->r.ast, decl, OZNI_N_Kitchen) != 0) {
    kitchen(k, decl);
  }
}

void ozni_defcheck(ozni_project *pr, bool std) {
  for (ozni_index mi = 0; mi < ozni_table_count(pr->modules) && !pr->c->oom; mi++) {
    const ozni_module *m = ozni_project_module(pr, mi);
    checker k = {.pr = pr, .mod = mi, .file = m->file};
    if (m->is_std != std || !ozni_resolver_init(pr, mi, &k.r)) {
      continue;
    }
    for (ozni_index d = own(&k, m->root)->first; d != 0 && !pr->c->oom; d = own(&k, d)->next) {
      if (!ozni_project_reserved(pr, m, own(&k, d))) {
        ozni_resolver_forget(&k.r);
        declaration(&k, d);
      }
    }
  }
}
