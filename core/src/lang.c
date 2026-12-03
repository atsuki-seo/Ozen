/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include <string.h>

#include "lang.h"

const char *ozni_lang_name(ozni_lang id) {
  static const char *const names[OZNI_L_COUNT] = {
#define OZNI_LANG(name, kind, owner, use) #name,
#include "lang_items.def"
#undef OZNI_LANG
  };
  return names[id];
}

ozni_str ozni_lang_str(ozni_lang id) {
  const char *name = ozni_lang_name(id);
  return (ozni_str){name, (uint32_t)strlen(name)};
}

bool ozni_lang_reserved(ozni_str name) {
  enum {
    KIND_builtin,
    KIND_dimension,
    KIND_unit,
    KIND_axis,
    KIND_enum,
    KIND_trait,
    KIND_ingredient,
    KIND_kind,
    KIND_vessel,
    KIND_dirt,
    KIND_alias,
    KIND_rule,
    KIND_property,
    KIND_source,
    KIND_action,
    KIND_type,
    KIND_value
  };
  static const struct {
    const char *name;
    uint8_t len;
    bool definition;
  } rows[OZNI_L_COUNT] = {
#define OZNI_LANG(name, kind, owner, use) {#name, sizeof #name - 1, KIND_##kind != KIND_value},
#include "lang_items.def"
#undef OZNI_LANG
  };
  for (size_t k = 0; k < OZNI_L_COUNT; k++) {
    if (rows[k].definition && rows[k].len == name.len && memcmp(rows[k].name, name.p, name.len) == 0) {
      return true;
    }
  }
  return false;
}
