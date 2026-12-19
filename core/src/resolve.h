/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef OZNI_RESOLVE_H
#define OZNI_RESOLVE_H

#include "ast.h"
#include "buf.h"

typedef struct ozni_def {
  ozni_index name;
  ozni_index node;
  bool local;
} ozni_def;

typedef struct ozni_module {
  ozni_index name;
  ozni_index file;
  ozni_index pkg;
  ozni_index root;
  bool is_std;
  bool has_recipe;
  bool has_menu;
  ozni_table *defs;
  ozni_table *bindings;
  ozni_index *slots;
  uint32_t cap;
} ozni_module;

typedef struct ozni_package {
  ozni_index name;
  ozni_index version;
  ozni_index file;
  ozni_index decl;
  const char *prefix;
  size_t prefix_len;
  bool is_std;
  bool bundle;
  bool record;
} ozni_package;

typedef struct ozni_estimates_section {
  ozni_index target_file;
  ozni_index target_node;
  ozni_index file;
  ozni_index node;
  ozni_index mod;
  ozni_index holder;
  ozni_index name;
  bool packaged;
  bool shadowed;
  bool unusable;
} ozni_estimates_section;

typedef struct ozni_project {
  ozni_ctx *c;
  size_t nuser;
  ozni_ast *asts;
  ozni_table *modules;
  ozni_table *packages;
  ozni_table *values;
  ozni_table *packaged_values;
  ozni_table *sections;
  ozni_index root_pkg;
  ozni_index std_pkg;
  ozni_index estimates_pkg;
  ozni_index estimates_from;
  ozni_index estimates_to;
  ozni_index prelude;
  struct ozni_safety_table *safety;
  ozni_index entry_mod;
  ozni_index entry_node;
  struct ozni_units *units;
  ozni_table *cyclic;
  bool syntax_errors;
} ozni_project;

#define OZNI_REF_PLACES(X)                                                                                  \
  X(INGREDIENT_PARENT, "trait", OZNI_N_Trait)                                                               \
  X(TRAIT_PARENT, "trait", OZNI_N_Trait)                                                                    \
  X(KIND_PARENT, "trait, kind", OZNI_N_Trait, OZNI_N_Kind)                                                  \
  X(VESSEL_PARENT, "trait, vessel", OZNI_N_Trait, OZNI_N_Vessel)                                            \
  X(DIRT_PARENT, "trait", OZNI_N_Trait)                                                                     \
  X(AXES, "axis", OZNI_N_Axis)                                                                              \
  X(FOOD, "ingredient, alias", OZNI_N_Ingredient, OZNI_N_Alias)                                             \
  X(CONCENTRATION, "ingredient, alias, trait", OZNI_N_Ingredient, OZNI_N_Alias, OZNI_N_Trait)             \
  X(PARAM, "dimension, enum, ingredient, alias, trait, kind", OZNI_N_Name, OZNI_N_Enum, OZNI_N_Ingredient,  \
    OZNI_N_Alias, OZNI_N_Trait, OZNI_N_Kind)                                                                \
  X(USES, "trait, kind, hands", OZNI_N_Trait, OZNI_N_Kind)                                                  \
  X(LEAVES, "dirt", OZNI_N_Dirt)                                                                            \
  X(LEAVES_WHAT, "dirt, a food parameter", OZNI_N_Dirt)                                                     \
  X(LEAVES_ON, "trait, kind", OZNI_N_Trait, OZNI_N_Kind)                                                    \
  X(PLATE_ON, "vessel, a property made with vesselOrder", OZNI_N_Vessel)                                    \
  X(KITCHEN_PLACE, "kind", OZNI_N_Kind)                                                                     \
  X(KITCHEN_TABLEWARE, "vessel", OZNI_N_Vessel)                                                             \
  X(UNIT, "dimension", OZNI_N_Name)                                                                         \
  X(RULE_AFTER, "trait", OZNI_N_Trait)                                                                      \
  X(PART_TRAITS, "trait", OZNI_N_Trait)                                                                     \
  X(PART_EXTENDS, "a part of the same ingredient", OZNI_N_Error)                                            \
  X(VALUE_PARAM, "dimension, enum, trait, ingredient", OZNI_N_Name, OZNI_N_Enum, OZNI_N_Trait, OZNI_N_Ingredient)

