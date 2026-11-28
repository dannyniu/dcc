/* DannyNiu/NJF, 2026-08-12. Public Domain. */

#ifndef dcc_stack_parts_h
#define dcc_stack_parts_h 1

// 2026-10-19:
//
// This file is called stack parts because there conceptually were 3 of them:
// 1. declared variables,
// 2. reused operands,
// 3. ephemeral temporaries.
//
// However, now it mostly handles scoping, including stuff not on the stack.

#include "c-grammar.h"
#include "../c-misc/cookie-table.h"
#include "../cpp-c/cpp-c.h"
#include <SafeTypes2.h>

//
// Partition-I of the stack: declared variables.
//
// 2026-10-27:
// Although originally intended for stack-allocated automatic variables,
// these facilities have been found to be useful for tracking data flow.
// See "2026-10-29-Ztable.md" for details.

// Wrapped in an `s2ref_t`.
// Info pertaining to the current state of a declared identifier
// used for determining:
// - whether the object variable needs a reload.
// - the type of an entity.
typedef struct {
    union {
        // Z-table key for looking up the value of the object declaration.
        cookie_t cookie;

        // For structs, unions, and enums - effective iff `declarator == NULL`.
        lalr_prod_t *body;
    };

    lex_token_t *ident; // Unowned unretained.
    lalr_prod_t *declspecs; // Unowned unretained.

    // 2026-11-08:
    // If this is a tag declaration (or definition),
    // this field will be `NULL`.
    lalr_prod_t *declarator; // Unowned unretained.
} dcc_vardecl_info_t;

// When entering a block.
// The returned dict is 'given' to (i.e. owned by) the list.
s2dict_t *ScopedDecls_Push1Scope(s2list_t *sd);

// When leaving a block.
// The returned dict is intended to be disposed.
s2dict_t *ScopedDecls_Pop1Scope(s2list_t *sd);

// Returns one of the `s2_access_*` enumerations.
// The compiler may modify the declaration info (in particular, the cookie).
int ScopedDecls_Lookup(s2list_t *sd, s2data_t *ident, dcc_vardecl_info_t **out);

// Process 1 Declaration,
// And Report Errors.
// Returns one of the `s2_access_*` enumerations barring reported errors.
//
// 2026-08-12:
// This may be refuted some time later but,
// the processing of declarations here is
// separate from the coloring of the graph.
//
// 2026-11-08: follow up to the above 2026-08-12 note:
// Yes, the processing here only handles scoping, the semantics
// of the declaration is handled in "c-semantics-decl.bits.h".
// So the separation is true, but the semantic procesing is
// handled under the same AST traversal framework.
//
// 2026-08-12:
// This function reports redeclared identifiers,
// but errors in initializer expressions are
// handled elsewhere in the compiler.
//
int ScopedDecls_Process1Decl(s2list_t *sd, lalr_prod_t *declaration, cpptu_t *ctx_tu);

//
// Partition-II of the stack: reused operands - we did away with these as of 2026-10-07.
//
// Partition-III of the stack: ephemeral temporaries.

// Embedded onto `s2data_t` objects.
typedef struct {
    // The conceptual value of this stack slot according to the mental picture.
    cookie_t cookie;

    // the address of the stack slot, relative to the beginning of the ephemerals partition.
    int32_t addrend;
} dcc_stack_entry_info_t;

// could be useful for others.
lalr_prod_t *find_direct_declaring_identifier(lalr_prod_t *dx);

// 2026-11-28:
// Specifiers are lexically white-space delimited
// keywords (barring `struct`, `union`, and `enum`).
// As such, this function assume that `genrule` consist
// of only 2 terms, with the `right_recursive` parameter
// indicating which is which.
bool find_in_specifiers_T(lalr_prod_t *declspecs, const char *spec_keyword, lalr_rule_t genrule, int right_recursive);
DEPRECATED bool find_in_specifiers(lalr_prod_t *declspecs, const char *spec_keyword);

// 2026-10-29: addition(s) for Z-table.
typedef struct {
    cookie_t value;
    size_t monotone;

    // 2026-11-01:
    // this field is not needed,
    // the Z-table is destroyed everytime a function is done compiling.
    //- int era;
} ztable_entry_t;

typedef struct {
    CookieTable ct;
    s2data_t *entries;
} ztable_t;

// 2026-08-12 (note relocated here 2026-11-01):
// A piece of pseudo-code may explain it better.
// note however, this isn't the only condition coming into play.
// ```
// bool needs_reload(entry) {
//   if( entry.monotone < monotone_global ) {
//     entry.monotone = monotone_global;
//     return true;
//   }
//   return false;
// }
// ```
//
// The global monotone counter is incremented whenever:
// - entering a function body,
// - encountering a jump label,
// - on a call to a function without the 'unsequenced' attribute,
// - on leave from the body of a conditional or loop statement.
//
// This includes basically any situation where a force-load is needed,
// plus anything else that's essentially opaque.
//
// A retroactive observation is that all these cases involve
// branching to a label at assembly level.

size_t Ztable_GlobalMonotoneRetrieve(ztable_t *restrict Z);
size_t Ztable_GlobalMonotoneIncrement(ztable_t *restrict Z);

// The returned pointer may be
// (i.e. shall be considered as)
// invalidated on a subsequent call.
ztable_entry_t *Ztable_EnsureEntry(ztable_t *restrict Z, cookie_t key);

#endif // dcc_stack_parts_h
