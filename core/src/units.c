/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include "sema_int.h"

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

bool ozni_sema_ival_parse(const char *p, size_t n, ozni_ival *out) {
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

bool ozni_sema_ival_mul(ozni_ival a, ozni_ival b, ozni_ival *out) {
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

int ozni_sema_dim_index(const sema *s, ozni_index name) {
  for (ozni_index k = 0; k < ozni_table_count(s->unitset.dims); k++) {
    if (*(const ozni_index *)ozni_table_get(s->unitset.dims, k) == name) {
      return (int)k;
    }
  }
  return -1;
}

void ozni_sema_put_rat(ozni_buf *b, ozni_rat r) {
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

void ozni_sema_put_dims(sema *s, ozni_buf *b, ozni_dimvec d) {
  bool first = true;
  for (int pass = 0; pass < 2; pass++) {
    for (int k = 0; k < OZNI_MAX_DIMS; k++) {
      int e = d.e[k];
      if ((pass == 0 && e <= 0) || (pass == 1 && e >= 0)) {
        continue;
      }
      ozni_buf_puts(b, pass == 1 ? "/" : first ? "" : "*");
      first = false;
      ozni_index unit = s->unitset.base_unit[k];
      ozni_str name =
          unit != 0 ? S(s, unit) : S(s, *(const ozni_index *)ozni_table_get(s->unitset.dims, (ozni_index)k));
      ozni_buf_put(b, name.p, name.len);
      int mag = e < 0 ? -e : e;
      if (mag > 1) {
        ozni_buf_putu(b, (uint64_t)mag);
      }
    }
  }
}

bool ozni_sema_dimensionless(ozni_dimvec d) {
  for (int k = 0; k < OZNI_MAX_DIMS; k++) {
    if (d.e[k] != 0) {
      return false;
    }
  }
  return true;
}

void ozni_sema_put_qty(sema *s, ozni_buf *b, ozni_qty q) {
  ozni_sema_put_rat(b, q.v.lo);
  if (ozni_rat_cmp(q.v.lo, q.v.hi) != 0) {
    ozni_buf_puts(b, "..");
    ozni_sema_put_rat(b, q.v.hi);
  }
  if (!ozni_sema_dimensionless(q.d)) {
    ozni_buf_puts(b, " ");
    ozni_sema_put_dims(s, b, q.d);
  }
}

static void put_rat_arg(ozni_buf *b, ozni_rat r) {
  ozni_buf probe = {.a = b->a};
  ozni_sema_put_rat(&probe, r);
  bool fraction = !probe.failed && ozni_memchr(probe.p, '/', probe.len) != nullptr && r.den > 0;
  ozni_buf_discard(&probe);
  if (!fraction) {
    ozni_sema_put_rat(b, r);
    return;
  }
  uint64_t num = r.num < 0 ? (uint64_t)0 - (uint64_t)r.num : (uint64_t)r.num, den = (uint64_t)r.den;
  uint64_t whole = num / den;
  ozni_u128 rest = ozni_u128_mul64(num % den, 10);
  uint64_t tenths = rest.hi == 0 ? (rest.lo + den / 2) / den : 10;
  if (tenths >= 10) {
    whole++;
    tenths = 0;
  }
  if (r.num < 0) {
    ozni_buf_puts(b, "-");
  }
  ozni_buf_putu(b, whole);
  ozni_buf_puts(b, ".");
  ozni_buf_putu(b, tenths);
}

void ozni_sema_put_qty_arg(sema *s, ozni_buf *b, ozni_qty q) {
  put_rat_arg(b, q.v.lo);
  if (ozni_rat_cmp(q.v.lo, q.v.hi) != 0) {
    ozni_buf_puts(b, "..");
    put_rat_arg(b, q.v.hi);
  }
  if (!ozni_sema_dimensionless(q.d)) {
    ozni_buf_puts(b, " ");
    ozni_sema_put_dims(s, b, q.d);
  }
}

ozni_index ozni_sema_dim_name_text(sema *s, ozni_dimvec d) {
  if (ozni_sema_dimensionless(d)) {
    return ozni_sema_intern(s, "Dimensionless", 13);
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
      ozni_str name = S(s, *(const ozni_index *)ozni_table_get(s->unitset.dims, (ozni_index)k));
      if (n + strlen(sep) + name.len + 4 >= sizeof buf) {
        break;
      }
      ozni_copy(buf + n, sep, strlen(sep));
      n += strlen(sep);
      ozni_copy(buf + n, name.p, name.len);
      n += name.len;
    }
  }
  return ozni_sema_intern(s, buf, n);
}

static unit_info *unit_for(sema *s, ozni_index mod, ozni_index def) {
  for (ozni_index k = 0; k < ozni_table_count(s->unitset.units); k++) {
    unit_info *u = ozni_table_at(s->unitset.units, k);
    if (u->mod == mod && u->def == def) {
      return u;
    }
  }
  return nullptr;
}

static bool unit_resolve(sema *s, unit_info *u);

static bool unit_lookup(sema *s, ozni_index mod, ozni_index name, unit_info **out) {
  ozni_index m, d;
  if (!ozni_project_find_unit(s->pr, mod, name, &m, &d)) {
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
    ozni_index name = ozni_sema_intern(s, path.p + start, i - start);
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
        s->unitset.deprecated_unit = u->name;
      }
    }
    ozni_ival nf;
    if (!(sign > 0 ? ozni_sema_ival_mul(*f, u->f, &nf) : ival_divide(*f, u->f, &nf))) {
      return false;
    }
    *f = nf;
    *d = dims_combine(*d, u->d, sign);
    sign = -1;
    start = i + 1;
  }
  return true;
}

