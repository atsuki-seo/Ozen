/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include <string.h>

#include "lang.h"
#include "sched.h"
#include "sema.h"
#include "text.h"

constexpr ozni_index NONE = UINT32_MAX;

typedef struct unit_info {
  ozni_index name;
  ozni_index mod;
  ozni_index def;
  ozni_index file;
  ozni_index node;
  uint8_t state;
  bool ok;
  bool base;
  ozni_dimvec d;
  ozni_ival f;
} unit_info;

typedef struct set_item {
  ozni_index item;
  ozni_index args;
} set_item;

typedef enum axis_kind : uint8_t { AX_TAGGED, AX_ORDERED, AX_SET } axis_kind;

typedef struct axis_state {
  ozni_index axis;
  ozni_index file;
  ozni_index node;
  axis_kind kind;
  ozni_index value;
  ozni_index args;
  ozni_index style;
  ozni_table *set;
  ozni_qty size;
} axis_state;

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
  bool vague;
  bool unstated;
  bool liquid;
  bool converted;
  bool consumed;
  bool mentioned;
  bool portion;
  ozni_index label;
  ozni_span label_span;
  ozni_table *derived;
  bool divided;
  ozni_rat used;
  ozni_index irn;
  uint32_t irpart;
  ozni_index irdiv;
  ozni_index in_label;
  const ozni_table *allergens;
  ozni_index made_file;
  ozni_index made_node;
  ozni_table *comps;
  ozni_index held_kind;
  ozni_index held_irn;
  uint32_t held_seq;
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

typedef struct tracked {
  food *f;
  ozni_span span;
  ozni_index name;
  ozni_index trail;
} tracked;

typedef enum { RS_SERVINGS, RS_INGREDIENT, RS_AMOUNT, RS_STEP, RS_ARGUMENT, RS_DURATION } rslot_kind;

typedef enum { RO_NULL, RO_STATED, RO_VAGUE, RO_UNSTATED, RO_SUPPLIED, RO_DEFINITION } rorigin;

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

typedef struct sema {
  ozni_project *pr;
  ozni_ctx *c;
  ozni_table *dims;
  ozni_index base_unit[OZNI_MAX_DIMS];
  ozni_table *units;
  ozni_index unit_stack[256];
  uint32_t unit_depth;
  ozni_buf *out;
  bool steps;
  bool requires;
  ozni_index mod;
  ozni_index file;
  ozni_table *scope;
  uint32_t step_no;
  bool failed;
  ozni_table *portions;
  ozni_table *values;
  uint32_t untracked;
  value last;
  ozni_index last_node;
  ozni_table *reqs;
  ozni_table *variant_acts;
  ozni_index kfile;
  ozni_index knode;
  ozni_index ofile;
  ozni_index offile;
  ozni_index onode;
  ozni_index oflags;
  ozni_index otfile;
  ozni_index otnode;
  ozni_table *kentries;
  ozni_qty servings;
  bool servings_bad;
  bool options_servings_bad;
  uint32_t quiet;
  uint32_t make_depth;
  bool broken;
  bool entry_dish;
  bool entry_run;
  bool kitchen_missed;
  uint8_t dry;
  ozni_index trail;
  struct cframe *cframe;
  uint32_t depth;
  bool in_decl;
  ozni_index deprecated_unit;
  int level;
  bool ir_print;
  bool schedule;
  bool record_print;
  bool rec_dish;
  ozni_table *rslots;
  ozni_index stmt_file;
  ozni_index stmt_node;
  ozni_table *stmt_counts;
  ozni_ir *ir_keep;
  ozni_ir ir;
  ozni_index ir_base;
  uint32_t wave_no;
  ozni_table *wave_names;
  uint32_t ir_count;
  ozni_index ir_call_file;
  ozni_index ir_call_node;
  ozni_table *wrules;
  ozni_table *wmarks;
  ozni_table *wnodes;
  ozni_table *picks;
  ozni_table *allergens;
  ozni_table *small_seen;
  ozni_index dish_file;
  ozni_index dish_node;
  ozni_table *plate_infos;
  ozni_table *use_limits;
  ozni_table *plate_units;
  ozni_table *wave_infos;
  ozni_table *vessel_used;
  ozni_table *ir_meta;
  ozni_table *ir_args;
  ozni_table *choices;
  ozni_table *choice_opts;
  uint32_t choice_no;
  bool alt_assigned;
  uint32_t alt_diners;
  ozni_table *assemble_infos;
  ozni_table *ir_groups;
  ozni_table *decl_ings;
  ozni_index group_key;
  bool attend;
  bool until_timed;
  bool until_unknown;
  bool step_time_unknown;
  ozni_rat until_lo;
  ozni_rat until_hi;
  ozni_index until_axis;
  ozni_index until_value;
  ozni_index until_text;
  ozni_index until_food;
  ozni_table *until_marks;
  ozni_table *cont_marks;
  uint32_t hold_seq;
  ozni_index vessel_file;
  ozni_index vessel_node;
  uint8_t vessel_note;
  bool vessel_ok;
} sema;

typedef struct cframe {
  const ozni_index *names;
  const ozni_index *sfiles;
  const ozni_index *snodes;
  const ozni_index *strails;
  bool *failed;
  uint32_t n;
} cframe;

static ozni_str S(const sema *s, ozni_index id) { return ozni_intern_get(s->c->names, id); }

static bool str_is(ozni_str x, const char *z) {
  size_t n = strlen(z);
  return x.len == n && memcmp(x.p, z, n) == 0;
}

static bool str_starts(ozni_str x, const char *z) {
  size_t n = strlen(z);
  return x.len >= n && memcmp(x.p, z, n) == 0;
}

static ozni_str after_head(ozni_str x, const char *name, char open) {
  size_t n = strlen(name);
  if (!str_starts(x, name) || x.len == n || x.p[n] != open) {
    return (ozni_str){nullptr, 0};
  }
  return (ozni_str){x.p + n + 1, x.len - (uint32_t)n - 1};
}

static ozni_index intern(sema *s, const char *p, size_t n) {
  ozni_index id = 0;
  if (!ozni_intern_put(s->c->names, p, n, &id)) {
    s->c->oom = true;
  }
  return id;
}

static ozni_index named(sema *s, const char *z) { return intern(s, z, strlen(z)); }

static const ozni_node *nd(const sema *s, ozni_index file, ozni_index i) { return ozni_project_node(s->pr, file, i); }

static const ozni_module *mod_at(const sema *s, ozni_index m) { return ozni_project_module(s->pr, m); }

static const ozni_def *def_at(const sema *s, ozni_index m, ozni_index d) {
  return ozni_table_get(mod_at(s, m)->defs, d);
}

static void diag(sema *s, ozni_diag_id id, ozni_index file, uint32_t start, uint32_t end, const ozni_str *args,
                 uint16_t nargs) {
  if (s->quiet > 0) {
    return;
  }
  if (!ozni_diag_add(s->c, id, (ozni_span){file, start, end}, s->trail, args, nargs)) {
    s->c->oom = true;
    return;
  }
}

static void diag_once_at(sema *s, ozni_diag_id id, ozni_index file, uint32_t start, uint32_t end,
                         const ozni_str *args, uint16_t nargs) {
  for (ozni_index k = 0; k < ozni_table_count(s->c->diags); k++) {
    const ozni_diag *d = ozni_table_get(s->c->diags, k);
    bool same = d->id == id && d->span.file == file && d->span.start == start && d->span.end == end &&
                d->nargs == nargs;
    for (uint16_t a = 0; same && a < nargs; a++) {
      ozni_str shown = ozni_diag_arg(s->c, d, a);
      same = shown.len == args[a].len && memcmp(shown.p, args[a].p, shown.len) == 0;
    }
    if (same) {
      return;
    }
  }
  diag(s, id, file, start, end, args, nargs);
}

static bool printing(const sema *s) {
  return s->steps && s->out != nullptr && s->quiet == 0 && s->make_depth == 0;
}

static void limit_diag_at(sema *s, ozni_diag_id id, ozni_index file, uint32_t start, uint32_t end, uint64_t limit) {
  char num[24], rev[24];
  size_t len = 0;
  do {
    rev[len++] = (char)('0' + limit % 10);
    limit /= 10;
  } while (limit != 0);
  for (size_t k = 0; k < len; k++) {
    num[k] = rev[len - 1 - k];
  }
  ozni_str arg = {num, (uint32_t)len};
  if (!ozni_diag_add(s->c, id, (ozni_span){file, start, end}, s->trail, &arg, 1)) {
    s->c->oom = true;
  }
  s->c->limit_hit = true;
}

static void limit_diag(sema *s, ozni_diag_id id, ozni_index file, const ozni_node *n, uint64_t limit) {
  limit_diag_at(s, id, file, n->span.start, n->span.end, limit);
}

static bool tick(sema *s, ozni_index file, const ozni_node *n) {
  if (s->c->limit_hit || s->c->oom) {
    return false;
  }
  if (file >= s->c->nuser) {
    return true;
  }
  if (++s->c->steps_used > s->c->lim.steps) {
    limit_diag(s, OZNI_D_MAC_fuelExhausted, file, n, s->c->lim.steps);
    return false;
  }
  return true;
}

static bool enter(sema *s, ozni_index file, const ozni_node *n) {
  if (++s->depth > s->c->lim.depth && file < s->c->nuser) {
    limit_diag(s, OZNI_D_MAC_depthExceeded, file, n, s->c->lim.depth);
    return false;
  }
  return !s->c->limit_hit;
}

static void diag_node(sema *s, ozni_diag_id id, ozni_index file, const ozni_node *n, const ozni_str *args,
                      uint16_t nargs) {
  diag(s, id, file, n->span.start, n->span.end, args, nargs);
}

/* Rationals and intervals */

static bool rat_parse(const char *p, size_t n, ozni_rat *out) {
  int64_t num = 0, den = 1;
  size_t i = 0;
  bool frac = false, slash = false;
  int64_t part2 = 0;
  for (; i < n; i++) {
    char ch = p[i];
    if (ch == '.') {
      frac = true;
      continue;
    }
    if (ch == '/') {
      slash = true;
      continue;
    }
    if (ch < '0' || ch > '9') {
      return false;
    }
    int64_t dgt = ch - '0';
    if (slash) {
      if (part2 > (INT64_MAX - dgt) / 10) {
        return false;
      }
      part2 = part2 * 10 + dgt;
    } else {
      if (num > (INT64_MAX - dgt) / 10) {
        return false;
      }
      num = num * 10 + dgt;
      if (frac) {
        if (den > INT64_MAX / 10) {
          return false;
        }
        den *= 10;
      }
    }
  }
  if (slash) {
    den = part2;
  }
  return ozni_rat_make(num, den, out) == OZNI_OK;
}

static bool ival_parse(const char *p, size_t n, ozni_ival *out) {
  for (size_t i = 0; i + 1 < n; i++) {
    if (p[i] == '.' && p[i + 1] == '.') {
      return rat_parse(p, i, &out->lo) && rat_parse(p + i + 2, n - i - 2, &out->hi);
    }
  }
  if (!rat_parse(p, n, &out->lo)) {
    return false;
  }
  out->hi = out->lo;
  return true;
}

static bool ival_mul(ozni_ival a, ozni_ival b, ozni_ival *out) {
  ozni_rat c[4];
  if (ozni_rat_mul(a.lo, b.lo, &c[0]) != OZNI_OK || ozni_rat_mul(a.lo, b.hi, &c[1]) != OZNI_OK ||
      ozni_rat_mul(a.hi, b.lo, &c[2]) != OZNI_OK || ozni_rat_mul(a.hi, b.hi, &c[3]) != OZNI_OK) {
    return false;
  }
  ozni_rat lo = c[0], hi = c[0];
  for (int k = 1; k < 4; k++) {
    if (ozni_rat_cmp(c[k], lo) < 0) {
      lo = c[k];
    }
    if (ozni_rat_cmp(c[k], hi) > 0) {
      hi = c[k];
    }
  }
  *out = (ozni_ival){lo, hi};
  return true;
}

static bool ival_divide(ozni_ival a, ozni_ival b, ozni_ival *out) {
  if (ozni_rat_cmp(b.lo, ozni_rat_int(0)) <= 0 || ozni_rat_cmp(b.hi, ozni_rat_int(0)) <= 0) {
    return false;
  }
  ozni_ival inv;
  if (ozni_rat_div(ozni_rat_int(1), b.hi, &inv.lo) != OZNI_OK ||
      ozni_rat_div(ozni_rat_int(1), b.lo, &inv.hi) != OZNI_OK) {
    return false;
  }
  return ival_mul(a, inv, out);
}

static bool dims_equal(ozni_dimvec a, ozni_dimvec b) { return memcmp(a.e, b.e, sizeof a.e) == 0; }

static ozni_dimvec dims_combine(ozni_dimvec a, ozni_dimvec b, int sign) {
  ozni_dimvec r;
  for (int k = 0; k < OZNI_MAX_DIMS; k++) {
    r.e[k] = (int8_t)(a.e[k] + sign * b.e[k]);
  }
  return r;
}

static int dim_index(const sema *s, ozni_index name) {
  for (ozni_index k = 0; k < ozni_table_count(s->dims); k++) {
    if (*(const ozni_index *)ozni_table_get(s->dims, k) == name) {
      return (int)k;
    }
  }
  return -1;
}

static int dim_named(sema *s, const char *z) { return dim_index(s, intern(s, z, strlen(z))); }

/* Rendering */

static void put_rat(ozni_buf *b, ozni_rat r) {
  if (r.num < 0) {
    ozni_buf_puts(b, "-");
  }
  uint64_t num = r.num < 0 ? (uint64_t)0 - (uint64_t)r.num : (uint64_t)r.num;
  uint64_t den = (uint64_t)r.den;
  if (den == 1) {
    ozni_buf_putu(b, num);
    return;
  }
  uint64_t d = den;
  int twos = 0, fives = 0;
  while (d % 2 == 0) {
    d /= 2;
    twos++;
  }
  while (d % 5 == 0) {
    d /= 5;
    fives++;
  }
  int k = twos > fives ? twos : fives;
  if (d == 1 && k <= 18) {
    uint64_t scale = 1;
    for (int i = 0; i < k; i++) {
      scale *= 10;
    }
    ozni_u128 scaled = ozni_u128_mul64(num, scale / den);
    if (scaled.hi == 0) {
      uint64_t whole = scaled.lo / scale, frac = scaled.lo % scale;
      ozni_buf_putu(b, whole);
      if (frac != 0) {
        char digits[24];
        int n = 0;
        for (uint64_t sc = scale / 10; sc > 0; sc /= 10) {
          digits[n++] = (char)('0' + (frac / sc) % 10);
        }
        while (n > 0 && digits[n - 1] == '0') {
          n--;
        }
        ozni_buf_puts(b, ".");
        ozni_buf_put(b, digits, (size_t)n);
      }
      return;
    }
  }
  ozni_buf_putu(b, num);
  ozni_buf_puts(b, "/");
  ozni_buf_putu(b, den);
}

static void put_dims(sema *s, ozni_buf *b, ozni_dimvec d) {
  bool first = true;
  for (int pass = 0; pass < 2; pass++) {
    for (int k = 0; k < OZNI_MAX_DIMS; k++) {
      int e = d.e[k];
      if ((pass == 0 && e <= 0) || (pass == 1 && e >= 0)) {
        continue;
      }
      ozni_buf_puts(b, pass == 1 ? "/" : first ? "" : "*");
      first = false;
      ozni_index unit = s->base_unit[k];
      ozni_str name = unit != 0 ? S(s, unit) : S(s, *(const ozni_index *)ozni_table_get(s->dims, (ozni_index)k));
      ozni_buf_put(b, name.p, name.len);
      int mag = e < 0 ? -e : e;
      if (mag > 1) {
        ozni_buf_putu(b, (uint64_t)mag);
      }
    }
  }
}

static bool dimensionless(ozni_dimvec d) {
  for (int k = 0; k < OZNI_MAX_DIMS; k++) {
    if (d.e[k] != 0) {
      return false;
    }
  }
  return true;
}

static void put_qty(sema *s, ozni_buf *b, ozni_qty q);

static void put_temp(sema *s, ozni_buf *b, ozni_rat temp) {
  ozni_qty q = {.v = {temp, temp}, .known = true};
  int dim = dim_index(s, named(s, LANG(Temperature)));
  if (dim >= 0) {
    q.d.e[dim] = 1;
  }
  put_qty(s, b, q);
}

static void put_qty(sema *s, ozni_buf *b, ozni_qty q) {
  put_rat(b, q.v.lo);
  if (ozni_rat_cmp(q.v.lo, q.v.hi) != 0) {
    ozni_buf_puts(b, "..");
    put_rat(b, q.v.hi);
  }
  if (!dimensionless(q.d)) {
    ozni_buf_puts(b, " ");
    put_dims(s, b, q.d);
  }
}

static ozni_index dim_name_text(sema *s, ozni_dimvec d) {
  if (dimensionless(d)) {
    return intern(s, "Dimensionless", 13);
  }
  char buf[128];
  size_t n = 0;
  bool first = true;
  for (int pass = 0; pass < 2; pass++) {
    for (int k = 0; k < OZNI_MAX_DIMS; k++) {
      int e = d.e[k];
      if ((pass == 0 && e <= 0) || (pass == 1 && e >= 0)) {
        continue;
      }
      const char *sep = pass == 1 ? "/" : first ? "" : "*";
      first = false;
      ozni_str name = S(s, *(const ozni_index *)ozni_table_get(s->dims, (ozni_index)k));
      if (n + strlen(sep) + name.len + 4 >= sizeof buf) {
        break;
      }
      ozni_copy(buf + n, sep, strlen(sep));
      n += strlen(sep);
      ozni_copy(buf + n, name.p, name.len);
      n += name.len;
    }
  }
  return intern(s, buf, n);
}

/* Units */

static unit_info *unit_for(sema *s, ozni_index mod, ozni_index def) {
  for (ozni_index k = 0; k < ozni_table_count(s->units); k++) {
    unit_info *u = ozni_table_at(s->units, k);
    if (u->mod == mod && u->def == def) {
      return u;
    }
  }
  return nullptr;
}

static bool unit_resolve(sema *s, unit_info *u);

static bool unit_lookup(sema *s, ozni_index mod, ozni_index name, unit_info **out) {
  ozni_index m, d;
  if (!ozni_project_find(s->pr, mod, name, &m, &d)) {
    return false;
  }
  unit_info *u = unit_for(s, m, d);
  if (u == nullptr) {
    return false;
  }
  *out = u;
  return true;
}

static bool unit_path(sema *s, ozni_index mod, ozni_str path, ozni_ival *f, ozni_dimvec *d, ozni_str *bad) {
  *f = (ozni_ival){ozni_rat_int(1), ozni_rat_int(1)};
  memset(d, 0, sizeof *d);
  if (str_is(path, "%")) {
    ozni_rat pct;
    if (ozni_rat_make(1, 100, &pct) != OZNI_OK) {
      return false;
    }
    *f = (ozni_ival){pct, pct};
    return true;
  }
  size_t start = 0;
  int sign = 1;
  for (size_t i = 0; i <= path.len; i++) {
    if (i < path.len && path.p[i] != '/') {
      continue;
    }
    ozni_index name = intern(s, path.p + start, i - start);
    unit_info *u = nullptr;
    if (!unit_lookup(s, mod, name, &u)) {
      *bad = (ozni_str){path.p + start, (uint32_t)(i - start)};
      return false;
    }
    if (!unit_resolve(s, u)) {
      return false;
    }
    for (ozni_index c = nd(s, u->file, u->node)->first; c != 0; c = nd(s, u->file, c)->next) {
      if (nd(s, u->file, c)->kind == OZNI_N_Annotation && str_is(S(s, nd(s, u->file, c)->text), "deprecated")) {
        s->deprecated_unit = u->name;
      }
    }
    ozni_ival nf;
    if (!(sign > 0 ? ival_mul(*f, u->f, &nf) : ival_divide(*f, u->f, &nf))) {
      return false;
    }
    *f = nf;
    *d = dims_combine(*d, u->d, sign);
    sign = -1;
    start = i + 1;
  }
  return true;
}

static bool qty_of(sema *s, ozni_index mod, ozni_index file, ozni_index node, ozni_qty *out, bool report) {
  const ozni_node *n = nd(s, file, node);
  *out = (ozni_qty){0};
  bool first = true;
  for (ozni_index c = n->first; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *part = nd(s, file, c);
    if (part->kind != OZNI_N_QtyPart) {
      continue;
    }
    ozni_str amount = S(s, part->text), unit = S(s, part->text2);
    ozni_ival a, f;
    ozni_dimvec d;
    ozni_str bad = {"", 0};
    if (!ival_parse(amount.p, amount.len, &a)) {
      return false;
    }
    s->deprecated_unit = 0;
    if (!unit_path(s, mod, unit, &f, &d, &bad)) {
      if (report && bad.len > 0) {
        diag_node(s, OZNI_D_NAM_unknownUnit, file, n, &bad, 1);
      }
      return false;
    }
    if (report && s->deprecated_unit != 0 && file < s->c->nuser) {
      ozni_str arg = S(s, s->deprecated_unit);
      diag_node(s, OZNI_D_PKG_deprecated, file, n, &arg, 1);
    }
    ozni_ival v;
    if (!ival_mul(a, f, &v)) {
      return false;
    }
    if (first) {
      out->v = v;
      out->d = d;
      first = false;
    } else if (!dims_equal(out->d, d)) {
      if (report) {
        ozni_str args[2] = {S(s, dim_name_text(s, out->d)), S(s, dim_name_text(s, d))};
        diag_node(s, OZNI_D_TYP_dimension, file, n, args, 2);
      }
      return false;
    } else {
      ozni_ival sum;
      if (ozni_ival_add(out->v, v, &sum) != OZNI_OK) {
        return false;
      }
      out->v = sum;
    }
  }
  out->known = !first;
  return out->known;
}

static unit_info *stack_unit(sema *s, uint32_t k) { return ozni_table_at(s->units, s->unit_stack[k]); }

static void report_cycle(sema *s, uint32_t from) {
  uint32_t n = s->unit_depth;
  uint32_t best = from;
  for (uint32_t k = from; k < n; k++) {
    unit_info *a = stack_unit(s, k), *b = stack_unit(s, best);
    if (a->file < b->file ||
        (a->file == b->file && nd(s, a->file, a->node)->span.start < nd(s, b->file, b->node)->span.start)) {
      best = k;
    }
  }
  uint32_t len = n - from;
  ozni_str args[32];
  uint16_t nargs = 0;
  for (uint32_t k = 0; k <= len && nargs < 32; k++) {
    args[nargs++] = S(s, stack_unit(s, from + (best - from + k) % len)->name);
  }
  unit_info *at = stack_unit(s, best);
  diag_node(s, OZNI_D_TYP_unitCycle, at->file, nd(s, at->file, at->node), args, nargs);
  for (uint32_t k = from; k < n; k++) {
    stack_unit(s, k)->ok = false;
    stack_unit(s, k)->state = 2;
  }
}

static bool unit_resolve(sema *s, unit_info *u) {
  if (u->state == 2) {
    return u->ok;
  }
  ozni_index self = 0;
  for (ozni_index k = 0; k < ozni_table_count(s->units); k++) {
    if (ozni_table_at(s->units, k) == u) {
      self = k;
    }
  }
  if (u->state == 1) {
    for (uint32_t k = 0; k < s->unit_depth; k++) {
      if (s->unit_stack[k] == self) {
        report_cycle(s, k);
        break;
      }
    }
    return false;
  }
  if (s->unit_depth >= 256) {
    return false;
  }
  u->state = 1;
  s->unit_stack[s->unit_depth++] = self;
  const ozni_node *n = nd(s, u->file, u->node);
  int dim = -1;
  ozni_index valnode = 0;
  for (ozni_index c = n->first; c != 0; c = nd(s, u->file, c)->next) {
    const ozni_node *cn = nd(s, u->file, c);
    if (cn->kind == OZNI_N_TypeRef) {
      dim = dim_index(s, cn->text);
    } else if (cn->kind == OZNI_N_Base || cn->kind == OZNI_N_Quantity) {
      valnode = c;
    }
  }
  bool ok = false;
  if (valnode != 0 && nd(s, u->file, valnode)->kind == OZNI_N_Base && dim >= 0) {
    u->base = true;
    memset(&u->d, 0, sizeof u->d);
    u->d.e[dim] = 1;
    u->f = (ozni_ival){ozni_rat_int(1), ozni_rat_int(1)};
    ok = true;
  } else if (valnode != 0 && nd(s, u->file, valnode)->kind == OZNI_N_Quantity) {
    ozni_qty q;
    if (qty_of(s, u->mod, u->file, valnode, &q, false)) {
      u->d = q.d;
      if (dim >= 0) {
        memset(&u->d, 0, sizeof u->d);
        u->d.e[dim] = 1;
      }
      if (!dims_equal(q.d, u->d)) {
        ozni_str args[2] = {S(s, dim_name_text(s, q.d)), S(s, dim_name_text(s, u->d))};
        diag_node(s, OZNI_D_TYP_dimension, u->file, nd(s, u->file, valnode), args, 2);
      }
      u->f = q.v;
      ok = true;
    }
  }
  s->unit_depth--;
  if (u->state != 2) {
    u->state = 2;
    u->ok = ok;
  }
  return u->ok;
}

static void build_units(sema *s) {
  ozni_index nm = ozni_table_count(s->pr->modules);
  for (int pass = 0; pass < 2; pass++) {
    for (ozni_index mi = 0; mi < nm; mi++) {
      const ozni_module *m = mod_at(s, mi);
      if (m->is_std != (pass == 0)) {
        continue;
      }
      for (ozni_index d = 0; d < ozni_table_count(m->defs); d++) {
        const ozni_def *e = ozni_table_get(m->defs, d);
        const ozni_node *n = nd(s, m->file, e->node);
        if (n->kind == OZNI_N_Name && ozni_table_count(s->dims) < OZNI_MAX_DIMS && dim_index(s, e->name) < 0) {
          if (!ozni_table_push(s->dims, &e->name, nullptr)) {
            s->c->oom = true;
          }
        } else if (n->kind == OZNI_N_Unit) {
          unit_info u = {e->name, mi, d, m->file, e->node, 0, false, false, {{0}}, {{0, 1}, {0, 1}}};
          if (!ozni_table_push(s->units, &u, nullptr)) {
            s->c->oom = true;
          }
        }
      }
    }
  }
  for (ozni_index k = 0; k < ozni_table_count(s->units); k++) {
    unit_info *u = ozni_table_at(s->units, k);
    unit_resolve(s, u);
    if (!u->base || !u->ok) {
      continue;
    }
    int dim = -1;
    for (int j = 0; j < OZNI_MAX_DIMS; j++) {
      if (u->d.e[j] == 1) {
        dim = j;
      }
    }
    if (dim < 0) {
      continue;
    }
    if (s->base_unit[dim] == 0) {
      s->base_unit[dim] = u->name;
    } else {
      ozni_str args[3] = {S(s, u->name), S(s, *(const ozni_index *)ozni_table_get(s->dims, (ozni_index)dim)),
                          S(s, s->base_unit[dim])};
      diag_node(s, OZNI_D_TYP_baseUnitChanged, u->file, nd(s, u->file, u->node), args, 3);
    }
  }
}

/* Definitions and foods */

static bool find_def(sema *s, ozni_index name, ozni_index *file, ozni_index *node) {
  ozni_index m, d;
  if (!ozni_project_find(s->pr, s->mod, name, &m, &d)) {
    return false;
  }
  *file = mod_at(s, m)->file;
  *node = def_at(s, m, d)->node;
  return true;
}

static ozni_index mod_at_node(const sema *s, ozni_index file, ozni_index at) {
  ozni_index found = NONE, first = NONE;
  uint32_t width = UINT32_MAX;
  const ozni_node *n = at != 0 ? nd(s, file, at) : nullptr;
  for (ozni_index mi = 0; mi < ozni_table_count(s->pr->modules); mi++) {
    const ozni_module *m = mod_at(s, mi);
    if (m->file != file) {
      continue;
    }
    first = first == NONE ? mi : first;
    const ozni_node *r = nd(s, file, m->root);
    if (n != nullptr && r->span.start <= n->span.start && n->span.end <= r->span.end &&
        r->span.end - r->span.start < width) {
      found = mi;
      width = r->span.end - r->span.start;
    }
  }
  if (found != NONE) {
    return found;
  }
  return mod_at(s, s->mod)->file == file || first == NONE ? s->mod : first;
}

static ozni_index mod_of_file(const sema *s, ozni_index file) { return mod_at_node(s, file, 0); }

static bool lookup_local(const sema *s, ozni_index name, value *out);

static ozni_index callee_name(sema *s, ozni_index file, ozni_index callee) {
  const ozni_node *n = nd(s, file, callee);
  if (n->kind == OZNI_N_Name) {
    return n->text;
  }
  const ozni_node *base = n->kind == OZNI_N_Member && n->first != 0 ? nd(s, file, n->first) : nullptr;
  value local;
  if (base == nullptr || base->kind != OZNI_N_Name || lookup_local(s, base->text, &local)) {
    return 0;
  }
  ozni_str q = S(s, base->text), m = S(s, n->text);
  char buf[128];
  if (q.len + m.len + 1 > sizeof buf) {
    return 0;
  }
  ozni_copy(buf, q.p, q.len);
  buf[q.len] = '.';
  ozni_copy(buf + q.len + 1, m.p, m.len);
  return intern(s, buf, q.len + 1 + m.len);
}

static bool find_from(sema *s, ozni_index from_file, ozni_index name, ozni_index *file, ozni_index *node) {
  ozni_index saved = s->mod;
  s->mod = mod_of_file(s, from_file);
  bool found = find_def(s, name, file, node);
  for (ozni_index mi = 0; !found && mi < ozni_table_count(s->pr->modules); mi++) {
    if (mi != s->mod && mod_at(s, mi)->file == from_file) {
      s->mod = mi;
      found = find_def(s, name, file, node);
    }
  }
  s->mod = saved;
  return found;
}

static bool defined_anywhere(sema *s, ozni_index name) {
  ozni_index saved = s->mod, file, node;
  bool found = false;
  for (ozni_index mi = 0; !found && mi < ozni_table_count(s->pr->modules); mi++) {
    s->mod = mi;
    found = find_def(s, name, &file, &node);
  }
  s->mod = saved;
  return found;
}

static ozni_index field_first(const sema *s, ozni_index file, ozni_index decl, const char *name) {
  for (ozni_index c = nd(s, file, decl)->first; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *cn = nd(s, file, c);
    if (cn->kind == OZNI_N_Field && str_is(S(s, cn->text), name)) {
      return c;
    }
  }
  return 0;
}

static bool field_on(const sema *s, ozni_index file, ozni_index decl, const char *name) {
  ozni_index f = field_first(s, file, decl, name);
  ozni_index v = f != 0 ? nd(s, file, f)->first : 0;
  return v != 0 && !(nd(s, file, v)->kind == OZNI_N_Bool && str_is(S(s, nd(s, file, v)->text), "false"));
}

static ozni_index section_field(const sema *s, ozni_index file, ozni_index decl, const char *section,
                                const char *name) {
  for (ozni_index c = nd(s, file, decl)->first; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *cn = nd(s, file, c);
    if (cn->kind == OZNI_N_Section && str_is(S(s, cn->text), section)) {
      return field_first(s, file, c, name);
    }
  }
  return 0;
}

static food *food_new(sema *s, ozni_index type) {
  food *f = ozni_arena_alloc(s->c->arena, sizeof *f);
  if (f == nullptr) {
    s->c->oom = true;
    return nullptr;
  }
  f->type = type;
  ozni_index file, node;
  if (!find_def(s, type, &file, &node) || nd(s, file, node)->kind != OZNI_N_Ingredient) {
    f->file = NONE;
    return f;
  }
  f->type = nd(s, file, node)->text;
  f->file = file;
  f->node = node;
  ozni_index axes = field_first(s, file, node, "axes");
  uint32_t count = 0;
  for (ozni_index v = axes != 0 ? nd(s, file, axes)->first : 0; v != 0; v = nd(s, file, v)->next) {
    count += nd(s, file, v)->kind == OZNI_N_Name;
  }
  f->axes = ozni_arena_alloc(s->c->arena, (count + 1) * sizeof *f->axes);
  if (f->axes == nullptr) {
    s->c->oom = true;
    return f;
  }
  ozni_index initial = field_first(s, file, node, "initial");
  ozni_index init_rec = initial != 0 ? nd(s, file, initial)->first : 0;
  for (ozni_index v = axes != 0 ? nd(s, file, axes)->first : 0; v != 0; v = nd(s, file, v)->next) {
    const ozni_node *an = nd(s, file, v);
    if (an->kind != OZNI_N_Name) {
      continue;
    }
    ozni_index afile, anode;
    axis_state *st = &f->axes[f->naxes];
    *st = (axis_state){.axis = an->text, .file = NONE, .kind = AX_TAGGED};
    if (!find_from(s, file, an->text, &afile, &anode) || nd(s, afile, anode)->kind != OZNI_N_Axis) {
      continue;
    }
    st->file = afile;
    st->node = anode;
    ozni_str kind = S(s, nd(s, afile, anode)->text2);
    st->kind = str_is(kind, "ordered") ? AX_ORDERED : str_is(kind, "set") ? AX_SET : AX_TAGGED;
    if (st->kind == AX_SET) {
      st->set = ozni_table_new(s->c->arena, sizeof(set_item));
    } else {
      for (ozni_index val = nd(s, afile, anode)->first; val != 0; val = nd(s, afile, val)->next) {
        if (nd(s, afile, val)->kind == OZNI_N_Value) {
          st->value = nd(s, afile, val)->text;
          break;
        }
      }
    }
    if (init_rec != 0 && nd(s, file, init_rec)->kind == OZNI_N_Record) {
      for (ozni_index e = nd(s, file, init_rec)->first; e != 0; e = nd(s, file, e)->next) {
        const ozni_node *en = nd(s, file, e);
        if (en->text == an->text && en->first != 0 && nd(s, file, en->first)->kind == OZNI_N_Name) {
          st->value = nd(s, file, en->first)->text;
        }
      }
    }
    f->naxes++;
  }
  return f;
}

static food *food_copy(sema *s, const food *src) {
  food *f = ozni_arena_alloc(s->c->arena, sizeof *f);
  if (f == nullptr) {
    s->c->oom = true;
    return nullptr;
  }
  *f = *src;
  f->consumed = false;
  f->mentioned = false;
  f->portion = false;
  f->divided = false;
  f->label = 0;
  f->irn = 0;
  f->irpart = 0;
  f->irdiv = 0;
  f->in_label = 0;
  f->axes = ozni_arena_alloc(s->c->arena, (src->naxes + 1) * sizeof *f->axes);
  if (f->axes == nullptr) {
    s->c->oom = true;
    f->naxes = 0;
    return f;
  }
  for (uint32_t k = 0; k < src->naxes; k++) {
    f->axes[k] = src->axes[k];
    if (src->axes[k].set != nullptr) {
      f->axes[k].set = ozni_table_new(s->c->arena, sizeof(set_item));
      for (ozni_index i = 0; f->axes[k].set != nullptr && i < ozni_table_count(src->axes[k].set); i++) {
        if (!ozni_table_push(f->axes[k].set, ozni_table_get(src->axes[k].set, i), nullptr)) {
          s->c->oom = true;
        }
      }
    }
  }
  if (src->comps != nullptr) {
    f->comps = ozni_table_new(s->c->arena, sizeof(food *));
    for (ozni_index i = 0; f->comps != nullptr && i < ozni_table_count(src->comps); i++) {
      food *c = food_copy(s, *(food *const *)ozni_table_get(src->comps, i));
      if (c == nullptr || !ozni_table_push(f->comps, &c, nullptr)) {
        s->c->oom = true;
      }
    }
  }
  return f;
}

static bool composite(const food *f) { return f->comps != nullptr; }

static uint32_t leaves(const food *f) { return composite(f) ? ozni_table_count(f->comps) : 1; }

static const food *leaf(const food *f, uint32_t i) {
  return composite(f) ? *(food *const *)ozni_table_get(f->comps, i) : f;
}

static food *leaf_of(food *f, uint32_t i) { return composite(f) ? *(food *const *)ozni_table_get(f->comps, i) : f; }

static ozni_index initial_value(const sema *s, const axis_state *st) {
  if (st->file == NONE) {
    return 0;
  }
  for (ozni_index val = nd(s, st->file, st->node)->first; val != 0; val = nd(s, st->file, val)->next) {
    if (nd(s, st->file, val)->kind == OZNI_N_Value) {
      return nd(s, st->file, val)->text;
    }
  }
  return 0;
}

static void put_food_type(sema *s, ozni_buf *b, const food *f) {
  ozni_str t = S(s, f->type);
  ozni_buf_put(b, t.p, t.len);
  bool open = false;
  ozni_index base_init = 0;
  ozni_index init_rec = 0;
  if (f->file != NONE) {
    ozni_index initial = field_first(s, f->file, f->node, "initial");
    init_rec = initial != 0 ? nd(s, f->file, initial)->first : 0;
  }
  if (f->part != 0) {
    ozni_buf_puts(b, "<");
    ozni_str p = S(s, f->part);
    ozni_buf_put(b, p.p, p.len);
    open = true;
  }
  for (uint32_t k = 0; k < f->naxes; k++) {
    const axis_state *st = &f->axes[k];
    ozni_str axis = S(s, st->axis);
    if (st->kind == AX_SET) {
      for (ozni_index i = 0; st->set != nullptr && i < ozni_table_count(st->set); i++) {
        const set_item *it = ozni_table_get(st->set, i);
        ozni_buf_puts(b, open ? ", " : "<");
        open = true;
        ozni_buf_put(b, axis.p, axis.len);
        ozni_buf_puts(b, " has ");
        ozni_str name = S(s, it->item);
        ozni_buf_put(b, name.p, name.len);
        if (it->args != 0) {
          ozni_str a = S(s, it->args);
          ozni_buf_put(b, a.p, a.len);
        }
      }
      continue;
    }
    base_init = initial_value(s, st);
    if (init_rec != 0 && nd(s, f->file, init_rec)->kind == OZNI_N_Record) {
      for (ozni_index e = nd(s, f->file, init_rec)->first; e != 0; e = nd(s, f->file, e)->next) {
        const ozni_node *en = nd(s, f->file, e);
        if (en->text == st->axis && en->first != 0) {
          base_init = nd(s, f->file, en->first)->text;
        }
      }
    }
    if (st->value == base_init && st->args == 0) {
      continue;
    }
    ozni_buf_puts(b, open ? ", " : "<");
    open = true;
    ozni_buf_put(b, axis.p, axis.len);
    ozni_buf_puts(b, ": ");
    ozni_str v = S(s, st->value);
    ozni_buf_put(b, v.p, v.len);
    if (st->args != 0) {
      ozni_str a = S(s, st->args);
      ozni_buf_put(b, a.p, a.len);
    }
  }
  ozni_index shown[64];
  uint32_t nshown = 0;
  for (ozni_index i = 0; f->comps != nullptr && i < ozni_table_count(f->comps); i++) {
    ozni_buf cb = {.a = s->c->allocator};
    put_food_type(s, &cb, *(food *const *)ozni_table_get(f->comps, i));
    ozni_index text = cb.failed ? 0 : intern(s, cb.p, cb.len);
    ozni_buf_discard(&cb);
    if (text == 0) {
      s->c->oom = true;
      continue;
    }
    bool seen = false;
    for (uint32_t k = 0; k < nshown; k++) {
      seen = seen || shown[k] == text;
    }
    if (seen) {
      continue;
    }
    if (nshown < 64) {
      shown[nshown++] = text;
    }
    ozni_buf_puts(b, open ? ", contains " : "<contains ");
    open = true;
    ozni_str ct = S(s, text);
    ozni_buf_put(b, ct.p, ct.len);
  }
  if (open) {
    ozni_buf_puts(b, ">");
  }
}

static void put_value(sema *s, ozni_buf *b, const value *v) {
  if (v->ref != 0) {
    ozni_str r = S(s, v->ref);
    ozni_buf_put(b, r.p, r.len);
  } else if (v->kind == V_QTY && v->q.known) {
    put_qty(s, b, v->q);
  } else if (v->kind == V_ENUM || v->kind == V_STR) {
    ozni_str n = S(s, v->name);
    ozni_buf_put(b, n.p, n.len);
  } else if (v->kind == V_LIST) {
    ozni_buf_puts(b, "[");
    for (ozni_index i = 0; v->items != nullptr && i < ozni_table_count(v->items); i++) {
      ozni_buf_puts(b, i == 0 ? "" : ", ");
      put_value(s, b, ozni_table_get(v->items, i));
    }
    ozni_buf_puts(b, "]");
  } else if (v->unstated) {
    ozni_buf_puts(b, "[unstated]");
  } else {
    ozni_buf_puts(b, "?");
  }
}

static void put_food_line(sema *s, ozni_buf *b, const food *f) {
  put_food_type(s, b, f);
  if (f->vague) {
    ozni_buf_puts(b, " [any amount]");
  } else if (f->unstated) {
    ozni_buf_puts(b, " [unstated]");
  } else if (f->amount.known) {
    ozni_buf_puts(b, " ");
    put_qty(s, b, f->amount);
  }
  ozni_index n = f->derived != nullptr ? ozni_table_count(f->derived) : 0;
  ozni_index order[32];
  for (ozni_index k = 0; k < n && k < 32; k++) {
    order[k] = *(const ozni_index *)ozni_table_get(f->derived, k);
    ozni_index j = k;
    while (j > 0) {
      ozni_str x = S(s, order[j - 1]), y = S(s, order[j]);
      size_t m = x.len < y.len ? x.len : y.len;
      int r = memcmp(x.p, y.p, m);
      if (r < 0 || (r == 0 && x.len <= y.len)) {
        break;
      }
      ozni_index tmp = order[j - 1];
      order[j - 1] = order[j];
      order[j] = tmp;
      j--;
    }
  }
  for (ozni_index k = 0; k < n && k < 32; k++) {
    ozni_buf_puts(b, k == 0 ? " with " : ", ");
    ozni_str tr = S(s, order[k]);
    ozni_buf_put(b, tr.p, tr.len);
  }
}

/* Parts */

static bool decl_has_trait(sema *s, ozni_index file, ozni_index decl, ozni_index name, uint32_t depth);

static ozni_index child_section(const sema *s, ozni_index file, ozni_index node, const char *name) {
  for (ozni_index c = nd(s, file, node)->first; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *cn = nd(s, file, c);
    if (cn->kind == OZNI_N_Section && str_is(S(s, cn->text), name)) {
      return c;
    }
  }
  return 0;
}

static bool is_part_node(const ozni_node *n) { return n->kind == OZNI_N_Marker || n->kind == OZNI_N_Section; }

static bool part_lookup(sema *s, ozni_index file, ozni_index decl, ozni_index name, ozni_index *pfile,
                        ozni_index *pnode, uint32_t depth) {
  if (depth > 32) {
    return false;
  }
  ozni_index ps = child_section(s, file, decl, "parts");
  for (ozni_index p = ps != 0 ? nd(s, file, ps)->first : 0; p != 0; p = nd(s, file, p)->next) {
    if (is_part_node(nd(s, file, p)) && nd(s, file, p)->text == name) {
      *pfile = file;
      *pnode = p;
      return true;
    }
  }
  for (ozni_index c = nd(s, file, decl)->first; c != 0; c = nd(s, file, c)->next) {
    ozni_index tf, tn;
    if (nd(s, file, c)->kind == OZNI_N_TypeRef && find_from(s, file, nd(s, file, c)->text, &tf, &tn) &&
        nd(s, tf, tn)->kind == OZNI_N_Trait && part_lookup(s, tf, tn, name, pfile, pnode, depth + 1)) {
      return true;
    }
  }
  return false;
}

static uint32_t collect_parts(sema *s, ozni_index file, ozni_index decl, ozni_index *files, ozni_index *nodes,
                              uint32_t n, uint32_t cap, uint32_t depth) {
  if (depth > 32) {
    return n;
  }
  ozni_index ps = child_section(s, file, decl, "parts");
  for (ozni_index p = ps != 0 ? nd(s, file, ps)->first : 0; p != 0 && n < cap; p = nd(s, file, p)->next) {
    if (is_part_node(nd(s, file, p))) {
      files[n] = file;
      nodes[n++] = p;
    }
  }
  for (ozni_index c = nd(s, file, decl)->first; c != 0; c = nd(s, file, c)->next) {
    ozni_index tf, tn;
    if (nd(s, file, c)->kind == OZNI_N_TypeRef && find_from(s, file, nd(s, file, c)->text, &tf, &tn) &&
        nd(s, tf, tn)->kind == OZNI_N_Trait) {
      n = collect_parts(s, tf, tn, files, nodes, n, cap, depth + 1);
    }
  }
  return n;
}

static bool part_is(sema *s, ozni_index ofile, ozni_index odecl, ozni_index pfile, ozni_index pnode, ozni_index name,
                    uint32_t depth) {
  if (depth > 32) {
    return false;
  }
  if (nd(s, pfile, pnode)->text == name) {
    return true;
  }
  ozni_index traits = field_first(s, pfile, pnode, "traits");
  for (ozni_index v = traits != 0 ? nd(s, pfile, traits)->first : 0; v != 0; v = nd(s, pfile, v)->next) {
    ozni_index tf, tn;
    if (nd(s, pfile, v)->text == name ||
        (find_from(s, pfile, nd(s, pfile, v)->text, &tf, &tn) && nd(s, tf, tn)->kind == OZNI_N_Trait &&
         decl_has_trait(s, tf, tn, name, 0))) {
      return true;
    }
  }
  ozni_index ext = field_first(s, pfile, pnode, "extends");
  ozni_index ef, en;
  return ext != 0 && nd(s, pfile, ext)->first != 0 &&
         part_lookup(s, ofile, odecl, nd(s, pfile, nd(s, pfile, ext)->first)->text, &ef, &en, 0) &&
         part_is(s, ofile, odecl, ef, en, name, depth + 1);
}

/* Amounts */

static bool prop_at(sema *s, ozni_index file, ozni_index field, ozni_qty *out) {
  const ozni_node *v = field != 0 && nd(s, file, field)->first != 0 ? nd(s, file, nd(s, file, field)->first) : nullptr;
  if (v != nullptr && (v->kind == OZNI_N_Number || v->kind == OZNI_N_NumberRange)) {
    ozni_str digits = S(s, v->text);
    *out = (ozni_qty){0};
    out->known = ival_parse(digits.p, digits.len, &out->v);
    return out->known;
  }
  if (v == nullptr || v->kind != OZNI_N_Quantity) {
    return false;
  }
  return qty_of(s, mod_at_node(s, file, field), file, nd(s, file, field)->first, out, false);
}

static bool part_prop(sema *s, const cand *c, ozni_index pfile, ozni_index pnode, const char *key, ozni_qty *out,
                      uint32_t depth) {
  if (depth > 32) {
    return false;
  }
  ozni_index props = child_section(s, pfile, pnode, "props");
  if (props != 0 && prop_at(s, pfile, field_first(s, pfile, props, key), out)) {
    return true;
  }
  ozni_index ext = field_first(s, pfile, pnode, "extends");
  ozni_index ef, en;
  return ext != 0 && nd(s, pfile, ext)->first != 0 &&
         part_lookup(s, c->file, c->node, nd(s, pfile, nd(s, pfile, ext)->first)->text, &ef, &en, 0) &&
         part_prop(s, c, ef, en, key, out, depth + 1);
}

static bool decl_prop(sema *s, ozni_index file, ozni_index decl, const char *key, ozni_qty *out, uint32_t depth);

static bool contains_prop(sema *s, ozni_index file, ozni_index decl, const char *key, ozni_qty *out, uint32_t depth) {
  ozni_index field = field_first(s, file, decl, "contains");
  ozni_index rec = field != 0 ? nd(s, file, field)->first : 0;
  if (rec == 0 || nd(s, file, rec)->kind != OZNI_N_Record) {
    return false;
  }
  ozni_ival frac[16], val[16];
  uint32_t n = 0;
  ozni_dimvec d = {{0}};
  for (ozni_index e = nd(s, file, rec)->first; e != 0; e = nd(s, file, e)->next) {
    const ozni_node *en = nd(s, file, e);
    ozni_index cf, cn;
    ozni_qty fq, vq;
    if (n == 16 || en->first == 0 || !qty_of(s, mod_at_node(s, file, en->first), file, en->first, &fq, false) ||
        !dimensionless(fq.d) || !find_from(s, file, en->text, &cf, &cn) || nd(s, cf, cn)->kind != OZNI_N_Ingredient ||
        !decl_prop(s, cf, cn, key, &vq, depth + 1) || (n > 0 && !dims_equal(d, vq.d))) {
      return false;
    }
    d = vq.d;
    frac[n] = fq.v;
    val[n++] = vq.v;
  }
  ozni_rat lo_sum = ozni_rat_int(0), hi_sum = ozni_rat_int(0);
  for (uint32_t k = 0; k < n; k++) {
    if (ozni_rat_add(lo_sum, frac[k].lo, &lo_sum) != OZNI_OK || ozni_rat_add(hi_sum, frac[k].hi, &hi_sum) != OZNI_OK) {
      return false;
    }
  }
  if (n == 0 || ozni_rat_cmp(lo_sum, ozni_rat_int(1)) > 0 || ozni_rat_cmp(hi_sum, ozni_rat_int(1)) < 0) {
    return false;
  }
  ozni_rat bound[2];
  for (int side = 0; side < 2; side++) {
    ozni_rat w[16], rem;
    bool used[16] = {false};
    if (ozni_rat_sub(ozni_rat_int(1), lo_sum, &rem) != OZNI_OK) {
      return false;
    }
    for (uint32_t k = 0; k < n; k++) {
      w[k] = frac[k].lo;
    }
    for (uint32_t step = 0; step < n; step++) {
      uint32_t best = n;
      for (uint32_t k = 0; k < n; k++) {
        ozni_rat vk = side == 0 ? val[k].lo : val[k].hi;
        if (!used[k] && (best == n || (side == 0 ? ozni_rat_cmp(vk, val[best].lo) < 0
                                                 : ozni_rat_cmp(vk, val[best].hi) > 0))) {
          best = k;
        }
      }
      used[best] = true;
      ozni_rat room, add;
      if (ozni_rat_sub(frac[best].hi, frac[best].lo, &room) != OZNI_OK) {
        return false;
      }
      add = ozni_rat_cmp(room, rem) < 0 ? room : rem;
      if (ozni_rat_add(w[best], add, &w[best]) != OZNI_OK || ozni_rat_sub(rem, add, &rem) != OZNI_OK) {
        return false;
      }
    }
    bound[side] = ozni_rat_int(0);
    for (uint32_t k = 0; k < n; k++) {
      ozni_rat term;
      if (ozni_rat_mul(w[k], side == 0 ? val[k].lo : val[k].hi, &term) != OZNI_OK ||
          ozni_rat_add(bound[side], term, &bound[side]) != OZNI_OK) {
        return false;
      }
    }
  }
  *out = (ozni_qty){{bound[0], bound[1]}, d, true};
  return true;
}

static bool decl_prop(sema *s, ozni_index file, ozni_index decl, const char *key, ozni_qty *out, uint32_t depth) {
  if (depth > 8) {
    return false;
  }
  return prop_at(s, file, section_field(s, file, decl, "props", key), out) ||
         contains_prop(s, file, decl, key, out, depth);
}

static bool cand_prop(sema *s, const cand *c, const char *key, ozni_qty *out) {
  if (c->file == NONE) {
    return false;
  }
  return (c->pnode != 0 && part_prop(s, c, c->pfile, c->pnode, key, out, 0)) ||
         decl_prop(s, c->file, c->node, key, out, 0);
}

static cand self_cand(const food *f) { return (cand){f->type, f->file, f->node, f->part, f->pfile, f->pnode}; }

static bool food_prop(sema *s, const food *f, const char *key, ozni_qty *out) {
  if (f->ncands == 0) {
    cand c = self_cand(f);
    return cand_prop(s, &c, key, out);
  }
  for (uint32_t k = 0; k < f->ncands; k++) {
    ozni_qty q;
    if (!cand_prop(s, &f->cands[k], key, &q) || (k > 0 && !dims_equal(q.d, out->d))) {
      return false;
    }
    if (k == 0) {
      *out = q;
    } else {
      out->v.lo = ozni_rat_cmp(q.v.lo, out->v.lo) < 0 ? q.v.lo : out->v.lo;
      out->v.hi = ozni_rat_cmp(q.v.hi, out->v.hi) > 0 ? q.v.hi : out->v.hi;
    }
  }
  return true;
}

static bool to_mass(sema *s, const food *f, ozni_qty *out) {
  int mass = dim_named(s, LANG(Mass)), volume = dim_named(s, LANG(Volume)), count = dim_named(s, LANG(Count));
  if (!f->amount.known || mass < 0) {
    return false;
  }
  ozni_dimvec want = {{0}};
  want.e[mass] = 1;
  if (dims_equal(f->amount.d, want)) {
    *out = f->amount;
    return true;
  }
  const char *key = nullptr;
  if (volume >= 0 && f->amount.d.e[volume] == 1) {
    key = "density";
  } else if (count >= 0 && f->amount.d.e[count] == 1) {
    key = "unitWeight";
  }
  ozni_qty k;
  if (key == nullptr || !food_prop(s, f, key, &k)) {
    return false;
  }
  ozni_dimvec d = dims_combine(f->amount.d, k.d, 1);
  if (!dims_equal(d, want)) {
    return false;
  }
  ozni_ival v;
  if (!ival_mul(f->amount.v, k.v, &v)) {
    return false;
  }
  *out = (ozni_qty){v, want, true};
  return true;
}

static bool to_volume(sema *s, const food *f, ozni_qty *out) {
  int volume = dim_named(s, LANG(Volume));
  if (!f->amount.known || volume < 0) {
    return false;
  }
  ozni_dimvec want = {{0}};
  want.e[volume] = 1;
  if (dims_equal(f->amount.d, want)) {
    *out = f->amount;
    return true;
  }
  ozni_qty m, density;
  ozni_ival v;
  if (!to_mass(s, f, &m) || !food_prop(s, f, "density", &density) || !ival_divide(m.v, density.v, &v) ||
      !dims_equal(dims_combine(m.d, density.d, -1), want)) {
    return false;
  }
  *out = (ozni_qty){v, want, true};
  return true;
}

/* Steps */

static ozni_index step_ref(sema *s) {
  char buf[24];
  size_t n = 0;
  char rev[24];
  uint32_t v = s->step_no;
  do {
    rev[n++] = (char)('0' + v % 10);
    v /= 10;
  } while (v != 0);
  buf[0] = '%';
  for (size_t k = 0; k < n; k++) {
    buf[k + 1] = rev[n - 1 - k];
  }
  return intern(s, buf, n + 1);
}

static ozni_index record_step(sema *s, ozni_index action, const value *args, uint32_t nargs, const ozni_index *names,
                              const food *out, food *const *outs, uint32_t nouts) {
  s->step_no++;
  ozni_index ref = step_ref(s);
  if (printing(s)) {
    ozni_buf *b = s->out;
    ozni_buf_puts(b, "  ");
    ozni_str r = S(s, ref);
    ozni_buf_put(b, r.p, r.len);
    ozni_buf_puts(b, " = ");
    ozni_str a = S(s, action);
    ozni_buf_put(b, a.p, a.len);
    ozni_buf_puts(b, "(");
    for (uint32_t k = 0; k < nargs; k++) {
      ozni_buf_puts(b, k == 0 ? "" : ", ");
      if (names != nullptr && names[k] != 0) {
        ozni_str nm = S(s, names[k]);
        ozni_buf_put(b, nm.p, nm.len);
        ozni_buf_puts(b, ": ");
      }
      put_value(s, b, &args[k]);
    }
    ozni_buf_puts(b, ")");
    if (out != nullptr) {
      ozni_buf_puts(b, " : ");
      put_food_line(s, b, out);
    } else if (nouts > 0) {
      ozni_buf_puts(b, " : (");
      for (uint32_t k = 0; k < nouts; k++) {
        ozni_buf_puts(b, k == 0 ? "" : ", ");
        put_food_line(s, b, outs[k]);
      }
      ozni_buf_puts(b, ")");
    }
    ozni_buf_puts(b, "\n");
  }
  return ref;
}

/* IR */

static ozni_str src_text(const sema *s, ozni_index file, const ozni_node *n);
typedef struct value value;
static value eval_in(sema *s, ozni_index file, ozni_index node, const value *params, const ozni_index *pnames,
                     uint32_t np);

static bool ir_on(const sema *s) { return s->ir.nodes != nullptr; }

typedef struct ir_group {
  ozni_index irn;
  ozni_index key;
} ir_group;

static ozni_index ir_add(sema *s, ozni_ir_node node) {
  ozni_index at;
  if (node.kind != OZNI_IR_WAVE) {
    node.number = ++s->ir_count;
  }
  if (!ozni_table_push(s->ir.nodes, &node, &at)) {
    s->c->oom = true;
    return 0;
  }
  ir_group g = {at + 1, s->group_key};
  if (s->group_key != 0 && s->ir_groups != nullptr && (node.kind == OZNI_IR_OP || node.kind == OZNI_IR_CHOOSE) &&
      !ozni_table_push(s->ir_groups, &g, nullptr)) {
    s->c->oom = true;
  }
  return at + 1;
}

static ozni_index ir_text(sema *s, ozni_buf *b) {
  ozni_index id = 0;
  if (b->failed) {
    s->c->oom = true;
  } else {
    id = intern(s, b->p != nullptr ? b->p : "", b->len);
  }
  ozni_buf_discard(b);
  return id;
}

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

static const cont_mark *cont_of(const sema *s, ozni_index irn) {
  const cont_mark *cm = nullptr;
  for (ozni_index m = 0; s->cont_marks != nullptr && m < ozni_table_count(s->cont_marks); m++) {
    const cont_mark *mm = ozni_table_get(s->cont_marks, m);
    cm = mm->irn == irn ? mm : cm;
  }
  return cm;
}

static bool until_marked(const sema *s, ozni_index irn) {
  const until_mark *um = nullptr;
  for (ozni_index m = 0; s->until_marks != nullptr && m < ozni_table_count(s->until_marks); m++) {
    const until_mark *mm = ozni_table_get(s->until_marks, m);
    um = mm->irn == irn ? mm : um;
  }
  return um != nullptr && um->value != 0;
}

typedef struct ir_meta {
  ozni_index irn;
  ozni_qty qty;
  uint32_t first_arg;
  uint32_t nargs;
  bool has_qty;
  uint32_t nallergens;
  ozni_index allergens[8];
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

static uint32_t food_allergens(sema *s, const food *f, ozni_index *out, uint32_t cap);

static bool name_after(ozni_str a, ozni_str b) {
  uint32_t n = a.len < b.len ? a.len : b.len;
  int c = n > 0 ? memcmp(a.p, b.p, n) : 0;
  return c > 0 || (c == 0 && a.len > b.len);
}

typedef struct ir_arg {
  ozni_index name;
  ozni_index value;
} ir_arg;

static void put_value(sema *s, ozni_buf *b, const value *v);
static bool record_on(const sema *s, const ozni_module *m);

static void meta_push(sema *s, ozni_index irn, const food *out, const value *params, const ozni_index *pnames,
                      uint32_t np) {
  if (s->ir_meta == nullptr || irn == 0) {
    return;
  }
  ir_meta m = {.irn = irn, .first_arg = ozni_table_count(s->ir_args)};
  if (out != nullptr && out->amount.known) {
    m.qty = out->amount;
    m.has_qty = true;
  }
  m.nallergens = out != nullptr ? food_allergens(s, out, m.allergens, 8) : 0;
  m.type = out != nullptr ? out->type : 0;
  m.part = out != nullptr ? out->part : 0;
  m.unstated_amount = out != nullptr && out->unstated;
  for (uint32_t i = 1; i < m.nallergens; i++) {
    for (uint32_t j = i; j > 0 && name_after(S(s, m.allergens[j - 1]), S(s, m.allergens[j])); j--) {
      ozni_index t = m.allergens[j];
      m.allergens[j] = m.allergens[j - 1];
      m.allergens[j - 1] = t;
    }
  }
  for (uint32_t k = 0; k < np; k++) {
    if (params[k].kind != V_QTY && params[k].kind != V_ENUM && params[k].kind != V_STR && params[k].kind != V_BOOL) {
      continue;
    }
    ozni_buf b = {.a = s->c->allocator};
    put_value(s, &b, &params[k]);
    ir_arg a = {pnames[k], b.failed ? 0 : intern(s, b.p != nullptr ? b.p : "", b.len)};
    ozni_buf_discard(&b);
    if (!ozni_table_push(s->ir_args, &a, nullptr)) {
      s->c->oom = true;
    }
    m.nargs++;
  }
  for (uint32_t k = 0; k < np; k++) {
    ir_arg a = {pnames[k], 0};
    if (params[k].unstated && !ozni_table_push(s->ir_args, &a, nullptr)) {
      s->c->oom = true;
    }
    m.nunstated += params[k].unstated ? 1 : 0;
  }
  bool record = record_on(s, mod_at(s, s->mod));
  for (uint32_t k = 0; record && k < np; k++) {
    ir_arg a = {pnames[k], 0};
    if (params[k].vague && !ozni_table_push(s->ir_args, &a, nullptr)) {
      s->c->oom = true;
    }
    m.nvague += params[k].vague ? 1 : 0;
  }
  if (!ozni_table_push(s->ir_meta, &m, nullptr)) {
    s->c->oom = true;
  }
}

static ozni_index ir_source(sema *s, food *f) {
  if (!ir_on(s) || f == nullptr || f->irn != 0) {
    return f != nullptr ? f->irn : 0;
  }
  ozni_buf b = {.a = s->c->allocator};
  ozni_buf_puts(&b, " : ");
  put_food_line(s, &b, f);
  ozni_ir_node node = {.kind = OZNI_IR_IN, .label = f->in_label != 0 ? f->in_label : f->type, .text = ir_text(s, &b)};
  f->irn = ir_add(s, node);
  meta_push(s, f->irn, f, nullptr, nullptr, 0);
  return f->irn;
}

static void ir_put_ref(sema *s, ozni_buf *b, food *f) {
  ozni_index n = ir_source(s, f);
  const ozni_ir_node *src = n != 0 ? ozni_table_get(s->ir.nodes, n - 1) : nullptr;
  ozni_buf_puts(b, "%");
  ozni_buf_putu(b, src != nullptr ? src->number : 0);
  if (f->irpart != 0) {
    ozni_buf_puts(b, ".");
    ozni_buf_putu(b, f->irpart);
  }
  if (f->irdiv != 0) {
    ozni_str d = S(s, f->irdiv);
    ozni_buf_puts(b, "/");
    ozni_buf_put(b, d.p, d.len);
  }
  ozni_ir_input in = {n, f->irpart, f->irdiv, 0, 0};
  if (!ozni_table_push(s->ir.inputs, &in, nullptr)) {
    s->c->oom = true;
  }
}

static ozni_index field_type_node(const sema *s, ozni_index file, ozni_index field);

static bool heat_level(sema *s, ozni_index file, ozni_index holder, ozni_index param, ozni_index value_name,
                       ozni_rat *out) {
  for (ozni_index c = nd(s, file, holder)->first; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *pn = nd(s, file, c);
    ozni_index ptype = pn->kind == OZNI_N_Param ? field_type_node(s, file, c) : 0;
    ozni_index ef, en;
    if (pn->text != param || ptype == 0 || !find_from(s, file, nd(s, file, ptype)->text, &ef, &en) ||
        nd(s, ef, en)->kind != OZNI_N_Enum || !str_is(S(s, nd(s, ef, en)->text2), "ordered")) {
      continue;
    }
    int64_t k = 0;
    for (ozni_index v = nd(s, ef, en)->first; v != 0; v = nd(s, ef, v)->next) {
      if (nd(s, ef, v)->kind != OZNI_N_Value) {
        continue;
      }
      k++;
      if (nd(s, ef, v)->text == value_name) {
        *out = ozni_rat_int(k);
        return true;
      }
    }
  }
  return false;
}

static void heat_of(sema *s, ozni_index file, ozni_index holder, ozni_index type, const value *params,
                    const ozni_index *pnames, uint32_t np, ozni_ir_req *req) {
  for (ozni_index ta = nd(s, file, type)->first; ta != 0; ta = nd(s, file, ta)->next) {
    ozni_index alt = nd(s, file, ta)->kind == OZNI_N_TypeArgs ? nd(s, file, ta)->first : 0;
    for (ozni_index a = alt != 0 ? nd(s, file, alt)->first : 0; a != 0; a = nd(s, file, a)->next) {
      const ozni_node *an = nd(s, file, a);
      if (an->kind != OZNI_N_StateArg || an->first == 0 || !str_is(S(s, an->text), "heated")) {
        continue;
      }
      value v = eval_in(s, file, an->first, params, pnames, np);
      if (v.kind == V_QTY && v.q.known) {
        req->heated = true;
        req->temp = v.q.v.hi;
      } else if (v.kind == V_ENUM && nd(s, file, an->first)->kind == OZNI_N_Name &&
                 heat_level(s, file, holder, nd(s, file, an->first)->text, v.name, &req->temp)) {
        req->heated = true;
        req->level = v.name;
      }
    }
  }
}

static ozni_index takes_in(const sema *s, ozni_index file, ozni_index holder) {
  for (ozni_index c = nd(s, file, holder)->first; c != 0; c = nd(s, file, c)->next) {
    if (nd(s, file, c)->kind == OZNI_N_Takes) {
      return c;
    }
  }
  return 0;
}

static bool takes_time(sema *s, ozni_index file, ozni_index expr, const value *params, const ozni_index *pnames,
                       uint32_t np, ozni_rat *lo, ozni_rat *hi) {
  s->quiet++;
  value v = eval_in(s, file, expr, params, pnames, np);
  s->quiet--;
  if (v.kind != V_QTY || !v.q.known) {
    return false;
  }
  *lo = v.q.v.lo;
  *hi = v.q.v.hi;
  return true;
}

static void ir_put_uses(sema *s, ozni_buf *b, ozni_index file, ozni_index holder, ozni_index ofile, ozni_index outer,
                        const value *params, const ozni_index *pnames, uint32_t np, ozni_rat *lo, ozni_rat *hi,
                        bool *unattended, uint32_t *nreqs, bool *provisional) {
  bool first = true, timed = false;
  *lo = *hi = ozni_rat_int(0);
  for (ozni_index c = nd(s, file, holder)->first; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *cn = nd(s, file, c);
    if (cn->kind == OZNI_N_Annotation && str_is(S(s, cn->text), "unattended")) {
      *unattended = true;
    }
    if (cn->kind != OZNI_N_Uses) {
      continue;
    }
    for (ozni_index u = cn->first; u != 0; u = nd(s, file, u)->next) {
      const ozni_node *un = nd(s, file, u);
      if (un->kind == OZNI_N_TypeRef) {
        ozni_str text = src_text(s, file, un);
        ozni_buf_puts(b, first ? "" : ", ");
        ozni_buf_put(b, text.p, text.len);
        first = false;
        ozni_ir_req req = {.text = intern(s, text.p, text.len), .file = file, .type = u};
        heat_of(s, file, holder, u, params, pnames, np, &req);
        if (!ozni_table_push(s->ir.reqs, &req, nullptr)) {
          s->c->oom = true;
        }
        (*nreqs)++;
      }
    }
  }
  ozni_index tfile = file, takes = takes_in(s, file, holder);
  if (takes == 0 && outer != 0) {
    tfile = ofile;
    takes = takes_in(s, ofile, outer);
  }
  for (ozni_index t = takes != 0 ? nd(s, tfile, takes)->first : 0; t != 0; t = nd(s, tfile, t)->next) {
    const ozni_node *tn = nd(s, tfile, t);
    if (tn->kind != OZNI_N_Annotation) {
      timed = takes_time(s, tfile, t, params, pnames, np, lo, hi);
    } else if (str_is(S(s, tn->text), "unattended")) {
      *unattended = true;
    } else if (str_is(S(s, tn->text), "source") && tn->first != 0 &&
               str_is(S(s, nd(s, tfile, tn->first)->text), LANG(provisional))) {
      *provisional = true;
    }
  }
  if (!timed && s->until_timed) {
    *lo = s->until_lo;
    *hi = s->until_hi;
  }
  if (s->attend) {
    *unattended = false;
  }
  int tdim = dim_named(s, LANG(Time));
  ozni_qty shown = {{*lo, *hi}, {{0}}, true};
  if (tdim >= 0) {
    shown.d.e[tdim] = 1;
  }
  ozni_buf_puts(b, first ? "" : "; ");
  if (s->step_time_unknown) {
    ozni_buf_puts(b, "?");
  } else {
    put_qty(s, b, shown);
  }
  if (*unattended) {
    ozni_buf_puts(b, "; unattended");
  }
}

static ozni_index ir_simple(sema *s, const char *label, food *const *ins, uint32_t nin, const char *argname,
                            const value *arg, const food *out, food *const *outs, uint32_t nouts) {
  if (!ir_on(s)) {
    return 0;
  }
  ozni_ir_node node = {.kind = OZNI_IR_OP, .label = intern(s, label, strlen(label)),
                       .first_input = ozni_table_count(s->ir.inputs), .first_req = ozni_table_count(s->ir.reqs),
                       .ninputs = nin, .time_lo = ozni_rat_int(0), .time_hi = ozni_rat_int(0)};
  ozni_buf b = {.a = s->c->allocator};
  for (uint32_t k = 0; k < nin; k++) {
    ozni_buf_puts(&b, k == 0 ? " " : ", ");
    ir_put_ref(s, &b, ins[k]);
  }
  if (argname != nullptr) {
    ozni_buf_puts(&b, " ");
    ozni_buf_puts(&b, argname);
    ozni_buf_puts(&b, "=");
    put_value(s, &b, arg);
  }
  ozni_buf_puts(&b, " :");
  for (uint32_t k = 0; k < nin; k++) {
    ozni_buf_puts(&b, k == 0 ? " " : ", ");
    put_food_type(s, &b, ins[k]);
  }
  if (out != nullptr) {
    ozni_buf_puts(&b, " -> ");
    put_food_line(s, &b, out);
  } else if (nouts > 0) {
    ozni_buf_puts(&b, " -> (");
    for (uint32_t k = 0; k < nouts; k++) {
      ozni_buf_puts(&b, k == 0 ? "" : ", ");
      put_food_line(s, &b, outs[k]);
    }
    ozni_buf_puts(&b, ")");
  }
  ozni_buf_puts(&b, " [0 s]");
  node.text = ir_text(s, &b);
  ozni_index irn = ir_add(s, node);
  meta_push(s, irn, out, nullptr, nullptr, 0);
  if (s->ir_meta != nullptr && irn != 0 && ozni_table_count(s->ir_meta) > 0) {
    ((ir_meta *)ozni_table_at(s->ir_meta, ozni_table_count(s->ir_meta) - 1))->has_qty = false;
  }
  return irn;
}

/* Evaluation */

static value eval(sema *s, ozni_index node);
static int axis_value_index(const sema *s, const axis_state *st, ozni_index name);
static bool food_has(sema *s, const food *f, ozni_index name);
static value eval_split(sema *s, const ozni_node *call, ozni_index fnode, value fv, value qv);
static void eval_serve(sema *s, const ozni_node *serve);
static value eval_make(sema *s, const ozni_node *mk);
static value eval_buy(sema *s, const ozni_node *n);
static value eval_assemble(sema *s, const ozni_node *n, ozni_index at);
static value eval_choose(sema *s, const ozni_node *n);
static value make_tuple(sema *s, ozni_index ref, food *const *outs, uint32_t n);
static void eval_block(sema *s, ozni_index block);
static void use_within(sema *s, ozni_index holder, ozni_index name, const value *v);
static void leave_unevaluated(sema *s);

static value unknown(void) { return (value){.kind = V_UNKNOWN}; }

static bool lookup_local(const sema *s, ozni_index name, value *out) {
  for (ozni_index k = s->scope != nullptr ? ozni_table_count(s->scope) : 0; k > 0; k--) {
    const binding *b = ozni_table_get(s->scope, k - 1);
    if (b->name == name) {
      *out = b->v;
      return true;
    }
  }
  return false;
}

static void bind(sema *s, ozni_index name, value v) {
  binding b = {name, v};
  if (!ozni_table_push(s->scope, &b, nullptr)) {
    s->c->oom = true;
  }
}

static ozni_str src_text(const sema *s, ozni_index file, const ozni_node *n) {
  const ozni_source *src = &s->c->srcs[file];
  return (ozni_str){src->text + n->span.start, n->span.end - n->span.start};
}

static bool amount_left(const food *f, ozni_qty *out) {
  ozni_rat left;
  *out = f->amount;
  return !f->divided || (ozni_rat_sub(ozni_rat_int(1), f->used, &left) == OZNI_OK &&
                         ozni_ival_scale(f->amount.v, left, &out->v) == OZNI_OK);
}

static void insufficient(sema *s, ozni_str name, ozni_qty need, ozni_qty have, ozni_index file,
                         const ozni_node *at) {
  ozni_buf nb = {.a = s->c->allocator}, hb = {.a = s->c->allocator};
  put_qty(s, &nb, need);
  put_qty(s, &hb, have);
  if (nb.failed || hb.failed) {
    s->c->oom = true;
  } else {
    ozni_str args[3] = {name, {nb.p, (uint32_t)nb.len}, {hb.p, (uint32_t)hb.len}};
    diag_node(s, OZNI_D_LIN_insufficient, file, at, args, 3);
  }
  ozni_buf_discard(&nb);
  ozni_buf_discard(&hb);
}

static void consume(sema *s, const value *v, ozni_index file, ozni_index argnode) {
  if (v->kind != V_FOOD || v->f == nullptr) {
    return;
  }
  food *f = v->f;
  if (f->divided) {
    ozni_qty have;
    if (argnode != 0 && amount_left(f, &have)) {
      insufficient(s, src_text(s, file, nd(s, file, argnode)), f->amount, have, file, nd(s, file, argnode));
    }
    f->used = ozni_rat_int(1);
    f->consumed = true;
    return;
  }
  if (f->consumed) {
    if (argnode == 0) {
      return;
    }
    const ozni_node *n = nd(s, file, argnode);
    ozni_str arg = src_text(s, file, n);
    diag_node(s, OZNI_D_LIN_doubleUse, file, n, &arg, 1);
    return;
  }
  f->consumed = true;
}

static void track(sema *s, const value *v, ozni_span span, ozni_index name) {
  if (v->kind != V_FOOD || v->f == nullptr || s->values == nullptr || s->untracked > 0) {
    return;
  }
  for (ozni_index k = 0; k < ozni_table_count(s->values); k++) {
    if (((const tracked *)ozni_table_get(s->values, k))->f == v->f) {
      return;
    }
  }
  tracked t = {v->f, span, name, s->trail};
  if (!ozni_table_push(s->values, &t, nullptr)) {
    s->c->oom = true;
  }
}

static void add_derived(sema *s, food *f, ozni_index trait) {
  if (f->derived == nullptr) {
    f->derived = ozni_table_new(s->c->arena, sizeof(ozni_index));
    if (f->derived == nullptr) {
      s->c->oom = true;
      return;
    }
  }
  for (ozni_index k = 0; k < ozni_table_count(f->derived); k++) {
    if (*(const ozni_index *)ozni_table_get(f->derived, k) == trait) {
      return;
    }
  }
  if (!ozni_table_push(f->derived, &trait, nullptr)) {
    s->c->oom = true;
  }
}

static void inherit_traits(sema *s, food *into, const food *from) {
  ozni_index hazard = named(s, LANG(Hazard));
  if (food_has(s, from, hazard)) {
    add_derived(s, into, hazard);
  }
  for (ozni_index k = 0; from->derived != nullptr && k < ozni_table_count(from->derived); k++) {
    ozni_index tr = *(const ozni_index *)ozni_table_get(from->derived, k);
    ozni_str ts = S(s, tr);
    if (after_head(ts, LANG(Allergen), '(').p != nullptr) {
      add_derived(s, into, tr);
    }
  }
  if (from->file == NONE) {
    return;
  }
  for (ozni_index c = nd(s, from->file, from->node)->first; c != 0; c = nd(s, from->file, c)->next) {
    const ozni_node *cn = nd(s, from->file, c);
    if (cn->kind == OZNI_N_TypeRef && str_is(S(s, cn->text), LANG(Allergen))) {
      ozni_str text = src_text(s, from->file, cn);
      add_derived(s, into, intern(s, text.p, text.len));
    }
  }
}

static void add_contains_traits(sema *s, food *f, ozni_index file, ozni_index decl, uint32_t depth) {
  ozni_index field = field_first(s, file, decl, "contains");
  ozni_index rec = field != 0 ? nd(s, file, field)->first : 0;
  if (depth > 8 || rec == 0 || nd(s, file, rec)->kind != OZNI_N_Record) {
    return;
  }
  ozni_index hazard = named(s, LANG(Hazard));
  for (ozni_index e = nd(s, file, rec)->first; e != 0; e = nd(s, file, e)->next) {
    ozni_index cf, cn;
    if (!find_from(s, file, nd(s, file, e)->text, &cf, &cn) || nd(s, cf, cn)->kind != OZNI_N_Ingredient) {
      continue;
    }
    if (decl_has_trait(s, cf, cn, hazard, 0)) {
      add_derived(s, f, hazard);
    }
    for (ozni_index c = nd(s, cf, cn)->first; c != 0; c = nd(s, cf, c)->next) {
      const ozni_node *tn = nd(s, cf, c);
      if (tn->kind == OZNI_N_TypeRef && str_is(S(s, tn->text), LANG(Allergen))) {
        ozni_str text = src_text(s, cf, tn);
        add_derived(s, f, intern(s, text.p, text.len));
      }
    }
    add_contains_traits(s, f, cf, cn, depth + 1);
  }
}

static void gather(sema *s, food *into, const value *items, uint32_t n) {
  ozni_index raw_edible = named(s, LANG(RawEdible));
  bool all_raw = n > 0;
  into->comps = ozni_table_new(s->c->arena, sizeof(food *));
  for (uint32_t k = 0; k < n; k++) {
    const food *f = items[k].kind == V_FOOD ? items[k].f : nullptr;
    all_raw = all_raw && f != nullptr && food_has(s, f, raw_edible);
    if (f == nullptr) {
      continue;
    }
    inherit_traits(s, into, f);
    into->liquid = into->liquid || f->liquid || food_has(s, f, named(s, LANG(Liquid)));
    for (ozni_index i = 0; into->comps != nullptr && i < (f->comps != nullptr ? ozni_table_count(f->comps) : 1); i++) {
      food *c = food_copy(s, f->comps != nullptr ? *(food *const *)ozni_table_get(f->comps, i) : f);
      if (c == nullptr || !ozni_table_push(into->comps, &c, nullptr)) {
        s->c->oom = true;
      }
    }
  }
  if (all_raw) {
    add_derived(s, into, raw_edible);
  }
}

static value combine(sema *s, const value *items, uint32_t n, ozni_index file, const ozni_node *at) {
  food *mix = food_new(s, named(s, LANG(Mixture)));
  if (mix == nullptr) {
    return unknown();
  }
  ozni_qty total = {0};
  bool all_known = true, same = true;
  for (uint32_t k = 0; k < n; k++) {
    const food *f = items[k].kind == V_FOOD ? items[k].f : nullptr;
    if (f == nullptr || !f->amount.known) {
      all_known = false;
      continue;
    }
    if (k > 0 && items[0].kind == V_FOOD && items[0].f->amount.known && !dims_equal(items[0].f->amount.d, f->amount.d)) {
      same = false;
    }
  }
  bool ok = all_known;
  bool first = true;
  for (uint32_t k = 0; k < n && ok; k++) {
    ozni_qty m;
    if (!to_mass(s, items[k].f, &m)) {
      if (!same && ozni_ref_allowed(s->pr, mod_of_file(s, file), OZNI_REF_FOOD, items[k].f->type)) {
        ozni_str arg = S(s, items[k].f->type);
        diag_node(s, OZNI_D_TYP_densityMissing, file, at, &arg, 1);
      }
      ok = false;
      break;
    }
    if (first) {
      total = m;
      first = false;
    } else {
      ozni_ival sum;
      if (ozni_ival_add(total.v, m.v, &sum) != OZNI_OK) {
        ok = false;
        break;
      }
      total.v = sum;
    }
  }
  if (!ok && all_known && same && n > 0) {
    total = items[0].f->amount;
    ok = true;
    for (uint32_t k = 1; k < n; k++) {
      ozni_ival sum;
      if (ozni_ival_add(total.v, items[k].f->amount.v, &sum) != OZNI_OK) {
        ok = false;
        break;
      }
      total.v = sum;
    }
  }
  if (ok && n > 0) {
    mix->amount = total;
  }
  ozni_index item_node = at->kind == OZNI_N_List ? at->first : 0;
  for (uint32_t k = 0; k < n; k++) {
    while (item_node != 0 && nd(s, file, item_node)->kind == OZNI_N_Annotation) {
      item_node = nd(s, file, item_node)->next;
    }
    consume(s, &items[k], file, item_node != 0 ? item_node : 0);
    if (item_node != 0) {
      item_node = nd(s, file, item_node)->next;
    }
  }
  gather(s, mix, items, n);
  value out = {.kind = V_FOOD, .f = mix};
  value list = {.kind = V_LIST};
  list.items = ozni_table_new(s->c->arena, sizeof(value));
  for (uint32_t k = 0; list.items != nullptr && k < n; k++) {
    if (!ozni_table_push(list.items, &items[k], nullptr)) {
      s->c->oom = true;
    }
  }
  out.ref = record_step(s, named(s, LANG(combine)), &list, 1, nullptr, mix, nullptr, 0);
  if (ir_on(s)) {
    food *ins[64];
    uint32_t nin = 0;
    for (uint32_t k = 0; k < n && nin < 64; k++) {
      if (items[k].kind == V_FOOD) {
        ins[nin++] = items[k].f;
      }
    }
    mix->irn = ir_simple(s, LANG(combine), ins, nin, nullptr, nullptr, mix, nullptr, 0);
  }
  return out;
}

static bool food_ref(sema *s, ozni_index file, ozni_index name) {
  ozni_index df, dn;
  if (find_from(s, file, name, &df, &dn)) {
    return nd(s, df, dn)->kind == OZNI_N_Ingredient || nd(s, df, dn)->kind == OZNI_N_Alias;
  }
  return str_is(S(s, name), LANG(Food));
}

static bool food_param(sema *s, ozni_index afile, ozni_index param) {
  ozni_index type = field_type_node(s, afile, param);
  return type != 0 && nd(s, afile, type)->kind == OZNI_N_TypeRef && food_ref(s, afile, nd(s, afile, type)->text);
}

static ozni_index output_param(sema *s, ozni_index afile, ozni_index anode, ozni_index output) {
  const ozni_node *on = nd(s, afile, output);
  for (ozni_index c = on->kind == OZNI_N_TypeRef ? nd(s, afile, anode)->first : 0; c != 0; c = nd(s, afile, c)->next) {
    if (nd(s, afile, c)->kind == OZNI_N_Param && nd(s, afile, c)->text == on->text) {
      return food_param(s, afile, c) ? c : 0;
    }
  }
  return 0;
}

static int axis_value_index(const sema *s, const axis_state *st, ozni_index name) {
  if (st->file == NONE) {
    return -1;
  }
  int k = 0;
  for (ozni_index val = nd(s, st->file, st->node)->first; val != 0; val = nd(s, st->file, val)->next) {
    if (nd(s, st->file, val)->kind != OZNI_N_Value) {
      continue;
    }
    if (nd(s, st->file, val)->text == name) {
      return k;
    }
    k++;
  }
  return -1;
}

static ozni_index axis_value_node(const sema *s, const axis_state *st, ozni_index name) {
  for (ozni_index val = st->file != NONE ? nd(s, st->file, st->node)->first : 0; val != 0;
       val = nd(s, st->file, val)->next) {
    if (nd(s, st->file, val)->kind == OZNI_N_Value && nd(s, st->file, val)->text == name) {
      return val;
    }
  }
  return 0;
}

static bool find_axis(sema *s, ozni_index file, ozni_index name, ozni_index *xf, ozni_index *xn) {
  if (find_from(s, file, name, xf, xn) && nd(s, *xf, *xn)->kind == OZNI_N_Axis) {
    return true;
  }
  ozni_index saved = s->mod;
  s->mod = s->pr->prelude;
  bool found = s->mod != NONE && find_def(s, name, xf, xn) && nd(s, *xf, *xn)->kind == OZNI_N_Axis;
  s->mod = saved;
  return found;
}

static bool finer_enum(sema *s, const axis_state *st, ozni_index val, ozni_index *efile, ozni_index *enode) {
  ozni_index vn = axis_value_node(s, st, val);
  if (vn == 0) {
    return false;
  }
  ozni_index param = nd(s, st->file, vn)->first;
  if (param == 0 || nd(s, st->file, param)->kind != OZNI_N_Param || nd(s, st->file, param)->first == 0) {
    return false;
  }
  const ozni_node *pt = nd(s, st->file, nd(s, st->file, param)->first);
  ozni_index saved = s->mod;
  for (ozni_index mi = 0; mi < ozni_table_count(s->pr->modules); mi++) {
    if (mod_at(s, mi)->file == st->file) {
      s->mod = mi;
    }
  }
  bool ok = pt->kind == OZNI_N_TypeRef && find_def(s, pt->text, efile, enode) && nd(s, *efile, *enode)->kind == OZNI_N_Enum;
  s->mod = saved;
  if (!ok) {
    return false;
  }
  for (ozni_index c = nd(s, *efile, *enode)->first; c != 0; c = nd(s, *efile, c)->next) {
    if (nd(s, *efile, c)->kind == OZNI_N_Finer) {
      return true;
    }
  }
  return false;
}

static bool finer_reach(const sema *s, ozni_index efile, ozni_index enode, ozni_index from, ozni_index to) {
  ozni_index todo[64], seen[64];
  uint32_t nt = 0, ns = 0;
  todo[nt++] = from;
  while (nt > 0) {
    ozni_index cur = todo[--nt];
    for (ozni_index c = nd(s, efile, enode)->first; c != 0; c = nd(s, efile, c)->next) {
      const ozni_node *fn = nd(s, efile, c);
      if (fn->kind != OZNI_N_Finer || fn->text != cur) {
        continue;
      }
      for (ozni_index x = fn->first; x != 0; x = nd(s, efile, x)->next) {
        ozni_index target = nd(s, efile, x)->text;
        if (target == to) {
          return true;
        }
        bool dup = false;
        for (uint32_t k = 0; k < ns; k++) {
          dup = dup || seen[k] == target;
        }
        if (!dup && ns < 64 && nt < 64) {
          seen[ns++] = target;
          todo[nt++] = target;
        }
      }
    }
  }
  return false;
}

static bool decl_has_trait(sema *s, ozni_index file, ozni_index decl, ozni_index name, uint32_t depth) {
  if (depth > 32) {
    return false;
  }
  for (ozni_index c = nd(s, file, decl)->first; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *cn = nd(s, file, c);
    if (cn->kind != OZNI_N_TypeRef) {
      continue;
    }
    if (cn->text == name) {
      return true;
    }
    ozni_index tfile, tnode;
    if (find_from(s, file, cn->text, &tfile, &tnode) && nd(s, tfile, tnode)->kind == OZNI_N_Trait &&
        decl_has_trait(s, tfile, tnode, name, depth + 1)) {
      return true;
    }
  }
  return false;
}

static bool cand_has(sema *s, const cand *c, ozni_index name) {
  if (c->type == name || c->part == name) {
    return true;
  }
  if (c->pnode != 0 && part_is(s, c->file, c->node, c->pfile, c->pnode, name, 0)) {
    return true;
  }
  return c->file != NONE && decl_has_trait(s, c->file, c->node, name, 0);
}

static bool food_has(sema *s, const food *f, ozni_index name) {
  for (ozni_index k = 0; f->derived != nullptr && k < ozni_table_count(f->derived); k++) {
    if (*(const ozni_index *)ozni_table_get(f->derived, k) == name) {
      return true;
    }
  }
  if (f->type == name) {
    return true;
  }
  if (f->ncands == 0) {
    cand c = self_cand(f);
    return cand_has(s, &c, name);
  }
  bool any = false, all = true;
  for (uint32_t k = 0; k < f->ncands; k++) {
    bool h = cand_has(s, &f->cands[k], name);
    any = any || h;
    all = all && h;
  }
  return str_is(S(s, name), LANG(Hazard)) ? any : all;
}

static bool type_matches(sema *s, const food *f, ozni_index name) {
  if (f->type == name) {
    return true;
  }
  if (f->ncands > 0) {
    bool all = true;
    for (uint32_t k = 0; k < f->ncands; k++) {
      all = all && f->cands[k].type == name;
    }
    if (all) {
      return true;
    }
  }
  ozni_index tf, tn;
  if (!find_def(s, name, &tf, &tn) || nd(s, tf, tn)->kind != OZNI_N_Trait) {
    return false;
  }
  for (uint32_t i = 0; i < leaves(f); i++) {
    if (!food_has(s, leaf(f, i), name)) {
      return false;
    }
  }
  return true;
}

static bool value_args_match(sema *s, ozni_index have, ozni_index afile, const ozni_node *v) {
  if (v->kind != OZNI_N_Call || v->first == 0 || nd(s, afile, v->first)->next == 0) {
    return true;
  }
  ozni_buf b = {.a = s->c->allocator};
  ozni_buf_puts(&b, "(");
  bool first = true;
  for (ozni_index arg = nd(s, afile, v->first)->next; arg != 0; arg = nd(s, afile, arg)->next) {
    const ozni_node *argn = nd(s, afile, arg);
    ozni_index vnode = argn->kind == OZNI_N_NamedArg ? argn->first : arg;
    if (vnode == 0) {
      continue;
    }
    const ozni_node *vn = nd(s, afile, vnode);
    ozni_buf_puts(&b, first ? "" : ", ");
    first = false;
    if (vn->kind == OZNI_N_Name) {
      ozni_str t = S(s, vn->text);
      ozni_buf_put(&b, t.p, t.len);
      continue;
    }
    value q = eval_in(s, afile, vnode, nullptr, nullptr, 0);
    if (q.kind == V_QTY && q.q.known) {
      put_qty(s, &b, q.q);
    } else {
      ozni_str t = src_text(s, afile, vn);
      ozni_buf_put(&b, t.p, t.len);
    }
  }
  ozni_str h = S(s, have);
  bool ok = !b.failed && h.len >= b.len && memcmp(h.p, b.p, b.len) == 0 &&
            (h.len == b.len + 1 ? h.p[b.len] == ')' : h.len > b.len + 1 && h.p[b.len] == ',');
  if (b.failed) {
    s->c->oom = true;
  }
  ozni_buf_discard(&b);
  return ok;
}

enum { MATCH_ARGS = 1, MATCH_NO_CONTAINS = 2 };

static bool contains_ok(sema *s, const food *f, ozni_index afile, ozni_index cnode, unsigned mode);

static bool satisfies_alt(sema *s, const food *whole, const food *f, ozni_index afile, ozni_index alt,
                          unsigned mode) {
  bool args = (mode & MATCH_ARGS) != 0;
  for (ozni_index a = nd(s, afile, alt)->first; a != 0; a = nd(s, afile, a)->next) {
    const ozni_node *an = nd(s, afile, a);
    if (an->kind == OZNI_N_ContainsArg) {
      if ((mode & MATCH_NO_CONTAINS) == 0 && !contains_ok(s, whole, afile, a, mode)) {
        return false;
      }
      continue;
    }
    if (an->kind == OZNI_N_BareArg) {
      if (!food_has(s, f, an->text)) {
        return false;
      }
      continue;
    }
    const axis_state *st = nullptr;
    for (uint32_t k = 0; k < f->naxes; k++) {
      if (f->axes[k].axis == an->text) {
        st = &f->axes[k];
      }
    }
    ozni_str op = S(s, an->text2);
    if (st == nullptr && str_is(op, "!=")) {
      continue;
    }
    if (st == nullptr || an->first == 0) {
      return false;
    }
    const ozni_node *v = nd(s, afile, an->first);
    ozni_index want = v->kind == OZNI_N_Call && v->first != 0 ? nd(s, afile, v->first)->text : v->text;
    if (str_is(op, "!=")) {
      bool found = st->kind != AX_SET && st->value == want;
      for (ozni_index i = 0; st->kind == AX_SET && st->set != nullptr && i < ozni_table_count(st->set); i++) {
        found = found || ((const set_item *)ozni_table_get(st->set, i))->item == want;
      }
      if (found) {
        return false;
      }
    } else if (str_is(op, "has")) {
      bool found = false;
      for (ozni_index i = 0; st->set != nullptr && i < ozni_table_count(st->set); i++) {
        const set_item *it = ozni_table_get(st->set, i);
        found = found || (it->item == want && (!args || value_args_match(s, it->args, afile, v)));
      }
      if (!found) {
        return false;
      }
    } else if (str_is(op, ":")) {
      if (st->kind == AX_SET || st->value != want || (args && !value_args_match(s, st->args, afile, v))) {
        return false;
      }
    } else {
      int cur = axis_value_index(s, st, st->value), w = axis_value_index(s, st, want);
      if (cur < 0 || w < 0 || (str_is(op, ">=") ? cur < w : cur > w)) {
        return false;
      }
    }
  }
  return true;
}

static bool alts_ok(sema *s, const food *whole, const food *f, ozni_index afile, ozni_index type, unsigned mode) {
  for (ozni_index ta = nd(s, afile, type)->first; ta != 0; ta = nd(s, afile, ta)->next) {
    if (nd(s, afile, ta)->kind != OZNI_N_TypeArgs) {
      continue;
    }
    for (uint32_t i = 0; i < leaves(f); i++) {
      bool one = leaf(f, i)->file == NONE;
      for (ozni_index alt = nd(s, afile, ta)->first; alt != 0 && !one; alt = nd(s, afile, alt)->next) {
        one = satisfies_alt(s, whole, leaf(f, i), afile, alt, mode);
      }
      if (!one) {
        return false;
      }
    }
    return true;
  }
  return true;
}

static bool satisfies_at(sema *s, const food *whole, const food *f, ozni_index afile, ozni_index type,
                         uint32_t depth);

static bool type_fits(sema *s, const food *f, ozni_index afile, ozni_index type, uint32_t depth) {
  const ozni_node *t = nd(s, afile, type);
  ozni_index df, dn;
  bool defined = find_from(s, afile, t->text, &df, &dn);
  if ((!defined && str_is(S(s, t->text), LANG(Food))) || type_matches(s, f, t->text)) {
    return true;
  }
  ozni_index ty = defined && nd(s, df, dn)->kind == OZNI_N_Alias && depth < 8 ? nd(s, df, dn)->first : 0;
  while (ty != 0 && nd(s, df, ty)->kind == OZNI_N_Annotation) {
    ty = nd(s, df, ty)->next;
  }
  bool is_union = ty != 0 && nd(s, df, ty)->kind == OZNI_N_UnionType;
  bool fits = false;
  for (ozni_index m = is_union ? nd(s, df, ty)->first : ty; m != 0 && !fits; m = is_union ? nd(s, df, m)->next : 0) {
    fits = nd(s, df, m)->kind == OZNI_N_TypeRef && satisfies_at(s, f, f, df, m, depth + 1);
  }
  return fits;
}

static bool satisfies_at(sema *s, const food *whole, const food *f, ozni_index afile, ozni_index type,
                         uint32_t depth) {
  if (nd(s, afile, type)->kind != OZNI_N_TypeRef) {
    return true;
  }
  if (!type_fits(s, whole, afile, type, depth)) {
    for (uint32_t i = 0; i < leaves(f); i++) {
      if (!composite(whole) || (leaf(f, i)->file != NONE && !type_fits(s, leaf(f, i), afile, type, depth))) {
        return false;
      }
    }
  }
  return alts_ok(s, whole, f, afile, type, 0);
}

static bool satisfies(sema *s, const food *f, ozni_index afile, ozni_index type) {
  return satisfies_at(s, f, f, afile, type, 0);
}

static bool contains_ok(sema *s, const food *f, ozni_index afile, ozni_index cnode, unsigned mode) {
  ozni_index type = nd(s, afile, cnode)->first;
  if (type == 0) {
    return true;
  }
  ozni_index name = nd(s, afile, type)->text, df, dn;
  if (!find_from(s, afile, name, &df, &dn)) {
    return true;
  }
  bool any = false;
  for (ozni_index i = 0; f->comps != nullptr && i < ozni_table_count(f->comps); i++) {
    const food *c = *(food *const *)ozni_table_get(f->comps, i);
    if (!type_matches(s, c, name)) {
      continue;
    }
    any = true;
    if (!alts_ok(s, c, c, afile, type, mode & MATCH_ARGS)) {
      return false;
    }
  }
  return any;
}

static bool output_satisfies(sema *s, const food *f, ozni_index afile, ozni_index type, unsigned mode) {
  const ozni_node *t = nd(s, afile, type);
  if (t->kind != OZNI_N_TypeRef) {
    return true;
  }
  ozni_index df, dn;
  bool defined = find_from(s, afile, t->text, &df, &dn);
  if (defined && nd(s, df, dn)->kind == OZNI_N_Alias) {
    return type_fits(s, f, afile, type, 0) && alts_ok(s, f, f, afile, type, MATCH_ARGS | mode);
  }
  if (defined && !type_matches(s, f, t->text)) {
    return false;
  }
  return alts_ok(s, f, f, afile, type, MATCH_ARGS | mode);
}

typedef struct {
  ozni_index from[8];
  ozni_index to[8];
  uint32_t n;
} coarser_said;

static void say_coarser(sema *s, coarser_said *said, ozni_index from, ozni_index to, ozni_index cfile,
                        const ozni_node *call) {
  for (uint32_t k = 0; k < said->n; k++) {
    if (said->from[k] == from && said->to[k] == to) {
      return;
    }
  }
  if (said->n < 8) {
    said->from[said->n] = from;
    said->to[said->n++] = to;
  }
  ozni_str args[2] = {S(s, from), S(s, to)};
  diag_node(s, OZNI_D_TYP_cutCoarser, cfile, call, args, 2);
}

static void leaf_effects(sema *s, food *f, ozni_index afile, ozni_index output_type, const value *params,
                         const ozni_index *pnames, uint32_t np, ozni_index cfile, const ozni_node *call,
                         coarser_said *said) {
  const ozni_node *t = nd(s, afile, output_type);
  for (ozni_index ta = t->first; ta != 0; ta = nd(s, afile, ta)->next) {
    if (nd(s, afile, ta)->kind != OZNI_N_TypeArgs) {
      continue;
    }
    ozni_index alt = nd(s, afile, ta)->first;
    for (ozni_index a = alt != 0 ? nd(s, afile, alt)->first : 0; a != 0; a = nd(s, afile, a)->next) {
      const ozni_node *an = nd(s, afile, a);
      if (an->kind != OZNI_N_StateArg || an->first == 0) {
        continue;
      }
      axis_state *st = nullptr;
      for (uint32_t k = 0; k < f->naxes; k++) {
        if (f->axes[k].axis == an->text) {
          st = &f->axes[k];
        }
      }
      if (st == nullptr) {
        continue;
      }
      const ozni_node *v = nd(s, afile, an->first);
      ozni_index name = 0, args = 0, style = 0;
      ozni_qty size = {0};
      if (v->kind == OZNI_N_Name) {
        name = v->text;
        for (uint32_t k = 0; k < np; k++) {
          if (pnames[k] == v->text) {
            name = params[k].kind == V_ENUM ? params[k].name : 0;
          }
        }
      } else if (v->kind == OZNI_N_Call && v->first != 0) {
        name = nd(s, afile, v->first)->text;
        ozni_index first_arg = nd(s, afile, v->first)->next;
        if (first_arg != 0 && nd(s, afile, first_arg)->kind == OZNI_N_Name) {
          style = nd(s, afile, first_arg)->text;
          for (uint32_t k = 0; k < np; k++) {
            if (pnames[k] == style) {
              style = params[k].kind == V_ENUM ? params[k].name : 0;
            }
          }
        }
        ozni_buf b = {.a = s->c->allocator};
        ozni_buf_puts(&b, "(");
        bool first = true;
        for (ozni_index arg = nd(s, afile, v->first)->next; arg != 0; arg = nd(s, afile, arg)->next) {
          const ozni_node *argn = nd(s, afile, arg);
          ozni_buf_puts(&b, first ? "" : ", ");
          first = false;
          bool shown = false;
          for (uint32_t k = 0; argn->kind == OZNI_N_Name && k < np; k++) {
            if (pnames[k] == argn->text) {
              put_value(s, &b, &params[k]);
              shown = true;
              if (params[k].kind == V_QTY && str_is(S(s, pnames[k]), "size")) {
                size = params[k].q;
              }
            }
          }
          if (!shown && argn->kind == OZNI_N_Name) {
            ozni_str an_text = S(s, argn->text);
            ozni_buf_put(&b, an_text.p, an_text.len);
          }
        }
        ozni_buf_puts(&b, ")");
        if (!b.failed) {
          args = intern(s, b.p, b.len);
        } else {
          s->c->oom = true;
        }
        ozni_buf_discard(&b);
      }
      if (name == 0) {
        continue;
      }
      ozni_str op = S(s, an->text2);
      if (st->kind == AX_SET && str_is(op, "has")) {
        bool updated = false;
        for (ozni_index i = 0; st->set != nullptr && i < ozni_table_count(st->set); i++) {
          set_item *it = ozni_table_at(st->set, i);
          if (it->item == name) {
            it->args = args;
            updated = true;
          }
        }
        set_item it = {name, args};
        if (!updated && st->set != nullptr && !ozni_table_push(st->set, &it, nullptr)) {
          s->c->oom = true;
        }
      } else if (st->kind == AX_ORDERED && str_is(op, ":")) {
        int cur = -1, want = -1, k = 0;
        for (ozni_index val = nd(s, st->file, st->node)->first; val != 0; val = nd(s, st->file, val)->next) {
          if (nd(s, st->file, val)->kind != OZNI_N_Value) {
            continue;
          }
          if (nd(s, st->file, val)->text == st->value) {
            cur = k;
          }
          if (nd(s, st->file, val)->text == name) {
            want = k;
          }
          k++;
        }
        if (want >= cur) {
          st->value = name;
        }
      } else if (str_is(op, ":")) {
        ozni_index efile, enode;
        if (finer_enum(s, st, name, &efile, &enode) && style != 0) {
          int cur = axis_value_index(s, st, st->value), want = axis_value_index(s, st, name);
          if (st->value == name && st->style != 0 && !finer_reach(s, efile, enode, st->style, style)) {
            say_coarser(s, said, st->style, style, cfile, call);
          } else if (cur > want && want >= 0) {
            say_coarser(s, said, st->value, style, cfile, call);
          }
        }
        st->value = name;
        st->args = args;
        st->style = style;
        st->size = size;
      }
    }
  }
}

static void apply_effects(sema *s, food *f, ozni_index afile, ozni_index output_type, const value *params,
                          const ozni_index *pnames, uint32_t np, ozni_index cfile, const ozni_node *call) {
  coarser_said said = {0};
  for (uint32_t i = 0; i < leaves(f); i++) {
    leaf_effects(s, leaf_of(f, i), afile, output_type, params, pnames, np, cfile, call, &said);
  }
}

static bool effects_lost(sema *s, const food *f, ozni_index afile, ozni_index output_type) {
  bool any = false;
  for (ozni_index ta = nd(s, afile, output_type)->first; ta != 0; ta = nd(s, afile, ta)->next) {
    ozni_index alt = nd(s, afile, ta)->kind == OZNI_N_TypeArgs ? nd(s, afile, ta)->first : 0;
    for (ozni_index a = alt != 0 ? nd(s, afile, alt)->first : 0; a != 0; a = nd(s, afile, a)->next) {
      const ozni_node *an = nd(s, afile, a);
      ozni_index xf, xn;
      if (an->kind != OZNI_N_StateArg || an->first == 0 || !find_axis(s, afile, an->text, &xf, &xn)) {
        continue;
      }
      any = true;
      for (uint32_t i = 0; i < leaves(f); i++) {
        const food *l = leaf(f, i);
        for (uint32_t k = 0; k < l->naxes; k++) {
          if (l->axes[k].axis == an->text) {
            return false;
          }
        }
        if (l->file == NONE) {
          return false;
        }
      }
    }
  }
  return any;
}

static food *food_new_in(sema *s, ozni_index file, ozni_index type) {
  ozni_index saved = s->mod;
  s->mod = mod_of_file(s, file);
  food *f = food_new(s, type);
  s->mod = saved;
  return f;
}

static uint32_t push_cand(cand *cs, uint32_t n, cand c) {
  for (uint32_t k = 0; k < n; k++) {
    if (cs[k].type == c.type && cs[k].pfile == c.pfile && cs[k].pnode == c.pnode) {
      return n;
    }
  }
  if (n < 64) {
    cs[n++] = c;
  }
  return n;
}

static bool set_cands(sema *s, food *f, const cand *cs, uint32_t n) {
  f->cands = ozni_arena_alloc(s->c->arena, n * sizeof *cs);
  if (f->cands == nullptr) {
    s->c->oom = true;
    return false;
  }
  for (uint32_t k = 0; k < n; k++) {
    f->cands[k] = cs[k];
  }
  f->ncands = n;
  return true;
}

static food *food_typed(sema *s, ozni_index file, ozni_index tnode, bool report, uint32_t depth);

static food *food_alias(sema *s, ozni_index afile, ozni_index anode, ozni_index name, uint32_t depth) {
  ozni_index ty = nd(s, afile, anode)->first;
  while (ty != 0 && nd(s, afile, ty)->kind == OZNI_N_Annotation) {
    ty = nd(s, afile, ty)->next;
  }
  if (ty == 0 || depth > 8) {
    return food_new(s, name);
  }
  cand cs[64];
  uint32_t n = 0;
  food *f = nullptr;
  bool is_union = nd(s, afile, ty)->kind == OZNI_N_UnionType;
  for (ozni_index m = is_union ? nd(s, afile, ty)->first : ty; m != 0; m = is_union ? nd(s, afile, m)->next : 0) {
    if (nd(s, afile, m)->kind != OZNI_N_TypeRef) {
      continue;
    }
    food *mf = food_typed(s, afile, m, false, depth + 1);
    if (mf == nullptr) {
      return nullptr;
    }
    if (f == nullptr) {
      f = mf;
    }
    if (mf->ncands > 0) {
      for (uint32_t k = 0; k < mf->ncands; k++) {
        n = push_cand(cs, n, mf->cands[k]);
      }
    } else {
      n = push_cand(cs, n, self_cand(mf));
    }
  }
  if (f == nullptr) {
    return food_new(s, name);
  }
  if (!set_cands(s, f, cs, n)) {
    return f;
  }
  f->type = name;
  f->part = 0;
  f->pfile = 0;
  f->pnode = 0;
  return f;
}

static food *food_typed(sema *s, ozni_index file, ozni_index tnode, bool report, uint32_t depth) {
  const ozni_node *t = nd(s, file, tnode);
  ozni_index df, dn;
  if (find_from(s, file, t->text, &df, &dn) && nd(s, df, dn)->kind == OZNI_N_Alias) {
    return food_alias(s, df, dn, nd(s, df, dn)->text, depth);
  }
  food *f = food_new_in(s, file, t->text);
  if (f == nullptr || f->file == NONE) {
    return f;
  }
  add_contains_traits(s, f, f->file, f->node, 0);
  ozni_index targs = 0;
  for (ozni_index c = t->first; c != 0; c = nd(s, file, c)->next) {
    if (nd(s, file, c)->kind == OZNI_N_TypeArgs) {
      targs = c;
    }
  }
  if (targs == 0) {
    return f;
  }
  cand cs[64];
  uint32_t n = 0, nalts = 0, nbare = 0;
  ozni_index single = 0;
  bool states = false;
  for (ozni_index alt = nd(s, file, targs)->first; alt != 0; alt = nd(s, file, alt)->next) {
    nalts++;
    for (ozni_index a = nd(s, file, alt)->first; a != 0; a = nd(s, file, a)->next) {
      const ozni_node *an = nd(s, file, a);
      if (an->kind == OZNI_N_StateArg) {
        states = states || nalts == 1;
        continue;
      }
      if (an->kind != OZNI_N_BareArg) {
        continue;
      }
      if (nalts == 1) {
        nbare++;
        single = a;
      }
      ozni_index pf, pn, tf, tn;
      if (part_lookup(s, f->file, f->node, an->text, &pf, &pn, 0)) {
        n = push_cand(cs, n, (cand){f->type, f->file, f->node, an->text, pf, pn});
        continue;
      }
      ozni_index pfs[64], pns[64];
      uint32_t np = collect_parts(s, f->file, f->node, pfs, pns, 0, 64, 0);
      if (np == 0) {
        if (report) {
          ozni_str args[2] = {S(s, f->type), S(s, an->text)};
          diag_node(s, OZNI_D_TYP_partless, file, an, args, 2);
        }
      } else if (find_from(s, file, an->text, &tf, &tn) && nd(s, tf, tn)->kind == OZNI_N_Trait) {
        for (uint32_t k = 0; k < np; k++) {
          if (part_is(s, f->file, f->node, pfs[k], pns[k], an->text, 0)) {
            n = push_cand(cs, n, (cand){f->type, f->file, f->node, nd(s, pfs[k], pns[k])->text, pfs[k], pns[k]});
          }
        }
      } else if (report) {
        ozni_str arg = S(s, an->text);
        diag_node(s, OZNI_D_NAM_undefined, file, an, &arg, 1);
      }
    }
  }
  if (nalts == 1 && nbare == 1 && n == 1 && cs[0].part == nd(s, file, single)->text) {
    f->part = cs[0].part;
    f->pfile = cs[0].pfile;
    f->pnode = cs[0].pnode;
    f->discard = field_on(s, f->pfile, f->pnode, "discard");
  } else if (n > 0 && set_cands(s, f, cs, n)) {
    f->part = nalts == 1 && nbare == 1 ? nd(s, file, single)->text : 0;
  }
  if (states) {
    apply_effects(s, f, file, tnode, nullptr, nullptr, 0, file, t);
  }
  return f;
}

typedef struct act_ref {
  ozni_index file;
  ozni_index node;
  uint32_t usable;
} act_ref;

/* Kitchen */

typedef struct kentry {
  ozni_index name;
  ozni_index kfile;
  ozni_index knode;
  ozni_index vfile;
  ozni_index vnode;
  ozni_index sfile;
  ozni_index snode;
} kentry;

static bool type_field(sema *s, ozni_index tfile, ozni_index tnode, ozni_index name, ozni_index *ffile,
                       ozni_index *fnode, uint32_t depth) {
  if (depth > 16) {
    return false;
  }
  for (ozni_index c = nd(s, tfile, tnode)->first; c != 0; c = nd(s, tfile, c)->next) {
    const ozni_node *cn = nd(s, tfile, c);
    if (cn->kind == OZNI_N_TypeField && cn->text == name) {
      *ffile = tfile;
      *fnode = c;
      return true;
    }
  }
  for (ozni_index c = nd(s, tfile, tnode)->first; c != 0; c = nd(s, tfile, c)->next) {
    ozni_index sf, sn;
    if (nd(s, tfile, c)->kind == OZNI_N_TypeRef && find_from(s, tfile, nd(s, tfile, c)->text, &sf, &sn) &&
        nd(s, sf, sn)->kind == OZNI_N_Type && type_field(s, sf, sn, name, ffile, fnode, depth + 1)) {
      return true;
    }
  }
  return false;
}

static ozni_index field_type_node(const sema *s, ozni_index file, ozni_index field) {
  ozni_index c = nd(s, file, field)->first;
  return c != 0 && nd(s, file, c)->kind != OZNI_N_Default ? c : 0;
}

static ozni_index field_default(const sema *s, ozni_index file, ozni_index field) {
  for (ozni_index c = nd(s, file, field)->first; c != 0; c = nd(s, file, c)->next) {
    if (nd(s, file, c)->kind == OZNI_N_Default) {
      return nd(s, file, c)->first;
    }
  }
  return 0;
}

static bool value_qty(sema *s, ozni_index file, ozni_index node, ozni_qty *out) {
  const ozni_node *n = nd(s, file, node);
  *out = (ozni_qty){0};
  if (n->kind == OZNI_N_Number) {
    ozni_str txt = S(s, n->text);
    out->known = ival_parse(txt.p, txt.len, &out->v);
    return out->known;
  }
  if (n->kind == OZNI_N_Unary && str_is(S(s, n->text), "-") && n->first != 0 && value_qty(s, file, n->first, out)) {
    ozni_rat lo = ozni_rat_neg(out->v.hi), hi = ozni_rat_neg(out->v.lo);
    out->v = (ozni_ival){lo, hi};
    return true;
  }
  if (n->kind == OZNI_N_Quantity) {
    return qty_of(s, mod_at_node(s, file, node), file, node, out, false);
  }
  return false;
}

static ozni_index base_type(const sema *s, ozni_index tfile, ozni_index tnode, ozni_index *range) {
  *range = 0;
  for (int k = 0; k < 2; k++) {
    const ozni_node *tn = nd(s, tfile, tnode);
    if (tn->kind == OZNI_N_OptionalType) {
      tnode = tn->first;
    } else if (tn->kind == OZNI_N_RangedType) {
      *range = nd(s, tfile, tn->first)->next;
      tnode = tn->first;
    }
  }
  return tnode;
}

static bool typed_qty(sema *s, ozni_index vfile, ozni_index vnode, ozni_index tfile, ozni_index tnode, ozni_qty *out) {
  ozni_index range;
  ozni_index base = base_type(s, tfile, tnode, &range);
  if (!value_qty(s, vfile, vnode, out)) {
    return false;
  }
  int dim = nd(s, tfile, base)->kind == OZNI_N_TypeRef ? dim_index(s, nd(s, tfile, base)->text) : -1;
  if (dim >= 0 && str_is(S(s, nd(s, tfile, base)->text), LANG(Count))) {
    ozni_dimvec pcs = {{0}};
    pcs.e[dim] = 1;
    if (dims_equal(out->d, pcs)) {
      out->d.e[dim] = 0;
    }
  }
  return true;
}

static bool range_bound(sema *s, ozni_index tfile, ozni_index node, ozni_qty *out) {
  return value_qty(s, tfile, node, out);
}

static bool dim_type(const sema *s, ozni_index tfile, ozni_index tnode) {
  ozni_index range;
  const ozni_node *bn = nd(s, tfile, base_type(s, tfile, tnode, &range));
  return bn->kind == OZNI_N_TypeRef && dim_index(s, bn->text) >= 0;
}

static bool check_dim(sema *s, ozni_qty v, ozni_index tfile, ozni_index tnode, ozni_index vfile, ozni_index vnode) {
  ozni_index range;
  const ozni_node *bn = nd(s, tfile, base_type(s, tfile, tnode, &range));
  int dim = bn->kind == OZNI_N_TypeRef ? dim_index(s, bn->text) : -1;
  if (dim < 0 || !v.known) {
    return true;
  }
  ozni_dimvec want = {{0}};
  if (str_is(S(s, bn->text), LANG(Count))) {
    ozni_dimvec pcs = {{0}};
    pcs.e[dim] = 1;
    if (dims_equal(v.d, pcs)) {
      v.d.e[dim] = 0;
    }
  } else {
    want.e[dim] = 1;
  }
  if (!dims_equal(v.d, want)) {
    ozni_str args[2] = {S(s, dim_name_text(s, v.d)), S(s, bn->text)};
    diag_node(s, OZNI_D_TYP_dimension, vfile, nd(s, vfile, vnode), args, 2);
    return false;
  }
  return true;
}

static bool check_qty(sema *s, ozni_qty v, ozni_index tfile, ozni_index tnode, ozni_index name, ozni_index vfile,
                      ozni_index vnode) {
  ozni_index range;
  const ozni_node *bn = nd(s, tfile, base_type(s, tfile, tnode, &range));
  if (!check_dim(s, v, tfile, tnode, vfile, vnode)) {
    return false;
  }
  if (bn->kind != OZNI_N_TypeRef || dim_index(s, bn->text) < 0 || !v.known || range == 0) {
    return true;
  }
  const ozni_node *rn = nd(s, tfile, range);
  ozni_qty lo = {0}, hi = {0};
  bool has_lo = false, has_hi = false, above = rn->kind == OZNI_N_RangeAbove;
  if (rn->kind == OZNI_N_NumberRange) {
    ozni_str txt = S(s, rn->text);
    ozni_ival iv;
    has_lo = has_hi = ival_parse(txt.p, txt.len, &iv);
    lo.v.lo = iv.lo;
    hi.v.hi = iv.hi;
    lo.v.hi = iv.lo;
    hi.v.lo = iv.hi;
  } else if (rn->kind == OZNI_N_Range && rn->first != 0) {
    has_lo = range_bound(s, tfile, rn->first, &lo);
    has_hi = nd(s, tfile, rn->first)->next != 0 && range_bound(s, tfile, nd(s, tfile, rn->first)->next, &hi);
  } else if (rn->kind == OZNI_N_RangeFrom && rn->first != 0) {
    has_lo = range_bound(s, tfile, rn->first, &lo);
  } else if (rn->kind == OZNI_N_RangeTo && rn->first != 0) {
    has_hi = range_bound(s, tfile, rn->first, &hi);
  } else if (above && rn->first != 0) {
    has_lo = range_bound(s, tfile, rn->first, &lo);
    has_hi = nd(s, tfile, rn->first)->next != 0 && range_bound(s, tfile, nd(s, tfile, rn->first)->next, &hi);
  }
  int below = has_lo ? ozni_rat_cmp(v.v.lo, lo.v.lo) : 1;
  if ((has_lo && (below < 0 || (above && below == 0))) || (has_hi && ozni_rat_cmp(v.v.hi, hi.v.hi) > 0)) {
    ozni_str args[3] = {S(s, name), src_text(s, vfile, nd(s, vfile, vnode)), src_text(s, tfile, rn)};
    diag_node(s, OZNI_D_TYP_rangeViolation, vfile, nd(s, vfile, vnode), args, 3);
    return false;
  }
  return true;
}

static ozni_str word(const char *z) { return (ozni_str){z, (uint32_t)strlen(z)}; }

static const char *written_sort(sema *s, ozni_index file, ozni_index node) {
  const ozni_node *n = nd(s, file, node);
  ozni_index df, dn;
  if (n->kind == OZNI_N_Name && find_from(s, file, n->text, &df, &dn)) {
    ozni_node_kind k = nd(s, df, dn)->kind;
    return k == OZNI_N_Kind || k == OZNI_N_Trait || k == OZNI_N_Vessel ? "Equipment" : "Definition";
  }
  return n->kind == OZNI_N_Quantity || n->kind == OZNI_N_Number || n->kind == OZNI_N_NumberRange ? "Quantity"
       : n->kind == OZNI_N_String || n->kind == OZNI_N_MlString                              ? "String"
       : n->kind == OZNI_N_Bool                                                              ? "Bool"
       : n->kind == OZNI_N_List                                                              ? "List"
       : n->kind == OZNI_N_Construct || n->kind == OZNI_N_Record                             ? "Record"
                                                                                             : "Value";
}

static bool diag_inside(const sema *s, ozni_index file, const ozni_node *n);

static bool sort_mismatch(sema *s, const char *want, ozni_index vfile, ozni_index vnode) {
  const ozni_node *n = nd(s, vfile, vnode);
  if (!(n->kind == OZNI_N_Name && diag_inside(s, vfile, n))) {
    ozni_str args[2] = {word(want), word(written_sort(s, vfile, vnode))};
    diag_node(s, OZNI_D_TYP_type, vfile, n, args, 2);
  }
  return false;
}

static bool not_quantity(sema *s, ozni_index vfile, const ozni_node *v) {
  ozni_index df, dn;
  if (v->kind == OZNI_N_Name) {
    return !find_from(s, vfile, v->text, &df, &dn) || nd(s, df, dn)->kind != OZNI_N_Property;
  }
  return v->kind == OZNI_N_String || v->kind == OZNI_N_MlString || v->kind == OZNI_N_Bool ||
         v->kind == OZNI_N_List || v->kind == OZNI_N_Construct || v->kind == OZNI_N_Record;
}

static bool optional_type(const sema *s, ozni_index tfile, ozni_index tnode) {
  for (int k = 0; k < 2; k++) {
    const ozni_node *tn = nd(s, tfile, tnode);
    if (tn->kind == OZNI_N_OptionalType) {
      return true;
    }
    tnode = tn->kind == OZNI_N_RangedType ? tn->first : tnode;
  }
  return false;
}

static bool check_value(sema *s, ozni_index vfile, ozni_index vnode, ozni_index tfile, ozni_index tnode,
                        ozni_index name) {
  const ozni_node *tn = nd(s, tfile, tnode), *vn = nd(s, vfile, vnode);
  if (vn->kind == OZNI_N_Unstated || vn->kind == OZNI_N_Vague) {
    return true;
  }
  if (tn->kind == OZNI_N_ListType) {
    if (vn->kind != OZNI_N_List) {
      return sort_mismatch(s, "List", vfile, vnode);
    }
    bool all = true;
    for (ozni_index c = vn->first; c != 0; c = nd(s, vfile, c)->next) {
      all = check_value(s, vfile, c, tfile, tn->first, name) && all;
    }
    return all;
  }
  ozni_index range;
  ozni_index base = base_type(s, tfile, tnode, &range);
  const ozni_node *bn = nd(s, tfile, base);
  if (bn->kind != OZNI_N_TypeRef || (optional_type(s, tfile, tnode) && vn->kind == OZNI_N_Name &&
                                      str_is(S(s, vn->text), "none"))) {
    return true;
  }
  ozni_index df, dn;
  bool declared = find_from(s, tfile, bn->text, &df, &dn);
  if (declared && nd(s, df, dn)->kind == OZNI_N_Type && vn->kind != OZNI_N_Construct && vn->kind != OZNI_N_Record) {
    return sort_mismatch(s, "Record", vfile, vnode);
  }
  if (declared && nd(s, df, dn)->kind == OZNI_N_Trait && vn->kind != OZNI_N_Name) {
    return sort_mismatch(s, "Name", vfile, vnode);
  }
  if (dim_index(s, bn->text) >= 0 && not_quantity(s, vfile, vn)) {
    return sort_mismatch(s, "Quantity", vfile, vnode);
  }
  if (vn->kind == OZNI_N_Construct && declared && nd(s, df, dn)->kind == OZNI_N_Type) {
    const ozni_node *rec = nd(s, vfile, vnode);
    if (!defined_anywhere(s, rec->text)) {
      ozni_str arg = S(s, rec->text);
      diag(s, OZNI_D_NAM_undefined, vfile, rec->span.start, rec->span.start + arg.len, &arg, 1);
      return false;
    }
    for (ozni_index c = rec->first; c != 0; c = nd(s, vfile, c)->next) {
      const ozni_node *cn = nd(s, vfile, c);
      ozni_index ff, fn;
      if (cn->kind != OZNI_N_Entry) {
        continue;
      }
      if (!type_field(s, df, dn, cn->text, &ff, &fn, 0)) {
        ozni_str args[2] = {S(s, bn->text), S(s, cn->text)};
        diag_node(s, OZNI_D_NAM_unknownArgument, vfile, cn, args, 2);
      } else if (cn->first != 0 && field_type_node(s, ff, fn) != 0) {
        check_value(s, vfile, cn->first, ff, field_type_node(s, ff, fn), cn->text);
      }
    }
    return true;
  }
  if (dim_index(s, bn->text) >= 0) {
    ozni_qty v;
    return !value_qty(s, vfile, vnode, &v) || check_qty(s, v, tfile, tnode, name, vfile, vnode);
  }
  if (declared && nd(s, df, dn)->kind == OZNI_N_Enum) {
    bool found = false;
    for (ozni_index c = nd(s, df, dn)->first; vn->kind == OZNI_N_Name && c != 0; c = nd(s, df, c)->next) {
      found = found || (nd(s, df, c)->kind == OZNI_N_Value && nd(s, df, c)->text == vn->text);
    }
    if (!found) {
      ozni_str args[2] = {S(s, bn->text), src_text(s, vfile, vn)};
      diag_node(s, OZNI_D_TYP_axisValue, vfile, vn, args, 2);
      return false;
    }
  }
  return true;
}

static bool kind_has(sema *s, ozni_index kfile, ozni_index knode, ozni_index rfile, const ozni_node *req,
                     uint32_t depth) {
  if (depth > 16) {
    return false;
  }
  ozni_index rargs = 0;
  for (ozni_index c = req->first; c != 0; c = nd(s, rfile, c)->next) {
    if (nd(s, rfile, c)->kind == OZNI_N_TypeArgs) {
      rargs = nd(s, rfile, c)->first;
    }
  }
  bool bare = false;
  for (ozni_index a = rargs != 0 ? nd(s, rfile, rargs)->first : 0; a != 0; a = nd(s, rfile, a)->next) {
    bare = bare || nd(s, rfile, a)->kind == OZNI_N_BareArg;
  }
  if (nd(s, kfile, knode)->text == req->text && !bare) {
    return true;
  }
  for (ozni_index c = nd(s, kfile, knode)->first; c != 0; c = nd(s, kfile, c)->next) {
    const ozni_node *cn = nd(s, kfile, c);
    if (cn->kind != OZNI_N_TypeRef) {
      continue;
    }
    if (cn->text == req->text) {
      bool all = true;
      for (ozni_index a = rargs != 0 ? nd(s, rfile, rargs)->first : 0; a != 0; a = nd(s, rfile, a)->next) {
        if (nd(s, rfile, a)->kind != OZNI_N_BareArg) {
          continue;
        }
        bool found = false;
        for (ozni_index ta = cn->first; ta != 0; ta = nd(s, kfile, ta)->next) {
          ozni_index alt = nd(s, kfile, ta)->kind == OZNI_N_TypeArgs ? nd(s, kfile, ta)->first : 0;
          for (ozni_index b = alt != 0 ? nd(s, kfile, alt)->first : 0; b != 0; b = nd(s, kfile, b)->next) {
            found = found || nd(s, kfile, b)->text == nd(s, rfile, a)->text;
          }
        }
        all = all && found;
      }
      if (all) {
        return true;
      }
    }
    ozni_index sf, sn;
    if (find_from(s, kfile, cn->text, &sf, &sn) &&
        (nd(s, sf, sn)->kind == OZNI_N_Kind || nd(s, sf, sn)->kind == OZNI_N_Trait ||
         nd(s, sf, sn)->kind == OZNI_N_Vessel) &&
        kind_has(s, sf, sn, rfile, req, depth + 1)) {
      return true;
    }
  }
  return false;
}

static bool spec_search(sema *s, ozni_index kfile, ozni_index knode, ozni_index *sfile, ozni_index *snode,
                        uint32_t depth) {
  if (depth > 16) {
    return false;
  }
  ozni_str name = S(s, nd(s, kfile, knode)->text);
  char buf[128];
  if (name.len + 4 < sizeof buf) {
    ozni_copy(buf, name.p, name.len);
    ozni_copy(buf + name.len, "Spec", 4);
    if (find_from(s, kfile, intern(s, buf, name.len + 4), sfile, snode) && nd(s, *sfile, *snode)->kind == OZNI_N_Type) {
      return true;
    }
  }
  for (ozni_index c = nd(s, kfile, knode)->first; c != 0; c = nd(s, kfile, c)->next) {
    ozni_index tf, tn;
    if (nd(s, kfile, c)->kind == OZNI_N_TypeRef && find_from(s, kfile, nd(s, kfile, c)->text, &tf, &tn) &&
        (nd(s, tf, tn)->kind == OZNI_N_Kind || nd(s, tf, tn)->kind == OZNI_N_Trait) &&
        spec_search(s, tf, tn, sfile, snode, depth + 1)) {
      return true;
    }
  }
  return false;
}

static void spec_for(sema *s, ozni_index kfile, ozni_index knode, ozni_index *sfile, ozni_index *snode) {
  if (spec_search(s, kfile, knode, sfile, snode, 0)) {
    return;
  }
  const char *fallback = nd(s, kfile, knode)->kind == OZNI_N_Vessel ? LANG(VesselSpec) : LANG(EquipmentSpec);
  if (!find_from(s, kfile, intern(s, fallback, strlen(fallback)), sfile, snode)) {
    *snode = 0;
  }
}

static bool entry_states(sema *s, const kentry *e, ozni_index name) {
  ozni_index ff, fn;
  for (ozni_index c = e->vnode != 0 ? nd(s, e->vfile, e->vnode)->first : 0; c != 0; c = nd(s, e->vfile, c)->next) {
    const ozni_node *cn = nd(s, e->vfile, c);
    if (cn->kind == OZNI_N_Entry && cn->text == name && cn->first != 0) {
      return true;
    }
  }
  return e->snode != 0 && type_field(s, e->sfile, e->snode, name, &ff, &fn, 0) && field_default(s, ff, fn) != 0;
}

static bool entry_field(sema *s, const kentry *e, const char *fname, ozni_qty *out) {
  ozni_index name = intern(s, fname, strlen(fname));
  ozni_index ff, fn;
  bool typed = e->snode != 0 && type_field(s, e->sfile, e->snode, name, &ff, &fn, 0) &&
               field_type_node(s, ff, fn) != 0;
  for (ozni_index c = e->vnode != 0 ? nd(s, e->vfile, e->vnode)->first : 0; c != 0; c = nd(s, e->vfile, c)->next) {
    const ozni_node *cn = nd(s, e->vfile, c);
    if (cn->kind == OZNI_N_Entry && cn->text == name && cn->first != 0) {
      return typed ? typed_qty(s, e->vfile, cn->first, ff, field_type_node(s, ff, fn), out)
                   : value_qty(s, e->vfile, cn->first, out);
    }
  }
  ozni_index def = typed ? field_default(s, ff, fn) : 0;
  return def != 0 && typed_qty(s, ff, def, ff, field_type_node(s, ff, fn), out);
}

static bool entry_kind(sema *s, ozni_index vfile, ozni_index kind_name, ozni_index *kf, ozni_index *kn) {
  return find_from(s, vfile, kind_name, kf, kn) &&
         (nd(s, *kf, *kn)->kind == OZNI_N_Kind || nd(s, *kf, *kn)->kind == OZNI_N_Vessel);
}

static void check_entry(sema *s, ozni_index vfile, ozni_index vnode) {
  ozni_index kf, kn, sf, sn;
  if (nd(s, vfile, vnode)->kind != OZNI_N_Construct || !entry_kind(s, vfile, nd(s, vfile, vnode)->text, &kf, &kn)) {
    return;
  }
  spec_for(s, kf, kn, &sf, &sn);
  for (ozni_index c = sn != 0 ? nd(s, vfile, vnode)->first : 0; c != 0; c = nd(s, vfile, c)->next) {
    const ozni_node *cn = nd(s, vfile, c);
    ozni_index ff, fn;
    if (cn->kind == OZNI_N_Entry && !type_field(s, sf, sn, cn->text, &ff, &fn, 0)) {
      ozni_str args[2] = {S(s, nd(s, vfile, vnode)->text), S(s, cn->text)};
      diag_node(s, OZNI_D_NAM_unknownArgument, vfile, cn, args, 2);
    } else if (cn->kind == OZNI_N_Entry && cn->first != 0 && field_type_node(s, ff, fn) != 0) {
      check_value(s, vfile, cn->first, ff, field_type_node(s, ff, fn), cn->text);
    }
  }
}

static bool entry_section(const sema *s, ozni_index file, ozni_index section) {
  ozni_str name = S(s, nd(s, file, section)->text);
  return nd(s, file, section)->kind == OZNI_N_Section &&
         (str_is(name, "places") || str_is(name, "tools") || str_is(name, "tableware"));
}

static void check_kitchens(sema *s) {
  for (ozni_index mi = 0; mi < ozni_table_count(s->pr->modules); mi++) {
    const ozni_module *m = mod_at(s, mi);
    if (m->is_std) {
      continue;
    }
    s->mod = mi;
    for (ozni_index d = nd(s, m->file, m->root)->first; d != 0; d = nd(s, m->file, d)->next) {
      bool own = ozni_config_decl(s->c, &s->pr->asts[m->file], d, OZNI_N_Kitchen) != 0 &&
                 !ozni_config_copied(s->pr, m->file, d);
      for (ozni_index sec = own ? nd(s, m->file, d)->first : 0; sec != 0; sec = nd(s, m->file, sec)->next) {
        for (ozni_index f = entry_section(s, m->file, sec) ? nd(s, m->file, sec)->first : 0; f != 0;
             f = nd(s, m->file, f)->next) {
          if (nd(s, m->file, f)->kind == OZNI_N_Field && nd(s, m->file, f)->first != 0) {
            check_entry(s, m->file, nd(s, m->file, f)->first);
          }
        }
      }
    }
  }
}

static void add_entry(sema *s, ozni_index name, ozni_index vfile, ozni_index vnode, ozni_index kind_name) {
  ozni_index kf, kn;
  if (!entry_kind(s, vfile, kind_name, &kf, &kn)) {
    return;
  }
  kentry e = {name, kf, kn, vfile, vnode, 0, 0};
  spec_for(s, kf, kn, &e.sfile, &e.snode);
  if (!ozni_table_push(s->kentries, &e, nullptr)) {
    s->c->oom = true;
  }
}

static void load_kitchen(sema *s) {
  ozni_index kf = s->kfile, kn = s->knode;
  for (ozni_index sec = nd(s, kf, kn)->first; sec != 0; sec = nd(s, kf, sec)->next) {
    if (!entry_section(s, kf, sec)) {
      continue;
    }
    for (ozni_index f = nd(s, kf, sec)->first; f != 0; f = nd(s, kf, f)->next) {
      const ozni_node *fn = nd(s, kf, f);
      const ozni_node *v = fn->kind == OZNI_N_Field && fn->first != 0 ? nd(s, kf, fn->first) : nullptr;
      if (v != nullptr && v->kind == OZNI_N_Construct) {
        add_entry(s, fn->text, kf, fn->first, v->text);
      } else if (v != nullptr && v->kind == OZNI_N_Name) {
        add_entry(s, fn->text, kf, 0, v->text);
      }
    }
  }
  ozni_index tf, tn, pf, pn;
  if (!find_def(s, named(s, LANG(Kitchen)), &tf, &tn) || !type_field(s, tf, tn, intern(s, "places", 6), &pf, &pn, 0)) {
    return;
  }
  ozni_index rec = field_type_node(s, pf, pn);
  for (ozni_index c = rec != 0 ? nd(s, pf, rec)->first : 0; c != 0; c = nd(s, pf, c)->next) {
    const ozni_node *cn = nd(s, pf, c);
    ozni_index def = cn->kind == OZNI_N_TypeField ? field_default(s, pf, c) : 0;
    bool present = false;
    for (ozni_index k = 0; k < ozni_table_count(s->kentries); k++) {
      present = present || ((const kentry *)ozni_table_get(s->kentries, k))->name == cn->text;
    }
    if (!present && def != 0 && nd(s, pf, def)->kind == OZNI_N_Name) {
      add_entry(s, cn->text, pf, 0, nd(s, pf, def)->text);
    }
  }
}

static ozni_index config_decl(const sema *s, ozni_index file, ozni_index item, ozni_node_kind kind) {
  return ozni_config_decl(s->c, &s->pr->asts[file], item, kind);
}

static ozni_index block_value(const sema *s, ozni_index file, ozni_index block, ozni_index id) {
  ozni_index found = 0;
  for (ozni_index c = block != 0 ? nd(s, file, block)->first : 0; c != 0; c = nd(s, file, c)->next) {
    if (nd(s, file, c)->kind == OZNI_N_Field && nd(s, file, c)->text == id) {
      found = nd(s, file, c)->first;
    }
  }
  return found;
}

static bool only_flags(const sema *s) { return s->oflags == s->onode && s->offile == s->ofile; }

static ozni_index options_value(const sema *s, ozni_index id, ozni_index *file) {
  ozni_index flag = block_value(s, s->offile, s->oflags, id);
  *file = flag != 0 ? s->offile : s->ofile;
  return flag != 0 || only_flags(s) ? flag : block_value(s, s->ofile, s->onode, id);
}

static ozni_index diners_list(sema *s, uint32_t *count) {
  ozni_index file = s->ofile;
  ozni_index list = s->onode != 0 ? options_value(s, intern(s, "diners", 6), &file) : 0;
  *count = 0;
  if (list == 0 || file != s->ofile || nd(s, s->ofile, list)->kind != OZNI_N_List) {
    return 0;
  }
  for (ozni_index p = nd(s, s->ofile, list)->first; p != 0; p = nd(s, s->ofile, p)->next) {
    ozni_node_kind k = nd(s, s->ofile, p)->kind;
    if (k != OZNI_N_Construct && k != OZNI_N_Record) {
      *count = 0;
      return 0;
    }
    ++*count;
  }
  return *count != 0 ? list : 0;
}

// An options block of a source can be passed a second time as "<options>", at the same line and
// column and with the flags appended, so a position in it is reported in the source that holds the
// same block there.
static void diag_options(sema *s, ozni_diag_id id, const ozni_node *n, const ozni_str *args, uint16_t nargs) {
  const ozni_source *given = &s->c->srcs[s->ofile];
  const ozni_node *flags = s->oflags != 0 && s->offile == s->ofile ? nd(s, s->ofile, s->oflags) : nullptr;
  bool flagged = flags != nullptr && flags->span.start <= n->span.start && n->span.end <= flags->span.end;
  const ozni_node *block = flagged ? flags : nd(s, s->ofile, s->onode);
  uint32_t from = block->span.start, size = block->span.end - from, line = 0, column = from, at = from;
  for (uint32_t i = 0; i < from; i++) {
    if (given->text[i] == '\n') {
      line++;
      column = from - i - 1;
    }
  }
  ozni_index file = s->ofile;
  for (size_t f = 0; f < s->c->nsrcs; f++) {
    const ozni_source *src = &s->c->srcs[f];
    size_t start = 0;
    uint32_t seen = 0;
    while (seen < line && start < src->len) {
      seen += src->text[start++] == '\n' ? 1 : 0;
    }
    if (f != s->ofile && seen == line && start + column + size <= src->len &&
        memcmp(src->text + start + column, given->text + from, size) == 0) {
      file = (ozni_index)f;
      at = (uint32_t)(start + column);
    }
  }
  diag_once_at(s, id, file, n->span.start - from + at, n->span.end - from + at, args, nargs);
}

static bool check_operand(sema *s, ozni_index tfile, ozni_index node, ozni_qty *out) {
  const ozni_node *n = nd(s, tfile, node);
  if (!tick(s, tfile, n)) {
    return false;
  }
  if (n->kind == OZNI_N_Member && n->first != 0 && !tick(s, tfile, nd(s, tfile, n->first))) {
    return false;
  }
  if (n->kind == OZNI_N_Member && n->first != 0 && nd(s, tfile, n->first)->first != 0 &&
      !tick(s, tfile, nd(s, tfile, nd(s, tfile, n->first)->first))) {
    return false;
  }
  if (n->kind == OZNI_N_Name) {
    ozni_index tf = s->otfile, tn = s->otnode, ff, fn;
    if (tn == 0 || !type_field(s, tf, tn, n->text, &ff, &fn, 0) || field_type_node(s, ff, fn) == 0) {
      return false;
    }
    ozni_index vf;
    ozni_index v = options_value(s, n->text, &vf);
    if (v != 0) {
      return typed_qty(s, vf, v, ff, field_type_node(s, ff, fn), out);
    }
    ozni_index def = field_default(s, ff, fn);
    return def != 0 && typed_qty(s, ff, def, ff, field_type_node(s, ff, fn), out);
  }
  if (n->kind == OZNI_N_Member && n->first != 0) {
    const ozni_node *inner = nd(s, tfile, n->first);
    if (inner->kind == OZNI_N_Member && inner->first != 0 && nd(s, tfile, inner->first)->kind == OZNI_N_Name &&
        str_is(S(s, nd(s, tfile, inner->first)->text), "kitchen")) {
      for (ozni_index k = 0; s->kentries != nullptr && k < ozni_table_count(s->kentries); k++) {
        const kentry *e = ozni_table_get(s->kentries, k);
        if (e->name == inner->text) {
          ozni_str field = S(s, n->text);
          char buf[64];
          if (field.len >= sizeof buf) {
            return false;
          }
          ozni_copy(buf, field.p, field.len);
          buf[field.len] = '\0';
          return entry_field(s, e, buf, out);
        }
      }
    }
    return false;
  }
  return value_qty(s, tfile, node, out);
}

static bool refers_kitchen(const sema *s, ozni_index file, ozni_index node) {
  const ozni_node *n = nd(s, file, node);
  if (n->kind == OZNI_N_Name && str_is(S(s, n->text), "kitchen")) {
    return true;
  }
  for (ozni_index c = n->first; c != 0; c = nd(s, file, c)->next) {
    if (refers_kitchen(s, file, c)) {
      return true;
    }
  }
  return false;
}

static void run_checks(sema *s, ozni_index tfile, ozni_index tnode, uint32_t depth) {
  if (depth > 16) {
    return;
  }
  for (ozni_index c = nd(s, tfile, tnode)->first; c != 0; c = nd(s, tfile, c)->next) {
    ozni_index sf, sn;
    if (nd(s, tfile, c)->kind == OZNI_N_TypeRef && find_from(s, tfile, nd(s, tfile, c)->text, &sf, &sn) &&
        nd(s, sf, sn)->kind == OZNI_N_Type) {
      run_checks(s, sf, sn, depth + 1);
    }
  }
  for (ozni_index c = nd(s, tfile, tnode)->first; c != 0; c = nd(s, tfile, c)->next) {
    const ozni_node *cn = nd(s, tfile, c);
    const ozni_node *expr = cn->kind == OZNI_N_Check && cn->first != 0 ? nd(s, tfile, cn->first) : nullptr;
    if (expr == nullptr || expr->kind != OZNI_N_Binary || (refers_kitchen(s, tfile, cn->first) && s->knode == 0) ||
        !tick(s, tfile, expr)) {
      continue;
    }
    ozni_qty l, r;
    if (!check_operand(s, tfile, expr->first, &l) || !check_operand(s, tfile, nd(s, tfile, expr->first)->next, &r)) {
      continue;
    }
    int count = dim_named(s, LANG(Count));
    if (count >= 0 && dimensionless(r.d) && l.d.e[count] == 1) {
      r.d = l.d;
    } else if (count >= 0 && dimensionless(l.d) && r.d.e[count] == 1) {
      l.d = r.d;
    }
    if (!dims_equal(l.d, r.d)) {
      continue;
    }
    ozni_str op = S(s, expr->text);
    int lo = ozni_rat_cmp(l.v.hi, r.v.lo), hi = ozni_rat_cmp(l.v.lo, r.v.hi);
    bool holds = str_is(op, "<=") ? lo <= 0 : str_is(op, "<") ? lo < 0 : str_is(op, ">=") ? hi >= 0
               : str_is(op, ">") ? hi > 0 : true;
    if (holds) {
      continue;
    }
    ozni_diag_id id;
    ozni_str code = S(s, cn->text2);
    bool user = tfile < s->c->nuser;
    if (cn->text2 == 0 || (!user && !ozni_diag_lookup(code.p, code.len, &id))) {
      continue;
    }
    const ozni_node *on = nd(s, s->ofile, s->onode);
    diag(s, user ? OZNI_D_TYP_type : id, s->ofile, on->name_start, on->name_end, nullptr, 0);
    if (user && ozni_table_count(s->c->diags) > 0) {
      ozni_diag *d = ozni_table_at(s->c->diags, ozni_table_count(s->c->diags) - 1);
      ozni_buf b = {.a = s->c->allocator};
      if (s->pr->root_pkg != NONE) {
        const ozni_package *pkg = ozni_table_get(s->pr->packages, s->pr->root_pkg);
        ozni_str pname = S(s, pkg->name);
        ozni_buf_put(&b, pname.p, pname.len);
        ozni_buf_puts(&b, ":");
      }
      ozni_buf_put(&b, code.p, code.len);
      if (b.failed) {
        s->c->oom = true;
      } else {
        d->code_text = intern(s, b.p, b.len) + 1;
        d->name_text = cn->text + 1;
      }
      ozni_buf_discard(&b);
    }
    ozni_str sev = S(s, cn->text3);
    uint32_t nd_count = ozni_table_count(s->c->diags);
    if (nd_count > 0) {
      ozni_diag *d = ozni_table_at(s->c->diags, nd_count - 1);
      d->severity = str_is(sev, "warn") ? OZNI_SEV_WARNING : str_is(sev, "info") ? OZNI_SEV_INFO : OZNI_SEV_ERROR;
    }
  }
}

static ozni_index find_config(sema *s, const char *name, ozni_node_kind kind) {
  if (name == nullptr) {
    return 0;
  }
  bool by_file = name[0] == '<';
  ozni_index id = intern(s, name, strlen(name)), found = 0;
  for (ozni_index mi = 0; mi < ozni_table_count(s->pr->modules); mi++) {
    const ozni_module *m = mod_at(s, mi);
    if (m->is_std || (by_file && ozni_strcmp(s->c->srcs[m->file].path, name) != 0)) {
      continue;
    }
    for (ozni_index c = nd(s, m->file, m->root)->first; c != 0; c = nd(s, m->file, c)->next) {
      ozni_index decl = config_decl(s, m->file, c, kind);
      if (decl == 0 || (!by_file && nd(s, m->file, decl)->text != id)) {
        continue;
      }
      if (found == 0) {
        s->mod = mi;
        found = decl;
      }
      if (by_file && kind == OZNI_N_Options && (decl != found || str_is(S(s, nd(s, m->file, decl)->text), "cli"))) {
        s->oflags = decl;
      }
    }
  }
  if (found == 0) {
    ozni_str arg = {name, (uint32_t)strlen(name)};
    diag(s, OZNI_D_NAM_undefined, 0, 0, 0, &arg, 1);
  }
  return found;
}

static bool listed_twice(sema *s, const ozni_index *lists, uint32_t in, ozni_index item, bool *second) {
  bool twice = false;
  for (uint32_t k = 0; k < 3; k++) {
    for (ozni_index v = k != in && lists[k] != 0 ? nd(s, s->ofile, lists[k])->first : 0; v != 0;
         v = nd(s, s->ofile, v)->next) {
      const ozni_node *vn = nd(s, s->ofile, v), *written = nd(s, s->ofile, item);
      if (vn->kind == OZNI_N_String && written->kind == OZNI_N_String && vn->text == written->text) {
        twice = true;
        *second = *second || vn->span.start < written->span.start;
      }
    }
  }
  return twice;
}

static void options_levels(sema *s) {
  ozni_index sf;
  ozni_index strict = options_value(s, intern(s, "strict", 6), &sf);
  if (!s->c->set.strict && strict != 0 && nd(s, sf, strict)->kind == OZNI_N_Name) {
    s->c->set.strict = str_is(S(s, nd(s, sf, strict)->text), LANG_OF(StrictMode, on));
  }
  static const char *const fields[] = {"allow", "warn", "deny"};
  static const uint8_t kinds[] = {OZNI_LEVEL_ALLOW, OZNI_LEVEL_WARN, OZNI_LEVEL_DENY};
  const ozni_index blocks[2] = {only_flags(s) ? 0 : s->onode, s->oflags}, files[2] = {s->ofile, s->offile};
  uint32_t total = 0;
  ozni_index lists[6];
  for (uint32_t k = 0; k < 6; k++) {
    ozni_index f = files[k / 3];
    lists[k] = block_value(s, f, blocks[k / 3], intern(s, fields[k % 3], strlen(fields[k % 3])));
    for (ozni_index v = lists[k] != 0 ? nd(s, f, lists[k])->first : 0; v != 0; v = nd(s, f, v)->next) {
      total++;
    }
  }
  if (total == 0) {
    return;
  }
  const char **names = ozni_arena_alloc(s->c->arena, (total + s->c->set.nlevels) * sizeof *names);
  uint8_t *levels = ozni_arena_alloc(s->c->arena, total + s->c->set.nlevels);
  if (names == nullptr || levels == nullptr) {
    s->c->oom = true;
    return;
  }
  size_t n = 0;
  for (uint32_t k = 0; k < 6; k++) {
    ozni_index f = files[k / 3];
    for (ozni_index v = lists[k] != 0 ? nd(s, f, lists[k])->first : 0; v != 0; v = nd(s, f, v)->next) {
      if (nd(s, f, v)->kind != OZNI_N_String) {
        continue;
      }
      ozni_str text = S(s, nd(s, f, v)->text);
      bool second = false;
      if (k < 3 && listed_twice(s, lists, k, v, &second)) {
        ozni_str args[2] = {S(s, nd(s, s->otfile, s->otnode)->text), text};
        if (second) {
          diag_node(s, OZNI_D_NAM_duplicateArgument, f, nd(s, f, v), args, 2);
        }
        continue;
      }
      char *copy = ozni_arena_alloc(s->c->arena, text.len + 1);
      if (copy == nullptr) {
        s->c->oom = true;
        return;
      }
      ozni_copy(copy, text.p, text.len);
      copy[text.len] = '\0';
      names[n] = copy;
      levels[n++] = kinds[k % 3];
    }
  }
  for (size_t k = 0; k < s->c->set.nlevels; k++, n++) {
    names[n] = s->c->set.level_names[k];
    levels[n] = s->c->set.level_kinds[k];
  }
  s->c->set.level_names = names;
  s->c->set.level_kinds = levels;
  s->c->set.nlevels = n;
}

static void options_estimates(sema *s) {
  ozni_index ef;
  ozni_index mode = options_value(s, intern(s, "estimates", 9), &ef);
  if (s->c->set.estimates == OZNI_ESTIMATES_FIELD && mode != 0 && nd(s, ef, mode)->kind == OZNI_N_Name) {
    s->c->est.on = !str_is(S(s, nd(s, ef, mode)->text), LANG_OF(EstimatesMode, off));
  }
}

static bool level_field(sema *s, ozni_index name) {
  ozni_str field = S(s, name);
  return str_is(field, "allow") || str_is(field, "warn") || str_is(field, "deny");
}

static void check_levels(sema *s, ozni_index file, ozni_index list) {
  if (nd(s, file, list)->kind != OZNI_N_List) {
    sort_mismatch(s, "List", file, list);
    return;
  }
  for (ozni_index v = nd(s, file, list)->first; v != 0; v = nd(s, file, v)->next) {
    if (nd(s, file, v)->kind != OZNI_N_String) {
      sort_mismatch(s, "String", file, v);
    }
  }
}

static void check_options(sema *s, ozni_index file, ozni_index block) {
  ozni_index tf = s->otfile, tn = s->otnode;
  for (ozni_index c = block != 0 ? nd(s, file, block)->first : 0; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *cn = nd(s, file, c);
    ozni_index ff, fn;
    if (cn->kind == OZNI_N_Field && !type_field(s, tf, tn, cn->text, &ff, &fn, 0)) {
      ozni_str args[2] = {S(s, nd(s, tf, tn)->text), S(s, cn->text)};
      diag_node(s, OZNI_D_NAM_unknownArgument, file, cn, args, 2);
    }
    if (cn->kind == OZNI_N_Field && cn->first != 0 && level_field(s, cn->text)) {
      check_levels(s, file, cn->first);
    } else if (cn->kind == OZNI_N_Field && cn->first != 0 && type_field(s, tf, tn, cn->text, &ff, &fn, 0) &&
               field_type_node(s, ff, fn) != 0) {
      if (!check_value(s, file, cn->first, ff, field_type_node(s, ff, fn), cn->text) &&
          str_is(S(s, cn->text), "servings")) {
        s->options_servings_bad = true;
      }
      for (ozni_index a = nd(s, ff, fn)->first; s->knode == 0 && a != 0; a = nd(s, ff, a)->next) {
        const ozni_node *an = nd(s, ff, a);
        if (an->kind == OZNI_N_Annotation && str_is(S(s, an->text), "needs") && an->first != 0 &&
            str_is(S(s, nd(s, ff, an->first)->text), "kitchen")) {
          ozni_str arg = S(s, cn->text);
          diag_node(s, OZNI_D_TYP_optionLevel, file, nd(s, file, cn->first), &arg, 1);
        }
      }
    }
    static const char *const conditions[] = {"servings", "cooks", "serveAt", "cleanup", "prefer"};
    for (uint32_t k = 0; cn->kind == OZNI_N_Field && s->level < 1 && k < 5; k++) {
      s->level = str_is(S(s, cn->text), conditions[k]) ? 1 : s->level;
    }
  }
}

static void check_picks(sema *s) {
  uint32_t diners;
  ozni_index list = diners_list(s, &diners);
  for (ozni_index p = list != 0 ? nd(s, s->ofile, list)->first : 0; p != 0; p = nd(s, s->ofile, p)->next) {
    for (ozni_index e = nd(s, s->ofile, p)->first; e != 0; e = nd(s, s->ofile, e)->next) {
      const ozni_node *en = nd(s, s->ofile, e);
      if (en->kind != OZNI_N_Entry || !str_is(S(s, en->text), "picks") || en->first == 0) {
        continue;
      }
      for (ozni_index v = nd(s, s->ofile, en->first)->first; v != 0; v = nd(s, s->ofile, v)->next) {
        const ozni_node *vn = nd(s, s->ofile, v);
        if (vn->kind == OZNI_N_Name && !defined_anywhere(s, vn->text)) {
          ozni_str arg = S(s, vn->text);
          diag_options(s, OZNI_D_NAM_undefined, vn, &arg, 1);
        }
      }
    }
  }
}

static void setup_configs(sema *s) {
  s->kentries = ozni_table_new(s->c->arena, sizeof(kentry));
  if (s->kentries == nullptr) {
    s->c->oom = true;
    return;
  }
  s->knode = find_config(s, s->c->set.kitchen, OZNI_N_Kitchen);
  s->kfile = mod_at(s, s->mod)->file;
  if (s->knode != 0) {
    load_kitchen(s);
    s->level = 2;
  }
  s->onode = find_config(s, s->c->set.options, OZNI_N_Options);
  s->ofile = s->offile = mod_at(s, s->mod)->file;
  if (s->onode != 0 && s->c->set.flags != nullptr) {
    ozni_index mod = s->mod;
    s->oflags = find_config(s, s->c->set.flags, OZNI_N_Options);
    s->offile = mod_at(s, s->mod)->file;
    s->mod = mod;
  }
  ozni_index tf, tn;
  ozni_index annot = s->onode != 0 ? nd(s, s->ofile, s->onode)->first : 0;
  bool typed = annot != 0 && nd(s, s->ofile, annot)->kind == OZNI_N_TypeRef &&
               find_from(s, s->ofile, nd(s, s->ofile, annot)->text, &tf, &tn) && nd(s, tf, tn)->kind == OZNI_N_Type;
  if (s->onode == 0 || (!typed && !find_def(s, named(s, LANG(Options)), &tf, &tn))) {
    return;
  }
  s->otfile = tf;
  s->otnode = tn;
  options_levels(s);
  options_estimates(s);
  if (!only_flags(s) && s->level < 1) {
    s->level = 1;
  }
  check_options(s, s->ofile, s->onode);
  check_options(s, s->offile, only_flags(s) ? 0 : s->oflags);
  check_picks(s);
  run_checks(s, tf, tn, 0);
}

static value eval_in(sema *s, ozni_index file, ozni_index node, const value *params, const ozni_index *pnames,
                     uint32_t np) {
  ozni_index saved_file = s->file, saved_mod = s->mod;
  ozni_table *saved_scope = s->scope;
  s->scope = ozni_table_new(s->c->arena, sizeof(binding));
  if (s->scope == nullptr) {
    s->c->oom = true;
    s->scope = saved_scope;
    return unknown();
  }
  for (uint32_t k = 0; k < np; k++) {
    binding b = {pnames[k], params[k]};
    if (!ozni_table_push(s->scope, &b, nullptr)) {
      s->c->oom = true;
    }
  }
  bool saved_decl = s->in_decl;
  s->file = file;
  s->mod = mod_at_node(s, file, node);
  s->in_decl = true;
  value v = eval(s, node);
  s->in_decl = saved_decl;
  s->file = saved_file;
  s->mod = saved_mod;
  s->scope = saved_scope;
  return v;
}

static bool req_met(sema *s, ozni_index rfile, ozni_index rnode, const value *params, const ozni_index *pnames,
                    uint32_t np) {
  const ozni_node *req = nd(s, rfile, rnode);
  if (str_is(S(s, req->text), LANG(hands)) || !ozni_uses_sound(s->pr, mod_at_node(s, rfile, rnode), rfile, rnode)) {
    return true;
  }
  for (ozni_index k = 0; k < ozni_table_count(s->kentries); k++) {
    const kentry *e = ozni_table_get(s->kentries, k);
    ozni_qty count;
    if ((entry_field(s, e, "count", &count) && ozni_rat_cmp(count.v.hi, ozni_rat_int(0)) <= 0) ||
        !kind_has(s, e->kfile, e->knode, rfile, req, 0)) {
      continue;
    }
    bool ok = true;
    for (ozni_index ta = req->first; ta != 0; ta = nd(s, rfile, ta)->next) {
      ozni_index alt = nd(s, rfile, ta)->kind == OZNI_N_TypeArgs ? nd(s, rfile, ta)->first : 0;
      for (ozni_index a = alt != 0 ? nd(s, rfile, alt)->first : 0; a != 0; a = nd(s, rfile, a)->next) {
        const ozni_node *an = nd(s, rfile, a);
        if (an->kind != OZNI_N_StateArg || an->first == 0) {
          continue;
        }
        ozni_str field = S(s, an->text);
        bool heated = str_is(field, "heated");
        field = heated ? (ozni_str){"maxTemp", 7} : field;
        char buf[64];
        ozni_qty have;
        if (field.len >= sizeof buf) {
          continue;
        }
        ozni_copy(buf, field.p, field.len);
        buf[field.len] = '\0';
        value need = eval_in(s, rfile, an->first, params, pnames, np);
        if (!entry_field(s, e, buf, &have) || need.kind != V_QTY || !need.q.known || !dims_equal(have.d, need.q.d)) {
          continue;
        }
        if (heated) {
          ok = ok && ozni_rat_cmp(have.v.hi, need.q.v.lo) >= 0;
          continue;
        }
        ozni_str op = S(s, an->text2);
        if ((str_is(op, ">=") && ozni_rat_cmp(have.v.lo, need.q.v.hi) < 0) ||
            (str_is(op, "<=") && ozni_rat_cmp(have.v.hi, need.q.v.lo) > 0)) {
          ok = false;
        }
      }
    }
    if (ok) {
      return true;
    }
  }
  return false;
}

static bool variant_met(sema *s, ozni_index vfile, ozni_index vnode, const value *params, const ozni_index *pnames,
                        uint32_t np) {
  for (ozni_index u = nd(s, vfile, vnode)->first; u != 0; u = nd(s, vfile, u)->next) {
    if (nd(s, vfile, u)->kind != OZNI_N_Uses) {
      continue;
    }
    for (ozni_index r = nd(s, vfile, u)->first; r != 0; r = nd(s, vfile, r)->next) {
      if (nd(s, vfile, r)->kind == OZNI_N_TypeRef && !req_met(s, vfile, r, params, pnames, np)) {
        return false;
      }
    }
  }
  return true;
}

static int str_order(ozni_str x, ozni_str y) {
  size_t m = x.len < y.len ? x.len : y.len;
  int r = memcmp(x.p, y.p, m);
  return r != 0 ? r : (x.len < y.len ? -1 : x.len > y.len ? 1 : 0);
}

static uint32_t action_extends(sema *s, ozni_index afile, ozni_index anode, act_ref *out, uint32_t cap) {
  uint32_t n = 0;
  ozni_str pkgs[64];
  for (ozni_index mi = 0; mi < ozni_table_count(s->pr->modules); mi++) {
    const ozni_module *m = mod_at(s, mi);
    const ozni_package *pkg = m->pkg != NONE ? ozni_table_get(s->pr->packages, m->pkg) : nullptr;
    ozni_str pname = pkg != nullptr ? S(s, pkg->name) : (ozni_str){"", 0};
    for (ozni_index c = nd(s, m->file, m->root)->first; c != 0 && n < cap && n < 64; c = nd(s, m->file, c)->next) {
      ozni_index tf, tn;
      if (nd(s, m->file, c)->kind != OZNI_N_Extend || !find_from(s, m->file, nd(s, m->file, c)->text, &tf, &tn) ||
          tf != afile || tn != anode) {
        continue;
      }
      uint32_t j = n++;
      while (j > 0 && str_order(pkgs[j - 1], pname) > 0) {
        out[j] = out[j - 1];
        pkgs[j] = pkgs[j - 1];
        j--;
      }
      out[j] = (act_ref){m->file, c, 0};
      pkgs[j] = pname;
    }
  }
  return n;
}

static void push_req(sema *s, ozni_index text) {
  for (ozni_index k = 0; k < ozni_table_count(s->reqs); k++) {
    if (*(const ozni_index *)ozni_table_get(s->reqs, k) == text) {
      return;
    }
  }
  if (!ozni_table_push(s->reqs, &text, nullptr)) {
    s->c->oom = true;
  }
}

static void push_uses(sema *s, ozni_index file, ozni_index uses) {
  for (ozni_index c = nd(s, file, uses)->first; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *cn = nd(s, file, c);
    if (cn->kind != OZNI_N_TypeRef || str_is(S(s, cn->text), LANG(hands))) {
      continue;
    }
    ozni_str text = src_text(s, file, cn);
    push_req(s, intern(s, text.p, text.len));
  }
}

static uint32_t variant_list(sema *s, ozni_index afile, ozni_index anode, act_ref *out, uint32_t cap) {
  act_ref ext[16];
  uint32_t n = 0, next = action_extends(s, afile, anode, ext, 16);
  for (uint32_t e = 0; e <= next; e++) {
    ozni_index f = e == 0 ? afile : ext[e - 1].file, d = e == 0 ? anode : ext[e - 1].node;
    for (ozni_index c = nd(s, f, d)->first; c != 0 && n < cap; c = nd(s, f, c)->next) {
      if (nd(s, f, c)->kind == OZNI_N_Variant) {
        out[n++] = (act_ref){f, c, 0};
      }
    }
  }
  return n;
}

static uint32_t duration_params(sema *s, ozni_index afile, ozni_index anode, const ozni_index *pnames, uint32_t np) {
  act_ref holders[33] = {{afile, anode, 0}};
  uint32_t mask = 0, nh = 1 + variant_list(s, afile, anode, holders + 1, 32);
  for (uint32_t h = 0; h < nh; h++) {
    ozni_index t = takes_in(s, holders[h].file, holders[h].node);
    ozni_index expr = t != 0 ? nd(s, holders[h].file, t)->first : 0;
    const ozni_node *e = expr != 0 ? nd(s, holders[h].file, expr) : nullptr;
    for (uint32_t k = 0; e != nullptr && e->kind == OZNI_N_Name && k < np && k < 32; k++) {
      mask |= pnames[k] == e->text ? UINT32_C(1) << k : 0;
    }
  }
  return mask;
}

typedef struct wrule {
  ozni_index file;
  ozni_index node;
  ozni_index after;
  bool fixed;
} wrule;

typedef struct wmark {
  ozni_index irn;
  uint32_t variant;
  ozni_index dirt;
  ozni_index dfile;
  ozni_index dnode;
  ozni_index allergy;
  ozni_index cfile;
  ozni_index cnode;
  ozni_index food;
} wmark;

typedef struct wnode {
  ozni_index irn;
  ozni_index food;
  ozni_index ffile;
  ozni_index fnode;
  ozni_table *derived;
} wnode;

typedef struct pick_range {
  ozni_index first;
  ozni_index end;
  uint64_t people;
} pick_range;

static ozni_index allergen_kind(sema *s, ozni_str text) {
  size_t open = 0;
  while (open < text.len && text.p[open] != '(') {
    open++;
  }
  if (open + 2 > text.len || text.p[text.len - 1] != ')') {
    return 0;
  }
  return intern(s, text.p + open + 1, text.len - open - 2);
}

static uint32_t food_allergens(sema *s, const food *f, ozni_index *out, uint32_t cap) {
  uint32_t n = 0;
  for (ozni_index c = f->file != NONE ? nd(s, f->file, f->node)->first : 0; c != 0 && n < cap;
       c = nd(s, f->file, c)->next) {
    const ozni_node *cn = nd(s, f->file, c);
    if (cn->kind == OZNI_N_TypeRef && str_is(S(s, cn->text), LANG(Allergen))) {
      ozni_index k = allergen_kind(s, src_text(s, f->file, cn));
      if (k != 0) {
        out[n++] = k;
      }
    }
  }
  for (ozni_index d = 0; f->allergens != nullptr && d < ozni_table_count(f->allergens) && n < cap; d++) {
    ozni_index k = *(const ozni_index *)ozni_table_get(f->allergens, d);
    bool dup = false;
    for (uint32_t i = 0; i < n; i++) {
      dup = dup || out[i] == k;
    }
    if (!dup) {
      out[n++] = k;
    }
  }
  for (ozni_index d = 0; f->derived != nullptr && d < ozni_table_count(f->derived) && n < cap; d++) {
    ozni_str text = S(s, *(const ozni_index *)ozni_table_get(f->derived, d));
    if (after_head(text, LANG(Allergen), '(').len > 0) {
      ozni_index k = allergen_kind(s, text);
      bool dup = false;
      for (uint32_t i = 0; i < n; i++) {
        dup = dup || out[i] == k;
      }
      if (k != 0 && !dup) {
        out[n++] = k;
      }
    }
  }
  return n;
}

static void collect_allergens(sema *s, const food *f) {
  ozni_index kinds[16];
  uint32_t n = s->allergens != nullptr ? food_allergens(s, f, kinds, 16) : 0;
  for (uint32_t k = 0; k < n; k++) {
    bool dup = false;
    for (ozni_index i = 0; i < ozni_table_count(s->allergens); i++) {
      dup = dup || *(const ozni_index *)ozni_table_get(s->allergens, i) == kinds[k];
    }
    if (!dup && !ozni_table_push(s->allergens, &kinds[k], nullptr)) {
      s->c->oom = true;
    }
  }
}

static bool food_raw(sema *s, const food *f) {
  ozni_index doneness = named(s, LANG(doneness));
  for (uint32_t k = 0; k < f->naxes; k++) {
    if (f->axes[k].axis == doneness) {
      return f->axes[k].value == 0 || f->axes[k].value == initial_value(s, &f->axes[k]);
    }
  }
  return true;
}

static ozni_index lowest_doneness(sema *s, const food *f) {
  ozni_index doneness = named(s, LANG(doneness)), low = 0;
  int at = 0;
  for (uint32_t i = 0; i < leaves(f); i++) {
    const food *c = leaf(f, i);
    for (uint32_t k = 0; k < c->naxes; k++) {
      int idx = c->axes[k].axis == doneness ? axis_value_index(s, &c->axes[k], c->axes[k].value) : -1;
      if (c->axes[k].axis == doneness && c->axes[k].value != 0 && (low == 0 || idx < at)) {
        low = c->axes[k].value;
        at = idx;
      }
    }
  }
  return low;
}

static ozni_index food_key(sema *s, const food *f) {
  if (f == nullptr) {
    return 0;
  }
  ozni_index low = lowest_doneness(s, f);
  ozni_str type = S(s, f->type), state = low != 0 ? S(s, low) : (ozni_str){"-", 1};
  char buf[256];
  if (type.len + state.len + 1 > sizeof buf) {
    return f->type;
  }
  ozni_copy(buf, type.p, type.len);
  buf[type.len] = '/';
  ozni_copy(buf + type.len + 1, state.p, state.len);
  return intern(s, buf, type.len + 1 + state.len);
}

static void push_mark(sema *s, wmark m) {
  if (!ozni_table_push(s->wmarks, &m, nullptr)) {
    s->c->oom = true;
  }
}

static void dirt_marks(sema *s, wmark base, ozni_index from_file, ozni_index name, const food *f) {
  ozni_index df, dn;
  if (!find_from(s, from_file, name, &df, &dn) || nd(s, df, dn)->kind != OZNI_N_Dirt) {
    return;
  }
  if (f != nullptr && !food_raw(s, f) && decl_has_trait(s, df, dn, named(s, LANG(Hazard)), 0)) {
    return;
  }
  base.dfile = df;
  base.dnode = dn;
  base.dirt = name;
  if (f == nullptr || !decl_has_trait(s, df, dn, named(s, LANG(Allergen)), 0)) {
    push_mark(s, base);
    return;
  }
  ozni_index kinds[16];
  uint32_t n = food_allergens(s, f, kinds, 16);
  ozni_str dname = S(s, name);
  for (uint32_t k = 0; k < n; k++) {
    ozni_str kn = S(s, kinds[k]);
    char buf[256];
    if (dname.len + kn.len + 2 > sizeof buf) {
      continue;
    }
    ozni_copy(buf, dname.p, dname.len);
    buf[dname.len] = '(';
    ozni_copy(buf + dname.len + 1, kn.p, kn.len);
    buf[dname.len + 1 + kn.len] = ')';
    base.dirt = intern(s, buf, dname.len + kn.len + 2);
    base.allergy = kinds[k];
    push_mark(s, base);
  }
}

static void leaves_marks(sema *s, ozni_index irn, uint32_t variant, ozni_index file, ozni_index holder,
                         const value *params, const ozni_index *pnames, uint32_t np) {
  ozni_index field = field_first(s, file, holder, "leaves");
  for (ozni_index item = field != 0 ? nd(s, file, field)->first : 0; item != 0; item = nd(s, file, item)->next) {
    const ozni_node *on = nd(s, file, item);
    if (on->kind != OZNI_N_On || on->first == 0 || nd(s, file, on->first)->next == 0) {
      continue;
    }
    ozni_index what = nd(s, file, on->first)->text;
    wmark base = {.irn = irn, .variant = variant, .cfile = file, .cnode = nd(s, file, on->first)->next};
    const food *f = nullptr;
    for (uint32_t k = 0; k < np; k++) {
      if (pnames[k] == what && params[k].kind == V_FOOD) {
        f = params[k].f;
      }
    }
    if (f == nullptr) {
      base.food = 0;
      for (uint32_t k = 0; k < np && base.food == 0; k++) {
        base.food = params[k].kind == V_FOOD ? food_key(s, params[k].f) : 0;
      }
      dirt_marks(s, base, file, what, nullptr);
      continue;
    }
    base.food = food_key(s, f);
    ozni_index own = f->file != NONE ? field_first(s, f->file, f->node, "leaves") : 0;
    for (ozni_index d = own != 0 ? nd(s, f->file, own)->first : 0; d != 0; d = nd(s, f->file, d)->next) {
      if (nd(s, f->file, d)->kind == OZNI_N_Name) {
        dirt_marks(s, base, f->file, nd(s, f->file, d)->text, f);
      }
    }
  }
}

static void wash_record(sema *s, ozni_index irn, ozni_index afile, ozni_index anode, const act_ref *vars,
                        uint32_t nv, const value *params, const ozni_index *pnames, uint32_t np) {
  if (s->wmarks == nullptr || s->wnodes == nullptr || irn == 0) {
    return;
  }
  const food *in = nullptr;
  for (uint32_t k = 0; k < np && in == nullptr; k++) {
    in = params[k].kind == V_FOOD ? params[k].f : nullptr;
  }
  wnode w = {irn, food_key(s, in), in != nullptr ? in->file : NONE, in != nullptr ? in->node : 0,
             in != nullptr ? in->derived : nullptr};
  if (!ozni_table_push(s->wnodes, &w, nullptr)) {
    s->c->oom = true;
  }
  if (nv == 0) {
    leaves_marks(s, irn, UINT32_MAX, afile, anode, params, pnames, np);
  }
  for (uint32_t k = 0; k < nv; k++) {
    leaves_marks(s, irn, k, vars[k].file, vars[k].node, params, pnames, np);
  }
}

static ozni_index ir_record_call(sema *s, const ozni_node *act, ozni_index afile, ozni_index anode,
                                 const value *params, const ozni_index *pnames, uint32_t np, const food *out,
                                 food *const *outs, uint32_t nouts) {
  if (!ir_on(s)) {
    return 0;
  }
  act_ref vars[32];
  uint32_t nv = variant_list(s, afile, anode, vars, 32);
  ozni_ir_node node = {.kind = nv > 0 ? OZNI_IR_CHOOSE : OZNI_IR_OP, .label = act->text,
                       .time_unknown = s->step_time_unknown,
                       .first_input = ozni_table_count(s->ir.inputs), .first_req = ozni_table_count(s->ir.reqs),
                       .first_variant = ozni_table_count(s->ir.variants), .nvariants = nv};
  ozni_buf b = {.a = s->c->allocator};
  for (uint32_t k = 0; k < np; k++) {
    if (params[k].kind == V_FOOD && params[k].f != nullptr) {
      ozni_buf_puts(&b, node.ninputs == 0 ? " " : ", ");
      ir_put_ref(s, &b, params[k].f);
      node.ninputs++;
    }
  }
  for (uint32_t k = 0; k < np; k++) {
    if (params[k].kind == V_QTY || params[k].kind == V_ENUM || params[k].kind == V_STR || params[k].kind == V_BOOL ||
        params[k].unstated) {
      ozni_str nm = S(s, pnames[k]);
      ozni_buf_puts(&b, " ");
      ozni_buf_put(&b, nm.p, nm.len);
      ozni_buf_puts(&b, "=");
      put_value(s, &b, &params[k]);
    }
  }
  if (s->until_text != 0) {
    ozni_str ut = S(s, s->until_text);
    ozni_buf_puts(&b, " until=");
    ozni_buf_put(&b, ut.p, ut.len);
  }
  node.file = s->ir_call_file;
  node.src = s->ir_call_node;
  ozni_buf_puts(&b, " :");
  bool first = true;
  for (uint32_t k = 0; k < np; k++) {
    if (params[k].kind == V_FOOD && params[k].f != nullptr) {
      ozni_buf_puts(&b, first ? " " : ", ");
      put_food_type(s, &b, params[k].f);
      first = false;
    }
  }
  if (out != nullptr) {
    ozni_buf_puts(&b, " -> ");
    put_food_line(s, &b, out);
  } else if (nouts > 0) {
    ozni_buf_puts(&b, " -> (");
    for (uint32_t k = 0; k < nouts; k++) {
      ozni_buf_puts(&b, k == 0 ? "" : ", ");
      put_food_line(s, &b, outs[k]);
    }
    ozni_buf_puts(&b, ")");
  }
  if (nv == 0) {
    ozni_buf_puts(&b, " [");
    ir_put_uses(s, &b, afile, anode, 0, 0, params, pnames, np, &node.time_lo, &node.time_hi, &node.unattended,
                &node.nreqs, &node.provisional);
    ozni_buf_puts(&b, "]");
  } else {
    ozni_buf_puts(&b, " { ");
    for (uint32_t k = 0; k < nv; k++) {
      ozni_ir_variant v = {.name = nd(s, vars[k].file, vars[k].node)->text, .first_req = ozni_table_count(s->ir.reqs)};
      ozni_str vn = S(s, v.name);
      ozni_buf_puts(&b, k == 0 ? "" : " | ");
      ozni_buf_put(&b, vn.p, vn.len);
      ozni_buf_puts(&b, " [");
      ir_put_uses(s, &b, vars[k].file, vars[k].node, afile, anode, params, pnames, np, &v.time_lo, &v.time_hi,
                  &v.unattended, &v.nreqs, &v.provisional);
      ozni_buf_puts(&b, "]");
      if (!ozni_table_push(s->ir.variants, &v, nullptr)) {
        s->c->oom = true;
      }
    }
    ozni_buf_puts(&b, " }");
  }
  node.text = ir_text(s, &b);
  ozni_index at = ir_add(s, node);
  if (s->until_marks == nullptr) {
    s->until_marks = ozni_table_new(s->c->arena, sizeof(until_mark));
  }
  until_mark um = {at, s->until_axis, s->until_text != 0 ? s->until_value : 0, s->until_food};
  if (s->until_marks == nullptr || !ozni_table_push(s->until_marks, &um, nullptr)) {
    s->c->oom = true;
  }
  wash_record(s, at, afile, anode, vars, nv, params, pnames, np);
  meta_push(s, at, out, params, pnames, np);
  return at;
}

static void name_span(const ozni_node *n, ozni_str name, uint32_t *start, uint32_t *end);

static bool small_tool(sema *s, ozni_index name) {
  ozni_index pf, pn;
  if (!find_def(s, named(s, LANG(smallTools)), &pf, &pn) || nd(s, pf, pn)->first == 0 ||
      nd(s, pf, nd(s, pf, pn)->first)->kind != OZNI_N_List) {
    return false;
  }
  for (ozni_index v = nd(s, pf, nd(s, pf, pn)->first)->first; v != 0; v = nd(s, pf, v)->next) {
    if (nd(s, pf, v)->text == name) {
      return true;
    }
  }
  return false;
}

static void assume_small(sema *s, ozni_index name) {
  if (s->small_seen == nullptr || s->dish_node == 0) {
    return;
  }
  for (ozni_index k = 0; k < ozni_table_count(s->small_seen); k++) {
    if (*(const ozni_index *)ozni_table_get(s->small_seen, k) == name) {
      return;
    }
  }
  if (!ozni_table_push(s->small_seen, &name, nullptr)) {
    s->c->oom = true;
    return;
  }
  const ozni_node *dish = nd(s, s->dish_file, s->dish_node);
  uint32_t start, end;
  name_span(dish, S(s, dish->text), &start, &end);
  ozni_str arg = S(s, name);
  diag(s, OZNI_D_ASM_smallToolsAssumed, s->dish_file, start, end, &arg, 1);
}

static void note_requirements(sema *s, ozni_index file, const ozni_node *call, ozni_index afile, ozni_index anode,
                              const value *params, const ozni_index *pnames, uint32_t np) {
  act_ref vars[32];
  uint32_t nv = variant_list(s, afile, anode, vars, 32);
  if (nv == 0) {
    for (ozni_index c = nd(s, afile, anode)->first; c != 0; c = nd(s, afile, c)->next) {
      if (nd(s, afile, c)->kind != OZNI_N_Uses) {
        continue;
      }
      push_uses(s, afile, c);
      for (ozni_index r = nd(s, afile, c)->first; s->knode != 0 && r != 0; r = nd(s, afile, r)->next) {
        if (nd(s, afile, r)->kind == OZNI_N_TypeRef && !req_met(s, afile, r, params, pnames, np)) {
          ozni_str arg = src_text(s, afile, nd(s, afile, r));
          if (small_tool(s, nd(s, afile, r)->text)) {
            assume_small(s, nd(s, afile, r)->text);
          } else {
            diag_node(s, OZNI_D_KIT_requiresUnmet, file, call, &arg, 1);
          }
        }
      }
    }
    return;
  }
  uint32_t usable = 0;
  for (uint32_t k = 0; k < nv; k++) {
    if (s->knode == 0 || variant_met(s, vars[k].file, vars[k].node, params, pnames, np)) {
      usable |= 1u << k;
    }
  }
  if (s->knode == 0 && s->entry_dish && nv > 1) {
    ozni_buf b = {.a = s->c->allocator};
    for (uint32_t k = 1; k < nv; k++) {
      ozni_buf_puts(&b, k == 1 ? "" : ", ");
      ozni_str v = S(s, nd(s, vars[k].file, vars[k].node)->text);
      ozni_buf_put(&b, v.p, v.len);
    }
    if (b.failed) {
      s->c->oom = true;
    } else {
      ozni_str args[3] = {S(s, nd(s, afile, anode)->text), S(s, nd(s, vars[0].file, vars[0].node)->text),
                          {b.p, (uint32_t)b.len}};
      diag_node(s, OZNI_D_ASM_firstVariant, file, call, args, 3);
    }
    ozni_buf_discard(&b);
  }
  if (usable == 0) {
    ozni_buf b = {.a = s->c->allocator};
    for (uint32_t k = 0; k < nv; k++) {
      ozni_buf_puts(&b, k == 0 ? "" : ", ");
      ozni_str v = S(s, nd(s, vars[k].file, vars[k].node)->text);
      ozni_buf_put(&b, v.p, v.len);
    }
    if (b.failed) {
      s->c->oom = true;
    } else {
      ozni_str args[2] = {S(s, nd(s, afile, anode)->text), {b.p, (uint32_t)b.len}};
      diag_node(s, OZNI_D_KIT_noVariant, file, call, args, 2);
    }
    ozni_buf_discard(&b);
  }
  for (ozni_index k = 0; k < ozni_table_count(s->variant_acts); k++) {
    const act_ref *r = ozni_table_get(s->variant_acts, k);
    if (r->file == afile && r->node == anode) {
      return;
    }
  }
  act_ref r = {afile, anode, usable};
  if (!ozni_table_push(s->variant_acts, &r, nullptr)) {
    s->c->oom = true;
  }
}

static void put_requirements(sema *s) {
  ozni_buf *b = s->out;
  uint32_t n = ozni_table_count(s->reqs);
  ozni_index order[64];
  for (uint32_t k = 0; k < n && k < 64; k++) {
    order[k] = *(const ozni_index *)ozni_table_get(s->reqs, k);
    for (uint32_t j = k; j > 0 && str_order(S(s, order[j - 1]), S(s, order[j])) > 0; j--) {
      ozni_index tmp = order[j - 1];
      order[j - 1] = order[j];
      order[j] = tmp;
    }
  }
  for (uint32_t k = 0; k < n && k < 64; k++) {
    ozni_buf_puts(b, k == 0 ? "  requires " : ", ");
    ozni_str r = S(s, order[k]);
    ozni_buf_put(b, r.p, r.len);
  }
  if (n > 0) {
    ozni_buf_puts(b, "\n");
  }
  for (ozni_index k = 0; k < ozni_table_count(s->variant_acts); k++) {
    const act_ref *r = ozni_table_get(s->variant_acts, k);
    ozni_buf_puts(b, "  variants ");
    ozni_str name = S(s, nd(s, r->file, r->node)->text);
    ozni_buf_put(b, name.p, name.len);
    ozni_buf_puts(b, ": ");
    act_ref vars[32];
    uint32_t nv = variant_list(s, r->file, r->node, vars, 32);
    bool first = true;
    for (uint32_t v = 0; v < nv; v++) {
      if ((r->usable & (1u << v)) == 0) {
        continue;
      }
      ozni_buf_puts(b, first ? "" : " | ");
      ozni_str vn = S(s, nd(s, vars[v].file, vars[v].node)->text);
      ozni_buf_put(b, vn.p, vn.len);
      first = false;
    }
    ozni_buf_puts(b, "\n");
  }
}

static ozni_index output_part(const sema *s, ozni_index afile, ozni_index item) {
  ozni_index part = 0;
  for (ozni_index ta = nd(s, afile, item)->first; ta != 0; ta = nd(s, afile, ta)->next) {
    ozni_index alt = nd(s, afile, ta)->kind == OZNI_N_TypeArgs ? nd(s, afile, ta)->first : 0;
    for (ozni_index a = alt != 0 ? nd(s, afile, alt)->first : 0; a != 0; a = nd(s, afile, a)->next) {
      if (nd(s, afile, a)->kind == OZNI_N_BareArg) {
        part = nd(s, afile, a)->text;
      }
    }
  }
  return part;
}

static bool effect_values_ok(sema *s, ozni_index afile, ozni_index output, const value *params,
                             const ozni_index *pnames, const ozni_index *argnodes, uint32_t np, ozni_index file,
                             const ozni_node *call) {
  bool ok = true;
  for (ozni_index ta = nd(s, afile, output)->first; ta != 0; ta = nd(s, afile, ta)->next) {
    ozni_index alt = nd(s, afile, ta)->kind == OZNI_N_TypeArgs ? nd(s, afile, ta)->first : 0;
    for (ozni_index a = alt != 0 ? nd(s, afile, alt)->first : 0; a != 0; a = nd(s, afile, a)->next) {
      const ozni_node *an = nd(s, afile, a);
      ozni_index xf, xn;
      if (an->kind != OZNI_N_StateArg || an->first == 0 || nd(s, afile, an->first)->kind != OZNI_N_Name ||
          !find_axis(s, afile, an->text, &xf, &xn)) {
        continue;
      }
      axis_state st = {.file = xf, .node = xn};
      for (uint32_t k = 0; k < np; k++) {
        if (pnames[k] != nd(s, afile, an->first)->text ||
            (params[k].kind == V_ENUM && axis_value_node(s, &st, params[k].name) != 0)) {
          continue;
        }
        ok = false;
        ozni_buf b = {.a = s->c->allocator};
        put_value(s, &b, &params[k]);
        if (b.failed) {
          s->c->oom = true;
        } else if (params[k].kind != V_UNKNOWN) {
          ozni_str args[2] = {S(s, an->text), {b.p, (uint32_t)b.len}};
          diag_node(s, OZNI_D_TYP_axisValue, file, argnodes[k] != 0 ? nd(s, file, argnodes[k]) : call, args, 2);
        }
        ozni_buf_discard(&b);
      }
    }
  }
  return ok;
}

static value butcher(sema *s, const ozni_node *act, ozni_index afile, ozni_index anode, ozni_index output,
                     const value *params, const ozni_index *pnames, const ozni_index *pnodes, uint32_t np,
                     const value *shown, uint32_t nshown, const ozni_index *shown_names, ozni_index file,
                     const ozni_node *call) {
  const food *in = nullptr;
  for (ozni_index item = nd(s, afile, output)->first; item != 0 && in == nullptr; item = nd(s, afile, item)->next) {
    ozni_index param = output_param(s, afile, anode, item);
    for (uint32_t k = 0; param != 0 && k < np && in == nullptr; k++) {
      if (pnodes[k] == param && params[k].kind == V_FOOD) {
        in = params[k].f;
      }
    }
  }
  bool partless = false;
  for (ozni_index item = nd(s, afile, output)->first; item != 0 && in != nullptr && in->file != NONE;
       item = nd(s, afile, item)->next) {
    ozni_index part = output_part(s, afile, item), pf, pn;
    if (part != 0 && !part_lookup(s, in->file, in->node, part, &pf, &pn, 0) &&
        !(find_from(s, afile, part, &pf, &pn) && nd(s, pf, pn)->kind == OZNI_N_Trait)) {
      ozni_str args[2] = {S(s, in->type), S(s, part)};
      diag_node(s, OZNI_D_TYP_partless, file, call, args, 2);
      partless = true;
    }
  }
  if (partless) {
    return unknown();
  }
  food *outs[9];
  uint32_t n = 0, open = 0;
  ozni_ival used = {ozni_rat_int(0), ozni_rat_int(0)};
  bool amounts = in != nullptr && in->amount.known;
  for (ozni_index item = nd(s, afile, output)->first; item != 0 && n < 9; item = nd(s, afile, item)->next) {
    food *o = in != nullptr ? food_copy(s, in) : nullptr;
    if (o == nullptr) {
      return unknown();
    }
    o->portion = true;
    ozni_index part = output_part(s, afile, item);
    ozni_index pf, pn;
    ozni_qty y;
    o->part = part;
    o->pfile = o->pnode = 0;
    o->ncands = 0;
    o->cands = nullptr;
    if (part != 0 && in->file != NONE && part_lookup(s, in->file, in->node, part, &pf, &pn, 0)) {
      o->pfile = pf;
      o->pnode = pn;
      o->discard = field_on(s, pf, pn, "discard");
    }
    cand c = self_cand(o);
    if (amounts && o->pnode != 0 && part_prop(s, &c, o->pfile, o->pnode, "yield", &y, 0) && dimensionless(y.d)) {
      ozni_ival v;
      if (!ival_mul(in->amount.v, y.v, &v) || ozni_ival_add(used, v, &used) != OZNI_OK) {
        amounts = false;
      }
      o->amount.v = v;
    } else {
      o->amount.known = false;
      open++;
    }
    outs[n++] = o;
  }
  ozni_ival rest;
  if (amounts && ozni_ival_sub(in->amount.v, used, &rest) == OZNI_OK) {
    if (ozni_rat_cmp(rest.lo, ozni_rat_int(0)) < 0) {
      rest.lo = ozni_rat_int(0);
    }
    for (uint32_t k = 0; k < n; k++) {
      if (!outs[k]->amount.known) {
        outs[k]->amount = in->amount;
        outs[k]->amount.v = rest;
        if (open > 1) {
          outs[k]->amount.v.lo = ozni_rat_int(0);
        }
      }
    }
  } else {
    for (uint32_t k = 0; k < n; k++) {
      outs[k]->amount.known = false;
    }
  }
  for (uint32_t k = 0; k < n; k++) {
    if (!ozni_table_push(s->portions, &outs[k], nullptr)) {
      s->c->oom = true;
    }
  }
  ozni_index irn = ir_record_call(s, act, afile, anode, params, pnames, np, nullptr, outs, n);
  for (uint32_t k = 0; k < n; k++) {
    outs[k]->irn = irn;
    outs[k]->irpart = k + 1;
  }
  ozni_index ref = record_step(s, act->text, shown, nshown, shown_names, nullptr, outs, n);
  return make_tuple(s, ref, outs, n);
}

static bool fix_candidate(sema *s, ozni_index file, ozni_index node, const food *f, ozni_index afile,
                          ozni_index ptype) {
  const ozni_node *act = nd(s, file, node);
  ozni_index param = 0, output = 0;
  uint32_t required = 0;
  for (ozni_index c = act->first; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *cn = nd(s, file, c);
    if (cn->kind == OZNI_N_Param && field_default(s, file, c) == 0) {
      required++;
      param = c;
    } else if (cn->kind == OZNI_N_Output) {
      output = cn->first;
    }
  }
  ozni_index food_type = required == 1 ? field_type_node(s, file, param) : 0;
  if (food_type == 0 || output == 0 || nd(s, file, food_type)->kind != OZNI_N_TypeRef ||
      !str_is(S(s, nd(s, file, food_type)->text), LANG(Food)) || output_param(s, file, node, output) != param ||
      !satisfies(s, f, file, food_type)) {
    return false;
  }
  food *trial = food_copy(s, f);
  if (trial == nullptr) {
    return false;
  }
  s->quiet++;
  apply_effects(s, trial, file, output, nullptr, nullptr, 0, file, act);
  s->quiet--;
  return satisfies(s, trial, afile, ptype);
}

static void suggest_fix(sema *s, const food *f, ozni_index afile, ozni_index anode, ozni_index ptype, ozni_str arg) {
  ozni_index order[2] = {s->pr->prelude, s->mod};
  for (int pass = 0; pass < 2; pass++) {
    if (order[pass] == NONE) {
      continue;
    }
    const ozni_module *m = mod_at(s, order[pass]);
    for (ozni_index d = 0; d < ozni_table_count(m->defs); d++) {
      const ozni_def *e = def_at(s, order[pass], d);
      if ((m->file == afile && e->node == anode) || nd(s, m->file, e->node)->kind != OZNI_N_Action ||
          !fix_candidate(s, m->file, e->node, f, afile, ptype)) {
        continue;
      }
      ozni_buf b = {.a = s->c->allocator};
      ozni_str name = S(s, nd(s, m->file, e->node)->text);
      ozni_buf_put(&b, name.p, name.len);
      ozni_buf_puts(&b, "(");
      ozni_buf_put(&b, arg.p, arg.len);
      ozni_buf_puts(&b, ")");
      uint32_t count = ozni_table_count(s->c->diags);
      if (b.failed) {
        s->c->oom = true;
      } else if (count > 0) {
        ((ozni_diag *)ozni_table_at(s->c->diags, count - 1))->fix = intern(s, b.p, b.len) + 1;
      }
      ozni_buf_discard(&b);
      return;
    }
  }
}

static bool qty_site(const sema *s, ozni_index file, ozni_index node, ozni_index *sfile, ozni_index *snode,
                     ozni_index *strail, bool **reported) {
  *sfile = file;
  *snode = node;
  *strail = s->trail;
  *reported = nullptr;
  cframe *cf = s->cframe;
  const ozni_node *n = nd(s, *sfile, *snode);
  for (uint32_t j = 0; cf != nullptr && n->kind == OZNI_N_Name && j < cf->n; j++) {
    if (cf->names[j] != n->text) {
      continue;
    }
    if (cf->snodes[j] == 0) {
      return false;
    }
    *sfile = cf->sfiles[j];
    *snode = cf->snodes[j];
    *strail = cf->strails[j];
    *reported = &cf->failed[j];
    return !cf->failed[j];
  }
  return true;
}

static bool estimates_of(const sema *s, const food *f, ozni_index *file, ozni_index *section) {
  return f->file != NONE && ozni_project_estimates(s->pr, f->file, f->node, file, section);
}

static ozni_index hardness_of(sema *s, const food *f) {
  ozni_index file, section;
  ozni_index field = estimates_of(s, f, &file, &section) ? field_first(s, file, section, "hardness") : 0;
  return field != 0 && nd(s, file, field)->first != 0 ? nd(s, file, nd(s, file, field)->first)->text : 0;
}

static bool heated(sema *s, const food *f) {
  for (uint32_t k = 0; k < f->naxes; k++) {
    if (str_is(S(s, f->axes[k].axis), LANG(doneness))) {
      return axis_value_index(s, &f->axes[k], f->axes[k].value) > 0;
    }
  }
  return false;
}

static void soft_before_hard(sema *s, const value *items, uint32_t n, ozni_index file, const ozni_node *call) {
  for (uint32_t a = 0; a < n; a++) {
    if (items[a].kind != V_FOOD || !heated(s, items[a].f) ||
        !str_is(S(s, hardness_of(s, items[a].f)), LANG_OF(Hardness, soft))) {
      continue;
    }
    for (uint32_t b = 0; b < n; b++) {
      if (items[b].kind == V_FOOD && !heated(s, items[b].f) &&
          str_is(S(s, hardness_of(s, items[b].f)), LANG_OF(Hardness, hard))) {
        ozni_str args[2] = {S(s, items[a].f->type), S(s, items[b].f->type)};
        diag_node(s, OZNI_D_SCH_softBeforeHard, file, call, args, 2);
        return;
      }
    }
  }
}

static bool check_food_arg(sema *s, const food *whole, const food *pf, ozni_index afile, ozni_index anode,
                           ozni_index ptype, ozni_index pname, ozni_index sfile, const ozni_node *argn) {
  if (ptype == 0 || pf->file == NONE || satisfies_at(s, whole, pf, afile, ptype, 0)) {
    return true;
  }
  const ozni_node *act = nd(s, afile, anode);
  ozni_str arg_text = src_text(s, sfile, argn);
  ozni_index failing = 0;
  bool some = false;
  for (uint32_t c = 0; c < pf->ncands; c++) {
    food one = *pf;
    const cand *cd = &pf->cands[c];
    one.type = cd->type;
    one.file = cd->file;
    one.node = cd->node;
    one.part = cd->part;
    one.pfile = cd->pfile;
    one.pnode = cd->pnode;
    one.ncands = 0;
    one.cands = nullptr;
    if (satisfies_at(s, whole == pf ? &one : whole, &one, afile, ptype, 0)) {
      some = true;
    } else if (failing == 0) {
      failing = cd->part != 0 ? cd->part : cd->type;
    }
  }
  if (some && failing != 0) {
    ozni_str args[4] = {S(s, act->text), S(s, pname), arg_text, S(s, failing)};
    diag_node(s, OZNI_D_TYP_aliasCandidates, sfile, argn, args, 4);
  } else {
    ozni_str args[3] = {S(s, act->text), S(s, pname), arg_text};
    diag_node(s, OZNI_D_TYP_stateRequired, sfile, argn, args, 3);
    if (s->quiet == 0 && s->make_depth == 0) {
      suggest_fix(s, pf, afile, anode, ptype, arg_text);
    }
  }
  return false;
}

static value call_composite(sema *s, ozni_index file, const ozni_node *call, ozni_index afile, ozni_index anode,
                            ozni_index block, const value *params, const ozni_index *pnames, uint32_t np) {
  ozni_index saved_file = s->file, saved_mod = s->mod, saved_node = s->last_node;
  ozni_table *saved_scope = s->scope;
  value saved_last = s->last;
  s->scope = ozni_table_new(s->c->arena, sizeof(binding));
  if (s->scope == nullptr) {
    s->c->oom = true;
    s->scope = saved_scope;
    return unknown();
  }
  for (uint32_t k = 0; k < np; k++) {
    bind(s, pnames[k], params[k]);
  }
  s->file = afile;
  s->mod = mod_at_node(s, afile, anode);
  s->last = unknown();
  s->untracked++;
  eval_block(s, block);
  s->untracked--;
  value result = s->last;
  s->file = saved_file;
  s->mod = saved_mod;
  s->scope = saved_scope;
  s->last = saved_last;
  s->last_node = saved_node;
  ozni_index output = 0;
  for (ozni_index c = nd(s, afile, anode)->first; c != 0; c = nd(s, afile, c)->next) {
    if (nd(s, afile, c)->kind == OZNI_N_Output) {
      output = nd(s, afile, c)->first;
    }
  }
  if (result.kind == V_FOOD && output != 0 &&
      !(output_param(s, afile, anode, output) != 0 ? alts_ok(s, result.f, result.f, afile, output, 0)
                                                   : satisfies(s, result.f, afile, output))) {
    ozni_buf b = {.a = s->c->allocator};
    put_food_type(s, &b, result.f);
    if (b.failed) {
      s->c->oom = true;
    } else {
      ozni_str args[2] = {S(s, nd(s, afile, anode)->text), {b.p, (uint32_t)b.len}};
      diag_node(s, OZNI_D_TYP_outputMismatch, file, call, args, 2);
    }
    ozni_buf_discard(&b);
  }
  return result;
}

static bool until_time_of(sema *s, const food *f, ozni_index method, ozni_index stage, ozni_qty *out);

static const ozni_node *ordered_output_arg(sema *s, ozni_index afile, ozni_index anode, ozni_index axis) {
  ozni_index output = 0;
  for (ozni_index c = nd(s, afile, anode)->first; c != 0; c = nd(s, afile, c)->next) {
    if (nd(s, afile, c)->kind == OZNI_N_Output) {
      output = nd(s, afile, c)->first;
    }
  }
  if (output == 0 || nd(s, afile, output)->kind != OZNI_N_TypeRef) {
    return nullptr;
  }
  for (ozni_index ta = nd(s, afile, output)->first; ta != 0; ta = nd(s, afile, ta)->next) {
    if (nd(s, afile, ta)->kind != OZNI_N_TypeArgs || nd(s, afile, ta)->first == 0) {
      continue;
    }
    ozni_index alt = nd(s, afile, ta)->first;
    for (ozni_index a = nd(s, afile, alt)->first; a != 0; a = nd(s, afile, a)->next) {
      const ozni_node *an = nd(s, afile, a);
      ozni_index xf, xn;
      if (an->kind != OZNI_N_StateArg || (axis != 0 && an->text != axis) || !find_from(s, afile, an->text, &xf, &xn) ||
          nd(s, xf, xn)->kind != OZNI_N_Axis || !str_is(S(s, nd(s, xf, xn)->text2), "ordered")) {
        continue;
      }
      return an;
    }
  }
  return nullptr;
}

static bool enum_has(sema *s, ozni_index ef, ozni_index en, ozni_index name) {
  for (ozni_index v = nd(s, ef, en)->first; v != 0; v = nd(s, ef, v)->next) {
    if (nd(s, ef, v)->kind == OZNI_N_Value && nd(s, ef, v)->text == name) {
      return true;
    }
  }
  return false;
}

static bool cue_enum(sema *s, ozni_index ef, ozni_index en) {
  for (ozni_index c = nd(s, ef, en)->first; c != 0; c = nd(s, ef, c)->next) {
    if (nd(s, ef, c)->kind == OZNI_N_Annotation && str_is(S(s, nd(s, ef, c)->text), "cue")) {
      return true;
    }
  }
  return false;
}

static bool is_cue(sema *s, ozni_index name) {
  ozni_index ef, en;
  if (find_def(s, named(s, LANG(Cue)), &ef, &en) && nd(s, ef, en)->kind == OZNI_N_Enum && enum_has(s, ef, en, name)) {
    return true;
  }
  for (ozni_index mi = 0; mi < ozni_table_count(s->pr->modules); mi++) {
    const ozni_module *m = mod_at(s, mi);
    for (ozni_index d = 0; m->defs != nullptr && d < ozni_table_count(m->defs); d++) {
      ozni_index node = def_at(s, mi, d)->node;
      const ozni_node *dn = nd(s, m->file, node);
      if (dn->kind == OZNI_N_Enum && cue_enum(s, m->file, node) && enum_has(s, m->file, node, name) &&
          find_def(s, dn->text, &ef, &en) && ef == m->file && en == node) {
        return true;
      }
    }
  }
  return false;
}

static void apply_until(sema *s, ozni_index file, const ozni_node *until, const ozni_node *act, ozni_index afile,
                        ozni_index anode, const food *in, food *out, bool has_time, bool timed) {
  const ozni_node *v = until->first != 0 ? nd(s, file, until->first) : nullptr;
  ozni_str text = v != nullptr ? src_text(s, file, v) : (ozni_str){"", 0};
  ozni_str args[2] = {S(s, act->text), text};
  ozni_index axis = 0, want = 0;
  if (v != nullptr && v->kind == OZNI_N_Binary && str_is(S(s, v->text), ">=") && v->first != 0 &&
      nd(s, file, v->first)->kind == OZNI_N_Name && nd(s, file, v->first)->next != 0 &&
      nd(s, file, nd(s, file, v->first)->next)->kind == OZNI_N_Name) {
    axis = nd(s, file, v->first)->text;
    want = nd(s, file, nd(s, file, v->first)->next)->text;
  }
  bool record = record_on(s, mod_at(s, s->mod));
  if (v != nullptr && (v->kind == OZNI_N_Vague || v->kind == OZNI_N_Unstated)) {
    s->attend = true;
    if (v->kind == OZNI_N_Vague && !timed && !record) {
      diag_node(s, OZNI_D_TYP_untilTime, file, v, args, 2);
    }
    s->until_unknown = v->kind == OZNI_N_Vague && !timed && record;
    return;
  }
  if (axis == 0 && v != nullptr && v->kind == OZNI_N_Name && is_cue(s, v->text)) {
    s->attend = true;
    s->until_axis = 0;
    s->until_value = v->text;
    s->until_text = v->text;
    if (!timed && !record) {
      diag_node(s, OZNI_D_TYP_untilTime, file, v, args, 2);
    }
    s->until_unknown = !timed && record;
    return;
  }
  bool paired = in != nullptr && out != nullptr && leaves(in) == leaves(out) && composite(in) == composite(out);
  bool reached = false;
  for (uint32_t i = 0; paired && axis != 0 && i < leaves(in); i++) {
    const food *ci = leaf(in, i);
    for (uint32_t k = 0; k < ci->naxes; k++) {
      reached = reached || (ci->axes[k].axis == axis && axis_value_index(s, &ci->axes[k], want) >= 0 &&
                            axis_value_index(s, &ci->axes[k], ci->axes[k].value) <
                                axis_value_index(s, &ci->axes[k], want));
    }
  }
  if (!reached || ordered_output_arg(s, afile, anode, axis) == nullptr) {
    diag_node(s, OZNI_D_TYP_untilTarget, file, v != nullptr ? v : until, args, 2);
    return;
  }
  for (uint32_t i = 0; i < leaves(in); i++) {
    const food *ci = leaf(in, i);
    food *co = leaf_of(out, i);
    for (uint32_t k = 0; k < co->naxes && k < ci->naxes; k++) {
      if (co->axes[k].axis != axis || ci->axes[k].axis != axis) {
        continue;
      }
      bool below = axis_value_index(s, &ci->axes[k], ci->axes[k].value) < axis_value_index(s, &ci->axes[k], want);
      co->axes[k].value = below ? want : ci->axes[k].value;
      co->axes[k].args = below ? 0 : ci->axes[k].args;
    }
  }
  s->attend = true;
  s->until_axis = axis;
  s->until_value = want;
  s->until_text = intern(s, text.p, text.len);
  s->until_food = in->comps != nullptr && ozni_table_count(in->comps) > 0
                      ? (*(food *const *)ozni_table_get(in->comps, 0))->type
                      : in->type;
  if (!has_time) {
    return;
  }
  ozni_qty sum = {0};
  bool found = false;
  uint32_t n = in->comps != nullptr ? ozni_table_count(in->comps) : 1;
  for (uint32_t i = 0; i < n; i++) {
    const food *c = in->comps != nullptr ? *(food *const *)ozni_table_get(in->comps, i) : in;
    ozni_qty q;
    if (!until_time_of(s, c, act->text, want, &q)) {
      continue;
    }
    if (!found && in->comps != nullptr) {
      s->until_food = c->type;
    }
    if (!found) {
      sum = q;
      found = true;
    } else {
      sum.v.lo = ozni_rat_cmp(q.v.lo, sum.v.lo) < 0 ? q.v.lo : sum.v.lo;
      sum.v.hi = ozni_rat_cmp(q.v.hi, sum.v.hi) > 0 ? q.v.hi : sum.v.hi;
    }
  }
  if (timed) {
    return;
  }
  if (!found) {
    if (!record) {
      diag_node(s, OZNI_D_TYP_untilTime, file, v, args, 2);
    }
    s->until_unknown = record;
    return;
  }
  s->until_timed = true;
  s->until_lo = sum.v.lo;
  s->until_hi = sum.v.hi;
}

static bool kind_is(sema *s, ozni_index kfile, ozni_index knode, ozni_index name, uint32_t depth);

static ozni_index holding_kind(sema *s, ozni_index afile, ozni_index anode) {
  ozni_index holding = named(s, LANG(Holding));
  for (ozni_index c = nd(s, afile, anode)->first; c != 0; c = nd(s, afile, c)->next) {
    if (nd(s, afile, c)->kind != OZNI_N_Uses) {
      continue;
    }
    for (ozni_index u = nd(s, afile, c)->first; u != 0; u = nd(s, afile, u)->next) {
      ozni_index kf, kn;
      if (nd(s, afile, u)->kind == OZNI_N_TypeRef && find_from(s, afile, nd(s, afile, u)->text, &kf, &kn) &&
          nd(s, kf, kn)->kind == OZNI_N_Kind && kind_is(s, kf, kn, holding, 0)) {
        return nd(s, afile, u)->text;
      }
    }
  }
  return 0;
}

static bool quantity_param(sema *s, ozni_index afile, ozni_index pnode);

static bool in_recipe_body(const sema *s) { return s->cframe == nullptr; }

static void rslot_add(sema *s, rslot r) {
  if (s->rslots == nullptr || !s->rec_dish || s->make_depth > 0 || s->cframe != nullptr) {
    return;
  }
  if (!ozni_table_push(s->rslots, &r, nullptr)) {
    s->c->oom = true;
  }
}

static uint32_t ir_number(const sema *s, ozni_index irn) {
  return irn != 0 && irn <= ozni_table_count(s->ir.nodes) ? ((const ozni_ir_node *)ozni_table_get(s->ir.nodes, irn - 1))->number
                                                           : 0;
}

static bool param_has_default(sema *s, ozni_index afile, ozni_index pnode) {
  for (ozni_index c = nd(s, afile, pnode)->first; c != 0; c = nd(s, afile, c)->next) {
    if (nd(s, afile, c)->kind == OZNI_N_Default && nd(s, afile, c)->first != 0) {
      return true;
    }
  }
  return false;
}

static uint8_t arg_origin(bool set, const value *v, bool has_default, bool until_time) {
  if (!set) {
    return has_default ? RO_DEFINITION : until_time ? RO_UNSTATED : RO_NULL;
  }
  return v->unstated ? RO_UNSTATED : v->vague ? RO_VAGUE : RO_STATED;
}

static void rslot_call(sema *s, ozni_index file, const ozni_node *act, ozni_index afile, const value *params,
                       const ozni_index *pnames, const ozni_index *pnodes, const bool *set, uint32_t np,
                       uint32_t dur, const ozni_node *until, ozni_index irn, bool composite, bool variants) {
  if (s->rslots == nullptr || !s->rec_dish || s->make_depth > 0 || s->cframe != nullptr) {
    return;
  }
  uint32_t number = ir_number(s, irn);
  ozni_index src = s->stmt_node, sfile = s->stmt_file;
  rslot_add(s, (rslot){RS_STEP, RO_STATED, act->text, 0, number, sfile, src});
  uint8_t time_origin = RO_NULL;
  bool has_time = false;
  for (uint32_t k = 0; k < np; k++) {
    if (!quantity_param(s, afile, pnodes[k])) {
      continue;
    }
    bool is_time = (dur >> k & 1) != 0;
    uint8_t o = arg_origin(set[k], &params[k], param_has_default(s, afile, pnodes[k]), is_time && until != nullptr);
    rslot_add(s, (rslot){RS_ARGUMENT, o, act->text, pnames[k], number, sfile, src});
    if (is_time) {
      has_time = true;
      time_origin = o;
    }
  }
  if (until != nullptr) {
    const ozni_node *uv = until->first != 0 ? nd(s, file, until->first) : nullptr;
    uint8_t o = uv == nullptr                 ? RO_NULL
                : uv->kind == OZNI_N_Vague    ? RO_VAGUE
                : uv->kind == OZNI_N_Unstated ? RO_UNSTATED
                                              : RO_STATED;
    rslot_add(s, (rslot){RS_ARGUMENT, o, act->text, until->text, number, sfile, src});
  }
  uint8_t d = RO_DEFINITION;
  if (!composite && !variants && has_time) {
    d = time_origin == RO_UNSTATED && s->until_timed ? RO_DEFINITION : time_origin;
  }
  rslot_add(s, (rslot){RS_DURATION, d, act->text, 0, number, 0, 0});
}

static bool step_time_unknown(sema *s, ozni_index afile, ozni_index anode, const value *params,
                              const ozni_index *pnames, uint32_t np, uint32_t dur) {
  ozni_index takes = takes_in(s, afile, anode);
  ozni_rat lo, hi;
  if (takes != 0 && nd(s, afile, takes)->first != 0 &&
      takes_time(s, afile, nd(s, afile, takes)->first, params, pnames, np, &lo, &hi)) {
    return false;
  }
  bool unstated = false, vague = false;
  for (uint32_t k = 0; k < np; k++) {
    if ((dur >> k & 1) == 0) {
      continue;
    }
    if (params[k].kind == V_QTY && params[k].q.known) {
      return false;
    }
    unstated = unstated || params[k].unstated;
    vague = vague || params[k].vague;
  }
  if (s->until_timed) {
    return false;
  }
  return unstated || (record_on(s, mod_at(s, s->mod)) && (vague || s->until_unknown));
}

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

static sort type_sort(sema *s, ozni_index tfile, ozni_index type, bool dish) {
  sort out = {SORT_NONE, 0, 0, false};
  if (type == 0) {
    return out;
  }
  const ozni_node *tn = nd(s, tfile, type);
  out.optional = tn->kind == OZNI_N_OptionalType;
  if (tn->kind == OZNI_N_ListType) {
    const ozni_node *el = tn->first != 0 ? nd(s, tfile, tn->first) : nullptr;
    out.kind = el != nullptr && el->kind == OZNI_N_TypeRef && food_ref(s, tfile, el->text) ? SORT_FOODS : SORT_NONE;
    return out;
  }
  ozni_index range, df, dn;
  const ozni_node *bn = nd(s, tfile, base_type(s, tfile, type, &range));
  if (bn->kind != OZNI_N_TypeRef) {
    return out;
  }
  if (dim_index(s, bn->text) >= 0) {
    out.kind = SORT_QTY;
  } else if (food_ref(s, tfile, bn->text)) {
    out.kind = SORT_FOOD;
  } else if (find_from(s, tfile, bn->text, &df, &dn)) {
    ozni_node_kind k = nd(s, df, dn)->kind;
    out.kind = k == OZNI_N_Enum ? SORT_ENUM : k == OZNI_N_Trait && dish ? SORT_FOOD
             : k == OZNI_N_Trait || k == OZNI_N_Kind ? SORT_EQUIPMENT : SORT_NONE;
    out.efile = df;
    out.enode = dn;
  }
  return out;
}

static ozni_str sort_word(sema *s, sort want) {
  return want.kind == SORT_FOOD ? word(LANG(Food)) : want.kind == SORT_QTY ? word("Quantity")
       : want.kind == SORT_ENUM ? S(s, nd(s, want.efile, want.enode)->text)
       : want.kind == SORT_EQUIPMENT ? word("Equipment") : want.kind == SORT_VALUE ? word("Value") : word("List");
}

static const char *kind_word(vkind k) {
  return k == V_QTY ? "Quantity" : k == V_FOOD ? LANG(Food) : k == V_STR ? "String" : k == V_LIST ? "List"
       : k == V_UNDECIDED ? "Range" : k == V_BOOL ? "Bool" : k == V_TUPLE ? "Tuple" : k == V_NONE ? "Nothing"
       : k == V_CHOICE ? "Choice" : "Value";
}

static bool value_name(const sema *s, ozni_index name) {
  for (ozni_index v = 0; v < ozni_table_count(s->pr->values); v++) {
    if (*(const ozni_index *)ozni_table_get(s->pr->values, v) == name) {
      return true;
    }
  }
  return false;
}

static bool definition_name(sema *s, ozni_index file, ozni_index node, ozni_index *df, ozni_index *dn) {
  const ozni_node *n = nd(s, file, node);
  value local;
  ozni_index name = n->kind == OZNI_N_Name || n->kind == OZNI_N_Member ? callee_name(s, file, node) : 0;
  return name != 0 && !(n->kind == OZNI_N_Name && lookup_local(s, name, &local)) && find_from(s, file, name, df, dn);
}

static bool equipment(const sema *s, ozni_index file, ozni_index node) {
  ozni_node_kind k = nd(s, file, node)->kind;
  return k == OZNI_N_Kind || k == OZNI_N_Trait || k == OZNI_N_Vessel;
}

static const char *found_word(sema *s, ozni_index file, ozni_index node, const value *v) {
  const ozni_node *n = nd(s, file, node);
  ozni_index df, dn;
  if (n->kind == OZNI_N_Construct || n->kind == OZNI_N_Record) {
    return "Record";
  }
  if (definition_name(s, file, node, &df, &dn)) {
    return equipment(s, df, dn) ? "Equipment" : "Definition";
  }
  return v->kind == V_UNKNOWN || (v->kind == V_ENUM && !value_name(s, v->name)) ? nullptr : kind_word(v->kind);
}

static void mention(const value *v) {
  if (v->kind == V_FOOD && v->f != nullptr) {
    v->f->mentioned = true;
  }
  for (ozni_index i = 0; v->kind == V_LIST && v->items != nullptr && i < ozni_table_count(v->items); i++) {
    mention(ozni_table_get(v->items, i));
  }
  for (ozni_index i = 0; v->kind == V_CHOICE && v->items != nullptr && i < ozni_table_count(v->items); i++) {
    ((const chosen *)ozni_table_get(v->items, i))->f->mentioned = true;
  }
}

static void refuse(const sema *s, const value *v) {
  if (s->dry == 0) {
    mention(v);
  }
}

static void sort_error(sema *s, sort want, ozni_index file, ozni_index node, const char *found) {
  const ozni_node *n = nd(s, file, node);
  if (found != nullptr && !(n->kind == OZNI_N_Name && diag_inside(s, file, n))) {
    ozni_str args[2] = {sort_word(s, want), word(found)};
    diag_node(s, OZNI_D_TYP_type, file, n, args, 2);
  }
}

static bool foods_fit(sema *s, ozni_index file, ozni_index node, const value *v) {
  bool all = true;
  ozni_index item = nd(s, file, node)->kind == OZNI_N_List ? nd(s, file, node)->first : 0;
  for (ozni_index i = 0; v->items != nullptr && i < ozni_table_count(v->items); i++) {
    while (item != 0 && nd(s, file, item)->kind == OZNI_N_Annotation) {
      item = nd(s, file, item)->next;
    }
    const value *iv = ozni_table_get(v->items, i);
    if (iv->kind != V_FOOD) {
      all = false;
      if (item != 0) {
        sort_error(s, (sort){.kind = SORT_FOOD}, file, item, found_word(s, file, item, iv));
      }
    }
    item = item != 0 ? nd(s, file, item)->next : 0;
  }
  return all;
}

static bool sort_fits(sema *s, sort want, ozni_index file, ozni_index node, const value *v) {
  if (want.kind == SORT_NONE || v->unstated || v->vague ||
      (want.optional && v->kind == V_ENUM && str_is(S(s, v->name), "none"))) {
    return true;
  }
  bool foods = want.kind == SORT_FOOD || want.kind == SORT_FOODS;
  if ((want.kind == SORT_FOOD && v->kind == V_FOOD) || (want.kind == SORT_QTY && v->kind == V_QTY) ||
      (want.kind == SORT_LIST && v->kind == V_LIST) ||
      (want.kind == SORT_ENUM && v->kind == V_ENUM && enum_has(s, want.efile, want.enode, v->name)) ||
      (foods && v->kind == V_LIST && foods_fit(s, file, node, v))) {
    return true;
  }
  const char *found = foods && v->kind == V_LIST ? nullptr : found_word(s, file, node, v);
  ozni_index df, dn;
  if (found == nullptr && !foods) {
    return true;
  }
  if (found != nullptr && want.kind == SORT_EQUIPMENT && definition_name(s, file, node, &df, &dn) &&
      equipment(s, df, dn)) {
    ozni_index type = nd(s, want.efile, want.enode)->text;
    if (kind_is(s, df, dn, type, 0)) {
      return true;
    }
    ozni_str args[2] = {S(s, type), src_text(s, file, nd(s, file, node))};
    diag_node(s, OZNI_D_TYP_type, file, nd(s, file, node), args, 2);
  } else if (want.kind == SORT_ENUM && v->kind == V_ENUM && found != nullptr) {
    ozni_str args[2] = {sort_word(s, want), S(s, v->name)};
    diag_node(s, OZNI_D_TYP_axisValue, file, nd(s, file, node), args, 2);
  } else {
    sort_error(s, want, file, node, found);
  }
  return false;
}

static bool one_fits(sema *s, sort_kind want, ozni_index node, const value *v) {
  if (want == SORT_FOOD && v->kind == V_LIST) {
    sort_error(s, (sort){.kind = want}, s->file, node, kind_word(V_LIST));
    return false;
  }
  return sort_fits(s, (sort){.kind = want}, s->file, node, v);
}

static value call_action(sema *s, ozni_index file, ozni_index callnode, ozni_index afile, ozni_index anode) {
  const ozni_node *call = nd(s, file, callnode);
  const ozni_node *act = nd(s, afile, anode);
  value params[32];
  ozni_index pnames[32], pnodes[32], argnodes[32];
  bool set[32];
  uint32_t np = 0;
  for (ozni_index c = act->first; c != 0 && np < 32; c = nd(s, afile, c)->next) {
    if (nd(s, afile, c)->kind == OZNI_N_Param) {
      pnames[np] = nd(s, afile, c)->text;
      pnodes[np] = c;
      set[np] = false;
      argnodes[np] = 0;
      params[np++] = unknown();
    }
  }
  uint32_t pos = 0, dur = duration_params(s, afile, anode, pnames, np);
  value shown[32];
  ozni_index shown_names[32];
  uint32_t shown_of[32];
  uint32_t nshown = 0;
  for (uint32_t k = 0; k < 32; k++) {
    shown_of[k] = UINT32_MAX;
  }
  const ozni_node *until = nullptr;
  bool takes_until = ordered_output_arg(s, afile, anode, 0) != nullptr;
  for (ozni_index arg = nd(s, file, call->first)->next; arg != 0; arg = nd(s, file, arg)->next) {
    const ozni_node *an = nd(s, file, arg);
    if (an->kind == OZNI_N_Annotation) {
      continue;
    }
    ozni_index name = 0;
    value v;
    if (an->kind == OZNI_N_NamedArg && takes_until && str_is(S(s, an->text), "until") && until == nullptr) {
      until = an;
      ozni_str ut = an->first != 0 ? src_text(s, file, nd(s, file, an->first)) : (ozni_str){"", 0};
      if (nshown < 32) {
        shown_names[nshown] = an->text;
        shown[nshown++] = (value){.kind = V_STR, .name = intern(s, ut.p, ut.len)};
      }
      continue;
    }
    if (an->kind == OZNI_N_NamedArg) {
      name = an->text;
      v = an->first != 0 ? eval(s, an->first) : unknown();
      bool known = false;
      for (uint32_t k = 0; k < np; k++) {
        if (pnames[k] != name) {
          continue;
        }
        known = true;
        if (set[k]) {
          ozni_str args[2] = {S(s, act->text), S(s, name)};
          diag_node(s, OZNI_D_NAM_duplicateArgument, file, an, args, 2);
          refuse(s, &v);
          continue;
        }
        params[k] = v;
        set[k] = true;
        shown_of[k] = nshown;
        argnodes[k] = an->first;
      }
      if (!known) {
        ozni_str args[2] = {S(s, act->text), S(s, name)};
        diag_node(s, OZNI_D_NAM_unknownArgument, file, an, args, 2);
        refuse(s, &v);
      }
    } else {
      v = eval(s, arg);
      while (pos < np && set[pos]) {
        pos++;
      }
      if (pos < np) {
        params[pos] = v;
        set[pos] = true;
        shown_of[pos] = nshown;
        argnodes[pos] = arg;
        pos++;
      } else {
        ozni_str arg_name = S(s, act->text);
        diag_node(s, OZNI_D_NAM_arity, file, an, &arg_name, 1);
        refuse(s, &v);
      }
    }
    if (nshown < 32) {
      shown_names[nshown] = name;
      shown[nshown++] = v;
    }
  }
  for (uint32_t k = 0; k < np; k++) {
    if (set[k]) {
      continue;
    }
    bool has_default = false;
    for (ozni_index c = nd(s, afile, pnodes[k])->first; c != 0; c = nd(s, afile, c)->next) {
      if (nd(s, afile, c)->kind == OZNI_N_Default && nd(s, afile, c)->first != 0) {
        has_default = true;
        if (s->dry != 0) {
          continue;
        }
        ozni_index saved_file = s->file;
        s->file = afile;
        params[k] = eval(s, nd(s, afile, c)->first);
        s->file = saved_file;
        s->quiet++;
        if (!sort_fits(s, type_sort(s, afile, field_type_node(s, afile, pnodes[k]), false), afile,
                       nd(s, afile, c)->first, &params[k])) {
          params[k] = unknown();
        }
        s->quiet--;
        if (in_recipe_body(s) && record_on(s, mod_at(s, s->mod)) && quantity_param(s, afile, pnodes[k])) {
          ozni_str args[3] = {S(s, act->text), S(s, pnames[k]), src_text(s, afile, nd(s, afile, nd(s, afile, c)->first))};
          diag_node(s, OZNI_D_REC_defaultArgument, file, call, args, 3);
        }
      }
    }
    if (!has_default && !(until != nullptr && (dur >> k & 1) != 0)) {
      ozni_str args[2] = {S(s, act->text), S(s, pnames[k])};
      diag_node(s, OZNI_D_NAM_arity, file, call, args, 2);
    }
  }
  value refused[32];
  bool bad = false;
  for (uint32_t k = 0; k < np; k++) {
    refused[k] = unknown();
    if (argnodes[k] != 0 && !sort_fits(s, type_sort(s, afile, field_type_node(s, afile, pnodes[k]), false), file,
                                       argnodes[k], &params[k])) {
      refused[k] = params[k];
      params[k] = unknown();
      bad = true;
    }
  }
  if (s->dry != 0) {
    for (uint32_t k = 0; k < np; k++) {
      ozni_index qfile, qnode, qtrail, ptype = field_type_node(s, afile, pnodes[k]);
      bool *reported;
      if (argnodes[k] != 0 && params[k].kind == V_QTY && ptype != 0 && dim_type(s, afile, ptype) &&
          qty_site(s, file, argnodes[k], &qfile, &qnode, &qtrail, &reported)) {
        ozni_index saved_trail = s->trail;
        s->trail = qtrail;
        check_dim(s, params[k].q, afile, ptype, qfile, qnode);
        s->trail = saved_trail;
      }
    }
    return unknown();
  }
  const ozni_table *litems[32];
  for (uint32_t k = 0; k < np; k++) {
    litems[k] = nullptr;
    if (params[k].kind == V_LIST && params[k].items != nullptr) {
      uint32_t n = ozni_table_count(params[k].items);
      value items[64];
      for (uint32_t i = 0; i < n && i < 64; i++) {
        items[i] = *(const value *)ozni_table_get(params[k].items, i);
      }
      bool foods = true;
      for (uint32_t i = 0; i < n && i < 64; i++) {
        foods = foods && items[i].kind == V_FOOD;
      }
      ozni_index ptype = 0;
      for (ozni_index c = nd(s, afile, pnodes[k])->first; c != 0; c = nd(s, afile, c)->next) {
        if (nd(s, afile, c)->kind != OZNI_N_Default) {
          ptype = c;
        }
      }
      bool combining = ptype != 0 && nd(s, afile, ptype)->kind == OZNI_N_ListType &&
                       field_on(s, afile, anode, "combine");
      if (foods && ptype != 0 && (nd(s, afile, ptype)->kind == OZNI_N_TypeRef || combining)) {
        const ozni_node *argn = nullptr;
        for (ozni_index arg = nd(s, file, call->first)->next; arg != 0; arg = nd(s, file, arg)->next) {
          if (nd(s, file, arg)->kind == OZNI_N_List && argn == nullptr) {
            argn = nd(s, file, arg);
          }
        }
        soft_before_hard(s, items, n < 64 ? n : 64, file, call);
        litems[k] = params[k].items;
        params[k] = combine(s, items, n < 64 ? n : 64, file, argn != nullptr ? argn : call);
        if (shown_of[k] < nshown) {
          shown[shown_of[k]] = params[k];
        }
      }
    }
  }
  note_requirements(s, file, call, afile, anode, params, pnames, np);
  bool unfit[32] = {false};
  for (uint32_t k = 0; k < np; k++) {
    if (params[k].kind != V_FOOD || argnodes[k] == 0) {
      continue;
    }
    ozni_index ptype = 0;
    for (ozni_index c = nd(s, afile, pnodes[k])->first; c != 0; c = nd(s, afile, c)->next) {
      if (nd(s, afile, c)->kind != OZNI_N_Default) {
        ptype = c;
      }
    }
    const food *pf = params[k].f;
    const ozni_node *argn = nd(s, file, argnodes[k]);
    if (litems[k] != nullptr) {
      ozni_index item_node = argn->kind == OZNI_N_List ? argn->first : 0;
      for (ozni_index i = 0; i < ozni_table_count(litems[k]); i++) {
        while (item_node != 0 && nd(s, file, item_node)->kind == OZNI_N_Annotation) {
          item_node = nd(s, file, item_node)->next;
        }
        const value *item = ozni_table_get(litems[k], i);
        if (item->kind == V_FOOD) {
          unfit[k] = !check_food_arg(s, pf, item->f, afile, anode, ptype, pnames[k], file,
                                     item_node != 0 ? nd(s, file, item_node) : argn) ||
                     unfit[k];
        }
        if (item_node != 0) {
          item_node = nd(s, file, item_node)->next;
        }
      }
    } else {
      unfit[k] = !check_food_arg(s, pf, pf, afile, anode, ptype, pnames[k], file, argn);
    }
  }
  ozni_index qfiles[32], qnodes[32], qtrails[32];
  bool qfailed[32];
  for (uint32_t k = 0; k < np; k++) {
    qnodes[k] = 0;
    qfailed[k] = false;
    if (argnodes[k] == 0) {
      continue;
    }
    bool *reported;
    bool fresh = qty_site(s, file, argnodes[k], &qfiles[k], &qnodes[k], &qtrails[k], &reported);
    ozni_index ptype = field_type_node(s, afile, pnodes[k]);
    if (!fresh) {
      qfailed[k] = true;
    } else if (params[k].kind == V_QTY && ptype != 0 && dim_type(s, afile, ptype)) {
      ozni_index saved_trail = s->trail;
      s->trail = qtrails[k];
      qfailed[k] = !check_qty(s, params[k].q, afile, ptype, pnames[k], qfiles[k], qnodes[k]);
      s->trail = saved_trail;
      if (qfailed[k] && reported != nullptr) {
        *reported = true;
      }
    }
  }
  for (ozni_index c = act->first; c != 0; c = nd(s, afile, c)->next) {
    if (nd(s, afile, c)->kind == OZNI_N_Steps && nd(s, afile, c)->first != 0) {
      cframe *saved_cframe = s->cframe;
      cframe cf = {pnames, qfiles, qnodes, qtrails, qfailed, np};
      s->cframe = &cf;
      value out = call_composite(s, file, call, afile, anode, nd(s, afile, c)->first, params, pnames, np);
      s->cframe = saved_cframe;
      for (uint32_t k = 0; k < np; k++) {
        mention(&refused[k]);
      }
      s->ir_call_file = file;
      s->ir_call_node = callnode;
      rslot_call(s, file, act, afile, params, pnames, pnodes, set, np, dur, until,
                 out.kind == V_FOOD && out.f != nullptr ? out.f->irn : 0, true, false);
      return bad ? unknown() : out;
    }
  }
  for (uint32_t k = 0; k < np; k++) {
    if (params[k].kind == V_FOOD && argnodes[k] != 0 && nd(s, file, argnodes[k])->kind != OZNI_N_List) {
      consume(s, &params[k], file, argnodes[k]);
    }
    mention(&refused[k]);
  }
  food *out = nullptr;
  bool no_value = false, lost = false;
  ozni_index output = 0;
  for (ozni_index c = act->first; c != 0; c = nd(s, afile, c)->next) {
    if (nd(s, afile, c)->kind == OZNI_N_Output) {
      output = nd(s, afile, c)->first;
    }
  }
  if (field_on(s, afile, anode, "combine")) {
    for (uint32_t k = 0; k < np; k++) {
      if (params[k].kind == V_FOOD) {
        return bad ? unknown() : params[k];
      }
    }
  }
  if (output != 0 && nd(s, afile, output)->kind == OZNI_N_TupleType) {
    value parts = butcher(s, act, afile, anode, output, params, pnames, pnodes, np, shown, nshown, shown_names, file,
                          call);
    return bad ? unknown() : parts;
  }
  if (output != 0 && nd(s, afile, output)->kind == OZNI_N_TypeRef) {
    ozni_index df, dn;
    bool named = false;
    uint32_t from = 0;
    for (uint32_t k = 0; k < np; k++) {
      if (pnames[k] == nd(s, afile, output)->text) {
        named = true;
        out = params[k].kind == V_FOOD && food_param(s, afile, pnodes[k]) ? food_copy(s, params[k].f) : nullptr;
        from = k;
      }
    }
    if (out != nullptr && !effect_values_ok(s, afile, output, params, pnames, argnodes, np, file, call)) {
      out = nullptr;
      no_value = true;
    } else if (out != nullptr && !unfit[from] && effects_lost(s, params[from].f, afile, output)) {
      ozni_buf b = {.a = s->c->allocator};
      put_food_type(s, &b, params[from].f);
      if (b.failed) {
        s->c->oom = true;
      } else {
        ozni_str args[2] = {S(s, act->text), {b.p != nullptr ? b.p : "", (uint32_t)b.len}};
        diag_node(s, OZNI_D_TYP_effectLost, file, argnodes[from] != 0 ? nd(s, file, argnodes[from]) : call, args, 2);
      }
      ozni_buf_discard(&b);
      bad = true;
      lost = true;
    } else if (out != nullptr) {
      apply_effects(s, out, afile, output, params, pnames, np, file, call);
    } else if (!named && find_from(s, afile, nd(s, afile, output)->text, &df, &dn) &&
               nd(s, df, dn)->kind == OZNI_N_Ingredient) {
      out = food_new_in(s, afile, nd(s, afile, output)->text);
      bool sized = false;
      if (out != nullptr) {
        out->converted = true;
      }
      for (uint32_t k = 0; out != nullptr && k < np; k++) {
        const ozni_table *list = params[k].kind == V_LIST ? params[k].items : nullptr;
        for (ozni_index i = 0; list != nullptr && i < ozni_table_count(list); i++) {
          const value *item = ozni_table_get(list, i);
          if (item->kind == V_FOOD) {
            inherit_traits(s, out, item->f);
          }
        }
        if (params[k].kind != V_FOOD) {
          continue;
        }
        inherit_traits(s, out, params[k].f);
        if (!sized && params[k].f->amount.known) {
          out->amount = params[k].f->amount;
          sized = true;
        }
      }
    }
  }
  if (until != nullptr && !lost) {
    const food *in = nullptr;
    bool timed = false;
    for (uint32_t k = 0; k < np; k++) {
      in = in == nullptr && params[k].kind == V_FOOD ? params[k].f : in;
      timed = timed || ((dur >> k & 1) != 0 && set[k]);
    }
    apply_until(s, file, until, act, afile, anode, in, out, dur != 0, timed);
  }
  ozni_index hk = holding_kind(s, afile, anode);
  ozni_index prev = 0;
  bool found = false;
  for (uint32_t k = 0; hk != 0 && !found && k < np; k++) {
    uint32_t n = litems[k] != nullptr ? ozni_table_count(litems[k]) : params[k].kind == V_FOOD ? 1 : 0;
    for (uint32_t i = 0; !found && i < n; i++) {
      const value *item = litems[k] != nullptr ? ozni_table_get(litems[k], i) : &params[k];
      if (item->kind == V_FOOD && item->f->held_kind == hk && item->f->held_seq != 0) {
        prev = item->f->held_irn;
        found = true;
      }
    }
  }
  bool noted = s->vessel_node == callnode && s->vessel_file == file;
  bool fresh = noted && s->vessel_note == 2;
  if (noted && found && s->vessel_note == 1) {
    s->vessel_ok = true;
  }
  s->ir_call_file = file;
  s->ir_call_node = callnode;
  s->step_time_unknown = step_time_unknown(s, afile, anode, params, pnames, np, dur);
  if (s->step_time_unknown) {
    ozni_str arg = S(s, act->text);
    diag_node(s, OZNI_D_SCH_durationUnknown, file, call, &arg, 1);
  }
  ozni_index irn = ir_record_call(s, act, afile, anode, params, pnames, np, out, nullptr, 0);
  rslot_call(s, file, act, afile, params, pnames, pnodes, set, np, dur, until, irn, false,
             irn != 0 && ((const ozni_ir_node *)ozni_table_get(s->ir.nodes, irn - 1))->kind == OZNI_IR_CHOOSE);
  s->step_time_unknown = false;
  if (irn != 0 && hk != 0) {
    if (s->cont_marks == nullptr) {
      s->cont_marks = ozni_table_new(s->c->arena, sizeof(cont_mark));
    }
    cont_mark cm = {irn, prev, hk, fresh};
    if (s->cont_marks == nullptr || !ozni_table_push(s->cont_marks, &cm, nullptr)) {
      s->c->oom = true;
    }
  }
  if (out != nullptr && hk != 0) {
    out->held_kind = hk;
    out->held_irn = irn;
    out->held_seq = ++s->hold_seq;
  }
  s->attend = false;
  s->until_timed = false;
  s->until_unknown = false;
  s->until_axis = 0;
  s->until_value = 0;
  s->until_text = 0;
  s->until_food = 0;
  if (out != nullptr) {
    out->irn = irn;
  }
  value result = out != nullptr ? (value){.kind = V_FOOD, .f = out}
               : no_value || output != 0 ? unknown() : (value){.kind = V_NONE};
  result.ref = record_step(s, act->text, shown, nshown, shown_names, out, nullptr, 0);
  return bad ? unknown() : result;
}

static value compare(sema *s, const ozni_node *n, ozni_str op, value l, value r) {
  if (!dims_equal(l.q.d, r.q.d)) {
    ozni_str args[2] = {S(s, dim_name_text(s, l.q.d)), S(s, dim_name_text(s, r.q.d))};
    diag_node(s, OZNI_D_TYP_dimension, s->file, n, args, 2);
    return unknown();
  }
  bool lt_sure = ozni_rat_cmp(l.q.v.hi, r.q.v.lo) < 0, le_sure = ozni_rat_cmp(l.q.v.hi, r.q.v.lo) <= 0;
  bool gt_sure = ozni_rat_cmp(l.q.v.lo, r.q.v.hi) > 0, ge_sure = ozni_rat_cmp(l.q.v.lo, r.q.v.hi) >= 0;
  bool points = ozni_rat_cmp(l.q.v.lo, l.q.v.hi) == 0 && ozni_rat_cmp(r.q.v.lo, r.q.v.hi) == 0;
  bool eq_sure = points && ozni_rat_cmp(l.q.v.lo, r.q.v.lo) == 0, ne_sure = lt_sure || gt_sure;
  bool yes, no;
  if (str_is(op, "<")) {
    yes = lt_sure, no = ge_sure;
  } else if (str_is(op, "<=")) {
    yes = le_sure, no = gt_sure;
  } else if (str_is(op, ">")) {
    yes = gt_sure, no = le_sure;
  } else if (str_is(op, ">=")) {
    yes = ge_sure, no = lt_sure;
  } else if (str_is(op, "==")) {
    yes = eq_sure, no = ne_sure;
  } else {
    yes = ne_sure, no = eq_sure;
  }
  if (!yes && !no) {
    return (value){.kind = V_UNDECIDED};
  }
  return (value){.kind = V_BOOL, .b = yes};
}

static value divide_food(sema *s, const ozni_node *n, value l, value r) {
  food *f = l.f;
  if (!f->amount.known || !r.q.known) {
    return unknown();
  }
  value out = {.kind = V_QTY};
  int count = dim_named(s, LANG(Count));
  bool number = dimensionless(r.q.d) || (count >= 0 && r.q.d.e[count] == 1 && !dims_equal(f->amount.d, r.q.d));
  if (!number) {
    if (!dims_equal(f->amount.d, r.q.d) || !ival_divide(f->amount.v, r.q.v, &out.q.v)) {
      return unknown();
    }
    out.q.known = true;
    return out;
  }
  food *part = food_copy(s, f);
  if (part == nullptr || !ival_divide(f->amount.v, r.q.v, &part->amount.v)) {
    return unknown();
  }
  part->irn = ir_source(s, f);
  part->irpart = f->irpart;
  ozni_rat share;
  if (ozni_rat_cmp(r.q.v.lo, r.q.v.hi) != 0 || ozni_rat_div(ozni_rat_int(1), r.q.v.lo, &share) != OZNI_OK) {
    return unknown();
  }
  const ozni_node *whole = nd(s, s->file, n->first);
  if (f->consumed && !f->divided) {
    ozni_str arg = src_text(s, s->file, whole);
    diag_node(s, OZNI_D_LIN_doubleUse, s->file, whole, &arg, 1);
  } else {
    if (!f->divided) {
      f->divided = true;
      f->used = ozni_rat_int(0);
    }
    ozni_rat used;
    ozni_qty have;
    if (ozni_rat_add(f->used, share, &used) != OZNI_OK) {
      return unknown();
    }
    bool over = ozni_rat_cmp(used, ozni_rat_int(1)) > 0;
    if (over && amount_left(f, &have)) {
      insufficient(s, src_text(s, s->file, whole), part->amount, have, s->file, n);
    }
    f->used = over ? ozni_rat_int(1) : used;
    f->consumed = ozni_rat_cmp(f->used, ozni_rat_int(1)) >= 0;
  }
  ozni_buf b = {.a = s->c->allocator};
  ozni_str src = S(s, l.ref);
  ozni_buf_put(&b, src.p, src.len);
  ozni_buf_puts(&b, "/");
  put_rat(&b, r.q.v.lo);
  value pv = {.kind = V_FOOD, .f = part};
  if (b.failed) {
    s->c->oom = true;
  } else {
    pv.ref = intern(s, b.p, b.len);
    ozni_buf d = {.a = s->c->allocator};
    put_rat(&d, r.q.v.lo);
    part->irdiv = ir_text(s, &d);
  }
  ozni_buf_discard(&b);
  return pv;
}

static value eval_binary(sema *s, const ozni_node *n) {
  ozni_str op = S(s, n->text);
  value l = eval(s, n->first);
  if ((str_is(op, "and") || str_is(op, "or")) && l.kind == V_BOOL) {
    if (l.b == str_is(op, "or")) {
      return l;
    }
    value r = eval(s, nd(s, s->file, n->first)->next);
    return r.kind == V_BOOL || r.kind == V_UNDECIDED ? r : unknown();
  }
  value r = eval(s, nd(s, s->file, n->first)->next);
  if (l.kind == V_NONE || r.kind == V_NONE) {
    sort_fits(s, (sort){.kind = l.kind == V_NONE ? SORT_QTY : SORT_NONE}, s->file, n->first, &l);
    sort_fits(s, (sort){.kind = r.kind == V_NONE ? SORT_QTY : SORT_NONE}, s->file, nd(s, s->file, n->first)->next, &r);
    refuse(s, &l);
    refuse(s, &r);
    return unknown();
  }
  if (l.kind == V_FOOD && r.kind == V_QTY && str_is(op, "/")) {
    return divide_food(s, n, l, r);
  }
  if (l.kind != V_QTY || r.kind != V_QTY || !l.q.known || !r.q.known) {
    return unknown();
  }
  if (str_is(op, "<") || str_is(op, "<=") || str_is(op, ">") || str_is(op, ">=") || str_is(op, "==") ||
      str_is(op, "!=")) {
    return compare(s, n, op, l, r);
  }
  value out = {.kind = V_QTY};
  if (str_is(op, "+") || str_is(op, "-")) {
    if (!dims_equal(l.q.d, r.q.d)) {
      ozni_str args[2] = {S(s, dim_name_text(s, l.q.d)), S(s, dim_name_text(s, r.q.d))};
      diag_node(s, OZNI_D_TYP_dimension, s->file, n, args, 2);
      return unknown();
    }
    ozni_status st = str_is(op, "+") ? ozni_ival_add(l.q.v, r.q.v, &out.q.v) : ozni_ival_sub(l.q.v, r.q.v, &out.q.v);
    if (st != OZNI_OK) {
      return unknown();
    }
    out.q.d = l.q.d;
    out.q.known = true;
    return out;
  }
  if (str_is(op, "*") || str_is(op, "/")) {
    bool ok = str_is(op, "*") ? ival_mul(l.q.v, r.q.v, &out.q.v) : ival_divide(l.q.v, r.q.v, &out.q.v);
    if (!ok) {
      return unknown();
    }
    out.q.d = dims_combine(l.q.d, r.q.d, str_is(op, "*") ? 1 : -1);
    out.q.known = true;
    return out;
  }
  return unknown();
}

static ozni_index sub_ref(sema *s, ozni_index ref, int k) {
  ozni_str r = S(s, ref);
  char buf[32];
  if (r.len + 2 >= sizeof buf) {
    return ref;
  }
  ozni_copy(buf, r.p, r.len);
  buf[r.len] = '.';
  buf[r.len + 1] = (char)('0' + k);
  return intern(s, buf, r.len + 2);
}

static value make_tuple(sema *s, ozni_index ref, food *const *outs, uint32_t n) {
  value out = {.kind = V_TUPLE, .ref = ref};
  out.items = ozni_table_new(s->c->arena, sizeof(value));
  if (out.items == nullptr) {
    s->c->oom = true;
    return out;
  }
  for (uint32_t k = 0; k < n; k++) {
    value item = {.kind = V_FOOD, .f = outs[k], .ref = sub_ref(s, ref, (int)k + 1)};
    if (!ozni_table_push(out.items, &item, nullptr)) {
      s->c->oom = true;
    }
  }
  return out;
}

static bool amount_in(sema *s, const food *f, ozni_qty q, ozni_qty *have, ozni_qty *need) {
  if (dims_equal(f->amount.d, q.d)) {
    *have = f->amount;
    *need = q;
    return true;
  }
  food tmp = *f;
  tmp.amount = q;
  return to_mass(s, f, have) && to_mass(s, &tmp, need);
}

static value eval_split(sema *s, const ozni_node *call, ozni_index fnode, value fv, value qv) {
  if (fv.kind != V_FOOD || qv.kind != V_QTY || !fv.f->amount.known || !qv.q.known) {
    return unknown();
  }
  ozni_qty have, need;
  food left = *fv.f;
  if (!amount_left(fv.f, &left.amount) || !amount_in(s, &left, qv.q, &have, &need)) {
    return unknown();
  }
  bool enough = ozni_rat_cmp(need.v.hi, have.v.lo) <= 0;
  if (!enough) {
    insufficient(s, src_text(s, s->file, nd(s, s->file, fnode)), need, have, s->file, call);
  }
  consume(s, &fv, s->file, fv.f->divided ? 0 : fnode);
  if (!enough) {
    return unknown();
  }
  food *portion = food_copy(s, fv.f), *rest = food_copy(s, fv.f);
  if (portion == nullptr || rest == nullptr) {
    return unknown();
  }
  portion->amount = need;
  rest->amount = have;
  if (ozni_ival_sub(have.v, need.v, &rest->amount.v) != OZNI_OK) {
    return unknown();
  }
  if (ozni_rat_cmp(rest->amount.v.lo, ozni_rat_int(0)) < 0) {
    rest->amount.v.lo = ozni_rat_int(0);
  }
  portion->portion = rest->portion = true;
  if (!ozni_table_push(s->portions, &portion, nullptr) || !ozni_table_push(s->portions, &rest, nullptr)) {
    s->c->oom = true;
  }
  value shown[2] = {fv, qv};
  food *outs[2] = {portion, rest};
  ozni_index ref = record_step(s, intern(s, "split", 5), shown, 2, nullptr, nullptr, outs, 2);
  if (ir_on(s)) {
    ozni_index irn = ir_simple(s, "split", &fv.f, 1, "amount", &qv, nullptr, outs, 2);
    for (uint32_t k = 0; k < 2; k++) {
      outs[k]->irn = irn;
      outs[k]->irpart = k + 1;
    }
  }
  return make_tuple(s, ref, outs, 2);
}

static bool counted(ozni_node_kind k) {
  return k == OZNI_N_Name || k == OZNI_N_Quantity || k == OZNI_N_Number || k == OZNI_N_NumberRange ||
         k == OZNI_N_String || k == OZNI_N_MlString || k == OZNI_N_Bool || k == OZNI_N_List || k == OZNI_N_Record ||
         k == OZNI_N_Binary || k == OZNI_N_Unary || k == OZNI_N_Not || k == OZNI_N_Member || k == OZNI_N_Call ||
         k == OZNI_N_Make || k == OZNI_N_Buy || k == OZNI_N_Choose || k == OZNI_N_Assemble;
}

static value eval_inner(sema *s, ozni_index node);

static value eval(sema *s, ozni_index node) {
  const ozni_node *n = nd(s, s->file, node);
  if (s->c->oom || s->c->limit_hit) {
    return unknown();
  }
  if (!enter(s, s->file, n) || (counted(n->kind) && !tick(s, s->file, n))) {
    s->depth--;
    return unknown();
  }
  value v = eval_inner(s, node);
  s->depth--;
  return v;
}

static bool rat_power(ozni_rat r, int64_t k, ozni_rat *out) {
  *out = ozni_rat_int(1);
  for (int64_t i = 0; i < k && i < 16; i++) {
    if (ozni_rat_mul(*out, r, out) != OZNI_OK) {
      return false;
    }
  }
  return true;
}

static bool heating_field(sema *s, ozni_index file, ozni_index section, const char *name, ozni_qty *out) {
  return prop_at(s, file, field_first(s, file, section, name), out);
}

static bool cut_thickness(sema *s, const food *f, ozni_qty *out) {
  for (uint32_t k = 0; k < f->naxes; k++) {
    const axis_state *st = &f->axes[k];
    if (!str_is(S(s, st->axis), LANG(shape)) || !str_is(S(s, st->value), LANG_OF(shape, cut))) {
      continue;
    }
    ozni_index pf, pn;
    if (st->style != 0 && find_def(s, named(s, LANG(nominalCutSize)), &pf, &pn) && nd(s, pf, pn)->first != 0 &&
        nd(s, pf, nd(s, pf, pn)->first)->kind == OZNI_N_Record) {
      for (ozni_index e = nd(s, pf, nd(s, pf, pn)->first)->first; e != 0; e = nd(s, pf, e)->next) {
        if (nd(s, pf, e)->text == st->style && nd(s, pf, e)->first != 0 &&
            qty_of(s, mod_at_node(s, pf, e), pf, nd(s, pf, e)->first, out, false)) {
          return true;
        }
      }
    }
    if (st->size.known) {
      *out = st->size;
      return true;
    }
  }
  return false;
}

static bool heating_model(sema *s, const food *f, ozni_index file, ozni_index m, int64_t kl, int64_t kh,
                          ozni_qty *out) {
  ozni_qty up, at, soften, thick;
  if (!heating_field(s, file, m, "heatUp", &up) || !heating_field(s, file, m, "at", &at) ||
      !heating_field(s, file, m, "soften", &soften)) {
    return false;
  }
  if (!cut_thickness(s, f, &thick) || !dims_equal(thick.d, at.d)) {
    thick = at;
  }
  ozni_ival ratio;
  if (!ival_divide(thick.v, at.v, &ratio)) {
    return false;
  }
  bool grows = ozni_rat_cmp(ratio.lo, ozni_rat_int(1)) >= 0;
  ozni_rat pl, ph;
  if (!rat_power(grows ? ratio.lo : ratio.hi, grows ? kl : kh, &pl) ||
      !rat_power(grows ? ratio.hi : ratio.lo, grows ? kh : kl, &ph)) {
    return false;
  }
  ozni_ival scaled;
  if (!ival_mul(up.v, (ozni_ival){pl, ph}, &scaled) || ozni_ival_add(scaled, soften.v, &out->v) != OZNI_OK) {
    return false;
  }
  out->d = up.d;
  out->known = true;
  return true;
}

static bool until_time_of(sema *s, const food *f, ozni_index method, ozni_index stage, ozni_qty *out) {
  char mbuf[64], vbuf[64];
  ozni_str ms = S(s, method), vs = S(s, stage);
  if (f->file == NONE || ms.len >= sizeof mbuf || vs.len >= sizeof vbuf) {
    return false;
  }
  ozni_copy(mbuf, ms.p, ms.len);
  mbuf[ms.len] = '\0';
  ozni_copy(vbuf, vs.p, vs.len);
  vbuf[vs.len] = '\0';
  ozni_index file, section;
  ozni_index heat = estimates_of(s, f, &file, &section) ? child_section(s, file, section, "heating") : 0;
  ozni_index m = heat != 0 ? child_section(s, file, heat, mbuf) : 0;
  if (m == 0) {
    return false;
  }
  if (heating_field(s, file, m, vbuf, out)) {
    return true;
  }
  return str_is(vs, LANG_OF(doneness, done)) && heating_model(s, f, file, m, 2, 2, out);
}

static value eval_heating(sema *s, ozni_index a1, value fv, value nv) {
  if (fv.kind != V_FOOD || fv.f->file == NONE || a1 == 0 || nv.kind != V_QTY || !nv.q.known) {
    return unknown();
  }
  const food *f = fv.f;
  ozni_index file, section;
  ozni_index heat = estimates_of(s, f, &file, &section) ? child_section(s, file, section, "heating") : 0;
  ozni_str method = S(s, nd(s, s->file, a1)->text);
  char buf[64];
  if (heat == 0 || method.len >= sizeof buf) {
    return unknown();
  }
  ozni_copy(buf, method.p, method.len);
  buf[method.len] = '\0';
  ozni_index m = child_section(s, file, heat, buf);
  value out = {.kind = V_QTY};
  if (m == 0) {
    return unknown();
  }
  if (heating_field(s, file, m, "direct", &out.q)) {
    return out;
  }
  int64_t kl = ozni_rat_floor(nv.q.v.lo).num, kh = ozni_rat_ceil(nv.q.v.hi).num;
  return heating_model(s, f, file, m, kl, kh, &out.q) ? out : unknown();
}

static bool kitchen_read(const sema *s, const ozni_node *n) {
  const ozni_node *in = n->first != 0 ? nd(s, s->file, n->first) : nullptr;
  if (in == nullptr || in->kind != OZNI_N_Member || in->first == 0) {
    return false;
  }
  const ozni_node *base = nd(s, s->file, in->first);
  value local;
  if (base->kind != OZNI_N_Name || !str_is(S(s, base->text), "kitchen") ||
      (!s->in_decl && lookup_local(s, base->text, &local))) {
    return false;
  }
  return n->kind == OZNI_N_Member || (n->kind == OZNI_N_Call && str_is(S(s, in->text), "has") && in->next != 0);
}

static value eval_member(sema *s, const ozni_node *n) {
  const ozni_node *step = n;
  while (step->first != 0 && nd(s, s->file, step->first)->kind == OZNI_N_Member) {
    step = nd(s, s->file, step->first);
  }
  const ozni_node *base = step->first != 0 ? nd(s, s->file, step->first) : nullptr;
  value bv;
  if (!s->in_decl && base != nullptr && base->kind == OZNI_N_Name && lookup_local(s, base->text, &bv)) {
    ozni_str args[2] = {S(s, base->text), S(s, step->text)};
    diag_node(s, OZNI_D_NAM_valueField, s->file, step, args, 2);
    return unknown();
  }
  if (!kitchen_read(s, n)) {
    return unknown();
  }
  const ozni_node *inner = nd(s, s->file, n->first);
  ozni_str read = src_text(s, s->file, n);
  diag_node(s, OZNI_D_SCH_kitchenDependent, s->file, n, &read, 1);
  if (s->knode == 0) {
    return unknown();
  }
  for (ozni_index k = 0; k < ozni_table_count(s->kentries); k++) {
    const kentry *e = ozni_table_get(s->kentries, k);
    if (e->name != inner->text) {
      continue;
    }
    ozni_str field = S(s, n->text);
    char buf[64];
    value v = {.kind = V_QTY};
    if (field.len >= sizeof buf) {
      return unknown();
    }
    ozni_copy(buf, field.p, field.len);
    buf[field.len] = '\0';
    if (entry_field(s, e, buf, &v.q)) {
      return v;
    }
    if (!entry_states(s, e, n->text)) {
      ozni_str args[2] = {src_text(s, s->file, inner), field};
      diag_node(s, OZNI_D_NAM_valueField, s->file, n, args, 2);
    }
    return unknown();
  }
  ozni_str args[2] = {S(s, nd(s, s->file, inner->first)->text), S(s, inner->text)};
  diag_node(s, OZNI_D_NAM_valueField, s->file, inner, args, 2);
  return unknown();
}

typedef struct builtin {
  const char *name;
  uint32_t count;
  sort_kind sorts[3];
} builtin;

static const builtin *builtin_named(ozni_str name) {
  static const builtin all[] = {
      {"ceil", 1, {SORT_QTY}},
      {"floor", 1, {SORT_QTY}},
      {"min", 2, {SORT_QTY, SORT_QTY}},
      {"max", 2, {SORT_QTY, SORT_QTY}},
      {"len", 1, {SORT_LIST}},
      {"volume", 1, {SORT_FOOD}},
      {"heating", 3, {SORT_FOOD, SORT_NONE, SORT_QTY}},
      {"split", 2, {SORT_FOOD, SORT_QTY}},
  };
  for (size_t k = 0; k < sizeof all / sizeof all[0]; k++) {
    if (str_is(name, all[k].name)) {
      return &all[k];
    }
  }
  return nullptr;
}

static value eval_builtin(sema *s, const ozni_node *call, const builtin *b) {
  ozni_str name = word(b->name);
  ozni_index at[3] = {0, 0, 0};
  value v[3] = {unknown(), unknown(), unknown()};
  uint32_t given = 0, written = 0;
  bool fits = true, takes = str_is(name, "split");
  for (ozni_index arg = nd(s, s->file, call->first)->next; arg != 0; arg = nd(s, s->file, arg)->next) {
    const ozni_node *an = nd(s, s->file, arg);
    if (an->kind == OZNI_N_Annotation) {
      continue;
    }
    written++;
    if (an->kind != OZNI_N_NamedArg && given < b->count) {
      at[given] = arg;
      if (b->sorts[given] != SORT_NONE) {
        v[given] = eval(s, arg);
      }
      given++;
      continue;
    }
    ozni_index inner = an->kind == OZNI_N_NamedArg ? an->first : arg;
    value extra = inner != 0 ? eval(s, inner) : unknown();
    if (s->in_decl) {
      continue;
    }
    if (an->kind == OZNI_N_NamedArg) {
      ozni_str args[2] = {name, S(s, an->text)};
      diag_node(s, OZNI_D_NAM_unknownArgument, s->file, an, args, 2);
    } else {
      diag_node(s, OZNI_D_NAM_arity, s->file, an, &name, 1);
    }
    refuse(s, &extra);
    fits = false;
  }
  for (uint32_t k = 0; k < given && !s->in_decl; k++) {
    fits = one_fits(s, b->sorts[k], at[k], &v[k]) && fits;
  }
  if (written < b->count) {
    if (fits && !s->in_decl) {
      diag_node(s, OZNI_D_NAM_arity, s->file, call, &name, 1);
    }
    fits = false;
  }
  bool two = str_is(name, "min") || str_is(name, "max");
  if (fits && two && !s->in_decl && v[0].kind == V_QTY && v[1].kind == V_QTY && v[0].q.known && v[1].q.known &&
      !dims_equal(v[0].q.d, v[1].q.d)) {
    ozni_str args[2] = {S(s, dim_name_text(s, v[1].q.d)), S(s, dim_name_text(s, v[0].q.d))};
    diag_node(s, OZNI_D_TYP_dimension, s->file, nd(s, s->file, at[1]), args, 2);
    fits = false;
  }
  if (s->dry != 0) {
    return unknown();
  }
  if (!fits) {
    for (uint32_t k = 0; k < given && !s->in_decl; k++) {
      if (takes && b->sorts[k] == SORT_FOOD && v[k].kind == V_FOOD) {
        consume(s, &v[k], s->file, at[k]);
      } else {
        mention(&v[k]);
      }
    }
    return unknown();
  }
  value l = v[0], r = v[1];
  if (takes) {
    return eval_split(s, call, at[0], l, r);
  }
  if (str_is(name, "heating")) {
    return eval_heating(s, at[1], l, v[2]);
  }
  if (str_is(name, "volume")) {
    value out = {.kind = V_QTY};
    return l.kind == V_FOOD && to_volume(s, l.f, &out.q) ? out : unknown();
  }
  if (str_is(name, "ceil") || str_is(name, "floor")) {
    if (l.kind != V_QTY || !l.q.known) {
      return unknown();
    }
    bool up = str_is(name, "ceil");
    l.q.v.lo = up ? ozni_rat_ceil(l.q.v.lo) : ozni_rat_floor(l.q.v.lo);
    l.q.v.hi = up ? ozni_rat_ceil(l.q.v.hi) : ozni_rat_floor(l.q.v.hi);
    return l;
  }
  if (two) {
    if (l.kind != V_QTY || r.kind != V_QTY || !l.q.known || !r.q.known || !dims_equal(l.q.d, r.q.d)) {
      return unknown();
    }
    bool mn = str_is(name, "min");
    value out = l;
    out.q.v.lo = (ozni_rat_cmp(l.q.v.lo, r.q.v.lo) < 0) == mn ? l.q.v.lo : r.q.v.lo;
    out.q.v.hi = (ozni_rat_cmp(l.q.v.hi, r.q.v.hi) < 0) == mn ? l.q.v.hi : r.q.v.hi;
    return out;
  }
  if (str_is(name, "len")) {
    if (l.kind != V_LIST || l.items == nullptr) {
      return unknown();
    }
    value out = {.kind = V_QTY};
    out.q.v.lo = out.q.v.hi = ozni_rat_int(ozni_table_count(l.items));
    out.q.known = true;
    return out;
  }
  return unknown();
}

static value eval_range(sema *s, const ozni_node *n) {
  value l = eval(s, n->first), r = eval(s, nd(s, s->file, n->first)->next);
  if (l.kind != V_QTY || r.kind != V_QTY || !l.q.known || !r.q.known) {
    return unknown();
  }
  if (!dims_equal(l.q.d, r.q.d)) {
    ozni_str args[2] = {S(s, dim_name_text(s, l.q.d)), S(s, dim_name_text(s, r.q.d))};
    diag_node(s, OZNI_D_TYP_dimension, s->file, n, args, 2);
    return unknown();
  }
  value out = {.kind = V_QTY};
  out.q.v = ozni_rat_cmp(l.q.v.lo, r.q.v.lo) <= 0 ? (ozni_ival){l.q.v.lo, r.q.v.hi} : (ozni_ival){r.q.v.lo, l.q.v.hi};
  if (ozni_rat_cmp(out.q.v.lo, out.q.v.hi) > 0) {
    out.q.v = (ozni_ival){out.q.v.hi, out.q.v.lo};
  }
  out.q.d = l.q.d;
  out.q.known = true;
  return out;
}

static bool survey_evaluates(ozni_node_kind k) {
  return k == OZNI_N_Unstated || k == OZNI_N_Vague || k == OZNI_N_Bool || k == OZNI_N_Not || k == OZNI_N_Unary ||
         k == OZNI_N_Name || k == OZNI_N_Range || k == OZNI_N_Quantity || k == OZNI_N_Number ||
         k == OZNI_N_NumberRange || k == OZNI_N_String || k == OZNI_N_MlString || k == OZNI_N_List ||
         k == OZNI_N_Call || k == OZNI_N_Buy;
}

static value survey_node(sema *s, const ozni_node *n) {
  if (n->kind == OZNI_N_Annotation || n->kind == OZNI_N_BindName || n->kind == OZNI_N_Ingredients) {
    return unknown();
  }
  if (n->kind == OZNI_N_Make) {
    return eval_make(s, n);
  }
  ozni_index mark = ozni_table_count(s->scope);
  for (ozni_index c = n->first; c != 0; c = nd(s, s->file, c)->next) {
    eval(s, c);
  }
  if (n->kind == OZNI_N_Block) {
    ozni_table_truncate(s->scope, mark);
  }
  value bound = {.kind = V_UNKNOWN, .skipped = s->dry == 2};
  if (n->kind == OZNI_N_Let) {
    bind(s, n->text, bound);
  }
  for (ozni_index c = n->kind == OZNI_N_LetTuple ? n->first : 0; c != 0; c = nd(s, s->file, c)->next) {
    if (nd(s, s->file, c)->kind == OZNI_N_BindName) {
      bind(s, nd(s, s->file, c)->text, bound);
    }
  }
  return unknown();
}

static void survey(sema *s, ozni_index node, bool starved) {
  uint8_t outer = s->dry;
  s->dry = starved ? 2 : 1;
  if (node != 0) {
    eval(s, node);
  }
  s->dry = outer;
}

static value eval_inner(sema *s, ozni_index node) {
  const ozni_node *n = nd(s, s->file, node);
  if (s->dry != 0 && !survey_evaluates(n->kind)) {
    return survey_node(s, n);
  }
  if (n->kind == OZNI_N_Unstated) {
    return (value){.kind = V_UNKNOWN, .unstated = true};
  }
  if (n->kind == OZNI_N_Vague) {
    return (value){.kind = V_UNKNOWN, .vague = true};
  }
  if (n->kind == OZNI_N_Bool) {
    return (value){.kind = V_BOOL, .b = str_is(S(s, n->text), "true")};
  }
  if (n->kind == OZNI_N_Not && n->first != 0) {
    value v = eval(s, n->first);
    if (v.kind == V_BOOL) {
      v.b = !v.b;
    }
    return v;
  }
  if (n->kind == OZNI_N_Unary && n->first != 0) {
    value v = eval(s, n->first);
    if (v.kind == V_QTY && v.q.known && str_is(S(s, n->text), "-")) {
      ozni_rat lo = ozni_rat_neg(v.q.v.hi), hi = ozni_rat_neg(v.q.v.lo);
      v.q.v = (ozni_ival){lo, hi};
    }
    return v;
  }
  if (n->kind == OZNI_N_Member) {
    return eval_member(s, n);
  }
  if (n->kind == OZNI_N_Name) {
    value v;
    if (lookup_local(s, n->text, &v)) {
      if (s->dry == 2) {
        mention(&v);
      }
      return v;
    }
    ozni_index file, def;
    if (find_def(s, n->text, &file, &def)) {
      return unknown();
    }
    return (value){.kind = V_ENUM, .name = n->text};
  }
  if (n->kind == OZNI_N_Range && n->first != 0 && nd(s, s->file, n->first)->next != 0) {
    return eval_range(s, n);
  }
  if (n->kind == OZNI_N_Quantity) {
    value v = {.kind = V_QTY};
    if (!qty_of(s, s->mod, s->file, node, &v.q, true)) {
      return unknown();
    }
    return v;
  }
  if (n->kind == OZNI_N_Number || n->kind == OZNI_N_NumberRange) {
    value v = {.kind = V_QTY};
    ozni_str t = S(s, n->text);
    if (!ival_parse(t.p, t.len, &v.q.v)) {
      return unknown();
    }
    v.q.known = true;
    return v;
  }
  if (n->kind == OZNI_N_String || n->kind == OZNI_N_MlString) {
    return (value){.kind = V_STR, .name = n->text};
  }
  if (n->kind == OZNI_N_Binary) {
    return eval_binary(s, n);
  }
  if (n->kind == OZNI_N_Make) {
    return eval_make(s, n);
  }
  if (n->kind == OZNI_N_Buy) {
    return eval_buy(s, n);
  }
  if (n->kind == OZNI_N_Choose) {
    return eval_choose(s, n);
  }
  if (n->kind == OZNI_N_Assemble) {
    return eval_assemble(s, n, node);
  }
  if (n->kind == OZNI_N_List) {
    value v = {.kind = V_LIST};
    v.items = ozni_table_new(s->c->arena, sizeof(value));
    for (ozni_index c = n->first; v.items != nullptr && c != 0; c = nd(s, s->file, c)->next) {
      if (nd(s, s->file, c)->kind == OZNI_N_Annotation) {
        continue;
      }
      value item = eval(s, c);
      if (!ozni_table_push(v.items, &item, nullptr)) {
        s->c->oom = true;
      }
    }
    return v;
  }
  if (n->kind == OZNI_N_Call && n->first != 0) {
    const ozni_node *callee = nd(s, s->file, n->first);
    ozni_index afile, anode, cname = callee_name(s, s->file, n->first);
    if (cname != 0 && find_def(s, cname, &afile, &anode) && nd(s, afile, anode)->kind == OZNI_N_Action) {
      return call_action(s, s->file, node, afile, anode);
    }
    const builtin *b = callee->kind == OZNI_N_Name ? builtin_named(S(s, callee->text)) : nullptr;
    if (b != nullptr) {
      return eval_builtin(s, n, b);
    }
    if (s->dry == 0 && kitchen_read(s, n)) {
      value out = {.kind = V_BOOL, .b = s->knode == 0};
      const ozni_node *want = nd(s, s->file, callee->next);
      ozni_str read = src_text(s, s->file, n);
      diag_node(s, OZNI_D_SCH_kitchenDependent, s->file, n, &read, 1);
      for (ozni_index k = 0; s->knode != 0 && k < ozni_table_count(s->kentries); k++) {
        const kentry *e = ozni_table_get(s->kentries, k);
        ozni_qty count;
        bool none = entry_field(s, e, "count", &count) && ozni_rat_cmp(count.v.hi, ozni_rat_int(0)) <= 0;
        out.b = out.b || (!none && kind_has(s, e->kfile, e->knode, s->file, want, 0));
      }
      return out;
    }
    if (callee->kind == OZNI_N_Member) {
      const ozni_node *step = callee;
      while (step->first != 0 && nd(s, s->file, step->first)->kind == OZNI_N_Member) {
        step = nd(s, s->file, step->first);
      }
      const ozni_node *base = step->first != 0 ? nd(s, s->file, step->first) : nullptr;
      value bv;
      if (base != nullptr && base->kind == OZNI_N_Name && lookup_local(s, base->text, &bv)) {
        ozni_str args[2] = {S(s, base->text), S(s, step->text)};
        diag_node(s, OZNI_D_NAM_methodCall, s->file, step, args, 2);
      }
    }
    if (!s->in_decl && cname != 0 && find_def(s, cname, &afile, &anode)) {
      const char *word = ozni_decl_word(nd(s, afile, anode)->kind);
      ozni_str args[2] = {S(s, cname), {word, (uint32_t)strlen(word)}};
      diag_node(s, OZNI_D_NAM_notCallable, s->file, callee, args, 2);
    }
    for (ozni_index c = callee->next; c != 0; c = nd(s, s->file, c)->next) {
      eval(s, c);
    }
    return unknown();
  }
  return unknown();
}

static bool amount_dims(sema *s, ozni_dimvec d) {
  static const ozni_lang names[] = {LANG_ID(Mass), LANG_ID(Volume), LANG_ID(Count)};
  for (size_t k = 0; k < sizeof names / sizeof names[0]; k++) {
    int dim = dim_named(s, ozni_lang_name(names[k]));
    ozni_dimvec want = {{0}};
    if (dim >= 0) {
      want.e[dim] = 1;
      if (dims_equal(d, want)) {
        return true;
      }
    }
  }
  return false;
}

static bool serving_count(sema *s, ozni_qty *out) {
  if (s->servings_bad) {
    return false;
  }
  ozni_qty q = s->servings;
  ozni_index sf = s->ofile;
  ozni_index sv = s->onode != 0 ? options_value(s, intern(s, "servings", 8), &sf) : 0;
  if (!q.known && (sv == 0 || !value_qty(s, sf, sv, &q) || !q.known)) {
    return false;
  }
  int count = dim_named(s, LANG(Count));
  if (count >= 0 && q.d.e[count] == 1) {
    q.d.e[count] = 0;
  }
  if (!dimensionless(q.d)) {
    return false;
  }
  *out = q;
  return true;
}

static void eval_ingredients(sema *s, const ozni_node *n) {
  for (ozni_index it = n->first; it != 0 && !s->c->limit_hit; it = nd(s, s->file, it)->next) {
    const ozni_node *item = nd(s, s->file, it);
    if (!tick(s, s->file, item)) {
      return;
    }
    ozni_index type = 0, amount = 0, tnode = 0;
    for (ozni_index c = item->first; c != 0; c = nd(s, s->file, c)->next) {
      const ozni_node *cn = nd(s, s->file, c);
      if (cn->kind == OZNI_N_TypeRef) {
        type = cn->text;
        tnode = c;
      } else if (cn->kind != OZNI_N_Annotation) {
        amount = c;
      }
    }
    if (type == 0) {
      ozni_str nm = S(s, item->text);
      char buf[256];
      if (nm.len == 0 || nm.len >= sizeof buf) {
        continue;
      }
      ozni_copy(buf, nm.p, nm.len);
      if (buf[0] >= 'a' && buf[0] <= 'z') {
        buf[0] = (char)(buf[0] - 'a' + 'A');
      }
      type = intern(s, buf, nm.len);
    }
    food *f = tnode != 0 ? food_typed(s, s->file, tnode, true, 0) : food_new(s, type);
    if (f == nullptr) {
      return;
    }
    if (tnode == 0 && f->file != NONE) {
      add_contains_traits(s, f, f->file, f->node, 0);
    }
    collect_allergens(s, f);
    bool per = amount != 0 && nd(s, s->file, amount)->kind == OZNI_N_PerServing;
    ozni_index expr = per ? nd(s, s->file, amount)->first : amount;
    bool stated = expr != 0 && nd(s, s->file, expr)->kind == OZNI_N_Vague;
    uint8_t amount_origin = stated ? RO_VAGUE : RO_NULL;
    if (stated) {
      f->vague = true;
      if (!record_on(s, mod_at(s, s->mod))) {
        ozni_str arg = S(s, item->text);
        diag_node(s, OZNI_D_TYP_vagueAmount, s->file, nd(s, s->file, expr), &arg, 1);
      }
    } else if (expr != 0) {
      value v = eval(s, expr);
      f->unstated = v.unstated && !per;
      stated = v.kind == V_QTY || v.unstated;
      amount_origin = v.unstated ? RO_UNSTATED : v.kind == V_QTY ? RO_STATED : RO_NULL;
      if (v.kind == V_QTY && v.q.known && amount_dims(s, v.q.d) && ozni_rat_cmp(v.q.v.lo, ozni_rat_int(0)) <= 0) {
        ozni_str args[2] = {S(s, item->text), src_text(s, s->file, nd(s, s->file, amount))};
        diag_node(s, OZNI_D_TYP_nonPositiveAmount, s->file, nd(s, s->file, amount), args, 2);
      }
      ozni_qty servings;
      if (per && v.kind == V_QTY && v.q.known && !serving_count(s, &servings)) {
        if (!s->servings_bad) {
          diag_node(s, OZNI_D_TYP_servingsUnknown, s->file, nd(s, s->file, amount), nullptr, 0);
        }
        v = unknown();
      } else if (per && v.kind == V_QTY && v.q.known && !ival_mul(v.q.v, servings.v, &v.q.v)) {
        v = unknown();
      }
      if (v.kind == V_QTY && v.q.known && !amount_dims(s, v.q.d)) {
        ozni_str args[2] = {S(s, dim_name_text(s, v.q.d)), S(s, named(s, LANG(Mass)))};
        diag_node(s, OZNI_D_TYP_dimension, s->file, nd(s, s->file, amount), args, 2);
      } else if (v.kind == V_QTY && v.q.known) {
        f->amount = v.q;
      }
    }
    rslot_add(s, (rslot){RS_INGREDIENT, RO_STATED, item->text, 0, 0, s->file, it});
    rslot_add(s, (rslot){RS_AMOUNT, amount_origin, item->text, 0, 0, s->file, it});
    if (!stated && record_on(s, mod_at(s, s->mod))) {
      ozni_str arg = S(s, item->text);
      diag_node(s, OZNI_D_REC_amountMissing, s->file, item, &arg, 1);
    }
    f->in_label = item->text;
    value fv = {.kind = V_FOOD, .f = f, .ref = item->text};
    bind(s, item->text, fv);
    uint32_t name_end = item->name_end > item->name_start ? item->name_end : item->span.start + S(s, item->text).len;
    uint32_t name_start = item->name_end > item->name_start ? item->name_start : item->span.start;
    track(s, &fv, (ozni_span){s->file, name_start, name_end}, item->text);
    decl_ing di = {item->text, f};
    if (s->decl_ings != nullptr && !ozni_table_push(s->decl_ings, &di, nullptr)) {
      s->c->oom = true;
    }
    if (printing(s)) {
      ozni_buf_puts(s->out, "  ");
      ozni_str nm = S(s, item->text);
      ozni_buf_put(s->out, nm.p, nm.len);
      ozni_buf_puts(s->out, " : ");
      put_food_line(s, s->out, f);
      ozni_buf_puts(s->out, "\n");
    }
  }
}

static void label(food *f, ozni_index name, ozni_span span) {
  if (f != nullptr && f->label == 0) {
    f->label = name;
    f->label_span = span;
  }
}

static void tick_annotations(sema *s, const ozni_node *n) {
  for (ozni_index c = n->first; c != 0; c = nd(s, s->file, c)->next) {
    if (nd(s, s->file, c)->kind == OZNI_N_Annotation) {
      tick(s, s->file, nd(s, s->file, c));
    }
  }
}

static void eval_scoped(sema *s, ozni_index block) {
  ozni_index mark = ozni_table_count(s->scope);
  eval_block(s, block);
  ozni_table_truncate(s->scope, mark);
}

static void kitchen_gap(sema *s, ozni_index node, bool report, ozni_index *read, bool *carried) {
  const ozni_node *n = nd(s, s->file, node);
  value v;
  if (n->kind == OZNI_N_Annotation || n->kind == OZNI_N_BindName || n->kind == OZNI_N_Block) {
    return;
  }
  if (n->kind == OZNI_N_Name) {
    *carried = *carried || (lookup_local(s, n->text, &v) && v.skipped);
    return;
  }
  if (kitchen_read(s, n)) {
    *read = *read != 0 ? *read : node;
    if (report) {
      ozni_str text = src_text(s, s->file, n);
      diag_node(s, OZNI_D_SCH_kitchenDependent, s->file, n, &text, 1);
    }
    return;
  }
  ozni_index c = n->kind == OZNI_N_Call && n->first != 0 ? nd(s, s->file, n->first)->next : n->first;
  for (; c != 0 && n->kind != OZNI_N_Member; c = nd(s, s->file, c)->next) {
    kitchen_gap(s, c, report, read, carried);
  }
}

static void leave_unevaluated(sema *s) {
  mention(&s->last);
  s->last = unknown();
  s->last_node = 0;
  s->broken = true;
}

static bool kitchen_skips(sema *s, ozni_index stmt, ozni_index expr) {
  ozni_index read = 0;
  bool carried = false;
  if (s->knode != 0) {
    return false;
  }
  kitchen_gap(s, expr, false, &read, &carried);
  if (read == 0 && !carried) {
    return false;
  }
  kitchen_gap(s, expr, true, &read, &carried);
  if (read != 0 && s->entry_run) {
    ozni_str arg = src_text(s, s->file, nd(s, s->file, read));
    diag_node(s, OZNI_D_ASM_notEvaluated, s->file, nd(s, s->file, stmt), &arg, 1);
  }
  survey(s, stmt, true);
  leave_unevaluated(s);
  s->kitchen_missed = true;
  return true;
}

static bool reported_in(const sema *s, const ozni_node *n) {
  for (ozni_index k = 0; k < ozni_table_count(s->c->diags); k++) {
    const ozni_diag *d = ozni_table_get(s->c->diags, k);
    if (d->span.file == s->file && d->span.start >= n->span.start && d->span.end <= n->span.end &&
        d->id != OZNI_D_SCH_kitchenDependent && d->id != OZNI_D_TYP_servingsUnknown) {
      return true;
    }
  }
  return false;
}

static bool reads_servings(const sema *s, ozni_index node) {
  const ozni_node *n = nd(s, s->file, node);
  value v;
  if (n->kind == OZNI_N_Name) {
    return str_is(S(s, n->text), "servings") && !lookup_local(s, n->text, &v);
  }
  for (ozni_index c = n->first; c != 0; c = nd(s, s->file, c)->next) {
    if (reads_servings(s, c)) {
      return true;
    }
  }
  return false;
}

static bool servings_missed(const sema *s, ozni_index expr) {
  return reads_servings(s, expr) && !reported_in(s, nd(s, s->file, expr));
}

static bool closed(sema *s, ozni_index node) {
  const ozni_node *n = nd(s, s->file, node);
  ozni_node_kind k = n->kind;
  value v;
  ozni_index df, dn;
  if (k == OZNI_N_Name) {
    return lookup_local(s, n->text, &v) ? v.kind != V_UNKNOWN
                                        : find_def(s, n->text, &df, &dn) || value_name(s, n->text);
  }
  if (k == OZNI_N_Quantity || k == OZNI_N_Number || k == OZNI_N_NumberRange || k == OZNI_N_String ||
      k == OZNI_N_MlString || k == OZNI_N_Bool) {
    return true;
  }
  if (k != OZNI_N_Binary && k != OZNI_N_Unary && k != OZNI_N_Not && k != OZNI_N_Range && k != OZNI_N_List) {
    return false;
  }
  for (ozni_index c = n->first; c != 0; c = nd(s, s->file, c)->next) {
    if (!closed(s, c)) {
      return false;
    }
  }
  return true;
}

static void undecided(sema *s, ozni_index expr, const value *v, const char *want, bool starved) {
  const ozni_node *n = nd(s, s->file, expr);
  if (starved) {
    if (!s->servings_bad) {
      diag_node(s, OZNI_D_TYP_servingsUnknown, s->file, n, nullptr, 0);
    }
    leave_unevaluated(s);
    return;
  }
  const char *found = found_word(s, s->file, expr, v);
  if (found == nullptr && v->kind == V_UNKNOWN && closed(s, expr) && !reported_in(s, n)) {
    found = kind_word(V_UNKNOWN);
  }
  if (found != nullptr) {
    ozni_str args[2] = {word(want), word(found)};
    diag_node(s, OZNI_D_TYP_type, s->file, n, args, 2);
  }
}

static void eval_if(sema *s, ozni_index node) {
  const ozni_node *n = nd(s, s->file, node);
  if (!tick(s, s->file, n) || n->first == 0 || kitchen_skips(s, node, n->first)) {
    return;
  }
  value cond = eval(s, n->first);
  ozni_index then = nd(s, s->file, n->first)->next;
  ozni_index other = then != 0 ? nd(s, s->file, then)->next : 0;
  if (cond.kind != V_BOOL) {
    bool starved = servings_missed(s, n->first);
    survey(s, then, starved);
    survey(s, other, starved);
    undecided(s, n->first, &cond, "Bool", starved);
    return;
  }
  ozni_index pick = cond.b ? then : other;
  survey(s, cond.b ? other : then, false);
  if (pick != 0 && nd(s, s->file, pick)->kind == OZNI_N_If) {
    eval_if(s, pick);
  } else if (pick != 0) {
    eval_scoped(s, pick);
  }
}

static bool count_of(sema *s, const value *v, uint32_t *out) {
  int count = dim_named(s, LANG(Count));
  ozni_dimvec d = v->q.d;
  if (count >= 0 && d.e[count] == 1) {
    d.e[count] = 0;
  }
  if (v->kind != V_QTY || !v->q.known || !dimensionless(d) || ozni_rat_cmp(v->q.v.lo, v->q.v.hi) != 0 ||
      v->q.v.lo.den != 1 || v->q.v.lo.num < 0 || v->q.v.lo.num > 100000) {
    return false;
  }
  *out = (uint32_t)v->q.v.lo.num;
  return true;
}

static void eval_repeat(sema *s, ozni_index node) {
  const ozni_node *n = nd(s, s->file, node);
  if (!tick(s, s->file, n) || n->first == 0 || kitchen_skips(s, node, n->first)) {
    return;
  }
  value count = eval(s, n->first);
  ozni_index body = nd(s, s->file, n->first)->next;
  uint32_t times = 0;
  if (!count_of(s, &count, &times)) {
    bool starved = servings_missed(s, n->first);
    survey(s, body, starved);
    count.kind = count.kind == V_QTY ? V_UNDECIDED : count.kind;
    undecided(s, n->first, &count, LANG(Count), starved);
    return;
  }
  if (times == 0) {
    survey(s, body, false);
  }
  s->untracked++;
  for (uint32_t k = 0; k < times && body != 0 && !s->c->limit_hit && !s->c->oom; k++) {
    eval_scoped(s, body);
  }
  s->untracked--;
}

static ozni_index group_of(sema *s, const ozni_node *stmt, ozni_index outer) {
  for (ozni_index c = stmt->first; c != 0; c = nd(s, s->file, c)->next) {
    const ozni_node *an = nd(s, s->file, c);
    if (an->kind == OZNI_N_Annotation && str_is(S(s, an->text), "group") && an->first != 0) {
      return nd(s, s->file, an->first)->text;
    }
  }
  return outer;
}

static void use_within(sema *s, ozni_index holder, ozni_index name, const value *v) {
  for (ozni_index c = nd(s, s->file, holder)->first; c != 0; c = nd(s, s->file, c)->next) {
    const ozni_node *an = nd(s, s->file, c);
    ozni_qty q;
    if (an->kind != OZNI_N_Annotation || !str_is(S(s, an->text), "useWithin") || an->first == 0 ||
        !qty_of(s, s->mod, s->file, an->first, &q, false)) {
      continue;
    }
    ozni_dimvec time = {{0}};
    int dim = dim_index(s, named(s, LANG(Time)));
    if (dim >= 0) {
      time.e[dim] = 1;
    }
    if (!dims_equal(q.d, time) || v->kind != V_FOOD || v->f == nullptr) {
      continue;
    }
    if (v->f->in_label != 0) {
      ozni_str arg = S(s, an->text);
      diag_node(s, OZNI_D_TYP_annotationTarget, s->file, an, &arg, 1);
      continue;
    }
    use_limit lim = {v->f->irn, q.v.hi, s->file, c, name, holder};
    if (ir_on(s) && v->f->irn != 0 && !ozni_table_push(s->use_limits, &lim, nullptr)) {
      s->c->oom = true;
    }
  }
}

static void count_statement(sema *s, ozni_index file, ozni_index node) {
  if (s->stmt_counts == nullptr || !s->rec_dish) {
    return;
  }
  for (ozni_index k = 0; k < ozni_table_count(s->stmt_counts); k++) {
    stmt_count *c = ozni_table_at(s->stmt_counts, k);
    if (c->file == file && c->node == node) {
      c->n++;
      return;
    }
  }
  stmt_count c = {file, node, 1};
  if (!ozni_table_push(s->stmt_counts, &c, nullptr)) {
    s->c->oom = true;
  }
}

static uint32_t statement_count(const sema *s, ozni_index file, ozni_index node) {
  for (ozni_index k = 0; s->stmt_counts != nullptr && k < ozni_table_count(s->stmt_counts); k++) {
    const stmt_count *c = ozni_table_get(s->stmt_counts, k);
    if (c->file == file && c->node == node) {
      return c->n;
    }
  }
  return 1;
}

static bool value_fits(sema *s, ozni_index node, const value *v, bool bound) {
  if (v->kind == V_LIST) {
    return foods_fit(s, s->file, node, v);
  }
  if (v->kind == V_FOOD || v->kind == V_QTY || v->kind == V_BOOL || v->kind == V_TUPLE || v->kind == V_UNDECIDED ||
      v->kind == V_CHOICE || (v->kind == V_NONE && (!bound || nd(s, s->file, node)->kind == OZNI_N_Make))) {
    return true;
  }
  const char *found = found_word(s, s->file, node, v);
  sort_error(s, (sort){.kind = SORT_VALUE}, s->file, node, found);
  return found == nullptr;
}

static void count_error(sema *s, const ozni_node *at, uint32_t given, uint32_t named) {
  ozni_buf gb = {.a = s->c->allocator}, nb = {.a = s->c->allocator};
  ozni_buf_putu(&gb, given);
  ozni_buf_putu(&nb, named);
  if (gb.failed || nb.failed) {
    s->c->oom = true;
  } else {
    ozni_str args[2] = {{gb.p, (uint32_t)gb.len}, {nb.p, (uint32_t)nb.len}};
    diag(s, OZNI_D_TYP_type, s->file, at->name_start, at->name_end, args, 2);
  }
  ozni_buf_discard(&gb);
  ozni_buf_discard(&nb);
}

static bool failed(const sema *s, const value *v) {
  return s->cframe == nullptr && v->kind == V_UNKNOWN && !v->unstated && !v->vague;
}

static void eval_block(sema *s, ozni_index block) {
  const ozni_node *bn = nd(s, s->file, block);
  if (!enter(s, s->file, bn) || !tick(s, s->file, bn)) {
    s->depth--;
    return;
  }
  for (ozni_index st = bn->first; st != 0 && !s->c->oom && !s->c->limit_hit; st = nd(s, s->file, st)->next) {
    const ozni_node *n = nd(s, s->file, st);
    if (s->cframe == nullptr && s->make_depth == 0) {
      s->stmt_file = s->file;
      s->stmt_node = st;
      count_statement(s, s->file, st);
    }
    if (n->kind == OZNI_N_Ingredients) {
      if (tick(s, s->file, n)) {
        eval_ingredients(s, n);
      }
    } else if (n->kind == OZNI_N_Let) {
      if (!tick(s, s->file, n)) {
        break;
      }
      if (kitchen_skips(s, st, st)) {
        continue;
      }
      tick_annotations(s, n);
      ozni_index outer_group = s->group_key;
      s->group_key = group_of(s, n, outer_group);
      ozni_index vessel_ann = 0;
      for (ozni_index c = n->first != 0 ? nd(s, s->file, n->first)->next : 0; c != 0; c = nd(s, s->file, c)->next) {
        const ozni_node *an = nd(s, s->file, c);
        if (an->kind == OZNI_N_Annotation && (str_is(S(s, an->text), "sameVessel") || str_is(S(s, an->text), "newVessel"))) {
          vessel_ann = c;
          s->vessel_note = str_is(S(s, an->text), "sameVessel") ? 1 : 2;
        }
      }
      s->vessel_file = s->file;
      s->vessel_node = vessel_ann != 0 ? n->first : 0;
      s->vessel_ok = false;
      value v = n->first != 0 ? eval(s, n->first) : unknown();
      if (n->first != 0 && !value_fits(s, n->first, &v, true)) {
        v = unknown();
      }
      if (vessel_ann != 0 && s->vessel_note == 1 && !s->vessel_ok) {
        ozni_str arg = S(s, nd(s, s->file, vessel_ann)->text);
        diag_node(s, OZNI_D_TYP_annotationTarget, s->file, nd(s, s->file, vessel_ann), &arg, 1);
      }
      s->vessel_node = 0;
      s->vessel_note = 0;
      s->group_key = outer_group;
      use_within(s, st, n->text, &v);
      s->broken = s->broken || failed(s, &v);
      if (v.kind == V_FOOD) {
        label(v.f, n->text, (ozni_span){s->file, n->name_start, n->name_end});
        s->last = v;
        s->last_node = n->first;
      }
      track(s, &v, (ozni_span){s->file, n->name_start, n->name_end}, n->text);
      bind(s, n->text, v);
    } else if (n->kind == OZNI_N_LetTuple) {
      if (!tick(s, s->file, n)) {
        break;
      }
      if (kitchen_skips(s, st, st)) {
        continue;
      }
      value v = unknown();
      ozni_index expr = 0;
      for (ozni_index c = n->first; c != 0; c = nd(s, s->file, c)->next) {
        if (nd(s, s->file, c)->kind != OZNI_N_BindName && nd(s, s->file, c)->kind != OZNI_N_Annotation) {
          expr = c;
        }
      }
      tick_annotations(s, n);
      ozni_index outer_group = s->group_key;
      s->group_key = group_of(s, n, outer_group);
      if (expr != 0) {
        v = eval(s, expr);
      }
      if (expr != 0 && !value_fits(s, expr, &v, true)) {
        v = unknown();
      }
      s->group_key = outer_group;
      s->broken = s->broken || failed(s, &v);
      if (v.kind == V_TUPLE) {
        s->last = v;
        s->last_node = expr;
      }
      uint32_t names = 0, given = v.kind == V_TUPLE && v.items != nullptr ? ozni_table_count(v.items) : 1;
      for (ozni_index c = n->first; c != 0; c = nd(s, s->file, c)->next) {
        names += nd(s, s->file, c)->kind == OZNI_N_BindName ? 1 : 0;
      }
      bool matched = v.kind == V_UNKNOWN || v.kind == V_ENUM || v.kind == V_UNDECIDED || names == given;
      if (!matched) {
        count_error(s, n, given, names);
      }
      ozni_index k = 0;
      for (ozni_index c = n->first; c != 0; c = nd(s, s->file, c)->next) {
        const ozni_node *bnd = nd(s, s->file, c);
        if (bnd->kind != OZNI_N_BindName) {
          continue;
        }
        value item = {.kind = V_UNKNOWN, .skipped = v.kind == V_UNKNOWN && v.skipped};
        if (matched && v.kind == V_TUPLE && v.items != nullptr && k < ozni_table_count(v.items)) {
          item = *(const value *)ozni_table_get(v.items, k);
        }
        if (item.kind == V_FOOD) {
          label(item.f, bnd->text, bnd->span);
        }
        bind(s, bnd->text, item);
        k++;
      }
    } else if (n->kind == OZNI_N_Serve) {
      if (tick(s, s->file, n) && !kitchen_skips(s, st, st)) {
        eval_serve(s, n);
      }
    } else if (n->kind == OZNI_N_If) {
      eval_if(s, st);
    } else if (n->kind == OZNI_N_Repeat) {
      eval_repeat(s, st);
    } else if (!kitchen_skips(s, st, st)) {
      value v = eval(s, st);
      if (!value_fits(s, st, &v, false)) {
        v = unknown();
      }
      use_within(s, st, 0, &v);
      track(s, &v, (ozni_span){s->file, n->span.start, n->span.end}, 0);
      s->broken = s->broken || failed(s, &v);
      if (v.kind == V_FOOD) {
        s->last = v;
        s->last_node = st;
      }
    }
  }
  s->depth--;
}

static void plate_capacity(sema *s, const ozni_node *item, const food *f, ozni_index vessel) {
  ozni_qty per = f->amount;
  if (!per.known || (s->servings.known && !ival_divide(per.v, s->servings.v, &per.v))) {
    return;
  }
  for (ozni_index k = 0; s->knode != 0 && k < ozni_table_count(s->kentries); k++) {
    const kentry *e = ozni_table_get(s->kentries, k);
    ozni_qty cap;
    if (nd(s, e->kfile, e->knode)->text != vessel || !entry_field(s, e, "capacity", &cap)) {
      continue;
    }
    food tmp = *f;
    tmp.amount = per;
    ozni_qty have, need;
    if (amount_in(s, &tmp, cap, &need, &have) && ozni_rat_cmp(need.v.hi, have.v.lo) > 0) {
      ozni_buf pb = {.a = s->c->allocator}, cb = {.a = s->c->allocator};
      put_qty(s, &pb, per);
      put_qty(s, &cb, cap);
      if (pb.failed || cb.failed) {
        s->c->oom = true;
      } else {
        ozni_str args[3] = {S(s, vessel), {pb.p, (uint32_t)pb.len}, {cb.p, (uint32_t)cb.len}};
        diag_node(s, OZNI_D_SCH_vesselOverflow, s->file, item, args, 3);
      }
      ozni_buf_discard(&pb);
      ozni_buf_discard(&cb);
      return;
    }
  }
}

static void put_serve_header(sema *s, const ozni_node *serve) {
  ozni_buf *b = s->out;
  ozni_buf_puts(b, "  serve ");
  ozni_str name = S(s, serve->text);
  ozni_buf_put(b, name.p, name.len);
  for (ozni_index c = serve->first; c != 0; c = nd(s, s->file, c)->next) {
    const ozni_node *cn = nd(s, s->file, c);
    if (cn->kind != OZNI_N_After) {
      continue;
    }
    ozni_buf_puts(b, " after ");
    ozni_str prev = S(s, cn->text);
    ozni_buf_put(b, prev.p, prev.len);
    ozni_qty gap;
    if (cn->first != 0 && qty_of(s, s->mod, s->file, cn->first, &gap, true)) {
      ozni_buf_puts(b, " + ");
      put_qty(s, b, gap);
    }
  }
  ozni_buf_puts(b, "\n");
}

static void plate_annotations(sema *s, const ozni_node *plate) {
  for (ozni_index c = plate->first; c != 0; c = nd(s, s->file, c)->next) {
    const ozni_node *cn = nd(s, s->file, c);
    ozni_index pf, pnode;
    if (cn->kind != OZNI_N_Annotation || !find_def(s, cn->text, &pf, &pnode) ||
        nd(s, pf, pnode)->kind != OZNI_N_Property) {
      continue;
    }
    const ozni_node *body = nd(s, pf, pnode)->first != 0 ? nd(s, pf, nd(s, pf, pnode)->first) : nullptr;
    if (body == nullptr || body->kind != OZNI_N_Call) {
      continue;
    }
  }
}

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
  ozni_index items[16];
  uint32_t nitems;
} plate_info;

typedef struct plate_unit {
  ozni_index entry;
  uint32_t number;
} plate_unit;

static uint8_t timing_of(sema *s, ozni_index file, ozni_index holder, ozni_rat *limit, ozni_index *on) {
  for (ozni_index c = nd(s, file, holder)->first; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *an = nd(s, file, c);
    if (an->kind != OZNI_N_Annotation) {
      continue;
    }
    ozni_str name = S(s, an->text);
    ozni_index af = file, first = an->first, pf, pn;
    bool direct = str_is(name, "chilled") || str_is(name, "frozen") || str_is(name, "serveWithin") ||
                  str_is(name, "keepWarm");
    const ozni_node *made = !direct && find_from(s, file, an->text, &pf, &pn) &&
                                    nd(s, pf, pn)->kind == OZNI_N_Property && nd(s, pf, pn)->first != 0
                                ? nd(s, pf, nd(s, pf, pn)->first)
                                : nullptr;
    if (made != nullptr && made->kind == OZNI_N_Call && made->first != 0) {
      name = S(s, nd(s, pf, made->first)->text);
      af = pf;
      first = nd(s, pf, made->first)->next;
      while (first != 0 && nd(s, af, first)->kind == OZNI_N_CallArgs) {
        first = nd(s, af, first)->first;
      }
    }
    ozni_qty q;
    if (str_is(name, "chilled")) {
      return TIMING_CHILLED;
    }
    if (str_is(name, "frozen")) {
      return TIMING_FROZEN;
    }
    if (str_is(name, "serveWithin") && first != 0 && qty_of(s, mod_at_node(s, af, first), af, first, &q, false)) {
      *limit = q.v.hi;
      return TIMING_WITHIN;
    }
    if (str_is(name, "keepWarm")) {
      *limit = ozni_rat_int(0);
      for (ozni_index a = first; a != 0; a = nd(s, af, a)->next) {
        const ozni_node *na = nd(s, af, a);
        if (na->kind == OZNI_N_NamedArg && na->first != 0 && str_is(S(s, na->text), "on")) {
          *on = nd(s, af, na->first)->text;
        } else if (na->kind == OZNI_N_NamedArg && na->first != 0 && str_is(S(s, na->text), "max") &&
                   qty_of(s, mod_at_node(s, af, na->first), af, na->first, &q, false)) {
          *limit = q.v.hi;
        }
      }
      return TIMING_WARM;
    }
  }
  return TIMING_NONE;
}

static uint32_t plate_people(sema *s) {
  value pv;
  ozni_qty q;
  if (lookup_local(s, intern(s, "people", 6), &pv) && pv.kind == V_QTY && pv.q.known && pv.q.v.lo.den == 1 &&
      pv.q.v.lo.num > 0 && pv.q.v.lo.num < 10000) {
    return (uint32_t)pv.q.v.lo.num;
  }
  if (s->servings.known && s->servings.v.lo.den == 1 && s->servings.v.lo.num > 0 && s->servings.v.lo.num < 10000) {
    return (uint32_t)s->servings.v.lo.num;
  }
  ozni_index sf = s->ofile;
  ozni_index sv = s->onode != 0 ? options_value(s, intern(s, "servings", 8), &sf) : 0;
  if (sv != 0 && value_qty(s, sf, sv, &q) && q.v.lo.den == 1 && q.v.lo.num > 0 && q.v.lo.num < 10000) {
    return (uint32_t)q.v.lo.num;
  }
  uint32_t diners;
  return diners_list(s, &diners) != 0 && diners < 10000 ? diners : 1;
}

static uint32_t vessel_names(sema *s, ozni_index file, ozni_index node, ozni_index *out, uint32_t n, uint32_t cap) {
  const ozni_node *vn = nd(s, file, node);
  if (n >= cap) {
    return n;
  }
  if (vn->kind == OZNI_N_Name || vn->kind == OZNI_N_TypeRef) {
    ozni_index pf, pn;
    const ozni_node *body = find_from(s, file, vn->text, &pf, &pn) && nd(s, pf, pn)->kind == OZNI_N_Property &&
                                    nd(s, pf, pn)->first != 0
                                ? nd(s, pf, nd(s, pf, pn)->first)
                                : nullptr;
    if (body != nullptr && body->kind == OZNI_N_Call && body->first != 0 &&
        str_is(S(s, nd(s, pf, body->first)->text), "vesselOrder")) {
      for (ozni_index a = nd(s, pf, body->first)->next; a != 0; a = nd(s, pf, a)->next) {
        n = vessel_names(s, pf, a, out, n, cap);
      }
      return n;
    }
    out[n++] = vn->text;
    return n;
  }
  for (ozni_index c = vn->kind == OZNI_N_NamedArg ? 0 : vn->first; c != 0; c = nd(s, file, c)->next) {
    n = vessel_names(s, file, c, out, n, cap);
  }
  return n;
}

static bool kind_is(sema *s, ozni_index kfile, ozni_index knode, ozni_index name, uint32_t depth);

static void allocate_vessels(sema *s, const ozni_node *pn, ozni_index on, const food *dish, plate_info *info) {
  ozni_index names[16];
  uint32_t nn = 0;
  if (on != 0) {
    for (ozni_index v = nd(s, s->file, on)->first; v != 0; v = nd(s, s->file, v)->next) {
      if (ozni_ref_allowed(s->pr, s->mod, OZNI_REF_PLATE_ON, nd(s, s->file, v)->text)) {
        nn = vessel_names(s, s->file, v, names, nn, 16);
      }
    }
  } else if (dish != nullptr && dish->made_node != 0) {
    for (ozni_index c = nd(s, dish->made_file, dish->made_node)->first; c != 0;
         c = nd(s, dish->made_file, c)->next) {
      const ozni_node *an = nd(s, dish->made_file, c);
      for (ozni_index a = an->kind == OZNI_N_Annotation && str_is(S(s, an->text), "vessel") ? an->first : 0; a != 0;
           a = nd(s, dish->made_file, a)->next) {
        nn = vessel_names(s, dish->made_file, a, names, nn, 16);
      }
    }
  }
  bool any = false;
  for (ozni_index k = 0; s->kentries != nullptr && k < ozni_table_count(s->kentries); k++) {
    const kentry *e = ozni_table_get(s->kentries, k);
    any = any || nd(s, e->kfile, e->knode)->kind == OZNI_N_Vessel;
  }
  if (!any || nn == 0 || s->vessel_used == nullptr) {
    return;
  }
  uint32_t need = str_is(S(s, pn->text), "shared") ? 1 : plate_people(s), got = 0, have = 0;
  info->first_unit = ozni_table_count(s->plate_units);
  for (uint32_t i = 0; i < nn; i++) {
    uint32_t from_this = 0;
    for (ozni_index k = 0; k < ozni_table_count(s->kentries); k++) {
      const kentry *e = ozni_table_get(s->kentries, k);
      if (nd(s, e->kfile, e->knode)->kind != OZNI_N_Vessel || !kind_is(s, e->kfile, e->knode, names[i], 0)) {
        continue;
      }
      ozni_qty count;
      uint32_t total = entry_field(s, e, "count", &count) && count.v.lo.den == 1 ? (uint32_t)count.v.lo.num : 1;
      uint32_t *used = nullptr;
      for (ozni_index u = 0; u + 1 < ozni_table_count(s->vessel_used); u += 2) {
        if (*(const uint32_t *)ozni_table_get(s->vessel_used, u) == k) {
          used = ozni_table_at(s->vessel_used, u + 1);
        }
      }
      if (used == nullptr) {
        uint32_t pair[2] = {k, 0};
        if (!ozni_table_push(s->vessel_used, &pair[0], nullptr) || !ozni_table_push(s->vessel_used, &pair[1], nullptr)) {
          s->c->oom = true;
          return;
        }
        used = ozni_table_at(s->vessel_used, ozni_table_count(s->vessel_used) - 1);
      }
      bool seen = false;
      for (uint32_t j = 0; j < i; j++) {
        seen = seen || kind_is(s, e->kfile, e->knode, names[j], 0);
      }
      if (seen) {
        continue;
      }
      have += total;
      while (got < need && *used < total) {
        plate_unit pu = {e->name, ++*used};
        if (!ozni_table_push(s->plate_units, &pu, nullptr)) {
          s->c->oom = true;
        }
        got++;
        from_this++;
        info->nunits++;
      }
    }
    if (i > 0 && from_this > 0) {
      char num[16];
      size_t len = 0;
      char rev[16];
      for (uint32_t x = from_this; len == 0 || x != 0; x /= 10) {
        rev[len++] = (char)('0' + x % 10);
      }
      for (size_t j = 0; j < len; j++) {
        num[j] = rev[len - 1 - j];
      }
      ozni_str args[2] = {S(s, names[i]), {num, (uint32_t)len}};
      diag_node(s, OZNI_D_KIT_vesselSubstituted, s->file, pn, args, 2);
    }
  }
  if (got < need) {
    ozni_buf b = {.a = s->c->allocator};
    for (uint32_t i = 0; i < nn; i++) {
      ozni_str nm = S(s, names[i]);
      ozni_buf_puts(&b, i == 0 ? "" : " or ");
      ozni_buf_put(&b, nm.p, nm.len);
    }
    char need_txt[16], have_txt[16], rev[16];
    size_t nl = 0, hl = 0, len = 0;
    for (uint32_t x = need; len == 0 || x != 0; x /= 10) {
      rev[len++] = (char)('0' + x % 10);
    }
    while (len > 0) {
      need_txt[nl++] = rev[--len];
    }
    for (uint32_t x = have; len == 0 || x != 0; x /= 10) {
      rev[len++] = (char)('0' + x % 10);
    }
    while (len > 0) {
      have_txt[hl++] = rev[--len];
    }
    if (b.failed) {
      s->c->oom = true;
    } else {
      ozni_str args[3] = {{b.p != nullptr ? b.p : "", (uint32_t)b.len}, {need_txt, (uint32_t)nl},
                          {have_txt, (uint32_t)hl}};
      diag_node(s, OZNI_D_KIT_vesselShortage, s->file, pn, args, 3);
    }
    ozni_buf_discard(&b);
  }
}

static void ir_main_wave(sema *s) {
  ozni_index pair[2] = {intern(s, "main", 4), ++s->wave_no};
  if (!ozni_table_push(s->wave_names, pair, nullptr) || !ozni_table_push(s->wave_names, pair + 1, nullptr)) {
    s->c->oom = true;
  }
  ozni_buf b = {.a = s->c->allocator};
  ozni_buf_putu(&b, s->wave_no);
  ozni_ir_node node = {.kind = OZNI_IR_WAVE, .label = pair[0], .wave = s->wave_no, .text = ir_text(s, &b)};
  wave_info w = {ir_add(s, node), ozni_rat_int(0)};
  if (s->wave_infos != nullptr && !ozni_table_push(s->wave_infos, &w, nullptr)) {
    s->c->oom = true;
  }
}

static void ir_wave(sema *s, const ozni_node *serve) {
  ozni_index pair[2] = {serve->text, ++s->wave_no};
  if (!ozni_table_push(s->wave_names, pair, nullptr) || !ozni_table_push(s->wave_names, pair + 1, nullptr)) {
    s->c->oom = true;
  }
  ozni_buf b = {.a = s->c->allocator};
  ozni_buf_putu(&b, s->wave_no);
  for (ozni_index c = serve->first; c != 0; c = nd(s, s->file, c)->next) {
    const ozni_node *cn = nd(s, s->file, c);
    if (cn->kind != OZNI_N_After) {
      continue;
    }
    uint32_t prev = 0;
    for (ozni_index k = 0; k + 1 < ozni_table_count(s->wave_names); k += 2) {
      if (*(const ozni_index *)ozni_table_get(s->wave_names, k) == cn->text) {
        prev = *(const ozni_index *)ozni_table_get(s->wave_names, k + 1);
      }
    }
    ozni_buf_puts(&b, " after ");
    ozni_buf_putu(&b, prev);
    ozni_qty gap;
    if (cn->first != 0 && qty_of(s, s->mod, s->file, cn->first, &gap, false)) {
      ozni_buf_puts(&b, " + ");
      put_qty(s, &b, gap);
    }
  }
  ozni_ir_node node = {.kind = OZNI_IR_WAVE, .label = serve->text, .wave = s->wave_no, .text = ir_text(s, &b)};
  wave_info w = {ir_add(s, node), ozni_rat_int(0)};
  for (ozni_index c = serve->first; c != 0; c = nd(s, s->file, c)->next) {
    ozni_qty gap;
    if (nd(s, s->file, c)->kind == OZNI_N_After && nd(s, s->file, c)->first != 0 &&
        qty_of(s, s->mod, s->file, nd(s, s->file, c)->first, &gap, false)) {
      w.gap = gap.v.lo;
    }
  }
  if (s->wave_infos != nullptr && !ozni_table_push(s->wave_infos, &w, nullptr)) {
    s->c->oom = true;
  }
}

static void put_vessels(sema *s, ozni_buf *b, ozni_index file, ozni_index node);

static ozni_index ir_plate(sema *s, ozni_index label, ozni_index pidx, ozni_index on, ozni_index vessel,
                           food *const *items, const uint32_t *choices, const uint32_t *counts, uint32_t n) {
  ozni_ir_node node = {.kind = OZNI_IR_PLATE, .label = label, .wave = s->wave_no, .ninputs = n,
                       .first_input = ozni_table_count(s->ir.inputs), .first_req = ozni_table_count(s->ir.reqs),
                       .file = s->file, .src = pidx};
  ozni_buf b = {.a = s->c->allocator};
  for (uint32_t k = 0; k < n; k++) {
    uint32_t among = choices != nullptr ? choices[k] : 0;
    ozni_buf_puts(&b, k == 0 ? " " : ", ");
    if (among != 0 && (k == 0 || choices[k - 1] != among)) {
      ozni_buf_puts(&b, "choice { ");
    }
    ir_put_ref(s, &b, items[k]);
    ozni_ir_input *in = ozni_table_at(s->ir.inputs, ozni_table_count(s->ir.inputs) - 1);
    if (in != nullptr) {
      in->choice = among;
    }
    if (items[k]->made_node != 0 && in != nullptr) {
      in->dish = nd(s, items[k]->made_file, items[k]->made_node)->text;
      ozni_str dish = S(s, in->dish);
      ozni_buf_puts(&b, " dish=");
      ozni_buf_put(&b, dish.p, dish.len);
    }
    if (among != 0) {
      ozni_buf_puts(&b, ": ");
      ozni_buf_putu(&b, counts[k]);
      ozni_buf_puts(&b, k + 1 == n || choices[k + 1] != among ? " }" : "");
    }
  }
  bool first = true;
  for (ozni_index vs = on != 0 ? nd(s, s->file, on)->first : 0; vs != 0; vs = nd(s, s->file, vs)->next) {
    ozni_str vname = S(s, nd(s, s->file, vs)->text);
    ozni_buf_puts(&b, first ? " on " : " or ");
    ozni_buf_put(&b, vname.p, vname.len);
    first = false;
  }
  if (on == 0 && vessel != 0) {
    ozni_buf_puts(&b, " on ");
    put_vessels(s, &b, s->file, vessel);
  }
  ozni_index pf, pd;
  ozni_buf_puts(&b, " [");
  if (find_def(s, named(s, LANG(plate)), &pf, &pd) && nd(s, pf, pd)->kind == OZNI_N_Action) {
    ir_put_uses(s, &b, pf, pd, 0, 0, nullptr, nullptr, 0, &node.time_lo, &node.time_hi, &node.unattended,
                &node.nreqs, &node.provisional);
  }
  ozni_buf_puts(&b, "]");
  node.text = ir_text(s, &b);
  ozni_index irn = ir_add(s, node);
  bool seen = false;
  for (ozni_index k = 0; s->rslots != nullptr && k < ozni_table_count(s->rslots); k++) {
    const rslot *r = ozni_table_get(s->rslots, k);
    seen = seen || (r->slot == RS_STEP && r->file == s->file && r->src == pidx);
  }
  if (!seen) {
    rslot_add(s, (rslot){RS_STEP, RO_STATED, named(s, LANG(plate)), 0, ir_number(s, irn), s->file, pidx});
  }
  return irn;
}

static void liquid_order(sema *s, const ozni_node *item, ozni_index pf, ozni_index pn, ozni_index name,
                         ozni_index hold) {
  const ozni_node *body = nd(s, pf, pn)->first != 0 ? nd(s, pf, nd(s, pf, pn)->first) : nullptr;
  if (body == nullptr || body->kind != OZNI_N_Call || body->first == 0 ||
      !str_is(S(s, nd(s, pf, body->first)->text), "vesselOrder")) {
    return;
  }
  for (ozni_index a = nd(s, pf, body->first)->next; a != 0; a = nd(s, pf, a)->next) {
    const ozni_node *an = nd(s, pf, a);
    if (an->kind == OZNI_N_NamedArg && str_is(S(s, an->text), "dryOnly") && an->first != 0 &&
        str_is(S(s, nd(s, pf, an->first)->text), "true")) {
      ozni_str args[2] = {src_text(s, s->file, item), S(s, name)};
      diag_node(s, OZNI_D_TYP_vesselLiquid, s->file, item, args, 2);
      return;
    }
  }
  for (ozni_index a = nd(s, pf, body->first)->next; a != 0; a = nd(s, pf, a)->next) {
    const ozni_node *an = nd(s, pf, a);
    ozni_index vf, vd;
    if ((an->kind == OZNI_N_Name || an->kind == OZNI_N_TypeRef) && find_from(s, pf, an->text, &vf, &vd) &&
        !decl_has_trait(s, vf, vd, hold, 0)) {
      ozni_str args[2] = {src_text(s, s->file, item), S(s, an->text)};
      diag_node(s, OZNI_D_TYP_vesselLiquid, s->file, item, args, 2);
    }
  }
}

static void check_cooked(sema *s, const food *f, ozni_index node);
static bool person_allergic(sema *s, ozni_index file, ozni_index person, ozni_index kind);

static void plate_allergens(sema *s, const ozni_node *plate, const ozni_node *item, const food *f) {
  uint32_t diners;
  ozni_index list = diners_list(s, &diners), kinds[16];
  uint32_t nk = list != 0 ? food_allergens(s, f, kinds, 16) : 0;
  for (uint32_t a = 0; a < nk; a++) {
    bool listed = false;
    for (ozni_index p = nd(s, s->ofile, list)->first; !listed && p != 0; p = nd(s, s->ofile, p)->next) {
      listed = person_allergic(s, s->ofile, p, kinds[a]);
    }
    if (listed) {
      ozni_str args[2] = {S(s, kinds[a]), src_text(s, s->file, item)};
      diag_node(s, OZNI_D_SAF_allergen, s->file, plate, args, 2);
    }
  }
}

static bool dish_vessel(const sema *s, const food *f) {
  for (ozni_index c = f->made_node != 0 ? nd(s, f->made_file, f->made_node)->first : 0; c != 0;
       c = nd(s, f->made_file, c)->next) {
    const ozni_node *an = nd(s, f->made_file, c);
    if (an->kind == OZNI_N_Annotation && str_is(S(s, an->text), "vessel") && an->first != 0) {
      return true;
    }
  }
  return false;
}

static void eval_serve(sema *s, const ozni_node *serve) {
  ozni_index hold = named(s, LANG(HoldsLiquid));
  if (s->vessel_used != nullptr) {
    ozni_table_truncate(s->vessel_used, 0);
  }
  if (printing(s)) {
    put_serve_header(s, serve);
  }
  if (ir_on(s)) {
    ir_wave(s, serve);
  }
  for (ozni_index p = serve->first; p != 0; p = nd(s, s->file, p)->next) {
    const ozni_node *pn = nd(s, s->file, p);
    if (pn->kind != OZNI_N_Plate) {
      continue;
    }
    if (!tick(s, s->file, pn)) {
      return;
    }
    plate_annotations(s, pn);
    food *plated[16];
    uint32_t nplated = 0, choices[16], counts[16];
    plate_info info = {.file = s->file};
    ozni_buf line = {.a = s->c->allocator};
    ozni_buf_puts(&line, "    plate ");
    ozni_str pname = S(s, pn->text);
    ozni_buf_put(&line, pname.p, pname.len);
    bool first_item = true, bad = false;
    ozni_index on = 0;
    for (ozni_index c = pn->first; c != 0; c = nd(s, s->file, c)->next) {
      if (nd(s, s->file, c)->kind == OZNI_N_On) {
        on = c;
      }
    }
    bool vessel = on != 0;
    if (on != 0) {
      bool first_vessel = true;
      ozni_buf_puts(&line, " on");
      for (ozni_index vs = nd(s, s->file, on)->first; vs != 0; vs = nd(s, s->file, vs)->next) {
        ozni_buf_puts(&line, first_vessel ? " " : " or ");
        ozni_str vname = S(s, nd(s, s->file, vs)->text);
        ozni_buf_put(&line, vname.p, vname.len);
        first_vessel = false;
      }
    }
    for (ozni_index c = pn->first; c != 0; c = nd(s, s->file, c)->next) {
      const ozni_node *item = nd(s, s->file, c);
      if (item->kind == OZNI_N_On || item->kind == OZNI_N_Annotation) {
        continue;
      }
      value v = eval(s, c);
      ozni_buf_puts(&line, first_item ? " { " : ", ");
      first_item = false;
      if (v.kind == V_FOOD || v.kind == V_TUPLE || v.kind == V_CHOICE) {
        ozni_str r = S(s, v.ref);
        ozni_buf_put(&line, r.p, r.len);
      }
      bool each = v.kind == V_CHOICE && !str_is(S(s, pn->text), "shared");
      if (v.kind != V_FOOD && !each) {
        bad = bad || failed(s, &v);
        if (!one_fits(s, SORT_FOOD, c, &v)) {
          mention(&v);
          bad = true;
        }
        continue;
      }
      bool reused = false;
      for (ozni_index m = 0; m < (each ? ozni_table_count(v.items) : 1); m++) {
        const chosen *member = each ? ozni_table_get(v.items, m) : nullptr;
        value one = each ? (value){.kind = V_FOOD, .f = member->f} : v;
        bool used = one.f->consumed;
        consume(s, &one, s->file, reused ? 0 : c);
        reused = reused || used;
        if (one.f->made_node == 0) {
          check_cooked(s, one.f, c);
        }
        if (!each) {
          plate_allergens(s, pn, item, one.f);
        }
        vessel = vessel || dish_vessel(s, one.f);
        if (nplated < 16) {
          info.items[nplated] = c;
          choices[nplated] = each ? v.choice : 0;
          counts[nplated] = each ? member->count : 0;
          plated[nplated++] = one.f;
        }
        bool liquid = one.f->liquid || food_has(s, one.f, named(s, LANG(Liquid)));
        bool first = true;
        for (ozni_index vs = on != 0 ? nd(s, s->file, on)->first : 0; vs != 0; vs = nd(s, s->file, vs)->next) {
          const ozni_node *vn = nd(s, s->file, vs);
          ozni_index df, dn;
          if (vn->kind != OZNI_N_TypeRef || !find_def(s, vn->text, &df, &dn) ||
              !ozni_ref_allowed(s->pr, s->mod, OZNI_REF_PLATE_ON, vn->text)) {
            continue;
          }
          if (liquid && vn->text != hold && nd(s, df, dn)->kind == OZNI_N_Property) {
            liquid_order(s, item, df, dn, vn->text, hold);
          } else if (liquid && vn->text != hold && !decl_has_trait(s, df, dn, hold, 0)) {
            ozni_str args[2] = {src_text(s, s->file, item), S(s, vn->text)};
            diag_node(s, OZNI_D_TYP_vesselLiquid, s->file, item, args, 2);
          }
          if (first) {
            plate_capacity(s, item, one.f, vn->text);
            first = false;
          }
        }
      }
    }
    if (!vessel && !bad) {
      diag_node(s, OZNI_D_KIT_vesselMissing, s->file, pn, nullptr, 0);
    }
    info.nitems = nplated;
    info.timing = timing_of(s, s->file, p, &info.limit, &info.on);
    if (info.timing == TIMING_NONE && nplated > 0 && plated[0]->made_node != 0) {
      info.timing = timing_of(s, plated[0]->made_file, plated[0]->made_node, &info.limit, &info.on);
    }
    allocate_vessels(s, pn, on, nplated > 0 ? plated[0] : nullptr, &info);
    if (ir_on(s)) {
      info.irn = ir_plate(s, pn->text, p, on, 0, plated, choices, counts, nplated);
      if (s->plate_infos != nullptr && !ozni_table_push(s->plate_infos, &info, nullptr)) {
        s->c->oom = true;
      }
    }
    ozni_buf_puts(&line, first_item ? "\n" : " }\n");
    if (line.failed) {
      s->c->oom = true;
    } else if (printing(s)) {
      ozni_buf_put(s->out, line.p, line.len);
    }
    ozni_buf_discard(&line);
  }
  s->last = unknown();
}

static void check_cooked_one(sema *s, const food *f, ozni_index node) {
  if (!food_has(s, f, named(s, LANG(Hazard))) || food_has(s, f, named(s, LANG(RawEdible)))) {
    return;
  }
  ozni_index done_name = named(s, LANG_OF(doneness, done));
  ozni_index field = f->file != NONE ? section_field(s, f->file, f->node, "props", "safeDoneness") : 0;
  ozni_index safe_name = field != 0 && nd(s, f->file, field)->first != 0 ? nd(s, f->file, nd(s, f->file, field)->first)->text
                                                                         : done_name;
  bool has = false;
  for (uint32_t k = 0; k < f->naxes; k++) {
    if (!str_is(S(s, f->axes[k].axis), LANG(doneness))) {
      continue;
    }
    has = true;
    int cur = axis_value_index(s, &f->axes[k], f->axes[k].value);
    int done = axis_value_index(s, &f->axes[k], done_name);
    int safe = axis_value_index(s, &f->axes[k], safe_name);
    if (cur >= 0 && safe >= 0 && cur < safe) {
      ozni_str args[2] = {S(s, f->type), S(s, f->axes[k].value)};
      diag_node(s, OZNI_D_SAF_undercooked, s->file, nd(s, s->file, node), args, 2);
    } else if (cur >= 0 && done >= 0 && cur < done) {
      ozni_str arg = S(s, f->type);
      diag_node(s, OZNI_D_SAF_lightlyCookedEgg, s->file, nd(s, s->file, node), &arg, 1);
    }
  }
  ozni_index xf, xn;
  if (!has && f->converted && f->file != NONE && find_axis(s, f->file, named(s, LANG(doneness)), &xf, &xn)) {
    ozni_index lowest = nd(s, xf, xn)->first;
    while (lowest != 0 && nd(s, xf, lowest)->kind != OZNI_N_Value) {
      lowest = nd(s, xf, lowest)->next;
    }
    if (lowest != 0) {
      ozni_str args[2] = {S(s, f->type), S(s, nd(s, xf, lowest)->text)};
      diag_node(s, OZNI_D_SAF_undercooked, s->file, nd(s, s->file, node), args, 2);
    }
  }
}

static ozni_index doneness_of(sema *s, const food *f) {
  for (uint32_t k = 0; k < f->naxes; k++) {
    if (str_is(S(s, f->axes[k].axis), LANG(doneness))) {
      return f->axes[k].value;
    }
  }
  return 0;
}

static void check_cooked(sema *s, const food *f, ozni_index node) {
  if (f->comps == nullptr) {
    check_cooked_one(s, f, node);
    return;
  }
  for (ozni_index i = 0; i < ozni_table_count(f->comps); i++) {
    const food *c = *(food *const *)ozni_table_get(f->comps, i);
    bool seen = false;
    for (ozni_index j = 0; j < i && !seen; j++) {
      const food *d = *(food *const *)ozni_table_get(f->comps, j);
      seen = d->type == c->type && doneness_of(s, d) == doneness_of(s, c);
    }
    if (!seen) {
      check_cooked_one(s, c, node);
    }
  }
}

static bool is_output(const sema *s, const food *f) {
  bool output = s->last.kind == V_FOOD && s->last.f == f;
  for (ozni_index i = 0; s->last.kind == V_TUPLE && s->last.items != nullptr && i < ozni_table_count(s->last.items);
       i++) {
    output = output || ((const value *)ozni_table_get(s->last.items, i))->f == f;
  }
  return output;
}

static void report_unused(sema *s) {
  for (ozni_index k = 0; s->values != nullptr && k < ozni_table_count(s->values); k++) {
    const tracked *t = ozni_table_get(s->values, k);
    const food *f = t->f;
    if (f->consumed || f->mentioned || f->portion || f->divided || is_output(s, f)) {
      continue;
    }
    ozni_buf tb = {.a = s->c->allocator};
    put_food_type(s, &tb, f);
    if (tb.failed) {
      s->c->oom = true;
    } else {
      const ozni_source *src = &s->c->srcs[t->span.file];
      ozni_str what = t->name != 0 ? S(s, t->name)
                                   : (ozni_str){src->text + t->span.start, t->span.end - t->span.start};
      ozni_str args[2] = {what, {tb.p != nullptr ? tb.p : "", (uint32_t)tb.len}};
      ozni_index saved_trail = s->trail;
      s->trail = t->trail;
      diag(s, OZNI_D_LIN_unusedValue, t->span.file, t->span.start, t->span.end, args, 2);
      s->trail = saved_trail;
    }
    ozni_buf_discard(&tb);
  }
}

static void report_left(sema *s) {
  report_unused(s);
  for (ozni_index k = 0; k < ozni_table_count(s->portions); k++) {
    food *f = *(food *const *)ozni_table_get(s->portions, k);
    bool output = is_output(s, f);
    if (f->consumed || f->mentioned || f->discard || output || f->label == 0) {
      continue;
    }
    ozni_buf ab = {.a = s->c->allocator};
    if (f->amount.known) {
      put_qty(s, &ab, f->amount);
    }
    if (ab.failed) {
      s->c->oom = true;
    } else {
      ozni_str args[2] = {S(s, f->label), {ab.p != nullptr ? ab.p : "", (uint32_t)ab.len}};
      diag(s, OZNI_D_LIN_leftoverPart, f->label_span.file, f->label_span.start, f->label_span.end, args, 2);
    }
    ozni_buf_discard(&ab);
  }
}

static void finish_dish(sema *s) {
  if (s->last.kind == V_FOOD && s->last.f != nullptr && !s->last.f->consumed) {
    check_cooked(s, s->last.f, s->last_node);
  }
  report_left(s);
}

static bool is_material(sema *s, ozni_index file, ozni_index type) {
  ozni_index range;
  const ozni_node *bn = nd(s, file, base_type(s, file, type, &range));
  ozni_index df, dn;
  if (bn->kind != OZNI_N_TypeRef || dim_index(s, bn->text) >= 0 || !find_from(s, file, bn->text, &df, &dn)) {
    return false;
  }
  ozni_node_kind k = nd(s, df, dn)->kind;
  return k == OZNI_N_Ingredient || k == OZNI_N_Alias || k == OZNI_N_Trait;
}

static void name_span(const ozni_node *n, ozni_str name, uint32_t *start, uint32_t *end) {
  *start = n->name_end > n->name_start ? n->name_start : n->span.start;
  *end = n->name_end > n->name_start ? n->name_end : n->span.start + name.len;
}

static void put_vessels(sema *s, ozni_buf *b, ozni_index file, ozni_index node) {
  const ozni_node *n = nd(s, file, node);
  if (n->kind == OZNI_N_Binary && n->first != 0) {
    put_vessels(s, b, file, n->first);
    ozni_buf_puts(b, " or ");
    put_vessels(s, b, file, nd(s, file, n->first)->next);
  } else {
    ozni_str v = S(s, n->text);
    ozni_buf_put(b, v.p, v.len);
  }
}

static bool has_serve(const sema *s, ozni_index file, const ozni_node *dish) {
  for (ozni_index c = dish->first; c != 0; c = nd(s, file, c)->next) {
    for (ozni_index st = nd(s, file, c)->kind == OZNI_N_Block ? nd(s, file, c)->first : 0; st != 0;
         st = nd(s, file, st)->next) {
      if (nd(s, file, st)->kind == OZNI_N_Serve) {
        return true;
      }
    }
  }
  return false;
}

static void wrap_plate(sema *s, ozni_index file, ozni_index dish) {
  ozni_index ann = 0;
  for (ozni_index c = nd(s, file, dish)->first; c != 0; c = nd(s, file, c)->next) {
    if (nd(s, file, c)->kind == OZNI_N_Annotation && str_is(S(s, nd(s, file, c)->text), "vessel") &&
        nd(s, file, c)->first != 0) {
      ann = c;
    }
  }
  if (ann == 0 || s->last.kind != V_FOOD || s->last.f == nullptr) {
    return;
  }
  if (s->vessel_used != nullptr) {
    ozni_table_truncate(s->vessel_used, 0);
  }
  if (ir_on(s)) {
    ir_main_wave(s);
  }
  food *plated[1] = {s->last.f};
  food carrier = *s->last.f;
  carrier.made_file = file;
  carrier.made_node = dish;
  plate_info info = {.file = file, .nitems = 1};
  info.items[0] = ann;
  info.timing = timing_of(s, file, dish, &info.limit, &info.on);
  allocate_vessels(s, nd(s, file, ann), 0, &carrier, &info);
  if (!ir_on(s)) {
    return;
  }
  info.irn = ir_plate(s, intern(s, "perPerson", 9), ann, 0, nd(s, file, ann)->first, plated, nullptr, nullptr, 1);
  if (s->plate_infos != nullptr && !ozni_table_push(s->plate_infos, &info, nullptr)) {
    s->c->oom = true;
  }
}

static void no_plating(sema *s, ozni_index file, const ozni_node *dish) {
  ozni_str arg = S(s, dish->text);
  uint32_t start, end;
  name_span(dish, arg, &start, &end);
  diag(s, OZNI_D_ASM_noPlating, file, start, end, &arg, 1);
}

static void wrap_entry(sema *s, ozni_index file, const ozni_node *dish) {
  ozni_index vessel = 0;
  for (ozni_index c = dish->first; c != 0; c = nd(s, file, c)->next) {
    if (nd(s, file, c)->kind == OZNI_N_Annotation && str_is(S(s, nd(s, file, c)->text), "vessel") &&
        nd(s, file, c)->first != 0) {
      vessel = nd(s, file, c)->first;
    }
  }
  if (vessel == 0) {
    no_plating(s, file, dish);
    return;
  }
  if (!printing(s)) {
    return;
  }
  ozni_buf *b = s->out;
  ozni_buf_puts(b, "  serve main\n    plate perPerson on ");
  put_vessels(s, b, file, vessel);
  ozni_buf_puts(b, " { ");
  if (s->last.kind == V_FOOD || s->last.kind == V_TUPLE) {
    ozni_str r = S(s, s->last.ref);
    ozni_buf_put(b, r.p, r.len);
  }
  ozni_buf_puts(b, " }\n");
}

static bool own_range(const sema *s, ozni_index file, ozni_index type) {
  return type != 0 && nd(s, file, type)->kind == OZNI_N_RangedType;
}

static ozni_index servings_type(sema *s, ozni_index file, ozni_index type, ozni_index *tfile) {
  ozni_index of, on, ff, fn;
  *tfile = file;
  if (own_range(s, file, type)) {
    return type;
  }
  if (find_def(s, named(s, LANG(Options)), &of, &on) && nd(s, of, on)->kind == OZNI_N_Type &&
      type_field(s, of, on, intern(s, "servings", 8), &ff, &fn, 0) && field_type_node(s, ff, fn) != 0) {
    *tfile = ff;
    return field_type_node(s, ff, fn);
  }
  return type;
}

static value literal_value(sema *s, ozni_index file, ozni_index node, bool items) {
  const ozni_node *n = nd(s, file, node);
  ozni_node_kind k = n->kind, inner = k == OZNI_N_Unary && n->first != 0 ? nd(s, file, n->first)->kind : k;
  ozni_index df, dn;
  bool number = inner == OZNI_N_Quantity || inner == OZNI_N_Number || inner == OZNI_N_NumberRange;
  value v = {.kind = number ? V_QTY : k == OZNI_N_String || k == OZNI_N_MlString ? V_STR : k == OZNI_N_Bool ? V_BOOL
                   : k == OZNI_N_List ? V_LIST
                   : k == OZNI_N_Name && !definition_name(s, file, node, &df, &dn) ? V_ENUM : V_UNKNOWN,
             .name = k == OZNI_N_Name ? n->text : 0};
  if (v.kind != V_LIST || !items) {
    return v;
  }
  v.items = ozni_table_new(s->c->arena, sizeof(value));
  for (ozni_index c = n->first; v.items != nullptr && c != 0; c = nd(s, file, c)->next) {
    value item = literal_value(s, file, c, false);
    if (nd(s, file, c)->kind != OZNI_N_Annotation && !ozni_table_push(v.items, &item, nullptr)) {
      s->c->oom = true;
    }
  }
  return v;
}

static bool default_fits(sema *s, ozni_index file, ozni_index param, bool dish) {
  const ozni_node *pn = nd(s, file, param);
  ozni_index tfile = file, type = field_type_node(s, file, param), def = field_default(s, file, param);
  if (dish && str_is(S(s, pn->text), "servings")) {
    type = servings_type(s, file, type, &tfile);
  }
  if (type == 0 || def == 0 || nd(s, file, def)->kind == OZNI_N_Unstated) {
    return true;
  }
  value v = literal_value(s, file, def, true);
  return sort_fits(s, type_sort(s, tfile, type, dish), file, def, &v) &&
         check_value(s, file, def, tfile, type, pn->text);
}

static ozni_qty count_qty(uint32_t n) {
  return (ozni_qty){.v = {ozni_rat_int(n), ozni_rat_int(n)}, .known = true};
}

static bool people_differ(uint32_t diners, ozni_qty written) {
  return written.known && (ozni_rat_cmp(written.v.lo, written.v.hi) != 0 ||
                           ozni_rat_cmp(written.v.lo, ozni_rat_int(diners)) != 0);
}

static void people_error(sema *s, ozni_index list, ozni_index node, uint32_t diners, ozni_qty written) {
  ozni_buf db = {.a = s->c->allocator}, wb = {.a = s->c->allocator};
  ozni_buf_putu(&db, diners);
  put_qty(s, &wb, written);
  if (db.failed || wb.failed) {
    s->c->oom = true;
  } else {
    ozni_str args[2] = {{db.p, (uint32_t)db.len}, {wb.p != nullptr ? wb.p : "", (uint32_t)wb.len}};
    if (node == 0) {
      diag_options(s, OZNI_D_TYP_peopleCount, nd(s, s->ofile, list), args, 2);
    } else {
      diag_node(s, OZNI_D_TYP_peopleCount, s->file, nd(s, s->file, node), args, 2);
    }
  }
  ozni_buf_discard(&db);
  ozni_buf_discard(&wb);
}

static void check_diners(sema *s, const ozni_node *dish) {
  uint32_t diners;
  ozni_index list = diners_list(s, &diners);
  bool compared = s->c->set.entry != nullptr ? s->entry_dish : dish->kind == OZNI_N_Menu;
  if (list == 0 || !compared || s->options_servings_bad) {
    return;
  }
  value people;
  ozni_qty written = dish->kind == OZNI_N_Menu ? (ozni_qty){0} : s->servings;
  if (dish->kind == OZNI_N_Menu && lookup_local(s, intern(s, "people", 6), &people) && people.kind == V_QTY) {
    written = people.q;
  }
  ozni_index of;
  ozni_index over = options_value(s, intern(s, "servings", 8), &of);
  ozni_qty stated;
  if (!written.known && over != 0 && value_qty(s, of, over, &stated)) {
    written = stated;
  }
  if (people_differ(diners, written)) {
    people_error(s, list, 0, diners, written);
  }
}

static void eval_param(sema *s, ozni_index file, ozni_index param) {
  const ozni_node *pn = nd(s, file, param);
  ozni_index type = field_type_node(s, file, param), def = field_default(s, file, param);
  value bound;
  if (lookup_local(s, pn->text, &bound)) {
    if (bound.kind == V_QTY && str_is(S(s, pn->text), "servings")) {
      s->servings = bound.q;
    }
    return;
  }
  if (type != 0 && is_material(s, file, type)) {
    food *f = food_typed(s, file, type, false, 0);
    if (f == nullptr) {
      return;
    }
    f->in_label = pn->text;
    bind(s, pn->text, (value){.kind = V_FOOD, .f = f, .ref = pn->text});
    if (s->entry_dish) {
      ozni_str args[2] = {S(s, pn->text), src_text(s, file, nd(s, file, type))};
      uint32_t start, end;
      name_span(pn, args[0], &start, &end);
      diag(s, OZNI_D_ASM_externalIngredient, file, start, end, args, 2);
    }
    return;
  }
  ozni_index vfile = file, vnode = def;
  bool servings = str_is(S(s, pn->text), "servings");
  bool people = !s->rec_dish && s->make_depth == 0 && str_is(S(s, pn->text), "people");
  ozni_index of = s->ofile;
  ozni_index over = s->onode != 0 && (servings || people) ? options_value(s, intern(s, "servings", 8), &of) : 0;
  if (over != 0) {
    vfile = of;
    vnode = over;
  }
  if (vnode == 0 || nd(s, vfile, vnode)->kind == OZNI_N_Unstated) {
    return;
  }
  ozni_qty q = {0};
  bool ok = true;
  if (over != 0) {
    ok = !s->options_servings_bad && (!own_range(s, file, type) || check_value(s, vfile, vnode, file, type, pn->text));
  } else {
    s->quiet++;
    ok = default_fits(s, file, param, true);
    s->quiet--;
  }
  if (type != 0) {
    typed_qty(s, vfile, vnode, file, type, &q);
  } else {
    value_qty(s, vfile, vnode, &q);
  }
  if (!ok) {
    if (servings) {
      s->servings = (ozni_qty){0};
      s->servings_bad = true;
    }
    return;
  }
  if (servings) {
    s->servings = q;
  }
  if (q.known) {
    bind(s, pn->text, (value){.kind = V_QTY, .q = q});
  }
}

static ozni_index capitalized(sema *s, ozni_index name) {
  ozni_str nm = S(s, name);
  char buf[256];
  if (nm.len == 0 || nm.len >= sizeof buf) {
    return name;
  }
  ozni_copy(buf, nm.p, nm.len);
  if (buf[0] >= 'a' && buf[0] <= 'z') {
    buf[0] = (char)(buf[0] - 'a' + 'A');
  }
  return intern(s, buf, nm.len);
}

static ozni_index prefixed(sema *s, const char *prefix, ozni_index name) {
  ozni_str nm = S(s, name);
  char buf[256];
  size_t n = strlen(prefix);
  if (n + nm.len >= sizeof buf) {
    return name;
  }
  ozni_copy(buf, prefix, n);
  ozni_copy(buf + n, nm.p, nm.len);
  return intern(s, buf, n + nm.len);
}

typedef struct saved_dish {
  ozni_index file, mod;
  ozni_table *scope, *portions, *values, *reqs, *variant_acts;
  value last;
  ozni_index last_node;
  uint32_t step_no;
  ozni_qty servings;
  bool servings_bad;
  bool entry_dish;
  bool broken;
} saved_dish;

static saved_dish save_dish(const sema *s) {
  return (saved_dish){s->file,         s->mod,  s->scope,     s->portions, s->values,   s->reqs,
                      s->variant_acts, s->last, s->last_node, s->step_no,  s->servings, s->servings_bad,
                      s->entry_dish,   s->broken};
}

static void restore_dish(sema *s, const saved_dish *d) {
  s->file = d->file;
  s->mod = d->mod;
  s->scope = d->scope;
  s->portions = d->portions;
  s->values = d->values;
  s->reqs = d->reqs;
  s->variant_acts = d->variant_acts;
  s->last = d->last;
  s->last_node = d->last_node;
  s->step_no = d->step_no;
  s->servings = d->servings;
  s->servings_bad = d->servings_bad;
  s->entry_dish = d->entry_dish;
  s->broken = d->broken;
}

static void made_from(sema *s, food *o, const ozni_table *made) {
  o->allergens = made;
  collect_allergens(s, o);
}

static void diag_once(sema *s, ozni_diag_id id, ozni_index file, const ozni_node *n, const ozni_str *args,
                      uint16_t nargs) {
  diag_once_at(s, id, file, n->span.start, n->span.end, args, nargs);
}

static void output_mismatch(sema *s, ozni_index file, const ozni_node *rec, ozni_index type, const food *f) {
  if (f == nullptr || f->file == NONE) {
    return;
  }
  uint32_t nalts = 0;
  ozni_index only = 0;
  for (ozni_index ta = nd(s, file, type)->first; ta != 0; ta = nd(s, file, ta)->next) {
    for (ozni_index alt = nd(s, file, ta)->kind == OZNI_N_TypeArgs ? nd(s, file, ta)->first : 0; alt != 0;
         alt = nd(s, file, alt)->next) {
      nalts++;
      only = alt;
    }
  }
  bool whole = output_satisfies(s, f, file, type, nalts == 1 ? MATCH_NO_CONTAINS : 0);
  bool parts = true;
  for (ozni_index a = nalts == 1 ? nd(s, file, only)->first : 0; a != 0; a = nd(s, file, a)->next) {
    parts = parts && (nd(s, file, a)->kind != OZNI_N_ContainsArg || contains_ok(s, f, file, a, MATCH_ARGS));
  }
  if (whole && parts) {
    return;
  }
  ozni_buf b = {.a = s->c->allocator};
  put_food_type(s, &b, f);
  if (b.failed) {
    s->c->oom = true;
    ozni_buf_discard(&b);
    return;
  }
  ozni_str shown = {b.p, (uint32_t)b.len};
  if (!whole) {
    ozni_str args[2] = {S(s, rec->text), shown};
    diag_once(s, OZNI_D_TYP_outputMismatch, file, nd(s, file, type), args, 2);
  }
  for (ozni_index a = nalts == 1 ? nd(s, file, only)->first : 0; a != 0; a = nd(s, file, a)->next) {
    const ozni_node *an = nd(s, file, a);
    if (an->kind == OZNI_N_ContainsArg && !contains_ok(s, f, file, a, MATCH_ARGS)) {
      ozni_str args[3] = {S(s, rec->text), src_text(s, file, an), shown};
      diag_once(s, OZNI_D_TYP_containsMismatch, file, an, args, 3);
    }
  }
  ozni_buf_discard(&b);
}

static value dish_result(const sema *s) {
  bool used = s->last.kind == V_FOOD && (s->last.f == nullptr || s->last.f->consumed);
  return used ? (value){.kind = V_NONE} : s->last;
}

static bool result_kind_fits(sema *s, ozni_index file, ozni_index type) {
  ozni_index df, dn;
  if (nd(s, file, type)->kind != OZNI_N_TypeRef || !find_from(s, file, nd(s, file, type)->text, &df, &dn)) {
    return true;
  }
  ozni_node_kind k = nd(s, df, dn)->kind;
  return k == OZNI_N_Ingredient || k == OZNI_N_Alias || k == OZNI_N_Trait;
}

static void check_recipe_output(sema *s, ozni_index file, const ozni_node *rec, value made) {
  ozni_index output = 0;
  for (ozni_index c = rec->first; c != 0; c = nd(s, file, c)->next) {
    if (nd(s, file, c)->kind == OZNI_N_Output) {
      output = nd(s, file, c)->first;
    }
  }
  const ozni_node *on = output != 0 ? nd(s, file, output) : nullptr;
  if (on == nullptr || (on->kind != OZNI_N_TypeRef && on->kind != OZNI_N_TupleType)) {
    return;
  }
  uint32_t wanted = 0, given = made.kind == V_TUPLE && made.items != nullptr ? ozni_table_count(made.items) : 0;
  for (ozni_index t = on->kind == OZNI_N_TupleType ? on->first : 0; t != 0; t = nd(s, file, t)->next) {
    wanted++;
  }
  if (on->kind == OZNI_N_TypeRef && !result_kind_fits(s, file, output)) {
    return;
  }
  if (on->kind == OZNI_N_TypeRef && made.kind == V_FOOD) {
    output_mismatch(s, file, rec, output, made.f);
    return;
  }
  if (on->kind == OZNI_N_TupleType && made.kind == V_TUPLE && wanted == given) {
    ozni_index t = on->first;
    for (ozni_index k = 0; k < given; k++, t = nd(s, file, t)->next) {
      const value *item = ozni_table_get(made.items, k);
      if (item->kind == V_FOOD && result_kind_fits(s, file, t)) {
        output_mismatch(s, file, rec, t, item->f);
      }
    }
    return;
  }
  if (made.kind != V_FOOD && made.kind != V_TUPLE && s->broken) {
    return;
  }
  ozni_buf b = {.a = s->c->allocator};
  if (made.kind == V_FOOD) {
    put_food_type(s, &b, made.f);
  }
  for (ozni_index k = 0; k < given; k++) {
    const value *item = ozni_table_get(made.items, k);
    ozni_buf_puts(&b, k == 0 ? "(" : ", ");
    if (item->kind == V_FOOD) {
      put_food_type(s, &b, item->f);
    }
    ozni_buf_puts(&b, k + 1 == given ? ")" : "");
  }
  if (b.failed) {
    s->c->oom = true;
  } else {
    ozni_str args[2] = {S(s, rec->text), {b.p != nullptr ? b.p : "", (uint32_t)b.len}};
    diag_once(s, OZNI_D_TYP_outputMismatch, file, on, args, 2);
  }
  ozni_buf_discard(&b);
}

static bool stands_alone(sema *s, ozni_index file, ozni_index dish) {
  for (ozni_index c = nd(s, file, dish)->first; c != 0; c = nd(s, file, c)->next) {
    if (nd(s, file, c)->kind == OZNI_N_Param && field_default(s, file, c) == 0) {
      return false;
    }
  }
  return true;
}

static value eval_make(sema *s, const ozni_node *mk) {
  bool assigned = s->alt_assigned && s->dry == 0;
  uint32_t diners = s->alt_diners;
  if (s->dry == 0) {
    s->alt_assigned = false;
  }
  const ozni_node *call = mk->first != 0 ? nd(s, s->file, mk->first) : nullptr;
  ozni_index callee = call == nullptr ? 0 : call->kind == OZNI_N_Call ? call->first : mk->first;
  ozni_index rfile, rnode, cname = callee != 0 ? callee_name(s, s->file, callee) : 0;
  if (cname == 0 || s->make_depth > 16 || !find_def(s, cname, &rfile, &rnode)) {
    return unknown();
  }
  if (nd(s, rfile, rnode)->kind != OZNI_N_Recipe) {
    ozni_str args[2] = {S(s, cname), word(ozni_decl_word(nd(s, rfile, rnode)->kind))};
    diag_node(s, OZNI_D_NAM_notCallable, s->file, nd(s, s->file, callee), args, 2);
    for (ozni_index arg = call->kind == OZNI_N_Call ? nd(s, s->file, callee)->next : 0; arg != 0;
         arg = nd(s, s->file, arg)->next) {
      const ozni_node *an = nd(s, s->file, arg);
      ozni_index vnode = an->kind == OZNI_N_NamedArg ? an->first : an->kind == OZNI_N_Annotation ? 0 : arg;
      if (vnode != 0) {
        value v = eval(s, vnode);
        refuse(s, &v);
      }
    }
    return unknown();
  }
  const ozni_node *rec = nd(s, rfile, rnode);
  ozni_index pnames[32], pnodes[32];
  value vals[32], shown[32];
  ozni_index shown_names[32];
  bool set[32], bad = false, unfit = false;
  uint32_t np = 0, nshown = 0, pos = 0;
  for (ozni_index c = rec->first; c != 0 && np < 32; c = nd(s, rfile, c)->next) {
    if (nd(s, rfile, c)->kind == OZNI_N_Param) {
      pnames[np] = nd(s, rfile, c)->text;
      pnodes[np] = c;
      set[np++] = false;
    }
  }
  for (ozni_index arg = call->kind == OZNI_N_Call ? nd(s, s->file, callee)->next : 0; arg != 0;
       arg = nd(s, s->file, arg)->next) {
    const ozni_node *an = nd(s, s->file, arg);
    if (an->kind == OZNI_N_Annotation) {
      continue;
    }
    bool named = an->kind == OZNI_N_NamedArg;
    ozni_index vnode = named ? an->first : arg;
    value v = vnode != 0 ? eval(s, vnode) : unknown();
    uint32_t k = np;
    if (named) {
      bool known = false;
      for (uint32_t j = 0; j < np; j++) {
        known = known || pnames[j] == an->text;
        k = pnames[j] == an->text && !set[j] ? j : k;
      }
      if (k == np) {
        ozni_str args[2] = {S(s, rec->text), S(s, an->text)};
        diag_node(s, known ? OZNI_D_NAM_duplicateArgument : OZNI_D_NAM_unknownArgument, s->file, an, args, 2);
      }
    } else {
      while (pos < np && set[pos]) {
        pos++;
      }
      k = pos;
      if (k == np) {
        ozni_str arg_name = S(s, rec->text);
        diag_node(s, OZNI_D_NAM_arity, s->file, an, &arg_name, 1);
      }
    }
    if (nshown < 32) {
      shown_names[nshown] = named ? an->text : 0;
      shown[nshown++] = v;
    }
    if (k == np) {
      if (vnode != 0) {
        refuse(s, &v);
      }
      continue;
    }
    ozni_index sfile = rfile, stype = field_type_node(s, rfile, pnodes[k]);
    if (str_is(S(s, pnames[k]), "servings")) {
      stype = servings_type(s, rfile, stype, &sfile);
    }
    if (vnode != 0 && !sort_fits(s, type_sort(s, sfile, stype, true), s->file, vnode, &v)) {
      refuse(s, &v);
      bad = true;
      set[k] = true;
      continue;
    }
    if (v.kind == V_FOOD && s->dry == 0) {
      ozni_index ptype = field_type_node(s, rfile, pnodes[k]);
      if (ptype != 0 && v.f->file != NONE && !satisfies(s, v.f, rfile, ptype)) {
        ozni_str args[3] = {S(s, rec->text), S(s, pnames[k]), src_text(s, s->file, nd(s, s->file, vnode))};
        diag_node(s, OZNI_D_TYP_stateRequired, s->file, nd(s, s->file, vnode), args, 3);
        unfit = true;
      }
      consume(s, &v, s->file, vnode);
      ir_source(s, v.f);
      food *copy = food_copy(s, v.f);
      if (copy == nullptr) {
        return unknown();
      }
      copy->irn = v.f->irn;
      copy->irpart = v.f->irpart;
      copy->irdiv = v.f->irdiv;
      v.f = copy;
    }
    ozni_index tfile = rfile, ptype = field_type_node(s, rfile, pnodes[k]);
    if (str_is(S(s, pnames[k]), "servings")) {
      ptype = servings_type(s, rfile, ptype, &tfile);
    }
    if (v.kind == V_QTY && ptype != 0 && dim_type(s, tfile, ptype)) {
      ozni_index qfile, qnode, qtrail, saved_trail = s->trail;
      bool *reported;
      if (qty_site(s, s->file, vnode, &qfile, &qnode, &qtrail, &reported)) {
        s->trail = qtrail;
        bool fits = s->dry != 0 ? check_dim(s, v.q, tfile, ptype, qfile, qnode)
                                : check_qty(s, v.q, tfile, ptype, pnames[k], qfile, qnode);
        if (!fits) {
          v = unknown();
          unfit = true;
          if (reported != nullptr) {
            *reported = true;
          }
        }
        s->trail = saved_trail;
      }
    }
    if (assigned && v.kind == V_QTY && str_is(S(s, pnames[k]), "servings") && people_differ(diners, v.q)) {
      people_error(s, 0, vnode, diners, v.q);
    }
    vals[k] = v;
    set[k] = true;
  }
  if (bad || s->dry != 0) {
    return unknown();
  }
  value people = {.kind = V_QTY, .q = count_qty(diners)};
  uint32_t everyone;
  bool counted = assigned;
  if (!assigned && !s->rec_dish && s->make_depth == 0) {
    if (lookup_local(s, intern(s, "people", 6), &people)) {
      counted = people.kind == V_QTY && people.q.known;
    } else if (diners_list(s, &everyone) != 0) {
      people = (value){.kind = V_QTY, .q = count_qty(everyone)};
      counted = true;
    }
  }
  for (uint32_t k = 0; counted && k < np; k++) {
    if (set[k] || !str_is(S(s, pnames[k]), "servings")) {
      continue;
    }
    ozni_index tfile, ptype = servings_type(s, rfile, field_type_node(s, rfile, pnodes[k]), &tfile);
    bool fits = ptype == 0 || !dim_type(s, tfile, ptype) ||
                check_qty(s, people.q, tfile, ptype, pnames[k], s->file, mk->first);
    vals[k] = fits ? people : unknown();
    unfit = unfit || !fits;
    set[k] = true;
  }
  saved_dish saved = save_dish(s);
  ozni_table *outer_allergens = s->allergens;
  s->allergens = ozni_table_new(s->c->arena, sizeof(ozni_index));
  ozni_index outer_trail = s->trail, via = 0;
  if (ozni_table_push(s->c->trails, &(ozni_trail){{s->file, mk->span.start, mk->span.end}, s->trail}, &via)) {
    s->trail = via + 1;
  } else {
    s->c->oom = true;
  }
  s->quiet += unfit ? 1 : 0;
  s->make_depth++;
  s->file = rfile;
  s->mod = mod_at_node(s, rfile, rnode);
  s->scope = ozni_table_new(s->c->arena, sizeof(binding));
  s->portions = ozni_table_new(s->c->arena, sizeof(food *));
  bool only_made = s->c->set.entry != nullptr && !stands_alone(s, rfile, rnode);
  s->values = only_made ? ozni_table_new(s->c->arena, sizeof(tracked)) : nullptr;
  s->reqs = ozni_table_new(s->c->arena, sizeof(ozni_index));
  s->variant_acts = ozni_table_new(s->c->arena, sizeof(act_ref));
  s->last = unknown();
  s->last_node = 0;
  s->servings = (ozni_qty){0};
  s->servings_bad = s->options_servings_bad;
  s->entry_dish = false;
  s->broken = false;
  bool outer_missed = s->kitchen_missed;
  s->kitchen_missed = false;
  value last = unknown();
  if (s->scope != nullptr && s->portions != nullptr && s->reqs != nullptr && s->variant_acts != nullptr) {
    for (uint32_t k = 0; k < np; k++) {
      if (set[k]) {
        bind(s, pnames[k], vals[k]);
      }
    }
    for (ozni_index c = rec->first; c != 0; c = nd(s, rfile, c)->next) {
      if (nd(s, rfile, c)->kind == OZNI_N_Param) {
        eval_param(s, rfile, c);
      } else if (nd(s, rfile, c)->kind == OZNI_N_Block) {
        eval_block(s, c);
      }
    }
    last = dish_result(s);
    check_recipe_output(s, rfile, rec, last);
    if (only_made) {
      report_left(s);
    }
  } else {
    s->c->oom = true;
  }
  s->trail = outer_trail;
  s->quiet -= unfit ? 1 : 0;
  s->make_depth--;
  bool nothing = !s->broken && last.kind != V_FOOD && last.kind != V_TUPLE;
  restore_dish(s, &saved);
  bool missed = s->kitchen_missed;
  s->kitchen_missed = outer_missed || missed;
  ozni_table *made_allergens = s->allergens;
  s->allergens = outer_allergens;
  ozni_index action = prefixed(s, "make ", rec->text);
  if (last.kind == V_TUPLE && last.items != nullptr) {
    food *outs[9];
    uint32_t n = 0;
    for (ozni_index k = 0; k < ozni_table_count(last.items) && n < 9; k++) {
      const value *item = ozni_table_get(last.items, k);
      food *o = item->kind == V_FOOD ? food_copy(s, item->f) : nullptr;
      if (o == nullptr) {
        return unknown();
      }
      o->irn = item->f->irn;
      o->irpart = item->f->irpart;
      o->portion = true;
      made_from(s, o, made_allergens);
      if (!ozni_table_push(s->portions, &o, nullptr)) {
        s->c->oom = true;
      }
      outs[n++] = o;
    }
    ozni_index ref = record_step(s, action, shown, nshown, shown_names, nullptr, outs, n);
    return make_tuple(s, ref, outs, n);
  }
  if (last.kind != V_FOOD) {
    record_step(s, action, shown, nshown, shown_names, nullptr, nullptr, 0);
    if (missed) {
      leave_unevaluated(s);
    }
    return (value){.kind = nothing ? V_NONE : V_UNKNOWN, .skipped = missed};
  }
  food *o = food_copy(s, last.f);
  if (o == nullptr) {
    return unknown();
  }
  o->irn = last.f->irn;
  o->irpart = last.f->irpart;
  o->irdiv = last.f->irdiv;
  made_from(s, o, made_allergens);
  o->made_file = rfile;
  o->made_node = rnode;
  value out = {.kind = V_FOOD, .f = o};
  out.ref = record_step(s, action, shown, nshown, shown_names, o, nullptr, 0);
  return out;
}

static value eval_assemble(sema *s, const ozni_node *n, ozni_index at) {
  value items[16] = {};
  food *ins[16];
  ozni_index item_nodes[16];
  uint32_t k = 0, nin = 0;
  bool known = true;
  for (ozni_index c = n->first; c != 0 && k < 16; c = nd(s, s->file, c)->next) {
    if (nd(s, s->file, c)->kind == OZNI_N_Annotation) {
      continue;
    }
    items[k] = eval(s, c);
    if (items[k].kind == V_FOOD && items[k].f != nullptr) {
      consume(s, &items[k], s->file, c);
      ir_source(s, items[k].f);
      known = known && items[k].f->amount.known &&
              (nin == 0 || dims_equal(ins[0]->amount.d, items[k].f->amount.d));
      item_nodes[nin] = c;
      ins[nin++] = items[k].f;
    } else if (!one_fits(s, SORT_FOOD, c, &items[k])) {
      mention(&items[k]);
    }
    k++;
  }
  food *out = food_new(s, named(s, LANG(Assembly)));
  if (out == nullptr) {
    return unknown();
  }
  gather(s, out, items, k);
  for (uint32_t i = 0; known && i < nin; i++) {
    ozni_ival sum;
    if (i == 0) {
      out->amount = ins[0]->amount;
    } else if (ozni_ival_add(out->amount.v, ins[i]->amount.v, &sum) == OZNI_OK) {
      out->amount.v = sum;
    } else {
      out->amount.known = false;
    }
  }
  if (ir_on(s)) {
    ozni_ir_node node = {.kind = OZNI_IR_OP, .label = intern(s, "assemble", 8), .ninputs = nin,
                         .first_input = ozni_table_count(s->ir.inputs), .first_req = ozni_table_count(s->ir.reqs),
                         .file = s->file, .src = at};
    ozni_buf b = {.a = s->c->allocator};
    for (uint32_t i = 0; i < nin; i++) {
      ozni_buf_puts(&b, i == 0 ? " " : ", ");
      ir_put_ref(s, &b, ins[i]);
    }
    ozni_buf_puts(&b, " :");
    for (uint32_t i = 0; i < nin; i++) {
      ozni_buf_puts(&b, i == 0 ? " " : ", ");
      put_food_type(s, &b, ins[i]);
    }
    ozni_buf_puts(&b, " -> ");
    put_food_line(s, &b, out);
    ozni_index lf, ld;
    ozni_buf_puts(&b, " [");
    if (find_def(s, named(s, LANG(layer)), &lf, &ld) && nd(s, lf, ld)->kind == OZNI_N_Action) {
      ir_put_uses(s, &b, lf, ld, 0, 0, nullptr, nullptr, 0, &node.time_lo, &node.time_hi, &node.unattended,
                  &node.nreqs, &node.provisional);
    }
    ozni_buf_puts(&b, "]");
    node.text = ir_text(s, &b);
    out->irn = ir_add(s, node);
    meta_push(s, out->irn, out, nullptr, nullptr, 0);
    plate_info info = {.irn = out->irn, .file = s->file, .nitems = nin};
    for (uint32_t i = 0; i < nin; i++) {
      info.items[i] = item_nodes[i];
    }
    if (s->assemble_infos != nullptr && out->irn != 0 && !ozni_table_push(s->assemble_infos, &info, nullptr)) {
      s->c->oom = true;
    }
  }
  value v = {.kind = V_FOOD, .f = out};
  v.ref = record_step(s, intern(s, "assemble", 8), items, k, nullptr, out, nullptr, 0);
  return v;
}

static value eval_buy(sema *s, const ozni_node *n) {
  ozni_index tnode = n->first, qnode = tnode != 0 ? nd(s, s->file, tnode)->next : 0;
  if (tnode != 0 && in_recipe_body(s) && record_on(s, mod_at(s, s->mod))) {
    ozni_str arg = src_text(s, s->file, nd(s, s->file, tnode));
    diag_node(s, OZNI_D_REC_inlineIngredient, s->file, n, &arg, 1);
  }
  food *f = tnode != 0 ? food_typed(s, s->file, tnode, true, 0) : nullptr;
  if (f == nullptr) {
    return unknown();
  }
  if (qnode != 0) {
    value q = eval(s, qnode);
    if (q.kind == V_QTY && q.q.known && !amount_dims(s, q.q.d)) {
      ozni_str args[2] = {S(s, dim_name_text(s, q.q.d)), S(s, named(s, LANG(Mass)))};
      diag_node(s, OZNI_D_TYP_dimension, s->file, nd(s, s->file, qnode), args, 2);
    } else if (q.kind == V_QTY && q.q.known) {
      f->amount = q.q;
    }
  }
  if (s->dry != 0) {
    return unknown();
  }
  s->step_no++;
  value out = {.kind = V_FOOD, .f = f, .ref = step_ref(s)};
  if (ir_on(s)) {
    ozni_buf ib = {.a = s->c->allocator};
    ozni_buf_puts(&ib, " : ");
    put_food_line(s, &ib, f);
    ozni_str ty = src_text(s, s->file, nd(s, s->file, tnode));
    ozni_ir_node node = {.kind = OZNI_IR_BUY, .label = intern(s, ty.p, ty.len), .text = ir_text(s, &ib)};
    f->irn = ir_add(s, node);
    meta_push(s, f->irn, f, nullptr, nullptr, 0);
  }
  if (printing(s)) {
    ozni_buf *b = s->out;
    ozni_buf_puts(b, "  ");
    ozni_str r = S(s, out.ref);
    ozni_buf_put(b, r.p, r.len);
    ozni_buf_puts(b, " = buy ");
    ozni_str ty = src_text(s, s->file, nd(s, s->file, tnode));
    ozni_buf_put(b, ty.p, ty.len);
    if (qnode != 0) {
      ozni_str q = src_text(s, s->file, nd(s, s->file, qnode));
      ozni_buf_puts(b, " ");
      ozni_buf_put(b, q.p, q.len);
    }
    ozni_buf_puts(b, " : ");
    put_food_line(s, b, f);
    ozni_buf_puts(b, "\n");
  }
  return out;
}

static bool picks_type(sema *s, ozni_index file, ozni_index person, ozni_index type) {
  for (ozni_index e = nd(s, file, person)->first; e != 0; e = nd(s, file, e)->next) {
    const ozni_node *en = nd(s, file, e);
    if (en->kind != OZNI_N_Entry || !str_is(S(s, en->text), "picks") || en->first == 0) {
      continue;
    }
    for (ozni_index v = nd(s, file, en->first)->first; v != 0; v = nd(s, file, v)->next) {
      if (nd(s, file, v)->kind == OZNI_N_Name && nd(s, file, v)->text == type) {
        return true;
      }
    }
  }
  return false;
}

static bool person_allergic(sema *s, ozni_index file, ozni_index person, ozni_index kind) {
  for (ozni_index e = nd(s, file, person)->first; e != 0; e = nd(s, file, e)->next) {
    const ozni_node *en = nd(s, file, e);
    if (en->kind != OZNI_N_Entry || !str_is(S(s, en->text), "allergies") || en->first == 0) {
      continue;
    }
    for (ozni_index v = nd(s, file, en->first)->first; v != 0; v = nd(s, file, v)->next) {
      if (nd(s, file, v)->text == kind) {
        return true;
      }
    }
  }
  return false;
}

static ozni_index alternative_name(sema *s, ozni_index alt) {
  const ozni_node *an = nd(s, s->file, alt);
  const ozni_node *head = an->first != 0 ? nd(s, s->file, an->first) : nullptr;
  value local;
  if (an->kind == OZNI_N_Make && head != nullptr) {
    return head->kind != OZNI_N_Call ? head->text : head->first != 0 ? nd(s, s->file, head->first)->text : 0;
  }
  if (an->kind == OZNI_N_Buy && head != nullptr) {
    return head->text;
  }
  if (an->kind == OZNI_N_Name && lookup_local(s, an->text, &local) && local.kind == V_FOOD) {
    return local.f->made_node != 0 ? nd(s, local.f->made_file, local.f->made_node)->text : local.f->type;
  }
  return 0;
}

static uint32_t diner_pick(sema *s, ozni_index diner, const ozni_index *names, uint32_t k, bool *undefined) {
  uint32_t pick = k, matched = 0;
  *undefined = false;
  for (ozni_index e = nd(s, s->ofile, diner)->first; e != 0; e = nd(s, s->ofile, e)->next) {
    const ozni_node *en = nd(s, s->ofile, e);
    if (en->kind != OZNI_N_Entry || !str_is(S(s, en->text), "picks") || en->first == 0) {
      continue;
    }
    for (ozni_index v = nd(s, s->ofile, en->first)->first; v != 0; v = nd(s, s->ofile, v)->next) {
      *undefined = *undefined || (nd(s, s->ofile, v)->kind == OZNI_N_Name && !defined_anywhere(s, nd(s, s->ofile, v)->text));
    }
  }
  for (uint32_t j = 0; j < k; j++) {
    if (names[j] != 0 && picks_type(s, s->ofile, diner, names[j])) {
      pick = matched++ == 0 ? j : pick;
    }
  }
  return matched == 1 ? pick : k;
}

static void pick_error(sema *s, const ozni_node *n, uint32_t who, const ozni_index *names, const ozni_index *onodes,
                       uint32_t k) {
  ozni_buf wb = {.a = s->c->allocator};
  ozni_buf_putu(&wb, who);
  if (wb.failed) {
    s->c->oom = true;
  } else {
    ozni_str args[17] = {{wb.p, (uint32_t)wb.len}};
    for (uint32_t j = 0; j < k; j++) {
      args[j + 1] = names[j] != 0 ? S(s, names[j]) : src_text(s, s->file, nd(s, s->file, onodes[j]));
    }
    diag_node(s, OZNI_D_TYP_pickUnmatched, s->file, n, args, (uint16_t)(k + 1));
  }
  ozni_buf_discard(&wb);
}

static value eval_choose(sema *s, const ozni_node *n) {
  value opts[16];
  ozni_index onodes[16], names[16], ir_from[16], ir_to[16];
  uint64_t masks[16] = {0};
  uint32_t k = 0, counts[16] = {0}, total = 0, diners;
  for (ozni_index c = n->first; c != 0 && k < 16; c = nd(s, s->file, c)->next) {
    if (nd(s, s->file, c)->kind != OZNI_N_Annotation) {
      names[k] = alternative_name(s, c);
      onodes[k++] = c;
    }
  }
  if (k == 0) {
    return unknown();
  }
  ozni_index people = diners_list(s, &diners);
  if (people != 0) {
    uint32_t who = 0;
    for (ozni_index p = nd(s, s->ofile, people)->first; p != 0; p = nd(s, s->ofile, p)->next) {
      bool undefined;
      uint32_t pick = diner_pick(s, p, names, k, &undefined);
      who++;
      if (pick == k) {
        if (!undefined) {
          pick_error(s, n, who, names, onodes, k);
        }
        continue;
      }
      counts[pick]++;
      total++;
      masks[pick] |= who <= 64 ? (uint64_t)1 << (who - 1) : 0;
    }
  } else {
    value pv;
    if (lookup_local(s, intern(s, "people", 6), &pv) && pv.kind == V_QTY && pv.q.known && pv.q.v.lo.den == 1 &&
        pv.q.v.lo.num > 0 && pv.q.v.lo.num < 100000) {
      total = (uint32_t)pv.q.v.lo.num;
    } else {
      total = 1;
    }
    for (uint32_t j = 0; j < k; j++) {
      counts[j] = total / k + (j < total % k ? 1 : 0);
    }
    if (s->entry_dish) {
      char num[24];
      size_t len = 0;
      char rev[24];
      uint32_t v = total;
      do {
        rev[len++] = (char)('0' + v % 10);
        v /= 10;
      } while (v != 0);
      for (size_t i = 0; i < len; i++) {
        num[i] = rev[len - 1 - i];
      }
      ozni_str args[2] = {S(s, n->text), {num, (uint32_t)len}};
      diag_node(s, OZNI_D_ASM_evenChoice, s->file, n, args, 2);
    }
  }
  ozni_index start = ir_on(s) ? ozni_table_count(s->ir.nodes) : 0;
  bool made[16];
  for (uint32_t j = 0; j < k; j++) {
    made[j] = people == 0 || counts[j] != 0;
    ir_from[j] = ir_to[j] = ir_on(s) ? ozni_table_count(s->ir.nodes) : 0;
    opts[j] = unknown();
    if (!made[j]) {
      s->dry = 1;
      value unpicked = eval(s, onodes[j]);
      s->dry = 0;
      if (unpicked.kind != V_FOOD) {
        one_fits(s, SORT_FOOD, onodes[j], &unpicked);
      }
      continue;
    }
    s->alt_assigned = people != 0 && nd(s, s->file, onodes[j])->kind == OZNI_N_Make;
    s->alt_diners = counts[j];
    opts[j] = eval(s, onodes[j]);
    s->alt_assigned = false;
    ir_to[j] = ir_on(s) ? ozni_table_count(s->ir.nodes) : 0;
    if (opts[j].kind != V_FOOD && !one_fits(s, SORT_FOOD, onodes[j], &opts[j])) {
      mention(&opts[j]);
    }
  }
  if (people != 0) {
    uint64_t reported[16] = {0};
    for (ozni_index p = nd(s, s->ofile, people)->first; p != 0; p = nd(s, s->ofile, p)->next) {
      bool undefined;
      uint32_t pick = diner_pick(s, p, names, k, &undefined);
      ozni_index kinds[16];
      uint32_t nk = pick < k && opts[pick].kind == V_FOOD ? food_allergens(s, opts[pick].f, kinds, 16) : 0;
      for (uint32_t a = 0; a < nk && a < 64; a++) {
        if ((reported[pick] >> a & 1) == 0 && person_allergic(s, s->ofile, p, kinds[a])) {
          reported[pick] |= (uint64_t)1 << a;
          ozni_str args[2] = {S(s, kinds[a]), src_text(s, s->file, nd(s, s->file, onodes[pick]))};
          diag_node(s, OZNI_D_SAF_allergen, s->file, n, args, 2);
        }
      }
    }
    for (uint32_t j = 0; j < k && s->picks != nullptr; j++) {
      pick_range r = {ir_from[j], ir_to[j], masks[j]};
      if (masks[j] != 0 && ir_to[j] > ir_from[j] && !ozni_table_push(s->picks, &r, nullptr)) {
        s->c->oom = true;
      }
    }
  }
  if (s->choices != nullptr && ir_on(s)) {
    choice ch = {start, n->text, ozni_table_count(s->choice_opts), 0};
    for (uint32_t j = 0; j < k; j++) {
      const ozni_node *on = nd(s, s->file, onodes[j]);
      ozni_index lab = on->first != 0 ? nd(s, s->file, on->first)->text : 0;
      if (on->kind == OZNI_N_Make && on->first != 0 && nd(s, s->file, on->first)->kind == OZNI_N_Call &&
          nd(s, s->file, on->first)->first != 0) {
        lab = nd(s, s->file, nd(s, s->file, on->first)->first)->text;
      }
      choice_opt co = {ir_to[j] > ir_from[j] ? ir_to[j] : 0, lab, counts[j]};
      if (opts[j].kind == V_FOOD) {
        co.irn = ir_source(s, opts[j].f);
      }
      if (made[j]) {
        ch.nopts++;
        if (!ozni_table_push(s->choice_opts, &co, nullptr)) {
          s->c->oom = true;
        }
      }
    }
    if (!ozni_table_push(s->choices, &ch, nullptr)) {
      s->c->oom = true;
    }
  }
  s->step_no++;
  value out = {.kind = V_CHOICE, .ref = step_ref(s), .items = ozni_table_new(s->c->arena, sizeof(chosen)),
               .choice = ++s->choice_no};
  if (out.items == nullptr) {
    s->c->oom = true;
    return unknown();
  }
  for (uint32_t j = 0; j < k; j++) {
    chosen member = {opts[j].kind == V_FOOD ? opts[j].f : nullptr, counts[j]};
    if (member.f != nullptr && !ozni_table_push(out.items, &member, nullptr)) {
      s->c->oom = true;
    }
  }
  if (printing(s)) {
    ozni_buf *b = s->out;
    ozni_buf_puts(b, "  ");
    ozni_str r = S(s, out.ref);
    ozni_buf_put(b, r.p, r.len);
    ozni_buf_puts(b, " = choose ");
    ozni_str name = S(s, n->text);
    ozni_buf_put(b, name.p, name.len);
    ozni_buf_puts(b, " {");
    bool first = true;
    for (uint32_t j = 0; j < k; j++) {
      if (!made[j]) {
        continue;
      }
      ozni_buf_puts(b, first ? " " : ", ");
      first = false;
      ozni_str o = S(s, opts[j].ref);
      ozni_buf_put(b, o.p, o.len);
      ozni_buf_puts(b, ": ");
      ozni_buf_putu(b, counts[j]);
    }
    ozni_buf_puts(b, " }\n");
  }
  return ozni_table_count(out.items) != 0 ? out : unknown();
}

static void put_json_rat(ozni_buf *b, ozni_rat r);

static void put_json_range(ozni_buf *b, ozni_rat lo, ozni_rat hi) {
  ozni_buf_puts(b, "{\"lo\":");
  put_json_rat(b, lo);
  ozni_buf_puts(b, ",\"hi\":");
  put_json_rat(b, hi);
  ozni_buf_puts(b, "}");
}

static void put_json_qty(sema *s, ozni_buf *b, ozni_qty q) {
  ozni_buf_puts(b, "{\"value\":");
  if (ozni_rat_cmp(q.v.lo, q.v.hi) == 0) {
    put_json_rat(b, q.v.lo);
  } else {
    put_json_range(b, q.v.lo, q.v.hi);
  }
  ozni_buf_puts(b, ",\"unit\":");
  if (dimensionless(q.d)) {
    ozni_buf_puts(b, "\"1\"");
  } else {
    ozni_buf ub = {.a = s->c->allocator};
    put_dims(s, &ub, q.d);
    ozni_buf_json(b, ub.p != nullptr ? ub.p : "", ub.failed ? 0 : ub.len);
    ozni_buf_discard(&ub);
  }
  ozni_buf_puts(b, "}");
}

static void put_json_reqs(sema *s, ozni_buf *b, uint32_t first, uint32_t n) {
  ozni_buf_puts(b, "[");
  for (uint32_t r = 0; r < n; r++) {
    const ozni_ir_req *req = ozni_table_get(s->ir.reqs, first + r);
    ozni_str t = req->type != 0 ? src_text(s, req->file, nd(s, req->file, req->type)) : S(s, req->text);
    ozni_buf_puts(b, r == 0 ? "" : ",");
    ozni_buf_json(b, t.p, t.len);
  }
  ozni_buf_puts(b, "]");
}

static void put_json_name(sema *s, ozni_buf *b, ozni_index name) {
  if (name == 0) {
    ozni_buf_puts(b, "null");
    return;
  }
  ozni_str t = S(s, name);
  ozni_buf_json(b, t.p, t.len);
}

static void ir_json(sema *s, ozni_index name) {
  ozni_buf *b = s->c->ir_json;
  static const char *const words[] = {"in", "buy", "op", "choose", "plate", "wave"};
  ozni_str nm = S(s, name);
  ozni_buf_puts(b, b->len > 0 ? ",{\"name\":" : "{\"name\":");
  ozni_buf_json(b, nm.p, nm.len);
  ozni_buf_puts(b, ",\"nodes\":[");
  bool first = true;
  for (ozni_index k = s->ir_base; k < ozni_table_count(s->ir.nodes); k++) {
    const ozni_ir_node *node = ozni_table_get(s->ir.nodes, k);
    if (node->kind == OZNI_IR_WAVE) {
      continue;
    }
    ozni_buf_puts(b, first ? "{\"id\":" : ",{\"id\":");
    first = false;
    ozni_buf_putu(b, node->number);
    ozni_buf_puts(b, ",\"kind\":\"");
    ozni_buf_puts(b, words[node->kind]);
    ozni_buf_puts(b, "\",\"label\":");
    ozni_str label = S(s, node->label);
    ozni_buf_json(b, label.p, label.len);
    ozni_buf_puts(b, ",\"inputs\":[");
    for (uint32_t i = 0, group = 0; i < node->ninputs; i++) {
      const ozni_ir_input *in = ozni_table_get(s->ir.inputs, node->first_input + i);
      const ozni_ir_node *src = in->node != 0 ? ozni_table_get(s->ir.nodes, in->node - 1) : nullptr;
      bool repeated = in->choice != 0 && in->choice == group;
      group = in->choice;
      if (in->choice != 0) {
        if (!repeated) {
          ozni_buf_puts(b, i == 0 ? "{\"choice\":" : ",{\"choice\":");
          ozni_buf_putu(b, in->choice - 1);
          ozni_buf_puts(b, "}");
        }
        continue;
      }
      ozni_buf_puts(b, i == 0 ? "{\"node\":" : ",{\"node\":");
      ozni_buf_putu(b, src != nullptr ? src->number : 0);
      ozni_buf_puts(b, ",\"part\":");
      if (in->part != 0) {
        ozni_buf_putu(b, in->part);
      } else {
        ozni_buf_puts(b, "null");
      }
      if (in->dish != 0) {
        ozni_str dish = S(s, in->dish);
        ozni_buf_puts(b, ",\"dish\":");
        ozni_buf_json(b, dish.p, dish.len);
      }
      ozni_buf_puts(b, "}");
    }
    ozni_buf_puts(b, "],\"after\":[],\"requires\":");
    put_json_reqs(s, b, node->first_req, node->kind == OZNI_IR_CHOOSE ? 0 : node->nreqs);
    ozni_buf_puts(b, ",\"time\":");
    if (node->time_unknown) {
      ozni_buf_puts(b, "null,\"timeUnknown\":true");
    } else {
      put_json_range(b, node->time_lo, node->time_hi);
    }
    const until_mark *um = nullptr;
    for (ozni_index m = 0; s->until_marks != nullptr && m < ozni_table_count(s->until_marks); m++) {
      const until_mark *mm = ozni_table_get(s->until_marks, m);
      um = mm->irn == k + 1 ? mm : um;
    }
    const cont_mark *cm = cont_of(s, k + 1);
    if (cm != nullptr && cm->prev != 0 && !cm->fresh) {
      ozni_buf_puts(b, ",\"continues\":");
      ozni_buf_putu(b, ((const ozni_ir_node *)ozni_table_get(s->ir.nodes, cm->prev - 1))->number);
    }
    if (um != nullptr && um->value != 0) {
      ozni_str ua = S(s, um->axis), uv = S(s, um->value);
      ozni_buf_puts(b, ",\"until\":{");
      if (um->axis != 0) {
        ozni_buf_puts(b, "\"axis\":");
        ozni_buf_json(b, ua.p, ua.len);
        ozni_buf_puts(b, ",\"value\":");
        ozni_buf_json(b, uv.p, uv.len);
        ozni_buf_puts(b, ",\"food\":");
        put_json_name(s, b, um->food);
      } else {
        ozni_buf_puts(b, "\"cue\":");
        ozni_buf_json(b, uv.p, uv.len);
      }
      ozni_buf_puts(b, "}");
    }
    ozni_buf_puts(b, node->unattended ? ",\"unattended\":true,\"wave\":" : ",\"unattended\":false,\"wave\":");
    if (node->kind == OZNI_IR_PLATE && node->wave != 0) {
      ozni_buf_putu(b, node->wave);
    } else {
      ozni_buf_puts(b, "null");
    }
    ozni_buf_puts(b, ",\"variants\":[");
    for (uint32_t v = 0; node->kind == OZNI_IR_CHOOSE && v < node->nvariants; v++) {
      const ozni_ir_variant *var = ozni_table_get(s->ir.variants, node->first_variant + v);
      ozni_str vn = S(s, var->name);
      ozni_buf_puts(b, v == 0 ? "{\"name\":" : ",{\"name\":");
      ozni_buf_json(b, vn.p, vn.len);
      ozni_buf_puts(b, ",\"requires\":");
      put_json_reqs(s, b, var->first_req, var->nreqs);
      ozni_buf_puts(b, ",\"time\":");
      put_json_range(b, var->time_lo, var->time_hi);
      ozni_buf_puts(b, var->unattended ? ",\"unattended\":true}" : ",\"unattended\":false}");
    }
    const ir_meta *meta = nullptr;
    for (ozni_index m = 0; s->ir_meta != nullptr && m < ozni_table_count(s->ir_meta); m++) {
      const ir_meta *mm = ozni_table_get(s->ir_meta, m);
      meta = mm->irn == k + 1 ? mm : meta;
    }
    ozni_buf_puts(b, "],\"args\":[");
    for (uint32_t a = 0; meta != nullptr && a < meta->nargs; a++) {
      const ir_arg *arg = ozni_table_get(s->ir_args, meta->first_arg + a);
      ozni_str an = S(s, arg->name), av = S(s, arg->value);
      ozni_buf_puts(b, a == 0 ? "{\"name\":" : ",{\"name\":");
      ozni_buf_json(b, an.p, an.len);
      ozni_buf_puts(b, ",\"value\":");
      ozni_buf_json(b, av.p, av.len);
      ozni_buf_puts(b, "}");
    }
    ozni_buf_puts(b, "],\"quantity\":");
    if (meta != nullptr && meta->has_qty) {
      put_json_qty(s, b, meta->qty);
    } else {
      ozni_buf_puts(b, "null");
    }
    if (meta != nullptr && node->kind == OZNI_IR_IN && meta->unstated_amount) {
      ozni_buf_puts(b, ",\"unstated\":true");
    }
    for (uint32_t a = 0; meta != nullptr && a < meta->nunstated; a++) {
      const ir_arg *arg = ozni_table_get(s->ir_args, meta->first_arg + meta->nargs + a);
      ozni_str an = S(s, arg->name);
      ozni_buf_puts(b, a == 0 ? ",\"unstated\":[" : ",");
      ozni_buf_json(b, an.p, an.len);
      ozni_buf_puts(b, a + 1 == meta->nunstated ? "]" : "");
    }
    for (uint32_t a = 0; meta != nullptr && a < meta->nvague; a++) {
      const ir_arg *arg = ozni_table_get(s->ir_args, meta->first_arg + meta->nargs + meta->nunstated + a);
      ozni_str an = S(s, arg->name);
      ozni_buf_puts(b, a == 0 ? ",\"vague\":[" : ",");
      ozni_buf_json(b, an.p, an.len);
      ozni_buf_puts(b, a + 1 == meta->nvague ? "]" : "");
    }
    ozni_buf_puts(b, ",\"allergens\":[");
    for (uint32_t a = 0; meta != nullptr && a < meta->nallergens; a++) {
      ozni_str an = S(s, meta->allergens[a]);
      ozni_buf_puts(b, a == 0 ? "" : ",");
      ozni_buf_json(b, an.p, an.len);
    }
    ozni_buf_puts(b, "],\"type\":");
    put_json_name(s, b, meta != nullptr ? meta->type : 0);
    ozni_buf_puts(b, ",\"part\":");
    put_json_name(s, b, meta != nullptr ? meta->part : 0);
    ozni_index key = 0;
    for (ozni_index g = 0; s->ir_groups != nullptr && g < ozni_table_count(s->ir_groups); g++) {
      const ir_group *ig = ozni_table_get(s->ir_groups, g);
      key = ig->irn == k + 1 ? ig->key : key;
    }
    ozni_buf_puts(b, ",\"group\":");
    put_json_name(s, b, key);
    ozni_buf_puts(b, ",\"notes\":[");
    bool first_note = true;
    for (ozni_index c = node->kind == OZNI_IR_PLATE && node->src != 0 ? nd(s, node->file, node->src)->first : 0;
         c != 0 && nd(s, node->file, node->src)->kind == OZNI_N_Plate; c = nd(s, node->file, c)->next) {
      const ozni_node *an = nd(s, node->file, c);
      if (an->kind != OZNI_N_Annotation) {
        continue;
      }
      ozni_str note = S(s, an->text);
      ozni_buf_puts(b, first_note ? "{\"name\":" : ",{\"name\":");
      first_note = false;
      ozni_buf_json(b, note.p, note.len);
      ozni_buf_puts(b, ",\"args\":[");
      for (ozni_index a = an->first; a != 0; a = nd(s, node->file, a)->next) {
        ozni_str at = src_text(s, node->file, nd(s, node->file, a));
        ozni_buf_puts(b, a == an->first ? "" : ",");
        ozni_buf_json(b, at.p, at.len);
      }
      ozni_buf_puts(b, "]}");
    }
    ozni_buf_puts(b, "]}");
  }
  ozni_buf_puts(b, "],\"waves\":[");
  first = true;
  uint32_t prev = 0;
  for (ozni_index k = s->ir_base; k < ozni_table_count(s->ir.nodes); k++) {
    const ozni_ir_node *node = ozni_table_get(s->ir.nodes, k);
    if (node->kind != OZNI_IR_WAVE) {
      continue;
    }
    ozni_rat gap = ozni_rat_int(0);
    for (ozni_index w = 0; s->wave_infos != nullptr && w < ozni_table_count(s->wave_infos); w++) {
      const wave_info *wi = ozni_table_get(s->wave_infos, w);
      gap = wi->irn == k + 1 ? wi->gap : gap;
    }
    ozni_str wn = S(s, node->label);
    ozni_buf_puts(b, first ? "{\"id\":" : ",{\"id\":");
    first = false;
    ozni_buf_putu(b, node->wave);
    ozni_buf_puts(b, ",\"name\":");
    ozni_buf_json(b, wn.p, wn.len);
    ozni_buf_puts(b, ",\"after\":");
    if (prev != 0) {
      ozni_buf_putu(b, prev);
    } else {
      ozni_buf_puts(b, "null");
    }
    ozni_buf_puts(b, ",\"gap\":");
    put_json_rat(b, gap);
    ozni_buf_puts(b, "}");
    prev = node->wave;
  }
  ozni_buf_puts(b, "],\"choices\":[");
  first = true;
  for (ozni_index c = 0; s->choices != nullptr && c < ozni_table_count(s->choices); c++) {
    const choice *ch = ozni_table_get(s->choices, c);
    if (ch->at < s->ir_base) {
      continue;
    }
    ozni_str mode = S(s, ch->mode);
    ozni_buf_puts(b, first ? "{\"mode\":" : ",{\"mode\":");
    first = false;
    ozni_buf_json(b, mode.p, mode.len);
    ozni_buf_puts(b, ",\"options\":[");
    for (uint32_t o = 0; o < ch->nopts; o++) {
      const choice_opt *co = ozni_table_get(s->choice_opts, ch->first_opt + o);
      ozni_buf_puts(b, o == 0 ? "{\"node\":" : ",{\"node\":");
      if (co->irn != 0) {
        ozni_buf_putu(b, ((const ozni_ir_node *)ozni_table_get(s->ir.nodes, co->irn - 1))->number);
      } else {
        ozni_buf_puts(b, "null");
      }
      ozni_str lab = S(s, co->label);
      ozni_buf_puts(b, ",\"label\":");
      ozni_buf_json(b, lab.p, lab.len);
      ozni_buf_puts(b, ",\"count\":");
      ozni_buf_putu(b, co->count);
      ozni_buf_puts(b, "}");
    }
    ozni_buf_puts(b, "]}");
  }
  ozni_buf_puts(b, "],\"ingredients\":[");
  for (ozni_index i = 0; s->decl_ings != nullptr && i < ozni_table_count(s->decl_ings); i++) {
    const decl_ing *di = ozni_table_get(s->decl_ings, i);
    ozni_str lab = S(s, di->label);
    ozni_buf_puts(b, i == 0 ? "{\"label\":" : ",{\"label\":");
    ozni_buf_json(b, lab.p, lab.len);
    ozni_buf_puts(b, ",\"node\":");
    if (di->f->irn != 0 && di->f->irn > s->ir_base) {
      ozni_buf_putu(b, ((const ozni_ir_node *)ozni_table_get(s->ir.nodes, di->f->irn - 1))->number);
    } else {
      ozni_buf_puts(b, "null");
    }
    ozni_buf_puts(b, ",\"type\":");
    put_json_name(s, b, di->f->type);
    ozni_buf_puts(b, ",\"part\":");
    put_json_name(s, b, di->f->part);
    ozni_buf_puts(b, ",\"quantity\":");
    if (di->f->amount.known && !di->f->vague) {
      put_json_qty(s, b, di->f->amount);
    } else {
      ozni_buf_puts(b, "null");
    }
    ozni_buf_puts(b, "}");
  }
  ozni_buf_puts(b, "]}");
}

static void ir_dump(sema *s, ozni_index name) {
  ozni_buf *b = s->out;
  static const char *const words[] = {"in", "buy", "op", "choose", "plate", "wave"};
  ozni_str nm = S(s, name);
  ozni_buf_puts(b, "ir ");
  ozni_buf_put(b, nm.p, nm.len);
  ozni_buf_puts(b, "\n");
  for (ozni_index k = s->ir_base; k < ozni_table_count(s->ir.nodes); k++) {
    ozni_ir_node *node = ozni_table_at(s->ir.nodes, k);
    node->dish = name;
    ozni_str label = S(s, node->label), text = S(s, node->text);
    if (node->kind == OZNI_IR_WAVE) {
      ozni_buf_puts(b, "  wave ");
    } else {
      ozni_buf_puts(b, "  %");
      ozni_buf_putu(b, node->number);
      ozni_buf_puts(b, " = ");
      ozni_buf_puts(b, words[node->kind]);
      ozni_buf_puts(b, " ");
      ozni_buf_put(b, label.p, label.len);
    }
    ozni_buf_put(b, text.p, text.len);
    ozni_buf_puts(b, "\n");
  }
}

typedef struct sched_unit {
  ozni_index entry;
  uint32_t number;
  ozni_index kfile;
  ozni_index knode;
  ozni_index label;
} sched_unit;

typedef struct sched_dirt {
  ozni_index name;
  ozni_index dfile;
  ozni_index dnode;
  ozni_index allergy;
  bool stain;
} sched_dirt;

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
} sched_out;

static_assert(OZNI_LANG_N_cleaning == 4 && OZNI_CLEAN_NONE == 0 &&
              LANG_INDEX(cleaning, none, rinse) == OZNI_CLEAN_RINSE &&
              LANG_INDEX(cleaning, none, wash) == OZNI_CLEAN_WASH &&
              LANG_INDEX(cleaning, none, soakThenWash) == OZNI_CLEAN_SOAK_WASH);
static_assert(OZNI_LANG_N_Cleanup == 3 && OZNI_CLEANUP_NONE == 0 &&
              LANG_INDEX(Cleanup, none, beforeMeal) == OZNI_CLEANUP_BEFORE_MEAL &&
              LANG_INDEX(Cleanup, none, afterMeal) == OZNI_CLEANUP_AFTER_MEAL);

static const char *clean_word(uint8_t level) { return LANG_NTH(cleaning, none, level); }

static const char *extra_word(uint8_t kind) {
  return kind == OZNI_EXTRA_WASH    ? clean_word(OZNI_CLEAN_WASH)
         : kind == OZNI_EXTRA_RINSE ? clean_word(OZNI_CLEAN_RINSE)
         : kind == OZNI_EXTRA_SOAK  ? "soak"
         : kind == OZNI_EXTRA_WIPE  ? LANG(wipe)
         : kind == OZNI_EXTRA_RUN   ? "run"
                                    : "preheat";
}

static void put_json_rat(ozni_buf *b, ozni_rat r) {
  ozni_buf_puts(b, "{\"num\":");
  if (r.num < 0) {
    ozni_buf_puts(b, "-");
  }
  ozni_buf_putu(b, (uint64_t)(r.num < 0 ? -r.num : r.num));
  ozni_buf_puts(b, ",\"den\":");
  ozni_buf_putu(b, r.den == 0 ? 1 : (uint64_t)r.den);
  ozni_buf_puts(b, "}");
}

static void put_json_str(ozni_buf *b, ozni_str v) {
  ozni_buf_puts(b, "\"");
  ozni_buf_put(b, v.p, v.len);
  ozni_buf_puts(b, "\"");
}

static ozni_index unit_label(sema *s, ozni_index entry, uint32_t number) {
  ozni_str en = S(s, entry);
  char buf[160];
  if (en.len + 12 > sizeof buf) {
    return entry;
  }
  ozni_copy(buf, en.p, en.len);
  size_t len = en.len;
  buf[len++] = '#';
  char rev[12];
  size_t nd_len = 0;
  do {
    rev[nd_len++] = (char)('0' + number % 10);
    number /= 10;
  } while (number != 0);
  while (nd_len > 0) {
    buf[len++] = rev[--nd_len];
  }
  return intern(s, buf, len);
}

static const sched_unit *unit_at(const sched_out *o, uint32_t u) { return ozni_table_get(o->units, u); }

static bool kind_is(sema *s, ozni_index kfile, ozni_index knode, ozni_index name, uint32_t depth) {
  if (depth > 16) {
    return false;
  }
  if (nd(s, kfile, knode)->text == name) {
    return true;
  }
  for (ozni_index c = nd(s, kfile, knode)->first; c != 0; c = nd(s, kfile, c)->next) {
    ozni_index tf, tn;
    if (nd(s, kfile, c)->kind != OZNI_N_TypeRef) {
      continue;
    }
    if (nd(s, kfile, c)->text == name) {
      return true;
    }
    if (find_from(s, kfile, nd(s, kfile, c)->text, &tf, &tn) &&
        (nd(s, tf, tn)->kind == OZNI_N_Kind || nd(s, tf, tn)->kind == OZNI_N_Trait ||
         nd(s, tf, tn)->kind == OZNI_N_Vessel) &&
        kind_is(s, tf, tn, name, depth + 1)) {
      return true;
    }
  }
  return false;
}

static bool kind_prop(sema *s, ozni_index kfile, ozni_index knode, const char *key, ozni_qty *out, uint32_t depth) {
  if (depth > 16) {
    return false;
  }
  if (prop_at(s, kfile, section_field(s, kfile, knode, "props", key), out)) {
    return true;
  }
  for (ozni_index c = nd(s, kfile, knode)->first; c != 0; c = nd(s, kfile, c)->next) {
    ozni_index tf, tn;
    if (nd(s, kfile, c)->kind == OZNI_N_TypeRef && find_from(s, kfile, nd(s, kfile, c)->text, &tf, &tn) &&
        nd(s, tf, tn)->kind == OZNI_N_Kind && kind_prop(s, tf, tn, key, out, depth + 1)) {
      return true;
    }
  }
  return false;
}

static bool std_qty(sema *s, const char *name, ozni_qty *out) {
  ozni_index pf, pn;
  return find_def(s, intern(s, name, strlen(name)), &pf, &pn) && nd(s, pf, pn)->first != 0 &&
         value_qty(s, pf, nd(s, pf, pn)->first, out);
}

static ozni_rat later_rat(ozni_rat a, ozni_rat b) { return ozni_rat_cmp(a, b) > 0 ? a : b; }

static ozni_sched_unit unit_info_for(sema *s, const sched_unit *su) {
  ozni_sched_unit ui = {.clean_lo = ozni_rat_int(0),
                        .clean_hi = ozni_rat_int(0),
                        .category = OZNI_UNIT_OTHER,
                        .preheat_lo = ozni_rat_int(0),
                        .preheat_hi = ozni_rat_int(0)};
  ozni_qty q;
  bool has = false;
  if (nd(s, su->kfile, su->knode)->kind == OZNI_N_Vessel) {
    ui.category = OZNI_UNIT_VESSEL;
    has = std_qty(s, LANG(tablewareWashTime), &q);
  } else if (kind_is(s, su->kfile, su->knode, named(s, LANG(Tool)), 0)) {
    ui.category = OZNI_UNIT_TOOL;
    has = kind_prop(s, su->kfile, su->knode, "washTime", &q, 0);
  } else if (kind_is(s, su->kfile, su->knode, named(s, LANG(Dishwasher)), 0)) {
    ui.dishwasher = true;
    has = kind_prop(s, su->kfile, su->knode, "runTime", &q, 0);
  } else if (kind_is(s, su->kfile, su->knode, named(s, LANG(Place)), 0)) {
    ui.category = OZNI_UNIT_PLACE;
    ui.sink = kind_is(s, su->kfile, su->knode, named(s, LANG(Sink)), 0);
    has = kind_prop(s, su->kfile, su->knode, "wipeTime", &q, 0);
  }
  if (has) {
    ui.clean_lo = q.v.lo;
    ui.clean_hi = q.v.hi;
  }
  if (kind_prop(s, su->kfile, su->knode, "preheatTime", &q, 0)) {
    ui.preheat_lo = q.v.lo;
    ui.preheat_hi = q.v.hi;
  }
  return ui;
}

static uint32_t target_bit(ozni_table *targets, ozni_index name) {
  for (ozni_index k = 0; k < ozni_table_count(targets); k++) {
    if (*(const ozni_index *)ozni_table_get(targets, k) == name) {
      return k;
    }
  }
  if (ozni_table_count(targets) >= 64 || !ozni_table_push(targets, &name, nullptr)) {
    return UINT32_MAX;
  }
  return ozni_table_count(targets) - 1;
}

static ozni_index prefixed_allergy(sema *s, ozni_index allergy) {
  ozni_str k = S(s, allergy), who = LANG_STR(allergicPerson);
  char buf[160];
  if (who.len + k.len + 2 > sizeof buf) {
    return 0;
  }
  ozni_copy(buf, who.p, who.len);
  buf[who.len] = '(';
  ozni_copy(buf + who.len + 1, k.p, k.len);
  buf[who.len + 1 + k.len] = ')';
  return intern(s, buf, who.len + k.len + 2);
}

static void dirt_cases(sema *s, const sched_dirt *d, ozni_table *cases, ozni_table *targets,
                       ozni_sched_dirt *out) {
  out->first_case = ozni_table_count(cases);
  out->ncases = 0;
  for (ozni_index t = nd(s, d->dfile, d->dnode)->first; t != 0; t = nd(s, d->dfile, t)->next) {
    if (nd(s, d->dfile, t)->kind != OZNI_N_TypeRef) {
      continue;
    }
    for (ozni_index r = 0; s->wrules != nullptr && r < ozni_table_count(s->wrules); r++) {
      const wrule *w = ozni_table_get(s->wrules, r);
      if (w->after != nd(s, d->dfile, t)->text) {
        continue;
      }
      for (ozni_index c = nd(s, w->file, w->node)->first; c != 0; c = nd(s, w->file, c)->next) {
        const ozni_node *rc = nd(s, w->file, c);
        if (rc->kind != OZNI_N_RuleCase) {
          continue;
        }
        ozni_sched_case k = {.rule = r, .when = OZNI_WHEN_DEFAULT};
        for (uint8_t l = 0; l < OZNI_LANG_N_cleaning; l++) {
          k.level = str_is(S(s, rc->text), clean_word(l)) ? l : k.level;
        }
        const ozni_node *target = rc->first != 0 ? nd(s, w->file, rc->first) : nullptr;
        if (target != nullptr && target->kind == OZNI_N_TypeRef) {
          ozni_str tn = S(s, target->text);
          if (str_is(tn, LANG(sameFoodSameState))) {
            k.when = OZNI_WHEN_SAME_FOOD;
          } else if (str_is(tn, LANG(sameTool))) {
            k.when = OZNI_WHEN_SAME_TOOL;
          } else {
            k.when = OZNI_WHEN_TARGET;
            ozni_index name = str_is(tn, LANG(allergicPerson)) ? (d->allergy != 0 ? prefixed_allergy(s, d->allergy) : 0)
                                                           : target->text;
            uint32_t bit = name != 0 ? target_bit(targets, name) : UINT32_MAX;
            k.bits = bit < 64 ? (uint64_t)1 << bit : 0;
          }
        }
        if (!ozni_table_push(cases, &k, nullptr)) {
          s->c->oom = true;
        }
        out->ncases++;
      }
    }
  }
}

static uint32_t dirt_id(sema *s, ozni_table *dirts, const wmark *m) {
  for (ozni_index k = 0; k < ozni_table_count(dirts); k++) {
    if (((const sched_dirt *)ozni_table_get(dirts, k))->name == m->dirt) {
      return k;
    }
  }
  sched_dirt d = {m->dirt, m->dfile, m->dnode, m->allergy,
                  decl_has_trait(s, m->dfile, m->dnode, named(s, LANG(Staining)), 0)};
  if (!ozni_table_push(dirts, &d, nullptr)) {
    s->c->oom = true;
    return 0;
  }
  return ozni_table_count(dirts) - 1;
}

static const wnode *wnode_for(const sema *s, ozni_index irn) {
  for (ozni_index k = 0; s->wnodes != nullptr && k < ozni_table_count(s->wnodes); k++) {
    const wnode *w = ozni_table_get(s->wnodes, k);
    if (w->irn == irn) {
      return w;
    }
  }
  return nullptr;
}

static bool wnode_has(sema *s, const wnode *w, ozni_index name) {
  if (w == nullptr || w->ffile == NONE) {
    return false;
  }
  if (decl_has_trait(s, w->ffile, w->fnode, name, 0)) {
    return true;
  }
  for (ozni_index d = 0; w->derived != nullptr && d < ozni_table_count(w->derived); d++) {
    if (*(const ozni_index *)ozni_table_get(w->derived, d) == name) {
      return true;
    }
  }
  return false;
}

static uint64_t task_targets(sema *s, const ozni_table *targets, ozni_index table_index, const wnode *w,
                             ozni_index people) {
  uint64_t mask = 0, out = 0;
  for (ozni_index k = 0; s->picks != nullptr && k < ozni_table_count(s->picks); k++) {
    const pick_range *r = ozni_table_get(s->picks, k);
    mask |= table_index >= r->first && table_index < r->end ? r->people : 0;
  }
  for (ozni_index b = 0; b < ozni_table_count(targets); b++) {
    ozni_index name = *(const ozni_index *)ozni_table_get(targets, b);
    ozni_str text = S(s, name);
    bool hit = false;
    if (after_head(text, LANG(allergicPerson), '(').len > 0) {
      ozni_index kind = allergen_kind(s, text);
      uint32_t who = 0;
      for (ozni_index p = people != 0 && nd(s, s->ofile, people)->kind == OZNI_N_List
                              ? nd(s, s->ofile, people)->first
                              : 0;
           p != 0 && !hit; p = nd(s, s->ofile, p)->next, who++) {
        hit = who < 64 && (mask >> who & 1) != 0 && person_allergic(s, s->ofile, p, kind);
      }
    } else {
      hit = wnode_has(s, w, name) || wnode_has(s, w, capitalized(s, name));
    }
    out |= hit ? (uint64_t)1 << b : 0;
  }
  return out;
}

static const plate_info *plate_info_for(const sema *s, ozni_index irn) {
  for (ozni_index k = 0; s->plate_infos != nullptr && k < ozni_table_count(s->plate_infos); k++) {
    const plate_info *pi = ozni_table_get(s->plate_infos, k);
    if (pi->irn == irn) {
      return pi;
    }
  }
  return nullptr;
}

static ozni_index cut_key(sema *s, const ozni_ir_node *node) {
  bool cutting = false;
  for (uint32_t r = 0; r < node->nreqs; r++) {
    cutting = cutting || str_is(S(s, ((const ozni_ir_req *)ozni_table_get(s->ir.reqs, node->first_req + r))->text),
                                LANG(CuttingSurface));
  }
  if (!cutting || node->kind != OZNI_IR_OP) {
    return 0;
  }
  ozni_str label = S(s, node->label), text = S(s, node->text);
  char buf[512];
  size_t len = 0;
  for (size_t i = 0; i < label.len && len < sizeof buf; i++) {
    buf[len++] = label.p[i];
  }
  bool output = false;
  for (size_t i = 0; i < text.len && len < sizeof buf; i++) {
    if (text.p[i] == '%') {
      while (i + 1 < text.len && ((text.p[i + 1] >= '0' && text.p[i + 1] <= '9') || text.p[i + 1] == '.')) {
        i++;
      }
      continue;
    }
    if (i + 4 <= text.len && memcmp(text.p + i, " -> ", 4) == 0) {
      output = true;
    }
    if (text.p[i] == '[') {
      output = false;
    }
    if (!output) {
      buf[len++] = text.p[i];
    }
  }
  return len < sizeof buf ? intern(s, buf, len) : 0;
}

static const ozni_ir_node *task_node(const sema *s, const sched_out *o, uint32_t i) {
  return ozni_table_get(s->ir.nodes, s->ir_base + o->node_of[i]);
}

static ozni_str held_text(sema *s, ozni_index file, ozni_index holder) {
  const ozni_node *h = nd(s, file, holder);
  uint32_t end = h->span.end;
  for (ozni_index c = h->first; c != 0; c = nd(s, file, c)->next) {
    if (nd(s, file, c)->kind == OZNI_N_Annotation && nd(s, file, c)->span.start < end) {
      end = nd(s, file, c)->span.start;
    }
  }
  const char *text = s->c->srcs[file].text;
  while (end > h->span.start && (text[end - 1] == ' ' || text[end - 1] == '\t')) {
    end--;
  }
  return (ozni_str){text + h->span.start, end - h->span.start};
}

static bool use_wait(const sema *s, const sched_out *o, const use_limit *lim, uint32_t i, uint32_t *producer,
                     ozni_rat *wait) {
  uint32_t total = ozni_table_count(s->ir.nodes) - s->ir_base;
  if (lim->irn <= s->ir_base || lim->irn - 1 - s->ir_base >= total) {
    return false;
  }
  uint32_t r = o->task_of[lim->irn - 1 - s->ir_base];
  if (r == UINT32_MAX || r == i) {
    return false;
  }
  const ozni_ir_node *node = task_node(s, o, i);
  for (uint32_t j = 0; j < node->ninputs; j++) {
    if (((const ozni_ir_input *)ozni_table_get(s->ir.inputs, node->first_input + j))->node == lim->irn) {
      *producer = r;
      return ozni_rat_sub(o->plan.tasks[i].start, o->plan.tasks[r].end_hi, wait) == OZNI_OK;
    }
  }
  return false;
}

static ozni_str dirt_text(sema *s, const sched_out *o, uint32_t dirt) {
  return dirt != UINT32_MAX ? S(s, ((const sched_dirt *)ozni_table_get(o->dirts, dirt))->name)
                            : (ozni_str){"use", 3};
}

static void schedule_json(sema *s, const sched_out *o) {
  ozni_buf *b = s->out;
  const ozni_sched *p = &o->plan;
  static const char *const categories[] = {"other", "tool", "place", "vessel"};
  ozni_buf_puts(b, "{\"schemaVersion\":1,\"cooks\":");
  ozni_buf_putu(b, o->cooks);
  ozni_buf_puts(b, ",\"cleanup\":\"");
  ozni_buf_puts(b, LANG_NTH(Cleanup, none, p->cleanup));
  ozni_buf_puts(b, "\",\"rules\":[");
  for (ozni_index d = 0; d < ozni_table_count(o->dirts); d++) {
    const ozni_sched_dirt *sd = &p->dirts[d];
    ozni_buf_puts(b, d == 0 ? "{\"dirt\":" : ",{\"dirt\":");
    put_json_str(b, dirt_text(s, o, d));
    ozni_buf_puts(b, ",\"cases\":[");
    for (uint32_t c = 0; c < sd->ncases; c++) {
      const ozni_sched_case *k = &p->cases[sd->first_case + c];
      ozni_buf_puts(b, c == 0 ? "{\"rule\":" : ",{\"rule\":");
      ozni_buf_putu(b, k->rule);
      ozni_buf_puts(b, ",\"level\":\"");
      ozni_buf_puts(b, clean_word(k->level));
      ozni_buf_puts(b, "\",\"when\":");
      if (k->when == OZNI_WHEN_DEFAULT) {
        ozni_buf_puts(b, "null");
      } else if (k->when == OZNI_WHEN_SAME_FOOD) {
        put_json_str(b, LANG_STR(sameFoodSameState));
      } else if (k->when == OZNI_WHEN_SAME_TOOL) {
        put_json_str(b, LANG_STR(sameTool));
      } else {
        uint32_t bit = 0;
        while (bit < 64 && (k->bits >> bit & 1) == 0) {
          bit++;
        }
        put_json_str(b, bit < ozni_table_count(o->targets)
                            ? S(s, *(const ozni_index *)ozni_table_get(o->targets, bit))
                            : (ozni_str){"", 0});
      }
      ozni_buf_puts(b, "}");
    }
    ozni_buf_puts(b, "]}");
  }
  ozni_buf_puts(b, "],\"waves\":[");
  for (uint32_t w = 0; w < o->nwaves; w++) {
    ozni_buf_puts(b, w == 0 ? "{\"id\":" : ",{\"id\":");
    ozni_buf_putu(b, w + 1);
    ozni_buf_puts(b, ",\"serveAt\":");
    put_json_rat(b, o->serves[w]);
    ozni_buf_puts(b, ",\"after\":");
    if (w > 0) {
      ozni_buf_putu(b, w);
    } else {
      ozni_buf_puts(b, "null");
    }
    ozni_buf_puts(b, ",\"gap\":");
    put_json_rat(b, o->gaps[w]);
    ozni_buf_puts(b, "}");
  }
  ozni_buf_puts(b, "],\"dishes\":[");
  bool first_dish = true;
  for (uint32_t i = 0; i < p->ntasks; i++) {
    const ozni_ir_node *node = task_node(s, o, i);
    const plate_info *pi = node->kind == OZNI_IR_PLATE ? plate_info_for(s, s->ir_base + o->node_of[i] + 1) : nullptr;
    bool limited = pi != nullptr && (pi->timing == TIMING_WITHIN ||
                                     (pi->timing == TIMING_WARM && ozni_rat_cmp(pi->limit, ozni_rat_int(0)) > 0));
    for (uint32_t j = 0; limited && j < node->ninputs; j++) {
      ozni_index src = ((const ozni_ir_input *)ozni_table_get(s->ir.inputs, node->first_input + j))->node;
      uint32_t r = src > s->ir_base ? o->task_of[src - 1 - s->ir_base] : UINT32_MAX;
      if (r == UINT32_MAX) {
        continue;
      }
      ozni_buf_puts(b, first_dish ? "{\"id\":" : ",{\"id\":");
      first_dish = false;
      ozni_buf_putu(b, task_node(s, o, r)->number);
      ozni_buf_puts(b, ",\"serveWithin\":");
      put_json_rat(b, pi->limit);
      ozni_buf_puts(b, ",\"wave\":");
      ozni_buf_putu(b, node->wave);
      ozni_buf_puts(b, ",\"ready\":");
      ozni_buf_putu(b, task_node(s, o, r)->number);
      ozni_rat late;
      bool missed = node->wave >= 1 && node->wave <= o->nwaves &&
                    ozni_rat_sub(o->serves[node->wave - 1], p->tasks[r].end_hi, &late) == OZNI_OK &&
                    ozni_rat_cmp(late, pi->limit) > 0;
      ozni_buf_puts(b, missed ? ",\"missed\":true}" : ",\"missed\":false}");
    }
  }
  ozni_buf_puts(b, "],\"resources\":[");
  for (ozni_index u = 0; u < ozni_table_count(o->units); u++) {
    const sched_unit *su = unit_at(o, u);
    ozni_buf_puts(b, u == 0 ? "{\"id\":" : ",{\"id\":");
    put_json_str(b, S(s, su->label));
    ozni_buf_puts(b, ",\"kind\":");
    put_json_str(b, S(s, nd(s, su->kfile, su->knode)->text));
    const ozni_sched_unit *ui = &p->unit_info[u];
    bool fixture = ui->category == OZNI_UNIT_PLACE && ozni_rat_cmp(ui->clean_hi, ozni_rat_int(0)) == 0;
    ozni_buf_puts(b, ",\"capacity\":1,\"category\":\"");
    ozni_buf_puts(b, fixture ? "fixture" : categories[ui->category]);
    ozni_buf_puts(b, "\"}");
  }
  ozni_buf_puts(b, "],\"tasks\":[");
  for (uint32_t i = 0; i < p->ntasks; i++) {
    const ozni_sched_task *t = &p->tasks[i];
    const ozni_ir_node *node = task_node(s, o, i);
    const ozni_sched_alt *alt = &p->alts[t->first_alt + t->chosen];
    ozni_buf_puts(b, i == 0 ? "{\"id\":" : ",{\"id\":");
    ozni_buf_putu(b, node->number);
    ozni_buf_puts(b, node->kind == OZNI_IR_PLATE ? ",\"kind\":\"plate\",\"op\":" : ",\"kind\":\"op\",\"op\":");
    put_json_str(b, S(s, node->label));
    ozni_buf_puts(b, ",\"deps\":[");
    for (uint32_t d = 0; d < t->ndeps; d++) {
      ozni_buf_puts(b, d == 0 ? "" : ",");
      ozni_buf_putu(b, task_node(s, o, p->deps[t->first_dep + d])->number);
    }
    ozni_buf_puts(b, "],\"start\":");
    put_json_rat(b, t->start);
    ozni_buf_puts(b, ",\"endHi\":");
    put_json_rat(b, t->end_hi);
    ozni_buf_puts(b, ",\"endLo\":");
    put_json_rat(b, t->end_lo);
    ozni_buf_puts(b, ",\"cook\":");
    if (t->cook != 0) {
      ozni_buf_putu(b, t->cook);
    } else {
      ozni_buf_puts(b, "null");
    }
    ozni_buf_puts(b, ",\"uses\":[");
    bool needs = false;
    for (uint32_t g = 0; g < alt->ngroups; g++) {
      ozni_buf_puts(b, g == 0 ? "" : ",");
      put_json_str(b, S(s, unit_at(o, p->groups[alt->first_group + g].pick)->label));
      needs = needs || p->groups[alt->first_group + g].heated;
    }
    for (uint32_t g = 0, n = 0; needs && g < alt->ngroups; g++) {
      const ozni_sched_group *grp = &p->groups[alt->first_group + g];
      if (!grp->heated) {
        continue;
      }
      ozni_buf_puts(b, n++ == 0 ? "],\"needs\":[{\"resource\":" : ",{\"resource\":");
      put_json_str(b, S(s, unit_at(o, grp->pick)->label));
      if (grp->level != 0) {
        ozni_buf_puts(b, ",\"level\":");
        put_json_str(b, S(s, grp->level));
      } else {
        ozni_buf_puts(b, ",\"temp\":");
        put_json_rat(b, grp->temp);
      }
      ozni_buf_puts(b, "}");
    }
    ozni_buf_puts(b, "],\"leaves\":[");
    for (uint32_t m = 0; m < alt->nmarks; m++) {
      const ozni_sched_mark *mk = &p->marks[alt->first_mark + m];
      ozni_buf_puts(b, m == 0 ? "{\"resource\":" : ",{\"resource\":");
      put_json_str(b, S(s, unit_at(o, p->groups[alt->first_group + mk->group].pick)->label));
      ozni_buf_puts(b, ",\"dirt\":");
      put_json_str(b, dirt_text(s, o, mk->dirt));
      ozni_buf_puts(b, ",\"food\":");
      if (mk->food != 0) {
        put_json_str(b, S(s, mk->food));
      } else {
        ozni_buf_puts(b, "null");
      }
      ozni_buf_puts(b, "}");
    }
    ozni_buf_puts(b, "],\"food\":");
    if (t->food != 0) {
      put_json_str(b, S(s, t->food));
    } else {
      ozni_buf_puts(b, "null");
    }
    ozni_buf_puts(b, ",\"targets\":[");
    bool first = true;
    for (ozni_index k = 0; k < ozni_table_count(o->targets); k++) {
      if ((t->targets >> k & 1) != 0) {
        ozni_buf_puts(b, first ? "" : ",");
        put_json_str(b, S(s, *(const ozni_index *)ozni_table_get(o->targets, k)));
        first = false;
      }
    }
    ozni_buf_puts(b, "]");
    for (uint32_t g = 0; g < alt->ngroups; g++) {
      const ozni_sched_group *grp = &p->groups[alt->first_group + g];
      if (grp->cont_after && grp->partner != 0 && grp->partner <= p->ntasks) {
        ozni_buf_puts(b, ",\"continues\":");
        ozni_buf_putu(b, task_node(s, o, grp->partner - 1)->number);
        break;
      }
    }
    ozni_buf_puts(b, alt->hands ? ",\"unattended\":false,\"wave\":" : ",\"unattended\":true,\"wave\":");
    if (node->kind == OZNI_IR_PLATE && node->wave != 0) {
      ozni_buf_putu(b, node->wave);
    } else {
      ozni_buf_puts(b, "null");
    }
    ozni_buf_puts(b, "}");
  }
  for (uint32_t k = 0; k < p->nextras; k++) {
    const ozni_sched_extra *e = &p->extras[k];
    ozni_buf_puts(b, p->ntasks + k == 0 ? "{\"id\":" : ",{\"id\":");
    ozni_buf_putu(b, o->last_number + 1 + k);
    ozni_buf_puts(b, ",\"kind\":\"");
    ozni_buf_puts(b, extra_word(e->kind));
    ozni_buf_puts(b, "\",\"op\":\"");
    ozni_buf_puts(b, extra_word(e->kind));
    ozni_buf_puts(b, "\",\"deps\":[],\"start\":");
    put_json_rat(b, e->start);
    ozni_buf_puts(b, ",\"endHi\":");
    put_json_rat(b, e->end_hi);
    ozni_buf_puts(b, ",\"endLo\":");
    put_json_rat(b, e->end_lo);
    ozni_buf_puts(b, ",\"cook\":");
    if (e->cook != 0) {
      ozni_buf_putu(b, e->cook);
    } else {
      ozni_buf_puts(b, "null");
    }
    ozni_buf_puts(b, ",\"uses\":[");
    if (e->sink != UINT32_MAX) {
      put_json_str(b, S(s, unit_at(o, e->sink)->label));
      ozni_buf_puts(b, ",");
    }
    put_json_str(b, S(s, unit_at(o, e->unit)->label));
    if (e->kind == OZNI_EXTRA_PREHEAT && e->burner != UINT32_MAX) {
      ozni_buf_puts(b, ",");
      put_json_str(b, S(s, unit_at(o, e->burner)->label));
    }
    for (uint32_t q = 0; e->kind == OZNI_EXTRA_RUN && q < e->ntools; q++) {
      ozni_buf_puts(b, ",");
      put_json_str(b, S(s, unit_at(o, p->tools[e->first_tool + q])->label));
    }
    ozni_buf_puts(b, "],\"leaves\":[],\"food\":null,\"targets\":[]");
    if (e->kind == OZNI_EXTRA_RUN) {
      ozni_buf_puts(b, ",\"cleans\":[");
      for (uint32_t q = 0; q < e->ntools; q++) {
        ozni_buf_puts(b, q == 0 ? "{\"resource\":" : ",{\"resource\":");
        put_json_str(b, S(s, unit_at(o, p->tools[e->first_tool + q])->label));
        ozni_buf_puts(b, ",\"level\":\"");
        ozni_buf_puts(b, clean_word(OZNI_CLEAN_WASH));
        ozni_buf_puts(b, "\"}");
      }
      ozni_buf_puts(b, "]");
    } else if (e->kind == OZNI_EXTRA_PREHEAT) {
      ozni_buf_puts(b, ",\"heats\":{\"resource\":");
      put_json_str(b, S(s, unit_at(o, e->unit)->label));
      if (e->heat_level != 0) {
        ozni_buf_puts(b, ",\"level\":");
        put_json_str(b, S(s, e->heat_level));
      } else {
        ozni_buf_puts(b, ",\"temp\":");
        put_json_rat(b, e->temp);
      }
      ozni_buf_puts(b, "}");
    } else if (e->kind != OZNI_EXTRA_SOAK) {
      ozni_buf_puts(b, ",\"cleans\":{\"resource\":");
      put_json_str(b, S(s, unit_at(o, e->unit)->label));
      ozni_buf_puts(b, ",\"level\":\"");
      ozni_buf_puts(b, e->kind == OZNI_EXTRA_WIPE ? LANG(wipe) : clean_word(e->level));
      ozni_buf_puts(b, "\"}");
    }
    ozni_buf_puts(b, e->cook != 0 ? ",\"unattended\":false,\"wave\":null}" : ",\"unattended\":true,\"wave\":null}");
  }
  ozni_buf_puts(b, "],\"holds\":[");
  for (uint32_t h = 0; h < o->nholds; h++) {
    const sched_hold *hd = &o->holds[h];
    ozni_buf_puts(b, h == 0 ? "{\"start\":" : ",{\"start\":");
    put_json_rat(b, hd->start);
    ozni_buf_puts(b, ",\"end\":");
    put_json_rat(b, hd->end);
    ozni_buf_puts(b, ",\"item\":");
    ozni_str item = src_text(s, hd->file, nd(s, hd->file, hd->item));
    ozni_buf_json(b, item.p, item.len);
    ozni_buf_puts(b, ",\"node\":");
    if (hd->irn != 0) {
      ozni_buf_putu(b, ((const ozni_ir_node *)ozni_table_get(s->ir.nodes, hd->irn - 1))->number);
    } else {
      ozni_buf_puts(b, "null");
    }
    ozni_buf_puts(b, ",\"resource\":");
    put_json_str(b, S(s, unit_at(o, hd->unit)->label));
    ozni_buf_puts(b, "}");
  }
  ozni_buf_puts(b, "]");
  bool any = false;
  for (ozni_index k = 0; k < ozni_table_count(s->use_limits); k++) {
    const use_limit *lim = ozni_table_get(s->use_limits, k);
    for (uint32_t i = 0; i < p->ntasks; i++) {
      uint32_t r;
      ozni_rat wait;
      if (!use_wait(s, o, lim, i, &r, &wait)) {
        continue;
      }
      ozni_buf_puts(b, any ? ",{\"producer\":" : ",\"limits\":[{\"producer\":");
      any = true;
      ozni_buf_putu(b, task_node(s, o, r)->number);
      ozni_buf_puts(b, ",\"consumer\":");
      ozni_buf_putu(b, task_node(s, o, i)->number);
      ozni_buf_puts(b, ",\"within\":");
      put_json_rat(b, lim->limit);
      ozni_buf_puts(b, ozni_rat_cmp(wait, lim->limit) > 0 ? ",\"missed\":true}" : ",\"missed\":false}");
    }
  }
  ozni_buf_puts(b, any ? "]}\n" : "}\n");
}

static ozni_index calibration_for(sema *s, const ozni_ir_req *req) {
  const ozni_node *rn = nd(s, req->file, req->type);
  if (!str_is(S(s, rn->text), LANG(HeatSource))) {
    return 0;
  }
  ozni_index section = child_section(s, s->kfile, s->knode, "calibration");
  for (ozni_index ta = rn->first; section != 0 && ta != 0; ta = nd(s, req->file, ta)->next) {
    ozni_index alt = nd(s, req->file, ta)->kind == OZNI_N_TypeArgs ? nd(s, req->file, ta)->first : 0;
    for (ozni_index a = alt != 0 ? nd(s, req->file, alt)->first : 0; a != 0; a = nd(s, req->file, a)->next) {
      for (ozni_index f = nd(s, s->kfile, section)->first; f != 0; f = nd(s, s->kfile, f)->next) {
        if (nd(s, s->kfile, f)->kind == OZNI_N_Field && nd(s, s->kfile, f)->text == nd(s, req->file, a)->text) {
          return nd(s, s->kfile, f)->first;
        }
      }
    }
  }
  return 0;
}

static void put_count(char *buf, size_t *len, uint32_t x) {
  char rev[16];
  size_t n = 0;
  do {
    rev[n++] = (char)('0' + x % 10);
    x /= 10;
  } while (x != 0);
  *len = 0;
  while (n > 0) {
    buf[(*len)++] = rev[--n];
  }
}

static void schedule_text(sema *s, const sched_out *o, ozni_index name, ozni_buf *b) {
  const ozni_sched *p = &o->plan;
  ozni_str nm = S(s, name);
  ozni_buf_puts(b, "schedule ");
  ozni_buf_put(b, nm.p, nm.len);
  ozni_buf_puts(b, " level=");
  ozni_buf_putu(b, (uint64_t)s->level);
  if (s->level >= 1) {
    ozni_buf_puts(b, " cooks=");
    ozni_buf_putu(b, o->cooks);
  }
  ozni_buf_puts(b, "\n");
  uint32_t total = p->ntasks + p->nextras + o->nholds;
  uint32_t *order = ozni_arena_alloc(s->c->arena, (total + 1) * sizeof *order);
  bool *stained = ozni_arena_alloc(s->c->arena, (ozni_table_count(o->units) + 1) * sizeof *stained);
  if (order == nullptr || stained == nullptr) {
    s->c->oom = true;
    return;
  }
  for (ozni_index u = 0; u < ozni_table_count(o->units); u++) {
    stained[u] = false;
  }
  ozni_rat end = ozni_rat_int(0);
  uint32_t nt = p->ntasks, nx = p->ntasks + p->nextras;
  for (uint32_t i = 0; i < total; i++) {
    ozni_rat si = i < nt ? p->tasks[i].start : i < nx ? p->extras[i - nt].start : o->holds[i - nx].start;
    ozni_rat ei = i < nt ? p->tasks[i].end_hi : i < nx ? p->extras[i - nt].end_hi : o->holds[i - nx].end;
    uint32_t ci = i < nt ? 0 : i < nx ? 1 : 2;
    uint32_t j = i;
    while (j > 0) {
      uint32_t a = order[j - 1];
      ozni_rat sa = a < nt ? p->tasks[a].start : a < nx ? p->extras[a - nt].start : o->holds[a - nx].start;
      uint32_t ca = a < nt ? 0 : a < nx ? 1 : 2;
      int r = ozni_rat_cmp(sa, si);
      bool before = r < 0 || (r == 0 && ca < ci) ||
                    (r == 0 && ca == 0 && ci == 0 && p->tasks[a].order < p->tasks[i].order) ||
                    (r == 0 && ca == ci && ca != 0 && a < i);
      if (before) {
        break;
      }
      order[j] = a;
      j--;
    }
    order[j] = i;
    end = i == 0 || ozni_rat_cmp(ei, end) > 0 ? ei : end;
  }
  ozni_table *seen = ozni_table_new(s->c->arena, sizeof(ozni_index));
  if (seen == nullptr) {
    s->c->oom = true;
    return;
  }
  for (uint32_t k = 0; k < total; k++) {
    uint32_t i = order[k];
    if (i < nt && o->merged[i] != UINT32_MAX) {
      continue;
    }
    ozni_buf_puts(b, "  ");
    if (i >= nx) {
      const sched_hold *h = &o->holds[i - nx];
      put_rat(b, h->start);
      ozni_buf_puts(b, "..");
      put_rat(b, h->end);
      ozni_buf_puts(b, " hold ");
      ozni_str it = src_text(s, h->file, nd(s, h->file, h->item)), ul = S(s, unit_at(o, h->unit)->label);
      ozni_buf_put(b, it.p, it.len);
      ozni_buf_puts(b, " [");
      ozni_buf_put(b, ul.p, ul.len);
      ozni_buf_puts(b, "]\n");
      continue;
    }
    if (i >= p->ntasks) {
      const ozni_sched_extra *e = &p->extras[i - p->ntasks];
      put_rat(b, e->start);
      ozni_buf_puts(b, "..");
      put_rat(b, e->end_hi);
      ozni_buf_puts(b, " (");
      put_rat(b, e->end_lo);
      ozni_buf_puts(b, ") ");
      ozni_buf_puts(b, extra_word(e->kind));
      ozni_buf_puts(b, " ");
      ozni_str ul = S(s, unit_at(o, e->unit)->label), dt = dirt_text(s, o, e->dirt);
      ozni_buf_put(b, ul.p, ul.len);
      if (e->kind == OZNI_EXTRA_PREHEAT && e->heat_level != 0) {
        ozni_str lv = S(s, e->heat_level);
        ozni_buf_puts(b, " to ");
        ozni_buf_put(b, lv.p, lv.len);
      } else if (e->kind == OZNI_EXTRA_PREHEAT) {
        ozni_buf_puts(b, " to ");
        put_temp(s, b, e->temp);
      } else {
        ozni_buf_puts(b, " after ");
        ozni_buf_put(b, dt.p, dt.len);
      }
      if (e->cook != 0) {
        ozni_buf_puts(b, " by cook");
        ozni_buf_putu(b, e->cook);
      } else {
        ozni_buf_puts(b, " unattended");
      }
      ozni_buf_puts(b, " [");
      if (e->sink != UINT32_MAX) {
        ozni_str sl = S(s, unit_at(o, e->sink)->label);
        ozni_buf_put(b, sl.p, sl.len);
        ozni_buf_puts(b, ", ");
      }
      ozni_buf_put(b, ul.p, ul.len);
      if (e->kind == OZNI_EXTRA_PREHEAT && e->burner != UINT32_MAX) {
        ozni_str bl = S(s, unit_at(o, e->burner)->label);
        ozni_buf_puts(b, ", ");
        ozni_buf_put(b, bl.p, bl.len);
      }
      for (uint32_t q = 0; e->kind == OZNI_EXTRA_RUN && q < e->ntools; q++) {
        ozni_str tl = S(s, unit_at(o, p->tools[e->first_tool + q])->label);
        ozni_buf_puts(b, ", ");
        ozni_buf_put(b, tl.p, tl.len);
      }
      ozni_buf_puts(b, "]\n");
      if (e->task != UINT32_MAX && e->kind != OZNI_EXTRA_SOAK && e->kind != OZNI_EXTRA_WIPE &&
          e->kind != OZNI_EXTRA_PREHEAT) {
        const ozni_ir_node *served = task_node(s, o, e->task);
        ozni_str args[2] = {ul, dt};
        if (served->src != 0) {
          diag_node(s, OZNI_D_SCH_washInserted, served->file, nd(s, served->file, served->src), args, 2);
        }
      }
      continue;
    }
    const ozni_sched_task *t = &p->tasks[i];
    const ozni_ir_node *node = task_node(s, o, i);
    ozni_str label = S(s, node->label);
    put_rat(b, t->start);
    ozni_buf_puts(b, "..");
    put_rat(b, t->end_hi);
    ozni_buf_puts(b, " (");
    put_rat(b, t->end_lo);
    ozni_buf_puts(b, ") %");
    ozni_buf_putu(b, node->number);
    for (uint32_t m = 0; m < nt; m++) {
      if (o->merged[m] == i) {
        ozni_buf_puts(b, "+%");
        ozni_buf_putu(b, task_node(s, o, m)->number);
      }
    }
    ozni_buf_puts(b, node->kind == OZNI_IR_PLATE ? " plate " : " ");
    ozni_buf_put(b, label.p, label.len);
    const ozni_sched_alt *alt = &p->alts[t->first_alt + t->chosen];
    uint32_t vindex = *(const uint32_t *)ozni_table_get(o->alt_variant, t->first_alt + t->chosen);
    const ozni_ir_variant *var =
        vindex != UINT32_MAX ? ozni_table_get(s->ir.variants, node->first_variant + vindex) : nullptr;
    if (var != nullptr) {
      ozni_str vn = S(s, var->name);
      ozni_buf_puts(b, "/");
      ozni_buf_put(b, vn.p, vn.len);
      if (vindex != 0 && node->src != 0) {
        const ozni_ir_variant *first = ozni_table_get(s->ir.variants, node->first_variant);
        bool first_usable = *(const uint32_t *)ozni_table_get(o->alt_variant, t->first_alt) == 0;
        const char *why = first_usable ? "earlier" : "unavailable";
        ozni_str args[4] = {label, vn, S(s, first->name), {why, (uint32_t)strlen(why)}};
        diag_node(s, OZNI_D_SCH_variantChosen, node->file, nd(s, node->file, node->src), args, 4);
      }
    }
    if (s->level >= 1) {
      if (t->cook != 0) {
        ozni_buf_puts(b, " by cook");
        ozni_buf_putu(b, t->cook);
      } else {
        ozni_buf_puts(b, " unattended");
      }
    }
    for (uint32_t g = 0; g < alt->ngroups; g++) {
      ozni_str ul = S(s, unit_at(o, p->groups[alt->first_group + g].pick)->label);
      ozni_buf_puts(b, g == 0 ? " [" : ", ");
      ozni_buf_put(b, ul.p, ul.len);
    }
    ozni_buf_puts(b, alt->ngroups > 0 ? "]\n" : "\n");
    for (uint32_t m = 0; m < alt->nmarks && node->src != 0; m++) {
      const ozni_sched_mark *mk = &p->marks[alt->first_mark + m];
      uint32_t unit = p->groups[alt->first_group + mk->group].pick;
      if (((const sched_dirt *)ozni_table_get(o->dirts, mk->dirt))->stain && !stained[unit]) {
        stained[unit] = true;
        ozni_str args[2] = {S(s, unit_at(o, unit)->label), dirt_text(s, o, mk->dirt)};
        diag_node(s, OZNI_D_SCH_stainLeft, node->file, nd(s, node->file, node->src), args, 2);
      }
    }
    ozni_index what = node->kind == OZNI_IR_PLATE ? named(s, LANG(plate)) : node->label;
    if (s->entry_dish && (node->provisional || (var != nullptr && var->provisional))) {
      bool dup = false;
      for (ozni_index q = 0; q < ozni_table_count(seen); q++) {
        dup = dup || *(const ozni_index *)ozni_table_get(seen, q) == what;
      }
      if (!dup && node->src != 0) {
        ozni_str arg = S(s, what);
        diag_node(s, OZNI_D_ASM_provisionalValue, node->file, nd(s, node->file, node->src), &arg, 1);
      }
      if (!dup && !ozni_table_push(seen, &what, nullptr)) {
        s->c->oom = true;
      }
    }
  }
  for (uint32_t w = 0; w < o->nwaves; w++) {
    ozni_str wn = S(s, o->wave_names[w]);
    ozni_buf_puts(b, "  serve ");
    ozni_buf_put(b, wn.p, wn.len);
    ozni_buf_puts(b, " at ");
    put_rat(b, o->serves[w]);
    ozni_buf_puts(b, "\n");
  }
  ozni_buf_puts(b, "  total ");
  put_rat(b, end);
  ozni_buf_puts(b, "\n");
}

enum { PREFER_FEWER_WASHES, PREFER_LESS_WAITING, PREFER_FEWER_TOOLS, PREFER_STEADY_PACE, PREFER_COUNT };

static_assert((int)OZNI_LANG_N_Preference == PREFER_COUNT && PREFER_FEWER_WASHES == 0 &&
              LANG_INDEX(Preference, fewerWashes, lessWaiting) == PREFER_LESS_WAITING &&
              LANG_INDEX(Preference, fewerWashes, fewerTools) == PREFER_FEWER_TOOLS &&
              LANG_INDEX(Preference, fewerWashes, steadyPace) == PREFER_STEADY_PACE);

typedef struct sched_score {
  bool feasible;
  ozni_rat total;
  ozni_rat metric[PREFER_COUNT];
  uint8_t order[PREFER_COUNT];
  uint32_t norder;
} sched_score;

static ozni_rat sched_total(const ozni_sched *p) {
  ozni_rat end = ozni_rat_int(0);
  for (uint32_t i = 0; i < p->ntasks; i++) {
    end = later_rat(end, p->tasks[i].end_hi);
  }
  for (uint32_t k = 0; k < p->nextras; k++) {
    end = later_rat(end, p->extras[k].end_hi);
  }
  return end;
}

static ozni_rat sched_start(const ozni_sched *p) {
  ozni_rat start = p->ntasks > 0 ? p->tasks[0].start : ozni_rat_int(0);
  for (uint32_t i = 0; i < p->ntasks; i++) {
    start = ozni_rat_cmp(p->tasks[i].start, start) < 0 ? p->tasks[i].start : start;
  }
  for (uint32_t k = 0; k < p->nextras; k++) {
    start = ozni_rat_cmp(p->extras[k].start, start) < 0 ? p->extras[k].start : start;
  }
  return start;
}

static ozni_rat busy_overlap(sema *s, const ozni_sched *p, uint32_t cook, bool waiting) {
  uint32_t n = p->ntasks + p->nextras;
  ozni_rat *pts = ozni_arena_alloc(s->c->arena, (2 * n + 1) * sizeof *pts);
  ozni_rat sum = ozni_rat_int(0);
  if (pts == nullptr) {
    s->c->oom = true;
    return sum;
  }
  uint32_t np = 0;
  for (uint32_t i = 0; i < n; i++) {
    bool task = i < p->ntasks;
    uint32_t c = task ? p->tasks[i].cook : p->extras[i - p->ntasks].cook;
    if (waiting && c != cook) {
      continue;
    }
    pts[np++] = task ? p->tasks[i].start : p->extras[i - p->ntasks].start;
    pts[np++] = task ? p->tasks[i].end_hi : p->extras[i - p->ntasks].end_hi;
  }
  for (uint32_t i = 1; i < np; i++) {
    for (uint32_t j = i; j > 0 && ozni_rat_cmp(pts[j - 1], pts[j]) > 0; j--) {
      ozni_rat x = pts[j - 1];
      pts[j - 1] = pts[j];
      pts[j] = x;
    }
  }
  for (uint32_t k = 0; k + 1 < np; k++) {
    ozni_rat mid, len;
    if (ozni_rat_add(pts[k], pts[k + 1], &mid) != OZNI_OK || ozni_rat_cmp(pts[k], pts[k + 1]) == 0) {
      continue;
    }
    uint32_t active = 0;
    for (uint32_t i = 0; i < n; i++) {
      bool task = i < p->ntasks;
      uint32_t c = task ? p->tasks[i].cook : p->extras[i - p->ntasks].cook;
      ozni_rat a = task ? p->tasks[i].start : p->extras[i - p->ntasks].start;
      ozni_rat b = task ? p->tasks[i].end_hi : p->extras[i - p->ntasks].end_hi;
      ozni_rat a2, b2;
      if ((waiting && c != cook) || ozni_rat_add(a, a, &a2) != OZNI_OK || ozni_rat_add(b, b, &b2) != OZNI_OK) {
        continue;
      }
      active += ozni_rat_cmp(a2, mid) < 0 && ozni_rat_cmp(mid, b2) < 0 ? 1 : 0;
    }
    if ((waiting ? active == 0 : active >= 2) && ozni_rat_sub(pts[k + 1], pts[k], &len) == OZNI_OK &&
        ozni_rat_add(sum, len, &len) == OZNI_OK) {
      sum = len;
    }
  }
  return sum;
}

static sched_score score_schedule(sema *s, const sched_out *o, const ozni_table *units, const ozni_rat *serves,
                                  uint32_t nwaves, bool enforce) {
  const ozni_sched *p = &o->plan;
  sched_score sc = {.feasible = true, .total = sched_total(p)};
  if (p->backward) {
    ozni_rat start = sched_start(p);
    if (ozni_rat_sub(ozni_rat_int(0), start, &sc.total) != OZNI_OK) {
      sc.total = ozni_rat_int(0);
    }
  }
  for (uint32_t i = 0; i < p->ntasks; i++) {
    const ozni_ir_node *node = task_node(s, o, i);
    const plate_info *pi = node->kind == OZNI_IR_PLATE ? plate_info_for(s, s->ir_base + o->node_of[i] + 1) : nullptr;
    bool limited = pi != nullptr && (pi->timing == TIMING_WITHIN ||
                                     (pi->timing == TIMING_WARM && ozni_rat_cmp(pi->limit, ozni_rat_int(0)) > 0));
    for (uint32_t j = 0; limited && node->wave >= 1 && node->wave <= nwaves && j < node->ninputs; j++) {
      ozni_index src = ((const ozni_ir_input *)ozni_table_get(s->ir.inputs, node->first_input + j))->node;
      uint32_t r = src > s->ir_base ? o->task_of[src - 1 - s->ir_base] : UINT32_MAX;
      ozni_rat wait;
      if (r != UINT32_MAX && ozni_rat_sub(serves[node->wave - 1], p->tasks[r].end_hi, &wait) == OZNI_OK &&
          ozni_rat_cmp(wait, pi->limit) > 0) {
        sc.feasible = false;
      }
    }
  }
  for (ozni_index k = 0; k < ozni_table_count(s->use_limits); k++) {
    const use_limit *lim = ozni_table_get(s->use_limits, k);
    for (uint32_t i = 0; i < p->ntasks; i++) {
      uint32_t r;
      ozni_rat wait;
      if (use_wait(s, o, lim, i, &r, &wait) && ozni_rat_cmp(wait, lim->limit) > 0) {
        sc.feasible = false;
      }
    }
  }
  (void)enforce;
  ozni_index pf = s->ofile;
  ozni_index prefer = s->onode != 0 ? options_value(s, intern(s, "prefer", 6), &pf) : 0;
  for (ozni_index v = prefer != 0 && nd(s, pf, prefer)->kind == OZNI_N_List ? nd(s, pf, prefer)->first : 0;
       v != 0 && sc.norder < PREFER_COUNT; v = nd(s, pf, v)->next) {
    for (uint8_t k = 0; k < PREFER_COUNT; k++) {
      if (str_is(S(s, nd(s, pf, v)->text), LANG_NTH(Preference, fewerWashes, k))) {
        sc.order[sc.norder++] = k;
      }
    }
  }
  uint32_t washes = 0, tools = 0;
  for (uint32_t k = 0; k < p->nextras; k++) {
    washes += p->extras[k].task != UINT32_MAX && p->extras[k].kind != OZNI_EXTRA_WIPE &&
                      p->extras[k].kind != OZNI_EXTRA_PREHEAT
                  ? 1
                  : 0;
  }
  sc.metric[PREFER_FEWER_WASHES] = ozni_rat_int(washes);
  ozni_rat idle = ozni_rat_int(0);
  for (uint32_t c = 1; c <= p->cooks; c++) {
    bool any = false;
    ozni_rat first = ozni_rat_int(0), last = ozni_rat_int(0);
    for (uint32_t i = 0; i < p->ntasks + p->nextras; i++) {
      bool task = i < p->ntasks;
      if ((task ? p->tasks[i].cook : p->extras[i - p->ntasks].cook) != c) {
        continue;
      }
      ozni_rat a = task ? p->tasks[i].start : p->extras[i - p->ntasks].start;
      ozni_rat b = task ? p->tasks[i].end_hi : p->extras[i - p->ntasks].end_hi;
      first = !any || ozni_rat_cmp(a, first) < 0 ? a : first;
      last = !any || ozni_rat_cmp(b, last) > 0 ? b : last;
      any = true;
    }
    ozni_rat gap = busy_overlap(s, p, c, true), sum;
    if (any && ozni_rat_cmp(first, last) < 0 && ozni_rat_add(idle, gap, &sum) == OZNI_OK) {
      idle = sum;
    }
  }
  sc.metric[PREFER_LESS_WAITING] = idle;
  for (ozni_index u = 0; u < ozni_table_count(units); u++) {
    bool used = false;
    for (uint32_t i = 0; i < p->ntasks && !used && p->unit_info != nullptr; i++) {
      const ozni_sched_alt *alt = &p->alts[p->tasks[i].first_alt + p->tasks[i].chosen];
      for (uint32_t g = 0; g < alt->ngroups; g++) {
        used = used || p->groups[alt->first_group + g].pick == u;
      }
    }
    tools += used && p->unit_info[u].category == OZNI_UNIT_TOOL ? 1 : 0;
  }
  sc.metric[PREFER_FEWER_TOOLS] = ozni_rat_int(tools);
  sc.metric[PREFER_STEADY_PACE] = busy_overlap(s, p, 0, false);
  return sc;
}

static bool better_score(const sched_score *a, const sched_score *b) {
  if (a->feasible != b->feasible) {
    return a->feasible;
  }
  int r = ozni_rat_cmp(a->total, b->total);
  if (r != 0) {
    return r < 0;
  }
  for (uint32_t k = 0; k < a->norder; k++) {
    int m = ozni_rat_cmp(a->metric[a->order[k]], b->metric[a->order[k]]);
    if (m != 0) {
      return m < 0;
    }
  }
  return false;
}

static ozni_index root_label(const sema *s, ozni_index irn) {
  for (uint32_t guard = 0; irn != 0 && guard < 1000; guard++) {
    const ozni_ir_node *node = ozni_table_get(s->ir.nodes, irn - 1);
    if ((node->kind != OZNI_IR_OP && node->kind != OZNI_IR_CHOOSE) || node->ninputs == 0) {
      return node->label;
    }
    irn = ((const ozni_ir_input *)ozni_table_get(s->ir.inputs, node->first_input))->node;
  }
  return 0;
}

static void steps_json(sema *s, const sched_out *o, ozni_index name) {
  const ozni_sched *p = &o->plan;
  ozni_buf *b = s->c->steps_json;
  uint32_t nt = p->ntasks, nx = nt + p->nextras, total = nx + o->nholds;
  uint32_t *order = ozni_arena_alloc(s->c->arena, (total + 1) * sizeof *order);
  if (order == nullptr) {
    s->c->oom = true;
    return;
  }
  for (uint32_t i = 0; i < total; i++) {
    ozni_rat si = i < nt ? p->tasks[i].start : i < nx ? p->extras[i - nt].start : o->holds[i - nx].start;
    uint32_t ci = i < nt ? 0 : i < nx ? 1 : 2, j = i;
    while (j > 0) {
      uint32_t a = order[j - 1];
      ozni_rat sa = a < nt ? p->tasks[a].start : a < nx ? p->extras[a - nt].start : o->holds[a - nx].start;
      uint32_t ca = a < nt ? 0 : a < nx ? 1 : 2;
      int r = ozni_rat_cmp(sa, si);
      if (r < 0 || (r == 0 && ca < ci) || (r == 0 && ca == 0 && ci == 0 && p->tasks[a].order < p->tasks[i].order) ||
          (r == 0 && ca == ci && ca != 0 && a < i)) {
        break;
      }
      order[j] = a;
      j--;
    }
    order[j] = i;
  }
  ozni_str nm = S(s, name);
  ozni_buf_puts(b, b->len > 0 ? ",{\"name\":" : "{\"name\":");
  ozni_buf_json(b, nm.p, nm.len);
  ozni_buf_puts(b, ",\"steps\":[");
  bool first = true;
  for (uint32_t k = 0; k < total; k++) {
    uint32_t i = order[k];
    if (i < nt && o->merged[i] != UINT32_MAX) {
      continue;
    }
    ozni_buf_puts(b, first ? "{\"start\":" : ",{\"start\":");
    first = false;
    if (i < nt) {
      const ozni_sched_task *t = &p->tasks[i];
      const ozni_ir_node *node = task_node(s, o, i);
      const ozni_sched_alt *alt = &p->alts[t->first_alt + t->chosen];
      put_json_rat(b, t->start);
      ozni_buf_puts(b, ",\"end\":");
      put_json_rat(b, t->end_hi);
      ozni_buf_puts(b, node->kind == OZNI_IR_PLATE ? ",\"kind\":\"plate\",\"action\":" : ",\"kind\":\"op\",\"action\":");
      ozni_str label = S(s, node->kind == OZNI_IR_PLATE ? named(s, LANG(plate)) : node->label);
      ozni_buf_json(b, label.p, label.len);
      const ir_meta *meta = nullptr;
      for (ozni_index m = 0; s->ir_meta != nullptr && m < ozni_table_count(s->ir_meta); m++) {
        const ir_meta *mm = ozni_table_get(s->ir_meta, m);
        meta = mm->irn == s->ir_base + o->node_of[i] + 1 ? mm : meta;
      }
      ozni_buf_puts(b, ",\"args\":[");
      for (uint32_t a = 0; meta != nullptr && a < meta->nargs; a++) {
        const ir_arg *arg = ozni_table_get(s->ir_args, meta->first_arg + a);
        ozni_str an = S(s, arg->name), av = S(s, arg->value);
        ozni_buf_puts(b, a == 0 ? "{\"name\":" : ",{\"name\":");
        ozni_buf_json(b, an.p, an.len);
        ozni_buf_puts(b, ",\"value\":");
        ozni_buf_json(b, av.p, av.len);
        ozni_buf_puts(b, "}");
      }
      ozni_buf_puts(b, "],\"foods\":[");
      for (uint32_t f = 0; f < node->ninputs; f++) {
        const ozni_ir_input *in = ozni_table_get(s->ir.inputs, node->first_input + f);
        ozni_str fl = S(s, root_label(s, in->node));
        ozni_buf_puts(b, f == 0 ? "" : ",");
        ozni_buf_json(b, fl.p, fl.len);
      }
      ozni_buf_puts(b, "],\"resources\":[");
      for (uint32_t g = 0; g < alt->ngroups; g++) {
        ozni_str ul = S(s, unit_at(o, p->groups[alt->first_group + g].pick)->label);
        ozni_buf_puts(b, g == 0 ? "" : ",");
        ozni_buf_json(b, ul.p, ul.len);
      }
      ozni_buf_puts(b, "],\"reason\":null,\"cook\":");
      if (t->cook != 0) {
        ozni_buf_putu(b, t->cook);
      } else {
        ozni_buf_puts(b, "null");
      }
    } else if (i < nx) {
      const ozni_sched_extra *e = &p->extras[i - nt];
      put_json_rat(b, e->start);
      ozni_buf_puts(b, ",\"end\":");
      put_json_rat(b, e->end_hi);
      ozni_buf_puts(b, ",\"kind\":\"");
      ozni_buf_puts(b, extra_word(e->kind));
      ozni_buf_puts(b, "\",\"action\":\"");
      ozni_buf_puts(b, extra_word(e->kind));
      if (e->kind == OZNI_EXTRA_PREHEAT) {
        ozni_buf tb = {.a = s->c->allocator};
        put_temp(s, &tb, e->temp);
        ozni_buf_puts(b, "\",\"args\":[{\"name\":\"temp\",\"value\":");
        ozni_buf_json(b, tb.p != nullptr ? tb.p : "", tb.len);
        ozni_buf_puts(b, "}],\"foods\":[],\"resources\":[");
        s->c->oom = s->c->oom || tb.failed;
        ozni_buf_discard(&tb);
      } else {
        ozni_buf_puts(b, "\",\"args\":[],\"foods\":[],\"resources\":[");
      }
      if (e->sink != UINT32_MAX) {
        ozni_str sl = S(s, unit_at(o, e->sink)->label);
        ozni_buf_json(b, sl.p, sl.len);
        ozni_buf_puts(b, ",");
      }
      ozni_str ul = S(s, unit_at(o, e->unit)->label);
      ozni_buf_json(b, ul.p, ul.len);
      for (uint32_t q = 0; e->kind == OZNI_EXTRA_RUN && q < e->ntools; q++) {
        ozni_str tl = S(s, unit_at(o, p->tools[e->first_tool + q])->label);
        ozni_buf_puts(b, ",");
        ozni_buf_json(b, tl.p, tl.len);
      }
      ozni_buf_puts(b, "],\"reason\":");
      ozni_str why = dirt_text(s, o, e->dirt);
      if (e->kind == OZNI_EXTRA_PREHEAT) {
        ozni_buf_puts(b, "null");
      } else {
        ozni_buf_json(b, why.p, why.len);
      }
      ozni_buf_puts(b, ",\"cook\":");
      if (e->cook != 0) {
        ozni_buf_putu(b, e->cook);
      } else {
        ozni_buf_puts(b, "null");
      }
    } else {
      const sched_hold *h = &o->holds[i - nx];
      put_json_rat(b, h->start);
      ozni_buf_puts(b, ",\"end\":");
      put_json_rat(b, h->end);
      ozni_buf_puts(b, ",\"kind\":\"hold\",\"action\":\"hold\",\"args\":[],\"foods\":[");
      ozni_str it = src_text(s, h->file, nd(s, h->file, h->item));
      ozni_buf_json(b, it.p, it.len);
      ozni_buf_puts(b, "],\"resources\":[");
      ozni_str ul = S(s, unit_at(o, h->unit)->label);
      ozni_buf_json(b, ul.p, ul.len);
      ozni_buf_puts(b, "],\"reason\":null,\"cook\":null");
    }
    ozni_buf_puts(b, "}");
  }
  ozni_buf_puts(b, "]}");
}

static bool hot_enough(sema *s, const sched_unit *su, const ozni_ir_req *req) {
  for (ozni_index k = 0; req->heated && req->level == 0 && k < ozni_table_count(s->kentries); k++) {
    const kentry *e = ozni_table_get(s->kentries, k);
    ozni_qty max;
    if (e->name == su->entry && entry_field(s, e, "maxTemp", &max) && ozni_rat_cmp(max.v.hi, req->temp) < 0) {
      return false;
    }
  }
  return true;
}

static void sched_fuel_diag(sema *s) {
  if (s->c->limit_hit || s->c->steps_used <= s->c->lim.steps || s->dish_node == 0) {
    return;
  }
  const ozni_node *dish = nd(s, s->dish_file, s->dish_node);
  uint32_t start, end;
  name_span(dish, S(s, dish->text), &start, &end);
  limit_diag_at(s, OZNI_D_MAC_fuelExhausted, s->dish_file, start, end, s->c->lim.steps);
}

static void schedule_dish(sema *s, ozni_index name) {
  uint32_t total = ozni_table_count(s->ir.nodes) - s->ir_base;
  for (uint32_t k = 0; k < total; k++) {
    if (((const ozni_ir_node *)ozni_table_get(s->ir.nodes, s->ir_base + k))->time_unknown) {
      return;
    }
  }
  ozni_sched_task *tasks = ozni_arena_alloc(s->c->arena, (total + 1) * sizeof *tasks);
  uint32_t *task_of = ozni_arena_alloc(s->c->arena, (total + 1) * sizeof *task_of);
  uint32_t *node_of = ozni_arena_alloc(s->c->arena, (total + 1) * sizeof *node_of);
  ozni_table *deps = ozni_table_new(s->c->arena, sizeof(uint32_t));
  ozni_table *groups = ozni_table_new(s->c->arena, sizeof(ozni_sched_group));
  ozni_table *lists = ozni_table_new(s->c->arena, sizeof(uint32_t));
  ozni_table *units = ozni_table_new(s->c->arena, sizeof(sched_unit));
  ozni_table *alts = ozni_table_new(s->c->arena, sizeof(ozni_sched_alt));
  ozni_table *alt_variant = ozni_table_new(s->c->arena, sizeof(uint32_t));
  ozni_table *marks = ozni_table_new(s->c->arena, sizeof(ozni_sched_mark));
  ozni_table *dirts = ozni_table_new(s->c->arena, sizeof(sched_dirt));
  ozni_table *cases = ozni_table_new(s->c->arena, sizeof(ozni_sched_case));
  ozni_table *targets = ozni_table_new(s->c->arena, sizeof(ozni_index));
  ozni_index *cut_keys = ozni_arena_alloc(s->c->arena, (total + 1) * sizeof *cut_keys);
  uint32_t *merged = ozni_arena_alloc(s->c->arena, (total + 1) * sizeof *merged);
  if (cut_keys == nullptr || merged == nullptr) {
    s->c->oom = true;
    return;
  }
  if (tasks == nullptr || task_of == nullptr || node_of == nullptr || deps == nullptr || groups == nullptr ||
      lists == nullptr || units == nullptr || alts == nullptr || alt_variant == nullptr || marks == nullptr ||
      dirts == nullptr || cases == nullptr || targets == nullptr) {
    s->c->oom = true;
    return;
  }
  for (ozni_index k = 0; s->level == 2 && k < ozni_table_count(s->kentries); k++) {
    const kentry *e = ozni_table_get(s->kentries, k);
    ozni_qty count, burners;
    uint32_t n = entry_field(s, e, "count", &count) && count.v.lo.den == 1 ? (uint32_t)count.v.lo.num : 1;
    if (entry_field(s, e, "burners", &burners) && burners.v.lo.den == 1) {
      n *= (uint32_t)burners.v.lo.num;
    }
    for (uint32_t u = 1; u <= n && u < 100; u++) {
      sched_unit su = {e->name, u, e->kfile, e->knode, unit_label(s, e->name, u)};
      if (!ozni_table_push(units, &su, nullptr)) {
        s->c->oom = true;
      }
    }
  }
  uint32_t cooks = 0;
  ozni_qty q;
  if (s->level >= 1) {
    ozni_index cf = s->ofile;
    ozni_index cv = s->onode != 0 ? options_value(s, intern(s, "cooks", 5), &cf) : 0;
    cooks = cv != 0 && value_qty(s, cf, cv, &q) && q.v.lo.den == 1 && q.v.lo.num > 0 ? (uint32_t)q.v.lo.num : 1;
  }
  uint32_t diners;
  ozni_index people = diners_list(s, &diners), cf = s->ofile;
  ozni_index cleanup = s->onode != 0 ? options_value(s, intern(s, "cleanup", 7), &cf) : 0;
  uint8_t cleanup_kind = OZNI_CLEANUP_NONE;
  for (uint8_t k = 0; cleanup != 0 && k < OZNI_LANG_N_Cleanup; k++) {
    cleanup_kind = str_is(S(s, nd(s, cf, cleanup)->text), LANG_NTH(Cleanup, none, k)) ? k : cleanup_kind;
  }
  uint32_t ntasks = 0, last_number = 0;
  for (uint32_t k = 0; k < total; k++) {
    const ozni_ir_node *node = ozni_table_get(s->ir.nodes, s->ir_base + k);
    task_of[k] = UINT32_MAX;
    last_number = node->number > last_number ? node->number : last_number;
    if (node->kind != OZNI_IR_OP && node->kind != OZNI_IR_CHOOSE && node->kind != OZNI_IR_PLATE) {
      continue;
    }
    const wnode *wn = wnode_for(s, s->ir_base + k + 1);
    ozni_sched_task *t = &tasks[ntasks];
    *t = (ozni_sched_task){.first_dep = ozni_table_count(deps),
                           .first_alt = ozni_table_count(alts),
                           .order = node->number,
                           .food = wn != nullptr ? wn->food : 0,
                           .cleanup = node->kind == OZNI_IR_OP && str_is(S(s, node->label), LANG(store))};
    uint32_t nvar = node->kind == OZNI_IR_CHOOSE ? node->nvariants : 1;
    bool any_usable = false;
    for (uint32_t pass = 0; pass < 2 && !any_usable; pass++) {
      for (uint32_t v = 0; v < nvar; v++) {
        const ozni_ir_variant *var = node->kind == OZNI_IR_CHOOSE
                                         ? ozni_table_get(s->ir.variants, node->first_variant + v)
                                         : nullptr;
        uint32_t first_req = var != nullptr ? var->first_req : node->first_req;
        uint32_t nreqs = var != nullptr ? var->nreqs : node->nreqs;
        bool usable = true;
        for (uint32_t r = 0; pass == 0 && var != nullptr && s->knode != 0 && r < nreqs && usable; r++) {
          const ozni_ir_req *req = ozni_table_get(s->ir.reqs, first_req + r);
          usable = str_is(S(s, req->text), LANG(hands)) || req_met(s, req->file, req->type, nullptr, nullptr, 0);
        }
        if (!usable) {
          continue;
        }
        any_usable = true;
        ozni_sched_alt alt = {.lo = var != nullptr ? var->time_lo : node->time_lo,
                              .hi = var != nullptr ? var->time_hi : node->time_hi,
                              .first_group = ozni_table_count(groups)};
        bool unattended = var != nullptr ? var->unattended : node->unattended;
        alt.hands = !unattended && until_marked(s, s->ir_base + k + 1);
        for (uint32_t r = 0; r < nreqs; r++) {
          const ozni_ir_req *req = ozni_table_get(s->ir.reqs, first_req + r);
          ozni_str text = S(s, req->text);
          if (str_is(text, LANG(hands))) {
            alt.hands = !unattended;
            continue;
          }
          ozni_index cal = s->knode != 0 ? calibration_for(s, req) : 0;
          ozni_qty factor;
          ozni_ival scaled;
          if (cal != 0 && value_qty(s, s->kfile, cal, &factor) &&
              ival_mul((ozni_ival){alt.lo, alt.hi}, factor.v, &scaled)) {
            alt.lo = scaled.lo;
            alt.hi = scaled.hi;
          }
          if (s->level < 2) {
            continue;
          }
          uint32_t same = 0;
          for (uint32_t r2 = 0; r2 < r; r2++) {
            same += ((const ozni_ir_req *)ozni_table_get(s->ir.reqs, first_req + r2))->text == req->text ? 1 : 0;
          }
          if (node->kind == OZNI_IR_PLATE && str_is(text, LANG(Vessel))) {
            const plate_info *pi = plate_info_for(s, s->ir_base + k + 1);
            for (uint32_t a = 0; pi != nullptr && a < pi->nunits; a++) {
              const plate_unit *pu = ozni_table_get(s->plate_units, pi->first_unit + a);
              for (ozni_index u = 0; u < ozni_table_count(units); u++) {
                const sched_unit *su = ozni_table_get(units, u);
                ozni_sched_group one = {.first_unit = ozni_table_count(lists), .nunits = 1};
                if (su->entry == pu->entry && su->number == pu->number &&
                    (!ozni_table_push(lists, &u, nullptr) || !ozni_table_push(groups, &one, nullptr))) {
                  s->c->oom = true;
                }
                alt.ngroups += su->entry == pu->entry && su->number == pu->number ? 1 : 0;
              }
            }
            continue;
          }
          ozni_sched_group g = {.first_unit = ozni_table_count(lists)};
          g.heated = req->heated;
          g.temp = req->temp;
          g.level = req->level;
          ozni_str rt = S(s, req->text);
          g.on_burner = req->heated && !str_starts(rt, LANG(HeatSource));
          ozni_str mode = after_head(rt, LANG(HeatSource), '<');
          g.burner = mode.len >= 9 && memcmp(mode.p, "stovetop>", 9) == 0;
          g.kind = nd(s, req->file, req->type)->text;
          ozni_index washer = named(s, LANG(Dishwasher));
          for (ozni_index u = 0; u < ozni_table_count(units); u++) {
            const sched_unit *su = ozni_table_get(units, u);
            bool runs_only = req->text != washer && kind_is(s, su->kfile, su->knode, washer, 0);
            if (!runs_only && kind_has(s, su->kfile, su->knode, req->file, nd(s, req->file, req->type), 0) &&
                hot_enough(s, su, req)) {
              if (!ozni_table_push(lists, &u, nullptr)) {
                s->c->oom = true;
              }
              g.nunits++;
            }
          }
          if (g.nunits > 0 && same >= g.nunits) {
            if (same == g.nunits && node->src != 0) {
              uint32_t needed = same + 1;
              for (uint32_t r2 = r + 1; r2 < nreqs; r2++) {
                needed += ((const ozni_ir_req *)ozni_table_get(s->ir.reqs, first_req + r2))->text == req->text;
              }
              char need_txt[16], have_txt[16];
              size_t nl, hl;
              put_count(need_txt, &nl, needed);
              put_count(have_txt, &hl, g.nunits);
              ozni_str args[3] = {text, {need_txt, (uint32_t)nl}, {have_txt, (uint32_t)hl}};
              diag_node(s, OZNI_D_SCH_capacityShortage, node->file, nd(s, node->file, node->src), args, 3);
            }
            continue;
          }
          if (g.nunits > 0 && !ozni_table_push(groups, &g, nullptr)) {
            s->c->oom = true;
          }
          alt.ngroups += g.nunits > 0 ? 1 : 0;
        }
        alt.first_mark = ozni_table_count(marks);
        for (ozni_index mi = 0; s->wmarks != nullptr && mi < ozni_table_count(s->wmarks); mi++) {
          const wmark *wm = ozni_table_get(s->wmarks, mi);
          if (wm->irn != s->ir_base + k + 1 || (wm->variant != UINT32_MAX && (var == nullptr || wm->variant != v))) {
            continue;
          }
          for (uint32_t gi = 0; gi < alt.ngroups; gi++) {
            const ozni_sched_group *grp = ozni_table_get(groups, alt.first_group + gi);
            const sched_unit *su = ozni_table_get(units, *(const uint32_t *)ozni_table_get(lists, grp->first_unit));
            if (kind_has(s, su->kfile, su->knode, wm->cfile, nd(s, wm->cfile, wm->cnode), 0)) {
              ozni_sched_mark mk = {dirt_id(s, dirts, wm), gi, wm->food};
              if (!ozni_table_push(marks, &mk, nullptr)) {
                s->c->oom = true;
              }
              alt.nmarks++;
              break;
            }
          }
        }
        uint32_t vindex = var != nullptr ? v : UINT32_MAX;
        if (!ozni_table_push(alts, &alt, nullptr) || !ozni_table_push(alt_variant, &vindex, nullptr)) {
          s->c->oom = true;
        }
        t->nalts++;
      }
    }
    for (uint32_t i = 0; i < node->ninputs; i++) {
      ozni_index src = ((const ozni_ir_input *)ozni_table_get(s->ir.inputs, node->first_input + i))->node;
      if (src > s->ir_base && task_of[src - 1 - s->ir_base] != UINT32_MAX) {
        uint32_t d = task_of[src - 1 - s->ir_base];
        if (!ozni_table_push(deps, &d, nullptr)) {
          s->c->oom = true;
        }
        t->ndeps++;
      }
    }
    ozni_index key = t->ndeps == 0 ? cut_key(s, node) : 0;
    merged[ntasks] = UINT32_MAX;
    for (uint32_t i = 0; key != 0 && i < ntasks; i++) {
      if (cut_keys[i] != key || merged[i] != UINT32_MAX) {
        continue;
      }
      ozni_sched_alt *only = ozni_table_at(alts, t->first_alt);
      *only = (ozni_sched_alt){.lo = ozni_rat_int(0), .hi = ozni_rat_int(0), .first_group = ozni_table_count(groups),
                               .first_mark = ozni_table_count(marks)};
      t->nalts = 1;
      if (!ozni_table_push(deps, &i, nullptr)) {
        s->c->oom = true;
      }
      t->ndeps = 1;
      merged[ntasks] = i;
      key = 0;
      break;
    }
    cut_keys[ntasks] = key;
    task_of[k] = ntasks;
    node_of[ntasks++] = k;
  }
  if (s->c->oom) {
    return;
  }
  for (uint32_t i = 0; i < ntasks; i++) {
    const cont_mark *cm = cont_of(s, s->ir_base + node_of[i] + 1);
    uint32_t kp = cm != nullptr && cm->prev > s->ir_base ? cm->prev - s->ir_base - 1 : UINT32_MAX;
    uint32_t tp = kp < total ? task_of[kp] : UINT32_MAX;
    if (tp == UINT32_MAX || tp == i || tasks[i].nalts != 1 || tasks[tp].nalts != 1) {
      continue;
    }
    const ozni_sched_alt *ai = ozni_table_get(alts, tasks[i].first_alt);
    const ozni_sched_alt *ap = ozni_table_get(alts, tasks[tp].first_alt);
    for (uint32_t g = 0; g < ai->ngroups; g++) {
      ozni_sched_group *gi = ozni_table_at(groups, ai->first_group + g);
      for (uint32_t h = 0; gi->kind == cm->kind && h < ap->ngroups; h++) {
        ozni_sched_group *gp = ozni_table_at(groups, ap->first_group + h);
        if (gp->kind != cm->kind) {
          continue;
        }
        if (cm->fresh) {
          gi->ban = tp + 1;
          gi->ban_group = h;
        } else {
          gi->partner = tp + 1;
          gi->partner_group = h;
          gi->cont_after = true;
          gp->partner = i + 1;
          gp->partner_group = g;
        }
      }
    }
  }
  uint32_t ndirt = ozni_table_count(dirts);
  ozni_sched_dirt *dirt_array = ozni_arena_alloc(s->c->arena, (ndirt + 1) * sizeof *dirt_array);
  if (dirt_array == nullptr) {
    s->c->oom = true;
    return;
  }
  for (uint32_t d = 0; d < ndirt; d++) {
    dirt_cases(s, ozni_table_get(dirts, d), cases, targets, &dirt_array[d]);
  }
  for (uint32_t i = 0; i < ntasks; i++) {
    tasks[i].targets =
        task_targets(s, targets, s->ir_base + node_of[i], wnode_for(s, s->ir_base + node_of[i] + 1), people);
  }
  uint32_t ndep = ozni_table_count(deps), ngroup = ozni_table_count(groups), nlist = ozni_table_count(lists);
  uint32_t nalt = ozni_table_count(alts), nmark = ozni_table_count(marks), ncase = ozni_table_count(cases);
  uint32_t nunit = ozni_table_count(units);
  uint32_t *dep_array = ozni_arena_alloc(s->c->arena, (ndep + 1) * sizeof *dep_array);
  ozni_sched_group *group_array = ozni_arena_alloc(s->c->arena, (ngroup + 1) * sizeof *group_array);
  uint32_t *list_array = ozni_arena_alloc(s->c->arena, (nlist + 1) * sizeof *list_array);
  ozni_sched_alt *alt_array = ozni_arena_alloc(s->c->arena, (nalt + 1) * sizeof *alt_array);
  ozni_sched_mark *mark_array = ozni_arena_alloc(s->c->arena, (nmark + 1) * sizeof *mark_array);
  ozni_sched_case *case_array = ozni_arena_alloc(s->c->arena, (ncase + 1) * sizeof *case_array);
  ozni_sched_unit *unit_array = ozni_arena_alloc(s->c->arena, (nunit + 1) * sizeof *unit_array);
  if (dep_array == nullptr || group_array == nullptr || list_array == nullptr || alt_array == nullptr ||
      mark_array == nullptr || case_array == nullptr || unit_array == nullptr) {
    s->c->oom = true;
    return;
  }
  for (uint32_t k = 0; k < ndep; k++) {
    dep_array[k] = *(const uint32_t *)ozni_table_get(deps, k);
  }
  for (uint32_t k = 0; k < ngroup; k++) {
    group_array[k] = *(const ozni_sched_group *)ozni_table_get(groups, k);
  }
  for (uint32_t k = 0; k < nlist; k++) {
    list_array[k] = *(const uint32_t *)ozni_table_get(lists, k);
  }
  for (uint32_t k = 0; k < nalt; k++) {
    alt_array[k] = *(const ozni_sched_alt *)ozni_table_get(alts, k);
  }
  for (uint32_t k = 0; k < nmark; k++) {
    mark_array[k] = *(const ozni_sched_mark *)ozni_table_get(marks, k);
  }
  for (uint32_t k = 0; k < ncase; k++) {
    case_array[k] = *(const ozni_sched_case *)ozni_table_get(cases, k);
  }
  for (uint32_t k = 0; k < nunit; k++) {
    unit_array[k] = unit_info_for(s, ozni_table_get(units, k));
  }
  ozni_index sf = s->ofile;
  ozni_index serve = s->onode != 0 ? options_value(s, intern(s, "serveAt", 7), &sf) : 0;
  ozni_qty soak = {0};
  bool has_soak = std_qty(s, LANG(soakTime), &soak);
  sched_out o = {.plan = {.tasks = tasks,
                          .ntasks = ntasks,
                          .deps = dep_array,
                          .alts = alt_array,
                          .groups = group_array,
                          .units = list_array,
                          .nunits = nunit,
                          .cooks = cooks,
                          .backward = serve != 0 && value_qty(s, sf, serve, &q),
                          .serve_at = serve != 0 ? q.v.lo : ozni_rat_int(0),
                          .marks = mark_array,
                          .cases = case_array,
                          .dirts = s->level == 2 ? dirt_array : nullptr,
                          .unit_info = s->level == 2 ? unit_array : nullptr,
                          .soak_lo = has_soak ? soak.v.lo : ozni_rat_int(0),
                          .soak_hi = has_soak ? soak.v.hi : ozni_rat_int(0),
                          .cleanup = cleanup_kind,
                          .steps_used = s->dish_file < s->c->nuser ? &s->c->steps_used : nullptr,
                          .max_steps = s->c->lim.steps},
                 .node_of = node_of,
                 .units = units,
                 .alt_variant = alt_variant,
                 .dirts = dirts,
                 .cases = cases,
                 .targets = targets,
                 .cooks = cooks,
                 .last_number = last_number};
  o.merged = merged;
  o.task_of = task_of;
  ozni_rat gaps[64], serves[64], fresh[64], blocks[128];
  ozni_index wave_names[64];
  uint32_t nwaves = 0, nblocks = 0;
  for (uint32_t w = 0; w < 64; w++) {
    gaps[w] = serves[w] = ozni_rat_int(0);
    wave_names[w] = 0;
  }
  for (uint32_t k = 0; k < total; k++) {
    const ozni_ir_node *node = ozni_table_get(s->ir.nodes, s->ir_base + k);
    if (node->kind != OZNI_IR_WAVE || node->wave == 0 || node->wave > 64) {
      continue;
    }
    wave_names[node->wave - 1] = node->label;
    nwaves = node->wave > nwaves ? node->wave : nwaves;
    for (ozni_index w = 0; s->wave_infos != nullptr && w < ozni_table_count(s->wave_infos); w++) {
      const wave_info *wi = ozni_table_get(s->wave_infos, w);
      gaps[node->wave - 1] = wi->irn == s->ir_base + k + 1 ? wi->gap : gaps[node->wave - 1];
    }
  }
  ozni_sched_task *tmpl = ozni_arena_alloc(s->c->arena, (ntasks + 1) * sizeof *tmpl);
  if (tmpl == nullptr) {
    s->c->oom = true;
    return;
  }
  for (uint32_t i = 0; i < ntasks; i++) {
    tmpl[i] = tasks[i];
  }
  for (uint32_t i = 0; i < ntasks; i++) {
    const ozni_ir_node *node = task_node(s, &o, i);
    const plate_info *pi = node->kind == OZNI_IR_PLATE ? plate_info_for(s, s->ir_base + node_of[i] + 1) : nullptr;
    for (uint32_t j = 0; pi != nullptr && pi->timing == TIMING_WARM && pi->on != 0 && j < node->ninputs; j++) {
      ozni_index src = ((const ozni_ir_input *)ozni_table_get(s->ir.inputs, node->first_input + j))->node;
      uint32_t r = src > s->ir_base ? task_of[src - 1 - s->ir_base] : UINT32_MAX;
      for (uint32_t a = 0; r != UINT32_MAX && a < tmpl[r].nalts; a++) {
        ozni_sched_alt *alt = &alt_array[tmpl[r].first_alt + a];
        for (uint32_t g = 0; g < alt->ngroups && g < 64; g++) {
          const sched_unit *su = ozni_table_get(units, list_array[group_array[alt->first_group + g].first_unit]);
          alt->hold_mask |= kind_is(s, su->kfile, su->knode, pi->on, 0) ? (uint64_t)1 << g : 0;
        }
      }
    }
  }
  bool constrained = false;
  for (ozni_index k = 0; s->plate_infos != nullptr && k < ozni_table_count(s->plate_infos); k++) {
    const plate_info *pi = ozni_table_get(s->plate_infos, k);
    constrained = constrained || (pi->irn > s->ir_base && pi->timing != TIMING_NONE);
  }
  ozni_rat *rank = ozni_arena_alloc(s->c->arena, (ntasks + 1) * sizeof *rank);
  ozni_rat *prev_rank = ozni_arena_alloc(s->c->arena, (ntasks + 1) * sizeof *prev_rank);
  if (rank == nullptr || prev_rank == nullptr) {
    s->c->oom = true;
    return;
  }
  sched_score best_score = {0};
  uint32_t best = 0;
  for (uint32_t attempt = 0; attempt <= 6; attempt++) {
    uint32_t pick = attempt == 6 ? best : attempt;
    bool enforce = pick != 5;
    o.plan.tie_reverse = pick == 1 || pick == 3;
    o.plan.reuse_units = pick == 2 || pick == 3;
    o.plan.rank = nullptr;
    if (pick == 4 && (nwaves > 1 || constrained || o.plan.backward)) {
      continue;
    }
    for (uint32_t i = 0; i < ntasks; i++) {
      tasks[i] = tmpl[i];
    }
    nblocks = 0;
    bool known = false;
    bool rank_valid = false, prev_valid = false, reverting = false;
    ozni_rat prev_total = ozni_rat_int(0);
    for (uint32_t round = 0;; round++) {
      o.plan.rank = rank_valid ? rank : nullptr;
      for (uint32_t i = 0; i < ntasks; i++) {
        tasks[i] = tmpl[i];
      }
      known = false;
      nblocks = 0;
    for (uint32_t iter = 0; iter < 8; iter++) {
      for (uint32_t i = 0; i < ntasks; i++) {
        ozni_sched_task keep = tasks[i];
        tasks[i] = tmpl[i];
        tasks[i].release = keep.release;
        tasks[i].has_release = keep.has_release;
        tasks[i].hold_until = keep.hold_until;
        tasks[i].has_hold = keep.has_hold;
      }
      o.plan.blocks = blocks;
      o.plan.nblocks = nblocks;
      o.plan.serves_known = known && nwaves > 0;
      o.plan.first_serve = serves[0];
      o.plan.last_serve = nwaves > 0 ? serves[nwaves - 1] : ozni_rat_int(0);
      if (!ozni_schedule(s->c->arena, &o.plan)) {
        sched_fuel_diag(s);
        return;
      }
      bool changed = !known;
      for (uint32_t w = 1; w <= nwaves; w++) {
        bool any = false;
        ozni_rat at = ozni_rat_int(0), after;
        for (uint32_t i = 0; i < ntasks; i++) {
          const ozni_ir_node *node = task_node(s, &o, i);
          if (node->kind == OZNI_IR_PLATE && node->wave == w) {
            at = any ? later_rat(at, tasks[i].end_hi) : tasks[i].end_hi;
            any = true;
          }
        }
        if (w > 1 && ozni_rat_add(fresh[w - 2], gaps[w - 1], &after) == OZNI_OK) {
          at = any ? later_rat(at, after) : after;
        }
        if (o.plan.backward && w == nwaves) {
          at = o.plan.serve_at;
        }
        fresh[w - 1] = at;
      }
      if (nwaves > 0 && o.plan.cleanup == OZNI_CLEANUP_BEFORE_MEAL) {
        for (uint32_t e = 0; e < o.plan.nextras; e++) {
          if (o.plan.extras[e].task == UINT32_MAX) {
            fresh[nwaves - 1] = later_rat(fresh[nwaves - 1], o.plan.extras[e].end_hi);
          }
        }
      }
      for (uint32_t w = 0; w < nwaves; w++) {
        changed = changed || ozni_rat_cmp(fresh[w], serves[w]) != 0;
        serves[w] = fresh[w];
      }
      known = true;
      uint32_t nb = 0;
      for (uint32_t w = 0; !o.plan.backward && w + 1 < nwaves && nb < 64; w++) {
        ozni_rat end;
        if (ozni_rat_cmp(gaps[w + 1], ozni_rat_int(0)) > 0 && ozni_rat_add(serves[w], gaps[w + 1], &end) == OZNI_OK) {
          changed = changed || nb >= nblocks || ozni_rat_cmp(blocks[2 * nb], serves[w]) != 0 ||
                    ozni_rat_cmp(blocks[2 * nb + 1], end) != 0;
          blocks[2 * nb] = serves[w];
          blocks[2 * nb + 1] = end;
          nb++;
        }
      }
      changed = changed || nb != nblocks;
      nblocks = nb;
      for (uint32_t i = 0; i < ntasks; i++) {
        const ozni_ir_node *node = task_node(s, &o, i);
        const plate_info *pi = node->kind == OZNI_IR_PLATE ? plate_info_for(s, s->ir_base + node_of[i] + 1) : nullptr;
        if (pi == nullptr || node->wave == 0 || node->wave > nwaves) {
          continue;
        }
        ozni_rat at = serves[node->wave - 1];
        for (uint32_t j = 0; j < node->ninputs; j++) {
          ozni_index src = ((const ozni_ir_input *)ozni_table_get(s->ir.inputs, node->first_input + j))->node;
          uint32_t r = src > s->ir_base ? task_of[src - 1 - s->ir_base] : UINT32_MAX;
          if (r == UINT32_MAX) {
            continue;
          }
          ozni_rat wait, excess, rel;
          bool limited = pi->timing == TIMING_WITHIN ||
                         (pi->timing == TIMING_WARM && ozni_rat_cmp(pi->limit, ozni_rat_int(0)) > 0);
          if (enforce && limited && ozni_rat_sub(at, tasks[r].end_hi, &wait) == OZNI_OK && ozni_rat_cmp(wait, pi->limit) > 0 &&
              ozni_rat_sub(wait, pi->limit, &excess) == OZNI_OK &&
              ozni_rat_add(tasks[r].start, excess, &rel) == OZNI_OK &&
              (!tasks[r].has_release || ozni_rat_cmp(rel, tasks[r].release) > 0)) {
            tasks[r].release = rel;
            tasks[r].has_release = true;
            changed = true;
          }
          if (pi->timing == TIMING_WARM && (!tasks[r].has_hold || ozni_rat_cmp(tasks[r].hold_until, at) != 0)) {
            tasks[r].hold_until = at;
            tasks[r].has_hold = true;
            changed = true;
          }
        }
      }
      for (ozni_index k = 0; enforce && k < ozni_table_count(s->use_limits); k++) {
        const use_limit *lim = ozni_table_get(s->use_limits, k);
        for (uint32_t i = 0; i < ntasks; i++) {
          uint32_t r;
          ozni_rat wait, excess, rel;
          if (use_wait(s, &o, lim, i, &r, &wait) && ozni_rat_cmp(wait, lim->limit) > 0 &&
              ozni_rat_sub(wait, lim->limit, &excess) == OZNI_OK && ozni_rat_add(tasks[r].start, excess, &rel) == OZNI_OK &&
              (!tasks[r].has_release || ozni_rat_cmp(rel, tasks[r].release) > 0)) {
            tasks[r].release = rel;
            tasks[r].has_release = true;
            changed = true;
          }
        }
      }
      if (!changed) {
        break;
      }
    }
      if (pick != 4 || reverting) {
        break;
      }
      ozni_rat now_total = sched_total(&o.plan);
      if (round > 0 && ozni_rat_cmp(now_total, prev_total) >= 0) {
        rank_valid = prev_valid;
        for (uint32_t i = 0; i < ntasks; i++) {
          rank[i] = prev_rank[i];
        }
        reverting = true;
        continue;
      }
      if (round == 8) {
        break;
      }
      prev_total = now_total;
      prev_valid = rank_valid;
      for (uint32_t i = 0; i < ntasks; i++) {
        prev_rank[i] = rank[i];
        rank[i] = tasks[i].end_hi;
      }
      o.plan.rank = rank;
      o.plan.backward = true;
      o.plan.serve_at = now_total;
      o.plan.nblocks = 0;
      for (uint32_t i = 0; i < ntasks; i++) {
        tasks[i] = tmpl[i];
      }
      bool ok = ozni_schedule(s->c->arena, &o.plan);
      o.plan.backward = false;
      o.plan.serve_at = ozni_rat_int(0);
      if (!ok) {
        sched_fuel_diag(s);
        return;
      }
      for (uint32_t i = 0; i < ntasks; i++) {
        if (ozni_rat_sub(now_total, tasks[i].start, &rank[i]) != OZNI_OK) {
          return;
        }
      }
      rank_valid = true;
    }
    if (attempt == 6) {
      break;
    }
    sched_score sc = score_schedule(s, &o, units, serves, nwaves, enforce);
    if (attempt == 0 || better_score(&sc, &best_score)) {
      best_score = sc;
      best = pick;
    }
  }
  for (ozni_index k = 0; k < ozni_table_count(s->use_limits); k++) {
    const use_limit *lim = ozni_table_get(s->use_limits, k);
    for (uint32_t i = 0; i < ntasks; i++) {
      uint32_t r;
      ozni_rat wait;
      if (!use_wait(s, &o, lim, i, &r, &wait) || ozni_rat_cmp(wait, lim->limit) <= 0) {
        continue;
      }
      ozni_buf wb = {.a = s->c->allocator}, lb = {.a = s->c->allocator};
      put_rat(&wb, wait);
      ozni_buf_puts(&wb, " s");
      put_rat(&lb, lim->limit);
      ozni_buf_puts(&lb, " s");
      ozni_str what = lim->name != 0 ? S(s, lim->name) : held_text(s, lim->file, lim->holder);
      ozni_str args[3] = {what, {wb.p != nullptr ? wb.p : "", (uint32_t)wb.len},
                          {lb.p != nullptr ? lb.p : "", (uint32_t)lb.len}};
      if (!wb.failed && !lb.failed) {
        diag_node(s, OZNI_D_SCH_useWithinMissed, lim->file, nd(s, lim->file, lim->ann), args, 3);
      }
      ozni_buf_discard(&wb);
      ozni_buf_discard(&lb);
    }
  }
  o.serves = serves;
  o.gaps = gaps;
  o.wave_names = wave_names;
  o.nwaves = nwaves;
  sched_hold *holds = ozni_arena_alloc(s->c->arena, (2 * total + 1) * sizeof *holds);
  if (holds == nullptr) {
    s->c->oom = true;
    return;
  }
  uint32_t nholds = 0;
  ozni_qty long_wait;
  bool has_long = std_qty(s, LANG(longWait), &long_wait);
  for (uint32_t i = 0; i < ntasks; i++) {
    const ozni_ir_node *node = task_node(s, &o, i);
    const plate_info *pi = node->kind == OZNI_IR_PLATE ? plate_info_for(s, s->ir_base + node_of[i] + 1) : nullptr;
    const plate_info *ai = nullptr;
    for (ozni_index a = 0; node->kind == OZNI_IR_OP && s->assemble_infos != nullptr &&
                           a < ozni_table_count(s->assemble_infos);
         a++) {
      const plate_info *info = ozni_table_get(s->assemble_infos, a);
      ai = info->irn == s->ir_base + node_of[i] + 1 ? info : ai;
    }
    if (ai != nullptr) {
      pi = ai;
    } else if (pi == nullptr || node->wave == 0 || node->wave > nwaves) {
      continue;
    }
    ozni_rat at = ai != nullptr ? tasks[i].start : serves[node->wave - 1];
    for (uint32_t j = 0; j < node->ninputs && j < pi->nitems; j++) {
      ozni_index src = ((const ozni_ir_input *)ozni_table_get(s->ir.inputs, node->first_input + j))->node;
      uint32_t r = src > s->ir_base ? task_of[src - 1 - s->ir_base] : UINT32_MAX;
      ozni_rat from = r != UINT32_MAX ? tasks[r].end_hi : ozni_rat_int(0);
      sched_hold h = {from, at, pi->file, pi->items[j], UINT32_MAX, node->src, src};
      ozni_rat item_limit;
      ozni_index item_on = 0;
      uint8_t item_timing = timing_of(s, pi->file, pi->items[j], &item_limit, &item_on);
      uint8_t timing = item_timing == TIMING_CHILLED || item_timing == TIMING_FROZEN ? item_timing
                       : ai != nullptr                                              ? TIMING_NONE
                                                                                    : pi->timing;
      ozni_rat late;
      if (r != UINT32_MAX && ai == nullptr &&
          (timing == TIMING_WITHIN || (timing == TIMING_WARM && ozni_rat_cmp(pi->limit, ozni_rat_int(0)) > 0)) &&
          ozni_rat_sub(at, tasks[r].end_hi, &late) == OZNI_OK && ozni_rat_cmp(late, pi->limit) > 0) {
        ozni_buf wb = {.a = s->c->allocator}, lb = {.a = s->c->allocator};
        put_rat(&wb, late);
        ozni_buf_puts(&wb, " s");
        put_rat(&lb, pi->limit);
        ozni_buf_puts(&lb, " s");
        ozni_str args[3] = {src_text(s, pi->file, nd(s, pi->file, pi->items[j])),
                            {wb.p != nullptr ? wb.p : "", (uint32_t)wb.len},
                            {lb.p != nullptr ? lb.p : "", (uint32_t)lb.len}};
        if (!wb.failed && !lb.failed) {
          diag_node(s, OZNI_D_SCH_serveWithinMissed, pi->file, nd(s, pi->file, pi->items[j]), args, 3);
        }
        ozni_buf_discard(&wb);
        ozni_buf_discard(&lb);
      }
      if (timing == TIMING_WARM && r != UINT32_MAX) {
        const ozni_sched_alt *alt = &alt_array[tasks[r].first_alt + tasks[r].chosen];
        for (uint32_t g = 0; g < alt->ngroups && g < 64; g++) {
          h.unit = (alt->hold_mask >> g & 1) != 0 ? group_array[alt->first_group + g].pick : h.unit;
        }
      } else if (timing == TIMING_CHILLED || timing == TIMING_FROZEN) {
        ozni_index cap = named(s, timing == TIMING_CHILLED ? LANG(Chilling) : LANG(Freezing));
        for (uint32_t u = nunit; s->level == 2 && u > 0; u--) {
          const sched_unit *su = ozni_table_get(units, u - 1);
          h.unit = kind_is(s, su->kfile, su->knode, cap, 0) ? u - 1 : h.unit;
        }
      } else if (timing == TIMING_NONE && ai == nullptr && r != UINT32_MAX && has_long) {
        ozni_rat wait;
        if (ozni_rat_sub(at, tasks[r].end_lo, &wait) == OZNI_OK && ozni_rat_cmp(wait, long_wait.v.hi) > 0) {
          ozni_buf b = {.a = s->c->allocator};
          put_rat(&b, wait);
          ozni_buf_puts(&b, " s");
          ozni_str args[2] = {src_text(s, pi->file, nd(s, pi->file, pi->items[j])),
                              {b.p != nullptr ? b.p : "", (uint32_t)b.len}};
          if (!b.failed) {
            diag_node(s, OZNI_D_SCH_longWait, pi->file, nd(s, pi->file, pi->items[j]), args, 2);
          }
          ozni_buf_discard(&b);
        }
      }
      if (h.unit != UINT32_MAX) {
        holds[nholds++] = h;
      }
    }
  }
  for (uint32_t u = 0; u < nunit; u++) {
    const sched_unit *su = ozni_table_get(units, u);
    ozni_qty capacity;
    const kentry *entry = nullptr;
    for (ozni_index k = 0; k < ozni_table_count(s->kentries); k++) {
      const kentry *e = ozni_table_get(s->kentries, k);
      entry = e->name == su->entry ? e : entry;
    }
    if (entry == nullptr || !entry_field(s, entry, "capacity", &capacity) || capacity.v.lo.den != 1 ||
        (!kind_is(s, su->kfile, su->knode, named(s, LANG(Chilling)), 0) &&
         !kind_is(s, su->kfile, su->knode, named(s, LANG(Freezing)), 0))) {
      continue;
    }
    for (uint32_t h = 0; h < nholds; h++) {
      uint32_t active = 0;
      for (uint32_t g = 0; g < nholds; g++) {
        active += holds[g].unit == u && ozni_rat_cmp(holds[g].start, holds[h].start) <= 0 &&
                          ozni_rat_cmp(holds[h].start, holds[g].end) < 0
                      ? 1
                      : 0;
      }
      if (holds[h].unit == u && active > (uint64_t)capacity.v.lo.num) {
        char need_txt[16], have_txt[16];
        size_t nl, hl;
        put_count(need_txt, &nl, active);
        put_count(have_txt, &hl, (uint32_t)capacity.v.lo.num);
        ozni_str args[3] = {S(s, nd(s, su->kfile, su->knode)->text), {need_txt, (uint32_t)nl},
                            {have_txt, (uint32_t)hl}};
        diag_node(s, OZNI_D_SCH_capacityShortage, holds[h].file, nd(s, holds[h].file, holds[h].plate), args, 3);
        break;
      }
    }
  }
  o.holds = holds;
  o.nholds = nholds;
  o.plan.unit_info = unit_array;
  o.plan.dirts = dirt_array;
  if (s->level == 0 && s->dish_node != 0) {
    const ozni_node *dish = nd(s, s->dish_file, s->dish_node);
    uint32_t start, end;
    name_span(dish, S(s, dish->text), &start, &end);
    ozni_buf b = {.a = s->c->allocator};
    put_rat(&b, sched_total(&o.plan));
    ozni_buf_puts(&b, " s");
    ozni_str arg = {b.p != nullptr ? b.p : "", (uint32_t)b.len};
    if (!b.failed) {
      diag(s, OZNI_D_SCH_criticalPath, s->dish_file, start, end, &arg, 1);
    }
    ozni_buf_discard(&b);
  }
  if (s->c->steps_json != nullptr) {
    steps_json(s, &o, name);
  }
  if (s->c->set.json) {
    ozni_buf scratch = {.a = s->c->allocator};
    schedule_text(s, &o, name, &scratch);
    ozni_buf_discard(&scratch);
    if (s->c->set.api) {
      ozni_str nm = S(s, name);
      ozni_buf_puts(s->out, s->out->len > 0 ? ",{\"name\":" : "{\"name\":");
      ozni_buf_json(s->out, nm.p, nm.len);
      ozni_buf_puts(s->out, ",\"schedule\":");
    }
    schedule_json(s, &o);
    if (s->c->set.api) {
      ozni_buf_puts(s->out, "}");
    }
    return;
  }
  schedule_text(s, &o, name, s->out);
}

static void level_assumptions(sema *s, ozni_index file, const ozni_node *dish) {
  uint32_t start, end;
  name_span(dish, S(s, dish->text), &start, &end);
  if (s->level < 2) {
    diag(s, OZNI_D_ASM_unlimitedEquipment, file, start, end, nullptr, 0);
  }
  for (ozni_index c = dish->first; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *cn = nd(s, file, c);
    ozni_index def = cn->kind == OZNI_N_Param && str_is(S(s, cn->text), "servings") ? field_default(s, file, c) : 0;
    ozni_index of;
    bool given = s->onode != 0 && options_value(s, cn->text, &of) != 0;
    if (def != 0 && nd(s, file, def)->kind != OZNI_N_Unstated && !given) {
      ozni_str arg = src_text(s, file, nd(s, file, def));
      diag(s, OZNI_D_ASM_defaultServings, file, start, end, &arg, 1);
    }
  }
}

static bool record_on(const sema *s, const ozni_module *m) {
  const ozni_project *pr = s->pr;
  if (m->is_std || m->pkg != pr->root_pkg) {
    return false;
  }
  return s->c->set.record ||
         (pr->root_pkg != NONE && ((const ozni_package *)ozni_table_get(pr->packages, pr->root_pkg))->record);
}

static void servings_missing(sema *s, ozni_index file, const ozni_node *rec) {
  for (ozni_index c = rec->first; c != 0; c = nd(s, file, c)->next) {
    if (nd(s, file, c)->kind == OZNI_N_Param && str_is(S(s, nd(s, file, c)->text), "servings")) {
      return;
    }
  }
  uint32_t start, end;
  ozni_str name = S(s, rec->text);
  name_span(rec, name, &start, &end);
  diag(s, OZNI_D_REC_servingsMissing, file, start, end, &name, 1);
}

static uint8_t servings_origin(sema *s, ozni_index file, const ozni_node *rec) {
  for (ozni_index c = rec->first; c != 0; c = nd(s, file, c)->next) {
    if (nd(s, file, c)->kind != OZNI_N_Param || !str_is(S(s, nd(s, file, c)->text), "servings")) {
      continue;
    }
    for (ozni_index v = nd(s, file, c)->first; v != 0; v = nd(s, file, v)->next) {
      if (nd(s, file, v)->kind == OZNI_N_Default && nd(s, file, v)->first != 0) {
        return nd(s, file, nd(s, file, v)->first)->kind == OZNI_N_Unstated ? RO_UNSTATED : RO_STATED;
      }
    }
  }
  return RO_NULL;
}

static const char *const origin_names[] = {"null", "stated", "statedVague", "unstated", "supplied", "definition"};
static const char *const part_names[] = {"heading", "ingredient", "step", "note"};
static const char *const not_recorded_kinds[] = {"toolPreparation", "pictureCaption", "purpose",       "advice",
                                                 "alternative",     "crossReference", "parallelAction", "other"};

static int not_recorded_kind(ozni_str name) {
  for (int k = 0; k < 8; k++) {
    if (name.len == strlen(not_recorded_kinds[k]) && memcmp(name.p, not_recorded_kinds[k], name.len) == 0) {
      return k;
    }
  }
  return -1;
}

static int part_index(ozni_str name) {
  for (int k = 0; k < 4; k++) {
    if (name.len == strlen(part_names[k]) && memcmp(name.p, part_names[k], name.len) == 0) {
      return k;
    }
  }
  return -1;
}

static bool whole_text(ozni_str t, uint64_t *out) {
  *out = 0;
  if (t.len == 0 || t.len > 9) {
    return false;
  }
  for (uint32_t k = 0; k < t.len; k++) {
    if (t.p[k] < '0' || t.p[k] > '9') {
      return false;
    }
    *out = *out * 10 + (uint64_t)(t.p[k] - '0');
  }
  return true;
}

static bool line_range(sema *s, ozni_index file, const ozni_node *v, uint64_t *lo, uint64_t *hi) {
  ozni_str text = S(s, v->text);
  if (v->kind == OZNI_N_Number) {
    bool ok = whole_text(text, lo);
    *hi = *lo;
    return ok;
  }
  if (v->kind != OZNI_N_NumberRange) {
    return false;
  }
  for (uint32_t k = 0; k + 1 < text.len; k++) {
    if (text.p[k] == '.' && text.p[k + 1] == '.') {
      return whole_text((ozni_str){text.p, k}, lo) && whole_text((ozni_str){text.p + k + 2, text.len - k - 2}, hi);
    }
  }
  (void)file;
  return false;
}

static bool is_annotation(sema *s, ozni_index file, ozni_index node, const char *name) {
  return nd(s, file, node)->kind == OZNI_N_Annotation && str_is(S(s, nd(s, file, node)->text), name);
}

static void default_source(sema *s, ozni_index file, const ozni_node *rec, ozni_index *name, ozni_index *loc) {
  for (ozni_index c = rec->first; c != 0 && *name == 0; c = nd(s, file, c)->next) {
    if (!is_annotation(s, file, c, "source")) {
      continue;
    }
    for (ozni_index a = nd(s, file, c)->first; a != 0; a = nd(s, file, a)->next) {
      const ozni_node *an = nd(s, file, a);
      if (an->kind == OZNI_N_Name && a == nd(s, file, c)->first) {
        *name = an->text;
      } else if (an->kind == OZNI_N_NamedArg && str_is(S(s, an->text), "location")) {
        *loc = an->first;
      }
    }
    *loc = *name != 0 ? *loc : 0;
  }
}

static bool declared_lines(sema *s, ozni_index file, const ozni_node *rec, uint64_t counts[4]) {
  for (ozni_index c = rec->first; c != 0; c = nd(s, file, c)->next) {
    if (!is_annotation(s, file, c, "lines")) {
      continue;
    }
    counts[0] = counts[1] = counts[2] = counts[3] = 0;
    for (ozni_index a = nd(s, file, c)->first; a != 0; a = nd(s, file, a)->next) {
      const ozni_node *an = nd(s, file, a);
      int k = an->kind == OZNI_N_NamedArg ? part_index(S(s, an->text)) : -1;
      uint64_t lo, hi;
      if (k >= 0 && an->first != 0 && nd(s, file, an->first)->kind == OZNI_N_Number &&
          line_range(s, file, nd(s, file, an->first), &lo, &hi)) {
        counts[k] = lo;
      }
    }
    return true;
  }
  return false;
}

static void put_location(sema *s, ozni_buf *b, ozni_index file, ozni_index loc) {
  if (loc != 0 && nd(s, file, loc)->kind == OZNI_N_String) {
    ozni_str text = src_text(s, file, nd(s, file, loc));
    ozni_buf_puts(b, " location=");
    ozni_buf_put(b, text.p, text.len);
  }
}

typedef struct position {
  ozni_index src;
  int part;
  uint64_t lo;
  uint64_t hi;
} position;

static uint32_t positions_of(sema *s, ozni_index file, ozni_index node, position *out, uint32_t cap) {
  uint32_t n = 0;
  for (ozni_index c = nd(s, file, node)->first; c != 0; c = nd(s, file, c)->next) {
    if (!is_annotation(s, file, c, "source")) {
      continue;
    }
    ozni_index src = 0;
    for (ozni_index a = nd(s, file, c)->first; a != 0; a = nd(s, file, a)->next) {
      const ozni_node *an = nd(s, file, a);
      if (an->kind == OZNI_N_Name && a == nd(s, file, c)->first) {
        src = an->text;
        continue;
      }
      uint64_t lo, hi;
      int k = an->kind == OZNI_N_NamedArg && an->first != 0 ? part_index(S(s, an->text)) : -1;
      if (k < 0 || !line_range(s, file, nd(s, file, an->first), &lo, &hi) || lo < 1 || lo > hi) {
        continue;
      }
      if (n < cap) {
        out[n++] = (position){src, k, lo, hi};
      }
    }
  }
  return n;
}

static void put_positions(sema *s, ozni_buf *b, ozni_index file, ozni_index node, ozni_index dsrc, bool header) {
  position ps[64];
  uint32_t n = positions_of(s, file, node, ps, 64);
  for (uint32_t i = 0; i < n; i++) {
    ozni_buf_puts(b, i == 0 ? " at " : ",");
    if (ps[i].src != 0 && ps[i].src != dsrc) {
      ozni_str sn = S(s, ps[i].src);
      ozni_buf_put(b, sn.p, sn.len);
      ozni_buf_puts(b, ".");
    }
    ozni_buf_puts(b, part_names[ps[i].part]);
    ozni_buf_puts(b, ":");
    ozni_buf_putu(b, ps[i].lo);
    if (ps[i].hi != ps[i].lo) {
      ozni_buf_puts(b, "..");
      ozni_buf_putu(b, ps[i].hi);
    }
  }
  for (ozni_index c = header ? 0 : nd(s, file, node)->first; c != 0; c = nd(s, file, c)->next) {
    for (ozni_index a = is_annotation(s, file, c, "source") ? nd(s, file, c)->first : 0; a != 0;
         a = nd(s, file, a)->next) {
      if (nd(s, file, a)->kind == OZNI_N_NamedArg && str_is(S(s, nd(s, file, a)->text), "location")) {
        put_location(s, b, file, nd(s, file, a)->first);
      }
    }
  }
}

static const char *const supplied_kinds[] = {"ingredient", "amount", "split", "servings", "impliedStep", "other"};

enum { SK_INGREDIENT, SK_AMOUNT, SK_SPLIT, SK_SERVINGS, SK_IMPLIED, SK_OTHER };

typedef enum { ST_HEADER, ST_LINE, ST_STEP, ST_OTHER } supply_target;

static bool supplied_fits(int kind, supply_target target) {
  switch (kind) {
  case SK_INGREDIENT:
  case SK_AMOUNT:
  case SK_SPLIT:
    return target == ST_LINE;
  case SK_SERVINGS:
    return target == ST_HEADER;
  case SK_IMPLIED:
    return target == ST_STEP;
  default:
    return target != ST_OTHER;
  }
}

static bool written_amount(sema *s, ozni_index file, const ozni_node *item) {
  for (ozni_index c = item->first; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *cn = nd(s, file, c);
    if (cn->kind == OZNI_N_PerServing && cn->first != 0) {
      cn = nd(s, file, cn->first);
    }
    if (cn->kind == OZNI_N_Quantity || cn->kind == OZNI_N_Number || cn->kind == OZNI_N_NumberRange) {
      return true;
    }
  }
  return false;
}

static int supplied_kind(sema *s, ozni_index file, const ozni_node *ann) {
  if (ann->first == 0 || nd(s, file, ann->first)->kind != OZNI_N_Name) {
    return -1;
  }
  ozni_str name = S(s, nd(s, file, ann->first)->text);
  for (int k = 0; k < 6; k++) {
    if (name.len == strlen(supplied_kinds[k]) && memcmp(name.p, supplied_kinds[k], name.len) == 0) {
      return k;
    }
  }
  return -1;
}

static ozni_index supplied_reason(sema *s, ozni_index file, const ozni_node *ann) {
  for (ozni_index a = ann->first; a != 0; a = nd(s, file, a)->next) {
    const ozni_node *an = nd(s, file, a);
    if (an->kind == OZNI_N_NamedArg && str_is(S(s, an->text), "reason") && an->first != 0 &&
        nd(s, file, an->first)->kind == OZNI_N_String && S(s, nd(s, file, an->first)->text).len > 0) {
      return an->first;
    }
  }
  return 0;
}

static const char *supplied_problem(sema *s, ozni_index file, const ozni_node *ann, const ozni_node *target_node,
                                    supply_target target) {
  int kind = supplied_kind(s, file, ann);
  if (kind < 0) {
    return "kind";
  }
  if (supplied_reason(s, file, ann) == 0) {
    return "reason";
  }
  if (!supplied_fits(kind, target)) {
    return "target";
  }
  if ((kind == SK_AMOUNT || kind == SK_SPLIT) && !written_amount(s, file, target_node)) {
    return "amount";
  }
  return nullptr;
}

static ozni_index supplied_mark(sema *s, ozni_index file, ozni_index node, supply_target target, int *kind) {
  ozni_index found = 0;
  uint32_t count = 0;
  for (ozni_index c = nd(s, file, node)->first; c != 0; c = nd(s, file, c)->next) {
    if (is_annotation(s, file, c, "supplied")) {
      found = c;
      count++;
    }
  }
  if (count != 1 || supplied_problem(s, file, nd(s, file, found), nd(s, file, node), target) != nullptr) {
    return 0;
  }
  *kind = supplied_kind(s, file, nd(s, file, found));
  return found;
}

static void mark_problem(sema *s, ozni_index file, const ozni_node *at, const char *annotation, const char *problem) {
  ozni_str args[2] = {{annotation, (uint32_t)strlen(annotation)}, {problem, (uint32_t)strlen(problem)}};
  diag_node(s, OZNI_D_TYP_recordMark, file, at, args, 2);
}

static uint8_t slot_origin(sema *s, const rslot *r, ozni_index *ann, int *kind) {
  *ann = 0;
  if (r->src == 0) {
    return r->origin;
  }
  bool allowed = false;
  ozni_index found = 0;
  if (r->slot == RS_SERVINGS) {
    found = supplied_mark(s, r->file, r->src, ST_HEADER, kind);
    allowed = found != 0 && *kind == SK_SERVINGS && r->origin == RO_STATED;
  } else if (r->slot == RS_INGREDIENT) {
    found = supplied_mark(s, r->file, r->src, ST_LINE, kind);
    allowed = found != 0 && (*kind == SK_INGREDIENT || *kind == SK_OTHER);
  } else if (r->slot == RS_AMOUNT) {
    found = supplied_mark(s, r->file, r->src, ST_LINE, kind);
    allowed = found != 0 && r->origin == RO_STATED;
  } else if (r->slot == RS_STEP) {
    found = supplied_mark(s, r->file, r->src, ST_STEP, kind);
    allowed = found != 0 && (*kind == SK_IMPLIED || *kind == SK_OTHER);
  }
  if (!allowed) {
    return r->origin;
  }
  *ann = found;
  return RO_SUPPLIED;
}

static bool makes_step(const sema *s, ozni_index file, ozni_index node) {
  for (ozni_index k = 0; s->rslots != nullptr && k < ozni_table_count(s->rslots); k++) {
    const rslot *r = ozni_table_get(s->rslots, k);
    if (r->slot == RS_STEP && r->file == file && r->src == node) {
      return true;
    }
  }
  return false;
}

static bool shares_position(sema *s, ozni_index file, ozni_index root, ozni_index item, const position *mine,
                            uint32_t nmine, uint32_t depth) {
  const ozni_node *n = nd(s, file, root);
  if (n->kind == OZNI_N_Item && root != item) {
    position other[64];
    uint32_t no = positions_of(s, file, root, other, 64);
    for (uint32_t i = 0; i < nmine; i++) {
      for (uint32_t j = 0; j < no; j++) {
        if (mine[i].src == other[j].src && mine[i].part == other[j].part && mine[i].lo <= other[j].hi &&
            other[j].lo <= mine[i].hi) {
          return true;
        }
      }
    }
  }
  for (ozni_index c = n->first; depth < 64 && c != 0; c = nd(s, file, c)->next) {
    if (nd(s, file, c)->kind != OZNI_N_Annotation && shares_position(s, file, c, item, mine, nmine, depth + 1)) {
      return true;
    }
  }
  return false;
}

static void name_diag(sema *s, ozni_diag_id id, ozni_index file, const ozni_node *rec, ozni_str *args, uint16_t n) {
  uint32_t start, end;
  name_span(rec, S(s, rec->text), &start, &end);
  diag(s, id, file, start, end, args, n);
}

static bool supplied_as(sema *s, ozni_index file, ozni_index node, supply_target target, int a, int b) {
  int kind = -1;
  return supplied_mark(s, file, node, target, &kind) != 0 && (kind == a || kind == b);
}

static ozni_index first_step_label(const sema *s, ozni_index file, ozni_index node) {
  for (ozni_index k = 0; s->rslots != nullptr && k < ozni_table_count(s->rslots); k++) {
    const rslot *r = ozni_table_get(s->rslots, k);
    if (r->slot == RS_STEP && r->file == file && r->src == node) {
      return r->label;
    }
  }
  return 0;
}

static void missing_positions(sema *s, ozni_index file, ozni_index node, bool statement, uint32_t depth) {
  const ozni_node *n = nd(s, file, node);
  position ps[1];
  bool positioned = positions_of(s, file, node, ps, 1) > 0;
  if (n->kind == OZNI_N_Item && !positioned && !supplied_as(s, file, node, ST_LINE, SK_INGREDIENT, SK_OTHER)) {
    ozni_str arg = S(s, n->text);
    diag_node(s, OZNI_D_REC_positionMissing, file, n, &arg, 1);
  } else if (n->kind == OZNI_N_Plate && !positioned && !supplied_as(s, file, node, ST_STEP, SK_IMPLIED, SK_OTHER)) {
    ozni_str arg = LANG_STR(plate);
    diag_node(s, OZNI_D_REC_positionMissing, file, n, &arg, 1);
  } else if (statement && n->kind != OZNI_N_Plate && !positioned && first_step_label(s, file, node) != 0 &&
             !supplied_as(s, file, node, ST_STEP, SK_IMPLIED, SK_OTHER)) {
    ozni_str arg = S(s, first_step_label(s, file, node));
    for (uint32_t k = statement_count(s, file, node); k > 0; k--) {
      diag_node(s, OZNI_D_REC_positionMissing, file, n, &arg, 1);
    }
  }
  for (ozni_index c = n->first; depth < 64 && c != 0; c = nd(s, file, c)->next) {
    if (nd(s, file, c)->kind != OZNI_N_Annotation) {
      missing_positions(s, file, c, n->kind == OZNI_N_Block, depth + 1);
    }
  }
}

static void unknown_positions(sema *s, ozni_index file, ozni_index node, ozni_index dsrc, const uint64_t counts[4],
                              uint32_t depth) {
  const ozni_node *n = nd(s, file, node);
  if (is_annotation(s, file, node, "source") || is_annotation(s, file, node, "notRecorded")) {
    ozni_index src = is_annotation(s, file, node, "source") && n->first != 0 && nd(s, file, n->first)->kind == OZNI_N_Name
                         ? nd(s, file, n->first)->text
                         : 0;
    for (ozni_index a = n->first; (src == 0 || src == dsrc) && a != 0; a = nd(s, file, a)->next) {
      const ozni_node *an = nd(s, file, a);
      uint64_t lo, hi;
      int k = an->kind == OZNI_N_NamedArg && an->first != 0 ? part_index(S(s, an->text)) : -1;
      if (k < 0 || !line_range(s, file, nd(s, file, an->first), &lo, &hi) || lo < 1 || lo > hi || hi <= counts[k]) {
        continue;
      }
      uint64_t line = lo > counts[k] ? lo : counts[k] + 1;
      ozni_buf lb = {.a = s->c->allocator}, cb = {.a = s->c->allocator};
      ozni_buf_putu(&lb, line);
      ozni_buf_putu(&cb, counts[k]);
      ozni_str args[3] = {{part_names[k], (uint32_t)strlen(part_names[k])},
                          S(s, lb.failed ? 0 : intern(s, lb.p != nullptr ? lb.p : "", lb.len)),
                          S(s, cb.failed ? 0 : intern(s, cb.p != nullptr ? cb.p : "", cb.len))};
      ozni_buf_discard(&lb);
      ozni_buf_discard(&cb);
      diag_node(s, OZNI_D_REC_unknownPosition, file, nd(s, file, an->first), args, 3);
    }
    return;
  }
  for (ozni_index c = n->first; depth < 64 && c != 0; c = nd(s, file, c)->next) {
    unknown_positions(s, file, c, dsrc, counts, depth + 1);
  }
}

typedef struct cover_line {
  ozni_index file;
  ozni_index node;
} cover_line;

static uint32_t cover_lines(const sema *s, ozni_index file, ozni_index recnode, cover_line *out, uint32_t cap) {
  uint32_t n = 0;
  out[n++] = (cover_line){file, recnode};
  for (ozni_index k = 0; s->rslots != nullptr && k < ozni_table_count(s->rslots); k++) {
    const rslot *r = ozni_table_get(s->rslots, k);
    bool seen = r->src == 0 || r->slot == RS_DURATION;
    for (uint32_t i = 0; !seen && i < n; i++) {
      seen = out[i].file == r->file && out[i].node == r->src;
    }
    if (!seen && n < cap) {
      out[n++] = (cover_line){r->file, r->src};
    }
  }
  return n;
}

static uint32_t line_refs(sema *s, const cover_line *lines, uint32_t nlines, ozni_index dsrc, int part,
                          uint64_t line) {
  uint32_t refs = 0;
  for (uint32_t i = 0; i < nlines; i++) {
    position ps[64];
    uint32_t np = positions_of(s, lines[i].file, lines[i].node, ps, 64);
    bool hit = false;
    for (uint32_t j = 0; j < np; j++) {
      hit = hit || ((ps[j].src == 0 || ps[j].src == dsrc) && ps[j].part == part && ps[j].lo <= line && line <= ps[j].hi);
    }
    refs += hit ? 1 : 0;
  }
  return refs;
}

static uint32_t not_recorded_at(sema *s, ozni_index file, const ozni_node *rec, int part, uint64_t line,
                                ozni_index *anns, uint32_t cap) {
  uint32_t n = 0;
  for (ozni_index c = rec->first; c != 0; c = nd(s, file, c)->next) {
    if (!is_annotation(s, file, c, "notRecorded")) {
      continue;
    }
    bool hit = false;
    for (ozni_index a = nd(s, file, c)->first; a != 0; a = nd(s, file, a)->next) {
      const ozni_node *an = nd(s, file, a);
      uint64_t lo, hi;
      hit = hit || (an->kind == OZNI_N_NamedArg && an->first != 0 && part_index(S(s, an->text)) == part &&
                    line_range(s, file, nd(s, file, an->first), &lo, &hi) && lo <= line && line <= hi);
    }
    if (hit && n < cap) {
      anns[n++] = c;
    }
  }
  return n;
}

static void put_not_recorded(sema *s, ozni_buf *b, ozni_index file, ozni_index ann) {
  ozni_index kind = 0, reason = 0;
  for (ozni_index a = nd(s, file, ann)->first; a != 0; a = nd(s, file, a)->next) {
    const ozni_node *an = nd(s, file, a);
    if (an->kind == OZNI_N_NamedArg && str_is(S(s, an->text), "kind") && an->first != 0) {
      kind = an->first;
    } else if (an->kind == OZNI_N_NamedArg && str_is(S(s, an->text), "reason") && an->first != 0) {
      reason = an->first;
    }
  }
  ozni_buf_puts(b, " ");
  if (kind != 0) {
    ozni_str k = src_text(s, file, nd(s, file, kind));
    ozni_buf_put(b, k.p, k.len);
  } else {
    ozni_buf_puts(b, "-");
  }
  if (reason != 0) {
    ozni_str r = src_text(s, file, nd(s, file, reason));
    ozni_buf_puts(b, " reason=");
    ozni_buf_put(b, r.p, r.len);
  }
}

static void check_coverage(sema *s, ozni_index file, ozni_index recnode, ozni_buf *out) {
  const ozni_node *rec = nd(s, file, recnode);
  ozni_index dsrc = 0, dloc = 0;
  default_source(s, file, rec, &dsrc, &dloc);
  uint64_t counts[4];
  if (!declared_lines(s, file, rec, counts)) {
    return;
  }
  cover_line lines[512];
  uint32_t nlines = cover_lines(s, file, recnode, lines, 512);
  for (int part = 0; part < 4; part++) {
    for (uint64_t line = 1; line <= counts[part] && line <= 10000; line++) {
      uint32_t refs = line_refs(s, lines, nlines, dsrc, part, line);
      ozni_index anns[16];
      uint32_t nann = not_recorded_at(s, file, rec, part, line, anns, 16);
      const char *status = refs > 0 ? "referred" : nann > 0 ? "notRecorded" : "uncovered";
      if (out != nullptr) {
        ozni_buf_puts(out, "  coverage ");
        ozni_buf_puts(out, part_names[part]);
        ozni_buf_puts(out, " ");
        ozni_buf_putu(out, line);
        ozni_buf_puts(out, " ");
        ozni_buf_puts(out, status);
        ozni_buf_puts(out, " refs=");
        ozni_buf_putu(out, refs);
        for (uint32_t i = 0; i < nann; i++) {
          put_not_recorded(s, out, file, anns[i]);
        }
        ozni_buf_puts(out, "\n");
      } else if (refs == 0 && nann == 0) {
        ozni_buf lb = {.a = s->c->allocator};
        ozni_buf_putu(&lb, line);
        ozni_str args[2] = {{part_names[part], (uint32_t)strlen(part_names[part])},
                            S(s, lb.failed ? 0 : intern(s, lb.p != nullptr ? lb.p : "", lb.len))};
        ozni_buf_discard(&lb);
        name_diag(s, OZNI_D_REC_uncoveredLine, file, rec, args, 2);
      }
    }
  }
}

static void check_positions(sema *s, ozni_index file, ozni_index recnode) {
  const ozni_node *rec = nd(s, file, recnode);
  ozni_index dsrc = 0, dloc = 0;
  default_source(s, file, rec, &dsrc, &dloc);
  uint64_t counts[4];
  bool lines = declared_lines(s, file, rec, counts);
  ozni_str name = S(s, rec->text);
  if (dsrc == 0 || !lines) {
    name_diag(s, OZNI_D_REC_sourceMissing, file, rec, &name, 1);
  }
  position ps[1];
  if (servings_origin(s, file, rec) == RO_STATED && positions_of(s, file, recnode, ps, 1) == 0 &&
      !supplied_as(s, file, recnode, ST_HEADER, SK_SERVINGS, SK_SERVINGS)) {
    ozni_str arg = {"servings", 8};
    name_diag(s, OZNI_D_REC_positionMissing, file, rec, &arg, 1);
  }
  for (ozni_index c = rec->first; c != 0; c = nd(s, file, c)->next) {
    if (nd(s, file, c)->kind != OZNI_N_Annotation) {
      missing_positions(s, file, c, false, 0);
    }
  }
  if (lines) {
    unknown_positions(s, file, recnode, dsrc, counts, 0);
  }
}

static void check_supplied_marks(sema *s, ozni_index file, ozni_index recnode, ozni_index node, bool statement,
                                 uint32_t depth) {
  const ozni_node *n = nd(s, file, node);
  supply_target target = node == recnode               ? ST_HEADER
                         : n->kind == OZNI_N_Item      ? ST_LINE
                         : n->kind == OZNI_N_Plate || statement ? ST_STEP
                                                        : ST_OTHER;
  uint32_t count = 0;
  for (ozni_index c = n->first; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *an = nd(s, file, c);
    if (!is_annotation(s, file, c, "supplied")) {
      continue;
    }
    if (++count > 1) {
      mark_problem(s, file, an, "supplied", "duplicate");
      continue;
    }
    const char *problem = supplied_problem(s, file, an, n, target);
    int kind = supplied_kind(s, file, an);
    if (problem == nullptr && kind == SK_IMPLIED && n->kind != OZNI_N_Plate && !makes_step(s, file, node)) {
      problem = "target";
    }
    if (problem == nullptr && kind == SK_SPLIT) {
      position mine[64];
      uint32_t nmine = positions_of(s, file, node, mine, 64);
      if (!shares_position(s, file, recnode, node, mine, nmine, 0)) {
        problem = "split";
      }
    }
    if (problem != nullptr) {
      mark_problem(s, file, an, "supplied", problem);
    }
  }
  for (ozni_index c = n->first; depth < 64 && c != 0; c = nd(s, file, c)->next) {
    if (nd(s, file, c)->kind != OZNI_N_Annotation) {
      check_supplied_marks(s, file, recnode, c, n->kind == OZNI_N_Block, depth + 1);
    }
  }
}

static void check_source_marks(sema *s, ozni_index file, ozni_index node, bool header, uint32_t *nlines) {
  const ozni_node *n = nd(s, file, node);
  if (n->kind == OZNI_N_Annotation && str_is(S(s, n->text), "lines") && header) {
    if (++*nlines == 2) {
      mark_problem(s, file, n, "lines", "duplicate");
    }
    for (ozni_index a = n->first; a != 0; a = nd(s, file, a)->next) {
      const ozni_node *an = nd(s, file, a);
      uint64_t lo, hi;
      if (an->kind != OZNI_N_NamedArg || part_index(S(s, an->text)) < 0) {
        mark_problem(s, file, an, "lines", "part");
      } else if (an->first == 0 || nd(s, file, an->first)->kind != OZNI_N_Number ||
                 !line_range(s, file, nd(s, file, an->first), &lo, &hi)) {
        mark_problem(s, file, an->first != 0 ? nd(s, file, an->first) : an, "lines", "number");
      }
    }
  } else if (n->kind == OZNI_N_Annotation && str_is(S(s, n->text), "notRecorded") && header) {
    bool has_kind = false, has_reason = false, other = false;
    for (ozni_index a = n->first; a != 0; a = nd(s, file, a)->next) {
      const ozni_node *an = nd(s, file, a);
      ozni_str arg = an->kind == OZNI_N_NamedArg ? S(s, an->text) : (ozni_str){"", 0};
      uint64_t lo, hi;
      if (an->kind == OZNI_N_NamedArg && str_is(arg, "kind")) {
        has_kind = an->first != 0 && nd(s, file, an->first)->kind == OZNI_N_Name &&
                   not_recorded_kind(S(s, nd(s, file, an->first)->text)) >= 0;
        other = has_kind && str_is(S(s, nd(s, file, an->first)->text), "other");
      } else if (an->kind == OZNI_N_NamedArg && str_is(arg, "reason")) {
        has_reason = an->first != 0 && nd(s, file, an->first)->kind == OZNI_N_String &&
                     S(s, nd(s, file, an->first)->text).len > 0;
      } else if (an->kind != OZNI_N_NamedArg || part_index(arg) < 0) {
        mark_problem(s, file, an, "notRecorded", "part");
      } else if (an->first == 0 || !line_range(s, file, nd(s, file, an->first), &lo, &hi) || lo < 1) {
        mark_problem(s, file, an->first != 0 ? nd(s, file, an->first) : an, "notRecorded", "number");
      } else if (lo > hi) {
        mark_problem(s, file, nd(s, file, an->first), "notRecorded", "range");
      }
    }
    if (!has_kind) {
      mark_problem(s, file, n, "notRecorded", "kind");
    } else if (other && !has_reason) {
      mark_problem(s, file, n, "notRecorded", "reason");
    }
  } else if (n->kind == OZNI_N_Annotation && str_is(S(s, n->text), "source")) {
    bool placed = false;
    for (ozni_index a = n->first; a != 0; a = nd(s, file, a)->next) {
      placed = placed || nd(s, file, a)->kind == OZNI_N_NamedArg;
    }
    for (ozni_index a = n->first; a != 0; a = nd(s, file, a)->next) {
      const ozni_node *an = nd(s, file, a);
      ozni_index sf, sn;
      if (an->kind == OZNI_N_Name && a == n->first) {
        if (placed && (!find_def(s, an->text, &sf, &sn) || nd(s, sf, sn)->kind != OZNI_N_Source)) {
          ozni_str arg = S(s, an->text);
          diag_node(s, OZNI_D_NAM_undefined, file, an, &arg, 1);
        }
        continue;
      }
      if (an->kind == OZNI_N_NamedArg && str_is(S(s, an->text), "location")) {
        continue;
      }
      uint64_t lo, hi;
      if (an->kind != OZNI_N_NamedArg || part_index(S(s, an->text)) < 0) {
        mark_problem(s, file, an, "source", "part");
      } else if (an->first == 0 || !line_range(s, file, nd(s, file, an->first), &lo, &hi) || lo < 1) {
        mark_problem(s, file, an->first != 0 ? nd(s, file, an->first) : an, "source", "number");
      } else if (lo > hi) {
        mark_problem(s, file, nd(s, file, an->first), "source", "range");
      }
    }
  }
  if (n->kind == OZNI_N_Annotation) {
    return;
  }
  for (ozni_index c = n->first; c != 0; c = nd(s, file, c)->next) {
    check_source_marks(s, file, c, header && nd(s, file, c)->kind == OZNI_N_Annotation, nlines);
  }
}
static const char *const slot_names[] = {"servings", "ingredient", "amount", "step", "argument", "duration"};

static void record_dump(sema *s, const ozni_module *m, const ozni_node *n) {
  ozni_buf *b = s->out;
  ozni_str name = S(s, n->text);
  ozni_buf_puts(b, "record ");
  ozni_buf_put(b, name.p, name.len);
  ozni_buf_puts(b, record_on(s, m) ? " checks=on\n" : " checks=off\n");
  ozni_index dsrc = 0, dloc = 0;
  default_source(s, m->file, n, &dsrc, &dloc);
  ozni_buf_puts(b, "  source ");
  if (dsrc == 0) {
    ozni_buf_puts(b, "-");
  } else {
    ozni_str sn = S(s, dsrc);
    ozni_buf_put(b, sn.p, sn.len);
    put_location(s, b, m->file, dloc);
  }
  ozni_buf_puts(b, "\n  lines ");
  uint64_t counts[4];
  if (declared_lines(s, m->file, n, counts)) {
    for (int k = 0; k < 4; k++) {
      ozni_buf_puts(b, k == 0 ? "" : " ");
      ozni_buf_puts(b, part_names[k]);
      ozni_buf_puts(b, "=");
      ozni_buf_putu(b, counts[k]);
    }
  } else {
    ozni_buf_puts(b, "-");
  }
  ozni_buf_puts(b, "\n");
  for (ozni_index k = 0; k < ozni_table_count(s->rslots); k++) {
    const rslot *r = ozni_table_get(s->rslots, k);
    ozni_buf_puts(b, "  ");
    ozni_buf_puts(b, slot_names[r->slot]);
    if (r->slot == RS_STEP || r->slot == RS_ARGUMENT || r->slot == RS_DURATION) {
      ozni_buf_puts(b, " %");
      ozni_buf_putu(b, r->node);
    }
    ozni_str label = S(s, r->label), pname = S(s, r->name);
    if (r->slot == RS_STEP || r->slot == RS_INGREDIENT || r->slot == RS_AMOUNT) {
      ozni_buf_puts(b, " ");
      ozni_buf_put(b, label.p, label.len);
    } else if (r->slot == RS_ARGUMENT) {
      ozni_buf_puts(b, " ");
      ozni_buf_put(b, pname.p, pname.len);
    }
    ozni_index ann;
    int kind = 0;
    uint8_t origin = slot_origin(s, r, &ann, &kind);
    ozni_buf_puts(b, " ");
    ozni_buf_puts(b, origin_names[origin]);
    if (ann != 0) {
      ozni_buf_puts(b, " kind=");
      ozni_buf_puts(b, supplied_kinds[kind]);
      ozni_str reason = src_text(s, r->file, nd(s, r->file, supplied_reason(s, r->file, nd(s, r->file, ann))));
      ozni_buf_puts(b, " reason=");
      ozni_buf_put(b, reason.p, reason.len);
    }
    if (r->slot != RS_DURATION && r->src != 0) {
      put_positions(s, b, r->file, r->src, dsrc, r->slot == RS_SERVINGS);
    }
    ozni_buf_puts(b, "\n");
  }
  check_coverage(s, m->file, s->dish_node, b);
}

static void json_name(sema *s, ozni_buf *b, ozni_index name) {
  if (name == 0) {
    ozni_buf_puts(b, "null");
    return;
  }
  ozni_str v = S(s, name);
  ozni_buf_json(b, v.p, v.len);
}

static void json_string_node(sema *s, ozni_buf *b, ozni_index file, ozni_index node) {
  if (node == 0 || nd(s, file, node)->kind != OZNI_N_String) {
    ozni_buf_puts(b, "null");
    return;
  }
  ozni_str v = S(s, nd(s, file, node)->text);
  ozni_buf_json(b, v.p, v.len);
}

static ozni_index line_location(sema *s, ozni_index file, ozni_index node) {
  ozni_index loc = 0;
  for (ozni_index c = nd(s, file, node)->first; c != 0; c = nd(s, file, c)->next) {
    for (ozni_index a = is_annotation(s, file, c, "source") ? nd(s, file, c)->first : 0; a != 0;
         a = nd(s, file, a)->next) {
      if (nd(s, file, a)->kind == OZNI_N_NamedArg && str_is(S(s, nd(s, file, a)->text), "location") && loc == 0) {
        loc = nd(s, file, a)->first;
      }
    }
  }
  return loc;
}

static void json_not_recorded(sema *s, ozni_buf *b, ozni_index file, ozni_index ann) {
  ozni_index kind = 0, reason = 0;
  for (ozni_index a = nd(s, file, ann)->first; a != 0; a = nd(s, file, a)->next) {
    const ozni_node *an = nd(s, file, a);
    if (an->kind == OZNI_N_NamedArg && str_is(S(s, an->text), "kind") && an->first != 0 &&
        nd(s, file, an->first)->kind == OZNI_N_Name && not_recorded_kind(S(s, nd(s, file, an->first)->text)) >= 0) {
      kind = nd(s, file, an->first)->text;
    } else if (an->kind == OZNI_N_NamedArg && str_is(S(s, an->text), "reason") && an->first != 0) {
      reason = an->first;
    }
  }
  ozni_buf_puts(b, "{\"kind\":");
  json_name(s, b, kind);
  ozni_buf_puts(b, ",\"reason\":");
  json_string_node(s, b, file, reason);
  ozni_buf_puts(b, "}");
}

static void record_json(sema *s, const ozni_module *m, const ozni_node *n) {
  ozni_buf *b = s->c->record_json;
  if (b->len > 0) {
    ozni_buf_puts(b, ",");
  }
  ozni_index file = m->file;
  ozni_buf_puts(b, "{\"dish\":");
  json_name(s, b, n->text);
  ozni_buf_puts(b, record_on(s, m) ? ",\"checks\":true,\"source\":" : ",\"checks\":false,\"source\":");
  ozni_index dsrc = 0, dloc = 0;
  default_source(s, file, n, &dsrc, &dloc);
  if (dsrc == 0) {
    ozni_buf_puts(b, "null");
  } else {
    ozni_buf_puts(b, "{\"name\":");
    json_name(s, b, dsrc);
    ozni_buf_puts(b, ",\"location\":");
    json_string_node(s, b, file, dloc);
    ozni_buf_puts(b, "}");
  }
  ozni_buf_puts(b, ",\"lines\":");
  uint64_t counts[4];
  bool lines = declared_lines(s, file, n, counts);
  for (int k = 0; k < 4; k++) {
    ozni_buf_puts(b, !lines ? (k == 0 ? "null" : "") : k == 0 ? "{\"" : ",\"");
    if (lines) {
      ozni_buf_puts(b, part_names[k]);
      ozni_buf_puts(b, "\":");
      ozni_buf_putu(b, counts[k]);
    }
  }
  ozni_buf_puts(b, lines ? "},\"slots\":[" : ",\"slots\":[");
  for (ozni_index k = 0; k < ozni_table_count(s->rslots); k++) {
    const rslot *r = ozni_table_get(s->rslots, k);
    ozni_index ann;
    int kind = 0;
    uint8_t origin = slot_origin(s, r, &ann, &kind);
    ozni_buf_puts(b, k == 0 ? "{\"slot\":\"" : ",{\"slot\":\"");
    ozni_buf_puts(b, slot_names[r->slot]);
    ozni_buf_puts(b, "\",\"origin\":");
    if (origin == RO_NULL) {
      ozni_buf_puts(b, "null");
    } else {
      ozni_buf_puts(b, "\"");
      ozni_buf_puts(b, origin_names[origin]);
      ozni_buf_puts(b, "\"");
    }
    ozni_buf_puts(b, ",\"positions\":[");
    position ps[64];
    uint32_t np = r->slot != RS_DURATION && r->src != 0 ? positions_of(s, r->file, r->src, ps, 64) : 0;
    for (uint32_t i = 0; i < np; i++) {
      ozni_buf_puts(b, i == 0 ? "{\"source\":" : ",{\"source\":");
      json_name(s, b, ps[i].src != 0 ? ps[i].src : dsrc);
      ozni_buf_puts(b, ",\"part\":\"");
      ozni_buf_puts(b, part_names[ps[i].part]);
      ozni_buf_puts(b, "\",\"from\":");
      ozni_buf_putu(b, ps[i].lo);
      ozni_buf_puts(b, ",\"to\":");
      ozni_buf_putu(b, ps[i].hi);
      ozni_buf_puts(b, "}");
    }
    ozni_buf_puts(b, "]");
    if (r->slot != RS_SERVINGS) {
      ozni_buf_puts(b, ",\"label\":");
      json_name(s, b, r->label);
    }
    if (r->slot == RS_STEP || r->slot == RS_ARGUMENT || r->slot == RS_DURATION) {
      ozni_buf_puts(b, ",\"node\":");
      ozni_buf_putu(b, r->node);
    }
    if (r->slot == RS_ARGUMENT) {
      ozni_buf_puts(b, ",\"name\":");
      json_name(s, b, r->name);
    }
    if (ann != 0) {
      ozni_buf_puts(b, ",\"kind\":\"");
      ozni_buf_puts(b, supplied_kinds[kind]);
      ozni_buf_puts(b, "\",\"reason\":");
      json_string_node(s, b, r->file, supplied_reason(s, r->file, nd(s, r->file, ann)));
    }
    ozni_index loc = r->slot != RS_DURATION && r->slot != RS_SERVINGS && r->src != 0 ? line_location(s, r->file, r->src) : 0;
    if (loc != 0) {
      ozni_buf_puts(b, ",\"location\":");
      json_string_node(s, b, r->file, loc);
    }
    ozni_buf_puts(b, "}");
  }
  ozni_buf_puts(b, "],\"coverage\":[");
  cover_line clines[512];
  uint32_t nlines = lines ? cover_lines(s, file, s->dish_node, clines, 512) : 0;
  bool first = true;
  for (int part = 0; lines && part < 4; part++) {
    for (uint64_t line = 1; line <= counts[part] && line <= 10000; line++) {
      uint32_t refs = line_refs(s, clines, nlines, dsrc, part, line);
      ozni_index anns[16];
      uint32_t nann = not_recorded_at(s, file, n, part, line, anns, 16);
      ozni_buf_puts(b, first ? "{\"part\":\"" : ",{\"part\":\"");
      first = false;
      ozni_buf_puts(b, part_names[part]);
      ozni_buf_puts(b, "\",\"line\":");
      ozni_buf_putu(b, line);
      ozni_buf_puts(b, ",\"refs\":");
      ozni_buf_putu(b, refs);
      ozni_buf_puts(b, refs > 0 ? ",\"status\":\"referred\"" : nann > 0 ? ",\"status\":\"notRecorded\"" : ",\"status\":\"uncovered\"");
      ozni_buf_puts(b, ",\"notRecorded\":[");
      for (uint32_t i = 0; i < nann; i++) {
        ozni_buf_puts(b, i == 0 ? "" : ",");
        json_not_recorded(s, b, file, anns[i]);
      }
      ozni_buf_puts(b, "]}");
    }
  }
  ozni_buf_puts(b, "]}");
}

static void eval_dish(sema *s, ozni_index mi, const ozni_def *d) {
  const ozni_module *m = mod_at(s, mi);
  const ozni_node *n = nd(s, m->file, d->node);
  s->mod = mi;
  s->file = m->file;
  s->step_no = 0;
  s->entry_dish = s->c->set.entry != nullptr && str_is(S(s, n->text), s->c->set.entry);
  s->entry_run = s->entry_dish;
  if (s->decl_ings != nullptr) {
    ozni_table_truncate(s->decl_ings, 0);
  }
  s->dish_file = m->file;
  s->dish_node = d->node;
  s->small_seen = ozni_table_new(s->c->arena, sizeof(ozni_index));
  s->picks = ozni_table_new(s->c->arena, sizeof(pick_range));
  s->scope = ozni_table_new(s->c->arena, sizeof(binding));
  if (s->scope == nullptr) {
    s->c->oom = true;
    return;
  }
  if ((s->steps || s->requires) && s->out != nullptr) {
    ozni_buf_puts(s->out, n->kind == OZNI_N_Menu ? "menu " : "recipe ");
    ozni_str name = S(s, n->text);
    ozni_buf_put(s->out, name.p, name.len);
    ozni_buf_puts(s->out, "\n");
  }
  s->portions = ozni_table_new(s->c->arena, sizeof(food *));
  s->values = ozni_table_new(s->c->arena, sizeof(tracked));
  s->untracked = 0;
  s->reqs = ozni_table_new(s->c->arena, sizeof(ozni_index));
  s->variant_acts = ozni_table_new(s->c->arena, sizeof(act_ref));
  s->wave_names = ozni_table_new(s->c->arena, sizeof(ozni_index));
  s->wave_no = 0;
  s->choice_no = 0;
  s->ir_count = 0;
  s->ir_base = ir_on(s) ? ozni_table_count(s->ir.nodes) : 0;
  s->rec_dish = n->kind == OZNI_N_Recipe;
  if (s->stmt_counts != nullptr) {
    ozni_table_truncate(s->stmt_counts, 0);
  }
  if (s->rslots != nullptr) {
    ozni_table_truncate(s->rslots, 0);
    rslot_add(s, (rslot){RS_SERVINGS, servings_origin(s, m->file, n), 0, 0, 0, m->file, d->node});
  }
  if (s->wave_names == nullptr) {
    s->c->oom = true;
    return;
  }
  s->last = unknown();
  s->last_node = 0;
  s->broken = false;
  if (s->portions == nullptr || s->reqs == nullptr || s->variant_acts == nullptr) {
    s->c->oom = true;
    return;
  }
  s->servings = (ozni_qty){0};
  s->servings_bad = s->options_servings_bad;
  for (ozni_index c = n->first; c != 0; c = nd(s, m->file, c)->next) {
    const ozni_node *cn = nd(s, m->file, c);
    if (cn->kind == OZNI_N_Param) {
      eval_param(s, m->file, c);
    }
  }
  check_diners(s, n);
  for (ozni_index c = n->first; c != 0; c = nd(s, m->file, c)->next) {
    if (nd(s, m->file, c)->kind == OZNI_N_Block) {
      eval_block(s, c);
    }
  }
  if (n->kind == OZNI_N_Recipe) {
    check_recipe_output(s, m->file, n, dish_result(s));
  }
  if (n->kind == OZNI_N_Recipe && record_on(s, m)) {
    servings_missing(s, m->file, n);
    uint32_t nlines = 0;
    check_source_marks(s, m->file, d->node, true, &nlines);
    check_supplied_marks(s, m->file, d->node, d->node, false, 0);
    check_positions(s, m->file, d->node);
    check_coverage(s, m->file, d->node, nullptr);
  }
  if (s->entry_dish && n->kind == OZNI_N_Recipe) {
    wrap_plate(s, m->file, d->node);
  }
  if (s->requires && s->out != nullptr) {
    put_requirements(s);
  }
  if (s->ir_print && s->out != nullptr && (s->c->set.entry == nullptr || s->entry_dish)) {
    ir_dump(s, n->text);
  }
  if (s->record_print && s->rec_dish && s->out != nullptr && (s->c->set.entry == nullptr || s->entry_dish)) {
    record_dump(s, m, n);
  }
  if (s->c->record_json != nullptr && s->rec_dish && (s->c->set.entry == nullptr || s->entry_dish)) {
    record_json(s, m, n);
  }
  if (s->c->ir_json != nullptr && ir_on(s) && (s->c->set.entry == nullptr || s->entry_dish)) {
    ir_json(s, n->text);
  }
  if (s->schedule && s->out != nullptr && (s->c->set.entry == nullptr || s->entry_dish)) {
    schedule_dish(s, n->text);
  }
  if (s->entry_dish && n->kind == OZNI_N_Recipe) {
    wrap_entry(s, m->file, n);
  }
  if (s->entry_dish && n->kind == OZNI_N_Menu && !has_serve(s, m->file, n)) {
    no_plating(s, m->file, n);
  }
  if (s->entry_dish) {
    level_assumptions(s, m->file, n);
  }
  finish_dish(s);
  s->entry_dish = false;
  s->entry_run = false;
}

static bool effect_reaches(sema *s, ozni_index file, ozni_index action, ozni_index type, ozni_index axis,
                           ozni_index wanted) {
  const ozni_node *t = nd(s, file, type);
  for (ozni_index ta = t->kind == OZNI_N_TypeRef ? t->first : 0; ta != 0; ta = nd(s, file, ta)->next) {
    if (nd(s, file, ta)->kind != OZNI_N_TypeArgs) {
      continue;
    }
    for (ozni_index alt = nd(s, file, ta)->first; alt != 0; alt = nd(s, file, alt)->next) {
      for (ozni_index a = nd(s, file, alt)->first; a != 0; a = nd(s, file, a)->next) {
        const ozni_node *an = nd(s, file, a);
        if (an->kind != OZNI_N_StateArg || an->text != axis || an->first == 0) {
          continue;
        }
        const ozni_node *v = nd(s, file, an->first);
        ozni_index name = v->kind == OZNI_N_Call && v->first != 0 ? nd(s, file, v->first)->text : v->text;
        if (name == wanted) {
          return true;
        }
        for (ozni_index c = nd(s, file, action)->first; v->kind == OZNI_N_Name && c != 0; c = nd(s, file, c)->next) {
          if (nd(s, file, c)->kind == OZNI_N_Param && nd(s, file, c)->text == v->text) {
            return true;
          }
        }
      }
    }
  }
  return false;
}

static bool value_reachable(sema *s, ozni_index axis, ozni_index wanted) {
  for (ozni_index mi = 0; mi < ozni_table_count(s->pr->modules); mi++) {
    const ozni_module *m = mod_at(s, mi);
    for (ozni_index d = 0; d < ozni_table_count(m->defs); d++) {
      const ozni_node *n = nd(s, m->file, def_at(s, mi, d)->node);
      if (n->kind == OZNI_N_Action) {
        for (ozni_index c = n->first; c != 0; c = nd(s, m->file, c)->next) {
          if (nd(s, m->file, c)->kind == OZNI_N_Output && nd(s, m->file, c)->first != 0 &&
              effect_reaches(s, m->file, def_at(s, mi, d)->node, nd(s, m->file, c)->first, axis, wanted)) {
            return true;
          }
        }
      } else if (n->kind == OZNI_N_Ingredient) {
        ozni_index init = field_first(s, m->file, def_at(s, mi, d)->node, "initial");
        ozni_index rec = init != 0 ? nd(s, m->file, init)->first : 0;
        for (ozni_index e = rec != 0 && nd(s, m->file, rec)->kind == OZNI_N_Record ? nd(s, m->file, rec)->first : 0;
             e != 0; e = nd(s, m->file, e)->next) {
          const ozni_node *en = nd(s, m->file, e);
          if (en->text == axis && en->first != 0 && nd(s, m->file, en->first)->text == wanted) {
            return true;
          }
        }
      }
    }
  }
  return false;
}

static void check_contradictions(sema *s, ozni_index mi, ozni_index axis, ozni_index afile, ozni_index anode) {
  const ozni_module *m = mod_at(s, mi);
  axis_state st = {.axis = axis, .file = afile, .node = anode, .kind = AX_ORDERED};
  for (ozni_index d = 0; d < ozni_table_count(m->defs); d++) {
    const ozni_node *n = nd(s, m->file, def_at(s, mi, d)->node);
    if (n->kind != OZNI_N_Action) {
      continue;
    }
    int need = -1;
    ozni_index set_to = 0;
    for (ozni_index c = n->first; c != 0; c = nd(s, m->file, c)->next) {
      const ozni_node *cn = nd(s, m->file, c);
      ozni_index type = cn->first;
      if ((cn->kind != OZNI_N_Param && cn->kind != OZNI_N_Output) || type == 0 ||
          nd(s, m->file, type)->kind != OZNI_N_TypeRef) {
        continue;
      }
      for (ozni_index ta = nd(s, m->file, type)->first; ta != 0; ta = nd(s, m->file, ta)->next) {
        if (nd(s, m->file, ta)->kind != OZNI_N_TypeArgs) {
          continue;
        }
        ozni_index alt = nd(s, m->file, ta)->first;
        for (ozni_index a = alt != 0 ? nd(s, m->file, alt)->first : 0; a != 0; a = nd(s, m->file, a)->next) {
          const ozni_node *an = nd(s, m->file, a);
          if (an->kind != OZNI_N_StateArg || an->text != axis || an->first == 0) {
            continue;
          }
          ozni_index v = nd(s, m->file, an->first)->text;
          ozni_str op = S(s, an->text2);
          if (cn->kind == OZNI_N_Param && str_is(op, ">=")) {
            need = axis_value_index(s, &st, v);
          } else if (cn->kind == OZNI_N_Output && str_is(op, ":")) {
            set_to = v;
          }
        }
      }
    }
    int to = set_to != 0 ? axis_value_index(s, &st, set_to) : -1;
    if (need >= 0 && to >= 0 && to < need) {
      ozni_str args[3] = {{"contradiction", 13}, S(s, axis), S(s, set_to)};
      diag_node(s, OZNI_D_TYP_axisDefinition, m->file, n, args, 3);
    }
  }
}

static void check_axes(sema *s) {
  for (ozni_index mi = 0; mi < ozni_table_count(s->pr->modules); mi++) {
    const ozni_module *m = mod_at(s, mi);
    if (m->is_std) {
      continue;
    }
    for (ozni_index d = 0; d < ozni_table_count(m->defs); d++) {
      const ozni_def *e = def_at(s, mi, d);
      const ozni_node *n = nd(s, m->file, e->node);
      if (n->kind != OZNI_N_Axis) {
        continue;
      }
      bool first = true;
      for (ozni_index v = n->first; v != 0; v = nd(s, m->file, v)->next) {
        const ozni_node *vn = nd(s, m->file, v);
        if (vn->kind != OZNI_N_Value) {
          continue;
        }
        bool set_axis = str_is(S(s, n->text2), "set");
        if ((!first || set_axis) && !value_reachable(s, n->text, vn->text)) {
          ozni_str args[3] = {{"unreachable", 11}, S(s, n->text), S(s, vn->text)};
          diag_node(s, OZNI_D_TYP_axisDefinition, m->file, vn, args, 3);
        }
        first = false;
      }
      if (str_is(S(s, n->text2), "ordered")) {
        for (ozni_index mj = 0; mj < ozni_table_count(s->pr->modules); mj++) {
          if (!mod_at(s, mj)->is_std) {
            check_contradictions(s, mj, n->text, m->file, e->node);
          }
        }
      }
    }
  }
}

typedef enum takes_kind { TT_DIM, TT_OTHER, TT_SILENT } takes_kind;

typedef struct takes_type {
  takes_kind kind;
  ozni_dimvec d;
  ozni_str other;
} takes_type;

static takes_type takes_type_of(sema *s, ozni_index file, ozni_index e, ozni_index afile, ozni_index anode);

static takes_type takes_same(sema *s, ozni_index file, ozni_index a0, ozni_index a1, ozni_index afile,
                             ozni_index anode) {
  takes_type l = takes_type_of(s, file, a0, afile, anode), r = takes_type_of(s, file, a1, afile, anode);
  if (l.kind != TT_DIM || r.kind != TT_DIM) {
    return l.kind != TT_DIM ? l : r;
  }
  if (!dims_equal(l.d, r.d)) {
    ozni_str args[2] = {S(s, dim_name_text(s, l.d)), S(s, dim_name_text(s, r.d))};
    diag_node(s, OZNI_D_TYP_dimension, file, nd(s, file, a1), args, 2);
    l.kind = TT_SILENT;
  }
  return l;
}

static takes_type takes_type_of(sema *s, ozni_index file, ozni_index e, ozni_index afile, ozni_index anode) {
  const ozni_node *n = nd(s, file, e);
  takes_type out = {TT_OTHER, {{0}}, src_text(s, file, n)};
  ozni_index a0 = n->first, a1 = a0 != 0 ? nd(s, file, a0)->next : 0;
  ozni_str op = S(s, n->text);
  if (n->kind == OZNI_N_Quantity) {
    ozni_qty q;
    out.kind = qty_of(s, mod_at_node(s, file, e), file, e, &q, true) ? TT_DIM : TT_SILENT;
    out.d = q.d;
  } else if (n->kind == OZNI_N_Number || n->kind == OZNI_N_NumberRange) {
    out.kind = TT_DIM;
  } else if (n->kind == OZNI_N_Name) {
    for (ozni_index c = nd(s, afile, anode)->first; c != 0; c = nd(s, afile, c)->next) {
      if (nd(s, afile, c)->kind != OZNI_N_Param || nd(s, afile, c)->text != n->text) {
        continue;
      }
      ozni_index range, ptype = field_type_node(s, afile, c);
      const ozni_node *bn = ptype != 0 ? nd(s, afile, base_type(s, afile, ptype, &range)) : nullptr;
      int dim = bn != nullptr && bn->kind == OZNI_N_TypeRef ? dim_index(s, bn->text) : -1;
      if (dim >= 0) {
        out.kind = TT_DIM;
        out.d.e[dim] = 1;
      } else if (ptype != 0) {
        out.other = src_text(s, afile, nd(s, afile, ptype));
      }
      break;
    }
  } else if (n->kind == OZNI_N_Unary && str_is(op, "-") && a0 != 0) {
    return takes_type_of(s, file, a0, afile, anode);
  } else if (a1 != 0 && (n->kind == OZNI_N_Range || (n->kind == OZNI_N_Binary && (str_is(op, "+") || str_is(op, "-"))))) {
    return takes_same(s, file, a0, a1, afile, anode);
  } else if (a1 != 0 && n->kind == OZNI_N_Binary && (str_is(op, "*") || str_is(op, "/"))) {
    takes_type l = takes_type_of(s, file, a0, afile, anode), r = takes_type_of(s, file, a1, afile, anode);
    if (l.kind != TT_DIM || r.kind != TT_DIM) {
      return l.kind != TT_DIM ? l : r;
    }
    out.kind = TT_DIM;
    out.d = dims_combine(l.d, r.d, str_is(op, "*") ? 1 : -1);
  } else if (n->kind == OZNI_N_Call && a1 != 0 && nd(s, file, a0)->kind == OZNI_N_Name) {
    ozni_str fn = S(s, nd(s, file, a0)->text);
    ozni_index a2 = nd(s, file, a1)->next;
    if ((str_is(fn, "min") || str_is(fn, "max")) && a2 != 0) {
      return takes_same(s, file, a1, a2, afile, anode);
    }
    if (str_is(fn, "ceil") || str_is(fn, "floor")) {
      return takes_type_of(s, file, a1, afile, anode);
    }
    int made = str_is(fn, "heating")  ? dim_named(s, LANG(Time))
               : str_is(fn, "volume") ? dim_named(s, LANG(Volume))
                                      : -1;
    if (str_is(fn, "len")) {
      out.kind = TT_DIM;
    } else if (made >= 0) {
      out.kind = TT_DIM;
      out.d.e[made] = 1;
    }
  }
  return out;
}

static bool diag_inside(const sema *s, ozni_index file, const ozni_node *n) {
  for (ozni_index k = 0; k < ozni_table_count(s->c->diags); k++) {
    const ozni_diag *d = ozni_table_get(s->c->diags, k);
    if (d->span.file == file && d->span.start >= n->span.start && d->span.end <= n->span.end) {
      return true;
    }
  }
  return false;
}

static void check_takes(sema *s, ozni_index file, ozni_index holder, ozni_index afile, ozni_index anode) {
  int time = dim_named(s, LANG(Time)), count = dim_named(s, LANG(Count));
  for (ozni_index c = nd(s, file, holder)->first; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *cn = nd(s, file, c);
    if (cn->kind == OZNI_N_Variant) {
      check_takes(s, file, c, afile, anode);
    }
    ozni_index e = cn->kind == OZNI_N_Takes ? cn->first : 0;
    if (e == 0 || nd(s, file, e)->kind == OZNI_N_Annotation || time < 0) {
      continue;
    }
    takes_type t = takes_type_of(s, file, e, afile, anode);
    ozni_dimvec want = {{0}}, got = t.d;
    want.e[time] = 1;
    if (count >= 0) {
      got.e[count] = 0;
    }
    if (t.kind == TT_SILENT || (t.kind == TT_DIM && dims_equal(got, want)) || diag_inside(s, file, nd(s, file, e))) {
      continue;
    }
    ozni_str args[2] = {t.kind == TT_DIM ? S(s, dim_name_text(s, t.d)) : t.other, S(s, dim_name_text(s, want))};
    diag_node(s, OZNI_D_TYP_dimension, file, nd(s, file, e), args, 2);
  }
}

static void check_duration(sema *s, ozni_index file, ozni_index anode) {
  const ozni_node *an = nd(s, file, anode);
  ozni_str name = S(s, an->text);
  bool needed = takes_in(s, file, anode) == 0 && !field_on(s, file, anode, "combine") &&
                !str_is(name, LANG(clean)) && !str_is(name, LANG(wipe));
  for (ozni_index c = an->first; c != 0; c = nd(s, file, c)->next) {
    needed = needed && nd(s, file, c)->kind != OZNI_N_Steps;
  }
  if (!needed) {
    return;
  }
  act_ref vars[32];
  uint32_t start, end, nv = variant_list(s, file, anode, vars, 32);
  if (nv == 0) {
    name_span(an, name, &start, &end);
    diag(s, OZNI_D_TYP_durationMissing, file, start, end, &name, 1);
  }
  for (uint32_t k = 0; k < nv; k++) {
    const ozni_node *vn = nd(s, vars[k].file, vars[k].node);
    if (takes_in(s, vars[k].file, vars[k].node) != 0) {
      continue;
    }
    ozni_str vname = S(s, vn->text);
    ozni_buf b = {.a = s->c->allocator};
    ozni_buf_put(&b, name.p, name.len);
    ozni_buf_puts(&b, "/");
    ozni_buf_put(&b, vname.p, vname.len);
    if (b.failed) {
      s->c->oom = true;
    } else {
      ozni_str arg = S(s, intern(s, b.p, b.len));
      name_span(vn, vname, &start, &end);
      diag(s, OZNI_D_TYP_durationMissing, vars[k].file, start, end, &arg, 1);
    }
    ozni_buf_discard(&b);
  }
}

static void check_durations(sema *s) {
  for (ozni_index mi = 0; mi < ozni_table_count(s->pr->modules); mi++) {
    const ozni_module *m = mod_at(s, mi);
    s->mod = mi;
    for (ozni_index d = 0; m->defs != nullptr && d < ozni_table_count(m->defs); d++) {
      ozni_index an = def_at(s, mi, d)->node;
      if (nd(s, m->file, an)->kind == OZNI_N_Action) {
        check_takes(s, m->file, an, m->file, an);
        check_duration(s, m->file, an);
      }
    }
    for (ozni_index c = nd(s, m->file, m->root)->first; c != 0; c = nd(s, m->file, c)->next) {
      ozni_index tf, tn;
      if (nd(s, m->file, c)->kind == OZNI_N_Extend && find_from(s, m->file, nd(s, m->file, c)->text, &tf, &tn) &&
          nd(s, tf, tn)->kind == OZNI_N_Action) {
        check_takes(s, m->file, c, tf, tn);
      }
    }
  }
}

static void effect_form(sema *s, ozni_index file, ozni_index anode, uint32_t start, uint32_t end) {
  ozni_str args[2] = {S(s, nd(s, file, anode)->text), {s->c->srcs[file].text + start, end - start}};
  diag(s, OZNI_D_TYP_effectForm, file, start, end, args, 2);
}

static void check_effect_value(sema *s, ozni_index file, ozni_index anode, const ozni_node *an) {
  ozni_index xf, xn;
  if (!find_axis(s, file, an->text, &xf, &xn)) {
    ozni_str arg = S(s, an->text);
    diag_node(s, OZNI_D_NAM_undefined, file, an, &arg, 1);
    return;
  }
  if (an->first == 0) {
    return;
  }
  const ozni_node *v = nd(s, file, an->first);
  const ozni_node *vn = v->kind == OZNI_N_Call && v->first != 0 ? nd(s, file, v->first) : v;
  bool ok = false;
  for (ozni_index c = nd(s, xf, xn)->first; vn->kind == OZNI_N_Name && c != 0; c = nd(s, xf, c)->next) {
    ok = ok || (nd(s, xf, c)->kind == OZNI_N_Value && nd(s, xf, c)->text == vn->text);
  }
  for (ozni_index c = nd(s, file, anode)->first; v->kind == OZNI_N_Name && c != 0; c = nd(s, file, c)->next) {
    ok = ok || (nd(s, file, c)->kind == OZNI_N_Param && nd(s, file, c)->text == v->text);
  }
  if (!ok) {
    ozni_str args[2] = {S(s, an->text), src_text(s, file, vn)};
    diag_node(s, OZNI_D_TYP_axisValue, file, vn, args, 2);
  }
}

static void check_output(sema *s, ozni_index file, ozni_index anode, ozni_index out) {
  const ozni_node *on = nd(s, file, out);
  if (on->kind == OZNI_N_TupleType) {
    for (ozni_index c = on->first; c != 0; c = nd(s, file, c)->next) {
      check_output(s, file, anode, c);
    }
    return;
  }
  ozni_index targs = 0;
  for (ozni_index c = on->kind == OZNI_N_TypeRef ? on->first : 0; c != 0 && targs == 0; c = nd(s, file, c)->next) {
    targs = nd(s, file, c)->kind == OZNI_N_TypeArgs ? c : 0;
  }
  if (targs == 0) {
    return;
  }
  bool named = false;
  for (ozni_index c = nd(s, file, anode)->first; c != 0; c = nd(s, file, c)->next) {
    named = named || (nd(s, file, c)->kind == OZNI_N_Param && nd(s, file, c)->text == on->text);
  }
  ozni_index df, dn, alt = nd(s, file, targs)->first;
  uint32_t args_start = nd(s, file, targs)->span.start;
  if (!named) {
    if (find_from(s, file, on->text, &df, &dn) && nd(s, df, dn)->kind == OZNI_N_Ingredient) {
      effect_form(s, file, anode, args_start, on->span.end);
    }
    return;
  }
  if (output_param(s, file, anode, out) == 0) {
    return;
  }
  if (alt != 0 && nd(s, file, alt)->next != 0) {
    effect_form(s, file, anode, args_start, on->span.end);
    return;
  }
  for (ozni_index a = alt != 0 ? nd(s, file, alt)->first : 0; a != 0; a = nd(s, file, a)->next) {
    const ozni_node *an = nd(s, file, a);
    ozni_str op = an->kind == OZNI_N_StateArg ? S(s, an->text2) : (ozni_str){"", 0};
    bool trait = an->kind == OZNI_N_BareArg && find_from(s, file, an->text, &df, &dn) &&
                 nd(s, df, dn)->kind == OZNI_N_Trait;
    if (an->kind == OZNI_N_StateArg && (str_is(op, ":") || str_is(op, "has"))) {
      check_effect_value(s, file, anode, an);
    } else if (an->kind != OZNI_N_BareArg || trait) {
      effect_form(s, file, anode, an->span.start, an->span.end);
    }
  }
}

static void check_part_names(sema *s, ozni_index file, ozni_index decl) {
  ozni_index ps = child_section(s, file, decl, "parts");
  for (ozni_index p = ps != 0 ? nd(s, file, ps)->first : 0; p != 0; p = nd(s, file, p)->next) {
    const ozni_node *pn = nd(s, file, p);
    ozni_index tf, tn;
    if (is_part_node(pn) && find_from(s, file, pn->text, &tf, &tn) && nd(s, tf, tn)->kind == OZNI_N_Trait) {
      ozni_str arg = S(s, pn->text);
      uint32_t end = pn->name_end > pn->name_start ? pn->name_end : pn->span.end;
      uint32_t start = pn->name_end > pn->name_start ? pn->name_start : pn->span.start;
      diag(s, OZNI_D_NAM_partTraitClash, file, start, end, &arg, 1);
    }
  }
}

static void load_rules(sema *s) {
  s->wrules = ozni_table_new(s->c->arena, sizeof(wrule));
  if (s->wrules == nullptr) {
    s->c->oom = true;
    return;
  }
  for (int pass = 0; pass < 2; pass++) {
    for (ozni_index mi = 0; mi < ozni_table_count(s->pr->modules); mi++) {
      const ozni_module *m = mod_at(s, mi);
      if (m->is_std != (pass == 0)) {
        continue;
      }
      for (ozni_index d = nd(s, m->file, m->root)->first; d != 0; d = nd(s, m->file, d)->next) {
        const ozni_node *dn = nd(s, m->file, d);
        ozni_index after = dn->kind == OZNI_N_Rule && !ozni_project_reserved(s->pr, m, dn) ? dn->first : 0;
        if (after == 0 || nd(s, m->file, after)->kind != OZNI_N_TypeRef) {
          continue;
        }
        wrule r = {m->file, d, nd(s, m->file, after)->text, false};
        for (ozni_index c = dn->first; c != 0; c = nd(s, m->file, c)->next) {
          r.fixed = r.fixed || (nd(s, m->file, c)->kind == OZNI_N_Annotation &&
                                str_is(S(s, nd(s, m->file, c)->text), "fixed"));
        }
        bool done = false;
        for (ozni_index k = 0; k < ozni_table_count(s->wrules) && !done; k++) {
          wrule *old = ozni_table_at(s->wrules, k);
          if (old->after != r.after) {
            continue;
          }
          done = true;
          if (old->fixed) {
            ozni_str arg = S(s, r.after);
            bool allergen = str_is(arg, LANG(Allergen));
            diag_node(s, allergen ? OZNI_D_SAF_allergen : OZNI_D_SAF_unwashedHazard, m->file, nd(s, m->file, after),
                      &arg, 1);
          } else {
            *old = r;
          }
        }
        if (!done && !ozni_table_push(s->wrules, &r, nullptr)) {
          s->c->oom = true;
        }
      }
    }
  }
}

static void check_codes(sema *s) {
  ozni_table *seen = ozni_table_new(s->c->arena, sizeof(ozni_index));
  if (seen == nullptr) {
    s->c->oom = true;
    return;
  }
  for (ozni_index mi = 0; mi < ozni_table_count(s->pr->modules); mi++) {
    const ozni_module *m = mod_at(s, mi);
    if (m->is_std) {
      continue;
    }
    for (ozni_index d = nd(s, m->file, m->root)->first; d != 0; d = nd(s, m->file, d)->next) {
      if (nd(s, m->file, d)->kind != OZNI_N_Type || ozni_project_reserved(s->pr, m, nd(s, m->file, d))) {
        continue;
      }
      for (ozni_index c = nd(s, m->file, d)->first; c != 0; c = nd(s, m->file, c)->next) {
        const ozni_node *cn = nd(s, m->file, c);
        if (cn->kind != OZNI_N_Check || cn->text2 == 0) {
          continue;
        }
        ozni_str code = S(s, cn->text2);
        bool shape = code.len == 6;
        for (uint32_t k = 0; shape && k < 6; k++) {
          shape = k < 3 ? code.p[k] >= 'A' && code.p[k] <= 'Z' : code.p[k] >= '0' && code.p[k] <= '9';
        }
        bool duplicate = false;
        ozni_diag_id id;
        for (ozni_index k = 0; k < ozni_table_count(seen); k++) {
          duplicate = duplicate || *(const ozni_index *)ozni_table_get(seen, k) == cn->text2;
        }
        if (duplicate || ozni_diag_lookup(code.p, code.len, &id)) {
          diag_node(s, OZNI_D_PKG_checkCodeDuplicate, m->file, cn, &code, 1);
        } else if (!shape || code.p[3] != '9') {
          diag_node(s, OZNI_D_PKG_checkCodeRange, m->file, cn, &code, 1);
        }
        if (!duplicate && !ozni_table_push(seen, &cn->text2, nullptr)) {
          s->c->oom = true;
        }
      }
    }
  }
}

static bool quantity_param(sema *s, ozni_index afile, ozni_index pnode) {
  ozni_index ptype = field_type_node(s, afile, pnode), range, ef, en;
  if (ptype == 0) {
    return false;
  }
  const ozni_node *bn = nd(s, afile, base_type(s, afile, ptype, &range));
  return bn->kind == OZNI_N_TypeRef && (dim_index(s, bn->text) >= 0 || (find_from(s, afile, bn->text, &ef, &en) &&
                                                                         nd(s, ef, en)->kind == OZNI_N_Enum));
}

static bool unstated_arg_ok(sema *s, ozni_index file, const ozni_node *call, ozni_index arg) {
  ozni_index cname = call->first != 0 ? callee_name(s, file, call->first) : 0, afile, anode;
  if (cname == 0 || !find_def(s, cname, &afile, &anode)) {
    return false;
  }
  const ozni_node *act = nd(s, afile, anode);
  if (act->kind != OZNI_N_Action) {
    return false;
  }
  ozni_index pnodes[32];
  bool set[32];
  uint32_t np = 0, pos = 0;
  for (ozni_index c = act->first; c != 0 && np < 32; c = nd(s, afile, c)->next) {
    if (nd(s, afile, c)->kind == OZNI_N_Param) {
      set[np] = false;
      pnodes[np++] = c;
    }
  }
  for (ozni_index a = nd(s, file, call->first)->next; a != 0; a = nd(s, file, a)->next) {
    const ozni_node *an = nd(s, file, a);
    if (an->kind == OZNI_N_Annotation) {
      continue;
    }
    uint32_t k = np;
    if (an->kind == OZNI_N_NamedArg) {
      for (uint32_t j = 0; j < np && !str_is(S(s, an->text), "until"); j++) {
        if (k == np && !set[j] && nd(s, afile, pnodes[j])->text == an->text) {
          k = j;
        }
      }
    } else {
      while (pos < np && set[pos]) {
        pos++;
      }
      k = pos < np ? pos++ : np;
    }
    if (k < np) {
      set[k] = true;
    }
    if (a == arg) {
      return k < np && quantity_param(s, afile, pnodes[k]);
    }
  }
  return false;
}

static bool unstated_ok(sema *s, ozni_index file, ozni_index node, ozni_index parent, ozni_index grand, bool body) {
  const ozni_node *n = nd(s, file, node);
  if (n->kind == OZNI_N_Item) {
    return true;
  }
  if (n->kind == OZNI_N_Default && parent != 0 && grand != 0) {
    const ozni_node *pn = nd(s, file, parent);
    return pn->kind == OZNI_N_Param && str_is(S(s, pn->text), "servings") && nd(s, file, grand)->kind == OZNI_N_Recipe;
  }
  if (!body) {
    return false;
  }
  if (n->kind == OZNI_N_NamedArg && parent != 0 && nd(s, file, parent)->kind == OZNI_N_Call) {
    return !str_is(S(s, n->text), "until") && unstated_arg_ok(s, file, nd(s, file, parent), node);
  }
  return false;
}

static void check_unstated(sema *s, ozni_index file, ozni_index node, ozni_index parent, ozni_index grand, bool body,
                           uint32_t depth) {
  const ozni_node *n = nd(s, file, node);
  if (depth > 512) {
    return;
  }
  for (ozni_index c = n->first; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *cn = nd(s, file, c);
    if (cn->kind == OZNI_N_Module) {
      continue;
    }
    if (cn->kind == OZNI_N_Unstated) {
      bool ok = n->kind == OZNI_N_Call && body ? c != n->first && unstated_arg_ok(s, file, n, c)
                                               : unstated_ok(s, file, node, parent, grand, body);
      if (!ok) {
        diag_node(s, OZNI_D_TYP_unstatedPlace, file, cn, nullptr, 0);
      }
      continue;
    }
    bool inner = body || (n->kind == OZNI_N_Recipe && cn->kind == OZNI_N_Block);
    check_unstated(s, file, c, node, parent, inner, depth + 1);
  }
}

static void check_mark_targets(sema *s, ozni_index file, ozni_index node, ozni_index parent, bool in_recipe,
                               uint32_t depth) {
  const ozni_node *n = nd(s, file, node);
  ozni_node_kind pk = parent != 0 ? nd(s, file, parent)->kind : OZNI_N_File;
  if (n->kind == OZNI_N_Annotation && (str_is(S(s, n->text), "lines") || str_is(S(s, n->text), "notRecorded")) &&
      pk != OZNI_N_Recipe) {
    mark_problem(s, file, n, str_is(S(s, n->text), "lines") ? "lines" : "notRecorded", "target");
  } else if (n->kind == OZNI_N_Annotation && str_is(S(s, n->text), "supplied") && !in_recipe) {
    mark_problem(s, file, n, "supplied", "target");
  } else if (n->kind == OZNI_N_Annotation && str_is(S(s, n->text), "cue") && pk != OZNI_N_Enum) {
    mark_problem(s, file, n, "cue", "target");
  }
  for (ozni_index c = n->first; depth < 256 && c != 0; c = nd(s, file, c)->next) {
    check_mark_targets(s, file, c, node, in_recipe || n->kind == OZNI_N_Recipe, depth + 1);
  }
}

static void check_defaults(sema *s, ozni_index file, ozni_index decl, bool dish) {
  for (ozni_index c = nd(s, file, decl)->first; c != 0; c = nd(s, file, c)->next) {
    if (nd(s, file, c)->kind == OZNI_N_Param) {
      default_fits(s, file, c, dish);
    }
  }
}

static bool serve_listed(const ozni_table *serves, ozni_index name) {
  for (ozni_index k = 0; k < ozni_table_count(serves); k++) {
    if (*(const ozni_index *)ozni_table_get(serves, k) == name) {
      return true;
    }
  }
  return false;
}

static void check_serve(sema *s, ozni_index file, const ozni_node *serve, ozni_table *serves) {
  ozni_str name = S(s, serve->text);
  for (ozni_index c = serve->first; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *an = nd(s, file, c);
    if (an->kind != OZNI_N_After) {
      continue;
    }
    if (!serve_listed(serves, an->text)) {
      ozni_str arg = S(s, an->text);
      diag(s, OZNI_D_NAM_undefined, file, an->name_start, an->name_end, &arg, 1);
    }
    ozni_qty gap;
    ozni_dimvec time = {{0}};
    int dim = dim_named(s, LANG(Time));
    if (dim >= 0) {
      time.e[dim] = 1;
    }
    if (an->first != 0 && value_qty(s, file, an->first, &gap) && gap.known && !dims_equal(gap.d, time)) {
      ozni_str args[2] = {S(s, dim_name_text(s, gap.d)), S(s, named(s, LANG(Time)))};
      diag_node(s, OZNI_D_TYP_dimension, file, nd(s, file, an->first), args, 2);
    }
  }
  if (serve_listed(serves, serve->text)) {
    diag(s, OZNI_D_NAM_duplicateDefinition, file, serve->name_start, serve->name_end, &name, 1);
  } else if (!ozni_table_push(serves, &serve->text, nullptr)) {
    s->c->oom = true;
  }
}

static void check_serving(sema *s, ozni_index file, ozni_index node, ozni_table *serves, uint32_t depth) {
  const ozni_node *n = nd(s, file, node);
  ozni_str written = S(s, n->text);
  bool plate = n->kind == OZNI_N_Plate, choose = n->kind == OZNI_N_Choose;
  if (n->kind == OZNI_N_Serve) {
    check_serve(s, file, n, serves);
  } else if ((plate || choose) && !str_is(written, "perPerson") && !(plate && str_is(written, "shared"))) {
    ozni_str args[2] = {word(plate ? "plate" : "choose"), written};
    diag(s, OZNI_D_TYP_axisValue, file, n->name_start, n->name_end, args, 2);
  }
  for (ozni_index c = n->first; depth < 256 && c != 0; c = nd(s, file, c)->next) {
    check_serving(s, file, c, serves, depth + 1);
  }
}

static void check_definitions(sema *s, bool std) {
  if (!std) {
    check_codes(s);
  }
  check_durations(s);
  for (ozni_index mi = 0; mi < ozni_table_count(s->pr->modules); mi++) {
    const ozni_module *m = mod_at(s, mi);
    if (m->is_std != std) {
      continue;
    }
    s->mod = mi;
    check_unstated(s, m->file, m->root, 0, 0, false, 0);
    if (record_on(s, m)) {
      check_mark_targets(s, m->file, m->root, 0, false, 0);
    }
    for (ozni_index c = nd(s, m->file, m->root)->first; c != 0; c = nd(s, m->file, c)->next) {
      ozni_node_kind k = nd(s, m->file, c)->kind;
      if (k == OZNI_N_Ingredient || k == OZNI_N_Trait) {
        check_part_names(s, m->file, c);
      }
    }
    for (ozni_index d = 0; d < ozni_table_count(m->defs); d++) {
      ozni_index an = def_at(s, mi, d)->node;
      ozni_node_kind k = nd(s, m->file, an)->kind;
      for (ozni_index c = k == OZNI_N_Action ? nd(s, m->file, an)->first : 0; c != 0; c = nd(s, m->file, c)->next) {
        if (nd(s, m->file, c)->kind == OZNI_N_Output && nd(s, m->file, c)->first != 0) {
          check_output(s, m->file, an, nd(s, m->file, c)->first);
        }
      }
      bool dish = k == OZNI_N_Recipe || k == OZNI_N_Menu;
      if (k == OZNI_N_Action || dish) {
        check_defaults(s, m->file, an, dish);
      }
      ozni_table *serves = dish ? ozni_table_new(s->c->arena, sizeof(ozni_index)) : nullptr;
      if (serves != nullptr) {
        check_serving(s, m->file, an, serves, 0);
      }
    }
  }
}

typedef struct {
  ozni_index file, node;
} dish_ref;

static bool dish_listed(ozni_table *refs, ozni_index file, ozni_index node) {
  for (ozni_index i = 0; i < ozni_table_count(refs); i++) {
    const dish_ref *r = ozni_table_get(refs, i);
    if (r->file == file && r->node == node) {
      return true;
    }
  }
  return false;
}

static void dish_makes(sema *s, ozni_table *refs, ozni_index file, ozni_index node, uint32_t depth) {
  if (depth > 256) {
    return;
  }
  for (ozni_index c = nd(s, file, node)->first; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *cn = nd(s, file, c);
    ozni_index call = cn->kind == OZNI_N_Make ? cn->first : 0;
    ozni_index callee = call != 0 && nd(s, file, call)->kind == OZNI_N_Call ? nd(s, file, call)->first : call;
    ozni_index df, dn;
    ozni_index cname = callee != 0 ? callee_name(s, file, callee) : 0;
    if (cname != 0 && find_from(s, file, cname, &df, &dn) &&
        (nd(s, df, dn)->kind == OZNI_N_Recipe || nd(s, df, dn)->kind == OZNI_N_Menu) &&
        !dish_listed(refs, df, dn)) {
      dish_ref r = {df, dn};
      if (!ozni_table_push(refs, &r, nullptr)) {
        s->c->oom = true;
        return;
      }
    }
    dish_makes(s, refs, file, c, depth + 1);
  }
}

static ozni_table *entry_dishes(sema *s) {
  ozni_table *refs = ozni_table_new(s->c->arena, sizeof(dish_ref));
  if (refs == nullptr) {
    s->c->oom = true;
    return nullptr;
  }
  for (ozni_index mi = 0; mi < ozni_table_count(s->pr->modules); mi++) {
    const ozni_module *m = mod_at(s, mi);
    for (ozni_index d = 0; !m->is_std && d < ozni_table_count(m->defs); d++) {
      const ozni_def *e = ozni_table_get(m->defs, d);
      ozni_node_kind k = nd(s, m->file, e->node)->kind;
      if ((k == OZNI_N_Recipe || k == OZNI_N_Menu) && str_is(ozni_intern_get(s->c->names, e->name), s->c->set.entry)) {
        dish_ref r = {m->file, e->node};
        if (!ozni_table_push(refs, &r, nullptr)) {
          s->c->oom = true;
          return nullptr;
        }
      }
    }
  }
  for (ozni_index i = 0; i < ozni_table_count(refs) && !s->c->oom; i++) {
    const dish_ref *r = ozni_table_get(refs, i);
    dish_makes(s, refs, r->file, r->node, 0);
  }
  return refs;
}

static int trail_order(const ozni_ctx *c, ozni_index a, ozni_index b) {
  while (a != b && a != 0 && b != 0) {
    const ozni_trail *x = ozni_table_get(c->trails, a - 1), *y = ozni_table_get(c->trails, b - 1);
    if (x->span.file != y->span.file) {
      return x->span.file < y->span.file ? -1 : 1;
    }
    if (x->span.start != y->span.start) {
      return x->span.start < y->span.start ? -1 : 1;
    }
    if (x->span.end != y->span.end) {
      return x->span.end < y->span.end ? -1 : 1;
    }
    a = x->prev;
    b = y->prev;
  }
  return a == b ? 0 : a == 0 ? -1 : 1;
}

static int said_order(const ozni_ctx *c, ozni_index a, ozni_index b) {
  const ozni_diag *x = ozni_table_get(c->diags, a), *y = ozni_table_get(c->diags, b);
  const uint64_t xs[5] = {x->id, x->span.file, x->span.start, x->span.end, x->nargs};
  const uint64_t ys[5] = {y->id, y->span.file, y->span.start, y->span.end, y->nargs};
  for (uint32_t k = 0; k < 5; k++) {
    if (xs[k] != ys[k]) {
      return xs[k] < ys[k] ? -1 : 1;
    }
  }
  for (uint16_t k = 0; k < x->nargs; k++) {
    ozni_index p = *(const ozni_index *)ozni_table_get(c->diag_args, x->args + k);
    ozni_index q = *(const ozni_index *)ozni_table_get(c->diag_args, y->args + k);
    if (p != q) {
      return p < q ? -1 : 1;
    }
  }
  return 0;
}

static void sort_said(const ozni_ctx *c, ozni_index *v, ozni_index *tmp, size_t n) {
  if (n < 2) {
    return;
  }
  size_t h = n / 2, i = 0, j = h, k = 0;
  sort_said(c, v, tmp, h);
  sort_said(c, v + h, tmp, n - h);
  while (i < h || j < n) {
    int order = i == h ? 1 : j == n ? -1 : said_order(c, v[i], v[j]);
    if (order == 0) {
      const ozni_diag *x = ozni_table_get(c->diags, v[i]), *y = ozni_table_get(c->diags, v[j]);
      order = trail_order(c, x->trail, y->trail);
    }
    tmp[k++] = order <= 0 ? v[i++] : v[j++];
  }
  for (k = 0; k < n; k++) {
    v[k] = tmp[k];
  }
}

static void report_once(ozni_ctx *c) {
  ozni_index n = ozni_table_count(c->diags), kept = 0;
  ozni_index *v = ozni_arena_alloc(c->arena, ((size_t)n + 1) * 2 * sizeof *v);
  bool *again = ozni_arena_alloc(c->arena, (size_t)n + 1);
  if (v == nullptr || again == nullptr) {
    c->oom = true;
    return;
  }
  for (ozni_index i = 0; i < n; i++) {
    v[i] = i;
    again[i] = false;
  }
  sort_said(c, v, v + n, n);
  bool plain = false;
  for (ozni_index i = 0; i < n; i++) {
    const ozni_diag *d = ozni_table_get(c->diags, v[i]);
    if (i == 0 || said_order(c, v[i - 1], v[i]) != 0) {
      plain = d->trail == 0;
      continue;
    }
    const ozni_diag *before = ozni_table_get(c->diags, v[i - 1]);
    again[v[i]] = plain || trail_order(c, before->trail, d->trail) == 0;
  }
  for (ozni_index i = 0; i < n; i++) {
    if (!again[i]) {
      *(ozni_diag *)ozni_table_at(c->diags, kept++) = *(const ozni_diag *)ozni_table_get(c->diags, i);
    }
  }
  ozni_table_truncate(c->diags, kept);
}

bool ozni_sema_std(ozni_project *pr) {
  sema s = {.pr = pr, .c = pr->c};
  s.dims = ozni_table_new(pr->c->arena, sizeof(ozni_index));
  s.units = ozni_table_new(pr->c->arena, sizeof(unit_info));
  if (s.dims == nullptr || s.units == nullptr) {
    return false;
  }
  build_units(&s);
  check_definitions(&s, true);
  return !pr->c->oom;
}

bool ozni_sema_run(ozni_project *pr, ozni_sema_out what, ozni_buf *out, ozni_ir *ir) {
  sema s = {.pr = pr,
            .c = pr->c,
            .out = out,
            .steps = what == OZNI_OUT_STEPS,
            .requires = what == OZNI_OUT_REQUIRES,
            .ir_print = what == OZNI_OUT_IR,
            .schedule = what == OZNI_OUT_SCHEDULE,
            .record_print = what == OZNI_OUT_RECORD,
            .ir_keep = ir};
  s.dims = ozni_table_new(pr->c->arena, sizeof(ozni_index));
  s.units = ozni_table_new(pr->c->arena, sizeof(unit_info));
  if (s.dims == nullptr || s.units == nullptr) {
    return false;
  }
  s.rslots = ozni_table_new(pr->c->arena, sizeof(rslot));
  s.stmt_counts = ozni_table_new(pr->c->arena, sizeof(stmt_count));
  if (s.rslots == nullptr || s.stmt_counts == nullptr) {
    return false;
  }
  if (s.ir_print || s.schedule || s.record_print || s.ir_keep != nullptr || pr->c->ir_json != nullptr ||
      pr->c->record_json != nullptr) {
    s.ir = (ozni_ir){ozni_table_new(pr->c->arena, sizeof(ozni_ir_node)),
                     ozni_table_new(pr->c->arena, sizeof(ozni_ir_input)),
                     ozni_table_new(pr->c->arena, sizeof(ozni_ir_req)),
                     ozni_table_new(pr->c->arena, sizeof(ozni_ir_variant))};
    if (s.ir.nodes == nullptr || s.ir.inputs == nullptr || s.ir.reqs == nullptr || s.ir.variants == nullptr) {
      return false;
    }
  }
  build_units(&s);
  check_axes(&s);
  check_definitions(&s, false);
  check_kitchens(&s);
  setup_configs(&s);
  load_rules(&s);
  if (pr->c->ir_json != nullptr || pr->c->steps_json != nullptr) {
    s.ir_meta = ozni_table_new(pr->c->arena, sizeof(ir_meta));
    s.ir_args = ozni_table_new(pr->c->arena, sizeof(ir_arg));
    s.choices = ozni_table_new(pr->c->arena, sizeof(choice));
    s.ir_groups = ozni_table_new(pr->c->arena, sizeof(ir_group));
    s.decl_ings = ozni_table_new(pr->c->arena, sizeof(decl_ing));
    s.choice_opts = ozni_table_new(pr->c->arena, sizeof(choice_opt));
    if (s.ir_meta == nullptr || s.ir_args == nullptr || s.choices == nullptr || s.choice_opts == nullptr ||
        s.ir_groups == nullptr || s.decl_ings == nullptr) {
      return false;
    }
  }
  s.plate_infos = ozni_table_new(pr->c->arena, sizeof(plate_info));
  s.use_limits = ozni_table_new(pr->c->arena, sizeof(use_limit));
  s.assemble_infos = ozni_table_new(pr->c->arena, sizeof(plate_info));
  s.plate_units = ozni_table_new(pr->c->arena, sizeof(plate_unit));
  s.wave_infos = ozni_table_new(pr->c->arena, sizeof(wave_info));
  s.vessel_used = ozni_table_new(pr->c->arena, sizeof(uint32_t));
  if (s.plate_infos == nullptr || s.use_limits == nullptr || s.plate_units == nullptr || s.wave_infos == nullptr || s.vessel_used == nullptr ||
      s.assemble_infos == nullptr) {
    return false;
  }
  if (s.schedule) {
    s.wmarks = ozni_table_new(pr->c->arena, sizeof(wmark));
    s.wnodes = ozni_table_new(pr->c->arena, sizeof(wnode));
    if (s.wmarks == nullptr || s.wnodes == nullptr) {
      return false;
    }
  }
  ozni_table *reached = pr->c->set.entry != nullptr ? entry_dishes(&s) : nullptr;
  for (ozni_index mi = 0; mi < ozni_table_count(pr->modules) && !pr->c->oom; mi++) {
    const ozni_module *m = mod_at(&s, mi);
    if (m->is_std) {
      continue;
    }
    for (ozni_index d = 0; d < ozni_table_count(m->defs); d++) {
      const ozni_def *e = ozni_table_get(m->defs, d);
      ozni_node_kind k = nd(&s, m->file, e->node)->kind;
      bool entry = reached == nullptr || str_is(ozni_intern_get(pr->c->names, e->name), pr->c->set.entry);
      bool alone = entry || (dish_listed(reached, m->file, e->node) && stands_alone(&s, m->file, e->node));
      if ((k == OZNI_N_Recipe || k == OZNI_N_Menu) && alone) {
        eval_dish(&s, mi, e);
      }
    }
  }
  if (s.ir_keep != nullptr) {
    *s.ir_keep = s.ir;
  }
  pr->c->level = s.level;
  report_once(pr->c);
  return !pr->c->oom;
}
