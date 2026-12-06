/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef OZNI_DEFCHECK_H
#define OZNI_DEFCHECK_H

#include "resolve.h"

typedef struct checker {
  ozni_project *pr;
  ozni_index mod;
  ozni_index file;
  ozni_resolver r;
} checker;

typedef struct decl_ref {
  ozni_index mod;
  ozni_index file;
  ozni_index node;
} decl_ref;

ozni_index ozni_defcheck_intern(checker *k, const char *z);
bool ozni_defcheck_find_decl(const checker *k, ozni_index from, ozni_index name, decl_ref *out);
void ozni_defcheck_unknown_field(checker *k, const char *owner, const ozni_node *at, ozni_str name);
void ozni_defcheck_members(checker *k, ozni_index holder, const char *owner, const decl_ref *keys);

#endif
