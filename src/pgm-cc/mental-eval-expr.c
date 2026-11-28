/* DannyNiu/NJF, 2026-08-14. Public Domain. */

// This file implements macro functions that
// generates MINI instructions by evaluating expressions.

#include "mental-comp.h"

static void TypeAttrVal_Final(TypeAttributedValue_t *tval)
{
    if( tval->labor ) s2obj_release(tval->labor->pobj);
}

TypeAttributedValue_t *TypeAttrVal_Create()
{
    TypeAttributedValue_t *ret = (TypeAttributedValue_t *)s2gc_obj_alloc(S2_OBJ_TYPE_VALTYP_ATTR, sizeof *ret);

    ret->base.finalf = (s2func_final_t)TypeAttrVal_Final;
    return ret;
}

// This is from the MySuiteA project,
// a work also by @dannyniu dedicated to the Public Domain.
#include "../c-misc/vlong.h"

#include <siphash.h>

static inline int Base36_Char2Int(int c)
{
    if( '0' <= c && c <= '9' )
        return c - '0';

    if( 'A' <= c && c <= 'Z' )
        return 10 + c - 'A';

    if( 'a' <= c && c <= 'z' )
        return 10 + c - 'a';

    else return -1; // caller must catch error!
}

mInstr_t *MetaMacroIMM(uint64_t v, short d, uint8_t cookie_type)
{
    mInstr_t *ret = mInstrCreate();
    s2data_t *payload = s2data_create(sizeof(uint64_t) + sizeof(short));
    void *lit;

    lit = s2data_weakmap(payload);
    *(uint64_t *)lit = v;
    *(short *)(lit + sizeof(uint64_t)) = d;

    ret->cookie = (cookie_t){};
    memcpy(&ret->cookie, lit, sizeof(uint64_t) + sizeof(short));
    ret->cookie.cookie_type = cookie_type;
    ret->cookie = RiceFry_MPad(ret->cookie);

    ret->payload = payload->pobj;
    ret->opcode = mIMM;
    ret->type = d;
    ret->registerLoadable = true;
    ret->compconst = true;
    return ret;
}

TypeAttributedValue_t *MetaMacroIMM_NumLitFE(lex_token_t *vtoken, dccMeta_t *meta)
{
    VLONG_T(3) accum = VLONG_INIT(3);
    vlong_t *ax = (vlong_t *)&accum;
    char *lit = s2data_weakmap(vtoken->str);
    TypeAttributedValue_t *ret;

    int radix = 0, d;
    long sz;
    uint32_t lim;

    if( vtoken->completion == langlex_declit )
        radix = 10;

    else if( vtoken->completion == langlex_octlit )
    {
        if( lit[1] == 'o' || lit[1] == 'O' )
            lit += 2;
        radix = 8;
    }

    else if( vtoken->completion == langlex_hexlit )
    {
        lit += 2;
        radix = 16;
    }

    else if( vtoken->completion == langlex_binlit )
    {
        lit += 2;
        radix = 2;
    }

    else TODO( 2026-08-14: floating point literals.);

    while( *lit )
    {
        if( strchr("LUlu", *lit) )
            break; // point at suffix.

        d = Base36_Char2Int(*lit);
        if( d < 0 || d >= radix )
        {
            // 2026-08-14:
            // Correctness assumed to be guaranteed by lexer.
            lit ++;
            continue;
        }

        vlong_muls(ax, ax, radix, false);
        vlong_adds(ax, ax, d, 0);
        lit ++;
    }

    // then check for overflow (for integers).
    d = miInt;
    if( strspn(lit, "lL") == 2 || strcmp(lit+1, "lL") == 2 )
        d = miLlong;
    else if( strspn(lit, "lL") == 1 || strcmp(lit+1, "lL") == 1 )
        d = miLong;
    if( strchr(lit, 'u') || strchr(lit, 'U') )
        d ++; // Assume unsigned type enums are next to signed ones.

    // 2026-11-16:
    // Retro Note: this asserts that the `types_descs` entry is
    // a large enough structure - i.e. contains the wanted fields.
    // It _doesn't_ assert the size of the type as defined by the ABI.
    assert( meta->abi_oracle->types_descs[d]->desc_size >= sizeof(omega_type_desc_t) );

    sz = meta->abi_oracle->types_descs[d]->size;
    lim = UINT32_C(1) << (sz * 8 % 32);

    if( sz < 4 )
    {
        if( ax->v[0] >= lim )
            ccDiagnoseWarn(meta->ctx_tu, "Integer literal overflow", spelling_and_site(vtoken));
    }

    else if( sz < 8 )
    {
        if( ax->v[1] >= lim )
            ccDiagnoseWarn(meta->ctx_tu, "Integer literal overflow", spelling_and_site(vtoken));
    }

    else
    {
        // No longer check bothered for now (2026-08-14).
    }

    ret = TypeAttrVal_Create();

    ret->labor = MetaMacroIMM(ax->v[0] | ((uint64_t)ax->v[1] << 32), d, cookie_type_constlit);

    return ret;
}

