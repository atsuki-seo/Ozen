/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include "ozni.h"
#include "text.h"

static const struct {
  const char *code;
  const char *name;
  ozni_severity severity;
} registry[OZNI_D_COUNT] = {
#define OZNI_DIAG(code, cat, name, sev) {#code, #name, OZNI_SEV_##sev},
#include "diag_codes.def"
#undef OZNI_DIAG
};

const char *ozni_diag_code(ozni_diag_id id) { return registry[id].code; }

const char *ozni_diag_name(ozni_diag_id id) { return registry[id].name; }

ozni_severity ozni_diag_default_severity(ozni_diag_id id) { return registry[id].severity; }

ozni_layer ozni_diag_layer(ozni_diag_id id) {
  static const struct {
    const char *key;
    ozni_layer layer;
  } rows[] = {
#define OZNI_DIAG_LAYER(cat, layer) {#cat, OZNI_LAYER_##layer},
#define OZNI_DIAG_CODE_LAYER(code, layer) {#code, OZNI_LAYER_##layer},
#include "diag_layers.def"
#undef OZNI_DIAG_CODE_LAYER
#undef OZNI_DIAG_LAYER
  };
  const char *code = registry[id].code;
  for (size_t k = 0; k < sizeof rows / sizeof rows[0]; k++) {
    if (ozni_strcmp(code, rows[k].key) == 0) {
      return rows[k].layer;
    }
  }
  for (size_t k = 0; k < sizeof rows / sizeof rows[0]; k++) {
    if (rows[k].key[3] == '\0' && ozni_strncmp(code, rows[k].key, 3) == 0) {
      return rows[k].layer;
    }
  }
  return OZNI_LAYER_CHECK;
}

bool ozni_diag_reads_time(ozni_diag_id id) {
  static const char *const rows[] = {
#define OZNI_DIAG_TIME(code) #code,
#include "diag_times.def"
#undef OZNI_DIAG_TIME
  };
  for (size_t k = 0; k < sizeof rows / sizeof rows[0]; k++) {
    if (ozni_strcmp(registry[id].code, rows[k]) == 0) {
      return true;
    }
  }
  return false;
}

bool ozni_diag_retired(ozni_diag_id id) {
  static const char *const rows[] = {
#define OZNI_DIAG_RETIRED(code) #code,
#include "diag_retired.def"
#undef OZNI_DIAG_RETIRED
  };
  for (size_t k = 0; k < sizeof rows / sizeof rows[0]; k++) {
    if (ozni_strcmp(registry[id].code, rows[k]) == 0) {
      return true;
    }
  }
  return false;
}

uint32_t ozni_diag_code_start(const char *code, uint32_t len) {
  uint32_t at = 0;
  for (uint32_t k = 0; k < len; k++) {
    at = code[k] == ':' ? k + 1 : at;
  }
  return at;
}

bool ozni_diag_lookup(const char *code, size_t len, ozni_diag_id *out) {
  for (int id = 0; id < OZNI_D_COUNT; id++) {
    if (ozni_strncmp(registry[id].code, code, len) == 0 && registry[id].code[len] == '\0') {
      *out = (ozni_diag_id)id;
      return true;
    }
  }
  return false;
}
