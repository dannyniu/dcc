/* DannyNiu/NJF, 2026-08-23. Public Domain. */

// 2026-08-30:
// Handles the definition of 1 function.
// Although it's possible to extend it to the entirety of all
// external declarations, it makes determining the boundary of
// forward traversal more difficult for the register allocator.

#ifndef SemaX
#define SemaX
#include "c-grammar.h"
#include "mental-comp.h"

#define ErrChk(...) __VA_ARGS__

#define OpTerm(n) (void)n; break; case n:;

#define X(prodrule, decls, declsbody,                   \
          actions1, actions1body,                       \
          actions2, actions2body, ...)                  \
    void foo##prodrule(                                 \
        lalr_prod_t *node, dccMeta_t *ctx,              \
        ptrdiff_t *operand_index){                      \
        ErrChk declsbody; #decls; assert( prodrule );   \
        switch( *operand_index ){ default:              \
                #actions1; { ErrChk actions1body; }     \
                #actions2; { ErrChk actions2body; } } }

#endif // SemaX
