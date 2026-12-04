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

typedef struct ozni_est_until {
  ozni_ival range;
  uint32_t first;
  bool found;
  uint32_t nsources;
  ozni_index sources[OZNI_EST_SOURCES];
} ozni_est_until;

bool ozni_estimates_code(ozni_diag_id id);
void ozni_estimates_line(const ozni_ctx *c, ozni_buf *b);
void ozni_estimates_json(const ozni_ctx *c, ozni_buf *b);
void ozni_estimate_until(struct sema *s, ozni_ctx *c, const ozni_project *pr, ozni_index action, ozni_index stage,
                         const ozni_est_part *parts, uint32_t n, ozni_est_until *out);
uint16_t ozni_estimate_used(ozni_ctx *c, const ozni_est_until *e, ozni_str action, ozni_str *args);

bool ozni_sema_quantity(struct sema *s, ozni_index file, ozni_index node, ozni_qty *out);
bool ozni_sema_find(struct sema *s, const char *name, ozni_index *file, ozni_index *node);

#endif
