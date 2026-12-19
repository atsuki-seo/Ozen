/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef OZNI_SEMA_INT_H
#define OZNI_SEMA_INT_H

#include <string.h>

#include "estimate_req.h"
#include "fields.h"
#include "lang.h"
#include "limit.h"
#include "safety.h"
#include "sema.h"
#include "text.h"

constexpr ozni_index NONE = UINT32_MAX;

typedef enum axis_kind : uint8_t { AX_TAGGED, AX_ORDERED, AX_SET, AX_LEVEL } axis_kind;

typedef struct value_args value_args;

typedef struct axis_state {
  ozni_index axis;
  ozni_index file;
  ozni_index node;
  axis_kind kind;
  ozni_index value;
  const value_args *args;
  ozni_table *set;
} axis_state;

typedef struct set_item {
  ozni_index item;
  const value_args *args;
} set_item;

enum { MATCH_NO_CONTAINS = 1, MATCH_RESULT = 2, MATCH_NO_TYPE = 4, MATCH_NAME = 8 };

typedef enum match_verdict : uint8_t { MATCH_FAILS, MATCH_SOME, MATCH_HOLDS } match_verdict;

typedef struct cand {
  ozni_index type;
  ozni_index file;
  ozni_index node;
  ozni_index part;
  ozni_index pfile;
  ozni_index pnode;
} cand;

typedef struct food {
  ozni_index type;
  ozni_index file;
  ozni_index node;
  ozni_index part;
  ozni_index pfile;
  ozni_index pnode;
  cand *cands;
  uint32_t ncands;
  bool discard;
  uint32_t naxes;
  axis_state *axes;
  ozni_qty amount;
  bool absorbed;
  bool adds_mass;
  ozni_qty own_mass;
  ozni_qty sum_amount;
  ozni_qty sum_volume;
  bool vague;
  bool unstated;
  bool converted;
  int inputs_min_doneness;
  ozni_index soil_from;
  bool altered;
  bool consumed;
  bool mentioned;
  bool portion;
  ozni_index label;
  ozni_span label_span;
  ozni_table *derived;
  ozni_table *allergen_kinds;
  bool divided;
  ozni_rat used;
  ozni_index irn;
  uint32_t irpart;
  ozni_index irdiv;
  ozni_index in_label;
  const ozni_table *allergens;
  ozni_index made_file;
  ozni_index made_node;
  ozni_index ir_from;
  ozni_index ir_to;
  ozni_table *comps;
  ozni_table *inner;
  ozni_index held_kind;
  ozni_index held_irn;
  uint32_t held_seq;
  bool waiting;
  ozni_ival waited;
  uint32_t wait_request;
} food;

typedef enum vkind : uint8_t {
  V_UNKNOWN,
  V_NONE,
  V_QTY,
  V_FOOD,
  V_ENUM,
  V_STR,
  V_BOOL,
  V_LIST,
  V_TUPLE,
  V_UNDECIDED,
  V_CHOICE
} vkind;

typedef struct value {
  vkind kind;
  bool b;
  bool unstated;
  bool vague;
  bool skipped;
  ozni_qty q;
  food *f;
  ozni_index name;
  ozni_index ref;
  ozni_table *items;
  uint32_t choice;
} value;

typedef struct value_arg {
  ozni_index name;
  uint32_t slot;
  value v;
  bool given;
} value_arg;

struct value_args {
  value_arg *at;
  uint32_t n;
};

typedef struct chosen {
  food *f;
  uint32_t count;
} chosen;

typedef struct binding {
  ozni_index name;
  value v;
} binding;

typedef struct use_limit {
  ozni_index irn;
  ozni_rat limit;
  ozni_index file;
  ozni_index ann;
  ozni_index name;
  ozni_index holder;
} use_limit;

typedef struct unstated_time {
  ozni_index file;
  const ozni_node *at;
  ozni_index action;
  ozni_index trail;
} unstated_time;

typedef struct tracked {
  food *f;
  ozni_span span;
  ozni_index name;
  ozni_index trail;
} tracked;

typedef struct rslot {
  uint8_t slot;
  uint8_t origin;
  ozni_index label;
  ozni_index name;
  uint32_t node;
  ozni_index file;
  ozni_index src;
} rslot;

typedef struct stmt_count {
  ozni_index file;
  ozni_index node;
  uint32_t n;
} stmt_count;

typedef struct ir_slot {
  ozni_index node;
  uint32_t variant;
  uint32_t at;
  bool unknown;
  bool pending;
  bool timed;
} ir_slot;

/* The place of a count's value, for TYP045: a value written outside the frame that reads it (a make's argument, read
   in the made recipe) carries the trail of its own frame. */
typedef struct count_at {
  ozni_index file;
  ozni_index node;
  ozni_index field;
  ozni_index trail;
  bool own_trail;
} count_at;

struct sema_estimates;
struct sema_sched;
struct sema_outputs;

typedef struct sema_eval {
  ozni_index mod;
  ozni_index file;
  ozni_table *scope;
  uint32_t quiet;
  uint32_t make_depth;
  bool broken;
  uint8_t dry;
  ozni_index trail;
  struct cframe *cframe;
  uint32_t depth;
  bool in_decl;
  uint32_t step_no;
  value last;
  ozni_index last_node;
  uint32_t untracked;
  ozni_table *values;
  ozni_table *portions;
  ozni_table *reqs;
  ozni_table *variant_acts;
  uint32_t hold_seq;
  bool kitchen_missed;
  ozni_qty servings;
  count_at servings_at;
  count_at people_at;
  bool servings_bad;
  bool is_entry;
  bool entry_run;
  bool entry_is_recipe;
  ozni_index entry_file;
  ozni_index entry_node;
} sema_eval;

typedef struct sema_units {
  const ozni_units *table;
} sema_units;

typedef struct sema_config {
  ozni_index kfile;
  ozni_index knode;
  ozni_table *kentries;
  ozni_index ofile;
  ozni_index offile;
  ozni_index onode;
  ozni_index oflags;
  ozni_index otfile;
  ozni_index otnode;
  ozni_index dfile;
  bool options_servings_bad;
  int level;
} sema_config;

typedef struct sema_ir {
  ozni_ir graph;
  ozni_index ir_base;
  uint32_t ir_count;
  ozni_table *ir_meta;
  ozni_table *ir_args;
  ozni_table *input_types;
  ozni_table *ir_groups;
  ozni_table *choices;
  ozni_table *choice_opts;
  uint32_t choice_no;
  ozni_table *decl_ings;
  ozni_index group_key;
  uint32_t wave_no;
  ozni_table *wave_names;
  ozni_index ir_call_file;
  ozni_index ir_call_node;
  ozni_table *allergens;
  ozni_table *until_marks;
  ozni_table *cont_marks;
  ozni_table *time_slots;
} sema_ir;

