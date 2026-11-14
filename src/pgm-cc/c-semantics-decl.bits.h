/* DannyNiu/NJF, 2026-10-05. Public Domain. */

#include "c-semantics.errchk.bits.h"

// 2026-10-17: Attributes are evaluated - on-demand, afterwards.

X( aggr_decl,

   VarDecls, (),

   ProbeActions, (
       // `node->value` is NULL by virtual of being SafeTypes2-allocated.

       // Tag name present, declare it in the current scope.
       s2data_t *nsid = s2data_create(0);
       s2data_t *t;

       int subret;
       s2ref_t *ent;
       dcc_vardecl_info_t *di;

       t = node->terms[0].production->terms[0].terminal->str;
       s2data_puts(nsid, t, s2data_len(t));
       s2data_putc(nsid, ' ');

       assert( node->terms[2].production );
       t = node->terms[2].production->terms[0].terminal->str;
       s2data_puts(nsid, t, s2data_len(t));
       s2data_putfin(nsid);

       subret = s2dict_get_T(s2ref_t)(ctx->scope_current, nsid, &ent);
       assert( subret != s2_access_error );
       if( subret == s2_access_nullval )
       {
           // parenthesised `calloc` because the corresponding free is not intercepted.
           di = (calloc)(1, sizeof *di);
           di->ident = node->terms[2].production->terms[0].terminal;
           di->declspecs = node;
           di->declarator = NULL;
           di->body = NULL; // incomplete (yet).
           ent = s2ref_create(di, free);
           subret = s2dict_set(ctx->scope_current, nsid, ent->pobj, s2_setter_gave);
           assert( subret == s2_access_success );
       }
       else
       {
           assert( subret == s2_access_success );
           TODO( 2026-11-10: Resolve reference to declared tag );
       }
       ),

   Exhalation, (),
    )

X( aggr_def,

   VarDecls, (
       dcc_tydecl_info_t **aggrinfo = (dcc_tydecl_info_t **)&node->value;
       dcc_tydecl_info_t **members = (dcc_tydecl_info_t **)&node->terms[4].production->value;
       ),

   ProbeActions, (
       node->value = dcc_tydecl_create()->pobj;

       if( node->terms[2].production )
       {
           // Tag name present, declare it in the current scope.
           s2data_t *nsid = s2data_create(0);
           s2data_t *t;

           int subret;
           s2ref_t *ent;
           dcc_vardecl_info_t *di;

           t = node->terms[0].production->terms[0].terminal->str;
           s2data_puts(nsid, t, s2data_len(t));
           s2data_putc(nsid, ' ');

           t = node->terms[2].production->terms[0].terminal->str;
           s2data_puts(nsid, t, s2data_len(t));
           s2data_putfin(nsid);

           subret = s2dict_get_T(s2ref_t)(ctx->scope_current, nsid, &ent);
           assert( subret != s2_access_error );
           if( subret == s2_access_nullval )
           {
               // parenthesised `calloc` because the corresponding free is not intercepted.
               di = (calloc)(1, sizeof *di);
               di->ident = node->terms[2].production->terms[0].terminal;
               di->declspecs = node;
               di->declarator = NULL;
               di->body = node->terms[4].production;
               ent = s2ref_create(di, free);
               subret = s2dict_set(ctx->scope_current, nsid, ent->pobj, s2_setter_gave);
               assert( subret == s2_access_success );
           }
           else
           {
               assert( subret == s2_access_success );
               if( !(di = s2ref_unwrap(ent))->body )
               {
                   di->body = node->terms[4].production;
               }
               else
               {
                   ccDiagnoseError(ctx->ctx_tu, "Body redefinition of an aggregate.", spelling_and_site(node->terms[2].production->terms[0].terminal));
                   ccDiagnose(elog_note, "The previous one" spelling_and_site(di->ident));
               }
           }
       }

       // this need to propagate to all members.
       aggrinfo[0]->misc = c_grammar_rules[
           node->terms[0].production->semantic_rule] == aggrkind_struct;

       aggrinfo[0]->member_names = s2dict_create();

       // accumulate information from members list.
       OpTerm(4);

       // Place important metadata from members onto the specifier.
       aggrinfo[0]->species = 2;
       aggrinfo[0]->flagset |= TYPE_SPEC_UDEF;
       aggrinfo[0]->machine_specific1 = members[0]->machine_specific1;
       aggrinfo[0]->machine_specific2 = members[0]->machine_specific2;

       // The final caclulation that applies to both structs and unions.
       aggrinfo[0]->size = members[0]->size + members[0]->align - 1;
       aggrinfo[0]->size -= aggrinfo[0]->size % members[0]->align;
       aggrinfo[0]->align = members[0]->align;
       aggrinfo[0]->is_complete = true;
       ),

   Exhalation, (),
    )

