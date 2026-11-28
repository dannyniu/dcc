/* DannyNiu/NJF, 2026-10-05. Public Domain. */

#include "c-semantics.errchk.bits.h"

// 2026-10-17: Attributes are evaluated - on-demand, afterwards.

X( aggr_decl,

   VarDecls, (
       // `node->value` is NULL by virtual of being SafeTypes2-allocated.

       // Tag name present, declare it in the current scope.
       s2data_t *nsid = s2data_create(0);
       s2data_t *t;

       int subret;
       s2ref_t *ent;
       dcc_vardecl_info_t *di;
       ),

   ProbeActions, (
       t = node->terms[0].production->terms[0].terminal->str;
       s2data_puts(nsid, s2data_weakmap(t), s2data_len(t));
       s2data_putc(nsid, ' ');

       assert( node->terms[2].production );
       t = node->terms[2].production->terms[0].terminal->str;
       s2data_puts(nsid, s2data_weakmap(t), s2data_len(t));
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
       siphash_t hctx;
       register s2data_t *t;
       ),

   ProbeActions, (
       node->value = dcc_tydecl_create()->pobj;

       // this need to propagate to all members.
       aggrinfo[0]->misc = c_grammar_rules[
           node->terms[0].production->semantic_rule
           ] == aggrkind_struct ? 1 : 2;

       // 2026-11-27: now to be handled by the first branch term.
       //- aggrinfo[0]->member_names = s2dict_create();
       //- aggrinfo[0]->info_anchor = *aggrinfo;

       // accumulate information from members list.
       OpTerm(4);

       // Place important metadata from members onto the specifier.
       aggrinfo[0]->species = 2;
       aggrinfo[0]->flagset |= TYPE_SPEC_UDEF;

       // The final caclulation that applies to both structs and unions.
       aggrinfo[0]->size = aggrinfo[0]->size + aggrinfo[0]->align - 1;
       aggrinfo[0]->size -= aggrinfo[0]->size % aggrinfo[0]->align;
       aggrinfo[0]->is_complete = true;

       // Type fingerprint for the aggregate -
       // as a whole, including the tag name if present.
       SipHash_o128_Init(&hctx, s2dict_siphash_key, 16);
       t = node->terms[0].production->terms[0].terminal->str;
       SipHash_c2_Update(&hctx, s2data_weakmap(t), s2data_len(t));
       SipHash_c2_Update(&hctx, " ", 1);
       if( node->terms[2].production )
       {
           t = node->terms[2].production->terms[0].terminal->str;
           SipHash_c2_Update(&hctx, s2data_weakmap(t), s2data_len(t));
       }
       else
       {
           // Each anonymously defined aggregate is distinct from all others.
           SipHash_c2_Update(&hctx, &node, sizeof(lalr_prod_t **));
       }
       SipHash_c2_Update(&hctx, &aggrinfo[0]->type_fingerprint, sizeof(cookie_t));
       SipHash_c2d4o128_Final(&hctx, &aggrinfo[0]->type_fingerprint, sizeof(cookie_t));

       if( node->terms[2].production )
       {
           // Tag name present, declare it in the current scope.
           s2data_t *nsid = s2data_create(0);

           int subret;
           s2ref_t *ent;
           dcc_vardecl_info_t *di;

           t = node->terms[0].production->terms[0].terminal->str;
           s2data_puts(nsid, s2data_weakmap(t), s2data_len(t));
           s2data_putc(nsid, ' ');

           t = node->terms[2].production->terms[0].terminal->str;
           s2data_puts(nsid, s2data_weakmap(t), s2data_len(t));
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
               else if( memcmp(&((dcc_tydecl_info_t *)di->declspecs->value)->type_fingerprint,
                               &aggrinfo[0]->type_fingerprint, sizeof(cookie_t)) != 0 )
               {
                   ccDiagnoseError(ctx->ctx_tu, "Body redefinition of an aggregate.", spelling_and_site(node->terms[2].production->terms[0].terminal));
                   ccDiagnose(elog_note, "The previous one" spelling_and_site(di->ident));
               }
           }
           s2obj_release(nsid->pobj);
       }

       ),

   Exhalation, (),
    )