typedef struct sema_record {
  ozni_table *rslots;
  ozni_index stmt_file;
  ozni_index stmt_node;
  ozni_table *stmt_counts;
} sema_record;

typedef struct sema_requests {
  ozni_table *est_requests;
  ozni_table *unstated_times;
  uint32_t flow_request;
} sema_requests;

typedef struct sema_plates {
  ozni_table *plate_infos;
  ozni_table *plate_units;
  ozni_table *assemble_infos;
  ozni_table *wave_infos;
  ozni_table *vessel_used;
  ozni_table *use_limits;
  ozni_table *picks;
  ozni_table *small_seen;
} sema_plates;

typedef struct sema_washing {
  ozni_table *wrules;
  ozni_table *wmarks;
  ozni_table *wnodes;
} sema_washing;

typedef struct sema_site {
  ozni_index mod;
  ozni_index file;
  ozni_index trail;
  uint32_t quiet;
} sema_site;

typedef struct until_note {
  bool attend;
  bool unknown;
  bool pending;
  bool time_unstated;
  uint32_t request;
  ozni_index axis;
  ozni_index value;
  ozni_index text;
  ozni_index food;
} until_note;

typedef struct vessel_hint {
  ozni_index file;
  ozni_index node;
  uint8_t note;
  bool ok;
} vessel_hint;

typedef struct alt_note {
  bool assigned;
  uint32_t diners;
} alt_note;

typedef struct need_note {
  bool volume_bound;
  const food *volume_missing;
  const food *req_missing;
} need_note;

typedef struct sema {
  ozni_project *pr;
  ozni_ctx *c;
  sema_eval eval;
  sema_units unitset;
  sema_config config;
  sema_ir irb;
  sema_record recs;
  sema_requests asks;
  sema_plates plates;
  sema_washing washing;
  ozni_buf narration;
  struct sema_estimates *settled;
  struct sema_sched *sched;
  struct sema_outputs *outputs;
} sema;

typedef struct cframe {
  const ozni_index *names;
  const ozni_index *sfiles;
  const ozni_index *snodes;
  const ozni_index *strails;
  bool *failed;
  uint32_t n;
} cframe;

typedef struct value value;

typedef struct ir_group {
  ozni_index irn;
  ozni_index key;
} ir_group;

typedef struct until_mark {
  ozni_index irn;
  ozni_index axis;
  ozni_index value;
  ozni_index food;
} until_mark;

typedef struct cont_mark {
  ozni_index irn;
  ozni_index prev;
  ozni_index kind;
  bool fresh;
} cont_mark;

typedef struct ir_meta {
  ozni_index irn;
  ozni_qty qty;
  uint32_t first_arg;
  uint32_t nargs;
  bool has_qty;
  uint32_t nallergens;
  ozni_index allergens[OZNI_LV_allergens];
  ozni_index type;
  ozni_index part;
  bool unstated_amount;
  uint32_t nunstated;
  uint32_t nvague;
} ir_meta;

typedef struct decl_ing {
  ozni_index label;
  const struct food *f;
} decl_ing;

typedef struct choice {
  ozni_index at;
  ozni_index mode;
  uint32_t first_opt;
  uint32_t nopts;
} choice;

typedef struct choice_opt {
  ozni_index irn;
  ozni_index label;
  uint32_t count;
} choice_opt;

typedef struct ir_arg {
  ozni_index name;
  ozni_index value;
} ir_arg;

typedef struct act_ref {
  ozni_index file;
  ozni_index node;
  uint32_t usable;
} act_ref;

typedef struct kentry {
  ozni_index name;
  ozni_index kfile;
  ozni_index knode;
  ozni_index vfile;
  ozni_index vnode;
  ozni_index sfile;
  ozni_index snode;
} kentry;

typedef struct wrule {
  ozni_index file;
  ozni_index node;
  ozni_index after;
  bool fixed;
} wrule;

typedef struct wash_food {
  ozni_index type;
  ozni_index state;
} wash_food;

typedef struct wmark {
  ozni_index irn;
  uint32_t variant;
  ozni_index dirt;
  ozni_index dfile;
  ozni_index dnode;
  ozni_index allergy;
  ozni_index cfile;
  ozni_index cnode;
  wash_food food;
} wmark;

typedef struct wnode {
  ozni_index irn;
  wash_food food;
  ozni_index ffile;
  ozni_index fnode;
  ozni_table *derived;
  bool raw_edible;
} wnode;

typedef struct pick_range {
  ozni_index first;
  ozni_index end;
  uint64_t people;
} pick_range;

typedef struct wave_info {
  ozni_index irn;
  ozni_rat gap;
} wave_info;

enum { TIMING_NONE, TIMING_WITHIN, TIMING_WARM, TIMING_CHILLED, TIMING_FROZEN };

typedef struct plate_info {
  ozni_index irn;
  uint8_t timing;
  ozni_rat limit;
  ozni_index on;
  uint32_t first_unit;
  uint32_t nunits;
  ozni_index file;
  ozni_index *items;
  uint8_t *served;
  uint32_t nitems;
} plate_info;

typedef struct plate_unit {
  ozni_index entry;
  uint32_t number;
} plate_unit;

typedef struct position {
  ozni_index src;
  int part;
  uint64_t lo;
  uint64_t hi;
} position;

typedef struct cover_line {
  ozni_index file;
  ozni_index node;
  const position *ps;
  uint32_t nps;
} cover_line;

typedef struct coverage {
  const ozni_node *rec;
  ozni_index dsrc;
  uint64_t counts[4];
  cover_line *lines;
  uint32_t nlines;
} coverage;

typedef enum { RS_SERVINGS, RS_INGREDIENT, RS_AMOUNT, RS_STEP, RS_ARGUMENT, RS_DURATION } rslot_kind;

typedef enum { RO_NULL, RO_STATED, RO_VAGUE, RO_UNSTATED, RO_SUPPLIED, RO_DEFINITION, RO_ESTIMATE } rorigin;

enum { SK_INGREDIENT, SK_AMOUNT, SK_SPLIT, SK_SERVINGS, SK_IMPLIED, SK_OTHER };

typedef enum { ST_HEADER, ST_LINE, ST_STEP, ST_OTHER } supply_target;

/* sema_int.h's value has no room for where an item was written, and every reader of a list's items reads an element
   as a value, so the node follows the value inside the element. */
typedef struct list_item {
  value v;
  ozni_index file;
  ozni_index node;
  bool reported;
} list_item;

