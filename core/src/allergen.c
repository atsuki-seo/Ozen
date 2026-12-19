/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include "sema_int.h"

static ozni_index allergen_written(sema *s, ozni_index file, ozni_index ref) {
  const ozni_node *rn = nd(s, file, ref);
  ozni_index tf, tn, param = 0;
  if (!ozni_sema_find_from(s, file, rn->text, &tf, &tn)) {
    return 0;
  }
  for (ozni_index c = nd(s, tf, tn)->first; c != 0 && param == 0; c = nd(s, tf, c)->next) {
    param = nd(s, tf, c)->kind == OZNI_N_Param ? c : 0;
  }
  const ozni_node *args = nullptr;
  for (ozni_index c = rn->first; c != 0 && args == nullptr; c = nd(s, file, c)->next) {
    ozni_node_kind kind = nd(s, file, c)->kind;
    args = kind == OZNI_N_TypeArgs || kind == OZNI_N_CallArgs ? nd(s, file, c) : nullptr;
  }
  const ozni_node *one = args != nullptr && args->first != 0 ? nd(s, file, args->first) : nullptr;
  if (param == 0 || one == nullptr || one->next != 0) {
    return 0;
  }
  if (args->kind == OZNI_N_TypeArgs) {
    one = one->first != 0 ? nd(s, file, one->first) : nullptr;
    bool named = one != nullptr && one->kind == OZNI_N_StateArg && str_is(S(s, one->text2), ":") &&
                 one->text == nd(s, tf, param)->text;
    one = named && one->first != 0 ? nd(s, file, one->first) : one;
    one = one != nullptr && (one->kind == OZNI_N_BareArg || (named && one->kind == OZNI_N_Name)) ? one : nullptr;
  } else if (one->kind != OZNI_N_Name) {
    return 0;
  }
  const ozni_node *type = nd(s, tf, param)->first != 0 ? nd(s, tf, nd(s, tf, param)->first) : nullptr;
  ozni_index ef, en;
  if (one == nullptr || type == nullptr || type->kind != OZNI_N_TypeRef ||
      !ozni_sema_find_from(s, tf, type->text, &ef, &en) || nd(s, ef, en)->kind != OZNI_N_Enum) {
    return 0;
  }
  for (ozni_index v = nd(s, ef, en)->first; v != 0; v = nd(s, ef, v)->next) {
    if (nd(s, ef, v)->kind == OZNI_N_Value && nd(s, ef, v)->text == one->text) {
      return one->text;
    }
  }
  return 0;
}

static uint32_t add_allergen(sema *s, ozni_index *out, uint32_t n, uint32_t cap, ozni_index k);

static uint32_t decl_allergens(sema *s, ozni_index file, ozni_index decl, ozni_index *out, uint32_t n, uint32_t cap,
                               uint32_t depth) {
  if (depth > OZNI_LV_typeDepth) {
    ozni_limit_hit(s->c, OZNI_LI_typeDepth);
    return n;
  }
  for (ozni_index c = nd(s, file, decl)->first; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *cn = nd(s, file, c);
    ozni_index tf, tn;
    if (cn->kind != OZNI_N_TypeRef) {
      continue;
    }
    if (str_is(S(s, cn->text), LANG(Allergen))) {
      n = add_allergen(s, out, n, cap, allergen_written(s, file, c));
    } else if (!ozni_project_cyclic(s->pr, file, decl) && ozni_sema_find_from(s, file, cn->text, &tf, &tn) &&
               nd(s, tf, tn)->kind == OZNI_N_Trait) {
      n = decl_allergens(s, tf, tn, out, n, cap, depth + 1);
    }
  }
  return n;
}

void ozni_sema_add_allergen_kind(sema *s, food *into, ozni_index kind) {
  ozni_sema_add_once(s, &into->allergen_kinds, kind);
}

