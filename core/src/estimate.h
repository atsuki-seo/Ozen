/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef OZNI_ESTIMATE_H
#define OZNI_ESTIMATE_H

#include "buf.h"
#include "ctx.h"
#include "sema.h"
#include "step_record.h"

typedef enum ozni_est_field_id : uint8_t {
#define OZNI_FIELD(owner, name, sort, type, inside, repeat, id) OZNI_F_##id,
#include "estimate_fields.def"
#undef OZNI_FIELD
  OZNI_F_EST_COUNT
} ozni_est_field_id;

const char *ozni_est_field_name(ozni_est_field_id id);

#define EST_FIELD(id) ozni_est_field_name(OZNI_F_##id)

/* The names that only the estimates read (estimate_items.def), read as lang.h reads the base table's: ITEM for a row
   with the owner _, ITEM_OF for a value and ITEM_OWNER for the name of the value's owner. */
typedef enum ozni_item : uint8_t {
#define OZNI_LANG(name, kind, owner, use) OZNI_ITEM_##owner##_##name,
#include "estimate_items.def"
#undef OZNI_LANG
  OZNI_ITEM_COUNT
} ozni_item;

const char *ozni_item_name(ozni_item id);

#define ITEM(name) ozni_item_name(OZNI_ITEM___##name)
#define ITEM_OF(owner, name) ozni_item_name(OZNI_ITEM_##owner##_##name)
#define ITEM_OWNER(owner, name) ((void)OZNI_ITEM_##owner##_##name, #owner)

struct sema;

/* What a model reads of a leaf, computed by the analysis from a copy of the check's food. */
typedef struct ozni_est_part {
  ozni_index file;
  ozni_index node;
  bool cut;
  bool whole;
  bool doneness;
  bool heated;
  bool liquid;
  bool cold;
  bool hot;
  bool oil;
  bool solid;
  ozni_index stage;
  ozni_qty size;
  ozni_qty volume;
  ozni_qty mass;
} ozni_est_part;

typedef struct ozni_est_volume {
  ozni_ival v;
  bool known;
  bool liquid;
} ozni_est_volume;

/* The analysis' results for one record of the check, in the order of the records. */
typedef struct ozni_est_result {
  bool estimated;  /* an until: step whose time the estimates give */
  bool waiting;    /* a wait whose time adds to the waits before it */
  bool hazard;     /* a wait of a hazardous food, judged at the last step of its chain */
  bool continued;  /* a wait a later wait of the same food continues */
  uint8_t flow;    /* a flow record's ozni_est_flow */
  ozni_index type; /* the hazardous leaf of a wait */
  ozni_ival waited;
} ozni_est_result;

/* A step with until: whose time the analysis estimated: its IR node, the record slot of its time, and the time. */
typedef struct ozni_est_step {
  ozni_index irn;
  uint32_t rslot;
  ozni_ival range;
} ozni_est_step;

struct sema_estimates {
  uint32_t est_done;
  uint32_t entry_steps;        /* the first of estimated_steps that the entry being run estimated */
  ozni_table *estimated_steps; /* ozni_est_step, in the order of the records */
  ozni_table *results;
};

/* The names of the sources a model's result read, made on the first name it adds. A copy of the struct shares the
   table, so a result is copied only from one no longer read. */
typedef struct ozni_est_sources {
  ozni_table *names; /* ozni_index */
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
/* Whether the estimates give a time for the action to take the leaf to its part's stage. */
bool ozni_estimate_heating_known(struct sema *s, ozni_ctx *c, const ozni_project *pr, ozni_index action,
                                 const ozni_est_part *part);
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
/* The time of the IR node irn (1-based), or of its variant (an index of the graph's variants, NONE for the node): the
   estimate where the analysis estimated the step and the check left that time to it, else the time the check wrote.
   False when the time stays unknown. */
bool ozni_estimate_step_time(const struct sema *s, ozni_index irn, uint32_t variant, ozni_rat *lo, ozni_rat *hi);
/* Whether the record slot of the entry being run holds a time that the analysis estimated. */
bool ozni_estimate_slot(const struct sema *s, uint32_t slot);
void ozni_estimate_check(ozni_project *pr, bool bundled);
void ozni_estimate_check_values(struct sema *s, ozni_project *pr, bool bundled);

#endif