typedef enum sort_kind : uint8_t {
  SORT_NONE,
  SORT_FOOD,
  SORT_QTY,
  SORT_ENUM,
  SORT_EQUIPMENT,
  SORT_FOODS,
  SORT_LIST,
  SORT_VALUE
} sort_kind;

typedef struct sort {
  sort_kind kind;
  ozni_index efile, enode;
  bool optional;
} sort;

typedef struct saved_entry {
  ozni_index file, mod;
  ozni_table *scope, *portions, *values, *reqs, *variant_acts;
  value last;
  ozni_index last_node;
  uint32_t step_no;
  ozni_qty servings;
  count_at servings_at, people_at;
  bool servings_bad;
  bool is_entry;
  bool broken;
} saved_entry;

typedef enum dish_read : uint8_t { READ_OTHER, READ_SERVINGS, READ_MASS, READ_VOLUME, READ_MASS_OF, READ_NONE } dish_read;

/* sema.c */
ozni_index ozni_sema_intern(sema *s, const char *p, size_t n);
ozni_index ozni_sema_intern_join(sema *s, const ozni_str *parts, uint32_t n);
ozni_index ozni_sema_capitalized(sema *s, ozni_index name);
void *ozni_sema_array(sema *s, size_t n, size_t size);
void ozni_sema_diag(sema *s, ozni_diag_id id, ozni_index file, uint32_t start, uint32_t end, const ozni_str *args,
                    uint16_t nargs);
void ozni_sema_possible_since(sema *s, ozni_index from);
void ozni_sema_diag_once_at(sema *s, ozni_diag_id id, ozni_index file, uint32_t start, uint32_t end,
                            const ozni_str *args, uint16_t nargs);
bool ozni_sema_diag_inside(const sema *s, ozni_index file, const ozni_node *n);
ozni_est_request *ozni_sema_est_request(sema *s, uint8_t kind);
bool ozni_sema_narrating(const sema *s);
bool ozni_sema_tick(sema *s, ozni_index file, const ozni_node *n);
bool ozni_sema_enter(sema *s, ozni_index file, const ozni_node *n);
sema_site ozni_sema_site_enter(sema *s, sema_site at);
void ozni_sema_site_leave(sema *s, sema_site was);

/* units.c */
bool ozni_sema_ival_parse(const char *p, size_t n, ozni_ival *out);
bool ozni_sema_ival_mul(ozni_ival a, ozni_ival b, ozni_ival *out);
int ozni_sema_dim_index(const sema *s, ozni_index name);
void ozni_sema_put_rat(ozni_buf *b, ozni_rat r);
void ozni_sema_put_dims(sema *s, ozni_buf *b, ozni_dimvec d);
bool ozni_sema_dimensionless(ozni_dimvec d);
void ozni_sema_put_qty(sema *s, ozni_buf *b, ozni_qty q);
void ozni_sema_put_qty_arg(sema *s, ozni_buf *b, ozni_qty q);
ozni_index ozni_sema_dim_name_text(sema *s, ozni_dimvec d);
bool ozni_sema_qty_of(sema *s, ozni_index mod, ozni_index file, ozni_index node, ozni_qty *out, bool report);
bool ozni_sema_typed_qty(sema *s, ozni_index vfile, ozni_index vnode, ozni_index tfile, ozni_index tnode,
                         ozni_qty *out);
bool ozni_sema_dim_type(const sema *s, ozni_index tfile, ozni_index tnode);
bool ozni_sema_check_dim(sema *s, ozni_qty v, ozni_index tfile, ozni_index tnode, ozni_index vfile, ozni_index vnode);
bool ozni_sema_check_qty(sema *s, ozni_qty v, ozni_index tfile, ozni_index tnode, ozni_index name, ozni_index vfile,
                         ozni_index vnode);
ozni_str ozni_sema_word(const char *z);
bool ozni_sema_sort_mismatch(sema *s, const char *want, ozni_index vfile, ozni_index vnode);
bool ozni_sema_optional_type(const sema *s, ozni_index tfile, ozni_index tnode);
bool ozni_sema_std_decl(sema *s, ozni_index df, ozni_index dn, ozni_node_kind kind, const char *lang);
bool ozni_sema_check_value(sema *s, ozni_index vfile, ozni_index vnode, ozni_index tfile, ozni_index tnode,
                           ozni_index name);
bool ozni_sema_qty_site(const sema *s, ozni_index file, ozni_index node, ozni_index *sfile, ozni_index *snode,
                        ozni_index *strail, bool **reported);

/* food.c */
bool ozni_sema_find_def(sema *s, ozni_index name, ozni_index *file, ozni_index *node);
ozni_index ozni_sema_mod_at_node(const sema *s, ozni_index file, ozni_index at);
ozni_index ozni_sema_mod_of_file(const sema *s, ozni_index file);
ozni_index ozni_sema_callee_name(sema *s, ozni_index file, ozni_index callee);
bool ozni_sema_find_from(sema *s, ozni_index from_file, ozni_index name, ozni_index *file, ozni_index *node);
bool ozni_sema_defined_anywhere(sema *s, ozni_index name);
ozni_index ozni_sema_section_field(const sema *s, ozni_index file, ozni_index decl, ozni_field_id section,
                                   ozni_field_id name);
food *ozni_sema_food_new(sema *s, ozni_index type);
food *ozni_sema_food_copy(sema *s, const food *src);
void ozni_sema_put_food_type(sema *s, ozni_buf *b, const food *f);
void ozni_sema_put_value(sema *s, ozni_buf *b, const value *v);
void ozni_sema_put_food_line(sema *s, ozni_buf *b, const food *f);
ozni_index ozni_sema_child_section(const sema *s, ozni_index file, ozni_index node, ozni_field_id id);
bool ozni_sema_is_part_node(const ozni_node *n);
bool ozni_sema_part_lookup(sema *s, ozni_index file, ozni_index decl, ozni_index name, ozni_index *pfile,
                           ozni_index *pnode, uint32_t depth);
bool ozni_sema_part_is(sema *s, ozni_index ofile, ozni_index odecl, ozni_index pfile, ozni_index pnode, ozni_index name,
                       uint32_t depth);
bool ozni_sema_prop_at(sema *s, ozni_index file, ozni_index field, ozni_qty *out);
bool ozni_sema_part_prop(sema *s, const cand *c, ozni_index pfile, ozni_index pnode, ozni_field_id key, ozni_qty *out,
                         uint32_t depth);
