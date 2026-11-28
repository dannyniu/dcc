/* DannyNiu/NJF, 2026-08-10. Public Domain. */

// OMEGA - The ABI Oracle.

#ifndef dcc_omega_h
#define dcc_omega_h 1

#include "../lalr-common/lalr.h"
#include "mini.h"

typedef struct dcc_omega dccOmega_t;

// Can be embedded onto the data buffer of an `s2data_t` object.
typedef struct {
    // the actual size of this structure.
    size_t desc_size;

    // the size and alignment (in bytes) of
    // the type described by this structure.
    long size, align;

    // Other ABI-defined info.
} omega_type_desc_t;

#define S2_OBJ_TYPE_TYDECL_INFO 0x2045

typedef struct dcc_tydecl_info dcc_tydecl_info_t;

struct dcc_tydecl_info {
    s2obj_base;

    // - 0: Not a specifier (may be a declarator, or a list thereof).
    // - 1: Built-in type specifier or qualifier.
    // - 2: `struct-or-union-specifier`.
    // - 3: reserved for function declarators, may revert.
    // Others TBD.
    char species;

    // True for `member_names`,
    // False for `info_anchor`.
    char is_info_anchor_owned;

    // When species is 1:
    // one of the `mini_scalar_types` enumerands.
    // Like `size/align`, this is a property of the declarand.
    short type;

    // - 0: N/A.
    // - 1: evaluating a struct,
    // - 2: evaluating a union,
    // - 3: evaluating a parameters list,
    short misc;

    // **important**.
    // defined only for types and objects (literally, per standard).
    // not applicable to members and their lists, as they aren't types or objects.
    short is_complete;

    union {
        // when `misc` is 1.
        struct {
            // 2026-10-11 TODO: bit fields.
            short bit_begin;
            short bits_span;
        };

        // position of the function argument.
        int arg_pos;
    };

    // Only valid for `species == 1`. Tracks the presence
    // of storage/type specifier/qualifier keywords.
    // The special value -1 is used to propagate
    // errors detected in the (right-)recursion
    // chain, where diagnoses are reported.
    // (Perhaps-TODO: _Complex, _BitInt(ce), etc.)
#define TYPE_SPEC_VOID     1L
#define TYPE_SPEC_BOOL     2L
#define TYPE_SPEC_CHAR     4L
#define TYPE_SPEC_SHORT    8L
#define TYPE_SPEC_INT      16L
#define TYPE_SPEC_FLOAT    32L
#define TYPE_SPEC_DOUBLE   64L
#define TYPE_SPEC_SIGNED   128L
#define TYPE_SPEC_UNSIGNED 256L
#define TYPE_SPEC_LONG     512L
#define TYPE_SPEC_LLONG    (TYPE_SPEC_LONG + TYPE_SPEC_LONG)

    // When processing the `long` specifier,
    // there can be multiple of them,
    // and overflowing the following limit
    // triggers an immediate fatal error.
#define TYPE_SPEC_LMASK    (8192L-TYPE_SPEC_LONG)

    // Added 2026-11-10:
    // User-defined type(s). This is a processing path trigger
    // when standard-keywords are mixed with user-defined types.
#define TYPE_SPEC_UDEF     16384L
    int16_t flagset;

#define TYPE_QUAL_CONST    1L
#define TYPE_QUAL_VOLATILE 2L
#define TYPE_QUAL_RESTRICT 4L
    int16_t qbits;

    union
    {
        // Only valid for `species == 2` on the anchor term's node in the AST.
        // Retained, owned, needs releasing.
        s2dict_t *member_names;

        // Points to the anchor term:
        // - `struct-or-union` specifier for aggregate,
        // - `pointer-base` for certain forms of direct declarators.
        // Unretained, unowned.
        dcc_tydecl_info_t *info_anchor;
    };

    // Offset of a struct member from the beginning of the struct.
    int64_t baseaddr; // **important** for struct members.

    // When the evaluation of a piece of declaration is complete,
    // these fields contain the said properties pertaining to
    // the _declarands_ rather than specifiers, members declarators lists,
    // or anything else that's inaccessible as objects.
    //
    // Note: the term 'declarand' is a dcc invention and is
    // not (yet) a standard term. The need arise to distinguish
    // the properties of the specifier and declared identifier,
    // and since certain declarators are abstract (i.e. having no identifier),
    // the use of the term 'declarand' seems natural.
    int64_t size; // **important** for leaf declarands.
    int64_t align; // **important** for leaf declarands.

    // Declarand and declarator are, in a way, two sides of the same coin -
    // in that a declarator takes a specifier or another declarator as input,
    // and produces a declarand or another declarator as output.
    // Here, we refer to these 'input' as 'base'.
    int64_t size_ofbase, align_ofbase; // **important** for declarators.

    // 2026-11-25:
    // Wouldn't have been added if wasn't for the
    // new C23 benign re-definition ''feature''.
    cookie_t type_fingerprint;

    // flags defined by specific omega instances.
    uint64_t machine_specific1;
    uint64_t machine_specific2;
};

dcc_tydecl_info_t *dcc_tydecl_create();
void fprint_tydecl(FILE *fp, dcc_tydecl_info_t *x, int indentlevel);

typedef void (*omega_aggregate_type_mapreduce_func)(
    int misc,
    dcc_tydecl_info_t *lr, // linked recursion,
    dcc_tydecl_info_t *nt); // node term.

// information regarding function call arguments and return result.
typedef struct {
    // The actual argument value is in RAM,
    // and is pointed to by this substituted pointer.
    int pointer_substituted;

    // 0 means it's not passed in register.
    regid_t regid;

    // (positive?) offset from the stack pointer at the time of the call.
    int32_t sp_offset;
} omega_operand_info_t;