X( member_decl_list_genrule,

   VarDecls, (
       dcc_tydecl_info_t **pt = (dcc_tydecl_info_t **)&node->parent->value;
       dcc_tydecl_info_t **nt = (dcc_tydecl_info_t **)&node->value;
       ),

// 2026-10-24:
// Because the node `pt` that's relatively parent to the current node is never modified,
// the current node `nt` can be safely repurposed as its direct children's parent node,
// all before its information is complete.

   ProbeActions, (
       node->value = dcc_tydecl_create()->pobj;

       // this need to propagate to all members.
       nt[0]->misc = pt[0]->misc;
       nt[0]->info_anchor = pt[0]->info_anchor;
       if( !nt[0]->info_anchor )
       {
           nt[0]->info_anchor = *pt;
           pt[0]->member_names = s2dict_create();
           pt[0]->is_info_anchor_owned = true;
       }

       OpTerm(0);
       OpTerm(1);
       ),

   Exhalation, (),
    )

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

X( member_decl_member_decl,
   VarDecls, (
       dcc_tydecl_info_t const **specs = (dcc_tydecl_info_t const **)&node->terms[1].production->value;
       dcc_tydecl_info_t **pt = (dcc_tydecl_info_t **)&node->parent->value;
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
           cookie_t tweak;
           node->value = dcc_tydecl_create()->pobj;

           // this need to propagate to all members.
           nt[0]->misc = pt[0]->misc;
           nt[0]->info_anchor = pt[0]->info_anchor;
           if( !nt[0]->info_anchor )
           {
               nt[0]->info_anchor = *pt;
               pt[0]->member_names = s2dict_create();
               pt[0]->is_info_anchor_owned = true;
           }

           // the type-spec.
           //
           // 2026-10-24:
           // For declarators to evaluate specifiers into 'declarands',.
           nt_CopySpecifiers(specs);

           if( !node->terms[2].production )
           {
               // anonymous member.

               s2iter_t *mictx = s2obj_iter_create(nt[0]->info_anchor->member_names->pobj);
               int ix;

               for(ix = mictx->next(mictx); ix > 0; ix = mictx->next(mictx))
               {
                   s2data_t *mik = mictx->key;
                   lalr_prod_t *tmp;
                   s2ref_t *ref;
                   int subret = s2dict_get_T(s2ref_t)(nt[0]->info_anchor->member_names, mik, &ref);

                   assert( subret != s2_access_error );
                   if( subret == s2_access_success )
                   {
                       tmp = s2ref_unwrap(ref);
                       assert( tmp );
                       ccDiagnoseError(ctx->ctx_tu, "Duplicate member in aggregate.",spelling_and_site(node->terms[3].terminal));
                       ccDiagnose(elog_note, "The previous one" spelling_and_site(tmp->terms[0].production->terms[0].terminal));
                   }
                   else
                   {
                       assert( subret == s2_access_nullval );

                       // `node` is weakref-wrapped to break reference cycle.
                       s2dict_set(nt[0]->info_anchor->member_names, mik, s2ref_create_weakref(node)->pobj, s2_setter_gave);
                   }
               }

               nt[0]->size = nt[0]->size_ofbase;
               nt[0]->align = nt[0]->align_ofbase;

               TydeclMemberOffsetAdvance(nt[0]->info_anchor, *nt);

               memset(&tweak, 0, sizeof tweak);
               *(uint64_t *)&tweak = nt[0]->baseaddr;
               tweak.cookie_type = cookie_type_memberid;
               nt[0]->type_fingerprint = RiceFry_Enciph(
                   nt[0]->type_fingerprint, tweak);

               nt[0]->info_anchor->type_fingerprint = CookieXor(
                   nt[0]->info_anchor->type_fingerprint,
                   nt[0]->type_fingerprint);
               ctx->abi_oracle->aggregate_type_mapreduce(
                   nt[0]->misc, nt[0]->info_anchor, nt[0]);
           }
           else
           {
               // there can be one or more named members, descend.
               OpTerm(2);
           }

           // 2026-10-24:
           // By now, `nt` is supposed to be 'complete'.
       }
       ),

   Exhalation, (),
    )

X( stor_cls_spec_auto,
   VarDecls, ( (void)ctx; (void)node; ),
   ProbeActions, (),
   Exhalation, (),
    )

X( stor_cls_spec_constexpr,
   VarDecls, ( (void)ctx; (void)node; ),
   ProbeActions, (),
   Exhalation, (),
    )

X( stor_cls_spec_extern,
   VarDecls, ( (void)ctx; (void)node; ),
   ProbeActions, (),
   Exhalation, (),
    )

X( stor_cls_spec_register,
   VarDecls, ( (void)ctx; (void)node; ),
   ProbeActions, (),
   Exhalation, (),
    )

X( stor_cls_spec_static,
   VarDecls, ( (void)ctx; (void)node; ),
   ProbeActions, (),
   Exhalation, (),
    )

