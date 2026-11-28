/* DannyNiu/NJF, 2026-08-14. Public Domain. */

#ifndef dcc_mental_comp_h
#define dcc_mental_comp_h 1

#include "../infra/s2bools.h"

// Declarations for META - The Mental Picture of the Compiler.

#include "../c-misc/omega.h"
#include "stack-parts.h"

// For error reporting.
#include "../cpp-c/cpp-c.h"

static bool eprint_enable = false;
#undef eprintf
#define eprintf(...) (eprint_enable && fprintf(stderr, __VA_ARGS__))

typedef struct {
    DEPRECATED CookieTable consumer_stats;
    s2list_t *mini_stream;
    s2list_t *scoped_decls;
    s2dict_t *scope_current;
    s2list_t *scopes_recycled;
    dccOmega_t *abi_oracle;
    cpptu_t *ctx_tu;

    uint64_t nonce;

    enum {
        abi_data_model_invalid = 0,
        abi_data_model_LP64,
        abi_data_model_LLP64,
        abi_data_model_ILP32,
    } data_model;

    // Stack space size for local declarations.
    // Negative for amd64 and arm64, and perhaps many other "mainstream" architectures.
    int32_t sz_localdecls, sz_reusedops DEPRECATED /* Since 2026-10-11 */;

    // relative to the beginning of the ephemerals partition.
    int32_t ptr_sp_actual;

    // Positive add-back. Yielding effective stack pointer value.
    int32_t off_sp_addend;

    // a pack of `dcc_stack_entry_info_t` elements.
    // 2026-10-11: no longer applicable.
    //- s2data_t *stack_entries_reusedops;

    // a pack of `dcc_stack_entry_info_t` elements.
    s2data_t *stack_entries_ephemerals;
} dccMeta_t;

// Actions for 'OperandDiscount' for expressions whose production rule has no sequence points,
// such as arithmetic add/sub/mul/div, and bitwise and/or/xor, and shifts, etc.
DEPRECATED void OperandDiscount_UnsequencedExpr(lalr_prod_t *node, dccMeta_t *ctx);

// Same as above, except that it's actions for 'CollectReuseStats'.
DEPRECATED void CollectReuseStats_UnsequencedExpr(lalr_prod_t *node, dccMeta_t *ctx);

// 2026-09-25:
// Interacts with the AST/DAG traverser by operating directly on the 'operand_index'.
void BinaryOperation_Exhalation(
    lalr_prod_t *node, dccMeta_t *ctx,
    ptrdiff_t *operand_index);

// 2026-09-26:
// scalar literals should be trivial, not sure about strings (i.e. character arrays).
void TerminalLeaf_Exhalation(
    lalr_prod_t *node, dccMeta_t *ctx,
    ptrdiff_t *operand_index);

// Emits restore sequence for the operand `dish`.
bool PopSequence(
    mInstr_t *dish, // the (previously) pushed operand.
    dccMeta_t *ctx, // The mental picture of the compiler.
    regid_t regid); // the register to assign to `dest_actual` of the operand.

// Emits save sequence for the operand `dish`.
void PushSequence(
    mInstr_t *dish, // the to be pushed operand.
    dccMeta_t *ctx); // The mental picture of the compiler.



// 2026-09-26 TODO: document these:
int SemaTrav_Probe(lalr_prod_t *code, dccMeta_t *ctx); // 2026-10-05 Note 1: Not necessarily expressions - applicable also to declarations, (and possibly though not yet, statements). 2026-10-16 Note 2: renamed, p.k.a. ''NodeColoring''.

int XhaleTrav_MiniStream(lalr_prod_t *code, dccMeta_t *ctx);

int64_t MiniStream_InsertSaveRestores(
    dccMeta_t *ctx, bool dryrun,
    omega_register_allocator_t *regfile,
    omega_regset_t regfile_subset);


#define S2_OBJ_TYPE_VALTYP_ATTR 0x2044

