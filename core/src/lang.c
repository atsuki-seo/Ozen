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