X( stor_cls_spec_thrd_local,
   VarDecls, ( (void)ctx; (void)node; ),
   ProbeActions, (),
   Exhalation, (),
    )

X( stor_cls_spec_typedef,
   VarDecls, ( (void)ctx; (void)node; ),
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
   VarDecls, (),
   ProbeActions, ( SetFlagsetBitsFromKeywords(node, TYPE_SPEC_LONG, ctx); ),
   Exhalation, (),
    )

X( typequal_const,
   VarDecls, (),
   ProbeActions, ( SetQualBitsFromKeywords(node, TYPE_QUAL_CONST, ctx); ),
   Exhalation, (),
    )

X( typequal_volatile,
   VarDecls, (),
   ProbeActions, ( SetQualBitsFromKeywords(node, TYPE_QUAL_VOLATILE, ctx); ),
   Exhalation, (),
    )

X( typequal_restrict,
   VarDecls, (),
   ProbeActions, ( SetQualBitsFromKeywords(node, TYPE_QUAL_RESTRICT, ctx); ),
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
       res = ResolveTypedefName(node, NULL, ctx);
       if( res ) *nt = (dcc_tydecl_info_t *)s2obj_retain(res->value);
       // 2026-11-25 TODO:
       // Copy it over to here, and add the `TYPE_SPEC_UDEF` flag.
       // The standard semantics don't allow deriving from `typedef` names.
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
       dcc_tydecl_info_t **nt = (dcc_tydecl_info_t **)&node->value;
       ),

   ProbeActions, (
       node->value = dcc_tydecl_create()->pobj;

       // need to propagate to all members.
       nt[0]->misc = pt[0]->misc;
       nt[0]->info_anchor = pt[0]->info_anchor;

       nt_SpecifiersCapture(pt);

       OpTerm(0); OpTerm(2);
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
       nt[0]->info_anchor = pt[0]->info_anchor;

       // 'capture' of specifier information.
       nt_SpecifiersCapture(pt);

       // This declarator is a pointer
       OpTerm(0);

       // evaluating the `direct-declarator` (`terms[1]`) term.
       nt_CopySpecifiers(dp);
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

       if( pt[0]->misc != 3 || // not param-list.
           Descend1AdjacentSemanticallySignificantDeclarator(
               node->terms[1].production
               ) != NULL ) // there are nested semantically-significant declarator(s).
       {
           // for the clause's condition, the identifier is significant.
           nt[0]->type_fingerprint = RiceFry_Enciph(
               dp[0]->type_fingerprint, dd[0]->type_fingerprint);
       }
       else
       {
           // otherwise, the identifier isn't significant,
           nt[0]->type_fingerprint = dp[0]->type_fingerprint;
       }
       ),

   Exhalation, (),
    )