// 2026-11-01:
// Attached to expression nodes as their values. Keeps information for:
// - values (`->labor->cookie`),
// - computation actions (`->labor`),
// - typing informations (`declspecs` and `declarator`).
typedef struct {
    s2obj_base;

    // 2026-10-11:
    // Owned, needs releasing.
    // The computation(s) performed by the machine.
    mInstr_t *labor;

    // Present in the parsed AST - Unowned, unretained.
    //
    // 2026-11-05:
    // `NULL` in both fields means the value's type is a computed type,
    // not the type of any declaration in the AST (think arithmetic
    // expressions). The type information would still be recoverable
    // from the value's MINI instruction (the `labor` field)
    // or from a separate type descriptor; `NULL` **DOES NOT** mean "unknown".
    //
    // A pointer type retain both fields even when the value is the result
    // of an operation, because the pointer's typing information still
    // participates in address calculation.
    //
    //
    // 2026-11-15:
    // **Rule(s)**:
    // - Unlike with `dcc_vardecl_info_t`, the `declarator` here is the
    //   declaration modifier (if any). This is for consistency with
    //   abstract declarators.
    //
    // **Note**:
    // All information of `declspecs` in a declaration can actually be
    // derived from `declarator` by traversing the AST. The retention
    // of the `declspecs` field is due to the potential absence
    // of the `declarator` field for syntax reasons.
    //
    // **Practical Note**:
    // For leaf nodes (especially value identifiers), these are obtained
    // from `ScopedDecls_Lookup` followed by 1 `ResolveTowardsSpecifiers`.
    //
    lalr_prod_t *declspecs, *declarator;
} TypeAttributedValue_t;

TypeAttributedValue_t *TypeAttrVal_Create();

void TydeclMemberOffsetAdvance(
    dcc_tydecl_info_t *ax,
    dcc_tydecl_info_t *nt);

DEPRECATED void TydeclMembersInfoAggregate(
    dccMeta_t *ctx,
    dcc_tydecl_info_t const *restrict mdl,
    dcc_tydecl_info_t *md,
    dcc_tydecl_info_t *nt);

void SetFlagsetBitsFromKeywords(lalr_prod_t *node, int32_t TYPE_SPEC_bit, dccMeta_t *ctx);
void SetQualBitsFromKeywords(lalr_prod_t *node, int32_t TYPE_QUAL_bit, dccMeta_t *ctx);

extern cookie_t PointerPermutingTweak, TydeclPermutingTweak;

// Merges and decides both type specifiers and qualifiers.
void MergeTypeSpecifications(lalr_prod_t *node, dcc_tydecl_info_t *first, dcc_tydecl_info_t *second),
    DecideTypeSpecification(lalr_prod_t *node, dcc_tydecl_info_t **nt, dccMeta_t *ctx);

// 2026-11-21:
// Factory function for array-declarator 'spider' functions.
// Values for `where_resume` - also returned as `wants_next` indication:
// - 0: start,
// - 1: element count expression,
// - 2: direct-declarator,
// - 3: done.
// - 4: detour to qualifiers, added 2026-11-28.
int ArrayDeclaratorUngoliant(lalr_prod_t *node, dccMeta_t *ctx, int where_resume, ptrdiff_t ind_cntexpr, ptrdiff_t ind_qualspecs);

// 2026-11-22:
// Spider factory for declarators that were degenerate cases or unary groupings.
// Values for `where_resume` - also returned as `wants_next` indication:
// - 0: start,
// - 1: direct descendant,
// - 2: done.
int ParenDeclaratorUngoliant(lalr_prod_t *node, dccMeta_t *ctx, int where_resume, ptrdiff_t ind_dd);

// Added 2026-11-06.
// These two are mostly for working with chain of pointers,
// but they don't necessarily have to.
// Implemented by loop-visiting the next AST node
// until its `semantic_rule` is no longer `genrule`.
lalr_prod_t *DescendThruAll(lalr_prod_t *declarator, lalr_rule_t genrule, int recursion_term),
    *AscendThruAll(lalr_prod_t *declarator, lalr_rule_t genrule);

