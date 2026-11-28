/* DannyNiu/NJF, 2026-10-12. Public Domain. */

// Miscellaneous functions for META for declaration evaluation.

#include "mental-comp.h"
#include "../c-misc/omega.h"

void TydeclMemberOffsetAdvance(
    dcc_tydecl_info_t *ax,
    dcc_tydecl_info_t *nt)
{
    if( ax->misc == 1 ) // struct.
    {
        nt->baseaddr = ax->size + nt->align - 1;
        nt->baseaddr -= nt->baseaddr % nt->align;
        ax->align = ax->align > nt->align ? ax->align : nt->align;
        ax->size = nt->baseaddr + nt->size;
    }

    else if( ax->misc == 2 ) // union.
    {
        nt->baseaddr = 0;
        ax->align = ax->align > nt->align ? ax->align : nt->align;
        ax->size = ax->size > nt->size ? ax->size : nt->size;
    }

    else assert( ax->misc == 0 );
}

void TydeclMembersInfoAggregate(
    dccMeta_t *ctx,
    dcc_tydecl_info_t const *restrict mdl,
    dcc_tydecl_info_t *md,
    dcc_tydecl_info_t *nt)
{
    (void)ctx; // 2026-11-06: keep this param for its future likely usage.
    if( nt->misc == 1 ) // struct
    {
        // struct,
        md->baseaddr = mdl->size + md->align - 1;
        md->baseaddr -= md->baseaddr % md->align;
        nt->align = mdl->align > md->align ? mdl->align : md->align;
        nt->size = md->baseaddr + md->size;
    }
    else if( nt->misc == 2 ) // union
    {
        // union.
        nt->align = mdl->align > md->align ? mdl->align : md->align;
        nt->size = mdl->size > md->size ? mdl->size : md->size;
        nt->size += nt->align - 1;
        nt->size -= nt->size % nt->align;
    }
    else //- if( nt->misc == 3 ) // function parameters
    {
        // this function isn't used for processing parameters in
        // function prototypes, or anything else for what it's worth.
        assert( 0 );
    }
    // 2026-10-11 TODO: bit fields.
} // */

void SetFlagsetBitsFromKeywords(lalr_prod_t *node, int32_t bit, dccMeta_t *ctx)
{
    dcc_tydecl_info_t **nt = (dcc_tydecl_info_t **)&node->value;
    node->value = dcc_tydecl_create()->pobj;
    nt[0]->species = 1;
    if( nt[0]->flagset & bit )
        ccDiagnoseError(ctx->ctx_tu, "Duplicate type specifier", spelling_and_site(node->terms[0].terminal));
    else nt[0]->flagset |= bit;
}

void SetQualBitsFromKeywords(lalr_prod_t *node, int32_t bit, dccMeta_t *ctx)
{
    dcc_tydecl_info_t **nt = (dcc_tydecl_info_t **)&node->value;
    node->value = dcc_tydecl_create()->pobj;
    if( nt[0]->qbits & bit )
        // 2026-11-25 TODO: come back and confirm whether this is legal.
        ccDiagnoseError(ctx->ctx_tu, "Duplicate type qualifier", spelling_and_site(node->terms[0].terminal));
    else nt[0]->qbits |= bit;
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
        nt[0]->flagset = 0;

        nt[0]->flagset |=
            (first->flagset & TYPE_SPEC_LMASK) +
            (second->flagset & TYPE_SPEC_LMASK);

        nt[0]->flagset |=
            (first->flagset & ~TYPE_SPEC_LMASK) |
            (second->flagset & ~TYPE_SPEC_LMASK);

        nt[0]->qbits = first->qbits | second->qbits;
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

cookie_t TydeclPermutingTweak = { "tydecl", cookie_type_domlabel };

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
        short *cblk = (short *)&nt[0]->type_fingerprint;
        memset(cblk, 0, sizeof(cookie_t));
        cblk[0] = nt[0]->type;
        cblk[1] = nt[0]->qbits;
        nt[0]->type_fingerprint = RiceFry_Enciph(
            nt[0]->type_fingerprint, TydeclPermutingTweak);
        // Okay.
    }
    else if( nt[0]->species == 2 && nt[0]->flagset == TYPE_SPEC_UDEF )
    {
        // Okay.
    }
    else
    {
        ccDiagnoseError(ctx->ctx_tu, "Bad type specifier(s).", spelling_and_site(tok));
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
            ccDiagnose(elog_note, "An unknown rule %d was encountered while descending a declarator.\n", dx->semantic_rule);
            abort(); // */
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
            assert( rule != typedefname_ident );
            dx = dx->parent;

            rule = theRule(dx);
            if( rule == declarator_pointer )
            {
                // 2026-11-25:
                // The identifier is not 'semantically' significant (why else is it an identity),
                // so when it appears as a term that doesn't add semantic, proceed and continue.
                continue;
            }
            else
            {
                // 2026-11-25:
                // The other rules are assumed to be semantically significant,
                // possibly in ways unknown to this function.
                break;
            }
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
            if( dx->terms[0].production )
            {
                dx = DescendThruAll(dx->terms[0].production, pointer_genrule, 3);
            }
            else dx = dx->parent;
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

lalr_prod_t *ResolveTypedefName(lalr_prod_t *TypeNameSpecifier, lalr_prod_t **declspecs_out, dccMeta_t *ctx)
{
    lalr_prod_t *dx = TypeNameSpecifier;
    lex_token_t *ident = dx->terms[0].terminal;

    dcc_vardecl_info_t *vd;
    int subret;

    assert( theRule(dx) == typedefname_ident );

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
        subret = find_in_specifiers_T(vd->declspecs, "typedef", declspecs_genrule, 1);

        if( !subret )
        {
            ccDiagnoseError(ctx->ctx_tu, "The identifier is not declared as a typedef-name.", spelling_and_site(ident));
            return NULL;
        }
    }

    if( declspecs_out )
    {
        // 2026-11-15:
        // Yes. This optional argument may be overwritten
        // by a later (nested) call to this function.
        *declspecs_out = vd->declspecs;
    }

    // 2026-11-11:
    // `vd->declarator` should never be null
    // assuming lexer hack ensured `typedefname_ident`.
    return ResolveTowardsSpecifiers(vd->declarator, declspecs_out, ctx);
}

