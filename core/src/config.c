/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include "keys.h"
#include "safety.h"
#include "sema_int.h"

static bool spec_search(sema *s, ozni_index kfile, ozni_index knode, ozni_index *sfile, ozni_index *snode,
                        uint32_t depth) {
  if (depth > OZNI_LV_typeDepth) {
    ozni_limit_hit(s->c, OZNI_LI_typeDepth);
    return false;
  }
  ozni_index spec = ozni_sema_intern_join(s, (ozni_str[]){S(s, nd(s, kfile, knode)->text), {"Spec", 4}}, 2);
  if (ozni_sema_find_from(s, kfile, spec, sfile, snode) && nd(s, *sfile, *snode)->kind == OZNI_N_Type) {
    return true;
  }
  for (ozni_index c = nd(s, kfile, knode)->first; c != 0; c = nd(s, kfile, c)->next) {
    ozni_index tf, tn;
    if (nd(s, kfile, c)->kind == OZNI_N_TypeRef && !ozni_project_cyclic(s->pr, kfile, knode) &&
        ozni_sema_find_from(s, kfile, nd(s, kfile, c)->text, &tf, &tn) &&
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
  if (!ozni_sema_find_from(s, kfile, ozni_sema_intern(s, fallback, strlen(fallback)), sfile, snode)) {
    *snode = 0;
  }
}

bool ozni_sema_entry_states(sema *s, const kentry *e, ozni_index name) {
  ozni_index ff, fn;
  for (ozni_index c = e->vnode != 0 ? nd(s, e->vfile, e->vnode)->first : 0; c != 0; c = nd(s, e->vfile, c)->next) {
    const ozni_node *cn = nd(s, e->vfile, c);
    if (cn->kind == OZNI_N_Entry && cn->text == name && cn->first != 0) {
      return true;
    }
  }
  return e->snode != 0 && ozni_sema_type_field(s, e->sfile, e->snode, name, &ff, &fn, 0) &&
         field_default(s, ff, fn) != 0;
}

static bool entry_value(sema *s, const kentry *e, ozni_index name, count_at *at, ozni_qty *out) {
  ozni_index ff, fn;
  bool typed = e->snode != 0 && ozni_sema_type_field(s, e->sfile, e->snode, name, &ff, &fn, 0) &&
               field_type_node(s, ff, fn) != 0;
  for (ozni_index c = e->vnode != 0 ? nd(s, e->vfile, e->vnode)->first : 0; c != 0; c = nd(s, e->vfile, c)->next) {
    const ozni_node *cn = nd(s, e->vfile, c);
    if (cn->kind == OZNI_N_Entry && cn->text == name && cn->first != 0) {
      *at = (count_at){.file = e->vfile, .node = cn->first, .field = name};
      return typed ? ozni_sema_typed_qty(s, e->vfile, cn->first, ff, field_type_node(s, ff, fn), out)
                   : ozni_sema_value_qty(s, e->vfile, cn->first, out);
    }
  }
  ozni_index def = typed ? field_default(s, ff, fn) : 0;
  *at = (count_at){.file = ff, .node = def, .field = name};
  return def != 0 && ozni_sema_typed_qty(s, ff, def, ff, field_type_node(s, ff, fn), out);
}

bool ozni_sema_entry_field_named(sema *s, const kentry *e, ozni_index name, ozni_qty *out) {
  count_at at;
  return entry_value(s, e, name, &at, out);
}

bool ozni_sema_entry_field(sema *s, const kentry *e, const char *fname, ozni_qty *out) {
  return ozni_sema_entry_field_named(s, e, ozni_sema_intern(s, fname, strlen(fname)), out);
}

static bool entry_count(sema *s, const kentry *e, const char *fname, ozni_limit_id row, uint32_t *n) {
  count_at at;
  ozni_qty q;
  return !entry_value(s, e, ozni_sema_intern(s, fname, strlen(fname)), &at, &q) || ozni_sema_count(s, q, row, at, n);
}

uint32_t ozni_sema_entry_units(sema *s, const kentry *e) {
  bool vessel = nd(s, e->kfile, e->knode)->kind == OZNI_N_Vessel;
  ozni_limit_id row = vessel ? OZNI_LI_tableware : OZNI_LI_kitchenUnits;
  uint32_t count = 1, burners = 1, units = 0;
  if (!entry_count(s, e, "count", row, &count) || (!vessel && !entry_count(s, e, "burners", row, &burners))) {
    return 0;
  }
  return ozni_sema_count(s, ozni_sema_count_qty(count * burners), row, (count_at){0}, &units) ? units : 0;
}

bool ozni_sema_options_field(sema *s, const char *fname, ozni_qty *out) {
  ozni_index name = ozni_sema_intern(s, fname, strlen(fname)), file = s->config.ofile;
  ozni_index v = s->config.onode != 0 ? ozni_sema_options_value(s, name, &file) : 0;
  if (v != 0) {
    return ozni_sema_value_qty(s, file, v, out);
  }
  ozni_index tf, tn, ff, fn;
  ozni_index def =
      ozni_sema_find_def(s, named(s, LANG(Options)), &tf, &tn) && ozni_sema_type_field(s, tf, tn, name, &ff, &fn, 0)
          ? field_default(s, ff, fn)
          : 0;
  return def != 0 && ozni_sema_value_qty(s, ff, def, out);
}

static bool entry_kind(sema *s, ozni_index vfile, ozni_index kind_name, ozni_index *kf, ozni_index *kn) {
  return ozni_sema_find_from(s, vfile, kind_name, kf, kn) &&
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
    if (cn->kind == OZNI_N_Entry && !ozni_sema_type_field(s, sf, sn, cn->text, &ff, &fn, 0)) {
      ozni_str args[2] = {S(s, nd(s, vfile, vnode)->text), S(s, cn->text)};
      diag_node(s, OZNI_D_NAM_unknownArgument, vfile, cn, args, 2);
    } else if (cn->kind == OZNI_N_Entry && cn->first != 0 && field_type_node(s, ff, fn) != 0) {
      ozni_sema_check_value(s, vfile, cn->first, ff, field_type_node(s, ff, fn), cn->text);
    }
  }
}

static bool entry_section(const sema *s, ozni_index file, ozni_index section) {
  ozni_str name = S(s, nd(s, file, section)->text);
  return nd(s, file, section)->kind == OZNI_N_Section &&
         (str_is(name, FIELD(kitchen_places)) || str_is(name, FIELD(kitchen_tools)) ||
          str_is(name, FIELD(kitchen_tableware)));
}

void ozni_sema_check_kitchens(sema *s) {
  for (ozni_index mi = 0; mi < ozni_table_count(s->pr->modules); mi++) {
    const ozni_module *m = mod_at(s, mi);
    if (m->is_std) {
      continue;
    }
    s->eval.mod = mi;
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
  if (!ozni_table_push(s->config.kentries, &e, nullptr)) {
    s->c->oom = true;
  }
}

static bool entry_loaded(const sema *s, ozni_index name) {
  for (ozni_index k = 0; k < ozni_table_count(s->config.kentries); k++) {
    if (((const kentry *)ozni_table_get(s->config.kentries, k))->name == name) {
      return true;
    }
  }
  return false;
}

static void load_kitchen(sema *s) {
  ozni_index kf = s->config.kfile, kn = s->config.knode;
  for (ozni_index sec = nd(s, kf, kn)->first; sec != 0; sec = nd(s, kf, sec)->next) {
    if (!entry_section(s, kf, sec) || !ozni_key_first(s->pr, kf, nd(s, kf, kn)->first, sec)) {
      continue;
    }
    for (ozni_index f = nd(s, kf, sec)->first; f != 0; f = nd(s, kf, f)->next) {
      const ozni_node *fn = nd(s, kf, f);
      const ozni_node *v = fn->kind == OZNI_N_Field && fn->first != 0 ? nd(s, kf, fn->first) : nullptr;
      if (v != nullptr && entry_loaded(s, fn->text)) {
        continue;
      }
      if (v != nullptr && v->kind == OZNI_N_Construct) {
        add_entry(s, fn->text, kf, fn->first, v->text);
      } else if (v != nullptr && v->kind == OZNI_N_Name) {
        add_entry(s, fn->text, kf, 0, v->text);
      }
    }
  }
  ozni_index tf, tn, pf, pn;
  if (!ozni_sema_find_def(s, named(s, LANG(Kitchen)), &tf, &tn) ||
      !ozni_sema_type_field(s, tf, tn, ozni_sema_intern(s, "places", 6), &pf, &pn, 0)) {
    return;
  }
  ozni_index rec = field_type_node(s, pf, pn);
  for (ozni_index c = rec != 0 ? nd(s, pf, rec)->first : 0; c != 0; c = nd(s, pf, c)->next) {
    const ozni_node *cn = nd(s, pf, c);
    ozni_index def = cn->kind == OZNI_N_TypeField ? field_default(s, pf, c) : 0;
    bool present = false;
    for (ozni_index k = 0; k < ozni_table_count(s->config.kentries); k++) {
      present = present || ((const kentry *)ozni_table_get(s->config.kentries, k))->name == cn->text;
    }
    if (!present && def != 0 && nd(s, pf, def)->kind == OZNI_N_Name) {
      add_entry(s, cn->text, pf, 0, nd(s, pf, def)->text);
    }
  }
}

static ozni_index config_decl(const sema *s, ozni_index file, ozni_index item, ozni_node_kind kind) {
  return ozni_config_decl(s->c, &s->pr->asts[file], item, kind);
}

ozni_index ozni_sema_block_value(const sema *s, ozni_index file, ozni_index block, ozni_index id) {
  for (ozni_index c = block != 0 ? nd(s, file, block)->first : 0; c != 0; c = nd(s, file, c)->next) {
    if (nd(s, file, c)->kind == OZNI_N_Field && nd(s, file, c)->text == id) {
      return nd(s, file, c)->first;
    }
  }
  return 0;
}

static ozni_index type_default(sema *s, ozni_index tfile, ozni_index tnode, ozni_index id, ozni_index *file,
                               uint32_t depth) {
  if (depth > OZNI_LV_typeDepth) {
    ozni_limit_hit(s->c, OZNI_LI_typeDepth);
    return 0;
  }
  for (ozni_index c = nd(s, tfile, tnode)->first; c != 0; c = nd(s, tfile, c)->next) {
    ozni_index def = nd(s, tfile, c)->kind == OZNI_N_TypeField && nd(s, tfile, c)->text == id
                         ? field_default(s, tfile, c)
                         : 0;
    if (def != 0) {
      *file = tfile;
      return def;
    }
  }
  for (ozni_index c = nd(s, tfile, tnode)->first; c != 0; c = nd(s, tfile, c)->next) {
    ozni_index pf, pn, def;
    if (nd(s, tfile, c)->kind == OZNI_N_TypeRef && !ozni_project_cyclic(s->pr, tfile, tnode) &&
        ozni_sema_find_from(s, tfile, nd(s, tfile, c)->text, &pf, &pn) && nd(s, pf, pn)->kind == OZNI_N_Type &&
        (def = type_default(s, pf, pn, id, file, depth + 1)) != 0) {
      return def;
    }
  }
  return 0;
}

ozni_index ozni_sema_options_value(sema *s, ozni_index id, ozni_index *file) {
  ozni_index flag = ozni_sema_block_value(s, s->config.offile, s->config.oflags, id);
  *file = flag != 0 ? s->config.offile : s->config.ofile;
  ozni_index v = flag != 0 || only_flags(s) ? flag : ozni_sema_block_value(s, s->config.ofile, s->config.onode, id);
  return v != 0 || s->config.otnode == 0 ? v : type_default(s, s->config.otfile, s->config.otnode, id, file, 0);
}

static bool extends_options(sema *s, ozni_index tfile, ozni_index tnode, uint32_t depth) {
  if (depth > OZNI_LV_typeDepth) {
    ozni_limit_hit(s->c, OZNI_LI_typeDepth);
    return false;
  }
  for (ozni_index c = nd(s, tfile, tnode)->first; c != 0; c = nd(s, tfile, c)->next) {
    ozni_index pf, pn;
    if (nd(s, tfile, c)->kind == OZNI_N_TypeRef && !ozni_project_cyclic(s->pr, tfile, tnode) &&
        ozni_sema_find_from(s, tfile, nd(s, tfile, c)->text, &pf, &pn) && nd(s, pf, pn)->kind == OZNI_N_Type &&
        (ozni_sema_std_decl(s, pf, pn, OZNI_N_Type, LANG(Options)) || extends_options(s, pf, pn, depth + 1))) {
      return true;
    }
  }
  return false;
}

static bool seen_type(sema *s, ozni_table *seen, ozni_index file, ozni_index node) {
  for (ozni_index k = 0; k < ozni_table_count(seen); k++) {
    const ozni_index *at = ozni_table_get(seen, k);
    if (at[0] == file && at[1] == node) {
      return true;
    }
  }
  const ozni_index at[2] = {file, node};
  if (!ozni_table_push(seen, at, nullptr)) {
    s->c->oom = true;
    return true;
  }
  return false;
}

static bool holds_diner(sema *s, ozni_index file, ozni_index node, ozni_table *seen) {
  const ozni_node *n = nd(s, file, node);
  ozni_index df, dn;
  if (n->kind == OZNI_N_TypeRef && ozni_sema_find_from(s, file, n->text, &df, &dn) &&
      nd(s, df, dn)->kind == OZNI_N_Type && !seen_type(s, seen, df, dn)) {
    if (ozni_sema_std_decl(s, df, dn, OZNI_N_Type, LANG(Diner))) {
      return true;
    }
    for (ozni_index c = nd(s, df, dn)->first; c != 0; c = nd(s, df, c)->next) {
      ozni_node_kind k = nd(s, df, c)->kind;
      ozni_index t = k == OZNI_N_TypeRef ? c : k == OZNI_N_TypeField ? field_type_node(s, df, c) : 0;
      if (t != 0 && holds_diner(s, df, t, seen)) {
        return true;
      }
    }
  }
  for (ozni_index c = n->kind != OZNI_N_TypeRef ? n->first : 0; c != 0; c = nd(s, file, c)->next) {
    if (holds_diner(s, file, c, seen)) {
      return true;
    }
  }
  return false;
}

void ozni_sema_check_diner_fields(sema *s, ozni_index file, ozni_index type) {
  if (!extends_options(s, file, type, 0)) {
    return;
  }
  for (ozni_index c = nd(s, file, type)->first; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *cn = nd(s, file, c);
    ozni_index t = cn->kind == OZNI_N_TypeField ? field_type_node(s, file, c) : 0;
    ozni_table *seen = t != 0 && !str_is(S(s, cn->text), "diners") ? ozni_table_new(s->c->arena, 2 * sizeof(ozni_index))
                                                                    : nullptr;
    if (seen != nullptr && holds_diner(s, file, t, seen)) {
      ozni_str args[2] = {S(s, nd(s, file, type)->text), S(s, cn->text)};
      ozni_sema_diag(s, OZNI_D_SAF_dinersUnread, file, cn->span.start, cn->span.start + args[1].len, args, 2);
    }
  }
}

static bool diner_record(const sema *s, ozni_index node) {
  ozni_node_kind k = nd(s, s->config.dfile, node)->kind;
  return k == OZNI_N_Construct || k == OZNI_N_Record;
}

// A diner written as a record in place of the list, and the records of a list that also holds other values, are
// read as the diners: the value that is no record is an error of its own, and the allergies of the others stay.
ozni_index ozni_sema_diner_next(const sema *s, ozni_index diners, ozni_index diner) {
  if (nd(s, s->config.dfile, diners)->kind != OZNI_N_List) {
    return diner == 0 ? diners : 0;
  }
  ozni_index p = diner == 0 ? nd(s, s->config.dfile, diners)->first : nd(s, s->config.dfile, diner)->next;
  while (p != 0 && !diner_record(s, p)) {
    p = nd(s, s->config.dfile, p)->next;
  }
  return p;
}

bool ozni_sema_diners_all_records(const sema *s, ozni_index list) {
  for (ozni_index p = nd(s, s->config.dfile, list)->first; nd(s, s->config.dfile, list)->kind == OZNI_N_List && p != 0;
       p = nd(s, s->config.dfile, p)->next) {
    if (!diner_record(s, p)) {
      return false;
    }
  }
  return nd(s, s->config.dfile, list)->kind == OZNI_N_List;
}

ozni_index ozni_sema_diners_list(sema *s, uint32_t *count) {
  ozni_index file = s->config.dfile;
  ozni_index list = s->config.onode != 0 ? ozni_sema_options_value(s, ozni_sema_intern(s, "diners", 6), &file) : 0;
  *count = 0;
  if (list == 0 || file != s->config.dfile ||
      (nd(s, s->config.dfile, list)->kind != OZNI_N_List && !diner_record(s, list))) {
    return 0;
  }
  for (ozni_index p = ozni_sema_diner_next(s, list, 0); p != 0; p = ozni_sema_diner_next(s, list, p)) {
    ++*count;
  }
  return *count != 0 ? list : 0;
}

// An options block of a source can be passed a second time as "<options>", at the same line and
// column and with the flags appended, so a position in it is reported in the source that holds the
// same block there.
void ozni_sema_diag_options(sema *s, ozni_diag_id id, const ozni_node *n, const ozni_str *args, uint16_t nargs) {
  const ozni_source *given = &s->c->srcs[s->config.ofile];
  const ozni_node *flags =
      s->config.oflags != 0 && s->config.offile == s->config.ofile ? nd(s, s->config.ofile, s->config.oflags) : nullptr;
  bool flagged = flags != nullptr && flags->span.start <= n->span.start && n->span.end <= flags->span.end;
  const ozni_node *block = flagged ? flags : nd(s, s->config.ofile, s->config.onode);
  uint32_t from = block->span.start, size = block->span.end - from, line = 0, column = from, at = from;
  for (uint32_t i = 0; i < from; i++) {
    if (given->text[i] == '\n') {
      line++;
      column = from - i - 1;
    }
  }
  ozni_index file = s->config.ofile;
  for (size_t f = 0; f < s->c->nsrcs; f++) {
    const ozni_source *src = &s->c->srcs[f];
    size_t start = 0;
    uint32_t seen = 0;
    while (seen < line && start < src->len) {
      seen += src->text[start++] == '\n' ? 1 : 0;
    }
    if (f != s->config.ofile && seen == line && start + column + size <= src->len &&
        memcmp(src->text + start + column, given->text + from, size) == 0) {
      file = (ozni_index)f;
      at = (uint32_t)(start + column);
    }
  }
  ozni_sema_diag_once_at(s, id, file, n->span.start - from + at, n->span.end - from + at, args, nargs);
}

void ozni_sema_diag_diners(sema *s, ozni_diag_id id, const ozni_node *n, const ozni_str *args, uint16_t nargs) {
  const ozni_node *block = nd(s, s->config.ofile, s->config.onode);
  if (s->config.dfile == s->config.ofile && block->span.start <= n->span.start && n->span.end <= block->span.end) {
    ozni_sema_diag_options(s, id, n, args, nargs);
  } else {
    diag_node(s, id, s->config.dfile, n, args, nargs);
  }
}

static bool check_operand(sema *s, ozni_index tfile, ozni_index node, ozni_qty *out) {
  const ozni_node *n = nd(s, tfile, node);
  if (!ozni_sema_tick(s, tfile, n)) {
    return false;
  }
  if (n->kind == OZNI_N_Member && n->first != 0 && !ozni_sema_tick(s, tfile, nd(s, tfile, n->first))) {
    return false;
  }
  if (n->kind == OZNI_N_Member && n->first != 0 && nd(s, tfile, n->first)->first != 0 &&
      !ozni_sema_tick(s, tfile, nd(s, tfile, nd(s, tfile, n->first)->first))) {
    return false;
  }
  if (n->kind == OZNI_N_Name) {
    ozni_index tf = s->config.otfile, tn = s->config.otnode, ff, fn;
    if (tn == 0 || !ozni_sema_type_field(s, tf, tn, n->text, &ff, &fn, 0) || field_type_node(s, ff, fn) == 0) {
      return false;
    }
    ozni_index vf;
    ozni_index v = ozni_sema_options_value(s, n->text, &vf);
    return v != 0 && ozni_sema_typed_qty(s, vf, v, ff, field_type_node(s, ff, fn), out);
  }
  if (n->kind == OZNI_N_Member && n->first != 0) {
    const ozni_node *inner = nd(s, tfile, n->first);
    if (inner->kind == OZNI_N_Member && inner->first != 0 && nd(s, tfile, inner->first)->kind == OZNI_N_Name &&
        str_is(S(s, nd(s, tfile, inner->first)->text), "kitchen")) {
      for (ozni_index k = 0; s->config.kentries != nullptr && k < ozni_table_count(s->config.kentries); k++) {
        const kentry *e = ozni_table_get(s->config.kentries, k);
        if (e->name == inner->text) {
          return ozni_sema_entry_field_named(s, e, n->text, out);
        }
      }
    }
    return false;
  }
  return ozni_sema_value_qty(s, tfile, node, out);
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

void ozni_sema_unjudged(sema *s, ozni_index file, const ozni_node *cn, const ozni_node *expr) {
  if (s->c->limit_hit || s->c->oom) {
    return;
  }
  ozni_str args[2] = {S(s, cn->text), src_text(s, file, expr)};
  ozni_sema_diag_once_at(s, OZNI_D_TYP_checkForm, file, cn->span.start, cn->span.end, args, 2);
}

int ozni_sema_check_verdict(sema *s, const ozni_node *expr, ozni_qty l, ozni_qty r) {
  int count = dim_named(s, LANG(Count));
  if (count >= 0 && ozni_sema_dimensionless(r.d) && l.d.e[count] == 1) {
    r.d = l.d;
  } else if (count >= 0 && ozni_sema_dimensionless(l.d) && r.d.e[count] == 1) {
    l.d = r.d;
  }
  if (!dims_equal(l.d, r.d)) {
    return -1;
  }
  ozni_str op = S(s, expr->text);
  int lo = ozni_rat_cmp(l.v.hi, r.v.lo), hi = ozni_rat_cmp(l.v.lo, r.v.hi);
  return str_is(op, "<=") ? lo <= 0 : str_is(op, "<") ? lo < 0 : str_is(op, ">=") ? hi >= 0 : str_is(op, ">") ? hi > 0 : 1;
}

static bool reported_check(sema *s, ozni_diag_id id, ozni_index file, uint32_t start, uint32_t end, ozni_index name) {
  for (ozni_index k = 0; k < ozni_table_count(s->c->diags); k++) {
    const ozni_diag *d = ozni_table_get(s->c->diags, k);
    if (d->id == id && d->span.file == file && d->span.start == start && d->span.end == end &&
        (d->name_text == 0 || d->name_text == name + 1)) {
      return true;
    }
  }
  return false;
}

void ozni_sema_report_check(sema *s, ozni_index tfile, const ozni_node *cn, ozni_index file, uint32_t start,
                            uint32_t end, bool once) {
  ozni_diag_id id;
  ozni_str code = S(s, cn->text2);
  bool user = tfile < s->c->nuser;
  if (cn->text2 == 0 || (!user && !ozni_diag_lookup(code.p, code.len, &id))) {
    return;
  }
  id = user ? OZNI_D_TYP_type : id;
  if (once && reported_check(s, id, file, start, end, cn->text)) {
    return;
  }
  uint32_t before = ozni_table_count(s->c->diags);
  ozni_sema_diag(s, id, file, start, end, nullptr, 0);
  if (ozni_table_count(s->c->diags) == before) {
    return;
  }
  ozni_diag *d = ozni_table_at(s->c->diags, before);
  if (user) {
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
      d->code_text = ozni_sema_intern(s, b.p, b.len) + 1;
      d->name_text = cn->text + 1;
    }
    ozni_buf_discard(&b);
  }
  ozni_str sev = S(s, cn->text3);
  d->severity = str_is(sev, "warn") ? OZNI_SEV_WARNING : str_is(sev, "info") ? OZNI_SEV_INFO : OZNI_SEV_ERROR;
}

ozni_str ozni_sema_check_form(sema *s, ozni_index file, const ozni_node *cn) {
  const ozni_node *expr = cn->first != 0 ? nd(s, file, cn->first) : nullptr;
  if (expr == nullptr) {
    return (ozni_str){"", 0};
  }
  ozni_str op = expr->kind == OZNI_N_Binary ? S(s, expr->text) : src_text(s, file, expr);
  if (!str_is(op, "<") && !str_is(op, "<=") && !str_is(op, ">") && !str_is(op, ">=")) {
    return op;
  }
  ozni_str sev = S(s, cn->text3);
  if (cn->text3 != 0 && !str_is(sev, "warn") && !str_is(sev, "info") && !str_is(sev, "error")) {
    return sev;
  }
  return (ozni_str){nullptr, 0};
}

static void run_checks(sema *s, ozni_index tfile, ozni_index tnode, uint32_t depth) {
  if (depth > OZNI_LV_typeDepth) {
    ozni_limit_hit(s->c, OZNI_LI_typeDepth);
    return;
  }
  for (ozni_index c = nd(s, tfile, tnode)->first; c != 0; c = nd(s, tfile, c)->next) {
    ozni_index sf, sn;
    if (nd(s, tfile, c)->kind == OZNI_N_TypeRef && !ozni_project_cyclic(s->pr, tfile, tnode) &&
        ozni_sema_find_from(s, tfile, nd(s, tfile, c)->text, &sf, &sn) && nd(s, sf, sn)->kind == OZNI_N_Type) {
      run_checks(s, sf, sn, depth + 1);
    }
  }
  for (ozni_index c = nd(s, tfile, tnode)->first; c != 0; c = nd(s, tfile, c)->next) {
    const ozni_node *cn = nd(s, tfile, c);
    const ozni_node *expr = cn->kind == OZNI_N_Check && cn->first != 0 ? nd(s, tfile, cn->first) : nullptr;
    if (expr == nullptr || ozni_sema_check_form(s, tfile, cn).p != nullptr ||
        (refers_kitchen(s, tfile, cn->first) && s->config.knode == 0) || !ozni_sema_tick(s, tfile, expr)) {
      continue;
    }
    ozni_qty l, r;
    int holds = check_operand(s, tfile, expr->first, &l) && check_operand(s, tfile, nd(s, tfile, expr->first)->next, &r)
                    ? ozni_sema_check_verdict(s, expr, l, r)
                    : -1;
    if (holds < 0) {
      ozni_sema_unjudged(s, tfile, cn, expr);
    } else if (holds == 0) {
      const ozni_node *on = nd(s, s->config.ofile, s->config.onode);
      ozni_sema_report_check(s, tfile, cn, s->config.ofile, on->name_start, on->name_end, false);
    }
  }
}

static ozni_index find_config(sema *s, const char *name, ozni_node_kind kind) {
  if (name == nullptr) {
    return 0;
  }
  bool by_file = name[0] == '<';
  ozni_index id = ozni_sema_intern(s, name, strlen(name)), found = 0;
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
        s->eval.mod = mi;
        found = decl;
      }
      if (by_file && kind == OZNI_N_Options && (decl != found || str_is(S(s, nd(s, m->file, decl)->text), "cli"))) {
        s->config.oflags = decl;
      }
    }
  }
  if (found == 0) {
    ozni_str arg = {name, (uint32_t)strlen(name)};
    ozni_sema_diag(s, OZNI_D_NAM_undefined, 0, 0, 0, &arg, 1);
  }
  return found;
}

