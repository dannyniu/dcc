/* DannyNiu/NJF, 2026-10-12. Public Domain. */

// Miscellaneous functions for META for declaration evaluation.

#include "mental-comp.h"
#include "../c-misc/omega.h"

void TydeclMembersInfoAggregate(
    dccMeta_t *ctx,
    dcc_tydecl_info_t const *restrict mdl,
    dcc_tydecl_info_t *md,
    dcc_tydecl_info_t *nt)
{
    (void)ctx; // 2026-11-06: keep this param for its future likely usage.
    if( nt->misc )
    {
        // struct,
        md->baseaddr = mdl->size + md->align - 1;
        md->baseaddr -= md->baseaddr % md->align;
        nt->align = mdl->align > md->align ? mdl->align : md->align;
        nt->size = md->baseaddr + md->size;
    }
    else
    {
        // union.
        nt->align = mdl->align > md->align ? mdl->align : md->align;
        nt->size = mdl->size > md->size ? mdl->size : md->size;
        nt->size += nt->align - 1;
        nt->size -= nt->size % nt->align;
    }
    // 2026-10-11 TODO: bit fields.
}

void SetFlagsetBitsFromKeywords(lalr_prod_t *node, int32_t bit, dccMeta_t *ctx)
{
    dcc_tydecl_info_t **nt = (dcc_tydecl_info_t **)&node->value;
    node->value = dcc_tydecl_create()->pobj;
    nt[0]->species = 1;
    if( nt[0]->flagset & bit )
        ccDiagnoseError(ctx->ctx_tu, "Duplicate type specifier", spelling_and_site(node->terms[0].terminal));
    else nt[0]->flagset |= bit;
}

static inline void TypeInstanciate(dcc_tydecl_info_t *nt, dccMeta_t *ctx, short type)
{
    nt->size = ctx->abi_oracle->types_descs[type]->size;
    nt->align = ctx->abi_oracle->types_descs[type]->align;
    nt->type = type;
}