// 2026-10-24:
// The grammar rule for both member-declarat{ion,or}-list are left-recursive.
// The _general handling_ is as follow:
// 1. Compute the cumulative alignment requirement and size of the left node,
// 2. Compute the alignment requirement and size of the right node,
// 3. Combine them forming the cumulative property of the current node.
// 4. The top-level final compuation pads the aggregate as a whole.
//
// The following deserve observation, and are invariants:
// 1. The leaf nodes - i.e. member-declarat{ion,or} always have its individual size computed,
// 2. The generalization rule ("*_genrule") always have its cumulative size computed.
// 3. The left-most element in the parsed tree of aggregate's member declarations is a leaf degenerate case of the generalization rule.
//
// The complication arise when considering the mixing of
// member-declaration-list and member-declarator-list.
// To this end:
// 1. Accumulation of alignment requirements and sizes happen at declarator level, necessitating:
// 2. The accumulated information be passed down from declarations level to declarators level.
//
// There are 4 'tydecl-info' elements that're under consideration at each node:
// - `mdl`: the left child node, which is a list production at surface, and could be a leaf production semantically.
// - `md`: the right child node, which is always a leaf production due to left-recursion.
// - `nt`: the current node, which:
//   - begin by serving its child nodes with information of its (direct) parent,
//   - transitions eventually towards completion, becoming a `mdl`.
// - `pt`: the parent node.
//
// At all time:
// - the left child node `mdl`, and `pt` the parent node, are not modified;
// - the information pertaining to `nt` the current node, are derived only from `mdl` and `md`;
// - only adjustments to `baseaddr` are applied to `md` when analyzing the semantics of structs.
//
// Finally, the left-most element in the parsed tree of a
// member declaration's declarators assumes the cumulative stats
// of the member-declaration-list of the parent of member-declaration
// that is the parent of the said left-most element,
//
// Other rule-specific information are discussed below.

X( member_decl_list_genrule,

   VarDecls, (
       dcc_tydecl_info_t const **pt = (dcc_tydecl_info_t const **)&node->parent->value;
       dcc_tydecl_info_t **mdl = (dcc_tydecl_info_t **)&node->terms[0].production->value;
       dcc_tydecl_info_t **md  = (dcc_tydecl_info_t **)&node->terms[1].production->value;
       dcc_tydecl_info_t **nt  = (dcc_tydecl_info_t **)&node->value;
       ),

// 2026-10-24:
// Because the node `pt` that's relatively parent to the current node is never modified,
// the current node `nt` can be safely repurposed as its direct children's parent node,
// all before its information is complete.

   ProbeActions, (
       node->value = dcc_tydecl_create()->pobj;

       // this need to propagate to all members.
       nt[0]->misc = pt[0]->misc;
       nt[0]->member_names = (s2dict_t *)s2obj_retain(pt[0]->member_names->pobj);

       // running tally.
       nt[0]->size = pt[0]->size;
       nt[0]->align = pt[0]->align;

       OpTerm(0); // tally interlude.
       nt[0]->size = mdl[0]->size;
       nt[0]->align = mdl[0]->align;

       OpTerm(1);
       TydeclMembersInfoAggregate(ctx, *pt, *md, *nt);
       ctx->abi_oracle->aggregate_type_mapreduce(*mdl, *md, *nt);
       ),

   Exhalation, (),
    )