X( abstract_declarator_direct,

   VarDecls, (
       dcc_tydecl_info_t const **pt = (dcc_tydecl_info_t const **)&node->parent->value;
       dcc_tydecl_info_t **dp =  (dcc_tydecl_info_t **)(node->terms[0].production ? &node->terms[0].production->value : NULL);
       dcc_tydecl_info_t **dd = (dcc_tydecl_info_t **)&node->terms[1].production->value;
       dcc_tydecl_info_t **nt = (dcc_tydecl_info_t **)&node->value;
       ),

   ProbeActions, (
       node->value = dcc_tydecl_create()->pobj;

       // need to propagate to all descendant declarators.
       nt[0]->misc = pt[0]->misc;
       nt[0]->info_anchor = pt[0]->info_anchor;

       // 'capture' of specifier information.
       nt_SpecifiersCapture(pt);

       if( dp )
       {
           // This declarator is a pointer
           OpTerm(0);

           // preamble to evaluating the `direct-abstract-declarator` (`terms[1]`) term.
           nt_CopySpecifiers(dp);
       }
       // the `direct-abstract-declarator` term.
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
       nt[0]->info_anchor = pt[0]->info_anchor;

       // 'capture' of specifier information.
       nt_SpecifiersCapture(pt);

       if( nt[0]->info_anchor && nt[0]->info_anchor->member_names )
       {
           lex_token_t *nam;
           lalr_prod_t *tmp;
           s2ref_t *ref;
           int subret;
           nam = node->terms[0].production->terms[0].terminal;
           subret = s2dict_get_T(s2ref_t)(nt[0]->info_anchor->member_names, nam->str, &ref);
           assert( subret != s2_access_error );
           if( subret == s2_access_success )
           {
               tmp = s2ref_unwrap(ref);
               assert( tmp );
               ccDiagnoseError(ctx->ctx_tu, "Duplicate member in aggregate.", spelling_and_site(nam));
               ccDiagnose(elog_note, "The previous one" spelling_and_site(tmp->terms[0].production->terms[0].terminal));
           }
           else
           {
               assert( subret == s2_access_nullval );

               // `node` is weakref-wrapped to break reference cycle.
               s2dict_set(nt[0]->info_anchor->member_names, nam->str, s2ref_create_weakref(node)->pobj, s2_setter_gave);
           }
       }

       // 'bubble' of declarand information - in this case, it's a *reflect*.
       nt[0]->size = nt[0]->size_ofbase;
       nt[0]->align = nt[0]->align_ofbase;

       if( nt[0]->info_anchor )
           TydeclMemberOffsetAdvance(nt[0]->info_anchor, *nt);

       if( pt[0]->misc != 3 ) // not param-list.
       {
           // for the clause's condition, the identifier is significant.

           siphash_t hctx;
           register s2data_t *t;

           SipHash_o128_Init(&hctx, s2dict_siphash_key, 16);
           t = node->terms[0].production->terms[0].terminal->str;
           SipHash_c2_Update(&hctx, &pt[0]->type_fingerprint, sizeof(cookie_t));
           SipHash_c2_Update(&hctx, s2data_weakmap(t), s2data_len(t));
           SipHash_c2d4o128_Final(&hctx, &nt[0]->type_fingerprint, sizeof(cookie_t));
       }
       else
       {
           // otherwise, the identifier isn't significant,
           // reflect the parent's type-fingerprint.
           nt[0]->type_fingerprint = pt[0]->type_fingerprint;
       }

       if( nt[0]->info_anchor )
       {
           nt[0]->info_anchor->type_fingerprint = CookieXor(
               nt[0]->info_anchor->type_fingerprint,
               nt[0]->type_fingerprint);
           ctx->abi_oracle->aggregate_type_mapreduce(
               nt[0]->misc, nt[0]->info_anchor, nt[0]);
       }
       ),

   Exhalation, (),
    )

X( direct_declarator_paren,

   VarDecls, (
       int wants_next;

       if( *operand_index == -1 )
           wants_next = ParenDeclaratorUngoliant(node, ctx, 0, 1);

       else if( *operand_index == 1 )
           wants_next = ParenDeclaratorUngoliant(node, ctx, 1, 1);

       else { assert( 0 ); wants_next = -1; }
       *operand_index = -2;
       ),

   ProbeActions, (
       if( wants_next == 1 ) { OpTerm(1); }
       else
           // NOP.
           ;
       ),

   Exhalation, (),
    )

X( direct_declarator_array,

   VarDecls, (
       int wants_next;

       if( *operand_index == -1 )
           wants_next = ParenDeclaratorUngoliant(node, ctx, 0, 0);

       else if( *operand_index == 0 )
           wants_next = ParenDeclaratorUngoliant(node, ctx, 1, 0);

       else { assert( 0 ); wants_next = -1; }
       *operand_index = -2;
       ),

   ProbeActions, (
       if( wants_next == 1 ) { OpTerm(0); }
       else
           // NOP.
           ;
       ),

   Exhalation, (),
    )

X( direct_declarator_func,

   VarDecls, (
       int wants_next;

       if( *operand_index == -1 )
           wants_next = ParenDeclaratorUngoliant(node, ctx, 0, 0);

       else if( *operand_index == 0 )
           wants_next = ParenDeclaratorUngoliant(node, ctx, 1, 0);

       else { assert( 0 ); wants_next = -1; }
       *operand_index = -2;
       ),

   ProbeActions, (
       if( wants_next == 1 ) { OpTerm(0); }
       else
           // NOP.
           ;
       ),

   Exhalation, (),
    )

X( direct_abstract_declarator_paren,

   VarDecls, (
       int wants_next;

       if( *operand_index == -1 )
           wants_next = ParenDeclaratorUngoliant(node, ctx, 0, 1);

       else if( *operand_index == 1 )
           wants_next = ParenDeclaratorUngoliant(node, ctx, 1, 1);

       else { assert( 0 ); wants_next = -1; }
       *operand_index = -2;
       ),

   ProbeActions, (
       if( wants_next == 1 ) { OpTerm(1); }
       else
           // NOP.
           ;
       ),

   Exhalation, (),
    )