void ozni_sema_add_decl_allergens(sema *s, food *into, ozni_index file, ozni_index decl) {
  ozni_index kinds[OZNI_LV_allergens];
  uint32_t n = decl_allergens(s, file, decl, kinds, 0, OZNI_LV_allergens, 0);
  for (uint32_t k = 0; k < n; k++) {
    ozni_sema_add_allergen_kind(s, into, kinds[k]);
  }
}

static uint32_t add_allergen(sema *s, ozni_index *out, uint32_t n, uint32_t cap, ozni_index k) {
  for (uint32_t i = 0; k != 0 && i < n; i++) {
    k = out[i] == k ? 0 : k;
  }
  if (k != 0 && n == cap) {
    ozni_limit_hit(s->c, OZNI_LI_allergens);
  } else if (k != 0) {
    out[n++] = k;
  }
  return n;
}

uint32_t ozni_sema_food_allergens(sema *s, const food *f, ozni_index *out, uint32_t cap) {
  uint32_t n = f->file != NONE ? decl_allergens(s, f->file, f->node, out, 0, cap, 0) : 0;
  for (ozni_index d = 0; f->allergens != nullptr && d < ozni_table_count(f->allergens); d++) {
    n = add_allergen(s, out, n, cap, *(const ozni_index *)ozni_table_get(f->allergens, d));
  }
  for (ozni_index d = 0; f->allergen_kinds != nullptr && d < ozni_table_count(f->allergen_kinds); d++) {
    n = add_allergen(s, out, n, cap, *(const ozni_index *)ozni_table_get(f->allergen_kinds, d));
  }
  return n;
}

bool ozni_sema_food_allergen(sema *s, const food *f, ozni_index kind) {
  ozni_index kinds[OZNI_LV_allergens];
  uint32_t n = ozni_sema_food_allergens(s, f, kinds, OZNI_LV_allergens);
  for (uint32_t k = 0; k < n; k++) {
    if (kind == 0 || kinds[k] == kind) {
      return true;
    }
  }
  return false;
}

bool ozni_sema_allergen_req(sema *s, ozni_index file, ozni_index type) {
  ozni_index df, dn;
  return nd(s, file, type)->kind == OZNI_N_TypeRef && ozni_sema_find_from(s, file, nd(s, file, type)->text, &df, &dn) &&
         ozni_sema_std_decl(s, df, dn, OZNI_N_Trait, LANG(Allergen));
}

void ozni_sema_collect_allergens(sema *s, const food *f) {
  ozni_index kinds[OZNI_LV_allergens];
  uint32_t n = s->irb.allergens != nullptr ? ozni_sema_food_allergens(s, f, kinds, OZNI_LV_allergens) : 0;
  for (uint32_t k = 0; k < n; k++) {
    bool dup = false;
    for (ozni_index i = 0; i < ozni_table_count(s->irb.allergens); i++) {
      dup = dup || *(const ozni_index *)ozni_table_get(s->irb.allergens, i) == kinds[k];
    }
    if (!dup && !ozni_table_push(s->irb.allergens, &kinds[k], nullptr)) {
      s->c->oom = true;
    }
  }
}

void ozni_sema_plate_allergens(sema *s, const ozni_node *plate, const ozni_node *item, const value *v) {
  uint32_t diners;
  ozni_index list = ozni_sema_diners_list(s, &diners), kinds[OZNI_LV_allergens];
  uint32_t nk = list != 0 ? ozni_sema_held_allergens(s, v, kinds, 0) : 0;
  for (uint32_t a = 0; a < nk; a++) {
    bool listed = false;
    for (ozni_index p = ozni_sema_diner_next(s, list, 0); !listed && p != 0; p = ozni_sema_diner_next(s, list, p)) {
      listed = ozni_sema_person_allergic(s, s->config.dfile, p, kinds[a]);
    }
    if (listed) {
      ozni_str args[2] = {S(s, kinds[a]), src_text(s, s->eval.file, item)};
      diag_node(s, OZNI_D_SAF_allergen, s->eval.file, plate, args, 2);
    }
  }
}
