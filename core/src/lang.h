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

// A row is counted when OZNI_LANG_WHOLE_<owner>_<owner of the row> is defined: the preprocessor has no other way to
// compare the owner of a row, and the format of the table is fixed.
#define OZNI_LANG_SECOND(first, second, ...) second
#define OZNI_LANG_FLAG(probe) OZNI_LANG_SECOND(probe, 0, )
#define OZNI_LANG_WHOLE_cleaning_cleaning , 1
#define OZNI_LANG_WHOLE_Cleanup_Cleanup , 1
#define OZNI_LANG_WHOLE_Preference_Preference , 1

enum {
  OZNI_LANG_N_cleaning = 0
#define OZNI_LANG(name, kind, owner, use) +OZNI_LANG_FLAG(OZNI_LANG_WHOLE_cleaning_##owner)
#include "lang_items.def"
#undef OZNI_LANG
  ,
  OZNI_LANG_N_Cleanup = 0
#define OZNI_LANG(name, kind, owner, use) +OZNI_LANG_FLAG(OZNI_LANG_WHOLE_Cleanup_##owner)
#include "lang_items.def"
#undef OZNI_LANG
  ,
  OZNI_LANG_N_Preference = 0
#define OZNI_LANG(name, kind, owner, use) +OZNI_LANG_FLAG(OZNI_LANG_WHOLE_Preference_##owner)
#include "lang_items.def"
#undef OZNI_LANG
};

const char *ozni_lang_name(ozni_lang id);
ozni_str ozni_lang_str(ozni_lang id);
bool ozni_lang_reserved(ozni_str name);

#define LANG_ID(name) OZNI_LANG_ID(name, _)
#define LANG(name) ozni_lang_name(LANG_ID(name))
#define LANG_OF(owner, name) ozni_lang_name(OZNI_LANG_ID(name, owner))
// The owner of a value item, such as the enum Heat of low: an owner is not an item of its own, so its name is not
// reserved.
#define LANG_OWNER(owner, name) ((void)OZNI_LANG_ID(name, owner), #owner)
#define LANG_STR(name) ozni_lang_str(LANG_ID(name))
#define LANG_INDEX(owner, first, name) (OZNI_LANG_ID(name, owner) - OZNI_LANG_ID(first, owner))
#define LANG_NTH(owner, first, k) ozni_lang_name((ozni_lang)(OZNI_LANG_ID(first, owner) + (k)))

#endif
