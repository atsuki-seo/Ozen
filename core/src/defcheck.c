/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include <string.h>

#include "defcheck.h"
#include "fields.h"
#include "keys.h"
#include "lang.h"
#include "limit.h"
#include "resolve.h"
#include "sema.h"
#include "text.h"

static const ozni_node *nd(const checker *k, ozni_index file, ozni_index i) {
  return ozni_project_node(k->pr, file, i);
}

static const ozni_node *own(const checker *k, ozni_index i) { return nd(k, k->file, i); }

static ozni_str text(const checker *k, ozni_index id) { return ozni_intern_get(k->pr->c->names, id); }

static bool is(ozni_str s, const char *z) {
  size_t n = strlen(z);
  return s.len == n && memcmp(s.p, z, n) == 0;
}

ozni_index ozni_defcheck_intern(checker *k, const char *z) {
  ozni_index id = 0;
  if (!ozni_intern_put(k->pr->c->names, z, strlen(z), &id)) {
    k->pr->c->oom = true;
  }
  return id;
}

bool ozni_defcheck_find_decl(const checker *k, ozni_index from, ozni_index name, decl_ref *out) {
  ozni_index m, d;
  bool found = k->r.estimates ? ozni_project_find_estimates(k->pr, from, name, &m, &d)
                              : ozni_project_find(k->pr, from, name, &m, &d);
  if (!found) {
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

static ozni_index child_of_kind(const checker *k, ozni_index holder, ozni_node_kind kind) {
  for (ozni_index c = own(k, holder)->first; c != 0; c = own(k, c)->next) {
    if (own(k, c)->kind == kind) {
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

static void report(checker *k, ozni_diag_id id, const ozni_node *at, const ozni_str *args, uint16_t nargs) {
  if (!ozni_diag_add(k->pr->c, id, at->span, 0, args, nargs)) {
    k->pr->c->oom = true;
  }
}

static ozni_str word(const char *z) { return (ozni_str){z, (uint32_t)strlen(z)}; }

static void report_at(checker *k, ozni_diag_id id, uint32_t start, uint32_t end, const ozni_str *args, uint16_t nargs) {
  if (!ozni_diag_add(k->pr->c, id, (ozni_span){k->file, start, end}, 0, args, nargs)) {
    k->pr->c->oom = true;
  }
}

static void kind_at(checker *k, ozni_ref_place place, ozni_index at) {
  const ozni_node *n = own(k, at);
  ozni_resolve_kind(&k->r, place, n->text, n->span.start, n->span.start + text(k, n->text).len);
}

static void removed_trait(checker *k, ozni_index at) {
  ozni_str args[2];
  if (ozni_removed_named(OZNI_RK_TRAIT, text(k, own(k, at)->text), args)) {
    report(k, OZNI_D_SYN_removedSyntax, own(k, at), args, 2);
  }
}

static bool std_allergen(const checker *k, decl_ref trait) {
  return ozni_project_module(k->pr, trait.mod)->is_std &&
         is(text(k, nd(k, trait.file, trait.node)->text), LANG(Allergen));
}

static void report_kept(checker *k, bool kept, ozni_diag_id id, uint32_t start, uint32_t end, const ozni_str *args,
                        uint16_t nargs) {
  ozni_index at = ozni_table_count(k->pr->c->diags);
  report_at(k, id, start, end, args, nargs);
  if (kept && ozni_table_count(k->pr->c->diags) > at) {
    ((ozni_diag *)ozni_table_at(k->pr->c->diags, at))->fixed = true;
  }
}

static uint32_t trait_params(const checker *k, decl_ref trait, const ozni_node ***params) {
  uint32_t np = 0, total = 0;
  for (ozni_index c = nd(k, trait.file, trait.node)->first; c != 0; c = nd(k, trait.file, c)->next) {
    total += nd(k, trait.file, c)->kind == OZNI_N_Param ? 1 : 0;
  }
  *params = ozni_arena_alloc(k->pr->c->arena, (total + 1) * sizeof **params);
  if (*params == nullptr) {
    k->pr->c->oom = true;
    return 0;
  }
  for (ozni_index c = nd(k, trait.file, trait.node)->first; c != 0; c = nd(k, trait.file, c)->next) {
    if (nd(k, trait.file, c)->kind == OZNI_N_Param) {
      (*params)[np++] = nd(k, trait.file, c);
    }
  }
  return np;
}

static void missing_args(checker *k, ozni_index ref, decl_ref trait, const bool *taken) {
  const ozni_node **params;
  uint32_t np = trait_params(k, trait, &params);
  const ozni_node *rn = own(k, ref);
  for (uint32_t p = 0; p < np; p++) {
    if (taken == nullptr || !taken[p]) {
      ozni_str args[2] = {text(k, rn->text), text(k, params[p]->text)};
      report_kept(k, std_allergen(k, trait), OZNI_D_NAM_arity, rn->span.start, rn->span.start + args[0].len, args,
                  2);
    }
  }
}

static void each_ref(checker *k, ozni_index list, ozni_ref_place place) {
  for (ozni_index c = list != 0 ? own(k, list)->first : 0; c != 0; c = own(k, c)->next) {
    ozni_resolve_expr(&k->r, c);
    if (own(k, c)->kind == OZNI_N_Name) {
      kind_at(k, place, c);
      if (place == OZNI_REF_PART_TRAITS) {
        removed_trait(k, c);
      }
      decl_ref trait;
      if (place == OZNI_REF_PART_TRAITS && ozni_defcheck_find_decl(k, k->mod, own(k, c)->text, &trait) &&
          nd(k, trait.file, trait.node)->kind == OZNI_N_Trait) {
        missing_args(k, c, trait, nullptr);
      }
    }
  }
}

static bool declares_params(const checker *k, ozni_index name) {
  decl_ref named;
  if (!ozni_defcheck_find_decl(k, k->mod, name, &named) || nd(k, named.file, named.node)->kind != OZNI_N_Trait) {
    return false;
  }
  for (ozni_index c = nd(k, named.file, named.node)->first; c != 0; c = nd(k, named.file, c)->next) {
    if (nd(k, named.file, c)->kind == OZNI_N_Param) {
      return true;
    }
  }
  return false;
}

static ozni_str written(const checker *k, uint32_t start, uint32_t end) {
  return (ozni_str){k->pr->c->srcs[k->file].text + start, end - start};
}

static bool enum_value(checker *k, decl_ref trait, const ozni_node *param, uint32_t start, uint32_t end,
                       ozni_str value, ozni_index name, bool tell) {
  const ozni_node *type = param->first != 0 ? nd(k, trait.file, param->first) : nullptr;
  decl_ref set;
  if (type == nullptr || type->kind != OZNI_N_TypeRef || !ozni_defcheck_find_decl(k, trait.mod, type->text, &set) ||
      nd(k, set.file, set.node)->kind != OZNI_N_Enum || (name != 0 && ozni_defcheck_axis_has(k, set, name))) {
    return true;
  }
  ozni_str args[2] = {text(k, type->text), value};
  if (tell) {
    report_kept(k, std_allergen(k, trait), OZNI_D_TYP_axisValue, start, end, args, 2);
  }
  return false;
}

static bool *enum_args(checker *k, ozni_index ref, decl_ref trait, bool tell, bool *sound) {
  const ozni_node **params;
  uint32_t np = trait_params(k, trait, &params);
  ozni_index ta = child_of_kind(k, ref, OZNI_N_TypeArgs);
  const ozni_node *tn = ta != 0 ? own(k, ta) : nullptr;
  bool *taken = np != 0 ? ozni_arena_alloc(k->pr->c->arena, np) : nullptr;
  if (np != 0 && taken == nullptr) {
    k->pr->c->oom = true;
  }
  if (tn == nullptr || tn->first == 0 || taken == nullptr) {
    return nullptr;
  }
  for (uint32_t p = 0; p < np; p++) {
    taken[p] = false;
  }
  const ozni_node *first = own(k, tn->first);
  if (first->next != 0) {
    uint32_t end = first->span.end;
    for (ozni_index alt = first->next; alt != 0; alt = own(k, alt)->next) {
      end = own(k, alt)->span.end;
    }
    *sound = enum_value(k, trait, params[0], first->span.start, end, written(k, first->span.start, end), 0, tell) &&
             *sound;
    taken[0] = true;
    return taken;
  }
  for (ozni_index a = first->first, at = 0; a != 0; a = own(k, a)->next, at++) {
    const ozni_node *an = own(k, a);
    bool named = an->kind == OZNI_N_StateArg && is(text(k, an->text2), ":");
    uint32_t p = named ? 0 : at;
    while (named && p < np && params[p]->text != an->text) {
      p++;
    }
    if (named && p < np && taken[p] && ozni_key_first(k->pr, k->file, first->first, a)) {
      *sound = false;
      if (tell) {
        ozni_key_twice(k->pr->c, (ozni_span){k->file, an->span.start, an->span.end}, text(k, own(k, ref)->text),
                       text(k, an->text));
      }
      continue;
    }
    if (p >= np || taken[p]) {
      if (!named || p >= np) {
        *sound = false;
        ozni_str args[2] = {text(k, own(k, ref)->text),
                            named ? text(k, an->text) : written(k, an->span.start, an->span.end)};
        if (tell) {
          report_kept(k, std_allergen(k, trait), OZNI_D_NAM_unknownArgument, an->span.start,
                      named ? an->span.start + args[1].len : an->span.end, args, 2);
        }
      }
      continue;
    }
    taken[p] = true;
    const ozni_node *v = named && an->first != 0 ? own(k, an->first) : an;
    if (an->kind == OZNI_N_BareArg || (named && v->kind == OZNI_N_Name)) {
      *sound = enum_value(k, trait, params[p], v->span.start, v->span.start + text(k, v->text).len,
                          text(k, v->text), v->text, tell) &&
               *sound;
    } else {
      *sound = enum_value(k, trait, params[p], v->span.start, v->span.end, written(k, v->span.start, v->span.end), 0,
                          tell) &&
               *sound;
    }
  }
  return taken;
}

static void parents(checker *k, ozni_index decl, ozni_ref_place place, bool args_read) {
  for (ozni_index c = own(k, decl)->first; c != 0; c = own(k, c)->next) {
    if (own(k, c)->kind != OZNI_N_TypeRef) {
      continue;
    }
    kind_at(k, place, c);
    if (place == OZNI_REF_INGREDIENT_PARENT || place == OZNI_REF_TRAIT_PARENT) {
      removed_trait(k, c);
    }
    ozni_index call = child_of_kind(k, c, OZNI_N_CallArgs);
    if (!args_read && call != 0) {
      ozni_removed_row_args removed = ozni_removed_args(OZNI_RM_TRAIT_PARENS);
      report(k, OZNI_D_SYN_removedSyntax, own(k, c), removed.args, 2);
    }
    bool takes = declares_params(k, own(k, c)->text), read = args_read || takes;
    decl_ref trait;
    if (takes && ozni_defcheck_find_decl(k, k->mod, own(k, c)->text, &trait)) {
      bool sound = true;
      const bool *taken = enum_args(k, c, trait, true, &sound);
      if ((place == OZNI_REF_INGREDIENT_PARENT || place == OZNI_REF_TRAIT_PARENT) && call == 0) {
        missing_args(k, c, trait, taken);
      }
    }
    for (ozni_index a = own(k, c)->first; !read && a != 0; a = own(k, a)->next) {
      const ozni_node *an = own(k, a);
      if (an->kind == OZNI_N_TypeArgs) {
        const ozni_source *src = &k->pr->c->srcs[k->file];
        ozni_str args[2] = {text(k, own(k, c)->text), {src->text + an->span.start, an->span.end - an->span.start}};
        report(k, OZNI_D_TYP_traitArgumentIgnored, an, args, 2);
      }
    }
  }
}

bool ozni_defcheck_axis_has(const checker *k, decl_ref axis, ozni_index value) {
  for (ozni_index v = nd(k, axis.file, axis.node)->first; v != 0; v = nd(k, axis.file, v)->next) {
    if (nd(k, axis.file, v)->kind == OZNI_N_Value && nd(k, axis.file, v)->text == value) {
      return true;
    }
  }
  return false;
}

static void initial(checker *k, ozni_index decl) {
  ozni_index field = child_named(k, decl, OZNI_N_Field, FIELD(ingredient_initial));
  ozni_index rec = field != 0 ? own(k, field)->first : 0;
  for (ozni_index e = rec != 0 && own(k, rec)->kind == OZNI_N_Record ? own(k, rec)->first : 0; e != 0;
       e = own(k, e)->next) {
    const ozni_node *en = own(k, e);
    decl_ref axis;
    if (en->kind != OZNI_N_Entry ||
        !ozni_resolve_name(&k->r, en->text, en->span.start, en->span.start + text(k, en->text).len) ||
        !ozni_defcheck_find_decl(k, k->mod, en->text, &axis) || nd(k, axis.file, axis.node)->kind != OZNI_N_Axis) {
      continue;
    }
    const ozni_node *v = en->first != 0 ? own(k, en->first) : nullptr;
    if (v != nullptr && v->kind == OZNI_N_Call && v->first != 0) {
      v = own(k, v->first);
    }
    if (v != nullptr && v->kind == OZNI_N_Name && !ozni_defcheck_axis_has(k, axis, v->text)) {
      ozni_resolve_undefined(&k->r, v->text, v->span.start, v->span.end);
    }
  }
}

static bool food_type(const checker *k, decl_ref action, ozni_index type) {
  const ozni_node *t = nd(k, action.file, type);
  while ((t->kind == OZNI_N_ListType || t->kind == OZNI_N_OptionalType) && t->first != 0) {
    t = nd(k, action.file, t->first);
  }
  decl_ref d;
  if (t->kind != OZNI_N_TypeRef || is(text(k, t->text), LANG(Food))) {
    return t->kind == OZNI_N_TypeRef;
  }
  ozni_node_kind kind =
      ozni_defcheck_find_decl(k, action.mod, t->text, &d) ? nd(k, d.file, d.node)->kind : OZNI_N_Error;
  return kind == OZNI_N_Ingredient || kind == OZNI_N_Alias;
}

static const ozni_node *param_named(const checker *k, decl_ref action, ozni_index name) {
  for (ozni_index c = nd(k, action.file, action.node)->first; c != 0; c = nd(k, action.file, c)->next) {
    if (nd(k, action.file, c)->kind == OZNI_N_Param && nd(k, action.file, c)->text == name) {
      return nd(k, action.file, c);
    }
  }
  return nullptr;
}

static void leaves_of(checker *k, ozni_index field, const decl_ref *action) {
  for (ozni_index c = own(k, field)->first; c != 0; c = own(k, c)->next) {
    if (own(k, c)->kind != OZNI_N_On) {
      ozni_resolve_expr(&k->r, c);
      if (action == nullptr && own(k, c)->kind == OZNI_N_Name) {
        kind_at(k, OZNI_REF_LEAVES, c);
      }
      continue;
    }
    for (ozni_index side = own(k, c)->first; side != 0; side = own(k, side)->next) {
      const ozni_node *sn = own(k, side);
      bool name = action != nullptr && sn->kind == OZNI_N_Name;
      const ozni_node *param = name ? param_named(k, *action, sn->text) : nullptr;
      if (sn->kind == OZNI_N_TypeRef) {
        ozni_resolve_type(&k->r, side);
        kind_at(k, OZNI_REF_LEAVES_ON, side);
      } else if (param == nullptr) {
        ozni_resolve_expr(&k->r, side);
        if (sn->kind == OZNI_N_Name) {
          kind_at(k, OZNI_REF_LEAVES_WHAT, side);
        }
      } else if (param->first == 0 || !food_type(k, *action, param->first)) {
        const char *allowed = ozni_ref_words(OZNI_REF_LEAVES_WHAT), *found = "a parameter that is not a food";
        ozni_str args[3] = {text(k, sn->text), {allowed, (uint32_t)strlen(allowed)}, {found, (uint32_t)strlen(found)}};
        report(k, OZNI_D_TYP_declarationKind, sn, args, 3);
      }
    }
  }
}

static void leaves(checker *k, ozni_index holder, const decl_ref *action) {
  for (ozni_index c = own(k, holder)->first; c != 0; c = own(k, c)->next) {
    if (own(k, c)->kind == OZNI_N_Field && is(text(k, own(k, c)->text), "leaves")) {
      leaves_of(k, c, action);
    }
  }
}

static bool has_part(const checker *k, decl_ref decl, ozni_index name, uint32_t depth) {
  if (depth > OZNI_LV_typeDepth) {
    ozni_limit_hit(k->pr->c, OZNI_LI_typeDepth);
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
    } else if (cn->kind == OZNI_N_TypeRef && !ozni_project_cyclic(k->pr, decl.file, decl.node) &&
               ozni_defcheck_find_decl(k, decl.mod, cn->text, &parent) &&
               nd(k, parent.file, parent.node)->kind == OZNI_N_Trait && has_part(k, parent, name, depth + 1)) {
      return true;
    }
  }
  return false;
}

static void parts(checker *k, ozni_index decl) {
  ozni_index section = child_named(k, decl, OZNI_N_Section, FIELD(ingredient_parts));
  for (ozni_index p = section != 0 ? own(k, section)->first : 0; p != 0; p = own(k, p)->next) {
    if (own(k, p)->kind != OZNI_N_Section) {
      continue;
    }
    each_ref(k, child_named(k, p, OZNI_N_Field, FIELD(part_traits)), OZNI_REF_PART_TRAITS);
    ozni_index extends = child_named(k, p, OZNI_N_Field, FIELD(part_extends));
    const ozni_node *base = extends != 0 && own(k, extends)->first != 0 ? own(k, own(k, extends)->first) : nullptr;
    decl_ref other;
    if (base == nullptr || base->kind != OZNI_N_Name || own(k, decl)->kind != OZNI_N_Ingredient ||
        has_part(k, (decl_ref){k->mod, k->file, decl}, base->text, 0)) {
      continue;
    }
    if (ozni_defcheck_find_decl(k, k->mod, base->text, &other)) {
      kind_at(k, OZNI_REF_PART_EXTENDS, own(k, extends)->first);
    } else {
      ozni_resolve_undefined(&k->r, base->text, base->span.start, base->span.end);
    }
  }
}

static bool part_declared(const checker *k, ozni_index name) {
  for (ozni_index mi = 0; mi < ozni_table_count(k->pr->modules); mi++) {
    const ozni_module *m = ozni_project_module(k->pr, mi);
    for (ozni_index d = 0; m->defs != nullptr && d < ozni_table_count(m->defs); d++) {
      decl_ref decl = {mi, m->file, ((const ozni_def *)ozni_table_get(m->defs, d))->node};
      ozni_node_kind kind = nd(k, decl.file, decl.node)->kind;
      if ((kind == OZNI_N_Ingredient || kind == OZNI_N_Trait) && has_part(k, decl, name, 0)) {
        return true;
      }
    }
  }
  return false;
}

static bool written_states(checker *k, ozni_index type, bool tell, uint32_t depth) {
  bool sound = true;
  decl_ref trait;
  if (own(k, type)->kind == OZNI_N_TypeRef && ozni_defcheck_find_decl(k, k->mod, own(k, type)->text, &trait) &&
      std_allergen(k, trait)) {
    enum_args(k, type, trait, tell, &sound);
    return sound;
  }
  for (ozni_index ta = own(k, type)->first; ta != 0; ta = own(k, ta)->next) {
    for (ozni_index alt = own(k, ta)->kind == OZNI_N_TypeArgs ? own(k, ta)->first : 0; alt != 0;
         alt = own(k, alt)->next) {
      for (ozni_index a = own(k, alt)->first; a != 0; a = own(k, a)->next) {
        const ozni_node *an = own(k, a);
        uint32_t end = an->span.start + text(k, an->text).len;
        decl_ref named;
        if (an->kind == OZNI_N_ContainsArg) {
          if (an->first != 0 && depth < 32) {
            sound = written_states(k, an->first, tell, depth + 1) && sound;
          }
        } else if (an->kind == OZNI_N_BareArg) {
          if (!ozni_defcheck_find_decl(k, k->mod, an->text, &named) && !part_declared(k, an->text)) {
            sound = false;
            if (tell) {
              ozni_resolve_undefined(&k->r, an->text, an->span.start, end);
            }
          }
        } else if (an->kind == OZNI_N_StateArg) {
          if (!(tell ? ozni_resolve_name(&k->r, an->text, an->span.start, end) : true) ||
              !ozni_defcheck_find_decl(k, k->mod, an->text, &named)) {
            sound = false;
            continue;
          }
          const ozni_node *v = an->first != 0 ? own(k, an->first) : nullptr;
          if (v != nullptr && v->kind == OZNI_N_Call && v->first != 0) {
            v = own(k, v->first);
          }
          if (nd(k, named.file, named.node)->kind != OZNI_N_Axis) {
            sound = false;
            if (tell) {
              ozni_resolve_kind(&k->r, OZNI_REF_AXES, an->text, an->span.start, end);
            }
          } else if ((is(text(k, an->text2), "lacks") || is(text(k, an->text2), "has")) &&
                     !is(text(k, nd(k, named.file, named.node)->text2), "set")) {
            sound = false;
            const char *src = k->pr->c->srcs[k->file].text;
            uint32_t from = end;
            while (from < an->span.end && src[from] == ' ') {
              from++;
            }
            ozni_str args[2] = {text(k, an->text), {src + from, an->span.end - from}};
            if (tell) {
              report(k, OZNI_D_TYP_axisValue, an, args, 2);
            }
          } else if (v != nullptr && v->kind == OZNI_N_Name && !ozni_defcheck_axis_has(k, named, v->text)) {
            sound = false;
            ozni_str args[2] = {text(k, an->text), text(k, v->text)};
            if (tell) {
              report(k, OZNI_D_TYP_axisValue, v, args, 2);
            }
          }
        }
      }
    }
  }
  return sound;
}

static void written_type(checker *k, ozni_index type) {
  const ozni_node *t = own(k, type);
  if (t->kind == OZNI_N_UnionType || t->kind == OZNI_N_TupleType) {
    for (ozni_index m = t->first; m != 0; m = own(k, m)->next) {
      written_type(k, m);
    }
  } else if (t->kind == OZNI_N_TypeRef && food_type(k, (decl_ref){k->mod, k->file, 0}, type)) {
    written_states(k, type, true, 0);
  }
}

bool ozni_written_sound(ozni_project *pr, ozni_index mod, ozni_index file, ozni_index type) {
  checker k = {.pr = pr, .mod = mod, .file = file};
  decl_ref named;
  return (is(text(&k, own(&k, type)->text), LANG(Food)) ||
          ozni_defcheck_find_decl(&k, mod, own(&k, type)->text, &named)) &&
         written_states(&k, type, false, 0);
}

static void bought(checker *k, ozni_index node, uint32_t depth) {
  for (ozni_index c = own(k, node)->first; depth < 256 && c != 0; c = own(k, c)->next) {
    if (own(k, node)->kind == OZNI_N_Buy && own(k, c)->kind == OZNI_N_TypeRef) {
      written_type(k, c);
    }
    bought(k, c, depth + 1);
  }
}

static void types(checker *k, ozni_index type, ozni_ref_place place) {
  ozni_node_kind kind = own(k, type)->kind;
  if (kind == OZNI_N_TypeRef) {
    kind_at(k, place, type);
    if (food_type(k, (decl_ref){k->mod, k->file, 0}, type)) {
      written_states(k, type, true, 0);
    }
  } else if (kind == OZNI_N_ListType || kind == OZNI_N_OptionalType || kind == OZNI_N_UnionType ||
             kind == OZNI_N_RangedType) {
    for (ozni_index c = own(k, type)->first; c != 0; c = own(k, c)->next) {
      types(k, c, place);
    }
  }
}

static void results(checker *k, ozni_index decl) {
  ozni_index output = 0;
  for (ozni_index c = own(k, decl)->first; c != 0; c = own(k, c)->next) {
    output = own(k, c)->kind == OZNI_N_Output ? own(k, c)->first : output;
  }
  bool tuple = output != 0 && own(k, output)->kind == OZNI_N_TupleType;
  for (ozni_index t = tuple ? own(k, output)->first : output; t != 0; t = tuple ? own(k, t)->next : 0) {
    decl_ref named;
    if (own(k, t)->kind != OZNI_N_TypeRef || !ozni_defcheck_find_decl(k, k->mod, own(k, t)->text, &named)) {
      continue;
    }
    if (nd(k, named.file, named.node)->kind != OZNI_N_Trait) {
      if (nd(k, named.file, named.node)->kind != OZNI_N_Dish || own(k, decl)->kind != OZNI_N_Recipe) {
        kind_at(k, OZNI_REF_FOOD, t);
      }
      written_states(k, t, true, 0);
    } else if (std_allergen(k, named)) {
      written_states(k, t, true, 0);
    }
  }
}

static void quantity(checker *k, const char *type, ozni_index value, bool computed);

static void concentration_keys(checker *k, ozni_index section) {
  for (ozni_index c = own(k, section)->first; c != 0; c = own(k, c)->next) {
    const ozni_node *key = own(k, c);
    decl_ref named;
    if (key->kind != OZNI_N_Field) {
      continue;
    }
    if (!ozni_defcheck_find_decl(k, k->mod, key->text, &named)) {
      ozni_resolve_undefined(&k->r, key->text, key->span.start, key->span.start + text(k, key->text).len);
    } else {
      kind_at(k, OZNI_REF_CONCENTRATION, c);
    }
    ozni_node_kind written = key->first != 0 ? own(k, key->first)->kind : OZNI_N_Error;
    if (written == OZNI_N_Number || written == OZNI_N_NumberRange) {
      ozni_str args[2] = {{"Quantity", 8}, {"Number", 6}};
      report(k, OZNI_D_TYP_type, own(k, key->first), args, 2);
    } else if (key->first != 0) {
      quantity(k, "Dimensionless", key->first, false);
    }
  }
}

static void mass_keys(checker *k, ozni_index check) {
  const ozni_node *expr = own(k, check)->first != 0 ? own(k, own(k, check)->first) : nullptr;
  for (ozni_index o = expr != nullptr && expr->kind == OZNI_N_Binary ? expr->first : 0; o != 0; o = own(k, o)->next) {
    ozni_index callee = own(k, o)->kind == OZNI_N_Call ? own(k, o)->first : 0;
    ozni_index key = callee != 0 ? own(k, callee)->next : 0;
    if (key == 0 || own(k, callee)->kind != OZNI_N_Name || !is(text(k, own(k, callee)->text), "mass") ||
        own(k, key)->kind != OZNI_N_Name) {
      continue;
    }
    decl_ref named;
    if (!ozni_defcheck_find_decl(k, k->mod, own(k, key)->text, &named)) {
      ozni_resolve_undefined(&k->r, own(k, key)->text, own(k, key)->span.start, own(k, key)->span.end);
    } else {
      kind_at(k, OZNI_REF_CONCENTRATION, key);
    }
  }
}

static void dish_fields(checker *k, ozni_index decl) {
  for (ozni_index c = own(k, decl)->first; c != 0; c = own(k, c)->next) {
    const ozni_node *f = own(k, c);
    if (f->kind == OZNI_N_Check) {
      mass_keys(k, c);
    }
    if (f->kind == OZNI_N_Section && is(text(k, f->text), "concentration")) {
      concentration_keys(k, c);
    }
    if (f->kind != OZNI_N_Field || !is(text(k, f->text), "food") || f->first == 0) {
      continue;
    }
    ozni_index t = f->first;
    ozni_resolve_type(&k->r, t);
    decl_ref named;
    if (own(k, t)->kind != OZNI_N_TypeRef || !ozni_defcheck_find_decl(k, k->mod, own(k, t)->text, &named)) {
      continue;
    }
    if (nd(k, named.file, named.node)->kind != OZNI_N_Trait) {
      kind_at(k, OZNI_REF_FOOD, t);
    }
    if (nd(k, named.file, named.node)->kind != OZNI_N_Trait || std_allergen(k, named)) {
      written_states(k, t, true, 0);
    }
  }
}

static void params(checker *k, ozni_index holder, ozni_ref_place place) {
  for (ozni_index p = own(k, holder)->first; p != 0; p = own(k, p)->next) {
    if (own(k, p)->kind == OZNI_N_Param && own(k, p)->first != 0) {
      types(k, own(k, p)->first, place);
    }
  }
}

static bool quantity_type(const checker *k, ozni_index type) {
  const ozni_node *t = own(k, type);
  while ((t->kind == OZNI_N_RangedType || t->kind == OZNI_N_OptionalType) && t->first != 0) {
    t = own(k, t->first);
  }
  decl_ref d;
  return t->kind == OZNI_N_TypeRef && ozni_defcheck_find_decl(k, k->mod, t->text, &d) &&
         nd(k, d.file, d.node)->kind == OZNI_N_Name;
}

static void defaults(checker *k, ozni_index holder) {
  for (ozni_index p = own(k, holder)->first; p != 0; p = own(k, p)->next) {
    const ozni_node *pn = own(k, p);
    if (pn->kind == OZNI_N_Value || pn->kind == OZNI_N_Variant) {
      defaults(k, p);
    }
    if ((pn->kind != OZNI_N_Param && pn->kind != OZNI_N_TypeField) || pn->first == 0 ||
        own(k, pn->first)->kind == OZNI_N_Default ||
        !(quantity_type(k, pn->first) || food_type(k, (decl_ref){k->mod, k->file, holder}, pn->first))) {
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

static bool declares_mode(const checker *k, decl_ref kind, ozni_index name) {
  for (ozni_index c = nd(k, kind.file, kind.node)->first; c != 0; c = nd(k, kind.file, c)->next) {
    const ozni_node *cn = nd(k, kind.file, c);
    for (ozni_index m = cn->kind == OZNI_N_Field && is(text(k, cn->text), "modes") ? cn->first : 0; m != 0;
         m = nd(k, kind.file, m)->next) {
      if (nd(k, kind.file, m)->text == name) {
        return true;
      }
    }
  }
  return false;
}

static bool uses_args(checker *k, ozni_index entry, bool tell) {
  const ozni_node *en = own(k, entry);
  decl_ref kind;
  bool sound = true;
  if (!ozni_defcheck_find_decl(k, k->mod, en->text, &kind)) {
    return true;
  }
  for (ozni_index ta = en->first; ta != 0; ta = own(k, ta)->next) {
    for (ozni_index alt = own(k, ta)->kind == OZNI_N_TypeArgs ? own(k, ta)->first : 0; alt != 0;
         alt = own(k, alt)->next) {
      for (ozni_index a = own(k, alt)->first; a != 0; a = own(k, a)->next) {
        const ozni_node *an = own(k, a);
        bool mode = an->kind == OZNI_N_BareArg && !declares_mode(k, kind, an->text);
        bool named = an->kind == OZNI_N_StateArg && is(text(k, an->text2), ":") && !is(text(k, an->text), "heated");
        sound = sound && !mode && !named;
        if (tell && mode) {
          ozni_resolve_undefined(&k->r, an->text, an->span.start, an->span.end);
        } else if (tell && named) {
          ozni_str args[2] = {text(k, en->text), text(k, an->text)};
          report(k, OZNI_D_NAM_unknownArgument, an, args, 2);
        }
      }
    }
  }
  return sound;
}

bool ozni_uses_sound(ozni_project *pr, ozni_index mod, ozni_index file, ozni_index entry) {
  checker k = {.pr = pr, .mod = mod, .file = file};
  return ozni_ref_allowed(pr, mod, OZNI_REF_USES, own(&k, entry)->text) && uses_args(&k, entry, false);
}

static void uses(checker *k, ozni_index holder) {
  for (ozni_index u = own(k, holder)->first; u != 0; u = own(k, u)->next) {
    for (ozni_index e = own(k, u)->kind == OZNI_N_Uses ? own(k, u)->first : 0; e != 0; e = own(k, e)->next) {
      if (own(k, e)->kind != OZNI_N_TypeRef) {
        continue;
      }
      kind_at(k, OZNI_REF_USES, e);
      if (ozni_ref_allowed(k->pr, k->mod, OZNI_REF_USES, own(k, e)->text)) {
        uses_args(k, e, true);
      }
    }
  }
}

static void action(checker *k, ozni_index decl) {
  decl_ref target = {k->mod, k->file, decl};
  defaults(k, decl);
  params(k, decl, OZNI_REF_PARAM);
  bool known = own(k, decl)->kind == OZNI_N_Action || ozni_defcheck_find_decl(k, k->mod, own(k, decl)->text, &target);
  if (known) {
    know_params(k, target);
  }
  uses(k, decl);
  leaves(k, decl, known ? &target : nullptr);
  for (ozni_index v = own(k, decl)->first; v != 0; v = own(k, v)->next) {
    if (own(k, v)->kind == OZNI_N_Variant) {
      uses(k, v);
      leaves(k, v, known ? &target : nullptr);
    }
  }
}

static void know_fields(checker *k, decl_ref type, uint32_t depth) {
  if (depth > OZNI_LV_typeDepth) {
    ozni_limit_hit(k->pr->c, OZNI_LI_typeDepth);
    return;
  }
  for (ozni_index c = nd(k, type.file, type.node)->first; c != 0; c = nd(k, type.file, c)->next) {
    const ozni_node *cn = nd(k, type.file, c);
    decl_ref parent;
    if (cn->kind == OZNI_N_TypeField) {
      ozni_resolver_know(&k->r, cn->text);
    } else if (cn->kind == OZNI_N_TypeRef && !ozni_project_cyclic(k->pr, type.file, type.node) &&
               ozni_defcheck_find_decl(k, type.mod, cn->text, &parent) &&
               nd(k, parent.file, parent.node)->kind == OZNI_N_Type) {
      know_fields(k, parent, depth + 1);
    }
  }
}

static bool descends(const checker *k, decl_ref type, const char *root, ozni_node_kind via, uint32_t depth);

static void checks(checker *k, ozni_index decl) {
  defaults(k, decl);
  know_fields(k, (decl_ref){k->mod, k->file, decl}, 0);
  ozni_str name = text(k, own(k, decl)->text);
  bool runs = is(name, LANG(Options)) || descends(k, (decl_ref){k->mod, k->file, decl}, LANG(Options), OZNI_N_Type, 0);
  for (ozni_index c = own(k, decl)->first; c != 0; c = own(k, c)->next) {
    if (own(k, c)->kind != OZNI_N_Check) {
      continue;
    }
    each_expr(k, c);
    if (!runs && own(k, c)->text2 != 0) {
      ozni_str args[2] = {text(k, own(k, c)->text), name};
      report(k, OZNI_D_TYP_checkForm, own(k, c), args, 2);
    }
  }
}

static void rule(checker *k, ozni_index decl) {
  decl_ref levels;
  if (own(k, decl)->first != 0 && own(k, own(k, decl)->first)->kind == OZNI_N_TypeRef) {
    kind_at(k, OZNI_REF_RULE_AFTER, own(k, decl)->first);
  }
  bool known = ozni_defcheck_find_decl(k, k->mod, ozni_defcheck_intern(k, LANG(cleaning)), &levels) &&
               nd(k, levels.file, levels.node)->kind == OZNI_N_Axis;
  for (ozni_index c = own(k, decl)->first; c != 0; c = own(k, c)->next) {
    const ozni_node *cn = own(k, c);
    if (cn->kind != OZNI_N_RuleCase) {
      continue;
    }
    if (known && !ozni_defcheck_axis_has(k, levels, cn->text)) {
      ozni_resolve_undefined(&k->r, cn->text, cn->name_start, cn->name_end);
    }
    ozni_str target = cn->first != 0 ? text(k, own(k, cn->first)->text) : (ozni_str){"", 0};
    if (cn->first != 0 && !is(target, LANG(sameFoodSameState)) && !is(target, LANG(sameTool)) &&
        !is(target, LANG(allergicPerson))) {
      ozni_resolve_type(&k->r, cn->first);
    }
  }
}

typedef enum field_sort : uint8_t {
  FIELD_BOOL,
  FIELD_STRING,
  FIELD_QUANTITY,
  FIELD_VALUE,
  FIELD_NAMES,
  FIELD_TOOLS,
  FIELD_RECORD,
  FIELD_SECTION,
  FIELD_PARTS,
  FIELD_ENTRIES,
  FIELD_FACTORS,
  FIELD_LINE,
  FIELD_OTHER
} field_sort;

typedef enum key_repeat : uint8_t {
  REPEAT_ONCE,
  REPEAT_EACH,
  REPEAT_GROUP_SERVING,
  REPEAT_GROUP_VESSEL,
  REPEAT_BY
} key_repeat;

typedef struct field_row {
  const char *owner;
  const char *name;
  field_sort sort;
  const char *type;
  const char *inside;
  key_repeat repeat;
} field_row;

static const field_row field_rows[] = {
#define OZNI_FIELD(owner, name, sort, type, inside, repeat, id)                                                        \
  {owner, name, FIELD_##sort, type, inside, REPEAT_##repeat},
#include "fields.def"
#undef OZNI_FIELD
};

const char *ozni_field_name(ozni_field_id id) { return field_rows[id].name; }

void ozni_field_lines(ozni_buf *out) {
  for (size_t i = 0; i < sizeof field_rows / sizeof field_rows[0]; i++) {
    ozni_buf_puts(out, field_rows[i].owner);
    ozni_buf_puts(out, " ");
    ozni_buf_puts(out, field_rows[i].name);
    ozni_buf_puts(out, " ");
    ozni_buf_puts(out, field_rows[i].type);
    ozni_buf_puts(out, "\n");
  }
}

static const field_row *row_of(const char *owner, ozni_str name, bool line) {
  for (size_t i = 0; i < sizeof field_rows / sizeof field_rows[0]; i++) {
    const field_row *row = &field_rows[i];
    if ((row->sort == FIELD_LINE) == line && ozni_strcmp(row->owner, owner) == 0 && is(name, row->name)) {
      return row;
    }
  }
  return nullptr;
}

static void unknown_field(checker *k, const char *owner, const ozni_node *at, ozni_str name) {
  ozni_str args[2] = {word(owner), name};
  report_at(k, OZNI_D_NAM_unknownField, at->span.start, at->span.start + name.len, args, 2);
}

const char *ozni_defcheck_sort_word(ozni_node_kind kind) {
  return kind == OZNI_N_Quantity || kind == OZNI_N_Number || kind == OZNI_N_NumberRange ? "Quantity"
         : kind == OZNI_N_String || kind == OZNI_N_MlString                              ? "String"
         : kind == OZNI_N_Bool                                                           ? "Bool"
         : kind == OZNI_N_List                                                           ? "List"
                                                                                         : "Value";
}

static void mistyped(checker *k, const char *want, const ozni_node *value) {
  ozni_str args[2] = {word(want), word(ozni_defcheck_sort_word(value->kind))};
  report(k, OZNI_D_TYP_type, value, args, 2);
}

ozni_value_fault ozni_defcheck_quantity(checker *k, const char *type, ozni_index value, bool computed, ozni_str *got) {
  const ozni_node *v = own(k, value);
  ozni_str unit = {"", 0}, bad = {"", 0};
  if (computed && v->kind == OZNI_N_Call) {
    return OZNI_FAULT_NONE;
  }
  if (v->kind != OZNI_N_Quantity && v->kind != OZNI_N_Number && v->kind != OZNI_N_NumberRange) {
    *got = word(ozni_defcheck_sort_word(v->kind));
    return OZNI_FAULT_SORT;
  }
  for (ozni_index c = v->first; c != 0 && unit.len == 0; c = own(k, c)->next) {
    if (own(k, c)->kind == OZNI_N_QtyPart) {
      unit = text(k, own(k, c)->text2);
    }
  }
  ozni_ival factor;
  ozni_dimvec found = {{0}}, want;
  ozni_index deprecated;
  if (unit.len > 0 && !ozni_units_path(k->pr, k->mod, unit, &factor, &found, &bad, &deprecated)) {
    *got = bad;
    return bad.len > 0 ? OZNI_FAULT_UNIT : OZNI_FAULT_NONE;
  }
  if (ozni_units_type(k->pr, word(type), &want) && memcmp(found.e, want.e, sizeof found.e) != 0) {
    *got = text(k, ozni_units_dim_name(k->pr, found));
    return OZNI_FAULT_DIMENSION;
  }
  return OZNI_FAULT_NONE;
}

static void quantity(checker *k, const char *type, ozni_index value, bool computed) {
  ozni_str got;
  ozni_value_fault fault = ozni_defcheck_quantity(k, type, value, computed, &got);
  const ozni_node *v = own(k, value);
  if (fault == OZNI_FAULT_SORT) {
    mistyped(k, "Quantity", v);
  } else if (fault == OZNI_FAULT_UNIT) {
    report(k, OZNI_D_NAM_unknownUnit, v, &got, 1);
  } else if (fault == OZNI_FAULT_DIMENSION) {
    ozni_str args[2] = {got, word(type)};
    report(k, OZNI_D_TYP_dimension, v, args, 2);
  }
}

static ozni_value_fault one_of_fault(checker *k, const char *type, ozni_index value, ozni_str *got) {
  const ozni_node *v = own(k, value);
  decl_ref set;
  if (v->kind != OZNI_N_Name) {
    *got = word(ozni_defcheck_sort_word(v->kind));
    return OZNI_FAULT_SORT;
  }
  ozni_node_kind kind = ozni_defcheck_find_decl(k, k->mod, ozni_defcheck_intern(k, type), &set)
                            ? nd(k, set.file, set.node)->kind
                            : OZNI_N_Error;
  if ((kind == OZNI_N_Enum || kind == OZNI_N_Axis) && !ozni_defcheck_axis_has(k, set, v->text)) {
    *got = text(k, v->text);
    return OZNI_FAULT_VALUE;
  }
  return OZNI_FAULT_NONE;
}

static void one_of(checker *k, const char *type, ozni_index value) {
  ozni_str got;
  ozni_value_fault fault = one_of_fault(k, type, value, &got);
  if (fault == OZNI_FAULT_SORT) {
    mistyped(k, type, own(k, value));
  } else if (fault == OZNI_FAULT_VALUE) {
    ozni_str args[2] = {word(type), got};
    report(k, OZNI_D_TYP_axisValue, own(k, value), args, 2);
  }
}

static bool is_tool(const checker *k, decl_ref named, uint32_t depth) {
  for (ozni_index c = depth < OZNI_LV_typeDepth ? nd(k, named.file, named.node)->first : 0; c != 0;
       c = nd(k, named.file, c)->next) {
    const ozni_node *cn = nd(k, named.file, c);
    decl_ref parent;
    if (cn->kind == OZNI_N_TypeRef &&
        (is(text(k, cn->text), LANG(Tool)) ||
         (!ozni_project_cyclic(k->pr, named.file, named.node) &&
          ozni_defcheck_find_decl(k, named.mod, cn->text, &parent) &&
          (nd(k, parent.file, parent.node)->kind == OZNI_N_Kind ||
           nd(k, parent.file, parent.node)->kind == OZNI_N_Trait) &&
          is_tool(k, parent, depth + 1)))) {
      return true;
    }
  }
  return false;
}

static void tools(checker *k, const char *type, const ozni_node *v) {
  if (v->kind != OZNI_N_List) {
    mistyped(k, type, v);
    return;
  }
  for (ozni_index c = v->first; c != 0; c = own(k, c)->next) {
    const ozni_node *item = own(k, c);
    decl_ref named;
    if (item->kind != OZNI_N_Name) {
      mistyped(k, LANG(Tool), item);
    } else if (!ozni_defcheck_find_decl(k, k->mod, item->text, &named)) {
      ozni_resolve_undefined(&k->r, item->text, item->span.start, item->span.end);
    } else if (nd(k, named.file, named.node)->kind != OZNI_N_Kind || !is_tool(k, named, 0)) {
      ozni_str args[2] = {word(LANG(Tool)), text(k, item->text)};
      report(k, OZNI_D_TYP_type, item, args, 2);
    }
  }
}

static void field_value(checker *k, field_sort sort, const char *type, ozni_index field) {
  for (ozni_index c = own(k, field)->first; c != 0; c = own(k, c)->next) {
    const ozni_node *v = own(k, c);
    if (v->kind == OZNI_N_Annotation) {
      continue;
    }
    bool text_value = v->kind == OZNI_N_String || v->kind == OZNI_N_MlString;
    bool names = v->kind == OZNI_N_Name || (v->kind == OZNI_N_List && v->first == 0);
    if (sort == FIELD_QUANTITY) {
      quantity(k, type, c, true);
    } else if (sort == FIELD_TOOLS) {
      tools(k, type, v);
      return;
    } else if (sort == FIELD_VALUE) {
      one_of(k, type, c);
    } else if ((sort == FIELD_BOOL && v->kind != OZNI_N_Bool) || (sort == FIELD_STRING && !text_value) ||
               (sort == FIELD_NAMES && !names) || (sort == FIELD_RECORD && v->kind != OZNI_N_Record)) {
      mistyped(k, type, v);
    }
  }
}


static void members(checker *k, ozni_index holder, const char *owner);

static void part_names(checker *k, ozni_index at, const char *owner) {
  for (ozni_index c = own(k, at)->first; c != 0; c = own(k, c)->next) {
    if (own(k, c)->kind == OZNI_N_Field) {
      mistyped(k, "Section", own(k, own(k, c)->first));
    } else if (own(k, c)->kind == OZNI_N_Section) {
      members(k, c, owner);
    }
  }
}

static bool removed_field(checker *k, const char *owner, const ozni_node *at, ozni_str name) {
  for (ozni_removed r = 0; r < OZNI_RM_COUNT; r++) {
    ozni_removed_row row = ozni_removed_get(r);
    const char *field = row.word;
    for (const char *c = row.word; *c != '\0'; c++) {
      if (*c == '.') {
        field = c + 1;
      }
    }
    if (row.kind == OZNI_RK_FIELD && ozni_strcmp(row.owner, owner) == 0 && is(name, field)) {
      ozni_str args[2] = {word(row.word), word(row.instead)};
      report_at(k, OZNI_D_SYN_removedSyntax, at->span.start, at->span.start + name.len, args, 2);
      return true;
    }
  }
  return false;
}

static void members(checker *k, ozni_index holder, const char *owner) {
  for (ozni_index c = own(k, holder)->first; c != 0; c = own(k, c)->next) {
    const ozni_node *n = own(k, c);
    const char *line = n->kind == OZNI_N_Uses      ? "uses"
                       : n->kind == OZNI_N_Takes   ? "takes"
                       : n->kind == OZNI_N_Variant ? "variant"
                       : n->kind == OZNI_N_Steps   ? "steps"
                                                   : nullptr;
    if (line == nullptr && n->kind != OZNI_N_Field && n->kind != OZNI_N_Section && n->kind != OZNI_N_Marker) {
      continue;
    }
    ozni_str name = line != nullptr ? word(line) : text(k, n->text);
    const field_row *row = n->kind == OZNI_N_Marker ? nullptr : row_of(owner, name, line != nullptr);
    field_sort sort = row != nullptr ? row->sort : FIELD_OTHER;
    bool holds = sort == FIELD_SECTION || sort == FIELD_PARTS || sort == FIELD_ENTRIES ||
                 sort == FIELD_FACTORS;
    if (row == nullptr) {
      if (!removed_field(k, owner, n, name)) {
        unknown_field(k, owner, n, name);
      }
    } else if (n->kind == OZNI_N_Field && holds) {
      mistyped(k, "Section", own(k, n->first));
    } else if (n->kind == OZNI_N_Field) {
      field_value(k, sort, row->type, c);
    } else if (n->kind == OZNI_N_Section && !holds) {
      ozni_str args[2] = {word(sort == FIELD_QUANTITY ? "Quantity" : row->type), word("Section")};
      report_at(k, OZNI_D_TYP_type, n->span.start, n->span.start + name.len, args, 2);
    } else if (sort == FIELD_PARTS) {
      part_names(k, c, row->inside);
    } else if (row->inside[0] != '\0') {
      members(k, c, row->inside);
    }
  }
}

typedef enum annotation_target : uint8_t {
  ON_NOTHING,
#define OZNI_TARGET(name, words) ON_##name,
#define OZNI_ANNOTATION(...)
#include "annotations.def"
#undef OZNI_TARGET
#undef OZNI_ANNOTATION
} annotation_target;

typedef enum annotation_use : uint8_t { USE_PLAIN, USE_SERVING, USE_RECORD, USE_POSITION } annotation_use;

typedef enum arg_form : uint8_t { TAKES_ONE, TAKES_SOME, TAKES_NAMED, TAKES_OPTION } arg_form;

typedef enum arg_sort : uint8_t {
  ARG_LEVEL,
  ARG_QUANTITY,
  ARG_DECLARED,
  ARG_CHOICE,
  ARG_LABEL,
  ARG_WORD
} arg_sort;

typedef struct annotation_arg {
  const char *name;
  arg_form form;
  arg_sort sort;
  const char *type;
} annotation_arg;

constexpr size_t ANNOTATION_ARGS = 2;
constexpr size_t ANNOTATION_TARGETS = 10;

typedef struct annotation_row {
  const char *name;
  annotation_use use;
  key_repeat repeat;
  annotation_arg args[ANNOTATION_ARGS];
  annotation_target on[ANNOTATION_TARGETS];
} annotation_row;

static const char *const target_words[] = {
    "",
#define OZNI_TARGET(name, words) words,
#define OZNI_ANNOTATION(...)
#include "annotations.def"
#undef OZNI_TARGET
#undef OZNI_ANNOTATION
};

static const annotation_row annotation_rows[] = {
#define OZNI_TARGET(name, words)
#define OZNI_ARGS(...) {__VA_ARGS__}
#define OZNI_ONE(name, sort, type) {name, TAKES_ONE, ARG_##sort, type}
#define OZNI_SOME(name, sort, type) {name, TAKES_SOME, ARG_##sort, type}
#define OZNI_NAMED(name, sort, type) {name, TAKES_NAMED, ARG_##sort, type}
#define OZNI_OPTION(name, sort, type) {name, TAKES_OPTION, ARG_##sort, type}
#define OZNI_ANNOTATION(name, use, repeat, args, ...) {name, USE_##use, REPEAT_##repeat, args, {__VA_ARGS__}},
#include "annotations.def"
#undef OZNI_TARGET
#undef OZNI_ARGS
#undef OZNI_ONE
#undef OZNI_SOME
#undef OZNI_NAMED
#undef OZNI_OPTION
#undef OZNI_ANNOTATION
};

void ozni_annotation_lines(ozni_buf *out) {
  for (size_t i = 0; i < sizeof annotation_rows / sizeof annotation_rows[0]; i++) {
    ozni_buf_puts(out, annotation_rows[i].name);
    for (size_t t = 0; t < ANNOTATION_TARGETS && annotation_rows[i].on[t] != ON_NOTHING; t++) {
      ozni_buf_puts(out, t == 0 ? ": " : ", ");
      ozni_buf_puts(out, target_words[annotation_rows[i].on[t]]);
    }
    ozni_buf_puts(out, "\n");
  }
}

static const annotation_row *annotation_named(ozni_str name) {
  for (size_t i = 0; i < sizeof annotation_rows / sizeof annotation_rows[0]; i++) {
    if (is(name, annotation_rows[i].name)) {
      return &annotation_rows[i];
    }
  }
  return nullptr;
}

static annotation_target target_of(const checker *k, ozni_index holder, ozni_index parent, bool props) {
  ozni_node_kind h = own(k, holder)->kind, p = parent != 0 ? own(k, parent)->kind : OZNI_N_File;
  return h == OZNI_N_Action                          ? ON_ACTION
         : h == OZNI_N_Variant                       ? ON_VARIANT
         : h == OZNI_N_Takes                         ? ON_TAKES
         : h == OZNI_N_Field                         ? (props ? ON_PROPS_FIELD : ON_NOTHING)
         : h == OZNI_N_Property                      ? ON_PROPERTY
         : h == OZNI_N_Recipe                        ? ON_RECIPE
         : h == OZNI_N_Item                          ? ON_INGREDIENT
         : h == OZNI_N_Serve                         ? ON_STATEMENT
         : h == OZNI_N_Plate                         ? ON_PLATE
         : h == OZNI_N_Unit                          ? ON_UNIT
         : h == OZNI_N_TypeField                     ? ON_TYPE_FIELD
         : h == OZNI_N_Let || h == OZNI_N_LetTuple   ? ON_LET
         : h == OZNI_N_Rule                          ? ON_RULE
         : h == OZNI_N_Enum                          ? ON_ENUM
         : p == OZNI_N_Plate || p == OZNI_N_Assemble ? ON_DISH_ITEM
         : p == OZNI_N_Block                         ? ON_EXPRESSION
                                                     : ON_NOTHING;
}

static bool allows(const annotation_row *row, annotation_target at) {
  for (size_t t = 0; t < ANNOTATION_TARGETS && row->on[t] != ON_NOTHING; t++) {
    annotation_target on = row->on[t];
    if (on == ON_ANY || on == at || (on == ON_STATEMENT && (at == ON_LET || at == ON_EXPRESSION))) {
      return true;
    }
  }
  return false;
}

static bool std_declares(const checker *k, ozni_index name, const char *type) {
  for (ozni_index mi = 0; mi < ozni_table_count(k->pr->modules); mi++) {
    const ozni_module *m = ozni_project_module(k->pr, mi);
    bool seen = m->is_std && (k->r.estimates || !ozni_project_packaged(k->pr, mi));
    for (ozni_index d = 0; seen && d < ozni_table_count(m->defs); d++) {
      const ozni_def *def = ozni_table_get(m->defs, d);
      if (def->name == name && ozni_strcmp(ozni_decl_word(nd(k, m->file, def->node)->kind), type) == 0) {
        return true;
      }
    }
  }
  return false;
}

static void declared(checker *k, const char *type, ozni_index value, bool choice) {
  const ozni_node *v = own(k, value);
  decl_ref d;
  if (choice && v->kind == OZNI_N_Binary && is(text(k, v->text), "or")) {
    for (ozni_index c = v->first; c != 0; c = own(k, c)->next) {
      declared(k, type, c, choice);
    }
  } else if (v->kind != OZNI_N_Name) {
    mistyped(k, "Name", v);
  } else if (type[0] == '\0' ? !ozni_defcheck_find_decl(k, k->mod, v->text, &d)
                             : !(ozni_defcheck_find_decl(k, k->mod, v->text, &d) &&
                                 ozni_strcmp(ozni_decl_word(nd(k, d.file, d.node)->kind), type) == 0) &&
                                   !std_declares(k, v->text, type)) {
    ozni_resolve_undefined(&k->r, v->text, v->span.start, v->span.end);
  }
}

static void argument(checker *k, const annotation_arg *arg, ozni_index value, bool names) {
  const ozni_node *v = own(k, value);
  decl_ref d;
  if (arg->sort == ARG_QUANTITY && v->kind == OZNI_N_Name && !ozni_defcheck_find_decl(k, k->mod, v->text, &d)) {
    if (names) {
      ozni_resolve_undefined(&k->r, v->text, v->span.start, v->span.end);
    }
  } else if (arg->sort == ARG_QUANTITY) {
    quantity(k, arg->type, value, false);
  } else if ((arg->sort == ARG_DECLARED || arg->sort == ARG_CHOICE) && names) {
    declared(k, arg->type, value, arg->sort == ARG_CHOICE);
  } else if (arg->sort == ARG_WORD && v->kind != OZNI_N_Name) {
    mistyped(k, "Name", v);
  } else if (arg->sort == ARG_WORD && !is(text(k, v->text), arg->type)) {
    ozni_resolve_undefined(&k->r, v->text, v->span.start, v->span.end);
  }
}

static void arguments(checker *k, ozni_str name, const annotation_arg *args, const ozni_node *at, ozni_index first,
                      bool names) {
  bool given[ANNOTATION_ARGS] = {false};
  for (ozni_index a = first; a != 0; a = own(k, a)->next) {
    const ozni_node *an = own(k, a);
    bool named = an->kind == OZNI_N_NamedArg;
    size_t i = 0;
    while (i < ANNOTATION_ARGS && args[i].name != nullptr &&
           (named != (args[i].form == TAKES_NAMED || args[i].form == TAKES_OPTION) ||
            (named && !is(text(k, an->text), args[i].name)))) {
      i++;
    }
    bool known = i < ANNOTATION_ARGS && args[i].name != nullptr;
    if (known && named && given[i] && args[i].form != TAKES_SOME) {
      continue;
    }
    if (!known || (given[i] && args[i].form != TAKES_SOME)) {
      ozni_str told[2] = {name, named ? text(k, an->text) : word("")};
      report(k, !named ? OZNI_D_NAM_arity : OZNI_D_NAM_unknownArgument, an, told, named ? 2 : 1);
      continue;
    }
    given[i] = true;
    if (!named || an->first != 0) {
      argument(k, &args[i], named ? an->first : a, names);
    }
  }
  for (size_t i = 0; i < ANNOTATION_ARGS && args[i].name != nullptr; i++) {
    if (!given[i] && args[i].form != TAKES_OPTION) {
      ozni_str told[2] = {name, word(args[i].name)};
      report(k, OZNI_D_NAM_arity, at, told, 2);
    }
  }
}

static const annotation_row *annotation_row_of(checker *k, ozni_index at, bool *renamed) {
  const ozni_node *n = own(k, at);
  const annotation_row *row = annotation_named(text(k, n->text));
  decl_ref made;
  *renamed = row == nullptr;
  if (*renamed && ozni_defcheck_find_decl(k, k->mod, n->text, &made) &&
      nd(k, made.file, made.node)->kind == OZNI_N_Property) {
    ozni_index value = nd(k, made.file, made.node)->first;
    const ozni_node *v = value != 0 ? nd(k, made.file, value) : nullptr;
    const annotation_row *named = v != nullptr && v->kind == OZNI_N_Call && v->first != 0
                                      ? annotation_named(text(k, nd(k, made.file, v->first)->text))
                                      : nullptr;
    row = named != nullptr && named->use == USE_SERVING ? named : nullptr;
  }
  return row;
}

bool ozni_annotation_once_argument(ozni_str annotation, ozni_str argument) {
  const annotation_row *row = annotation_named(annotation);
  if (row == nullptr || (row->use != USE_PLAIN && row->use != USE_SERVING)) {
    return false;
  }
  for (size_t i = 0; i < ANNOTATION_ARGS && row->args[i].name != nullptr; i++) {
    if ((row->args[i].form == TAKES_NAMED || row->args[i].form == TAKES_OPTION) && is(argument, row->args[i].name)) {
      return true;
    }
  }
  return false;
}

static void annotation(checker *k, ozni_index at, annotation_target on, bool record) {
  static const annotation_arg none[ANNOTATION_ARGS] = {};
  const ozni_node *n = own(k, at);
  ozni_str name = text(k, n->text);
  bool renamed, position = false;
  const annotation_row *row = annotation_row_of(k, at, &renamed);
  if (row == nullptr) {
    report(k, OZNI_D_NAM_unknownAnnotation, n, &name, 1);
    return;
  }
  for (ozni_index a = n->first; a != 0; a = own(k, a)->next) {
    position = position || own(k, a)->kind == OZNI_N_NamedArg;
  }
  position = position && row->use == USE_POSITION;
  if (row->use == USE_RECORD || (position && !record)) {
    return;
  }
  if (!allows(row, on)) {
    report(k, OZNI_D_TYP_annotationTarget, n, &name, 1);
  }
  if (!position) {
    arguments(k, name, renamed ? none : row->args, n, n->first, true);
  }
}

// A `source` or a `notRecorded` mark is keyed by its names as written and the set of its positions; `reason` and
// `location` only describe it.
static bool described(const checker *k, ozni_index arg) {
  const ozni_node *n = own(k, arg);
  return n->kind == OZNI_N_NamedArg && (is(text(k, n->text), "reason") || is(text(k, n->text), "location"));
}

static bool holds_argument(const checker *k, ozni_index mark, ozni_index arg) {
  const ozni_node *x = own(k, arg);
  ozni_str xw = written(k, x->span.start, x->span.end);
  for (ozni_index a = own(k, mark)->first; a != 0; a = own(k, a)->next) {
    const ozni_node *y = own(k, a);
    ozni_str yw = written(k, y->span.start, y->span.end);
    if (y->kind == x->kind && y->text == x->text && yw.len == xw.len && memcmp(yw.p, xw.p, xw.len) == 0) {
      return true;
    }
  }
  return false;
}

static bool arguments_within(const checker *k, ozni_index a, ozni_index b) {
  for (ozni_index x = own(k, a)->first; x != 0; x = own(k, x)->next) {
    if (!described(k, x) && !holds_argument(k, b, x)) {
      return false;
    }
  }
  return true;
}

static bool shares_name(const checker *k, ozni_index a, ozni_index b) {
  for (ozni_index x = own(k, a)->first; x != 0; x = own(k, x)->next) {
    if (own(k, x)->kind != OZNI_N_NamedArg && holds_argument(k, b, x)) {
      return true;
    }
  }
  return false;
}

static bool repeats(const checker *k, const annotation_row *row, ozni_index at, const annotation_row *before,
                    ozni_index earlier) {
  switch (row->repeat) {
  case REPEAT_ONCE:
    return before == row;
  case REPEAT_GROUP_SERVING:
  case REPEAT_GROUP_VESSEL:
    return before->repeat == row->repeat;
  case REPEAT_BY:
    return before == row && (row->use == USE_PLAIN ? shares_name(k, at, earlier)
                                                   : arguments_within(k, at, earlier) && arguments_within(k, earlier, at));
  case REPEAT_EACH:
    return false;
  }
  return false;
}

static ozni_str target_name(const checker *k, ozni_index node, annotation_target on) {
  const ozni_node *n = own(k, node);
  return n->kind != OZNI_N_Plate && n->text != 0 ? text(k, n->text) : word(target_words[on]);
}

static bool repeated(checker *k, ozni_index node, ozni_index at) {
  bool renamed;
  const annotation_row *row = annotation_row_of(k, at, &renamed);
  for (ozni_index e = own(k, node)->first; row != nullptr && e != at; e = own(k, e)->next) {
    const annotation_row *before = own(k, e)->kind == OZNI_N_Annotation ? annotation_row_of(k, e, &renamed) : nullptr;
    if (before != nullptr && repeats(k, row, at, before, e)) {
      return true;
    }
  }
  return false;
}

static void annotated_twice(checker *k, ozni_index node, ozni_index at, annotation_target on) {
  if (repeated(k, node, at)) {
    ozni_key_twice(k->pr->c, (ozni_span){k->file, own(k, at)->span.start, own(k, at)->span.end},
                   target_name(k, node, on), text(k, own(k, at)->text));
  }
}

bool ozni_annotation_first(ozni_project *pr, ozni_index mod, ozni_index file, ozni_index node, ozni_index at) {
  checker k = {.pr = pr, .mod = mod, .file = file};
  return !repeated(&k, node, at);
}

static void annotated(checker *k, ozni_index node, ozni_index parent, bool props, bool record, uint32_t depth) {
  for (ozni_index c = own(k, node)->first; c != 0; c = own(k, c)->next) {
    const ozni_node *cn = own(k, c);
    ozni_str name = text(k, cn->text);
    if (cn->kind == OZNI_N_Annotation) {
      annotation_target on = target_of(k, node, parent, props);
      annotation(k, c, on, record);
      annotated_twice(k, node, c, on);
    } else if (depth < 256 && !(cn->kind == OZNI_N_Section && is(name, "meta"))) {
      bool section = cn->kind == OZNI_N_Section && is(name, "estimates"), outer = k->r.estimates;
      bool values = cn->kind == OZNI_N_Section && (is(name, "props") || section);
      k->r.estimates = outer || section;
      annotated(k, c, node, props || values, record, depth + 1);
      k->r.estimates = outer;
    }
  }
}

static void property(checker *k, ozni_index decl) {
  static const char *const constructors[] = {"serveWithin", "keepWarm",    "chilled",    "frozen",
                                             "vessel",      "vesselOrder", "diagnostics"};
  for (size_t i = 0; i < sizeof constructors / sizeof constructors[0]; i++) {
    ozni_resolver_know(&k->r, ozni_defcheck_intern(k, constructors[i]));
  }
  for (ozni_index c = own(k, decl)->first; c != 0; c = own(k, c)->next) {
    const ozni_node *cn = own(k, c);
    bool codes = cn->kind == OZNI_N_Call && cn->first != 0 && is(text(k, own(k, cn->first)->text), "diagnostics");
    if (cn->kind != OZNI_N_Annotation && !codes) {
      ozni_resolve_expr(&k->r, c);
    }
    ozni_str made = cn->kind == OZNI_N_Call && cn->first != 0 ? text(k, own(k, cn->first)->text) : word("");
    const annotation_row *row = annotation_named(made);
    if (row != nullptr && (row->use == USE_PLAIN || row->use == USE_SERVING)) {
      arguments(k, made, row->args, cn, own(k, cn->first)->next, false);
    }
  }
}

// A kitchen or options chosen by name reach the API as one more source that holds a copy of the declaration
// without the imports of its file, so the copy is left to the check of the original.
bool ozni_config_copied(const ozni_project *pr, ozni_index file, ozni_index decl) {
  const ozni_settings *set = &pr->c->set;
  const char *path = pr->c->srcs[file].path;
  bool kitchen = set->kitchen != nullptr && set->kitchen[0] == '<' && ozni_strcmp(set->kitchen, path) == 0;
  bool options = set->options != nullptr && set->options[0] == '<' && ozni_strcmp(set->options, path) == 0;
  for (ozni_index mi = 0; (kitchen || options) && mi < ozni_table_count(pr->modules); mi++) {
    const ozni_module *m = ozni_project_module(pr, mi);
    bool other = !m->is_std && m->file != file;
    for (ozni_index d = other ? ozni_project_node(pr, m->file, m->root)->first : 0; d != 0;
         d = ozni_project_node(pr, m->file, d)->next) {
      if (ozni_project_node(pr, m->file, d)->text == ozni_project_node(pr, file, decl)->text &&
          ozni_config_decl(pr->c, &pr->asts[m->file], d, kitchen ? OZNI_N_Kitchen : OZNI_N_Options) != 0) {
        return true;
      }
    }
  }
  return false;
}

static bool copied(const checker *k, ozni_index decl) { return ozni_config_copied(k->pr, k->file, decl); }

static bool descends(const checker *k, decl_ref type, const char *root, ozni_node_kind via, uint32_t depth) {
  if (depth >= OZNI_LV_typeDepth) {
    ozni_limit_hit(k->pr->c, OZNI_LI_typeDepth);
  }
  for (ozni_index c = depth < OZNI_LV_typeDepth ? nd(k, type.file, type.node)->first : 0; c != 0;
       c = nd(k, type.file, c)->next) {
    const ozni_node *cn = nd(k, type.file, c);
    decl_ref parent;
    if (cn->kind == OZNI_N_TypeRef &&
        (is(text(k, cn->text), root) ||
         (!ozni_project_cyclic(k->pr, type.file, type.node) &&
          ozni_defcheck_find_decl(k, type.mod, cn->text, &parent) &&
          nd(k, parent.file, parent.node)->kind == via && descends(k, parent, root, via, depth + 1)))) {
      return true;
    }
  }
  return false;
}

static ozni_index lowest_doneness(checker *k) {
  decl_ref axis;
  if (!ozni_defcheck_find_decl(k, k->mod, ozni_defcheck_intern(k, LANG(doneness)), &axis) ||
      nd(k, axis.file, axis.node)->kind != OZNI_N_Axis) {
    return 0;
  }
  for (ozni_index val = nd(k, axis.file, axis.node)->first; val != 0; val = nd(k, axis.file, val)->next) {
    if (nd(k, axis.file, val)->kind == OZNI_N_Value) {
      return nd(k, axis.file, val)->text;
    }
  }
  return 0;
}

static void unreachable_doneness(checker *k, ozni_index value, ozni_index lowest) {
  decl_ref axis;
  if (value != 0 && own(k, value)->text != lowest &&
      ozni_defcheck_find_decl(k, k->mod, ozni_defcheck_intern(k, LANG(doneness)), &axis) &&
      ozni_defcheck_axis_has(k, axis, own(k, value)->text)) {
    ozni_str args[2] = {word(LANG(doneness)), text(k, own(k, value)->text)};
    report(k, OZNI_D_TYP_axisValue, own(k, value), args, 2);
  }
}

static void min_doneness(checker *k, ozni_index decl) {
  ozni_index axes = child_named(k, decl, OZNI_N_Field, FIELD(ingredient_axes));
  for (ozni_index named_axis = axes != 0 ? own(k, axes)->first : 0; named_axis != 0;
       named_axis = own(k, named_axis)->next) {
    if (own(k, named_axis)->kind == OZNI_N_Name && is(text(k, own(k, named_axis)->text), LANG(doneness))) {
      return;
    }
  }
  ozni_index lowest = lowest_doneness(k);
  if (lowest == 0) {
    return;
  }
  decl_ref self = {k->mod, k->file, decl};
  ozni_index written = ozni_decl_written_doneness(k, self, false);
  unreachable_doneness(k, written, lowest);
  ozni_index section = child_named(k, decl, OZNI_N_Section, FIELD(ingredient_parts));
  for (ozni_index part = section != 0 ? own(k, section)->first : 0; part != 0; part = own(k, part)->next) {
    if (own(k, part)->kind == OZNI_N_Section) {
      unreachable_doneness(k, ozni_decl_written_doneness(k, (decl_ref){k->mod, k->file, part}, true), lowest);
    }
  }
  const ozni_node *dn = own(k, decl);
  if (written == 0 && dn->name_end > dn->name_start &&
      ozni_decl_min_doneness(k, self, (decl_ref){0, 0, 0}, nullptr) > 0) {
    ozni_str args[2] = {word(LANG(doneness)), word(LANG_OF(doneness, done))};
    report_at(k, OZNI_D_TYP_axisValue, dn->name_start, dn->name_end, args, 2);
  }
}

static void soil_without_surface(checker *k, ozni_index decl) {
  ozni_index axes = child_named(k, decl, OZNI_N_Field, FIELD(ingredient_axes));
  for (ozni_index named_axis = axes != 0 ? own(k, axes)->first : 0; named_axis != 0;
       named_axis = own(k, named_axis)->next) {
    if (own(k, named_axis)->kind == OZNI_N_Name && is(text(k, own(k, named_axis)->text), LANG(surface))) {
      return;
    }
  }
  ozni_index field = child_named(k, decl, OZNI_N_Field, FIELD(ingredient_leaves));
  const ozni_node *dn = own(k, decl);
  for (ozni_index d = field != 0 ? own(k, field)->first : 0; d != 0 && dn->name_end > dn->name_start;
       d = own(k, d)->next) {
    if (own(k, d)->kind == OZNI_N_Name && is(text(k, own(k, d)->text), LANG_OF(surface, soil))) {
      ozni_str args[2] = {word(LANG(surface)), word(LANG_OF(surface, soil))};
      report_at(k, OZNI_D_TYP_axisValue, dn->name_start, dn->name_end, args, 2);
      return;
    }
  }
}

static const field_row *kitchen_section(const checker *k, ozni_index at) {
  return own(k, at)->kind == OZNI_N_Section ? row_of("kitchen", text(k, own(k, at)->text), false) : nullptr;
}

static void misplaced(checker *k, const char *want, const ozni_node *at) {
  ozni_str args[2] = {word(want), word(at->kind == OZNI_N_Section ? "Section" : "Name")};
  report_at(k, OZNI_D_TYP_type, at->span.start, at->span.start + text(k, at->text).len, args, 2);
}

static void entries(checker *k, ozni_index section, ozni_ref_place place) {
  for (ozni_index f = own(k, section)->first; f != 0; f = own(k, f)->next) {
    const ozni_node *n = own(k, f);
    if (n->kind == OZNI_N_Marker || n->kind == OZNI_N_Section) {
      misplaced(k, "Entry", n);
    }
    if (n->kind != OZNI_N_Field) {
      continue;
    }
    const ozni_node *v = n->first != 0 ? own(k, n->first) : nullptr;
    if (v != nullptr && v->kind == OZNI_N_Construct) {
      (void)ozni_resolve_name(&k->r, v->text, v->span.start, v->span.start + text(k, v->text).len);
    } else if (v != nullptr && v->kind == OZNI_N_Name) {
      ozni_resolve_expr(&k->r, n->first);
    } else if (v != nullptr) {
      mistyped(k, "Name", v);
    }
    if (v != nullptr && (v->kind == OZNI_N_Construct || v->kind == OZNI_N_Name)) {
      kind_at(k, place, n->first);
    }
  }
}

static void factors(checker *k, ozni_index section) {
  decl_ref heat;
  bool known = ozni_defcheck_find_decl(k, k->mod, ozni_defcheck_intern(k, LANG(HeatSource)), &heat) &&
               nd(k, heat.file, heat.node)->kind == OZNI_N_Trait;
  for (ozni_index f = own(k, section)->first; f != 0; f = own(k, f)->next) {
    const ozni_node *n = own(k, f);
    if (n->kind != OZNI_N_Field && n->kind != OZNI_N_Marker && n->kind != OZNI_N_Section) {
      continue;
    }
    bool mode = !known || declares_mode(k, heat, n->text);
    if (!mode) {
      ozni_resolve_undefined(&k->r, n->text, n->span.start, n->span.start + text(k, n->text).len);
    } else if (n->kind != OZNI_N_Field) {
      misplaced(k, "Quantity", n);
    }
    for (ozni_index v = mode && n->kind == OZNI_N_Field ? n->first : 0; v != 0; v = own(k, v)->next) {
      if (own(k, v)->kind != OZNI_N_Annotation) {
        quantity(k, "Dimensionless", v, false);
      }
    }
  }
}

static void kitchen(checker *k, ozni_index decl) {
  ozni_index first = own(k, decl)->first;
  const ozni_node *type = first != 0 && own(k, first)->kind == OZNI_N_TypeRef ? own(k, first) : nullptr;
  decl_ref named;
  if (copied(k, decl)) {
    return;
  }
  if (type != nullptr && !is(text(k, type->text), LANG(Kitchen))) {
    if (!ozni_defcheck_find_decl(k, k->mod, type->text, &named)) {
      return;
    }
    if (nd(k, named.file, named.node)->kind == OZNI_N_Type && descends(k, named, LANG(Options), OZNI_N_Type, 0)) {
      ozni_removed_row_args removed = ozni_removed_args(OZNI_RM_KITCHEN_OPTIONS);
      uint32_t start = own(k, decl)->span.start, end = start + (uint32_t)strlen(ozni_decl_word(OZNI_N_Kitchen));
      report_at(k, OZNI_D_SYN_removedSyntax, start, end, removed.args, 2);
    } else {
      ozni_str args[2] = {word(LANG(Kitchen)), text(k, type->text)};
      report(k, OZNI_D_TYP_type, type, args, 2);
    }
    return;
  }
  members(k, decl, "kitchen");
  for (ozni_index s = own(k, decl)->first; s != 0; s = own(k, s)->next) {
    const field_row *row = kitchen_section(k, s);
    bool vessels = is(text(k, own(k, s)->text), "tableware");
    if (row != nullptr && row->sort == FIELD_ENTRIES) {
      entries(k, s, vessels ? OZNI_REF_KITCHEN_TABLEWARE : OZNI_REF_KITCHEN_PLACE);
    } else if (row != nullptr && row->sort == FIELD_FACTORS) {
      factors(k, s);
    }
  }
}

static void options_type(checker *k, ozni_index decl) {
  ozni_index first = own(k, decl)->first;
  const ozni_node *type = first != 0 && own(k, first)->kind == OZNI_N_TypeRef ? own(k, first) : nullptr;
  decl_ref named;
  if (type != nullptr && !is(text(k, type->text), LANG(Options)) && !copied(k, decl) &&
      ozni_defcheck_find_decl(k, k->mod, type->text, &named) &&
      !(nd(k, named.file, named.node)->kind == OZNI_N_Type && descends(k, named, LANG(Options), OZNI_N_Type, 0))) {
    ozni_str args[2] = {word(LANG(Options)), text(k, type->text)};
    report(k, OZNI_D_TYP_type, type, args, 2);
  }
}

static void extension(checker *k, ozni_index decl) {
  const field_row *row = row_of("ingredient", word("estimates"), false);
  for (ozni_index c = own(k, decl)->first; c != 0; c = own(k, c)->next) {
    const ozni_node *n = own(k, c);
    ozni_str name = text(k, n->text);
    if (n->kind != OZNI_N_Field && n->kind != OZNI_N_Section && n->kind != OZNI_N_Marker) {
      continue;
    }
    if (n->kind == OZNI_N_Marker || !is(name, row->name)) {
      unknown_field(k, "extend ingredient", n, name);
    } else if (n->kind == OZNI_N_Field) {
      mistyped(k, "Section", own(k, n->first));
    }
  }
}

static void alias_of_mixture(checker *k, ozni_index target) {
  bool union_type = own(k, target)->kind == OZNI_N_UnionType;
  for (ozni_index c = union_type ? own(k, target)->first : target; c != 0; c = union_type ? own(k, c)->next : 0) {
    const ozni_node *n = own(k, c);
    ozni_str name = text(k, n->text);
    if (n->kind == OZNI_N_TypeRef && (is(name, LANG(Mixture)) || is(name, LANG(Assembly)))) {
      ozni_removed_row_args removed = ozni_removed_args(OZNI_RM_ALIAS_SPEC);
      report_at(k, OZNI_D_SYN_removedSyntax, n->span.start, n->span.start + name.len, removed.args, 2);
    }
  }
}

static void declaration(checker *k, ozni_index decl) {
  ozni_node_kind kind = own(k, decl)->kind;
  if (kind == OZNI_N_Extend && own(k, decl)->text2 != 0) {
    extension(k, decl);
    return;
  }
  if (kind == OZNI_N_Ingredient || kind == OZNI_N_Trait || kind == OZNI_N_Kind || kind == OZNI_N_Vessel ||
      kind == OZNI_N_Dirt || kind == OZNI_N_Source || kind == OZNI_N_Action || kind == OZNI_N_Extend ||
      kind == OZNI_N_Dish) {
    members(k, decl, ozni_decl_word(kind == OZNI_N_Extend ? OZNI_N_Action : kind));
  }
  if (kind == OZNI_N_Ingredient || kind == OZNI_N_Trait) {
    parents(k, decl, kind == OZNI_N_Trait ? OZNI_REF_TRAIT_PARENT : OZNI_REF_INGREDIENT_PARENT, false);
    params(k, decl, OZNI_REF_PARAM);
    defaults(k, decl);
    each_ref(k, child_named(k, decl, OZNI_N_Field, FIELD(ingredient_axes)), OZNI_REF_AXES);
    initial(k, decl);
    leaves(k, decl, nullptr);
    parts(k, decl);
    if (kind == OZNI_N_Ingredient) {
      min_doneness(k, decl);
      soil_without_surface(k, decl);
    }
  } else if (kind == OZNI_N_Kind || kind == OZNI_N_Vessel || kind == OZNI_N_Dirt) {
    parents(k, decl, kind == OZNI_N_Kind     ? OZNI_REF_KIND_PARENT
                     : kind == OZNI_N_Vessel ? OZNI_REF_VESSEL_PARENT
                                             : OZNI_REF_DIRT_PARENT,
            true);
  } else if (kind == OZNI_N_Unit) {
    parents(k, decl, OZNI_REF_UNIT, true);
  } else if (kind == OZNI_N_Action || kind == OZNI_N_Extend) {
    action(k, decl);
  } else if (kind == OZNI_N_Type) {
    checks(k, decl);
  } else if (kind == OZNI_N_Rule) {
    rule(k, decl);
  } else if (kind == OZNI_N_Property) {
    property(k, decl);
  } else if (kind == OZNI_N_Axis) {
    for (ozni_index v = own(k, decl)->first; v != 0; v = own(k, v)->next) {
      if (own(k, v)->kind == OZNI_N_Value) {
        params(k, v, OZNI_REF_VALUE_PARAM);
      }
    }
    defaults(k, decl);
  } else if (kind == OZNI_N_Recipe || kind == OZNI_N_Menu) {
    params(k, decl, OZNI_REF_PARAM);
    results(k, decl);
    defaults(k, decl);
  } else if (kind == OZNI_N_Kitchen) {
    kitchen(k, decl);
  } else if (kind == OZNI_N_Options) {
    options_type(k, decl);
  } else if (kind == OZNI_N_Alias) {
    ozni_index target = own(k, decl)->first;
    while (target != 0 && own(k, target)->kind == OZNI_N_Annotation) {
      target = own(k, target)->next;
    }
    if (target != 0) {
      alias_of_mixture(k, target);
      written_type(k, target);
    }
  }
  if (kind == OZNI_N_Recipe || kind == OZNI_N_Menu) {
    bought(k, decl, 0);
  } else if (kind == OZNI_N_Dish) {
    dish_fields(k, decl);
  }
}

static bool parent_kind(ozni_node_kind kind) {
  return kind == OZNI_N_Trait || kind == OZNI_N_Kind || kind == OZNI_N_Vessel || kind == OZNI_N_Dirt ||
         kind == OZNI_N_Type;
}

typedef struct parent_walk {
  checker k;
  bool std;
  ozni_index *base;
  ozni_index *mod;
  ozni_index *def;
  uint8_t *state;
  ozni_index *stack;
  ozni_index *cursor;
} parent_walk;

static ozni_index walk_decl(const parent_walk *w, ozni_index i, ozni_index *file) {
  const ozni_module *m = ozni_project_module(w->k.pr, w->mod[i]);
  *file = m->file;
  return ((const ozni_def *)ozni_table_get(m->defs, w->def[i]))->node;
}

static const ozni_node *walk_node(const parent_walk *w, ozni_index i, ozni_index *file) {
  ozni_index decl = walk_decl(w, i, file);
  return nd(&w->k, *file, decl);
}

static ozni_index walk_parent(const parent_walk *w, ozni_index i, const ozni_node *ref) {
  ozni_index m, d, file;
  if (ref->kind != OZNI_N_TypeRef || !ozni_project_find(w->k.pr, w->mod[i], ref->text, &m, &d) ||
      ozni_project_module(w->k.pr, m)->is_std != w->std) {
    return UINT32_MAX;
  }
  ozni_index j = w->base[m] + d;
  return parent_kind(walk_node(w, j, &file)->kind) ? j : UINT32_MAX;
}

static void report_kind_cycle(parent_walk *w, uint32_t from, uint32_t depth) {
  ozni_project *pr = w->k.pr;
  uint32_t len = depth - from, best = from;
  ozni_index bf, f;
  for (uint32_t k = from; k < depth; k++) {
    const ozni_node *a = walk_node(w, w->stack[k], &f), *b = walk_node(w, w->stack[best], &bf);
    if (f < bf || (f == bf && a->span.start < b->span.start)) {
      best = k;
    }
  }
  ozni_str *args = len < UINT16_MAX ? ozni_arena_alloc(pr->c->arena, (len + 1) * sizeof *args) : nullptr;
  if (args == nullptr) {
    pr->c->oom = true;
    return;
  }
  for (uint32_t k = 0; k <= len; k++) {
    args[k] = text(&w->k, walk_node(w, w->stack[from + (best - from + k) % len], &f)->text);
  }
  const ozni_node *at = walk_node(w, w->stack[best], &f);
  if (!ozni_diag_add(pr->c, OZNI_D_TYP_kindCycle, (ozni_span){f, at->span.start, at->span.end}, 0, args,
                     (uint16_t)(len + 1))) {
    pr->c->oom = true;
  }
  for (uint32_t k = from; k < depth; k++) {
    ozni_index decl = walk_decl(w, w->stack[k], &f);
    ozni_index pair[2] = {f, decl};
    if (!ozni_project_cyclic(pr, f, pair[1]) && !ozni_table_push(pr->cyclic, pair, nullptr)) {
      pr->c->oom = true;
    }
  }
}

static void kind_cycles(ozni_project *pr, bool std) {
  ozni_index nmods = ozni_table_count(pr->modules), total = 0;
  parent_walk w = {.k = {.pr = pr}, .std = std};
  w.base = ozni_arena_alloc(pr->c->arena, (nmods + 1) * sizeof *w.base);
  for (ozni_index mi = 0; w.base != nullptr && mi < nmods; mi++) {
    w.base[mi] = total;
    total += ozni_table_count(ozni_project_module(pr, mi)->defs);
  }
  size_t n = total + 1;
  w.mod = ozni_arena_alloc(pr->c->arena, n * sizeof *w.mod);
  w.def = ozni_arena_alloc(pr->c->arena, n * sizeof *w.def);
  w.state = ozni_arena_alloc(pr->c->arena, n);
  w.stack = ozni_arena_alloc(pr->c->arena, n * sizeof *w.stack);
  w.cursor = ozni_arena_alloc(pr->c->arena, n * sizeof *w.cursor);
  if (pr->cyclic == nullptr) {
    pr->cyclic = ozni_table_new(pr->c->arena, 2 * sizeof(ozni_index));
  }
  if (w.base == nullptr || w.mod == nullptr || w.def == nullptr || w.state == nullptr || w.stack == nullptr ||
      w.cursor == nullptr || pr->cyclic == nullptr) {
    pr->c->oom = true;
    return;
  }
  for (ozni_index mi = 0; mi < nmods; mi++) {
    for (ozni_index d = 0; d < ozni_table_count(ozni_project_module(pr, mi)->defs); d++) {
      w.mod[w.base[mi] + d] = mi;
      w.def[w.base[mi] + d] = d;
      w.state[w.base[mi] + d] = 0;
    }
  }
  ozni_index file;
  for (ozni_index start = 0; start < total && !pr->c->oom; start++) {
    if (ozni_project_module(pr, w.mod[start])->is_std != std || w.state[start] != 0 ||
        !parent_kind(walk_node(&w, start, &file)->kind)) {
      continue;
    }
    uint32_t depth = 0;
    w.stack[depth] = start;
    w.cursor[depth++] = walk_node(&w, start, &file)->first;
    w.state[start] = 1;
    while (depth > 0 && !pr->c->oom) {
      ozni_index top = w.stack[depth - 1], c = w.cursor[depth - 1];
      if (c == 0) {
        w.state[top] = 2;
        depth--;
        continue;
      }
      walk_node(&w, top, &file);
      const ozni_node *ref = nd(&w.k, file, c);
      w.cursor[depth - 1] = ref->next;
      ozni_index parent = walk_parent(&w, top, ref);
      if (parent == UINT32_MAX || w.state[parent] == 2) {
        continue;
      }
      if (w.state[parent] == 1) {
        uint32_t from = depth - 1;
        while (w.stack[from] != parent) {
          from--;
        }
        report_kind_cycle(&w, from, depth);
        continue;
      }
      w.state[parent] = 1;
      w.stack[depth] = parent;
      w.cursor[depth++] = walk_node(&w, parent, &file)->first;
    }
  }
}

void ozni_defcheck(ozni_project *pr, bool std) {
  kind_cycles(pr, std);
  for (ozni_index mi = 0; mi < ozni_table_count(pr->modules) && !pr->c->oom; mi++) {
    const ozni_module *m = ozni_project_module(pr, mi);
    checker k = {.pr = pr, .mod = mi, .file = m->file};
    if (m->is_std != std || !ozni_resolver_init(pr, mi, &k.r)) {
      continue;
    }
    bool packaged = pr->root_pkg != UINT32_MAX;
    bool record = !m->is_std && m->pkg == pr->root_pkg &&
                  (pr->c->set.record ||
                   (packaged && ((const ozni_package *)ozni_table_get(pr->packages, pr->root_pkg))->record));
    for (ozni_index d = own(&k, m->root)->first; d != 0 && !pr->c->oom; d = own(&k, d)->next) {
      if (!ozni_project_reserved(pr, m, own(&k, d))) {
        ozni_resolver_forget(&k.r);
        declaration(&k, d);
        if (!copied(&k, d)) {
          annotated(&k, d, m->root, false, record, 0);
        }
      }
    }
  }
}
