/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef OZNI_AST_H
#define OZNI_AST_H

#include "ctx.h"

#define OZNI_NODE_KINDS(X)                                                                              \
  X(Error) X(File) X(Dimension) X(Unit) X(Base) X(Axis) X(Enum) X(Value) X(Finer) X(Trait)              \
  X(Ingredient) X(Kind) X(Vessel) X(Dirt) X(Alias) X(Rule) X(RuleCase) X(Property) X(Source) X(Action)  \
  X(Extend) X(Param) X(Default) X(Output) X(Recipe) X(Menu) X(Kitchen) X(Options) X(Type) X(TypeField)  \
  X(Check) X(Package) X(Module) X(Bundle) X(BundleFrom) X(Phrases) X(Import) X(ImportName)              \
  X(ImportAlias)                                                                                        \
  X(Uses) X(Takes) X(Variant) X(Steps) X(Field) X(On) X(Section) X(Marker) X(TypeRef)                   \
  X(CallArgs) X(TypeArgs) X(Alt) X(StateArg) X(BareArg) X(UnionType) X(OptionalType) X(ListType)        \
  X(RecordType) X(TupleType) X(RangedType) X(Block) X(Let) X(LetTuple) X(BindName) X(If) X(Repeat)      \
  X(Serve) X(After) X(Plate) X(Ingredients) X(Item) X(Annotation) X(Binary) X(Unary) X(Not) X(Range)    \
  X(RangeFrom) X(RangeTo) X(Call) X(NamedArg) X(Member) X(Quantity) X(QtyPart) X(Number) X(NumberRange) \
  X(String) X(MlString) X(Bool) X(Vague) X(List) X(Record) X(Entry) X(Construct) X(Name) X(Make) X(Buy) \
  X(Choose) X(Assemble) X(PerServing) X(RangeAbove) X(ContainsArg) X(Unstated) X(Dish)

typedef enum ozni_node_kind : uint8_t {
#define OZNI_NODE_ENUM(k) OZNI_N_##k,
  OZNI_NODE_KINDS(OZNI_NODE_ENUM)
#undef OZNI_NODE_ENUM
  OZNI_N_COUNT
} ozni_node_kind;

typedef struct ozni_node {
  ozni_node_kind kind;
  bool local;
  ozni_span span;
  ozni_index text;
  ozni_index text2;
  ozni_index text3;
  uint32_t name_start;
  uint32_t name_end;
  ozni_index first;
  ozni_index last;
  ozni_index next;
} ozni_node;

typedef enum ozni_rule : uint8_t {
#define OZNI_RULE(r) OZNI_R_##r,
#include "rules.def"
#undef OZNI_RULE
  OZNI_R_COUNT
} ozni_rule;

typedef enum ozni_removed_kind : uint8_t {
  OZNI_RK_BLOCK,
  OZNI_RK_CLAUSE,
  OZNI_RK_TOKEN,
  OZNI_RK_CALL,
  OZNI_RK_FIELD,
  OZNI_RK_AXIS,
  OZNI_RK_ARGS,
  OZNI_RK_OUTPUT,
  OZNI_RK_STRING,
  OZNI_RK_TRAIT,
  OZNI_RK_ALIAS,
} ozni_removed_kind;

typedef enum ozni_removed : uint8_t {
#define OZNI_REMOVED(id, kind, owner, word, instead) OZNI_RM_##id,
#include "removed.def"
#undef OZNI_REMOVED
  OZNI_RM_COUNT
} ozni_removed;

typedef struct ozni_removed_row {
  ozni_removed_kind kind;
  const char *owner;
  const char *word;
  const char *instead;
} ozni_removed_row;

typedef struct ozni_removed_row_args {
  ozni_str args[2];
} ozni_removed_row_args;

typedef struct ozni_ast {
  ozni_table *nodes;
  ozni_index root;
  uint8_t rules[(OZNI_R_COUNT + 7) / 8];
} ozni_ast;

const char *ozni_node_kind_name(ozni_node_kind k);
const char *ozni_decl_word(ozni_node_kind k);
const char *ozni_rule_name(ozni_rule r);
ozni_removed_row ozni_removed_get(ozni_removed r);
ozni_removed_row_args ozni_removed_args(ozni_removed r);
bool ozni_removed_named(ozni_removed_kind kind, ozni_str word, ozni_str args[2]);
const ozni_node *ozni_node_get(const ozni_ast *ast, ozni_index i);

[[nodiscard]] bool ozni_parse(ozni_ctx *c, ozni_index file, ozni_ast *ast);

#endif