// During 'capture', specifier information flows top-down.
// Applicable only to declarators, not to lists thereof.
#define nt_SpecifiersCapture(pt)                \
    nt[0]->type = pt[0]->type;                  \
    nt[0]->size_ofbase = pt[0]->size_ofbase;    \
    nt[0]->align_ofbase = pt[0]->align_ofbase;  \
    nt[0]->is_complete = pt[0]->is_complete;

// During 'bubble', declarand information flows bottom-up.
// Applicable only to declarators, not to lists thereof.
#define nt_DeclarandBubble(dd)                  \
    nt[0]->type = dd[0]->type;                  \
    nt[0]->size = dd[0]->size;                  \
    nt[0]->align = dd[0]->align;                \
    nt[0]->is_complete = dd[0]->is_complete;

X( member_decl_member_decl,

   VarDecls, (
       dcc_tydecl_info_t const **pt = (dcc_tydecl_info_t const **)&node->parent->value;
       dcc_tydecl_info_t **specs = (dcc_tydecl_info_t **)&node->terms[1].production->value;
       dcc_tydecl_info_t **dd = (dcc_tydecl_info_t **)&node->terms[2].production->value;
       dcc_tydecl_info_t **nt = (dcc_tydecl_info_t **)&node->value;
       ),

   ProbeActions, (
       OpTerm(1); // evaluate specifiers.

       if( !specs[0]->is_complete )
       {
           ccDiagnoseError(ctx->ctx_tu, "Type specifier for members must be complete!", spelling_and_site(node->terms[3].terminal));
       }
       else
       {
           node->value = dcc_tydecl_create()->pobj;

           // this need to propagate to all members.
           nt[0]->misc = pt[0]->misc;
           nt[0]->member_names = (s2dict_t *)s2obj_retain(pt[0]->member_names->pobj);

           // running tally.
           //
           // 2026-10-24:
           // these are the information pertaining to preceeding fields in the aggregate to be passed down.
           nt[0]->size = pt[0]->size;
           nt[0]->align = pt[0]->align;

           // the type-spec.
           //
           // 2026-10-24:
           // For declarators to evaluate specifiers into 'declarands',.
           nt[0]->type = specs[0]->type;
           nt[0]->size_ofbase = specs[0]->size;
           nt[0]->align_ofbase = specs[0]->align;
           nt[0]->is_complete = specs[0]->is_complete;
           nt[0]->machine_specific1 = specs[0]->machine_specific1;
           nt[0]->machine_specific2 = specs[0]->machine_specific2;

           // 2026-10-24:
           // Yes, at this point the values in the fields in `nt` are inconsistent.
           // This is because they serve 2 set of related but different purposes.
           // It will become consistent when it 'completes'.

           if( !node->terms[2].production )
           {
               // anonymous member.

               TODO( 2026-11-08: Check for duplicate member names. );

               nt[0]->size = nt[0]->size_ofbase;
               nt[0]->align = nt[0]->align_ofbase;

               // 2026-10-18:
               // The function call in the following line destroys `nt[0]->{size,align}`, but the
               // information is not lost - they're still present in `nt[0]->{size,align}_ofbase`.
               // This case is also unambiguous - the absance of the member-declarator-list
               // signifies that this is the anonymous member case.
               //
               // Yet what's more, you can't take the size or alignment of an anonymous object,
               // so the presence of the information is of marginal relevance.
               TydeclMembersInfoAggregate(ctx, *pt, *nt, *nt);
               // 2026-10-24:
               // not calling `aggregate_type_mapreduce` because `nt` is
               // the sole element and will be accounted for
               // at the member-declaration-list level.
           }
           else
           {
               // there can be one or more named members, descend.
               OpTerm(2);

               // adopt the tally ran by descendant nodes.
               nt[0]->size = dd[0]->size;
               nt[0]->align = dd[0]->align;
               nt[0]->machine_specific1 = dd[0]->machine_specific1;
               nt[0]->machine_specific2 = dd[0]->machine_specific2;
               TydeclMembersInfoAggregate(ctx, *pt, *nt, *nt);
               // 2026-10-24:
               // not calling `aggregate_type_mapreduce` because `nt` is
               // the sole element and will be accounted for
               // at the member-declaration-list level.
           }

           // 2026-10-24:
           // By now, `nt` is supposed to be 'complete'.
       }
       ),

   Exhalation, (),
    )