static short CommonType(short typ1, short typ2, dccOmega_t *omega)
{
    if( typ1 == mVoid || typ2 == mVoid )
    {
        // contract with the caller.
        assert( 0 );
        return -1;
    }

    // 2026-08-14: No consideration for decimal types as of now.
    if( typ1 == mfLdouble || typ2 == mfLdouble ) return mfLdouble;
    if( typ1 == mfDouble || typ2 == mfDouble ) return mfDouble;
    if( typ1 == mfFloat || typ2 == mfFloat ) return mfFloat;

    // Consult ABI oracle for the signedness of plain `char`.
    if( omega->char_is_signed )
    {
        if( typ1 == mChar ) typ1 = miChar;
        if( typ2 == mChar ) typ2 = miChar;
    }
    else
    {
        if( typ1 == mChar ) typ1 = muChar;
        if( typ2 == mChar ) typ2 = muChar;
    }

    if( typ1 == typ2 ) // same type.
        return typ1;

    if( ((typ1 ^ typ2) & 1) == 0 && // same signedness.
        typ1 > mChar && typ2 > mChar ) // choose the type with higher rank.
        return typ1 > typ2 ? typ1 : typ2;

    if( (typ1 & 1) == (miInt & 1) )
    {
        // ensure typ1 is the unsigned one.
        typ1 ^= typ2;
        typ2 ^= typ1;
        typ1 ^= typ2;
    }

    // assumption on the value of type enums.
    assert( muInt > miInt );

    if( typ1 > typ2 ) // the unsigned type has greater or equal rank.
        return typ1;

    if( omega->types_descs[typ2]->size > // the signed type is the superset.
        omega->types_descs[typ1]->size )
        return typ2;

    return (typ2 & ~1) | (typ1 & 1);
}

static short ImplicitPromote(short typ, bool char_is_signed)
{
    if( typ == mVoid ) return typ;

    if( typ == mChar )
        typ = char_is_signed ? miChar : muChar;

    while( typ < miInt ) typ += 2;
    return typ;
}

mInstr_t *MetaMacroCVT(short desttype, short srctype, mInstr_t *operand, dccOmega_t *omega)
{
    mInstr_t *ret;
    cookie_t tweak = {};
    short *T = (short *)&tweak;
    assert( sizeof(short) == sizeof(int16_t) );

    ret = mInstrCreate();
    assert( ret );

    ret->op = operand;
    T[0] = ret->opcode = mCVT;

    T[1] = ret->type = desttype;
    T[2] = ret->type1 = srctype;

    ret->cookie = RiceFry_Enciph(operand->cookie, tweak);

    if( operand->compconst && desttype < mPointer && srctype < mPointer )
    {
        s2data_t *dstpayload = s2data_create(sizeof(uint64_t) + sizeof(short));
        uint64_t *src = s2data_weakmap((s2data_t *)operand->payload);
        uint64_t *dst = s2data_weakmap(dstpayload);
        if( omega->types_descs[ srctype ]->size >=
            omega->types_descs[ desttype ]->size )
        {
            // Word-shrink in this case.
            // We're Done.
            s2data_puts(dstpayload, s2data_weakmap(
                            (s2data_t *)operand->payload),
                        s2data_len(dstpayload));
        }
        else if( srctype % 2 == miInt % 2 && desttype % 2 == muInt % 2 )
        {
            // Parity of `srctype` says signed, where as `dsttype` says unsigned.
            // Sign-Extend.
            switch( omega->types_descs[ srctype ]->size ) {
            case 1: *dst = (int8_t)*src; break;
            case 2: *dst = (int16_t)*src; break;
            case 4: *dst = (int32_t)*src; break;
            case 8: *dst = (int64_t)*src; break;
            default: TODO( Not implemented yet. 2026-10-15 ); break; }
        }
        else
        {
            // Source type is converted to dest value-preserved.
            // Zero-Extend.
            switch( omega->types_descs[ srctype ]->size ) {
            case 1: *dst = (uint8_t)*src; break;
            case 2: *dst = (uint16_t)*src; break;
            case 4: *dst = (uint32_t)*src; break;
            case 8: *dst = (uint64_t)*src; break;
            default: TODO( Not implemented yet. 2026-10-15 ); break; }
        }
        *(short *)((char *)dst + sizeof(uint64_t)) = desttype;
        ret->compconst = true;
        ret->payload = dstpayload->pobj;
    }
    else if( desttype >= mPointer || srctype >= mPointer )
    {
        TODO( Implement Me! 2026-10-14. );
    }

    return ret;
}

