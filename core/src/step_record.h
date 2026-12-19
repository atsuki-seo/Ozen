/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef OZNI_STEP_RECORD_H
#define OZNI_STEP_RECORD_H

#include "ctx.h"
#include "sema.h"

struct sema;
struct food;

/* What the check keeps of a recipe for the estimates: the facts of a step or of a plating, and nothing of a model.
   The check makes each record once, with the estimates on or off, and never changes it; the analysis reads the
   records and chooses its models. */
typedef enum ozni_record_kind : uint8_t {
  OZNI_RECORD_STEP,      /* a call of an action that takes a food */
  OZNI_RECORD_FLOW,      /* a plated mixture whose liquid the check leaves undecided */
  OZNI_RECORD_PLACEMENT, /* a vessel without HoldsLiquid that such a mixture is plated on */
} ozni_record_kind;

typedef struct ozni_step_arg {
  ozni_index param;                /* the parameter's node in the action's file */
  uint8_t kind;                    /* the argument's kind of value */
  ozni_index name;                 /* the value of an enum argument */
  const struct food *food;         /* a copy of a food argument */
  const struct food *const *items; /* copies of the items of a list the call combined, in order */
  uint32_t nitems;
} ozni_step_arg;

typedef struct ozni_step_record {
  uint8_t kind;
  bool quiet;
  bool record;   /* the record checks are on */
  bool has_time; /* the action has a time parameter */
  bool timed;    /* a time parameter is set */
  bool unstated; /* the step's time is unstated */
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
  uint32_t heated;        /* the argument whose food the output is made from, or UINT32_MAX */
  const struct food *out; /* a copy of the output before it joins the other inputs */
  const ozni_ival *times; /* the written times: each time parameter set and known, in order */
  uint32_t ntimes;
  ozni_index until; /* the value the until: target sets, or 0 */
  ozni_index irn;
  uint32_t rslot;             /* the record slot of the step's time, or UINT32_MAX */
  const struct food *plated;  /* a flow record's mixture, a copy */
  uint32_t flow;              /* a placement's flow record */
  ozni_index vessel;          /* a placement's vessel */
} ozni_step_record;

/* The check's read functions the analysis calls; the others are in sema_int.h. */
bool ozni_sema_quantity(struct sema *s, ozni_index file, ozni_index node, ozni_qty *out);
bool ozni_sema_find(struct sema *s, const char *name, ozni_index *file, ozni_index *node);
bool ozni_sema_dims(struct sema *s, const char *over, const char *under, ozni_dimvec *out);
bool ozni_sema_reversed(struct sema *s, ozni_index file, ozni_index field);
bool ozni_sema_enum_has(struct sema *s, ozni_index ef, ozni_index en, ozni_index name);

#endif