X( direct_abstract_declarator_array,

   VarDecls, (
       int wants_next;

       if( *operand_index == -1 )
           wants_next = ParenDeclaratorUngoliant(node, ctx, 0, 0);

       else if( *operand_index == 0 )
           wants_next = ParenDeclaratorUngoliant(node, ctx, 1, 0);

       else { assert( 0 ); wants_next = -1; }
       *operand_index = -2;
       ),

   ProbeActions, (
       if( wants_next == 1 ) { OpTerm(0); }
       else
           // NOP.
           ;
       ),

   Exhalation, (),
    )

X( direct_abstract_declarator_func,

   VarDecls, (
       int wants_next;

       if( *operand_index == -1 )
           wants_next = ParenDeclaratorUngoliant(node, ctx, 0, 0);

       else if( *operand_index == 0 )
           wants_next = ParenDeclaratorUngoliant(node, ctx, 1, 0);

       else { assert( 0 ); wants_next = -1; }
       *operand_index = -2;
       ),

   ProbeActions, (
       if( wants_next == 1 ) { OpTerm(0); }
       else
           // NOP.
           ;
       ),

   Exhalation, (),
    )

X( array_declarator_classic,

   VarDecls, (
       int wants_next;

       if( *operand_index == 3 ) // The terms count expression is done evaluating.
           wants_next = ArrayDeclaratorUngoliant(node, ctx, 1, 3, 2);

       else if( *operand_index == 0 ) // The direct declarator is done evaluating.
           wants_next = ArrayDeclaratorUngoliant(node, ctx, 2, 3, 2);

       else if( *operand_index == -1 ) // ought to be at the start state.
           wants_next = ArrayDeclaratorUngoliant(node, ctx, 0, 3, 2);

       else if( *operand_index == 2 ) // The qualifiers are evaluated.
           wants_next = ArrayDeclaratorUngoliant(node, ctx, 4, 3, 2);

       else { assert( 0 ); wants_next = -1; }
       *operand_index = -2; // Prevent jumping to after `OpTerm` labels, which would happen by default.
       ),

   ProbeActions, (
       if( wants_next == 1 ) { OpTerm(3); }
       else if( wants_next == 2 ) { OpTerm(0); }
       else if( wants_next == 4 ) { OpTerm(2); }
       else
           // NOP.
           ;
       ),

   Exhalation, (),
    )

X( array_declarator_static,

   VarDecls, (
       int wants_next;

       if( *operand_index == 4 ) // The terms count expression is done evaluating.
           wants_next = ArrayDeclaratorUngoliant(node, ctx, 1, 4, 3);

       else if( *operand_index == 0 ) // The direct declarator is done evaluating.
           wants_next = ArrayDeclaratorUngoliant(node, ctx, 2, 4, 3);

       else if( *operand_index == -1 ) // ought to be at the start state.
           wants_next = ArrayDeclaratorUngoliant(node, ctx, 0, 4, 3);

       else if( *operand_index == 3 ) // The qualifiers are evaluated.
           wants_next = ArrayDeclaratorUngoliant(node, ctx, 4, 4, 3);

       else { assert( 0 ); wants_next = -1; }
       *operand_index = -2; // Prevent jumping to after `OpTerm` labels, which would happen by default.
       ),

   ProbeActions, (
       if( wants_next == 1 ) { OpTerm(4); }
       else if( wants_next == 2 ) { OpTerm(0); }
       else if( wants_next == 4 ) { OpTerm(3); }
       else
           // NOP.
           ;
       ),

   Exhalation, (),
    )

X( array_declarator_qual,

   VarDecls, (
       int wants_next;

       if( *operand_index == 4 ) // The terms count expression is done evaluating.
           wants_next = ArrayDeclaratorUngoliant(node, ctx, 1, 4, 2);

       else if( *operand_index == 0 ) // The direct declarator is done evaluating.
           wants_next = ArrayDeclaratorUngoliant(node, ctx, 2, 4, 2);

       else if( *operand_index == -1 ) // ought to be at the start state.
           wants_next = ArrayDeclaratorUngoliant(node, ctx, 0, 4, 2);

       else if( *operand_index == 2 ) // The qualifiers are evaluated.
           wants_next = ArrayDeclaratorUngoliant(node, ctx, 4, 4, 2);

       else { assert( 0 ); wants_next = -1; }
       *operand_index = -2; // Prevent jumping to after `OpTerm` labels, which would happen by default.
       ),

   ProbeActions, (
       if( wants_next == 1 ) { OpTerm(4); }
       else if( wants_next == 2 ) { OpTerm(0); }
       else if( wants_next == 4 ) { OpTerm(2); }
       else
           // NOP.
           ;
       ),

   Exhalation, (),
    )