bool ozni_sema_food_prop(sema *s, const food *f, ozni_field_id key, ozni_qty *out);
void ozni_sema_inherit_traits(sema *s, food *into, const food *from);
void ozni_sema_add_contains_traits(sema *s, food *f, ozni_index file, ozni_index decl, uint32_t depth);
void ozni_sema_gather(sema *s, food *into, const value *items, uint32_t n);
bool ozni_sema_amount_sum(sema *s, const value *items, uint32_t n, ozni_index file, const ozni_node *at,
                          ozni_qty *out);
value ozni_sema_combine(sema *s, const value *items, uint32_t n, const ozni_table *taken, ozni_index file,
                        const ozni_node *at, const ozni_node *use);
food *ozni_sema_join_inputs(sema *s, food *out, uint32_t from, ozni_index afile, ozni_index anode, const value *params,
                            const ozni_index *pnames, const ozni_index *pnodes, uint32_t np, ozni_index file,
                            const ozni_node *call);
bool ozni_sema_food_ref(sema *s, ozni_index file, ozni_index name);
bool ozni_sema_food_param(sema *s, ozni_index afile, ozni_index param);
bool ozni_sema_food_list_param(sema *s, ozni_index afile, ozni_index param);
bool ozni_sema_food_optional_param(sema *s, ozni_index afile, ozni_index param);
ozni_index ozni_sema_output_param(sema *s, ozni_index afile, ozni_index anode, ozni_index output);
bool ozni_sema_decl_has_trait(sema *s, ozni_index file, ozni_index decl, ozni_index name, uint32_t depth);
food *ozni_sema_food_new_in(sema *s, ozni_index file, ozni_index type);
food *ozni_sema_food_typed(sema *s, ozni_index file, ozni_index tnode, bool report, uint32_t depth);
bool ozni_sema_type_field(sema *s, ozni_index tfile, ozni_index tnode, ozni_index name, ozni_index *ffile,
                          ozni_index *fnode, uint32_t depth);
bool ozni_sema_value_qty(sema *s, ozni_index file, ozni_index node, ozni_qty *out);
ozni_index ozni_sema_base_type(const sema *s, ozni_index tfile, ozni_index tnode, ozni_index *range);
bool ozni_sema_quantity_param(sema *s, ozni_index afile, ozni_index pnode);
bool ozni_sema_kind_has(sema *s, ozni_index kfile, ozni_index knode, ozni_index rfile, const ozni_node *req,
                        uint32_t depth);

/* ir_record.c */
ozni_index ozni_sema_step_ref(sema *s);
ozni_index ozni_sema_record_step(sema *s, ozni_index action, const value *args, uint32_t nargs, const ozni_index *names,
                                 const food *out, food *const *outs, uint32_t nouts);
ozni_index ozni_sema_ir_add(sema *s, ozni_ir_node node);
ozni_index ozni_sema_ir_text(sema *s, ozni_buf *b);
const cont_mark *ozni_sema_cont_of(const sema *s, ozni_index irn);
void ozni_sema_meta_push(sema *s, ozni_index irn, const food *out, const value *params, const ozni_index *pnames,
                         uint32_t np);
ozni_index ozni_sema_ir_source(sema *s, food *f);
void ozni_sema_ir_put_ref(sema *s, ozni_buf *b, food *f);
ozni_index ozni_sema_takes_in(const sema *s, ozni_index file, ozni_index holder);
bool ozni_sema_takes_time(sema *s, ozni_index file, ozni_index expr, const value *params, const ozni_index *pnames,
                          uint32_t np, ozni_rat *lo, ozni_rat *hi);
void ozni_sema_put_time(sema *s, ozni_buf *b, ozni_rat lo, ozni_rat hi);
void ozni_sema_ir_put_uses(sema *s, ozni_buf *b, ozni_index file, ozni_index holder, ozni_index ofile, ozni_index outer,
                           const value *params, const ozni_index *pnames, uint32_t np, uint32_t variant, ozni_rat *lo,
                           ozni_rat *hi, bool *unattended, uint32_t *nreqs, bool *provisional, const until_note *note);
ozni_index ozni_sema_ir_simple(sema *s, const char *label, food *const *ins, uint32_t nin, const char *argname,
                               const value *arg, const food *out, food *const *outs, uint32_t nouts);
ozni_index ozni_sema_ir_record_call(sema *s, const ozni_node *act, ozni_index afile, ozni_index anode,
                                    const value *params, const ozni_index *pnames, uint32_t np, const food *out,
                                    food *const *outs, uint32_t nouts, const until_note *note);
bool ozni_sema_small_tool(sema *s, ozni_index name);
void ozni_sema_assume_small(sema *s, ozni_index name);
void ozni_sema_rslot_add(sema *s, rslot r);
uint32_t ozni_sema_ir_number(const sema *s, ozni_index irn);
bool ozni_sema_none_default(sema *s, ozni_index afile, ozni_index pnode);
void ozni_sema_rslot_call(sema *s, ozni_index file, const ozni_node *act, ozni_index afile, const value *params,
                          const ozni_index *pnames, const ozni_index *pnodes, const bool *set, uint32_t np,
                          uint32_t dur, const ozni_node *until, ozni_index irn, bool composite, bool variants,
                          const until_note *note);

/* ledger.c */
bool ozni_sema_to_mass(sema *s, const food *f, ozni_qty *out);
bool ozni_sema_to_volume(sema *s, const food *f, ozni_qty *out, const food **missing);
bool ozni_sema_runny(sema *s, const food *f);
void ozni_sema_volume_unknown(sema *s, const ozni_node *item, const food *f, ozni_index holder);
void ozni_sema_step_load(sema *s, const value *params, uint32_t np, ozni_ir_req *req);
bool ozni_sema_unit_holds(sema *s, const kentry *e, const ozni_ir_req *req, ozni_qty *load, ozni_qty *cap);
void ozni_sema_check_serve_temp(sema *s, const ozni_node *item, const food *f);
uint8_t ozni_sema_dish_hold(sema *s, const food *f);
void ozni_sema_check_serve_hold(sema *s, ozni_index plate, ozni_index item, const food *f);
bool ozni_sema_dish_weighed(sema *s, const food *f, bool volume, ozni_index name, ozni_index file,
                            const ozni_node *at);
bool ozni_sema_mass_split(sema *s, const food *f, ozni_index kfile, ozni_index key, ozni_ival sums[3]);
void ozni_sema_check_concentration(sema *s, ozni_index name, ozni_index dfile, ozni_index dish, const food *f,
                                   ozni_index file, const ozni_node *at);
void ozni_sema_check_vessels(sema *s, const ozni_node *item, ozni_index on, const food *f, ozni_index hold);
void ozni_sema_plate_capacities(sema *s, const ozni_node *item, const food *f, ozni_index on, const plate_info *info,
                                ozni_qty per);