// This function is added 2026-11-06.
// Its name describes what it does, literally.
lalr_prod_t *Descend1AdjacentSemanticallySignificantDeclarator(lalr_prod_t *declarator);

// This function is added 2026-11-06.
// Its name describes what it does, literally.
lalr_prod_t *Ascend1AdjacentSemanticallySignificantDeclarator(lalr_prod_t *declarator);

// Added 2026-11-15.
// After resolution, the declaration-specifiers is placed
// in `declspecs_out`, and the declarator is returned.
// The returned declarator is intended for the `declarator` field
// in `TypeAttributedValue_t` structures - see comments there for
// usage requirements.
lalr_prod_t *ResolveTypedefName(lalr_prod_t *TypeNameSpecifier, lalr_prod_t **declspecs_out, dccMeta_t *ctx);

// Added 2026-11-08.
// In addition to ascending declarators, it also
// resolves identifiers by calling `ResolveTypedefName`.
lalr_prod_t *ResolveTowardsSpecifiers(lalr_prod_t *decl, lalr_prod_t **declspecs_out, dccMeta_t *ctx);

// This function is added 2026-11-06.
//
// It visits the next semantically significant array-declarator AST node
// in the descending direction, to determine whether the qualifier
// specified in `qkw` would apply to the array element.
//
// Caller SHALL ensure `declarator` - the starting point of the visit
// is a direct-declarator or an direct-abstract-declarator.
bool QueryArrayElementForQualification(lalr_prod_t *declarator, const char *qkw);

// Caller SHALL ensure `declarator` - the starting point of the visit
// is a declarator or an abstract-declarator.
bool QueryDeclaratorForDirectQualification(lalr_prod_t *declarator, const char *qkw);

bool QuerySpecifierForQualifier(lalr_prod_t *declspecs, const char *qkw);

// 2026-11-05:
// The 3 predicates below concerns the behavior of Z-table value lookup.
bool Declarator_IsPointerRestrict(lalr_prod_t *declarator);
bool Declarator_IsValueVolatile(lalr_prod_t *declarator);
bool Declaration_IsAddressTaken(lalr_prod_t *declaration);

// 2026-11-15:
// Test for pointers, arrays, and functions types.
bool TypeDecaysToPointer(lalr_prod_t *declspecs, lalr_prod_t *declarator, dccMeta_t *ctx);
bool TypeIsIntegral(lalr_prod_t *declspecs, lalr_prod_t *declarator, dccMeta_t *ctx);


// Mental 'Macros'.

// Numeric Literal Front-End for Immediates.
TypeAttributedValue_t *MetaMacroIMM_NumLitFE(lex_token_t *vtoken, dccMeta_t *meta);

// Results have same domain as (both) operands.
TypeAttributedValue_t *MetaMacroAddExpr(lalr_prod_t *prod, dccMeta_t *meta);
TypeAttributedValue_t *MetaMacroSubExpr(lalr_prod_t *prod, dccMeta_t *meta);
TypeAttributedValue_t *MetaMacroMulExpr(lalr_prod_t *prod, dccMeta_t *meta);
TypeAttributedValue_t *MetaMacroDivExpr(lalr_prod_t *prod, dccMeta_t *meta);
TypeAttributedValue_t *MetaMacroRemExpr(lalr_prod_t *prod, dccMeta_t *meta);
TypeAttributedValue_t *MetaMacroLShift(lalr_prod_t *prod, dccMeta_t *meta);
TypeAttributedValue_t *MetaMacroBitAnd(lalr_prod_t *prod, dccMeta_t *meta);
TypeAttributedValue_t *MetaMacroBitOr(lalr_prod_t *prod, dccMeta_t *meta);
TypeAttributedValue_t *MetaMacroXOR(lalr_prod_t *prod, dccMeta_t *meta);

#endif // dcc_mental_comp_h
