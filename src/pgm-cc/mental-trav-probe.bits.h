/* DannyNiu/NJF, 2026-08-29. Public Domain. */

#ifndef SemaX_Incs
#define SemaX_Incs
#include "mental-comp.h"
#include "c-grammar.h"

typedef struct eval_stack_chained_ctx eval_stack_chained_t;

struct eval_stack_chained_ctx {
    eval_stack_chained_t *ret;
    ptrdiff_t operand_index;
    lalr_prod_t *body;
};
#endif

#define SemaX

#define glue(a,b) xglue(a,b)
#define xglue(a,b) a##b

// 2026-11-14. These function follow the 'Spider' protocol:
//
// Under a given `ctx`, the spider is given a `node` whose semantics
// is to be processed.
//
// The spider is given a pointer `operand_index` to a `ptrdiff_t` whose
// initial value is -1 (negative one).
//
// - The spider may return to its caller and request that it be resumed
//   by writing a non-negative integer to the location;
//
// - The value of the integer corresponds to a term in the node, whose
//   semantic information is deemed not ready by the spider for it to continue.
//
// - The spider may indicate that it will not process the node
//   by returning leaving `*operand_index` with the value -1 (negative one).
//
//   **Note**: the usual case for this is when the semantic information
//   for the node is ready. But another use-case is envisioned, where a batch
//   of spiders are called without the caller checking for grammar rule
//   association - leaving the spiders themselves to do (multi-?)association.
//
// A set of helper macros: `VarDecls`, `ProbeActions`, `Exhalation`, `OpTerm`,
// and the `X`-macro are provided as boilerplates for spiders. See their
// definitions for usage restrictions.
//
#define VarDecls(...) __VA_ARGS__
#define ProbeActions(...) __VA_ARGS__
#define OpTerm(n) { *operand_index = n; return; case n:; }
#define X(rule, decls, declsbody, actions, actionsbody, ...)    \
    static void glue(ProbeActions_, rule)(                      \
        lalr_prod_t *node,                                      \
        dccMeta_t *ctx,                                         \
        ptrdiff_t *operand_index)                               \
    {   decls declsbody;                                        \
        (void)node; (void)ctx;                                  \
        (void)operand_index;                                    \
        switch( *operand_index ) {                              \
        default: actions actionsbody;                           \
            *operand_index = -1; } }

#include "c-semantics.bits.h"

#undef X
#define X(rule, decls, declsbody, actions, actionsbody, ...)            \
    if( rfp == rule ) {                                                 \
        lalr_prod_t *node = sp->body;                                   \
        glue(ProbeActions_, rule)(node, ctx, &sp->operand_index); \
        Reached("%s, %td.\n", #rule, sp->operand_index);                 \
        if( sp->operand_index < 0 ) {                                   \
            assert( sp->operand_index == -1 );                          \
            goto finish_eval_1term;                                     \
        } else {                                                        \
            node = sp->body->terms[sp->operand_index].production;       \
            rfp = c_grammar_rules[node->semantic_rule];                 \
            bp = calloc(1, sizeof(eval_stack_chained_t));               \
            assert( bp );                                               \
            bp->ret = sp;                                               \
            bp->operand_index = -1;                                     \
            bp->body = node;                                            \
            sp = bp;                                                    \
            goto start_evaluation;                                      \
        } } else


#ifndef VarDecls
#define VarDecls(...)
#endif

#ifndef ProbeActions
#define ProbeActions(...)
#endif

extern strvec_t *ns_rules_c;

int ProbeTravIdent(lalr_prod_t *code, dccMeta_t *ctx)
{
    eval_stack_chained_t rs_anch = {
        .ret = NULL,
        .operand_index = -1,
        .body = code,
    };
    eval_stack_chained_t *sp = &rs_anch, *bp;

    lalr_rule_t rfp = c_grammar_rules[sp->body->semantic_rule];
    // int subret;
    int ret = 0;

start_evaluation:
    //- print_prod(sp->body, 0, ns_rules_c);
    //- fprintf(stderr, "rule id: %d, rfp: %p [%p]. sp.ret: %p.\n", sp->body->semantic_rule, rfp, const_declit, sp->ret);
#include "c-semantics.bits.h"
    { fprintf(stderr, "unrecognized rule: %d. implementation underway?\n", sp->body->semantic_rule); }
    ; // This semicolon here is because of the `else` clause in the macro `X`, so DO NOT REMOVE!

finish_eval_1term:
    if( sp == &rs_anch )
        return ret;

    bp = sp;
    sp = sp->ret;
    free(bp);
    rfp = c_grammar_rules[sp->body->semantic_rule];
    goto start_evaluation;
}

#undef NodeColoring
#undef OperandDiscount
#undef CollectReuseStats
#undef ProbeTravIdent