static void ozni_sema_unknown(sema *s, ozni_qty *q, ozni_diag_id id, ozni_index file, const ozni_node *at,
                              const ozni_str *args, uint16_t nargs) {
  *q = (ozni_qty){0};
  diag_node(s, id, file, at, args, nargs);
}

bool ozni_sema_qty_of(sema *s, ozni_index mod, ozni_index file, ozni_index node, ozni_qty *out, bool report) {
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
    if (!ozni_sema_ival_parse(amount.p, amount.len, &a)) {
      if (report) {
        ozni_str arg = src_text(s, file, n);
        ozni_sema_unknown(s, out, OZNI_D_TYP_undeterminedValue, file, n, &arg, 1);
      }
      return false;
    }
    if (ozni_rat_cmp(a.lo, a.hi) > 0) {
      if (report) {
        ozni_str arg = src_text(s, file, n);
        ozni_sema_unknown(s, out, OZNI_D_TYP_reversedRange, file, n, &arg, 1);
      }
      return false;
    }
    s->unitset.deprecated_unit = 0;
    if (!unit_path(s, mod, unit, &f, &d, &bad)) {
      if (report && bad.len > 0) {
        ozni_sema_unknown(s, out, OZNI_D_NAM_unknownUnit, file, n, &bad, 1);
      } else if (report) {
        ozni_str arg = src_text(s, file, n);
        ozni_sema_unknown(s, out, OZNI_D_TYP_undeterminedValue, file, n, &arg, 1);
      }
      return false;
    }
    if (report && s->unitset.deprecated_unit != 0 && file < s->c->nuser) {
      ozni_str arg = S(s, s->unitset.deprecated_unit);
      diag_node(s, OZNI_D_PKG_deprecated, file, n, &arg, 1);
    }
    ozni_ival v;
    if (!ozni_sema_ival_mul(a, f, &v)) {
      return false;
    }
    if (first) {
      out->v = v;
      out->d = d;
      first = false;
    } else if (!dims_equal(out->d, d)) {
      if (report) {
        ozni_str args[2] = {S(s, ozni_sema_dim_name_text(s, out->d)), S(s, ozni_sema_dim_name_text(s, d))};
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

static unit_info *stack_unit(sema *s, uint32_t k) { return ozni_table_at(s->unitset.units, s->unitset.unit_stack[k]); }

static void report_cycle(sema *s, uint32_t from) {
  uint32_t n = s->unitset.unit_depth;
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
  for (ozni_index k = 0; k < ozni_table_count(s->unitset.units); k++) {
    if (ozni_table_at(s->unitset.units, k) == u) {
      self = k;
    }
  }
  if (u->state == 1) {
    for (uint32_t k = 0; k < s->unitset.unit_depth; k++) {
      if (s->unitset.unit_stack[k] == self) {
        report_cycle(s, k);
        break;
      }
    }
    return false;
  }
  if (s->unitset.unit_depth >= OZNI_LV_unitDepth) {
    ozni_limit_hit(s->c, OZNI_LI_unitDepth);
    return false;
  }
  u->state = 1;
  s->unitset.unit_stack[s->unitset.unit_depth++] = self;
  const ozni_node *n = nd(s, u->file, u->node);
  int dim = -1;
  ozni_index valnode = 0;
  for (ozni_index c = n->first; c != 0; c = nd(s, u->file, c)->next) {
    const ozni_node *cn = nd(s, u->file, c);
    if (cn->kind == OZNI_N_TypeRef) {
      dim = ozni_sema_dim_index(s, cn->text);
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
    if (ozni_sema_qty_of(s, u->mod, u->file, valnode, &q, false)) {
      u->d = q.d;
      if (dim >= 0) {
        memset(&u->d, 0, sizeof u->d);
        u->d.e[dim] = 1;
      }
      if (!dims_equal(q.d, u->d)) {
        ozni_str args[2] = {S(s, ozni_sema_dim_name_text(s, q.d)), S(s, ozni_sema_dim_name_text(s, u->d))};
        diag_node(s, OZNI_D_TYP_dimension, u->file, nd(s, u->file, valnode), args, 2);
      }
      u->f = q.v;
      ok = true;
    }
  }
  s->unitset.unit_depth--;
  if (u->state != 2) {
    u->state = 2;
    u->ok = ok;
  }
  return u->ok;
}

void ozni_sema_build_units(sema *s) {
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
        if (n->kind == OZNI_N_Name && ozni_table_count(s->unitset.dims) >= OZNI_LV_dimensions &&
            ozni_sema_dim_index(s, e->name) < 0) {
          ozni_limit_hit(s->c, OZNI_LI_dimensions);
        }
        if (n->kind == OZNI_N_Name && ozni_table_count(s->unitset.dims) < OZNI_LV_dimensions &&
            ozni_sema_dim_index(s, e->name) < 0) {
          if (!ozni_table_push(s->unitset.dims, &e->name, nullptr)) {
            s->c->oom = true;
          }
        } else if (n->kind == OZNI_N_Unit) {
          unit_info u = {e->name, mi, d, m->file, e->node, 0, false, false, {{0}}, {{0, 1}, {0, 1}}};
          if (!ozni_table_push(s->unitset.units, &u, nullptr)) {
            s->c->oom = true;
          }
        }
      }
    }
  }
  for (ozni_index k = 0; k < ozni_table_count(s->unitset.units); k++) {
    unit_info *u = ozni_table_at(s->unitset.units, k);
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
    if (s->unitset.base_unit[dim] == 0) {
      s->unitset.base_unit[dim] = u->name;
    } else {
      ozni_str args[3] = {S(s, u->name), S(s, *(const ozni_index *)ozni_table_get(s->unitset.dims, (ozni_index)dim)),
                          S(s, s->unitset.base_unit[dim])};
      diag_node(s, OZNI_D_TYP_baseUnitChanged, u->file, nd(s, u->file, u->node), args, 3);
    }
  }
}

bool ozni_sema_typed_qty(sema *s, ozni_index vfile, ozni_index vnode, ozni_index tfile, ozni_index tnode,
                         ozni_qty *out) {
  ozni_index range;
  ozni_index base = ozni_sema_base_type(s, tfile, tnode, &range);
  if (!ozni_sema_value_qty(s, vfile, vnode, out)) {
    return false;
  }
  int dim = nd(s, tfile, base)->kind == OZNI_N_TypeRef ? ozni_sema_dim_index(s, nd(s, tfile, base)->text) : -1;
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
  return ozni_sema_value_qty(s, tfile, node, out);
}

bool ozni_sema_dim_type(const sema *s, ozni_index tfile, ozni_index tnode) {
  ozni_index range;
  const ozni_node *bn = nd(s, tfile, ozni_sema_base_type(s, tfile, tnode, &range));
  return bn->kind == OZNI_N_TypeRef && ozni_sema_dim_index(s, bn->text) >= 0;
}

bool ozni_sema_check_dim(sema *s, ozni_qty v, ozni_index tfile, ozni_index tnode, ozni_index vfile, ozni_index vnode) {
  ozni_index range;
  const ozni_node *bn = nd(s, tfile, ozni_sema_base_type(s, tfile, tnode, &range));
  int dim = bn->kind == OZNI_N_TypeRef ? ozni_sema_dim_index(s, bn->text) : -1;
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
    ozni_str args[2] = {S(s, ozni_sema_dim_name_text(s, v.d)), S(s, bn->text)};
    diag_node(s, OZNI_D_TYP_dimension, vfile, nd(s, vfile, vnode), args, 2);
    return false;
  }
  return true;
}