X( stor_cls_spec_auto,
   VarDecls, (),
   ProbeActions, (),
   Exhalation, (),
    )

X( stor_cls_spec_constexpr,
   VarDecls, (),
   ProbeActions, (),
   Exhalation, (),
    )

X( stor_cls_spec_extern,
   VarDecls, (),
   ProbeActions, (),
   Exhalation, (),
    )

X( stor_cls_spec_register,
   VarDecls, (),
   ProbeActions, (),
   Exhalation, (),
    )

X( stor_cls_spec_static,
   VarDecls, (),
   ProbeActions, (),
   Exhalation, (),
    )

X( stor_cls_spec_thrd_local,
   VarDecls, (),
   ProbeActions, (),
   Exhalation, (),
    )

X( stor_cls_spec_typedef,
   VarDecls, (),
   ProbeActions, (),
   Exhalation, (),
    )

X( typespec_void,
   VarDecls, (),
   ProbeActions, ( SetFlagsetBitsFromKeywords(node, TYPE_SPEC_VOID, ctx); ),
   Exhalation, (),
    )

X( typespec_bool,
   VarDecls, (),
   ProbeActions, ( SetFlagsetBitsFromKeywords(node, TYPE_SPEC_BOOL, ctx); ),
   Exhalation, (),
    )

X( typespec_char,
   VarDecls, (),
   ProbeActions, ( SetFlagsetBitsFromKeywords(node, TYPE_SPEC_CHAR, ctx); ),
   Exhalation, (),
    )

X( typespec_short,
   VarDecls, (),
   ProbeActions, ( SetFlagsetBitsFromKeywords(node, TYPE_SPEC_SHORT, ctx); ),
   Exhalation, (),
    )

X( typespec_int,
   VarDecls, (),
   ProbeActions, ( SetFlagsetBitsFromKeywords(node, TYPE_SPEC_INT, ctx); ),
   Exhalation, (),
    )

X( typespec_float,
   VarDecls, (),
   ProbeActions, ( SetFlagsetBitsFromKeywords(node, TYPE_SPEC_FLOAT, ctx); ),
   Exhalation, (),
    )

X( typespec_double,
   VarDecls, (),
   ProbeActions, ( SetFlagsetBitsFromKeywords(node, TYPE_SPEC_DOUBLE, ctx); ),
   Exhalation, (),
    )

X( typespec_signed,
   VarDecls, (),
   ProbeActions, ( SetFlagsetBitsFromKeywords(node, TYPE_SPEC_SIGNED, ctx); ),
   Exhalation, (),
    )

X( typespec_unsigned,
   VarDecls, (),
   ProbeActions, ( SetFlagsetBitsFromKeywords(node, TYPE_SPEC_UNSIGNED, ctx); ),
   Exhalation, (),
    )

X( typespec_long,

   VarDecls, (
       dcc_tydecl_info_t **pt = (dcc_tydecl_info_t **)&node->parent->value;
       ),

   ProbeActions, (
       node->value = dcc_tydecl_create()->pobj;
       if( (pt[0]->flagset & TYPE_SPEC_LMASK) / TYPE_SPEC_LONG <= 2 )
       {
           pt[0]->flagset =
               (pt[0]->flagset & ~TYPE_SPEC_LMASK) |
               ((pt[0]->flagset + TYPE_SPEC_LONG) &
                TYPE_SPEC_LMASK);
       }
       else
       {
           ccDiagnoseError(ctx->ctx_tu, "Too many `long` specifiers", spelling_and_site(node->terms[0].terminal));
       }
       ),

   Exhalation, (),
    )