lalr_prod_t *ResolveTowardsSpecifiers(lalr_prod_t *decl, lalr_prod_t **declspecs_out, dccMeta_t *ctx)
{
    lalr_prod_t *dx = decl, *dsv;

    dx = Ascend1AdjacentSemanticallySignificantDeclarator(dx);

    if( theRule(dx) == member_declarators_list_genrule )
        dx = AscendThruAll(dx, member_declarators_list_genrule);

    if( theRule(dx) == member_decl_member_decl )
    {
        dx = dx->terms[1].production;
        goto ident_recursion;
    }

    if( theRule(dx) == simpdecl_simpdecl )
    {
        dx = dx->terms[1].production;
        goto ident_recursion;
    }

    if( theRule(dx) == initdecls_genrule )
        // `initdecls_base` is a degenerate rule, collapsed by the parser.
        dx = AscendThruAll(dx, initdecls_genrule);

    if( theRule(dx) == decl_decl )
    {
        dx = dx->terms[0].production;
        goto ident_recursion;
    }

    if( theRule(dx) == decl_with_attr )
    {
        dx = dx->terms[1].production;
        goto ident_recursion;
    }

    if( theRule(dx) == spec_qual_list_base )
        // This happens only once,
        // just before the typedef-name identifier is retrieved.
        dx = dx->terms[0].production;

    if( theRule(dx) == declspecs_base )
        // This happens (also) only once,
        // just before the typedef-name identifier is retrieved.
        dx = dx->terms[0].production;

    if( false )
    {
    ident_recursion
        // 2026-11-15:
        // We're looking at an existing and already-evaluated
        // declaration-specifiers here.
        :
        assert( dx->value->type == S2_OBJ_TYPE_TYDECL_INFO );

        dsv = dx;

        while( true )
        {
            // Look for typedef-name here, as it's further resolvable.
            // This **ASSUMES** there's no conflicting specifiers.

            if( theRule(dx) == declspecs_genrule ||
                theRule(dx) == spec_qual_list_genrule )
            {
                lalr_rule_t rule = theRule(dx->terms[0].production);
                if( rule == typedefname_ident )
                {
                    break;
                }
                else
                {
                    dx = dx->terms[1].production;
                    continue;
                }
            }

            else if( theRule(dx) == declspecs_base ||
                     theRule(dx) == spec_qual_list_base )
            {
                dx = dx->terms[0].production;
                break;
            }

            else break;
        }

        if( theRule(dx) != typedefname_ident )
        {
            // Return the entire specifiers if there's no typedef-name.
            if( declspecs_out ) *declspecs_out = dsv;
            return dsv;
        }
    }

    if( theRule(dx) == typedefname_ident )
        return ResolveTypedefName(dx, declspecs_out, ctx);

    return dx
        // An intermediate declarator is returned.
        //
        // 2026-11-15: The return may also encompass other specifiers.
        ;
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
            return find_in_specifiers_T(dx, qkw, type_qual_list_genrule, 0);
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
            return find_in_specifiers_T(dx, qkw, type_qual_list_genrule, 0);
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

        if( rule == declarator_pointer ||
            rule == abstract_declarator_direct )
        {
            // Qualifiers in array declarator brackets apply to array elements.
            if( theRule(dx->terms[1].production) == direct_declarator_array ||
                theRule(dx->terms[1].production) == direct_abstract_declarator_array )
                if( QueryArrayElementForQualification(
                        dx->terms[1].production->terms[0].production, qkw) )
                    return true;

            if( dx->terms[0].production )
            {
                dx = DescendThruAll(dx->terms[0].production, pointer_genrule, 3);
                continue;
            }
            else return false;
        }

        else if( rule == direct_declarator_ident )
        {
            dx = dx->parent;
            continue;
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
            return find_in_specifiers_T(dx, qkw, type_qual_list_genrule, 0);
        }
    }
}

