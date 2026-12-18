/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef OZNI_PLAN_H
#define OZNI_PLAN_H

#include "schedule.h"
#include "sema_int.h"

struct sema_sched {
  uint32_t time_done;
  ozni_rat unknown_time;
};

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
  ozni_rat serves[64];
  ozni_rat gaps[64];
  ozni_index wave_names[64];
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

typedef struct sched_unit {
  ozni_index entry;
  uint32_t number;
  ozni_index kfile;
  ozni_index knode;
  ozni_index label;
} sched_unit;

typedef struct sched_target {
  ozni_index name;
  ozni_index allergy;
} sched_target;

typedef struct sched_dirt {
  ozni_index name;
  ozni_index dfile;
  ozni_index dnode;
  ozni_index allergy;
  bool stain;
} sched_dirt;

const plate_info *ozni_sema_plate_info_for(const sema *s, ozni_index irn);
bool ozni_sema_use_wait(const sema *s, const sched_out *o, const use_limit *lim, uint32_t i, uint32_t *producer,
                        ozni_rat *wait);
bool ozni_sema_schedule_entry(sema *s, sched_out *o);
void ozni_sema_unknown_times(sema *s);
void ozni_sema_schedule_json(sema *s, const sched_out *o, ozni_buf *b);
void ozni_sema_schedule_text(sema *s, const sched_out *o, ozni_index name, ozni_buf *b);
void ozni_sema_steps_json(sema *s, const sched_out *o, ozni_index name);

static inline const char *clean_word(uint8_t level) { return LANG_NTH(cleaning, none, level); }

static inline const sched_unit *unit_at(const sched_out *o, uint32_t u) { return ozni_table_get(o->units, u); }

static inline const ozni_ir_node *task_node(const sema *s, const sched_out *o, uint32_t i) {
  return ozni_table_get(s->irb.graph.nodes, s->irb.ir_base + o->node_of[i]);
}

ozni_str ozni_sema_dirt_text(sema *s, const sched_out *o, uint32_t dirt);
ozni_str ozni_sema_target_text(sema *s, const sched_out *o, uint32_t bit);

#endif