// used by the mental picture of the compiler
// to determine the placement of arguments.
//
// ought to be saved on the AST/DAG node of the function call expression,
// perhaps wrapped in an `s2ref_t`.
typedef struct omega_func_args_placer omega_func_args_placer_t;

typedef int (*func_args_placer_supply_prototype_t)(
    omega_func_args_placer_t *ctx,
    lalr_prod_t *specifier,
    lalr_prod_t *declarator);

typedef int (*func_args_placer_query_for_result_t)(
    omega_func_args_placer_t *ctx,
    omega_operand_info_t *opinfo);

typedef int (*func_args_placer_query_for_nextarg_t)(
    omega_func_args_placer_t *ctx,
    omega_operand_info_t *opinfo);

struct omega_func_args_placer
{
    int (*supply_prototype)(
        omega_func_args_placer_t *ctx,
        lalr_prod_t *specifier,
        lalr_prod_t *declarator);

    int (*query_placement_for_result)(
        omega_func_args_placer_t *ctx,
        omega_operand_info_t *opinfo);

    int (*query_placement_for_nextarg)(
        omega_func_args_placer_t *ctx,
        omega_operand_info_t *opinfo);

    // Other members defined by ABI.
};

// 2026-08-14:
// Operations on register file that helps register allocation.
// When a reload is determined as necessary elsewhere (e.g. according to
// the declaration info in the scoped declarations list), these interfaces
// are consulted for where to load the datum into.
typedef struct omega_register_allocator omega_register_allocator_t;

typedef enum {
    // These are bitmask flags.
    // ABI-specific set(s) start from the 6th bit - i.e. decimal value 64.
    omega_regset_all = -1,
    omega_regset_default = 0,

    // By default, they're neither cleared by `clearallmarks`,
    // thus nor touched by while generating machine code.
    // This is changed between runs of code-gen to determine
    // whether it's better to save those registers to amortize
    // the cost of spilling.  As such, specifying any of the
    // following values, enables the respective sets of registers
    // to be used, and their save/restore sequence to be generated.
    omega_regset_callee_saved_GPR = 1,
    omega_regset_callee_saved_FPR = 2, // Recognized also as SIMD for many ABIs.

    // The sets that could be invalidated across function calls, unless a
    // function has no argument, or a function with only integer arguments
    // calls a function with only floating-point arguments (or vice versa).
    omega_regset_args_GPR = 4,
    omega_regset_args_FPR = 8,
} omega_regset_t;

typedef void (*omega_initregalloc_t)(
    omega_register_allocator_t *ctx, omega_regset_t regset);

// returns 0 if not found in the register file.
typedef regid_t (*omega_cookie2regid_t)(
    omega_register_allocator_t *ctx, mInstr_t *dish);

// returns all-zero cookie if not found in the register file.
typedef cookie_t (*omega_getregcookie_t)(
    omega_register_allocator_t *ctx, regid_t regid);

// returns one of `s2_access_{success,nullval,error}`.
typedef int (*omega_setregcookie_t)(
    omega_register_allocator_t *ctx, regid_t regid, mInstr_t *dish);

// marks the register as unavailable.
typedef void (*omega_markregister_t)(
    omega_register_allocator_t *ctx, regid_t regid);

// retrieves an available (i.e. unmarked) register.
typedef regid_t (*omega_getavailable_t)(
    omega_register_allocator_t *ctx, mInstr_t *recipient);

// clear registers' marks:
// If `regset` is 0, then only temporary (i.e. caller-saved) registers
// are cleared. To clear all sets of registers, specify all-ones (i.e. -1).
typedef void (*omega_clearallmarks_t)(
    omega_register_allocator_t *ctx, omega_regset_t regset);

// Computes the intersection of 2 register sets: Corresponding registers
// with the same cookie value are preserved, others have their cookie
// value cleared to all-bits-zero. Does not alter markings.
typedef int (*omega_regalloc_intersect_t)(
    omega_register_allocator_t *ctx,
    omega_register_allocator_t const *other);

// Invalidates the specified set of registers by clearing their
// cookie values to all-bits-zero. Does not alter markings.
typedef int (*omega_regalloc_invalidate_t)(
    omega_register_allocator_t *ctx, omega_regset_t regset);

struct omega_register_allocator
{
    // the size of this structure,
    // consulted when copying it.
    size_t struct_sz;

    omega_initregalloc_t initregalloc;

    omega_cookie2regid_t cookie2regid;
    omega_getregcookie_t getregcookie;
    omega_setregcookie_t setregcookie;

    omega_markregister_t markregister;
    omega_getavailable_t getavailable;
    omega_clearallmarks_t clearallmarks;

    omega_regalloc_intersect_t intersect;
    omega_regalloc_invalidate_t invalidate;
};

typedef struct {
    regid_t regid;
    int mark;
    cookie_t value_current;
} register_file_entry_t;

typedef omega_register_allocator_t *(*create_register_allocator_ctx_func)();
typedef omega_func_args_placer_t *(*create_func_args_placer_ctx_func)();

struct dcc_omega {
    bool char_is_signed;

    short stack_align;

    // Indexed with `mini_scalar_types` enumeration constants.
    omega_type_desc_t **types_descs;

    omega_aggregate_type_mapreduce_func aggregate_type_mapreduce;

    create_func_args_placer_ctx_func create_func_args_placer_ctx;

    create_register_allocator_ctx_func create_register_allocator_ctx;
};

#endif // dcc_omega_h
