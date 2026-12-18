/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef OZNI_ESTIMATE_H
#define OZNI_ESTIMATE_H

#include "buf.h"
#include "ctx.h"
#include "estimate_req.h"
#include "sema.h"

typedef enum ozni_est_field_id : uint8_t {
#define OZNI_FIELD(owner, name, sort, type, inside, repeat, id) OZNI_F_##id,
#include "estimate_fields.def"
#undef OZNI_FIELD
  OZNI_F_EST_COUNT
} ozni_est_field_id;

const char *ozni_est_field_name(ozni_est_field_id id);

#define EST_FIELD(id) ozni_est_field_name(OZNI_F_##id)

struct sema;

struct sema_estimates {
  uint32_t est_done;
  ozni_table *estimated_steps;
};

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

typedef struct ozni_est_written {
  bool found;
  uint32_t leaf;
  ozni_ival range;
  ozni_est_sources used;
} ozni_est_written;

typedef struct ozni_est_wait {
  ozni_ival limit;
  ozni_est_sources used;
} ozni_est_wait;

typedef struct ozni_est_evaporation {
  bool found;
  ozni_ival range;
  ozni_est_sources used;
} ozni_est_evaporation;

typedef struct ozni_est_order {
  bool found;
  uint32_t heated;
  uint32_t raw;
  ozni_est_sources used;
} ozni_est_order;

void ozni_estimates_line(const ozni_ctx *c, ozni_buf *b);
void ozni_estimates_json(const ozni_ctx *c, ozni_buf *b);
void ozni_estimate_until(struct sema *s, ozni_ctx *c, const ozni_project *pr, ozni_index action, ozni_index stage,
                         ozni_index heat, const ozni_est_part *parts, uint32_t n, ozni_est_until *out);
void ozni_estimate_written(struct sema *s, ozni_ctx *c, const ozni_project *pr, ozni_index action,
                           const ozni_est_part *parts, uint32_t n, ozni_ival time, ozni_est_written *out);
void ozni_estimate_evaporation(struct sema *s, ozni_ctx *c, const ozni_project *pr, ozni_index heat,
                               const ozni_est_part *parts, uint32_t n, ozni_ival time, ozni_est_evaporation *out);
bool ozni_estimate_wait(struct sema *s, ozni_ctx *c, const ozni_project *pr, ozni_ival wait, ozni_est_wait *out);
typedef enum ozni_est_fault : uint8_t {
  OZNI_EST_FAULT_NONE,
  OZNI_EST_FAULT_KIND,
  OZNI_EST_FAULT_RANGE,
  OZNI_EST_FAULT_REVERSED
} ozni_est_fault;
ozni_est_fault ozni_estimate_value(struct sema *s, ozni_index file, ozni_index holder, const ozni_dimvec *want,
                                   ozni_qty *out);
uint16_t ozni_estimate_used(ozni_ctx *c, const ozni_est_until *e, ozni_str action, ozni_str *args);
ozni_str ozni_estimate_seconds(ozni_ctx *c, ozni_ival v);
ozni_str ozni_estimate_minutes(ozni_ctx *c, ozni_ival v);
typedef enum ozni_est_flow : uint8_t { OZNI_EST_FLOW_NONE, OZNI_EST_FLOW_MAY, OZNI_EST_FLOW_SURE } ozni_est_flow;

void ozni_estimate_order(struct sema *s, ozni_ctx *c, const ozni_project *pr, ozni_index action, ozni_index stage,
                         const ozni_est_part *parts, uint32_t n, ozni_est_order *out);
void ozni_estimates_note(ozni_ctx *c, const ozni_est_sources *used);
ozni_est_flow ozni_estimate_flow(const ozni_est_volume *leaves, uint32_t n);
void ozni_sema_estimate_stage(struct sema *s);
void ozni_estimate_check(ozni_project *pr, bool bundled);
void ozni_estimate_check_sizes(struct sema *s, ozni_project *pr, bool bundled);

#endif