static int AssignScalarTypeFromFlagset(dcc_tydecl_info_t *nt, dccMeta_t *ctx)
{
    if( nt->flagset == TYPE_SPEC_VOID )
    {
        nt->size = 0;
        nt->align = 0;
        nt->type = mVoid;
    }
    else if( nt->flagset == TYPE_SPEC_BOOL )
    {
        TypeInstanciate(nt, ctx, mBool);
    }
    else if( nt->flagset == TYPE_SPEC_CHAR )
    {
        TypeInstanciate(nt, ctx, mChar);
    }
    else if( nt->flagset == (TYPE_SPEC_SIGNED | TYPE_SPEC_CHAR) )
    {
        TypeInstanciate(nt, ctx, miChar);
    }
    else if( nt->flagset == (TYPE_SPEC_UNSIGNED | TYPE_SPEC_CHAR) )
    {
        TypeInstanciate(nt, ctx, muChar);
    }
    else if( nt->flagset == TYPE_SPEC_SHORT )
    {
        TypeInstanciate(nt, ctx, miShort);
    }
    else if( nt->flagset == (TYPE_SPEC_SHORT | TYPE_SPEC_INT) )
    {
        TypeInstanciate(nt, ctx, miShort);
    }
    else if( nt->flagset == (TYPE_SPEC_SIGNED | TYPE_SPEC_SHORT) )
    {
        TypeInstanciate(nt, ctx, miShort);
    }
    else if( nt->flagset == (TYPE_SPEC_SIGNED | TYPE_SPEC_SHORT | TYPE_SPEC_INT) )
    {
        TypeInstanciate(nt, ctx, miShort);
    }
    else if( nt->flagset == (TYPE_SPEC_UNSIGNED | TYPE_SPEC_SHORT) )
    {
        TypeInstanciate(nt, ctx, muShort);
    }
    else if( nt->flagset == (TYPE_SPEC_UNSIGNED | TYPE_SPEC_SHORT | TYPE_SPEC_INT) )
    {
        TypeInstanciate(nt, ctx, muShort);
    }
    else if( nt->flagset == TYPE_SPEC_INT )
    {
        TypeInstanciate(nt, ctx, miInt);
    }
    else if( nt->flagset == (TYPE_SPEC_SIGNED) )
    {
        TypeInstanciate(nt, ctx, miInt);
    }
    else if( nt->flagset == (TYPE_SPEC_SIGNED | TYPE_SPEC_INT) )
    {
        TypeInstanciate(nt, ctx, miInt);
    }
    else if( nt->flagset == (TYPE_SPEC_UNSIGNED) )
    {
        TypeInstanciate(nt, ctx, muInt);
    }
    else if( nt->flagset == (TYPE_SPEC_UNSIGNED | TYPE_SPEC_INT) )
    {
        TypeInstanciate(nt, ctx, muInt);
    }
    else if( nt->flagset == TYPE_SPEC_LONG )
    {
        TypeInstanciate(nt, ctx, miLong);
    }
    else if( nt->flagset == (TYPE_SPEC_LONG | TYPE_SPEC_INT) )
    {
        TypeInstanciate(nt, ctx, miLong);
    }
    else if( nt->flagset == (TYPE_SPEC_SIGNED | TYPE_SPEC_LONG) )
    {
        TypeInstanciate(nt, ctx, miLong);
    }
    else if( nt->flagset == (TYPE_SPEC_SIGNED | TYPE_SPEC_LONG | TYPE_SPEC_INT) )
    {
        TypeInstanciate(nt, ctx, miLong);
    }
    else if( nt->flagset == (TYPE_SPEC_UNSIGNED | TYPE_SPEC_LONG) )
    {
        TypeInstanciate(nt, ctx, muLong);
    }
    else if( nt->flagset == (TYPE_SPEC_UNSIGNED | TYPE_SPEC_LONG | TYPE_SPEC_INT) )
    {
        TypeInstanciate(nt, ctx, muLong);
    }
    else if( nt->flagset == TYPE_SPEC_LLONG )
    {
        TypeInstanciate(nt, ctx, miLlong);
    }
    else if( nt->flagset == (TYPE_SPEC_LLONG | TYPE_SPEC_INT) )
    {
        TypeInstanciate(nt, ctx, miLlong);
    }
    else if( nt->flagset == (TYPE_SPEC_SIGNED | TYPE_SPEC_LLONG) )
    {
        TypeInstanciate(nt, ctx, miLlong);
    }
    else if( nt->flagset == (TYPE_SPEC_SIGNED | TYPE_SPEC_LLONG | TYPE_SPEC_INT) )
    {
        TypeInstanciate(nt, ctx, miLlong);
    }
    else if( nt->flagset == (TYPE_SPEC_UNSIGNED | TYPE_SPEC_LLONG) )
    {
        TypeInstanciate(nt, ctx, muLlong);
    }
    else if( nt->flagset == (TYPE_SPEC_UNSIGNED | TYPE_SPEC_LLONG | TYPE_SPEC_INT) )
    {
        TypeInstanciate(nt, ctx, muLlong);
    }
    else if( nt->flagset == (TYPE_SPEC_FLOAT) )
    {
        TypeInstanciate(nt, ctx, mfFloat);
    }
    else if( nt->flagset == (TYPE_SPEC_DOUBLE) )
    {
        TypeInstanciate(nt, ctx, mfDouble);
    }
    else if( nt->flagset == (TYPE_SPEC_LONG | TYPE_SPEC_DOUBLE) )
    {
        TypeInstanciate(nt, ctx, mfLdouble);
    }
    else
    {
        return -1;
    }

    if( nt->size > 0 )
    {
        nt->is_complete = true;
    }
    return 0;
}