X( array_abstract_declarator_classic,

   VarDecls, (
       int wants_next;

       if( *operand_index == 3 ) // The terms count expression is done evaluating.
           wants_next = ArrayDeclaratorUngoliant(node, ctx, 1, 3, 2);

       else if( *operand_index == 0 ) // The direct declarator is done evaluating.
           wants_next = ArrayDeclaratorUngoliant(node, ctx, 2, 3, 2);

       else if( *operand_index == -1 ) // ought to be at the start state.
           wants_next = ArrayDeclaratorUngoliant(node, ctx, 0, 3, 2);

       else if( *operand_index == 2 ) // The qualifiers are evaluated.
           wants_next = ArrayDeclaratorUngoliant(node, ctx, 4, 3, 2);

       else { assert( 0 ); wants_next = -1; }
       *operand_index = -2; // Prevent jumping to after `OpTerm` labels, which would happen by default.
       ),

   ProbeActions, (
       if( wants_next == 1 ) { OpTerm(3); }
       else if( wants_next == 2 ) { OpTerm(0); }
       else if( wants_next == 4 ) { OpTerm(2); }
       else
           // NOP.
           ;
       ),

   Exhalation, (),
    )

X( array_abstract_declarator_static,

   VarDecls, (
       int wants_next;

       if( *operand_index == 4 ) // The terms count expression is done evaluating.
           wants_next = ArrayDeclaratorUngoliant(node, ctx, 1, 4, 3);

       else if( *operand_index == 0 ) // The direct declarator is done evaluating.
           wants_next = ArrayDeclaratorUngoliant(node, ctx, 2, 4, 3);

       else if( *operand_index == -1 ) // ought to be at the start state.
           wants_next = ArrayDeclaratorUngoliant(node, ctx, 0, 4, 3);

       else if( *operand_index == 3 ) // The qualifiers are evaluated.
           wants_next = ArrayDeclaratorUngoliant(node, ctx, 4, 4, 3);

       else { assert( 0 ); wants_next = -1; }
       *operand_index = -2; // Prevent jumping to after `OpTerm` labels, which would happen by default.
       ),

   ProbeActions, (
       if( wants_next == 1 ) { OpTerm(4); }
       else if( wants_next == 2 ) { OpTerm(0); }
       else if( wants_next == 4 ) { OpTerm(3); }
       else
           // NOP.
           ;
       ),

   Exhalation, (),
    )

X( array_abstract_declarator_qual,

   VarDecls, (
       int wants_next;

       if( *operand_index == 4 ) // The terms count expression is done evaluating.
           wants_next = ArrayDeclaratorUngoliant(node, ctx, 1, 4, 2);

       else if( *operand_index == 0 ) // The direct declarator is done evaluating.
           wants_next = ArrayDeclaratorUngoliant(node, ctx, 2, 4, 2);

       else if( *operand_index == -1 ) // ought to be at the start state.
           wants_next = ArrayDeclaratorUngoliant(node, ctx, 0, 4, 2);

       else if( *operand_index == 2 ) // The qualifiers are evaluated.
           wants_next = ArrayDeclaratorUngoliant(node, ctx, 4, 4, 2);

       else { assert( 0 ); wants_next = -1; }
       *operand_index = -2; // Prevent jumping to after `OpTerm` labels, which would happen by default.
       ),

   ProbeActions, (
       if( wants_next == 1 ) { OpTerm(4); }
       else if( wants_next == 2 ) { OpTerm(0); }
       else if( wants_next == 4 ) { OpTerm(2); }
       else
           // NOP.
           ;
       ),

   Exhalation, (),
    )

X( function_declarator_funcdecl,

   VarDecls, (
       dcc_tydecl_info_t const **pt = (dcc_tydecl_info_t const **)&node->parent->value;
       dcc_tydecl_info_t **dd = (dcc_tydecl_info_t **)&node->terms[0].production->value;
       dcc_tydecl_info_t **nt = (dcc_tydecl_info_t **)&node->value;
       ),

   ProbeActions, (
       node->value = dcc_tydecl_create()->pobj;

       nt[0]->misc = 3; // param-list.
       nt[0]->info_anchor = *nt;
       if( node->terms[2].production ) { OpTerm(2); }

       // need to propagate to all descendant declarators.
       nt[0]->misc = pt[0]->misc;
       nt[0]->info_anchor = pt[0]->info_anchor;

       // 2026-11-22:
       // Unlike arrays and pointers, functions are not objects (per standard terminology),
       // as a result, when evaluating its declarators, the specifiers aren't to be captured,
       // as they pertain to the return type of the function, not the type of the function itself.
       //- nt_SpecifiersCapture(pt);

       OpTerm(0);

       // 'bubble' of declarand information.
       nt_DeclarandBubble(dd);
       ),

   Exhalation, (),
    )

