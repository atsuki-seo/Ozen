/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef OZNI_KEYS_H
#define OZNI_KEYS_H

#include "resolve.h"

void ozni_check_keys(ozni_project *pr, const bool *parsed);
void ozni_key_twice(ozni_ctx *c, ozni_span at, ozni_str owner, ozni_str written_key);
bool ozni_key_named_before(const ozni_ast *ast, ozni_index first, ozni_index arg);
bool ozni_annotation_once_argument(ozni_str annotation, ozni_str argument);

#endif