static bool level_item(const ozni_node *n) { return n->kind == OZNI_N_String || n->kind == OZNI_N_Name; }

static bool listed_twice(sema *s, const ozni_index *lists, const ozni_index *files, uint32_t in, ozni_index item,
                         bool *second) {
  bool twice = false;
  for (uint32_t k = 0; k < 3; k++) {
    for (ozni_index v = k != in && lists[k] != 0 ? nd(s, files[k], lists[k])->first : 0; v != 0;
         v = nd(s, files[k], v)->next) {
      const ozni_node *vn = nd(s, files[k], v), *written = nd(s, files[in], item);
      if (level_item(vn) && level_item(written) && vn->text == written->text) {
        twice = true;
        *second = *second || vn->span.start < written->span.start;
      }
    }
  }
  return twice;
}

static void options_levels(sema *s) {
  ozni_index sf;
  ozni_index strict = ozni_sema_options_value(s, ozni_sema_intern(s, "strict", 6), &sf);
  if (!s->c->set.strict && strict != 0 && nd(s, sf, strict)->kind == OZNI_N_Name) {
    s->c->set.strict = str_is(S(s, nd(s, sf, strict)->text), LANG_OF(StrictMode, on));
  }
  static const char *const fields[] = {"allow", "warn", "deny"};
  static const uint8_t kinds[] = {OZNI_LEVEL_ALLOW, OZNI_LEVEL_WARN, OZNI_LEVEL_DENY};
  const ozni_index blocks[2] = {only_flags(s) ? 0 : s->config.onode, s->config.oflags};
  uint32_t total = 0;
  ozni_index lists[6], files[6];
  for (uint32_t k = 0; k < 6; k++) {
    ozni_index id = ozni_sema_intern(s, fields[k % 3], strlen(fields[k % 3]));
    files[k] = k < 3 ? s->config.ofile : s->config.offile;
    lists[k] = ozni_sema_block_value(s, files[k], blocks[k / 3], id);
    if (k < 3 && lists[k] == 0 && blocks[0] != 0) {
      lists[k] = type_default(s, s->config.otfile, s->config.otnode, id, &files[k], 0);
    }
    for (ozni_index v = lists[k] != 0 ? nd(s, files[k], lists[k])->first : 0; v != 0; v = nd(s, files[k], v)->next) {
      total++;
    }
  }
  if (total == 0) {
    return;
  }
  const char **names = ozni_arena_alloc(s->c->arena, (total + s->c->set.nlevels) * sizeof *names);
  uint8_t *levels = ozni_arena_alloc(s->c->arena, total + s->c->set.nlevels);
  bool *named = ozni_arena_alloc(s->c->arena, (total + s->c->set.nlevels) * sizeof *named);
  if (names == nullptr || levels == nullptr || named == nullptr) {
    s->c->oom = true;
    return;
  }
  size_t n = 0;
  for (uint32_t k = 0; k < 6; k++) {
    ozni_index f = files[k];
    for (ozni_index v = lists[k] != 0 ? nd(s, f, lists[k])->first : 0; v != 0; v = nd(s, f, v)->next) {
      if (!level_item(nd(s, f, v))) {
        continue;
      }
      ozni_str text = S(s, nd(s, f, v)->text);
      bool second = false;
      if (k < 3 && listed_twice(s, lists, files, k, v, &second)) {
        ozni_str args[2] = {S(s, nd(s, s->config.otfile, s->config.otnode)->text), text};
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
      named[n] = nd(s, f, v)->kind == OZNI_N_Name;
      levels[n++] = kinds[k % 3];
    }
  }
  for (size_t k = 0; k < s->c->set.nlevels; k++, n++) {
    names[n] = s->c->set.level_names[k];
    levels[n] = s->c->set.level_kinds[k];
    named[n] = s->c->set.level_named != nullptr && s->c->set.level_named[k];
  }
  s->c->set.level_names = names;
  s->c->set.level_kinds = levels;
  s->c->set.level_named = named;
  s->c->set.nlevels = n;
}

static void options_estimates(sema *s) {
  ozni_index ef;
  ozni_index mode = ozni_sema_options_value(s, ozni_sema_intern(s, "estimates", 9), &ef);
  if (s->c->set.estimates == OZNI_ESTIMATES_FIELD && mode != 0 && nd(s, ef, mode)->kind == OZNI_N_Name) {
    s->c->est.on = !str_is(S(s, nd(s, ef, mode)->text), LANG_OF(EstimatesMode, off));
  }
}

static bool level_field(sema *s, ozni_index name) {
  ozni_str field = S(s, name);
  return str_is(field, "allow") || str_is(field, "warn") || str_is(field, "deny");
}

bool ozni_sema_check_levels(sema *s, ozni_index file, ozni_index list) {
  if (nd(s, file, list)->kind != OZNI_N_List) {
    ozni_sema_sort_mismatch(s, "List", file, list);
    return false;
  }
  bool fits = true;
  for (ozni_index v = nd(s, file, list)->first; v != 0; v = nd(s, file, v)->next) {
    if (!level_item(nd(s, file, v))) {
      ozni_sema_sort_mismatch(s, "String", file, v);
      fits = false;
    }
  }
  return fits;
}

bool ozni_sema_levels_type(sema *s, ozni_index tfile, ozni_index tnode) {
  const ozni_node *tn = nd(s, tfile, tnode);
  ozni_index df, dn;
  return tn->kind == OZNI_N_ListType && tn->first != 0 && nd(s, tfile, tn->first)->kind == OZNI_N_TypeRef &&
         ozni_sema_find_from(s, tfile, nd(s, tfile, tn->first)->text, &df, &dn) &&
         ozni_sema_std_decl(s, df, dn, OZNI_N_Type, LANG(DiagnosticName));
}

static void check_options(sema *s, ozni_index file, ozni_index block) {
  ozni_index tf = s->config.otfile, tn = s->config.otnode;
  for (ozni_index c = block != 0 ? nd(s, file, block)->first : 0; c != 0; c = nd(s, file, c)->next) {
    const ozni_node *cn = nd(s, file, c);
    ozni_index ff, fn;
    if (cn->kind == OZNI_N_Field && !ozni_sema_type_field(s, tf, tn, cn->text, &ff, &fn, 0)) {
      ozni_str args[2] = {S(s, nd(s, tf, tn)->text), S(s, cn->text)};
      diag_node(s, OZNI_D_NAM_unknownArgument, file, cn, args, 2);
    }
    if (cn->kind == OZNI_N_Field && cn->first != 0 && level_field(s, cn->text)) {
      ozni_sema_check_levels(s, file, cn->first);
    } else if (cn->kind == OZNI_N_Field && cn->first != 0 && ozni_sema_type_field(s, tf, tn, cn->text, &ff, &fn, 0) &&
               field_type_node(s, ff, fn) != 0) {
      if (!ozni_sema_check_value(s, file, cn->first, ff, field_type_node(s, ff, fn), cn->text) &&
          str_is(S(s, cn->text), "servings")) {
        s->config.options_servings_bad = true;
      }
      for (ozni_index a = nd(s, ff, fn)->first; s->config.knode == 0 && a != 0; a = nd(s, ff, a)->next) {
        const ozni_node *an = nd(s, ff, a);
        if (an->kind == OZNI_N_Annotation && str_is(S(s, an->text), "needs") && an->first != 0 &&
            str_is(S(s, nd(s, ff, an->first)->text), "kitchen")) {
          ozni_str arg = S(s, cn->text);
          diag_node(s, OZNI_D_TYP_optionLevel, file, nd(s, file, cn->first), &arg, 1);
        }
      }
    }
    static const char *const conditions[] = {"servings", "cooks", "serveAt", "cleanup", "prefer"};
    for (uint32_t k = 0; cn->kind == OZNI_N_Field && s->config.level < 1 && k < 5; k++) {
      s->config.level = str_is(S(s, cn->text), conditions[k]) ? 1 : s->config.level;
    }
  }
}

bool ozni_sema_pickable(sema *s, ozni_index name) {
  ozni_index saved = s->eval.mod, file, node;
  bool found = false;
  for (ozni_index mi = 0; !found && mi < ozni_table_count(s->pr->modules); mi++) {
    s->eval.mod = mi;
    ozni_node_kind kind = !ozni_project_packaged(s->pr, mi) && ozni_sema_find_def(s, name, &file, &node)
                              ? nd(s, file, node)->kind
                              : OZNI_N_Name;
    found = kind == OZNI_N_Recipe || kind == OZNI_N_Ingredient || kind == OZNI_N_Alias;
  }
  s->eval.mod = saved;
  return found;
}

static void check_picks(sema *s) {
  uint32_t diners;
  ozni_index list = ozni_sema_diners_list(s, &diners);
  for (ozni_index p = list != 0 ? ozni_sema_diner_next(s, list, 0) : 0; p != 0; p = ozni_sema_diner_next(s, list, p)) {
    for (ozni_index e = nd(s, s->config.dfile, p)->first; e != 0; e = nd(s, s->config.dfile, e)->next) {
      const ozni_node *en = nd(s, s->config.dfile, e);
      if (en->kind != OZNI_N_Entry || !str_is(S(s, en->text), "picks") || en->first == 0 ||
          !ozni_key_first(s->pr, s->config.dfile, nd(s, s->config.dfile, p)->first, e)) {
        continue;
      }
      for (ozni_index v = nd(s, s->config.dfile, en->first)->first; v != 0; v = nd(s, s->config.dfile, v)->next) {
        const ozni_node *vn = nd(s, s->config.dfile, v);
        if (vn->kind == OZNI_N_Name && !ozni_sema_defined_anywhere(s, vn->text)) {
          ozni_str arg = S(s, vn->text);
          ozni_sema_diag_diners(s, OZNI_D_NAM_undefined, vn, &arg, 1);
        } else if (vn->kind == OZNI_N_Name && !ozni_sema_pickable(s, vn->text)) {
          ozni_str args[2] = {{LANG(Pick), (uint32_t)strlen(LANG(Pick))}, S(s, vn->text)};
          ozni_sema_diag_diners(s, OZNI_D_TYP_axisValue, vn, args, 2);
        }
      }
    }
  }
}

typedef struct options_fields {
  sema *s;
  ozni_index file;
  ozni_index block;
} options_fields;

static bool other_field(const void *ctx, ozni_span span) {
  const options_fields *o = ctx;
  sema *s = o->s;
  ozni_index ff, fn;
  for (ozni_index c = nd(s, o->file, o->block)->first; c != 0; c = nd(s, o->file, c)->next) {
    const ozni_node *cn = nd(s, o->file, c);
    if (cn->kind == OZNI_N_Field && cn->span.start <= span.start && span.end <= cn->span.end &&
        !str_is(S(s, cn->text), "diners") &&
        ozni_sema_type_field(s, s->config.otfile, s->config.otnode, cn->text, &ff, &fn, 0)) {
      return true;
    }
  }
  return false;
}

static void options_diners_unknown(sema *s) {
  const ozni_index blocks[2] = {only_flags(s) ? 0 : s->config.onode, s->config.oflags},
                   files[2] = {s->config.ofile, s->config.offile};
  ozni_safety_cause cause, other;
  bool found = false;
  for (uint32_t k = 0; k < 2; k++) {
    options_fields o = {s, files[k], blocks[k]};
    if (blocks[k] != 0 && ozni_safety_cause_except(s->pr, nd(s, files[k], blocks[k])->span, other_field, &o, &other) &&
        (!found || ozni_safety_before(s->pr, &other, &cause))) {
      cause = other;
      found = true;
    }
  }
  if (found) {
    const ozni_node *on = nd(s, s->config.ofile, s->config.onode);
    const char *code = ozni_diag_code(cause.id);
    ozni_str args[2] = {{"diners", 6}, {code, (uint32_t)strlen(code)}};
    ozni_sema_diag_once_at(s, OZNI_D_SAF_safetyUnknown, s->config.ofile, on->name_start, on->name_end, args, 2);
  }
}

void ozni_sema_setup_configs(sema *s) {
  s->config.kentries = ozni_table_new(s->c->arena, sizeof(kentry));
  if (s->config.kentries == nullptr) {
    s->c->oom = true;
    return;
  }
  s->config.knode = find_config(s, s->c->set.kitchen, OZNI_N_Kitchen);
  s->config.kfile = mod_at(s, s->eval.mod)->file;
  if (s->config.knode != 0) {
    load_kitchen(s);
    s->config.level = 2;
  }
  s->config.onode = find_config(s, s->c->set.options, OZNI_N_Options);
  s->config.ofile = s->config.offile = mod_at(s, s->eval.mod)->file;
  if (s->config.onode != 0 && s->c->set.flags != nullptr) {
    ozni_index mod = s->eval.mod;
    s->config.oflags = find_config(s, s->c->set.flags, OZNI_N_Options);
    s->config.offile = mod_at(s, s->eval.mod)->file;
    s->eval.mod = mod;
  }
  ozni_index tf, tn;
  ozni_index annot = s->config.onode != 0 ? nd(s, s->config.ofile, s->config.onode)->first : 0;
  bool typed = annot != 0 && nd(s, s->config.ofile, annot)->kind == OZNI_N_TypeRef &&
               ozni_sema_find_from(s, s->config.ofile, nd(s, s->config.ofile, annot)->text, &tf, &tn) &&
               nd(s, tf, tn)->kind == OZNI_N_Type;
  if (s->config.onode == 0 || (!typed && !ozni_sema_find_def(s, named(s, LANG(Options)), &tf, &tn))) {
    return;
  }
  s->config.otfile = tf;
  s->config.otnode = tn;
  ozni_index df;
  s->config.dfile = s->config.ofile;
  if (ozni_sema_options_value(s, ozni_sema_intern(s, "diners", 6), &df) != 0 && df != s->config.offile) {
    s->config.dfile = df;
  }
  options_levels(s);
  options_estimates(s);
  if (!only_flags(s) && s->config.level < 1) {
    s->config.level = 1;
  }
  check_options(s, s->config.ofile, s->config.onode);
  check_options(s, s->config.offile, only_flags(s) ? 0 : s->config.oflags);
  check_picks(s);
  options_diners_unknown(s);
  run_checks(s, tf, tn, 0);
}