bool QuerySpecifierForQualifier(lalr_prod_t *declspecs, const char *qkw)
{
    return find_in_specifiers_T(declspecs, qkw, declspecs_genrule, 1);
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
        return !find_in_specifiers_T(dx->terms[0].production, kw, declspecs_genrule, 1);

    else if( rule == decl_with_attr ||
             rule == simpdecl_simpdecl )
        return !find_in_specifiers_T(dx->terms[1].production, kw, declspecs_genrule, 1);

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

bool TypeDecaysToPointer(lalr_prod_t *declspecs, lalr_prod_t *declarator, dccMeta_t *ctx)
{
    lalr_rule_t rule;

    if( !declarator )
    {
        // Can happen with bare type names.
        lalr_prod_t *nextspec, *dx;

        if( declspecs && theRule(declspecs) == typedefname_ident )
        {
            dx = ResolveTypedefName(declspecs, &nextspec, ctx);
            return TypeDecaysToPointer(nextspec, dx, ctx);
        }
        else return false;
    }

    rule = c_grammar_rules[declarator->semantic_rule];

    if( rule == pointer_base ||
        rule == pointer_genrule||
        rule == declarator_pointer ||
        rule == abstract_declarator_direct ||
        rule == array_abstract_declarator_classic ||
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
        return true;
    }

    return false;
}

bool TypeIsIntegral(lalr_prod_t *declspecs, lalr_prod_t *declarator, dccMeta_t *ctx)
{
    dcc_tydecl_info_t *tydecl;
    (void)ctx;

    if( declarator ) return false;

    tydecl = (dcc_tydecl_info_t *)declspecs->value;
    if( tydecl->species != 1 ) return false;
    if( tydecl->type < mBool ) return false;
    if( tydecl->type >= mPointer ) return false;
    return true;
}

// 2026-11-21:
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

// During 'capture', specifier information flows top-down.
// Applicable only to declarators, not to lists thereof.
#define nt_SpecifiersCapture(pt)                             \
    nt[0]->type = pt[0]->type;                               \
    nt[0]->size_ofbase = pt[0]->size_ofbase;                 \
    nt[0]->align_ofbase = pt[0]->align_ofbase;               \
    nt[0]->is_complete = pt[0]->is_complete;                 \
    nt[0]->type_fingerprint = pt[0]->type_fingerprint;       \
    nt[0]->machine_specific1 = pt[0]->machine_specific1;     \
    nt[0]->machine_specific2 = pt[0]->machine_specific2;

// During 'bubble', declarand information flows bottom-up.
// Applicable only to declarators, not to lists thereof.
#define nt_DeclarandBubble(dd)                                  \
    /*nt[0]->type = dd[0]->type;                                \
    nt[0]->size = dd[0]->size;                                  \
    nt[0]->align = dd[0]->align;                                \
    nt[0]->is_complete = dd[0]->is_complete;                    \
    /* type-fingerprint is evaluated by the node explicitly */


int ArrayDeclaratorUngoliant(lalr_prod_t *node, dccMeta_t *ctx, int where_resume, ptrdiff_t ind_cntexpr, ptrdiff_t ind_qualspecs)
{
    dcc_tydecl_info_t const **pt = (dcc_tydecl_info_t const **)&node->parent->value;
    dcc_tydecl_info_t *dq;
    dcc_tydecl_info_t **nt = (dcc_tydecl_info_t **)&node->value;
    TypeAttributedValue_t **cntexpr = node->terms[ind_cntexpr].production ?
        (TypeAttributedValue_t **)&node->terms[ind_cntexpr].production->value : NULL;

    if( where_resume == 0 )
    {
        node->value = dcc_tydecl_create()->pobj;

        // need to propagate to all descendant declarators.
        nt[0]->misc = pt[0]->misc;
        nt[0]->info_anchor = pt[0]->info_anchor;

        // 'capture' of specifier information.
        nt_SpecifiersCapture(pt);

        if( node->terms[ind_qualspecs].production )
            return 4;

        where_resume = 4;
    }

    if( where_resume == 4 )
    {
        if( !node->terms[0].production )
        {
            // Compute type-fingerprint,
            // the formula is the same as for pointers.
            cookie_t arg_pos;
            short *cblk = (void *)&nt[0]->type_fingerprint;
            memset(cblk, 0, sizeof(cookie_t));
            memset(&arg_pos, 0, sizeof(cookie_t));

            dq = NULL;
            if( node->terms[ind_qualspecs].production )
                dq = (dcc_tydecl_info_t *)node->terms[ind_qualspecs].production->value;

            cblk[0] = mPointer;
            cblk[1] = nt[0]->qbits = dq ? dq->qbits : 0;
            nt[0]->type_fingerprint.cookie_type = cookie_type_tydecl_tweak;

            nt[0]->type_fingerprint = RiceFry_Enciph(
                pt[0]->type_fingerprint, nt[0]->type_fingerprint);

            // The info-anchor points to the function declaration,
            // which contains the argument position counter.
            *(int *)&arg_pos = nt[0]->info_anchor->arg_pos;
            arg_pos.cookie_type = cookie_type_memberid;
            nt[0]->info_anchor->type_fingerprint = CookieXor(
                nt[0]->info_anchor->type_fingerprint,
                RiceFry_Enciph(nt[0]->type_fingerprint, arg_pos));
        }

        if( node->terms[ind_cntexpr].production )
        {
            // term for count expression is present.
            return 1;
        }

        else
        {
            // term for count expression is absent.
            nt[0]->size = 0;
            nt[0]->align = nt[0]->align_ofbase;
            nt[0]->is_complete = false;
            return 3;
        }
    }

    else if( where_resume == 1 )
    {
        mInstr_t *cnt;
        if( !cntexpr || !*cntexpr || cntexpr[0]->base.type != S2_OBJ_TYPE_VALTYP_ATTR )
        {
            ccDiagnose(elog_fatal, "This is an compiler-internal constraint violation, "
                       "user have no fix for it. This occurred in \"%s\" at %d.\n", __FILE__, __LINE__);
            abort();
        }

        cnt = cntexpr[0]->labor;

        if( !cnt->compconst )
        {
            ccDiagnoseError(ctx->ctx_tu, "The count expression for the array declarator is not a constant expression.", spelling_and_site(node->terms[1].terminal));
            return 3;
        }
        else
        {
            if( *(int64_t *)s2data_weakmap((s2data_t *)cnt->payload) <= 0 )
            {
                ccDiagnoseError(ctx->ctx_tu, "The count expression for the array declarator must not overflow.", spelling_and_site(node->terms[1].terminal));
                // TODO: Flexible Array Member.
                return 3;
            }
            else
            {
                // 2026-11-02:
                // Now this is the size of the declarand (or of the declarator if it's an intermediate one).
                // The element size can be found in the parent node's `size_ofbase` field.
                nt[0]->size_ofbase *= *(int64_t *)s2data_weakmap((s2data_t *)cnt->payload);

                nt[0]->type_fingerprint = RiceFry_Enciph(
                    nt[0]->type_fingerprint,
                    cntexpr[0]->labor->cookie);

                nt[0]->size = nt[0]->size_ofbase;
                nt[0]->align = nt[0]->align_ofbase;
                nt[0]->is_complete = true;

                if( node->terms[0].production )
                {
                    // 2026-11-02:
                    // Another reason to not store array size in the identifier is
                    // to be consistent with `array-abstract-declarator`, where
                    // the `direct-abstract-declarator` may be absent.
                    return 2;
                }
            }
        }
    }

    else if( where_resume == 2 )
    {
        // 'bubble' of declarand information.
        nt_DeclarandBubble(dd);
        return 3;
    }

    assert( 0 );
    return -1;
}

int ParenDeclaratorUngoliant(lalr_prod_t *node, dccMeta_t *ctx, int where_resume, ptrdiff_t ind_dd)
{
    dcc_tydecl_info_t const **pt = (dcc_tydecl_info_t const **)&node->parent->value;
    dcc_tydecl_info_t **dd = (dcc_tydecl_info_t **)&node->terms[ind_dd].production->value;
    dcc_tydecl_info_t **nt = (dcc_tydecl_info_t **)&node->value;

    if( where_resume == 0 )
    {
       node->value = dcc_tydecl_create()->pobj;

       // need to propagate to all descendant declarators.
       nt[0]->misc = pt[0]->misc;
       nt[0]->info_anchor = pt[0]->info_anchor;

       // 'capture' of specifier information.
       nt_SpecifiersCapture(pt);

       return 1;
    }

    else if( where_resume == 1 )
    {
       // 'bubble' of declarand information.
       nt_DeclarandBubble(dd);
       return 2;
    }

    assert( 0 );
    return -1;
}
