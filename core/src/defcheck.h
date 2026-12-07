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

typedef enum ozni_value_fault : uint8_t {
  OZNI_FAULT_NONE,
  OZNI_FAULT_SORT,
  OZNI_FAULT_UNIT,
  OZNI_FAULT_DIMENSION,
  OZNI_FAULT_VALUE
} ozni_value_fault;

ozni_index ozni_defcheck_intern(checker *k, const char *z);
bool ozni_defcheck_find_decl(const checker *k, ozni_index from, ozni_index name, decl_ref *out);
bool ozni_defcheck_axis_has(const checker *k, decl_ref axis, ozni_index value);
const char *ozni_defcheck_sort_word(ozni_node_kind kind);
ozni_value_fault ozni_defcheck_quantity(checker *k, const char *type, ozni_index value, bool computed, ozni_buf *b,
                                        ozni_str *got);
ozni_value_fault ozni_defcheck_one_of(checker *k, const char *type, ozni_index value, ozni_str *got);

#endif