void MergeTypeSpecifications(lalr_prod_t *node, dcc_tydecl_info_t *first, dcc_tydecl_info_t *second)
{
    dcc_tydecl_info_t **nt = (dcc_tydecl_info_t **)&node->value;

    // There _can_ be missing interpretation of specifiers.
    if( first && second )
    {
        // 2026-11-10:
        // At this point, conflicts don't matter yet.
        // Such merger will be safe if `species == 1`,
        // or will lead to unreconcilable `flagset` value.
        node->value = dcc_tydecl_create()->pobj;
        nt[0]->species = first->species;
        nt[0]->flagset = first->flagset | second->flagset;
    }
    else if( first )
    {
        node->value = s2obj_retain(first->pobj);
    }
    else if( second )
    {
        node->value = s2obj_retain(second->pobj);
    }
}

void DecideTypeSpecification(lalr_prod_t *node, dcc_tydecl_info_t **nt, dccMeta_t *ctx)
{
    lex_token_t *tok = node->terms[0].terminal;
    while( s2_is_prod(tok->pobj) ) tok = ((lalr_prod_t *)tok)->terms[0].terminal;

    if( !*nt )
    {
        ccDiagnoseError(ctx->ctx_tu, "None of the specifier(s) were *type* specifiers.", spelling_and_site(tok));
    }
    else if( AssignScalarTypeFromFlagset(*nt, ctx) == 0 )
    {
        // Okay.
    }
    else if( nt[0]->species == 2 && nt[0]->flagset == TYPE_SPEC_UDEF )
    {
        // Okay.
    }
    else
    {
        ccDiagnoseError(ctx->ctx_tu, "Conflicting type specifiers.", spelling_and_site(tok));
    }
}

#define theRule(p) (c_grammar_rules[(p)->semantic_rule])

lalr_prod_t *DescendThruAll(lalr_prod_t *declarator, lalr_rule_t genrule, int recursion_term)
{
    lalr_prod_t *dx = declarator->terms[recursion_term].production;

    while( theRule(dx) == genrule )
    {
        dx = dx->terms[recursion_term].production;
    }

    return dx;
}

lalr_prod_t *AscendThruAll(lalr_prod_t *declarator, lalr_rule_t genrule)
{
    lalr_prod_t *dx = declarator->parent;

    while( theRule(dx) == genrule )
    {
        dx = dx->parent;
    }

    return dx;
}

// This function is added 2026-11-06.
lalr_prod_t *Descend1AdjacentSemanticallySignificantDeclarator(lalr_prod_t *declarator)
{
    lalr_prod_t *dx = declarator;

    while( true )
    {
        lalr_rule_t rule = theRule(dx);

        if( rule == pointer_base )
        {
            dx = AscendThruAll(dx, pointer_genrule);

            if( theRule(dx) == declarator_pointer ||
                theRule(dx) == abstract_declarator_direct )
            {
                dx = dx->terms[1].production;
                break;
            }
            else
            {
                // This case would be at the bottom of
                // a 'pointer'-abstract-declarator, and
                // the `AscendThruAll` reached either
                // - the declaration-specifiers,
                // - an intermediate non-degenerate production rule,
                //
                // Both of which are supposed to be descended,
                // and have been already. So `NULL` is returned
                // to indicate the finish of the descend.
                return NULL;
            }
        }

        else if( rule == pointer_genrule )
        {
            dx = dx->terms[3].production;
            break;
        }

        else if( rule == direct_declarator_ident )
        {
            // No more descending, a `NULL` is returned to indicate that.
            return NULL;
        }

        else if( rule == direct_declarator_paren ||
                 rule == direct_abstract_declarator_paren )
        {
            dx = dx->terms[1].production;
            continue;
        }

        else if( rule == direct_declarator_array ||
                 rule == direct_declarator_func ||
                 rule == direct_abstract_declarator_array ||
                 rule == direct_abstract_declarator_func )
        {
            // These would be degenerate cases
            // if wasn't for the attribute terms.
            dx = dx->terms[0].production;
            continue;
        }

        else if( rule == declarator_pointer ||
                 rule == abstract_declarator_direct )
        {
            if( dx->terms[0].production )
            {
                dx = dx->terms[0].production;
                break;
            }
            else
            {
                dx = dx->terms[1].production;
                break;
            }
        }

        else if( rule == array_abstract_declarator_classic ||
                 rule == array_abstract_declarator_static ||
                 rule == array_abstract_declarator_qual ||
                 rule == array_abstract_declarator_asterisk ||
                 rule == array_declarator_classic ||
                 rule == array_declarator_static ||
                 rule == array_declarator_qual ||
                 rule == array_declarator_asterisk ||
                 rule == function_declarator_funcdecl ||
                 rule == function_abstract_declarator_funcdecl )
        {
            dx = dx->terms[0].production;
            break;
        }

        else
        {
            ccDiagnose(elog_fatal, "This is an compiler-internal constraint violation, "
                       "user have no fix for it. This occurred in \"%s\" at %d.\n", __FILE__, __LINE__);
            ccDiagnose(elog_note, "An unknown rule was encountered while descending a declarator.\n");
            abort();
        }
    }

    return dx;
}

