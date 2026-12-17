/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef OZNI_SAFETY_H
#define OZNI_SAFETY_H

#include "resolve.h"

typedef struct ozni_safety_cause {
  ozni_diag_id id;
  ozni_span span;
} ozni_safety_cause;

[[nodiscard]] bool ozni_safety_marks(ozni_project *pr);
size_t ozni_safety_count(const ozni_project *pr);
bool ozni_safety_broken(const ozni_project *pr, ozni_index file, ozni_index decl, ozni_safety_cause *cause);
typedef bool (*ozni_safety_skip)(const void *ctx, ozni_span span);

bool ozni_safety_cause_in(const ozni_project *pr, ozni_span within, ozni_safety_cause *cause);
bool ozni_safety_cause_except(const ozni_project *pr, ozni_span within, ozni_safety_skip skip, const void *ctx,
                              ozni_safety_cause *cause);
bool ozni_safety_before(const ozni_project *pr, const ozni_safety_cause *a, const ozni_safety_cause *b);

#endif
