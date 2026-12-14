/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef OZNI_ESTIMATE_REQ_H
#define OZNI_ESTIMATE_REQ_H

#include "ctx.h"
#include "sema.h"

struct sema;

typedef struct ozni_est_part {
  ozni_index file;
  ozni_index node;
  bool cut;
  bool whole;
  bool heated;
  bool liquid;
  bool cold;
  bool hot;
  ozni_index stage;
  ozni_qty size;
  ozni_qty volume;
} ozni_est_part;

typedef struct ozni_est_leaf {
  ozni_index file;
  ozni_index node;
  bool doneness;
  bool heated;
} ozni_est_leaf;

typedef struct ozni_est_volume {
  ozni_ival v;
  bool known;
  bool liquid;
} ozni_est_volume;

enum { OZNI_EST_UNTIL, OZNI_EST_ORDER, OZNI_EST_FLOW, OZNI_EST_LIQUID, OZNI_EST_WRITTEN };

typedef struct ozni_est_request {
  uint8_t kind;
  bool quiet;
  bool timed;
  bool unstated;
  bool record;
  bool found;
  bool estimated;
  bool lowered;
  ozni_index trail;
  ozni_index mod;
  ozni_index scope;
  ozni_index file;
  const ozni_node *at;
  ozni_index action;
  ozni_index stage;
  ozni_index heat;
  ozni_index vessel;
  ozni_index irn;
  uint32_t rslot;
  uint32_t flow;
  uint32_t first;
  uint32_t n;
  ozni_ival time;
  const ozni_est_part *parts;
  const ozni_est_leaf *leaves;
  const ozni_est_volume *volumes;
  const ozni_index *types;
} ozni_est_request;

bool ozni_sema_quantity(struct sema *s, ozni_index file, ozni_index node, ozni_qty *out);
bool ozni_sema_find(struct sema *s, const char *name, ozni_index *file, ozni_index *node);
bool ozni_sema_length(struct sema *s, ozni_dimvec *out);
bool ozni_sema_dims(struct sema *s, const char *over, const char *under, ozni_dimvec *out);
bool ozni_sema_reversed(struct sema *s, ozni_index file, ozni_index field);
bool ozni_sema_enum_has(struct sema *s, ozni_index ef, ozni_index en, ozni_index name);

#endif