lalr_prod_t *Ascend1AdjacentSemanticallySignificantDeclarator(lalr_prod_t *declarator)
{
    lalr_prod_t *dx = declarator;

    while( true )
    {
        lalr_rule_t rule = theRule(dx);

        if( rule == pointer_base ||
            rule == pointer_genrule )
        {
            dx = dx->parent;

            // The re-descending had already occurred,
            // ascend through now.
            if( theRule(dx) == declarator_pointer ||
                theRule(dx) == abstract_declarator_direct )
            {
                dx = dx->parent;
            }
            break;
        }

        else if( rule == typedefname_ident ||
                 rule == direct_declarator_ident )
        {
            dx = dx->parent;
            break;
        }

        else if( rule == direct_declarator_paren ||
                 rule == direct_abstract_declarator_paren )
        {
            dx = dx->parent;
            continue;
        }

        else if( rule == direct_declarator_array ||
                 rule == direct_declarator_func ||
                 rule == direct_abstract_declarator_array ||
                 rule == direct_abstract_declarator_func )
        {
            // These would be degenerate cases
            // if wasn't for the attribute terms.
            dx = dx->parent;
            continue;
        }

        else if( rule == declarator_pointer ||
                 rule == abstract_declarator_direct )
        {
            // The assumption is that it must have ascended
            // from a `direct{,-abstract}-declarator`.
            dx = dx->parent;

            // The re-descending into the `pointer` sub-tree
            // is handled here because degenerate cases
            // such as `abstract_declarator_pointer` can
            // over-ascend, and so its sibling case(s) must
            // behave similarly.
            if( dx->terms[0].production )
            {
                dx = DescendThruAll(dx, pointer_genrule, 3);
            }
            break;
        }

        else if( rule == array_abstract_declarator_classic ||
                 rule == array_abstract_declarator_static ||
                 rule == array_abstract_declarator_qual ||
                 rule == array_abstract_declarator_asterisk ||
                 rule == array_declarator_classic ||
                 rule == array_declarator_static ||
                 rule == array_declarator_qual ||
                 rule == array_declarator_asterisk ||
                 rule == function_declarator_funcdecl ||
                 rule == function_abstract_declarator_funcdecl )
        {
            dx = dx->parent;
            break;
        }

        else
        {
            ccDiagnose(elog_fatal, "This is an compiler-internal constraint violation, "
                       "user have no fix for it. This occurred in \"%s\" at %d.\n", __FILE__, __LINE__);
            ccDiagnose(elog_note, "An unknown rule %d was encountered while ascending a declarator.\n", dx->semantic_rule);
            abort();
        }
    }

    return dx;
}

