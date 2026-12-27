/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef OZNI_STEP_RECORD_H
#define OZNI_STEP_RECORD_H

#include "ctx.h"
#include "sema.h"

struct sema;
struct food;

typedef enum ozni_record_kind : uint8_t {
  OZNI_RECORD_STEP,
  OZNI_RECORD_FLOW,
  OZNI_RECORD_PLACEMENT,
} ozni_record_kind;

typedef struct ozni_step_arg {
  ozni_index param;
  uint8_t kind;
  ozni_index name;
  const struct food *food;
  const struct food *const *items;
  uint32_t nitems;
} ozni_step_arg;

typedef struct ozni_step_record {
  uint8_t kind;
  bool quiet;
  bool record;
  bool has_time;
  bool timed;
  bool unstated;
  ozni_index trail;
  ozni_index mod;
  ozni_index scope;
  ozni_index file;
  const ozni_node *at;
  ozni_index action;
  ozni_index afile;
  ozni_index anode;
  const ozni_step_arg *args;
  uint32_t nargs;
  uint32_t heated;
  const struct food *out;
  const ozni_ival *times;
  uint32_t ntimes;
  ozni_index until;
  ozni_index irn;
  uint32_t rslot;
  const struct food *plated;
  uint32_t flow;
  ozni_index vessel;
} ozni_step_record;

bool ozni_sema_quantity(struct sema *s, ozni_index file, ozni_index node, ozni_qty *out);
bool ozni_sema_find(struct sema *s, const char *name, ozni_index *file, ozni_index *node);
bool ozni_sema_dims(struct sema *s, const char *over, const char *under, ozni_dimvec *out);
bool ozni_sema_reversed(struct sema *s, ozni_index file, ozni_index field);
bool ozni_sema_enum_has(struct sema *s, ozni_index ef, ozni_index en, ozni_index name);

#endif
