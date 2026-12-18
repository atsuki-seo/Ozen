/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef OZNI_FIELDS_H
#define OZNI_FIELDS_H

#include <stdint.h>

typedef enum ozni_field_id : uint8_t {
#define OZNI_FIELD(owner, name, sort, type, inside, repeat, id) OZNI_F_##id,
#include "fields.def"
#undef OZNI_FIELD
  OZNI_F_COUNT
} ozni_field_id;

const char *ozni_field_name(ozni_field_id id);

#define FIELD(id) ozni_field_name(OZNI_F_##id)

#endif