lalr_prod_t *ResolveTowardsSpecifiers(lalr_prod_t *decl, dccMeta_t *ctx)
{
    lalr_prod_t *dx = decl;

    dx = Ascend1AdjacentSemanticallySignificantDeclarator(dx);

    if( theRule(dx) == member_declarators_list_genrule )
        dx = AscendThruAll(dx, member_declarators_list_genrule);

    if( theRule(dx) == member_decl_member_decl )
        return dx->terms[1].production;

    if( theRule(dx) == simpdecl_simpdecl )
        return dx->terms[1].production;

    if( theRule(dx) == initdecls_genrule )
        // `initdecls_base` is a degenerate rule, collapsed by the parser.
        dx = AscendThruAll(dx, initdecls_genrule);

    if( theRule(dx) == decl_decl )
        return dx->terms[0].production;

    if( theRule(dx) == decl_with_attr )
        return dx->terms[1].production;

    if( theRule(dx) == spec_qual_list_base )
        // This happens only once,
        // just before the typedef-name identifier is retrieved.
        dx = dx->terms[0].production;

    if( theRule(dx) == declspecs_base )
        // This happens (also) only once,
        // just before the typedef-name identifier is retrieved.
        dx = dx->terms[0].production;

    if( theRule(dx) == typedefname_ident )
    {
        dcc_vardecl_info_t *vd;
        lex_token_t *ident = dx->terms[0].terminal;
        int subret;
        subret = ScopedDecls_Lookup(ctx->scoped_decls, ident->str, &vd);
        assert( subret != s2_access_error );

        if( subret == s2_access_nullval )
        {
            ccDiagnoseError(ctx->ctx_tu, "Undefined identifier.", spelling_and_site(ident));
            return NULL;
        }
        else
        {
            assert( subret == s2_access_success );
            print_prod(vd->declspecs, 0, ns_rules_c);
            subret = find_in_specifiers_T(vd->declspecs, "typedef", declspecs_base, declspecs_genrule, 1);

            if( !subret )
            {
                ccDiagnoseError(ctx->ctx_tu, "The identifier is not declared as a typedef-name.", spelling_and_site(ident));
                return NULL;
            }
        }

        // 2026-11-11:
        // vd->declarator should never be null
        // assuming lexer hack ensured `typedefname_ident`.
        return ResolveTowardsSpecifiers(vd->declarator, ctx);
    }

    return dx; // An intermediate declarator is returned.
}

bool QueryArrayElementForQualification(lalr_prod_t *declarator, const char *qkw)
{
    lalr_prod_t *dx = Descend1AdjacentSemanticallySignificantDeclarator(declarator);

    lalr_rule_t rule;

    if( dx ) rule = theRule(dx);
    else return false;

    if( rule == array_abstract_declarator_classic ||
        rule == array_abstract_declarator_qual ||
        rule == array_abstract_declarator_asterisk ||
        rule == array_declarator_classic ||
        rule == array_declarator_qual ||
        rule == array_declarator_asterisk )
    {
        dx = dx->terms[2].production;
        if( !dx )
        {
            return false;
        }
        else
        {
            return find_in_specifiers_T(dx, qkw, type_qual_list_base, type_qual_list_genrule, 0);
        }
    }

    else if( rule == array_abstract_declarator_static ||
             rule == array_declarator_static )
    {
        dx = dx->terms[3].production;
        if( !dx )
        {
            return false;
        }
        else
        {
            return find_in_specifiers_T(dx, qkw, type_qual_list_base, type_qual_list_genrule, 0);
        }
    }

    else return false;
}