typedef enum ozni_ref_place : uint8_t {
#define OZNI_REF_ENUM(place, ...) OZNI_REF_##place,
  OZNI_REF_PLACES(OZNI_REF_ENUM)
#undef OZNI_REF_ENUM
} ozni_ref_place;

typedef struct ozni_resolver {
  ozni_project *pr;
  ozni_index mod;
  ozni_ast *ast;
  ozni_table *scope;
  bool in_entry;
  uint32_t depth;
  bool estimates;
} ozni_resolver;

[[nodiscard]] bool ozni_project_load(ozni_ctx *c, const ozni_source *user, size_t nuser, ozni_project *pr);
const ozni_module *ozni_project_module(const ozni_project *pr, ozni_index i);
bool ozni_render_modules(const ozni_project *pr, ozni_buf *b);
bool ozni_project_find(const ozni_project *pr, ozni_index mod, ozni_index name, ozni_index *out_mod,
                       ozni_index *out_def);
bool ozni_project_find_estimates(const ozni_project *pr, ozni_index mod, ozni_index name, ozni_index *out_mod,
                                 ozni_index *out_def);
bool ozni_project_packaged(const ozni_project *pr, ozni_index mod);
bool ozni_project_cyclic(const ozni_project *pr, ozni_index file, ozni_index node);
bool ozni_project_find_unit(const ozni_project *pr, ozni_index mod, ozni_index name, ozni_index *out_mod,
                            ozni_index *out_def);
bool ozni_project_estimates(const ozni_project *pr, ozni_index file, ozni_index node, ozni_index *out_file,
                            ozni_index *out_node);
ozni_index ozni_config_decl(const ozni_ctx *c, const ozni_ast *ast, ozni_index item, ozni_node_kind kind);
bool ozni_config_copied(const ozni_project *pr, ozni_index file, ozni_index decl);
size_t ozni_project_candidates(const ozni_project *pr, ozni_index mod, ozni_index name, ozni_index *mods,
                               ozni_index *defs, size_t cap);
ozni_index ozni_project_import_target(const ozni_project *pr, ozni_index mod, ozni_index import);
[[nodiscard]] bool ozni_resolver_init(ozni_project *pr, ozni_index mod, ozni_resolver *r);
void ozni_resolver_forget(ozni_resolver *r);
void ozni_resolver_know(ozni_resolver *r, ozni_index name);
bool ozni_resolve_name(ozni_resolver *r, ozni_index name, uint32_t start, uint32_t end);
void ozni_resolve_expr(ozni_resolver *r, ozni_index expr);
void ozni_resolve_type(ozni_resolver *r, ozni_index type);
void ozni_resolve_undefined(ozni_resolver *r, ozni_index name, uint32_t start, uint32_t end);
bool ozni_ref_allowed(const ozni_project *pr, ozni_index mod, ozni_ref_place place, ozni_index name);
const char *ozni_ref_words(ozni_ref_place place);
void ozni_resolve_kind(ozni_resolver *r, ozni_ref_place place, ozni_index name, uint32_t start, uint32_t end);
void ozni_field_lines(ozni_buf *out);
void ozni_annotation_lines(ozni_buf *out);
bool ozni_uses_sound(ozni_project *pr, ozni_index mod, ozni_index file, ozni_index entry);
bool ozni_written_sound(ozni_project *pr, ozni_index mod, ozni_index file, ozni_index type);
bool ozni_project_reserved(const ozni_project *pr, const ozni_module *m, const ozni_node *decl);
const ozni_node *ozni_project_node(const ozni_project *pr, ozni_index file, ozni_index i);
bool ozni_render_definitions(const ozni_project *pr, ozni_buf *b);
bool ozni_render_public(const ozni_project *pr, ozni_buf *b, unsigned emit);
bool ozni_project_entry(ozni_project *pr, bool pick);
bool ozni_project_is_entry(const ozni_project *pr, ozni_index mod, ozni_index node_index);
bool ozni_render_entry(ozni_project *pr, ozni_buf *b);
bool ozni_render_entries(ozni_project *pr, ozni_buf *b);
[[nodiscard]] bool ozni_apply_levels(ozni_project *pr);
[[nodiscard]] bool ozni_level_names_std(ozni_project *pr);
[[nodiscard]] bool ozni_units_build(ozni_project *pr);
void ozni_defcheck(ozni_project *pr, bool std);

#endif
