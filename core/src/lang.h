/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef OZNI_LANG_H
#define OZNI_LANG_H

#include "intern.h"

#define OZNI_LANG_ID(name, owner) OZNI_L_##owner##_##name

typedef enum ozni_lang : uint8_t {
#define OZNI_LANG(name, kind, owner, use) OZNI_LANG_ID(name, owner),
#include "lang_items.def"
#undef OZNI_LANG
  OZNI_L_COUNT
} ozni_lang;

const char *ozni_lang_name(ozni_lang id);
ozni_str ozni_lang_str(ozni_lang id);

#define LANG_ID(name) OZNI_LANG_ID(name, _)
#define LANG(name) ozni_lang_name(LANG_ID(name))
#define LANG_OF(owner, name) ozni_lang_name(OZNI_LANG_ID(name, owner))
#define LANG_STR(name) ozni_lang_str(LANG_ID(name))

#endif