void ozni_sema_check_cooked(sema *s, const food *f, ozni_index node);
bool ozni_sema_soiled(sema *s, const food *f);
void ozni_sema_check_soil(sema *s, const food *f, ozni_index node);
int ozni_sema_min_doneness(sema *s, const food *f);
void ozni_sema_carry_input(sema *s, food *into, const food *from);
void ozni_sema_keep_held_mass(sema *s, food *into, const food *f);
bool ozni_sema_joined(sema *s, uint32_t k, uint32_t from, ozni_index afile, ozni_index anode, const value *params,
                      const ozni_index *pnames, const ozni_index *pnodes);
void ozni_sema_hold_inputs(sema *s, food *out, const food *before, uint32_t from, ozni_index afile, ozni_index anode,
                           const value *params, const ozni_index *pnames, const ozni_index *pnodes, uint32_t np);
void ozni_sema_report_left(sema *s);
void ozni_sema_finish_entry(sema *s);
void ozni_sema_check_whole_size(sema *s, const food *f, const axis_state *st, const value_args *args, ozni_index cfile,
                                const ozni_node *call);
void ozni_sema_absorb(sema *s, food *out, uint32_t from, ozni_index afile, ozni_index anode, const value *params,
                      const ozni_index *pnames, const ozni_index *argnodes, uint32_t np, ozni_index file,
                      const ozni_node *call);
bool ozni_sema_lookup_local(const sema *s, ozni_index name, value *out);
void ozni_sema_bind(sema *s, ozni_index name, value v);
bool ozni_sema_first_name(const ozni_index *names, uint32_t k);
bool ozni_sema_amount_left(const food *f, ozni_qty *out);
void ozni_sema_insufficient(sema *s, ozni_str name, ozni_qty need, ozni_qty have, ozni_index file, const ozni_node *at);
ozni_table *ozni_sema_list_new(sema *s);
void ozni_sema_list_push(sema *s, ozni_table *items, const value *v, ozni_index file, ozni_index node);
bool ozni_sema_use_food(sema *s, const value *v, ozni_index file, const ozni_node *at, ozni_index nfile,
                        const ozni_node *name);
void ozni_sema_consume(sema *s, const value *v, ozni_index file, ozni_index argnode);
void ozni_sema_report_ended_items(sema *s, ozni_index list_node, const value *v);
void ozni_sema_track(sema *s, const value *v, ozni_span span, ozni_index name);
void ozni_sema_add_once(sema *s, ozni_table **set, ozni_index item);
void ozni_sema_add_derived(sema *s, food *f, ozni_index trait);

/* allergen.c */
void ozni_sema_add_allergen_kind(sema *s, food *into, ozni_index kind);
void ozni_sema_add_decl_allergens(sema *s, food *into, ozni_index file, ozni_index decl);
uint32_t ozni_sema_food_allergens(sema *s, const food *f, ozni_index *out, uint32_t cap);
bool ozni_sema_food_allergen(sema *s, const food *f, ozni_index kind);
bool ozni_sema_allergen_req(sema *s, ozni_index file, ozni_index type);
void ozni_sema_collect_allergens(sema *s, const food *f);
void ozni_sema_plate_allergens(sema *s, const ozni_node *plate, const ozni_node *item, const value *v);

/* config.c */
bool ozni_sema_entry_states(sema *s, const kentry *e, ozni_index name);
bool ozni_sema_entry_field_named(sema *s, const kentry *e, ozni_index name, ozni_qty *out);
bool ozni_sema_entry_field(sema *s, const kentry *e, const char *fname, ozni_qty *out);
uint32_t ozni_sema_entry_units(sema *s, const kentry *e);
bool ozni_sema_options_field(sema *s, const char *fname, ozni_qty *out);
void ozni_sema_check_kitchens(sema *s);
ozni_index ozni_sema_block_value(const sema *s, ozni_index file, ozni_index block, ozni_index id);
ozni_index ozni_sema_diner_next(const sema *s, ozni_index diners, ozni_index diner);
bool ozni_sema_diners_all_records(const sema *s, ozni_index list);
ozni_index ozni_sema_diners_list(sema *s, uint32_t *count);
void ozni_sema_diag_options(sema *s, ozni_diag_id id, const ozni_node *n, const ozni_str *args, uint16_t nargs);
void ozni_sema_diag_diners(sema *s, ozni_diag_id id, const ozni_node *n, const ozni_str *args, uint16_t nargs);
ozni_index ozni_sema_options_value(sema *s, ozni_index id, ozni_index *file);
void ozni_sema_check_diner_fields(sema *s, ozni_index file, ozni_index type);
bool ozni_sema_check_levels(sema *s, ozni_index file, ozni_index list);
bool ozni_sema_levels_type(sema *s, ozni_index tfile, ozni_index tnode);
void ozni_sema_unjudged(sema *s, ozni_index file, const ozni_node *cn, const ozni_node *expr);
int ozni_sema_check_verdict(sema *s, const ozni_node *expr, ozni_qty l, ozni_qty r);
void ozni_sema_report_check(sema *s, ozni_index tfile, const ozni_node *cn, ozni_index file, uint32_t start,
                            uint32_t end, bool once);
ozni_str ozni_sema_check_form(sema *s, ozni_index file, const ozni_node *cn);
bool ozni_sema_pickable(sema *s, ozni_index name);
void ozni_sema_setup_configs(sema *s);

/* require.c */
value ozni_sema_eval_in(sema *s, ozni_index file, ozni_index node, const value *params, const ozni_index *pnames,
                        uint32_t np, need_note *needs);
bool ozni_sema_req_met(sema *s, ozni_index rfile, ozni_index rnode, const value *params, const ozni_index *pnames,
                       uint32_t np, need_note *needs);
uint32_t ozni_sema_variant_list(sema *s, ozni_index afile, ozni_index anode, act_ref *out, uint32_t cap);
uint32_t ozni_sema_duration_params(sema *s, ozni_index afile, ozni_index anode, const ozni_index *pnames, uint32_t np);
void ozni_sema_wash_record(sema *s, ozni_index irn, ozni_index afile, ozni_index anode, const act_ref *vars,
                           uint32_t nv, const value *params, const ozni_index *pnames, uint32_t np);
void ozni_sema_note_requirements(sema *s, ozni_index file, const ozni_node *call, ozni_index afile, ozni_index anode,
                                 const value *params, const ozni_index *pnames, uint32_t np);
value ozni_sema_butcher(sema *s, const ozni_node *act, ozni_index afile, ozni_index anode, ozni_index output,
                        const value *params, const ozni_index *pnames, const ozni_index *pnodes, uint32_t np,
                        const value *shown, uint32_t nshown, const ozni_index *shown_names, ozni_index file,
                        const ozni_node *call);

