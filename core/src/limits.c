/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include "limit.h"

#include <string.h>

#include "buf.h"

static const struct {
  const char *name;
  uint32_t value;
} rows[] = {
#define OZNI_LIMIT(name, value) {#name, value},
#include "limits.def"
#undef OZNI_LIMIT
};

static_assert(OZNI_LI_COUNT <= 32, "the context marks each limit hit in one bit of a uint32_t");

uint32_t ozni_limit_value(ozni_limit_id id) { return rows[id].value; }

void ozni_limit_hit(ozni_ctx *c, ozni_limit_id id) {
  if ((c->limits_hit >> id) & 1u) {
    return;
  }
  c->limits_hit |= 1u << id;
  char num[OZNI_U64_DIGITS];
  ozni_str args[2] = {{rows[id].name, (uint32_t)strlen(rows[id].name)}, {num, ozni_u64_digits(num, rows[id].value)}};
  if (!ozni_diag_add(c, OZNI_D_MAC_internalLimit, (ozni_span){0, 0, 0}, 0, args, 2)) {
    c->oom = true;
  }
}

void ozni_limit_steps(ozni_ctx *c, ozni_span at, ozni_index trail) {
  if (c->limit_hit || c->steps_used <= c->lim.steps) {
    return;
  }
  char num[OZNI_U64_DIGITS];
  ozni_str arg = {num, ozni_u64_digits(num, c->lim.steps)};
  if (!ozni_diag_add(c, OZNI_D_MAC_fuelExhausted, at, trail, &arg, 1)) {
    c->oom = true;
  }
  c->limit_hit = true;
}
