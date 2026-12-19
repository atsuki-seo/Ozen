/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef OZNI_LIMIT_H
#define OZNI_LIMIT_H

#include "ctx.h"

typedef enum ozni_limit_id : uint8_t {
#define OZNI_LIMIT(name, value) OZNI_LI_##name,
#include "limits.def"
#undef OZNI_LIMIT
  OZNI_LI_COUNT
} ozni_limit_id;

enum {
#define OZNI_LIMIT(name, value) OZNI_LV_##name = value,
#include "limits.def"
#undef OZNI_LIMIT
};

uint32_t ozni_limit_value(ozni_limit_id id);
void ozni_limit_hit(ozni_ctx *c, ozni_limit_id id);
void ozni_limit_steps(ozni_ctx *c, ozni_span at, ozni_index trail);

#endif