/* call.c */
bool ozni_sema_in_recipe_body(const sema *s);
sort ozni_sema_type_sort(sema *s, ozni_index tfile, ozni_index type, bool runnable);
const char *ozni_sema_kind_word(vkind k);
bool ozni_sema_value_name(const sema *s, ozni_index name);
bool ozni_sema_definition_name(sema *s, ozni_index file, ozni_index node, ozni_index *df, ozni_index *dn);
const char *ozni_sema_found_word(sema *s, ozni_index file, ozni_index node, const value *v);
void ozni_sema_mention(const value *v);
void ozni_sema_refuse(const sema *s, const value *v);
void ozni_sema_sort_error(sema *s, sort want, ozni_index file, ozni_index node, const char *found);
bool ozni_sema_foods_fit(sema *s, ozni_index file, ozni_index node, const value *v);
bool ozni_sema_sort_fits(sema *s, sort want, ozni_index file, ozni_index node, const value *v);
bool ozni_sema_one_fits(sema *s, sort_kind want, ozni_index node, const value *v);
value ozni_sema_call_action(sema *s, ozni_index file, ozni_index callnode, ozni_index afile, ozni_index anode,
                            vessel_hint *vh, need_note *needs);

/* eval.c */
typedef enum ozni_builtin_id : uint8_t {
#define OZNI_BUILTIN(n, count, first, second, result) OZNI_BI_##n,
#include "builtins.def"
#undef OZNI_BUILTIN
} ozni_builtin_id;

typedef enum builtin_result : uint8_t {
  RESULT_SAME,
  RESULT_BOTH,
  RESULT_DIMENSIONLESS,
  RESULT_VOLUME,
  RESULT_FOOD
} builtin_result;

typedef struct ozni_builtin {
  ozni_builtin_id id;
  const char *name;
  uint32_t count;
  sort_kind sorts[2];
  builtin_result result;
} ozni_builtin;

#define OZNI_BUILTIN_EXTRA UINT32_MAX

typedef struct builtin_use {
  void (*take)(sema *s, void *ctx, uint32_t k, ozni_index arg);
  bool (*fits)(sema *s, void *ctx, uint32_t k, ozni_index arg);
  void *ctx;
} builtin_use;

typedef struct builtin_args {
  ozni_index at[2];
  uint32_t given;
  bool fits;
} builtin_args;

const ozni_builtin *ozni_builtin_find(ozni_str name);
builtin_args ozni_builtin_args(sema *s, ozni_index file, const ozni_node *call, const ozni_builtin *b, bool report,
                               const builtin_use *use);
ozni_index ozni_sema_sub_ref(sema *s, ozni_index ref, uint32_t k);
value ozni_sema_make_tuple(sema *s, ozni_index ref, food *const *outs, uint32_t n);
value ozni_sema_eval(sema *s, ozni_index node, vessel_hint *vh, need_note *needs);
value ozni_sema_eval_option(sema *s, ozni_index node, vessel_hint *vh, need_note *needs, const alt_note *alt);
bool ozni_sema_amount_dims(sema *s, ozni_dimvec d);
bool ozni_sema_serving_count(sema *s, ozni_qty *out);
bool ozni_sema_decl_cause(sema *s, ozni_index file, ozni_index decl, ozni_safety_cause *cause);
void ozni_sema_report_unknown(sema *s, ozni_index what, ozni_index file, const ozni_node *at,
                              const ozni_safety_cause *cause);
void ozni_sema_food_unknown(sema *s, const food *f, ozni_index what, const ozni_node *at, ozni_span written);
void ozni_sema_leave_unevaluated(sema *s);
uint32_t ozni_sema_statement_count(const sema *s, ozni_index file, ozni_index node);
bool ozni_sema_failed(const sema *s, const value *v);
void ozni_sema_eval_nested(sema *s, ozni_index block, vessel_hint *vh, need_note *needs);
void ozni_sema_eval_block(sema *s, ozni_index block);

/* serve.c */
uint8_t ozni_sema_annotation_timing(sema *s, ozni_index file, ozni_index annotation, ozni_rat *limit, ozni_index *on);
uint8_t ozni_sema_timing_of(sema *s, ozni_index file, ozni_index holder, ozni_rat *limit, ozni_index *on);
uint32_t ozni_sema_held_allergens(sema *s, const value *v, ozni_index *kinds, uint32_t nk);
void ozni_sema_eval_serve(sema *s, const ozni_node *serve, vessel_hint *vh, need_note *needs);
bool ozni_sema_has_serve(const sema *s, ozni_index file, const ozni_node *entry);
void ozni_sema_wrap_plate(sema *s, ozni_index file, ozni_index entry);
void ozni_sema_no_plating(sema *s, ozni_index file, const ozni_node *entry);
void ozni_sema_wrap_entry(sema *s, ozni_index file, const ozni_node *entry);
ozni_index ozni_sema_servings_type(sema *s, ozni_index file, ozni_index type, ozni_index *tfile);
ozni_qty ozni_sema_count_qty(uint32_t n);
bool ozni_sema_count(sema *s, ozni_qty amount, ozni_limit_id row, count_at at, uint32_t *out);
typedef enum people_source : uint8_t { PEOPLE_NONE, PEOPLE_STATED, PEOPLE_DINERS } people_source;
people_source ozni_sema_people(sema *s, ozni_qty *out, uint32_t *count);
bool ozni_sema_people_differ(uint32_t diners, ozni_qty written);
void ozni_sema_people_error(sema *s, ozni_index list, ozni_index node, uint32_t diners, ozni_qty written);
void ozni_sema_check_diners(sema *s, const ozni_node *entry);
void ozni_sema_eval_param(sema *s, ozni_index file, ozni_index param);
ozni_index ozni_sema_prefixed(sema *s, const char *prefix, ozni_index name);
saved_entry ozni_sema_save_entry(const sema *s);
void ozni_sema_restore_entry(sema *s, const saved_entry *d);

/* dish.c */
void ozni_sema_diag_once(sema *s, ozni_diag_id id, ozni_index file, const ozni_node *n, const ozni_str *args,
                         uint16_t nargs);