// 2026-11-09:
// `typespec_aggr` is a degenerate case handled by `aggr_{def,decl}` above.
// `typespec_typedef_name` is partially handled in the lexer hack,
// the rest of it are handled by identifier resolution.
// TODO 2026-11-09: implement `typespec_enum` and `typespec_typeof_spec` later.

X( typedefname_ident,

   VarDecls, (
       dcc_tydecl_info_t **nt = (dcc_tydecl_info_t **)&node->value;
       lalr_prod_t *res;
       ),

   ProbeActions, (
       res = ResolveTowardsSpecifiers(node, ctx);
       if( res ) *nt = (dcc_tydecl_info_t *)s2obj_retain(res->value);
       ),

   Exhalation, (),
    )

// 2026-11-10:
// Lucky now there's the attribute term, this is no longer a degenerate term.
X( spec_qual_list_base,

   VarDecls, (
       dcc_tydecl_info_t **nt = (dcc_tydecl_info_t **)&node->value;
       dcc_tydecl_info_t **dd = (dcc_tydecl_info_t **)&node->terms[0].production->value;
       ),

   ProbeActions, (
       OpTerm(0);

       MergeTypeSpecifications(node, NULL, *dd);

       if( !node->parent || c_grammar_rules[
               node->parent->semantic_rule] != spec_qual_list_genrule )
       {
           DecideTypeSpecification(node, nt, ctx);
       }
       ),

   Exhalation, (),
    )

X( spec_qual_list_genrule,

   VarDecls, (
       dcc_tydecl_info_t **nt = (dcc_tydecl_info_t **)&node->value;
       dcc_tydecl_info_t **dp = (dcc_tydecl_info_t **)&node->terms[0].production->value;
       dcc_tydecl_info_t **dd = (dcc_tydecl_info_t **)&node->terms[1].production->value;
       ),

   ProbeActions, (
       OpTerm(0);
       OpTerm(1);

       MergeTypeSpecifications(node, *dp, *dd);

       if( !node->parent || c_grammar_rules[
               node->parent->semantic_rule] != spec_qual_list_genrule )
       {
           DecideTypeSpecification(node, nt, ctx);
       }
       ),

   Exhalation, (),
    )

// 2026-11-10:
// Lucky now there's the attribute term, this is no longer a degenerate term.
X( declspecs_base,

   VarDecls, (
       dcc_tydecl_info_t **nt = (dcc_tydecl_info_t **)&node->value;
       dcc_tydecl_info_t **dd = (dcc_tydecl_info_t **)&node->terms[0].production->value;
       ),

   ProbeActions, (
       OpTerm(0);

       MergeTypeSpecifications(node, NULL, *dd);

       if( !node->parent || c_grammar_rules[
               node->parent->semantic_rule] != declspecs_genrule )
       {
           DecideTypeSpecification(node, nt, ctx);
       }
       ),

   Exhalation, (),
    )

X( declspecs_genrule,

   VarDecls, (
       dcc_tydecl_info_t **nt = (dcc_tydecl_info_t **)&node->value;
       dcc_tydecl_info_t **dp = (dcc_tydecl_info_t **)&node->terms[0].production->value;
       dcc_tydecl_info_t **dd = (dcc_tydecl_info_t **)&node->terms[1].production->value;
       ),

   ProbeActions, (
       OpTerm(0);
       OpTerm(1);

       MergeTypeSpecifications(node, *dp, *dd);

       if( !node->parent || c_grammar_rules[
               node->parent->semantic_rule] != declspecs_genrule )
       {
           DecideTypeSpecification(node, nt, ctx);
       }
       ),

   Exhalation, (),
    )