X( function_abstract_declarator_funcdecl,

   VarDecls, (
       dcc_tydecl_info_t const **pt = (dcc_tydecl_info_t const **)&node->parent->value;
       dcc_tydecl_info_t **dd = (dcc_tydecl_info_t **)(
           node->terms[0].production ?
           &node->terms[0].production->value : NULL);
       dcc_tydecl_info_t **nt = (dcc_tydecl_info_t **)&node->value;
       ),

   ProbeActions, (
       node->value = dcc_tydecl_create()->pobj;

       nt[0]->misc = 3; // param-list.
       nt[0]->info_anchor = *nt;
       if( node->terms[2].production ) { OpTerm(2); }

       // need to propagate to all descendant declarators.
       nt[0]->misc = pt[0]->misc;
       nt[0]->info_anchor = pt[0]->info_anchor;

       // 2026-11-22:
       // Unlike arrays and pointers, functions are not objects (per standard terminology),
       // as a result, when evaluating its declarators, the specifiers aren't to be captured,
       // as they pertain to the return type of the function, not the type of the function itself.
       //- nt_SpecifiersCapture(pt);

       if( dd )
       {
           OpTerm(0);

           // 'bubble' of declarand information.
           nt_DeclarandBubble(dd);
       }
       else
           // NOP.
           ;
       ),

   Exhalation, (),
    )


X( pointer_base,

   VarDecls, (
       dcc_tydecl_info_t const **pt = (dcc_tydecl_info_t const **)&node->parent->value;
       dcc_tydecl_info_t **nt = (dcc_tydecl_info_t **)&node->value;

       short *cblk = *nt ? (short *)&nt[0]->type_fingerprint : NULL;
       ),

   ProbeActions, (
       node->value = dcc_tydecl_create()->pobj;

       // need to propagate to all descendant declarators.
       nt[0]->misc = pt[0]->misc;
       nt[0]->info_anchor = *nt;

       // 'capture' of specifier information.
       nt_SpecifiersCapture(pt);

       if( node->terms[1].production )
       {
           // Attribtes,
           OpTerm(1);
       }

       if( node->terms[2].production )
       {
           // Qualifiers.
           OpTerm(2);
           nt[0]->qbits = ((dcc_tydecl_info_t *)node->terms[2].production->value)->qbits;
       }

       nt[0]->type = mPointer;
       nt[0]->size = ctx->abi_oracle->types_descs[mPointer]->size;
       nt[0]->align = ctx->abi_oracle->types_descs[mPointer]->align;
       nt[0]->is_complete = true;

       cblk = (void *)&nt[0]->type_fingerprint;
       memset(cblk, 0, sizeof(cookie_t));
       cblk[0] = nt[0]->type;
       cblk[1] = nt[0]->qbits;
       nt[0]->type_fingerprint.cookie_type = cookie_type_tydecl_tweak;

       nt[0]->type_fingerprint = RiceFry_Enciph(
           pt[0]->type_fingerprint, nt[0]->type_fingerprint);
       ),

   Exhalation, (),
    )

X( pointer_genrule,

   VarDecls, (
       dcc_tydecl_info_t const **pt = (dcc_tydecl_info_t const **)&node->parent->value;
       dcc_tydecl_info_t **nt = (dcc_tydecl_info_t **)&node->value;
       dcc_tydecl_info_t **dd = (dcc_tydecl_info_t **)&node->terms[3].production->value;

       short *cblk = *nt ? (short *)&nt[0]->type_fingerprint : NULL;
       ),

   ProbeActions, (
       node->value = dcc_tydecl_create()->pobj;

       // need to propagate to all descendant declarators.
       nt[0]->misc = pt[0]->misc;

       // 'capture' of specifier information.
       nt_SpecifiersCapture(pt);

       if( node->terms[1].production )
       {
           // Attribtes,
           OpTerm(1);
       }

       if( node->terms[2].production )
       {
           // Qualifiers.
           OpTerm(2);
           nt[0]->qbits = ((dcc_tydecl_info_t *)node->terms[2].production->value)->qbits;
       }

       nt[0]->type = mPointer;
       nt[0]->size = ctx->abi_oracle->types_descs[mPointer]->size;
       nt[0]->align = ctx->abi_oracle->types_descs[mPointer]->align;
       nt[0]->is_complete = true;

       cblk = (void *)&nt[0]->type_fingerprint;
       memset(cblk, 0, sizeof(cookie_t));
       cblk[0] = nt[0]->type;
       cblk[1] = nt[0]->qbits;
       nt[0]->type_fingerprint.cookie_type = cookie_type_tydecl_tweak;

       nt[0]->type_fingerprint = RiceFry_Enciph(
           pt[0]->type_fingerprint, nt[0]->type_fingerprint);

       // Nested indirects.
       OpTerm(3);

       if( c_grammar_rules[
               node->terms[3].production->semantic_rule
               ] == pointer_base )
       {
           nt[0]->info_anchor = *dd;
       }
       else
       {
           assert( c_grammar_rules[
                       node->terms[3].production->semantic_rule
                       ] == pointer_genrule );
           nt[0]->info_anchor = dd[0]->info_anchor;
       }
       ),

   Exhalation, (),
    )

