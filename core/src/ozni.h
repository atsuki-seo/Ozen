/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef OZNI_H
#define OZNI_H

#include <stddef.h>
#include <stdint.h>

typedef struct ozni_allocator {
  void *(*alloc)(void *ctx, size_t size);
  void (*release)(void *ctx, void *ptr, size_t size);
  void *ctx;
} ozni_allocator;

typedef struct ozni_limits {
  uint64_t steps;
  uint32_t depth;
  uint32_t nodes;
  size_t input_bytes;
} ozni_limits;

typedef struct ozni_settings {
  bool strict;
  bool record;
  const char *kitchen;
  const char *options;
  const char *flags;
  const char *entry;
  const char *target;
  const char *const *level_names;
  const uint8_t *level_kinds;
  const bool *level_named;
  size_t nlevels;
  bool fixes;
  bool json;
  bool api;
  bool schedule;
  bool pick;
  uint8_t estimates;
} ozni_settings;

enum { OZNI_ESTIMATES_FIELD, OZNI_ESTIMATES_ON, OZNI_ESTIMATES_OFF };

enum { OZNI_LEVEL_ALLOW, OZNI_LEVEL_WARN, OZNI_LEVEL_DENY, OZNI_LEVEL_EXPECT };

typedef struct ozni_source {
  const char *path;
  const char *text;
  size_t len;
} ozni_source;

typedef enum ozni_severity : uint8_t {
  OZNI_SEV_ERROR,
  OZNI_SEV_WARNING,
  OZNI_SEV_INFO,
} ozni_severity;

typedef enum ozni_diag_id : uint16_t {
#define OZNI_DIAG(code, cat, name, sev) OZNI_D_##cat##_##name,
#include "diag_codes.def"
#undef OZNI_DIAG
  OZNI_D_COUNT
} ozni_diag_id;

const char *ozni_diag_code(ozni_diag_id id);
const char *ozni_diag_name(ozni_diag_id id);
ozni_severity ozni_diag_default_severity(ozni_diag_id id);

typedef enum ozni_layer : uint8_t {
  OZNI_LAYER_BASE,
  OZNI_LAYER_CHECK,
  OZNI_LAYER_ANALYSIS,
  OZNI_LAYER_SCHEDULE,
  OZNI_LAYER_OUTPUT,
  OZNI_LAYER_DRIVER,
  OZNI_LAYER_ENTRY,
} ozni_layer;

ozni_layer ozni_diag_layer(ozni_diag_id id);
bool ozni_diag_reads_time(ozni_diag_id id);
bool ozni_diag_retired(ozni_diag_id id);
uint32_t ozni_diag_code_start(const char *code, uint32_t len);
bool ozni_diag_lookup(const char *code, size_t len, ozni_diag_id *out);

ozni_limits ozni_default_limits(void);

enum { OZNI_AST_SPANS = 1, OZNI_AST_RULES = 2 };

typedef enum ozni_emit : unsigned {
#define OZNI_EMIT(name, bit, key) OZNI_EMIT_##name = bit,
#include "emit.def"
#undef OZNI_EMIT
} ozni_emit;

typedef enum ozni_mode : uint8_t {
  OZNI_MODE_CHECK,
  OZNI_MODE_MODULES,
  OZNI_MODE_ENTRY,
  OZNI_MODE_EMBEDDED_STD,
  OZNI_MODE_DEFINITIONS,
  OZNI_MODE_STEPS,
  OZNI_MODE_REQUIRES,
  OZNI_MODE_IR,
  OZNI_MODE_SCHEDULE,
  OZNI_MODE_ANNOTATIONS,
  OZNI_MODE_RECORD,
  OZNI_MODE_FIELDS,
  OZNI_MODE_STD_CHECK,
  OZNI_MODE_EMBEDDED_ESTIMATES,
  OZNI_MODE_ENTRIES,
} ozni_mode;

char *ozni_run_text(const ozni_allocator *a, const ozni_limits *lim, const ozni_settings *set,
                    const ozni_source *srcs, size_t n, ozni_mode mode, const char *entry, int *has_errors);
char *ozni_debug_ast_text(const ozni_allocator *a, const ozni_limits *lim, const ozni_source *src,
                          unsigned flags, int *has_errors);
char *ozni_format_text(const ozni_allocator *a, const ozni_limits *lim, const ozni_source *src, int *has_errors);
char *ozni_bundle_text(const ozni_allocator *a, const ozni_limits *lim, const ozni_settings *set,
                       const ozni_source *srcs, size_t n, const ozni_source *phrases, size_t nphrases, int *has_errors);
char *ozni_unbundle_text(const ozni_allocator *a, const ozni_limits *lim, const ozni_source *src, int *has_errors);
void ozni_free_text(const ozni_allocator *a, char *text);

typedef struct ozni_config_ref {
  size_t count;
  size_t file;
  size_t other;
  size_t len;
  bool unread;
} ozni_config_ref;

char *ozni_config_text(const ozni_allocator *a, const ozni_limits *lim, const ozni_source *srcs, size_t n,
                       bool options, const char *name, ozni_config_ref *ref);
char *ozni_run_json(const ozni_allocator *a, const ozni_limits *lim, const ozni_settings *set,
                    const ozni_source *srcs, size_t n, unsigned emit, int *has_errors);

#endif
