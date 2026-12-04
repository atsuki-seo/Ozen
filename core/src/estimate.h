/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef OZNI_ESTIMATE_H
#define OZNI_ESTIMATE_H

#include "buf.h"
#include "ctx.h"

void ozni_estimates_line(const ozni_ctx *c, ozni_buf *b);
void ozni_estimates_json(const ozni_ctx *c, ozni_buf *b);

#endif
