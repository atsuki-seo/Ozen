/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef OZNI_ESTIMATE_H
#define OZNI_ESTIMATE_H

#include "buf.h"
#include "ctx.h"
#include "sema.h"

struct sema;

typedef struct ozni_est_part {
  ozni_index file;
  ozni_index node;
  bool cut;
  ozni_index style;
  ozni_qty size;
  bool written;
} ozni_est_part;

enum { OZNI_EST_SOURCES = 8 };

typedef struct ozni_est_sources {
  uint32_t n;
  ozni_index names[OZNI_EST_SOURCES];
} ozni_est_sources;

typedef struct ozni_est_until {
  ozni_ival range;
  uint32_t first;
  bool found;
  ozni_est_sources used;
} ozni_est_until;

typedef struct ozni_est_leaf {
  ozni_index file;
  ozni_index node;
  bool doneness;
  bool heated;
} ozni_est_leaf;

typedef struct ozni_est_order {
  bool found;
  uint32_t heated;
  uint32_t raw;
  ozni_est_sources used;
} ozni_est_order;

bool ozni_estimates_code(ozni_diag_id id);
void ozni_estimates_line(const ozni_ctx *c, ozni_buf *b);
void ozni_estimates_json(const ozni_ctx *c, ozni_buf *b);
void ozni_estimate_until(struct sema *s, ozni_ctx *c, const ozni_project *pr, ozni_index action, ozni_index stage,
                         const ozni_est_part *parts, uint32_t n, ozni_est_until *out);
uint16_t ozni_estimate_used(ozni_ctx *c, const ozni_est_until *e, ozni_str action, ozni_str *args);
typedef struct ozni_est_volume {
  ozni_ival v;
  bool known;
  bool liquid;
} ozni_est_volume;

typedef enum ozni_est_flow : uint8_t { OZNI_EST_FLOW_NONE, OZNI_EST_FLOW_MAY, OZNI_EST_FLOW_SURE } ozni_est_flow;

void ozni_estimate_order(struct sema *s, ozni_ctx *c, const ozni_project *pr, const ozni_est_leaf *leaves, uint32_t n,
                         ozni_est_order *out);
void ozni_estimates_note(ozni_ctx *c, const ozni_est_sources *used);
ozni_est_flow ozni_estimate_flow(const ozni_est_volume *leaves, uint32_t n);

bool ozni_sema_quantity(struct sema *s, ozni_index file, ozni_index node, ozni_qty *out);
bool ozni_sema_find(struct sema *s, const char *name, ozni_index *file, ozni_index *node);

#endif
