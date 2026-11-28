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

#define OpTerm(n) { (void)n; break; case n:; }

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

// 2026-11-21:
// These here ensures any difference between
// definitions of these macro can be caught.
//
// Propagates specifier information to declarator(s).
#define nt_CopySpecifiers(specs)                                \
    nt[0]->type = specs[0]->type;                               \
    nt[0]->size_ofbase = specs[0]->size;                        \
    nt[0]->align_ofbase = specs[0]->align;                      \
    nt[0]->is_complete = specs[0]->is_complete;                 \
    nt[0]->type_fingerprint = specs[0]->type_fingerprint;       \
    nt[0]->machine_specific1 = specs[0]->machine_specific1;     \
    nt[0]->machine_specific2 = specs[0]->machine_specific2;

// During 'capture', specifier information flows top-down.
// Applicable only to declarators, not to lists thereof.
#define nt_SpecifiersCapture(pt)                                \
    nt[0]->type = pt[0]->type;                                  \
    nt[0]->size_ofbase = pt[0]->size_ofbase;                    \
    nt[0]->align_ofbase = pt[0]->align_ofbase;                  \
    nt[0]->is_complete = pt[0]->is_complete;                    \
    nt[0]->type_fingerprint = pt[0]->type_fingerprint;          \
    nt[0]->machine_specific1 = pt[0]->machine_specific1;        \
    nt[0]->machine_specific2 = pt[0]->machine_specific2;

// During 'bubble', declarand information flows bottom-up.
// Applicable only to declarators, not to lists thereof.
#define nt_DeclarandBubble(dd)                                          \
    /*nt[0]->type = dd[0]->type;                                        \
      nt[0]->size = dd[0]->size;                                        \
      nt[0]->align = dd[0]->align;                                      \
      nt[0]->is_complete = dd[0]->is_complete;                          \
      /* type-fingerprint is evaluated by the node explicitly */