X( member_declarators_list_genrule,

   VarDecls, (
       dcc_tydecl_info_t const **pt = (dcc_tydecl_info_t const **)&node->parent->value;
       dcc_tydecl_info_t **mdl = (dcc_tydecl_info_t **)&node->terms[0].production->value;
       dcc_tydecl_info_t **md  = (dcc_tydecl_info_t **)&node->terms[2].production->value;
       dcc_tydecl_info_t **nt  = (dcc_tydecl_info_t **)&node->value;
       ),

   ProbeActions, (
       node->value = dcc_tydecl_create()->pobj;

       // need to propagate to all members.
       nt[0]->misc = pt[0]->misc;
       nt[0]->member_names = (s2dict_t *)s2obj_retain(pt[0]->member_names->pobj);
       nt_SpecifiersCapture(pt);

       OpTerm(0); OpTerm(2);
       TydeclMembersInfoAggregate(ctx, *mdl, *md, *nt);
       ctx->abi_oracle->aggregate_type_mapreduce(*mdl, *md, *nt);
       ),

   Exhalation, (),
    )

X( declarator_pointer,

   VarDecls, (
       dcc_tydecl_info_t const **pt = (dcc_tydecl_info_t const **)&node->parent->value;
       dcc_tydecl_info_t **dp = (dcc_tydecl_info_t **)&node->terms[0].production->value;
       dcc_tydecl_info_t **dd = (dcc_tydecl_info_t **)&node->terms[1].production->value;
       dcc_tydecl_info_t **nt = (dcc_tydecl_info_t **)&node->value;
       ),

   ProbeActions, (
       node->value = dcc_tydecl_create()->pobj;

       // need to propagate to all descendant declarators.
       nt[0]->misc = pt[0]->misc;
       nt[0]->member_names = (s2dict_t *)s2obj_retain(pt[0]->member_names->pobj);

       // 'capture' of specifier information.
       nt_SpecifiersCapture(pt);

       // This declarator is a pointer
       OpTerm(0);

       // evaluating the `direct-declarator` (`terms[1]`) term.
       nt[0]->type = dp[0]->type;
       nt[0]->size_ofbase = dp[0]->size;
       nt[0]->align_ofbase = dp[0]->align;
       nt[0]->is_complete = dp[0]->is_complete;
       OpTerm(1);

       // Unlike array and function direct-declarators,
       // pointer direct-declarators have 2 `*_ofbase` value sources:
       // 1. that of the specifier towards the pointer 'symbol',
       // 2. that of the pointer towards the direct-declarator.
       //
       // So the a single info on this node is not sufficient, and different
       // child nodes needs to be consulted depending on what you're asking.

       // 'bubble' of declarand information.
       nt_DeclarandBubble(dd);
       ctx->abi_oracle->aggregate_type_mapreduce(NULL, NULL, *nt);
       ),

   Exhalation, (),
    )

X( direct_declarator_ident,

   VarDecls, (
       dcc_tydecl_info_t const **pt = (dcc_tydecl_info_t const **)&node->parent->value;
       dcc_tydecl_info_t **nt  = (dcc_tydecl_info_t **)&node->value;
       ),

   ProbeActions, (
       node->value = dcc_tydecl_create()->pobj;

       // need to propagate to all descendant declarators.
       nt[0]->misc = pt[0]->misc;
       nt[0]->member_names = (s2dict_t *)s2obj_retain(pt[0]->member_names->pobj);

       // 'capture' of specifier information.
       nt_SpecifiersCapture(pt);

       if( nt[0]->member_names )
       {
           lex_token_t *nam;
           lalr_prod_t *tmp;
           s2ref_t *ref;
           int subret;
           nam = node->terms[0].production->terms[0].terminal;
           subret = s2dict_get_T(s2ref_t)(nt[0]->member_names, nam->str, &ref);
           assert( subret != s2_access_error );
           if( subret == s2_access_success )
           {
               tmp = s2ref_unwrap(ref);
               ccDiagnoseError(ctx->ctx_tu, "Duplicate member in aggregate.", spelling_and_site(nam));
               ccDiagnose(elog_note, "The previous one" spelling_and_site(tmp->terms[0].production->terms[0].terminal));
           }
           else
           {
               assert( subret == s2_access_nullval );

               // `node` is weakref-wrapped to break reference cycle.
               s2dict_set(nt[0]->member_names, nam->str, s2ref_create_weakref(node)->pobj, s2_setter_gave);
           }
       }

       // 'bubble' of declarand information - in this case, it's a *reflect*.
       nt[0]->size = nt[0]->size_ofbase;
       nt[0]->align = nt[0]->align_ofbase;
       ctx->abi_oracle->aggregate_type_mapreduce(NULL, NULL, *nt);
       ),

   Exhalation, (),
    )

