/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef OZEN_CLI_LOOKUP_H
#define OZEN_CLI_LOOKUP_H

#include "../../core/include/ozen.h"
#include "ozni.h"

int ozen_explain(const ozni_allocator *a, const char *query, const char *lang);
int ozen_doc(const ozni_allocator *a, int nargs, char **args, const char *format);

#endif