dish_read ozni_sema_dish_operand(const sema *s, ozni_index file, ozni_index node);
void ozni_sema_check_recipe_output(sema *s, ozni_index file, const ozni_node *rec, value made);
bool ozni_sema_stands_alone(sema *s, ozni_index file, ozni_index entry);
value ozni_sema_eval_make(sema *s, const ozni_node *mk, vessel_hint *vh, need_note *needs, const alt_note *alt);
value ozni_sema_eval_assemble(sema *s, const ozni_node *n, ozni_index at, vessel_hint *vh, need_note *needs);
value ozni_sema_eval_buy(sema *s, const ozni_node *n, vessel_hint *vh, need_note *needs);
bool ozni_sema_person_allergic(sema *s, ozni_index file, ozni_index person, ozni_index kind);
value ozni_sema_eval_choose(sema *s, const ozni_node *n, vessel_hint *vh, need_note *needs);
bool ozni_sema_kind_is(sema *s, ozni_index kfile, ozni_index knode, ozni_index name, uint32_t depth);

/* record.c */
void ozni_sema_level_assumptions(sema *s, ozni_index file, const ozni_node *entry);
bool ozni_sema_record_on(const sema *s, const ozni_module *m);
void ozni_sema_servings_missing(sema *s, ozni_index file, const ozni_node *rec);
uint8_t ozni_sema_servings_origin(sema *s, ozni_index file, const ozni_node *rec);
extern const char *const ozni_sema_part_names[4];
int ozni_sema_not_recorded_kind(ozni_str name);
void ozni_sema_default_source(sema *s, ozni_index file, const ozni_node *rec, ozni_index *name, ozni_index *loc);
bool ozni_sema_declared_lines(sema *s, ozni_index file, const ozni_node *rec, uint64_t counts[4]);
uint32_t ozni_sema_positions_of(sema *s, ozni_index file, ozni_index node, position *out, uint32_t cap);
position *ozni_sema_positions(sema *s, ozni_index file, ozni_index node, uint32_t *n);
extern const char *const ozni_sema_supplied_kinds[6];
ozni_index ozni_sema_supplied_reason(sema *s, ozni_index file, const ozni_node *ann);
ozni_index ozni_sema_supplied_mark(sema *s, ozni_index file, ozni_index node, supply_target target, int *kind);
void ozni_sema_mark_problem(sema *s, ozni_index file, const ozni_node *at, const char *annotation, const char *problem);
cover_line *ozni_sema_cover_lines(sema *s, ozni_index file, ozni_index recnode, uint32_t *n);
uint32_t ozni_sema_line_refs(const cover_line *lines, uint32_t nlines, ozni_index dsrc, int part,
                             uint64_t line);
uint32_t ozni_sema_not_recorded_at(sema *s, ozni_index file, const ozni_node *rec, int part, uint64_t line,
                                   ozni_index *anns, uint32_t cap);
bool ozni_sema_coverage_of(sema *s, ozni_index file, ozni_index recnode, coverage *cv);
void ozni_sema_check_coverage(sema *s, ozni_index file, ozni_index recnode);
void ozni_sema_check_positions(sema *s, ozni_index file, ozni_index recnode);
void ozni_sema_check_supplied_marks(sema *s, ozni_index file, ozni_index recnode, ozni_index node, bool statement,
                                    uint32_t depth);
void ozni_sema_check_source_marks(sema *s, ozni_index file, ozni_index node, bool header);

/* decl.c */
void ozni_decl_check(sema *s, bool std);
bool ozni_decl_default(sema *s, ozni_index file, ozni_index param, bool runnable);

/* entry.c */
bool ozni_sema_entry_listed(ozni_table *refs, ozni_index file, ozni_index node);
ozni_table *ozni_sema_entry_reached(sema *s);
void ozni_sema_report_once(ozni_ctx *c);
bool ozni_sema_init(sema *s, ozni_project *pr, bool std, struct sema_estimates *settled, struct sema_sched *sched,
                    struct sema_outputs *outputs);
bool ozni_sema_begin_entry(sema *s, ozni_index mi, const ozni_def *d);
void ozni_sema_end_entry(sema *s);

/* state.c */
void ozni_sema_check_axes(sema *s);
ozni_est_part ozni_sema_est_part(sema *s, const food *c);
void ozni_sema_food_axes(sema *s, food *f);
bool ozni_sema_copy_axes(sema *s, food *f, const food *src);
ozni_index ozni_sema_initial_value(const sema *s, const axis_state *st);
int ozni_sema_axis_value_index(const sema *s, const axis_state *st, ozni_index name);
bool ozni_sema_find_axis(sema *s, ozni_index file, ozni_index name, ozni_index *xf, ozni_index *xn);
bool ozni_sema_food_has(sema *s, const food *f, ozni_index name);
void ozni_sema_put_value_args(sema *s, ozni_buf *b, const value_args *args);
match_verdict ozni_sema_matches(sema *s, const food *whole, const food *f, ozni_index afile, ozni_index type,
                                unsigned mode, uint32_t depth);
match_verdict ozni_sema_contains_ok(sema *s, const food *f, ozni_index afile, ozni_index cnode);
void ozni_sema_apply_effects(sema *s, food *f, ozni_index afile, ozni_index output_type, const value *params,
                             const ozni_index *pnames, const bool *set, uint32_t np, ozni_index cfile,
                             const ozni_node *call);
bool ozni_sema_effects_lost(sema *s, const food *f, ozni_index afile, ozni_index output_type);
bool ozni_sema_effect_values_ok(sema *s, ozni_index afile, ozni_index output, const value *params,
                                const ozni_index *pnames, const ozni_index *argnodes, uint32_t np, ozni_index file,
                                const ozni_node *call);
bool ozni_sema_check_food_arg(sema *s, const food *whole, const food *pf, ozni_index afile, ozni_index anode,
                              ozni_index ptype, ozni_index pname, ozni_index sfile, const ozni_node *argn);
const ozni_node *ozni_sema_ordered_output_arg(sema *s, ozni_index afile, ozni_index anode, ozni_index axis);
void ozni_sema_written_time(sema *s, ozni_index file, const ozni_node *call, const ozni_node *act, const food *in,
                            const food *out, ozni_ival time);
void ozni_sema_evaporation(sema *s, ozni_index file, const ozni_node *call, const ozni_node *act, const food *in,
                           ozni_index heat, ozni_ival time);
void ozni_sema_wait(sema *s, ozni_index file, const ozni_node *call, const food *in, food *out, bool known,
                    ozni_ival time);
void ozni_sema_apply_until(sema *s, ozni_index file, const ozni_node *until, const ozni_node *act, ozni_index afile,
                           ozni_index anode, const food *in, food *out, bool has_time, bool timed, until_note *note);
void ozni_sema_check_output(sema *s, ozni_index file, ozni_index anode, ozni_index out);
void ozni_sema_check_list_params(sema *s, ozni_index file, ozni_index anode);
void ozni_sema_check_medium_fields(sema *s, ozni_index file, ozni_index anode);
void ozni_sema_check_effect_shown(sema *s, ozni_index file, ozni_index anode);
void ozni_sema_check_duplicates(sema *s, bool std);
void ozni_sema_check_value_args(sema *s, ozni_index file, ozni_index decl);