X( direct_declarator_paren,

   VarDecls, (
       dcc_tydecl_info_t const **pt = (dcc_tydecl_info_t const **)&node->parent->value;
       dcc_tydecl_info_t **dd = (dcc_tydecl_info_t **)&node->terms[1].production->value;
       dcc_tydecl_info_t **nt = (dcc_tydecl_info_t **)&node->value;
       ),

   ProbeActions, (
       node->value = dcc_tydecl_create()->pobj;

       // need to propagate to all descendant declarators.
       nt[0]->misc = pt[0]->misc;
       nt[0]->member_names = (s2dict_t *)s2obj_retain(pt[0]->member_names->pobj);

       // 'capture' of specifier information.
       nt_SpecifiersCapture(pt);

       OpTerm(1);

       // 'bubble' of declarand information.
       nt_DeclarandBubble(dd);
       ctx->abi_oracle->aggregate_type_mapreduce(NULL, NULL, *nt);
       ),

   Exhalation, (),
    )

X( direct_declarator_array,

   VarDecls, (
       dcc_tydecl_info_t const **pt = (dcc_tydecl_info_t const **)&node->parent->value;
       dcc_tydecl_info_t **dd = (dcc_tydecl_info_t **)&node->terms[0].production->value;
       dcc_tydecl_info_t **nt = (dcc_tydecl_info_t **)&node->value;
       ),

   ProbeActions, (
       node->value = dcc_tydecl_create()->pobj;

       // need to propagate to all descendant declarators.
       nt[0]->misc = pt[0]->misc;
       nt[0]->member_names = (s2dict_t *)s2obj_retain(pt[0]->member_names->pobj);

       // 'capture' of specifier information.
       nt_SpecifiersCapture(pt);
       OpTerm(0);

       // 'bubble' of declarand information.
       nt_DeclarandBubble(dd);
       ctx->abi_oracle->aggregate_type_mapreduce(NULL, NULL, *nt);
       ),

   Exhalation, (),
    )

