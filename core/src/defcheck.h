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
ozni_value_fault ozni_defcheck_quantity(checker *k, const char *type, ozni_index value, bool computed, ozni_str *got);

/* ledger.c: the one rule of the lowest doneness a declaration requires. ozni_decl_written_doneness gives the value a
   holder (an ingredient, or a part when PART) writes as minDoneness, or 0. ozni_decl_min_doneness gives the rank on
   the axis doneness that the ingredient ING, or its part PART when PART.node is not 0, requires: the written
   minDoneness (the part's, then the ingredient's), else done for a Hazard, raised by the highest of its contains;
   *WRITTEN, when not null, says whether a written value decided it. A walk past containsDepth keeps the rank it has
   found and reports MAC005. */
ozni_index ozni_decl_written_doneness(const checker *k, decl_ref holder, bool part);
int ozni_decl_min_doneness(checker *k, decl_ref ing, decl_ref part, bool *written);

#endif