bool ozni_sema_check_qty(sema *s, ozni_qty v, ozni_index tfile, ozni_index tnode, ozni_index name, ozni_index vfile,
                         ozni_index vnode) {
  ozni_index range;
  const ozni_node *bn = nd(s, tfile, ozni_sema_base_type(s, tfile, tnode, &range));
  if (!ozni_sema_check_dim(s, v, tfile, tnode, vfile, vnode)) {
    return false;
  }
  if (bn->kind != OZNI_N_TypeRef || ozni_sema_dim_index(s, bn->text) < 0 || !v.known || range == 0) {
    return true;
  }
  const ozni_node *rn = nd(s, tfile, range);
  ozni_qty lo = {0}, hi = {0};
  bool has_lo = false, has_hi = false, above = rn->kind == OZNI_N_RangeAbove;
  if (rn->kind == OZNI_N_NumberRange) {
    ozni_str txt = S(s, rn->text);
    ozni_ival iv;
    has_lo = has_hi = ozni_sema_ival_parse(txt.p, txt.len, &iv);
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

ozni_str ozni_sema_word(const char *z) { return (ozni_str){z, (uint32_t)strlen(z)}; }

static const char *written_sort(sema *s, ozni_index file, ozni_index node) {
  const ozni_node *n = nd(s, file, node);
  ozni_index df, dn;
  if (n->kind == OZNI_N_Name && ozni_sema_find_from(s, file, n->text, &df, &dn)) {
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

bool ozni_sema_sort_mismatch(sema *s, const char *want, ozni_index vfile, ozni_index vnode) {
  const ozni_node *n = nd(s, vfile, vnode);
  if (!(n->kind == OZNI_N_Name && ozni_sema_diag_inside(s, vfile, n))) {
    ozni_str args[2] = {ozni_sema_word(want), ozni_sema_word(written_sort(s, vfile, vnode))};
    diag_node(s, OZNI_D_TYP_type, vfile, n, args, 2);
  }
  return false;
}

static bool not_quantity(sema *s, ozni_index vfile, const ozni_node *v) {
  ozni_index df, dn;
  if (v->kind == OZNI_N_Name) {
    return !ozni_sema_find_from(s, vfile, v->text, &df, &dn) || nd(s, df, dn)->kind != OZNI_N_Property;
  }
  return v->kind == OZNI_N_String || v->kind == OZNI_N_MlString || v->kind == OZNI_N_Bool ||
         v->kind == OZNI_N_List || v->kind == OZNI_N_Construct || v->kind == OZNI_N_Record;
}

bool ozni_sema_optional_type(const sema *s, ozni_index tfile, ozni_index tnode) {
  for (int k = 0; k < 2; k++) {
    const ozni_node *tn = nd(s, tfile, tnode);
    if (tn->kind == OZNI_N_OptionalType) {
      return true;
    }
    tnode = tn->kind == OZNI_N_RangedType ? tn->first : tnode;
  }
  return false;
}

bool ozni_sema_std_decl(sema *s, ozni_index df, ozni_index dn, ozni_node_kind kind, const char *lang) {
  return nd(s, df, dn)->kind == kind && str_is(S(s, nd(s, df, dn)->text), lang) &&
         mod_at(s, ozni_sema_mod_of_file(s, df))->is_std;
}

static bool allergen_kind_type(sema *s, ozni_index tfile, ozni_index tnode) {
  ozni_index range, df, dn;
  const ozni_node *bn = nd(s, tfile, ozni_sema_base_type(s, tfile, tnode, &range));
  return bn->kind == OZNI_N_TypeRef && ozni_sema_find_from(s, tfile, bn->text, &df, &dn) &&
         ozni_sema_std_decl(s, df, dn, OZNI_N_Enum, LANG(AllergenKind));
}

static bool diner_type(sema *s, ozni_index tfile, ozni_index tnode) {
  ozni_index range, df, dn;
  const ozni_node *bn = nd(s, tfile, ozni_sema_base_type(s, tfile, tnode, &range));
  return bn->kind == OZNI_N_TypeRef && ozni_sema_find_from(s, tfile, bn->text, &df, &dn) &&
         ozni_sema_std_decl(s, df, dn, OZNI_N_Type, LANG(Diner));
}

static void fixed_since(sema *s, ozni_index from) {
  for (ozni_index k = from; k < ozni_table_count(s->c->diags); k++) {
    ((ozni_diag *)ozni_table_at(s->c->diags, k))->fixed = true;
  }
}

static void fixed_at(sema *s, ozni_diag_id id, ozni_index file, const ozni_node *n) {
  for (ozni_index k = 0; k < ozni_table_count(s->c->diags); k++) {
    ozni_diag *d = ozni_table_at(s->c->diags, k);
    if (d->id == id && d->span.file == file && d->span.start == n->span.start && d->span.end == n->span.end) {
      d->fixed = true;
    }
  }
}

bool ozni_sema_check_value(sema *s, ozni_index vfile, ozni_index vnode, ozni_index tfile, ozni_index tnode,
                           ozni_index name) {
  const ozni_node *tn = nd(s, tfile, tnode), *vn = nd(s, vfile, vnode);
  ozni_index from = ozni_table_count(s->c->diags);
  if ((vn->kind == OZNI_N_Unstated || vn->kind == OZNI_N_Vague) &&
      !allergen_kind_type(s, tfile, tn->kind == OZNI_N_ListType ? tn->first : tnode)) {
    return true;
  }
  if (vn->kind == OZNI_N_Unstated) {
    fixed_at(s, OZNI_D_TYP_unstatedPlace, vfile, vn);
    return false;
  }
  if (tn->kind == OZNI_N_ListType) {
    if (vn->kind != OZNI_N_List) {
      ozni_sema_sort_mismatch(s, "List", vfile, vnode);
      if (allergen_kind_type(s, tfile, tn->first) || diner_type(s, tfile, tn->first)) {
        fixed_since(s, from);
      }
      return false;
    }
    bool all = true;
    for (ozni_index c = vn->first; c != 0; c = nd(s, vfile, c)->next) {
      all = ozni_sema_check_value(s, vfile, c, tfile, tn->first, name) && all;
    }
    return all;
  }
  ozni_index range;
  ozni_index base = ozni_sema_base_type(s, tfile, tnode, &range);
  const ozni_node *bn = nd(s, tfile, base);
  if (bn->kind != OZNI_N_TypeRef ||
      (ozni_sema_optional_type(s, tfile, tnode) && vn->kind == OZNI_N_Name && str_is(S(s, vn->text), "none"))) {
    return true;
  }
  ozni_index df, dn;
  bool declared = ozni_sema_find_from(s, tfile, bn->text, &df, &dn);
  if (declared && nd(s, df, dn)->kind == OZNI_N_Type && str_is(S(s, bn->text), LANG(Pick))) {
    return vn->kind == OZNI_N_Name || ozni_sema_sort_mismatch(s, "Name", vfile, vnode);
  }
  if (declared && nd(s, df, dn)->kind == OZNI_N_Type && vn->kind != OZNI_N_Construct && vn->kind != OZNI_N_Record) {
    ozni_sema_sort_mismatch(s, "Record", vfile, vnode);
    if (ozni_sema_std_decl(s, df, dn, OZNI_N_Type, LANG(Diner))) {
      fixed_since(s, from);
    }
    return false;
  }
  if (declared && nd(s, df, dn)->kind == OZNI_N_Trait && vn->kind != OZNI_N_Name) {
    return ozni_sema_sort_mismatch(s, "Name", vfile, vnode);
  }
  if (ozni_sema_dim_index(s, bn->text) >= 0 && not_quantity(s, vfile, vn)) {
    return ozni_sema_sort_mismatch(s, "Quantity", vfile, vnode);
  }
  if ((vn->kind == OZNI_N_Construct || vn->kind == OZNI_N_Record) && declared && nd(s, df, dn)->kind == OZNI_N_Type) {
    const ozni_node *rec = nd(s, vfile, vnode);
    if (vn->kind == OZNI_N_Construct && !ozni_sema_defined_anywhere(s, rec->text)) {
      ozni_str arg = S(s, rec->text);
      ozni_sema_diag(s, OZNI_D_NAM_undefined, vfile, rec->span.start, rec->span.start + arg.len, &arg, 1);
      return false;
    }
    bool diner = ozni_sema_std_decl(s, df, dn, OZNI_N_Type, LANG(Diner));
    for (ozni_index c = rec->first; c != 0; c = nd(s, vfile, c)->next) {
      const ozni_node *cn = nd(s, vfile, c);
      ozni_index ff, fn;
      if (cn->kind != OZNI_N_Entry) {
        continue;
      }
      if (!ozni_sema_type_field(s, df, dn, cn->text, &ff, &fn, 0)) {
        ozni_str args[2] = {S(s, bn->text), S(s, cn->text)};
        ozni_index at = ozni_table_count(s->c->diags);
        diag_node(s, OZNI_D_NAM_unknownArgument, vfile, cn, args, 2);
        if (diner) {
          fixed_since(s, at);
        }
      } else if (cn->first != 0 && field_type_node(s, ff, fn) != 0) {
        ozni_sema_check_value(s, vfile, cn->first, ff, field_type_node(s, ff, fn), cn->text);
      }
    }
    return true;
  }
  if (ozni_sema_dim_index(s, bn->text) >= 0) {
    ozni_qty v;
    if (!ozni_sema_value_qty(s, vfile, vnode, &v)) {
      return vn->kind != OZNI_N_Quantity ||
             ozni_sema_qty_of(s, ozni_sema_mod_at_node(s, vfile, vnode), vfile, vnode, &v, true);
    }
    return ozni_sema_check_qty(s, v, tfile, tnode, name, vfile, vnode);
  }
  if (declared && nd(s, df, dn)->kind == OZNI_N_Enum) {
    bool found = false;
    for (ozni_index c = nd(s, df, dn)->first; vn->kind == OZNI_N_Name && c != 0; c = nd(s, df, c)->next) {
      found = found || (nd(s, df, c)->kind == OZNI_N_Value && nd(s, df, c)->text == vn->text);
    }
    if (!found) {
      ozni_str args[2] = {S(s, bn->text), src_text(s, vfile, vn)};
      diag_node(s, OZNI_D_TYP_axisValue, vfile, vn, args, 2);
      if (ozni_sema_std_decl(s, df, dn, OZNI_N_Enum, LANG(AllergenKind))) {
        fixed_since(s, from);
      }
      return false;
    }
  }
  return true;
}

bool ozni_sema_qty_site(const sema *s, ozni_index file, ozni_index node, ozni_index *sfile, ozni_index *snode,
                        ozni_index *strail, bool **reported) {
  *sfile = file;
  *snode = node;
  *strail = s->eval.trail;
  *reported = nullptr;
  cframe *cf = s->eval.cframe;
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