X( array_declarator_classic,

   VarDecls, (
       dcc_tydecl_info_t const **pt = (dcc_tydecl_info_t const **)&node->parent->value;
       dcc_tydecl_info_t **dd = (dcc_tydecl_info_t **)&node->terms[0].production->value;
       dcc_tydecl_info_t **nt = (dcc_tydecl_info_t **)&node->value;
       mInstr_t **cntexpr = node->terms[3].production ? (mInstr_t **)&node->terms[3].production->value : NULL;
       ),

   ProbeActions, (
       node->value = dcc_tydecl_create()->pobj;

       // need to propagate to all descendant declarators.
       nt[0]->misc = pt[0]->misc;
       nt[0]->member_names = (s2dict_t *)s2obj_retain(pt[0]->member_names->pobj);

       if( node->terms[3].production )
       {
           OpTerm(3);
           if( !cntexpr || !*cntexpr || cntexpr[0]->base.type != S2_OBJ_TYPE_MINI_INSTR )
           {
               ccDiagnose(elog_fatal, "This is an compiler-internal constraint violation, "
                          "user have no fix for it. This occurred in \"%s\" at %d.\n", __FILE__, __LINE__);
               abort();
           }

           if( !cntexpr[0]->compconst )
           {
               ccDiagnoseError(ctx->ctx_tu, "The count expression for the array declarator is not a constant expression.", spelling_and_site(node->terms[1].terminal));
           }
           else
           {
               if( *(int64_t *)s2data_weakmap((s2data_t *)cntexpr[0]->payload) <= 0 )
               {
                   ccDiagnoseError(ctx->ctx_tu, "The count expression for the array declarator must not overflow.", spelling_and_site(node->terms[1].terminal));
                   // TODO: Flexible Array Member.
               }
               else
               {
                   // 'capture' of specifier information.
                   nt_SpecifiersCapture(pt);

                   // 2026-11-02:
                   // Now this is the size of the declarand (or of the declarator if it's an intermediate one).
                   // The element size can be found in the parent node's `size_ofbase` field.
                   nt[0]->size_ofbase *= *(int64_t *)s2data_weakmap((s2data_t *)cntexpr[0]->payload);

                   // 2026-11-02:
                   // Another reason to not store array size in the identifier is
                   // to be consistent with `array-abstract-declarator`, where
                   // the `direct-abstract-declarator` may be absent.
                   OpTerm(0);

                   // 'bubble' of declarand information.
                   nt_DeclarandBubble(dd);
               }
           }
       }
       else
       {
           nt[0]->size = 0;
           nt[0]->align = nt[0]->align_ofbase;
           nt[0]->is_complete = false;
       }
       ctx->abi_oracle->aggregate_type_mapreduce(NULL, NULL, *nt);
       ),

   Exhalation, (),
    )

X( pointer_base,

   VarDecls, (
       dcc_tydecl_info_t const **pt = (dcc_tydecl_info_t const **)&node->parent->value;
       dcc_tydecl_info_t **nt = (dcc_tydecl_info_t **)&node->value;
       ),

   ProbeActions, (
       TODO( 2026-11-02 );
       node->value = dcc_tydecl_create()->pobj;

       // need to propagate to all descendant declarators.
       nt[0]->misc = pt[0]->misc;

       // 'capture' of specifier information.
       nt_SpecifiersCapture(pt);

       // Attribtes,
       OpTerm(1);

       // Qualifiers.
       OpTerm(2);

       nt[0]->type = mPointer;
       nt[0]->size = ctx->abi_oracle->types_descs[mPointer]->size;
       nt[0]->align = ctx->abi_oracle->types_descs[mPointer]->align;
       nt[0]->is_complete = true;
       ctx->abi_oracle->aggregate_type_mapreduce(NULL, NULL, *nt);
       ),

   Exhalation, (),
    )

X( pointer_genrule,

   VarDecls, (
       dcc_tydecl_info_t const **pt = (dcc_tydecl_info_t const **)&node->parent->value;
       dcc_tydecl_info_t **nt = (dcc_tydecl_info_t **)&node->value;
       ),

   ProbeActions, (
       TODO( 2026-11-02 );
       node->value = dcc_tydecl_create()->pobj;

       // need to propagate to all descendant declarators.
       nt[0]->misc = pt[0]->misc;

       // 'capture' of specifier information.
       nt_SpecifiersCapture(pt);

       // Nested indirects.
       OpTerm(3);

       // Attribtes,
       OpTerm(1);

       // Qualifiers.
       OpTerm(2);

       nt[0]->type = mPointer;
       nt[0]->size = ctx->abi_oracle->types_descs[mPointer]->size;
       nt[0]->align = ctx->abi_oracle->types_descs[mPointer]->align;
       nt[0]->is_complete = true;
       ctx->abi_oracle->aggregate_type_mapreduce(NULL, NULL, *nt);
       ),

   Exhalation, (),
    )

/* Local Variables: */
/* c-macro-names-with-semicolon: ("X") */
/* End: */