/* ir_out.c */
void ozni_out_json_name(sema *s, ozni_buf *b, ozni_index name);
void ozni_sema_put_requirements(sema *s, ozni_buf *b);
void ozni_sema_ir_json(sema *s, ozni_index name);
void ozni_sema_ir_dump(sema *s, ozni_index name, ozni_buf *b);
void ozni_sema_put_json_rat(ozni_buf *b, ozni_rat r);

/* record_out.c */
void ozni_sema_record_dump(sema *s, const ozni_module *m, const ozni_node *n, ozni_buf *b);
void ozni_sema_record_json(sema *s, const ozni_module *m, const ozni_node *n);

static inline const ozni_node *nd(const sema *s, ozni_index file, ozni_index i) {
  return ozni_project_node(s->pr, file, i);
}

static inline ozni_str S(const sema *s, ozni_index id) { return ozni_intern_get(s->c->names, id); }

static inline bool str_is(ozni_str x, const char *z) {
  size_t n = strlen(z);
  return x.len == n && memcmp(x.p, z, n) == 0;
}

static inline value unknown(void) { return (value){.kind = V_UNKNOWN}; }

static inline value entry_result(const sema *s) {
  bool used = s->eval.last.kind == V_FOOD && (s->eval.last.f == nullptr || s->eval.last.f->consumed);
  return used ? (value){.kind = V_NONE} : s->eval.last;
}

static inline const ozni_module *mod_at(const sema *s, ozni_index m) { return ozni_project_module(s->pr, m); }

static inline bool str_starts(ozni_str x, const char *z) {
  size_t n = strlen(z);
  return x.len >= n && memcmp(x.p, z, n) == 0;
}

static inline ozni_index named(sema *s, const char *z) { return ozni_sema_intern(s, z, strlen(z)); }

static inline void diag_node(sema *s, ozni_diag_id id, ozni_index file, const ozni_node *n, const ozni_str *args,
                             uint16_t nargs) {
  ozni_sema_diag(s, id, file, n->span.start, n->span.end, args, nargs);
}

static inline ozni_str src_text(const sema *s, ozni_index file, const ozni_node *n) {
  const ozni_source *src = &s->c->srcs[file];
  return (ozni_str){src->text + n->span.start, n->span.end - n->span.start};
}

static inline bool only_flags(const sema *s) {
  return s->config.oflags == s->config.onode && s->config.offile == s->config.ofile;
}


static inline void name_span(const ozni_node *n, ozni_str name, uint32_t *start, uint32_t *end) {
  *start = n->name_end > n->name_start ? n->name_start : n->span.start;
  *end = n->name_end > n->name_start ? n->name_end : n->span.start + name.len;
}

static inline int str_order(ozni_str x, ozni_str y) {
  size_t m = x.len < y.len ? x.len : y.len;
  int r = memcmp(x.p, y.p, m);
  return r != 0 ? r : (x.len < y.len ? -1 : x.len > y.len ? 1 : 0);
}

static inline bool is_annotation(sema *s, ozni_index file, ozni_index node, const char *name) {
  return nd(s, file, node)->kind == OZNI_N_Annotation && str_is(S(s, nd(s, file, node)->text), name);
}

static inline const ozni_def *def_at(const sema *s, ozni_index m, ozni_index d) {
  return ozni_table_get(mod_at(s, m)->defs, d);
}

static inline ozni_index field_first(const sema *s, ozni_index file, ozni_index decl, ozni_field_id id) {
  for (ozni_index c = nd(s, file, decl)->first; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *cn = nd(s, file, c);
    if (cn->kind == OZNI_N_Field && str_is(S(s, cn->text), ozni_field_name(id))) {
      return c;
    }
  }
  return 0;
}

static inline bool field_on(const sema *s, ozni_index file, ozni_index decl, ozni_field_id id) {
  ozni_index f = field_first(s, file, decl, id);
  ozni_index v = f != 0 ? nd(s, file, f)->first : 0;
  return v != 0 && !(nd(s, file, v)->kind == OZNI_N_Bool && str_is(S(s, nd(s, file, v)->text), "false"));
}

static inline bool ival_divide(ozni_ival a, ozni_ival b, ozni_ival *out) {
  if (ozni_rat_cmp(b.lo, ozni_rat_int(0)) <= 0 || ozni_rat_cmp(b.hi, ozni_rat_int(0)) <= 0) {
    return false;
  }
  ozni_ival inv;
  if (ozni_rat_div(ozni_rat_int(1), b.hi, &inv.lo) != OZNI_OK ||
      ozni_rat_div(ozni_rat_int(1), b.lo, &inv.hi) != OZNI_OK) {
    return false;
  }
  return ozni_sema_ival_mul(a, inv, out);
}

static inline bool dims_equal(ozni_dimvec a, ozni_dimvec b) { return memcmp(a.e, b.e, sizeof a.e) == 0; }

static inline ozni_dimvec dims_combine(ozni_dimvec a, ozni_dimvec b, int sign) {
  ozni_dimvec r;
  for (int k = 0; k < OZNI_MAX_DIMS; k++) {
    r.e[k] = (int8_t)(a.e[k] + sign * b.e[k]);
  }
  return r;
}

static inline int dim_named(sema *s, const char *z) { return ozni_sema_dim_index(s, ozni_sema_intern(s, z, strlen(z))); }

static inline bool composite(const food *f) { return f->comps != nullptr; }

static inline uint32_t leaves(const food *f) { return composite(f) ? ozni_table_count(f->comps) : 1; }

static inline const food *leaf(const food *f, uint32_t i) {
  return composite(f) ? *(food *const *)ozni_table_get(f->comps, i) : f;
}

static inline food *leaf_of(food *f, uint32_t i) {
  return composite(f) ? *(food *const *)ozni_table_get(f->comps, i) : f;
}

static inline cand self_cand(const food *f) { return (cand){f->type, f->file, f->node, f->part, f->pfile, f->pnode}; }

static inline ozni_index field_type_node(const sema *s, ozni_index file, ozni_index field) {
  ozni_index c = nd(s, file, field)->first;
  return c != 0 && nd(s, file, c)->kind != OZNI_N_Default ? c : 0;
}

static inline ozni_index field_default(const sema *s, ozni_index file, ozni_index field) {
  for (ozni_index c = nd(s, file, field)->first; c != 0; c = nd(s, file, c)->next) {
    if (nd(s, file, c)->kind == OZNI_N_Default) {
      return nd(s, file, c)->first;
    }
  }
  return 0;
}

#endif