bool QueryDeclaratorForDirectQualification(lalr_prod_t *declarator, const char *qkw)
{
    lalr_prod_t *dx = declarator;

    while( true )
    {
        lalr_rule_t rule = theRule(dx);

        if( rule == declarator_pointer )
        {
            // Qualifiers in array declarator brackets apply to array elements.
            if( QueryArrayElementForQualification(
                    dx->terms[1].production->terms[0].production, qkw) )
                return true;

            dx = dx->terms[0].production;
            continue;
        }

        else if( rule == abstract_declarator_direct )
        {
            // Qualifiers in array declarator brackets apply to array elements.
            if( QueryArrayElementForQualification(
                    dx->terms[1].production->terms[0].production, qkw) )
                return true;

            if( dx->terms[0].production )
            {
                dx = dx->terms[0].production;
                continue;
            }
            else return false;
        }

        else if( rule == direct_declarator_ident )
        {
            ccDiagnose(elog_fatal, "This is an compiler-internal constraint violation, "
                       "user have no fix for it. This occurred in \"%s\" at %d.\n", __FILE__, __LINE__);
            ccDiagnose(elog_note, "For consistency with abstract declarators,  "
                       "the `declarator` field of a type attribution cannot be the declared identifier.\n");
            abort();

            // 2026-11-06: The rest of this block is obsolete:
            //- dx = dx->parent;
            //- continue;
        }

        else if( rule == direct_declarator_paren ||
                 rule == direct_abstract_declarator_paren )
        {
               ccDiagnose(elog_fatal, "This is an compiler-internal constraint violation, "
                          "user have no fix for it. This occurred in \"%s\" at %d.\n", __FILE__, __LINE__);
               ccDiagnose(elog_note, "Visiting of semantically significant declarator AST nodes should skip parenthesises.\n");
               abort();
        }

        else if( rule == pointer_base ||
                 rule == pointer_genrule )
        {
            if( dx->terms[2].production )
            {
                dx = dx->terms[2].production;
                continue;
            }
            else return false;
        }

        else if( rule == array_abstract_declarator_classic ||
                 rule == array_abstract_declarator_qual ||
                 rule == array_abstract_declarator_asterisk ||
                 rule == array_declarator_classic ||
                 rule == array_declarator_qual ||
                 rule == array_declarator_asterisk )
        {
            dx = dx->terms[2].production;
            if( !dx ) return false; else continue;
        }

        else if( rule == array_abstract_declarator_static ||
                 rule == array_declarator_static )
        {
            dx = dx->terms[3].production;
            if( !dx ) return false; else continue;
        }

        else /* if( rule == type_qual_list_genrule ||
                rule == type_qual_list_base ) // */
        {
            // 2026-11-06:
            // The above condition had been commented out,
            // as qualifier keywords could be missed due
            // to `type_qual_list_base` being a degenerate.
            // So the entire case is fed directly to
            // the `find_in_specifiers_T` function.

            // The climax.
            return find_in_specifiers_T(dx, qkw, type_qual_list_base, type_qual_list_genrule, 0);
        }
    }
}

// 2026-11-01:
// The declarator must be a pointer declarator.
bool Declarator_IsPointerRestrict(lalr_prod_t *declarator)
{
    return QueryDeclaratorForDirectQualification(declarator, "restrict");
}

bool Declarator_IsValueVolatile(lalr_prod_t *declarator)
{
    return QueryDeclaratorForDirectQualification(declarator, "volatile");
}

bool Declaration_IsAddressTaken(lalr_prod_t *declaration)
{
    lalr_prod_t *dx = declaration;
    lalr_rule_t rule = theRule(dx);
    const char *kw = "register";

    if( rule == decl_decl )
        return !find_in_specifiers_T(dx->terms[0].production, kw, declspecs_base, declspecs_genrule, 1);

    else if( rule == decl_with_attr ||
             rule == simpdecl_simpdecl )
        return !find_in_specifiers_T(dx->terms[1].production, kw, declspecs_base, declspecs_genrule, 1);

    else
    {
        // 2026-08-12: Shouldn't happen unless inconsistent with grammar.
        fprintf(stderr, "[%s:%s:%d]: rule=%d, sem_rule=%d.\n",
                __FILE__, __func__, __LINE__,
                dx->rule, dx->semantic_rule);
        assert( 0 );
        abort();
    }
}