// 2026-11-24 TODO: func-compat cookie cksum.

X( param_type_list_classic,

   VarDecls, (
       dcc_tydecl_info_t const **pt = (dcc_tydecl_info_t const **)&node->parent->value;
       dcc_tydecl_info_t **nt = (dcc_tydecl_info_t **)&node->value;
       ),

   ProbeActions, (
       node->value = dcc_tydecl_create()->pobj;

       // need to propagate to all descendant declarators.
       nt[0]->misc = pt[0]->misc;
       nt[0]->info_anchor = pt[0]->info_anchor;

       OpTerm(0);
       ),

   Exhalation, (),
    )

X( param_type_list_variadic,

   VarDecls, (
       dcc_tydecl_info_t const **pt = (dcc_tydecl_info_t const **)&node->parent->value;
       dcc_tydecl_info_t **nt = (dcc_tydecl_info_t **)&node->value;
       ),

   ProbeActions, (
       node->value = dcc_tydecl_create()->pobj;

       // need to propagate to all descendant declarators.
       nt[0]->misc = pt[0]->misc;
       nt[0]->info_anchor = pt[0]->info_anchor;

       OpTerm(0);
       ),

   Exhalation, (),
    )

X( param_list_genrule,

   VarDecls, (
       dcc_tydecl_info_t const **pt = (dcc_tydecl_info_t const **)&node->parent->value;
       dcc_tydecl_info_t **nt = (dcc_tydecl_info_t **)&node->value;
       ),

   ProbeActions, (
       node->value = dcc_tydecl_create()->pobj;

       // need to propagate to all descendant declarators.
       nt[0]->misc = pt[0]->misc;
       nt[0]->info_anchor = pt[0]->info_anchor;

       OpTerm(0);
       OpTerm(2);
       ),

   Exhalation, (),
    )

X( param_decl_named,

   VarDecls, (
       dcc_tydecl_info_t const **specs = (dcc_tydecl_info_t const **)&node->terms[1].production->value;
       dcc_tydecl_info_t const **pt = (dcc_tydecl_info_t const **)&node->parent->value;
       dcc_tydecl_info_t **nt = (dcc_tydecl_info_t **)&node->value;
       (void)ctx;
       ),

   ProbeActions, (
       node->value = dcc_tydecl_create()->pobj;

       // need to propagate to all descendant declarators.
       nt[0]->misc = pt[0]->misc;
       nt[0]->info_anchor = pt[0]->info_anchor;

       OpTerm(1);
       nt_CopySpecifiers(specs);

       OpTerm(2);
       ),

   Exhalation, (),
    )

X( param_decl_anon,

   VarDecls, (
       dcc_tydecl_info_t const **specs = (dcc_tydecl_info_t const **)&node->terms[1].production->value;
       dcc_tydecl_info_t const **pt = (dcc_tydecl_info_t const **)&node->parent->value;
       dcc_tydecl_info_t **nt = (dcc_tydecl_info_t **)&node->value;
       (void)ctx;
       ),

   ProbeActions, (
       node->value = dcc_tydecl_create()->pobj;

       OpTerm(1);
       nt_CopySpecifiers(specs);

       // need to propagate to all descendant declarators.
       nt[0]->misc = pt[0]->misc;
       nt[0]->info_anchor = pt[0]->info_anchor;

       if( node->terms[2].production )
       {
           OpTerm(2);
       }
       else
       {
           // The abstract-declarator is absent.
           // Refer to specifiers.
           // NOP.
       }
       ),

   Exhalation, (),
    )

/* Local Variables: */
/* c-macro-names-with-semicolon: ("X") */
/* End: */
