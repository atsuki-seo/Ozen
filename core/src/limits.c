/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include "limits.h"

#include <string.h>

static const struct {
  const char *name;
  uint32_t value;
} rows[] = {
#define OZNI_LIMIT(name, value) {#name, value},
#include "limits.def"
#undef OZNI_LIMIT
};

static_assert(OZNI_LI_COUNT <= 32, "the context marks each limit hit in one bit of a uint32_t");

static uint32_t decimal(uint64_t v, char *num) {
  char rev[24];
  uint32_t len = 0;
  do {
    rev[len++] = (char)('0' + v % 10);
    v /= 10;
  } while (v != 0);
  for (uint32_t k = 0; k < len; k++) {
    num[k] = rev[len - 1 - k];
  }
  return len;
}

void ozni_limit_hit(ozni_ctx *c, ozni_limit_id id) {
  if ((c->limits_hit >> id) & 1u) {
    return;
  }
  c->limits_hit |= 1u << id;
  char num[24];
  ozni_str args[2] = {{rows[id].name, (uint32_t)strlen(rows[id].name)}, {num, decimal(rows[id].value, num)}};
  if (!ozni_diag_add(c, OZNI_D_MAC_internalLimit, (ozni_span){0, 0, 0}, 0, args, 2)) {
    c->oom = true;
  }
}

void ozni_limit_steps(ozni_ctx *c, ozni_span at, ozni_index trail) {
  if (c->limit_hit || c->steps_used <= c->lim.steps) {
    return;
  }
  char num[24];
  ozni_str arg = {num, decimal(c->lim.steps, num)};
  if (!ozni_diag_add(c, OZNI_D_MAC_fuelExhausted, at, trail, &arg, 1)) {
    c->oom = true;
  }
  c->limit_hit = true;
}
