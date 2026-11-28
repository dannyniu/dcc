/* DannyNiu/NJF, 2026-11-08. Public Domain. */

#include "c-semantics.errchk.bits.h"

X( TU_genrule,

   VarDecls, (),

   ProbeActions, ( OpTerm(0); OpTerm(1); ),

   Exhalation, (), // TODO (2026-11-08).
    )

X( funcdef_funcdef, // TODO 2026-11-08: tentative.

   VarDecls, (
       int subret;

       // 2026-11-08: Certainly there will be other information entities.
       // TODO_t **outterscope = (s2dict_t **)&node->value;
       ),

   ProbeActions, (
       // Initialize Z-table (TODO),
       // Reset global monotone counter (TODO),

       ctx->scope_current = ScopedDecls_Push1Scope(
           ctx->scoped_decls);// Push 1 Scope.

       assert( ctx->scope_current );

       OpTerm(3);

       // 2026-11-08:
       // Actually, it contains nothing that're not re-constructable,
       // it should be safe to release it.
       subret = s2list_insert(
           ctx->scopes_recycled,
           ScopedDecls_Pop1Scope(
               ctx->scoped_decls)->pobj,
           s2_setter_gave); // Pop 1 Scope,

       assert( subret == s2_access_success );

       // 2026-11-08:
       // Positioned at head after `ScopedDecls_Pop1Scope`.
       subret = s2list_get_T(s2dict_t)(
           ctx->scoped_decls, &ctx->scope_current);

       assert( subret == s2_access_success );

       // Free Z-table (TODO).
       ),

   Exhalation, (), // TODO (2026-11-08).
    )

X( decl_decl,

   VarDecls, (
       dcc_tydecl_info_t const **specs = (dcc_tydecl_info_t const **)&node->terms[0].production->value;
       ),

   ProbeActions, (
       OpTerm(0);
       node->value = s2obj_retain(specs[0]->pobj);
       if( node->terms[1].production )
           OpTerm(1); // 2026-11-08: come back later.

       ScopedDecls_Process1Decl(ctx->scoped_decls, node, ctx->ctx_tu);
       ),

   Exhalation, (),
    )

X( decl_with_attr,

   VarDecls, (
       dcc_tydecl_info_t const **specs = (dcc_tydecl_info_t const **)&node->terms[1].production->value;
       ),

   ProbeActions, (
       OpTerm(0); // The attributes.
       OpTerm(1);
       node->value = s2obj_retain(specs[0]->pobj);
       OpTerm(2); // 2026-11-08: come back later.

       ScopedDecls_Process1Decl(ctx->scoped_decls, node, ctx->ctx_tu);
       ),

   Exhalation, (),
    )

// 2026-11-16:
// Identical to the **same** macro in "c-semantics-decl.bits.h",
// unintentional differences here, if any, are errors.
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

X( initdecls_genrule,

   VarDecls, (
       dcc_tydecl_info_t const **specs = (dcc_tydecl_info_t const **)&node->parent->value;
       dcc_tydecl_info_t **nt = (dcc_tydecl_info_t **)&node->value;
       ),

   ProbeActions, (
       TODO( 2026-11-16: Examine closely when working on this );
       nt_CopySpecifiers(specs);
       OpTerm(0);
       OpTerm(2);
       ),

   Exhalation, (),
    )

X( initdecl_init,

   VarDecls, (),

   ProbeActions, (
       OpTerm(0);
       TODO( 2026-11-11. ); OpTerm(2);
       ),

   Exhalation, (),
    )

/* Local Variables: */
/* c-macro-names-with-semicolon: ("X") */
/* End: */
