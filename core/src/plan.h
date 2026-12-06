/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef OZNI_PLAN_H
#define OZNI_PLAN_H

#include "sched.h"
#include "sema_int.h"

typedef struct sched_hold {
  ozni_rat start;
  ozni_rat end;
  ozni_index file;
  ozni_index item;
  uint32_t unit;
  ozni_index plate;
  ozni_index irn;
} sched_hold;

typedef struct sched_out {
  ozni_sched plan;
  const ozni_rat *serves;
  const ozni_rat *gaps;
  const ozni_index *wave_names;
  uint32_t nwaves;
  const sched_hold *holds;
  uint32_t nholds;
  const uint32_t *merged;
  const uint32_t *task_of;
  const uint32_t *node_of;
  const ozni_table *units;
  const ozni_table *alt_variant;
  const ozni_table *dirts;
  const ozni_table *cases;
  const ozni_table *targets;
  uint32_t cooks;
  uint32_t last_number;
  const uint32_t *order;
  uint32_t norder;
  ozni_rat end;
} sched_out;

void ozni_sema_schedule_json(sema *s, const sched_out *o);
void ozni_sema_schedule_text(sema *s, const sched_out *o, ozni_index name, ozni_buf *b);
void ozni_sema_steps_json(sema *s, const sched_out *o, ozni_index name);
bool ozni_sema_schedule_dish(sema *s, sched_out *o);

#endif