mInstr_t *MetaMacroUnseqArithOp(lalr_prod_t *prod, mInstr_t *op1, mInstr_t *op2, dccOmega_t *omega, cpptu_t *ctx_tu, bool integers_only, bool is_commutative, short opcode)
{
    mInstr_t *ret;
    short ty1, ty2, ta, tb, tr;

    ret = mInstrCreate();

    ty1 = op1->type;
    ty2 = op2->type;

    ta = ImplicitPromote(ty1, omega->char_is_signed);
    tb = ImplicitPromote(ty2, omega->char_is_signed);
    tr = CommonType(ta, tb, omega);

    do
    {
        if( !integers_only )
            break;

        if( ty1 >= mfFloat && ty1 <= mfLdouble )
        {
            ccDiagnoseError(ctx_tu, "The left-hand-side operand is not an integer", spelling_and_site(prod->terms[1].terminal));
            return NULL;
        }

        if( ty2 >= mfFloat && ty2 <= mfLdouble )
        {
            ccDiagnoseError(ctx_tu, "The right-hand-side operand is not an integer", spelling_and_site(prod->terms[1].terminal));
            return NULL;
        }
    }
    while( false );

    if( tr != ty1 )
    {
        op1 = MetaMacroCVT(tr, ty1, op1, omega);
        op1->pre = ret->pre;
        ret->pre = op1;
    }
    if( tr != ty2 )
    {
        op2 = MetaMacroCVT(tr, ty2, op2, omega);
        op2->pre = ret->pre;
        ret->pre = op2;
    }

    if( op1->compconst && op2->compconst && tr < mPointer )
    {
        s2data_t *dstpayload = s2data_create(sizeof(uint64_t) + sizeof(short));
        void *sum = s2data_weakmap(dstpayload);
        void *ax = s2data_weakmap((s2data_t *)op1->payload);
        void *bx = s2data_weakmap((s2data_t *)op2->payload);

#define OPTG(op, s)                                                     \
        switch( omega->types_descs[ tr ]->size ) {                      \
        case 1: *(s##64_t *)sum = *(s##8_t *)ax op *(s##8_t *)bx; break; \
        case 2: *(s##64_t *)sum = *(s##16_t *)ax op *(s##16_t *)bx; break; \
        case 4: *(s##64_t *)sum = *(s##32_t *)ax op *(s##32_t *)bx; break; \
        case 8: *(s##64_t *)sum = *(s##64_t *)ax op *(s##64_t *)bx; break; \
        default: TODO( Not implemented yet. 2026-10-15 ); break; }

        if( opcode == mADD ) { OPTG(+, int) }
        else if( opcode == mSUB ) { OPTG(-, int) }
        else if( opcode == mMUL ) { OPTG(*, int) }
        else if( opcode == mDIV ) { if( tr % 2 == miInt % 2 ) { OPTG(/, int) } else { OPTG(/, uint) } }
        else if( opcode == mREM ) { if( tr % 2 == miInt % 2 ) { OPTG(%, int) } else { OPTG(%, uint) } }
        else if( opcode == mLSH ) { OPTG(<<, int) }
        else if( opcode == mAND ) { OPTG(&, int) }
        else if( opcode ==  mOR ) { OPTG(|, int) }
        else if( opcode == mXOR ) { OPTG(^, int) }
        else TODO( Unimplemented or unknown opcode! );

        ret->compconst = true;
        ret->payload = dstpayload->pobj;
    }

    ret->cookie = RiceFry_BinOp(op1->cookie, op2->cookie, opcode, is_commutative);

    ret->op = op1;
    ret->op1 = op2;

    ret->opcode = opcode;
    ret->type = tr;
    ret->registerLoadable = true;
    ret->compconst = op1->compconst && op2->compconst;
    return ret;
}

cookie_t PointerPermutingTweak = { "pointer", cookie_type_domlabel };

TypeAttributedValue_t *MetaMacroAddExpr(lalr_prod_t *prod, dccMeta_t *meta)
{
    // 2026-08-14 TODO: handle pointer operands.

    TypeAttributedValue_t *val1, *val2;
    TypeAttributedValue_t *ret;

    // `prod->terms[1]` is the operater - a lexical token terminal.
    val1 = (TypeAttributedValue_t *)prod->terms[0].production->value;
    val2 = (TypeAttributedValue_t *)prod->terms[2].production->value;

    if( TypeDecaysToPointer(val2->declspecs, val2->declarator, meta) )
    {
        void *tmp = val2;
        val2 = val1;
        val1 = tmp;
    }

    if( TypeDecaysToPointer(val1->declspecs, val1->declarator, meta) )
    {
        uint64_t sz_pointee;
        short d;
        lalr_prod_t *ds, *dx;
        dcc_tydecl_info_t *tx;

        if( !TypeIsIntegral(val2->declspecs, val2->declarator, meta) )
        {
            ccDiagnoseError(meta->ctx_tu, "Expected integer operand when the type of the other operand is a pointer.", spelling_and_site(prod->terms[1].terminal));
            return NULL;
        }

        ds = ResolveTowardsSpecifiers(val1->declspecs, &dx, meta);

        tx = (dcc_tydecl_info_t *)(dx ? dx->value : ds->value);
        sz_pointee = tx->size;

        if( sz_pointee != 1 )
        {
            d = meta->data_model == abi_data_model_LP64 ? muLong :
                meta->data_model == abi_data_model_LLP64 ? muLlong :
                meta->data_model == abi_data_model_ILP32 ? muLong : mVoid;

            assert( d != mVoid );

            val2->labor = MetaMacroUnseqArithOp(
                prod, val2->labor, MetaMacroIMM(
                    sz_pointee, d, cookie_type_synthimm),
                meta->abi_oracle, meta->ctx_tu, true, true, mMUL);
        }

        ret = TypeAttrVal_Create();
        ret->labor = MetaMacroUnseqArithOp(prod, val1->labor, val2->labor, meta->abi_oracle, meta->ctx_tu, false, true, mADD);

        // A pointer has 2 identities:
        // 1. a value in the register file,
        // 2. a key into the Z-table.
        //
        // The high 64 bits ensures the uniqueness of 1.) because
        // it's difficult to prove different expressions don't evaluate
        // to the same pointer subscript.
        //
        // The low 64 bits assist in alias analysis of 2.). The invalidation
        // of pointee values is compartmentized, into each `restrict` pointer
        // declarations, and all other pointers, on the Z-table.
        //
        ret->labor->cookie = RiceFry_Deciph(val1->labor->cookie, PointerPermutingTweak);
        ((uint64_t *)&ret->labor->cookie)[1] = ++meta->nonce;
        ret->labor->cookie = RiceFry_Enciph(ret->labor->cookie, PointerPermutingTweak);

        ret->declspecs = val1->declspecs;
        ret->declarator = val1->declarator;
        return ret;

        TODO( 2026-11-16: Test this pointer arithmetic. );
    }
    else
    {
        ret = TypeAttrVal_Create();
        ret->labor = MetaMacroUnseqArithOp(prod, val1->labor, val2->labor, meta->abi_oracle, meta->ctx_tu, false, true, mADD);
        return ret;
    }
}

TypeAttributedValue_t *MetaMacroSubExpr(lalr_prod_t *prod, dccMeta_t *meta)
{
    // 2026-08-14 TODO: handle pointer operands.

    TypeAttributedValue_t *val1, *val2;
    TypeAttributedValue_t *ret;
    bool p1, p2;

    // `prod->terms[1]` is the operater - a lexical token terminal.
    val1 = (TypeAttributedValue_t *)prod->terms[0].production->value;
    val2 = (TypeAttributedValue_t *)prod->terms[2].production->value;

    p1 = TypeDecaysToPointer(val1->declspecs, val1->declarator, meta);
    p2 = TypeDecaysToPointer(val2->declspecs, val2->declarator, meta);
    if( p1 && p2 )
    {
        TODO( 2026-11-16: Test for pointer type compatibility! );
    }
    else if( p1 != p2 )
    {
        ccDiagnoseError(meta->ctx_tu, "One operand of subtraction is a pointer while the other is not.", spelling_and_site(prod->terms[1].terminal));
        return NULL;
    }

    ret = TypeAttrVal_Create();
    ret->labor = MetaMacroUnseqArithOp(prod, val1->labor, val2->labor, meta->abi_oracle, meta->ctx_tu, false, false, mSUB);
    return ret;
}

TypeAttributedValue_t *MetaMacroMulExpr(lalr_prod_t *prod, dccMeta_t *meta)
{
    TypeAttributedValue_t *val1, *val2;
    TypeAttributedValue_t *ret;

    // `prod->terms[1]` is the operater - a lexical token terminal.
    val1 = (TypeAttributedValue_t *)prod->terms[0].production->value;
    val2 = (TypeAttributedValue_t *)prod->terms[2].production->value;

    ret = TypeAttrVal_Create();
    ret->labor = MetaMacroUnseqArithOp(prod, val1->labor, val2->labor, meta->abi_oracle, meta->ctx_tu, false, true, mMUL);
    return ret;
}

TypeAttributedValue_t *MetaMacroDivExpr(lalr_prod_t *prod, dccMeta_t *meta)
{
    TypeAttributedValue_t *val1, *val2;
    TypeAttributedValue_t *ret;

    // `prod->terms[1]` is the operater - a lexical token terminal.
    val1 = (TypeAttributedValue_t *)prod->terms[0].production->value;
    val2 = (TypeAttributedValue_t *)prod->terms[2].production->value;

    ret = TypeAttrVal_Create();
    ret->labor = MetaMacroUnseqArithOp(prod, val1->labor, val2->labor, meta->abi_oracle, meta->ctx_tu, false, false, mDIV);
    return ret;
}

TypeAttributedValue_t *MetaMacroRemExpr(lalr_prod_t *prod, dccMeta_t *meta)
{
    TypeAttributedValue_t *val1, *val2;
    TypeAttributedValue_t *ret;

    // `prod->terms[1]` is the operater - a lexical token terminal.
    val1 = (TypeAttributedValue_t *)prod->terms[0].production->value;
    val2 = (TypeAttributedValue_t *)prod->terms[2].production->value;

    ret = TypeAttrVal_Create();
    ret->labor = MetaMacroUnseqArithOp(prod, val1->labor, val2->labor, meta->abi_oracle, meta->ctx_tu, true, false, mREM);
    return ret;
}

TypeAttributedValue_t *MetaMacroLShift(lalr_prod_t *prod, dccMeta_t *meta)
{
    TypeAttributedValue_t *val1, *val2;
    TypeAttributedValue_t *ret;

    // `prod->terms[1]` is the operater - a lexical token terminal.
    val1 = (TypeAttributedValue_t *)prod->terms[0].production->value;
    val2 = (TypeAttributedValue_t *)prod->terms[2].production->value;

    ret = TypeAttrVal_Create();
    ret->labor = MetaMacroUnseqArithOp(prod, val1->labor, val2->labor, meta->abi_oracle, meta->ctx_tu, true, false, mLSH);
    return ret;
}

TypeAttributedValue_t *MetaMacroBitAnd(lalr_prod_t *prod, dccMeta_t *meta)
{
    TypeAttributedValue_t *val1, *val2;
    TypeAttributedValue_t *ret;

    // `prod->terms[1]` is the operater - a lexical token terminal.
    val1 = (TypeAttributedValue_t *)prod->terms[0].production->value;
    val2 = (TypeAttributedValue_t *)prod->terms[2].production->value;

    ret = TypeAttrVal_Create();
    ret->labor = MetaMacroUnseqArithOp(prod, val1->labor, val2->labor, meta->abi_oracle, meta->ctx_tu, true, true, mAND);
    return ret;
}

TypeAttributedValue_t *MetaMacroBitOr(lalr_prod_t *prod, dccMeta_t *meta)
{
    TypeAttributedValue_t *val1, *val2;
    TypeAttributedValue_t *ret;

    // `prod->terms[1]` is the operater - a lexical token terminal.
    val1 = (TypeAttributedValue_t *)prod->terms[0].production->value;
    val2 = (TypeAttributedValue_t *)prod->terms[2].production->value;

    ret = TypeAttrVal_Create();
    ret->labor = MetaMacroUnseqArithOp(prod, val1->labor, val2->labor, meta->abi_oracle, meta->ctx_tu, true, true, mOR);
    return ret;
}

TypeAttributedValue_t *MetaMacroXOR(lalr_prod_t *prod, dccMeta_t *meta)
{
    TypeAttributedValue_t *val1, *val2;
    TypeAttributedValue_t *ret;

    // `prod->terms[1]` is the operater - a lexical token terminal.
    val1 = (TypeAttributedValue_t *)prod->terms[0].production->value;
    val2 = (TypeAttributedValue_t *)prod->terms[2].production->value;

    ret = TypeAttrVal_Create();
    ret->labor = MetaMacroUnseqArithOp(prod, val1->labor, val2->labor, meta->abi_oracle, meta->ctx_tu, true, true, mXOR);
    return ret;
}
