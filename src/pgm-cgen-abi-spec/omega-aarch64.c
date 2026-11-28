/* DannyNiu/NJF, 2026-08-30. Public Domain. */

#include "omega-supported.h"

static omega_type_desc_t aarch64_types_desc_defs[] =
{
    [mVoid]     = { .desc_size = sizeof(omega_type_desc_t) },
    [mNullPtrT] = { .desc_size = sizeof(omega_type_desc_t), .size = 8, .align = 8 },
    [mBool]     = { .desc_size = sizeof(omega_type_desc_t), .size = 1, .align = 1 },
    [mChar]     = { .desc_size = sizeof(omega_type_desc_t), .size = 1, .align = 1 },
    [miChar]    = { .desc_size = sizeof(omega_type_desc_t), .size = 1, .align = 1 },
    [muChar]    = { .desc_size = sizeof(omega_type_desc_t), .size = 1, .align = 1 },
    [miShort]   = { .desc_size = sizeof(omega_type_desc_t), .size = 2, .align = 2 },
    [muShort]   = { .desc_size = sizeof(omega_type_desc_t), .size = 2, .align = 2 },
    [miInt]     = { .desc_size = sizeof(omega_type_desc_t), .size = 4, .align = 4 },
    [muInt]     = { .desc_size = sizeof(omega_type_desc_t), .size = 4, .align = 4 },
    [miLong]    = { .desc_size = sizeof(omega_type_desc_t), .size = 8, .align = 8 },
    [muLong]    = { .desc_size = sizeof(omega_type_desc_t), .size = 8, .align = 8 },
    [miLlong]   = { .desc_size = sizeof(omega_type_desc_t), .size = 8, .align = 8 },
    [muLlong]   = { .desc_size = sizeof(omega_type_desc_t), .size = 8, .align = 8 },

    [mPointer]  = { .desc_size = sizeof(omega_type_desc_t), .size = 8, .align = 8 },

    [mfFloat]   = { .desc_size = sizeof(omega_type_desc_t), .size = 4, .align = 4 },
    [mfDouble]  = { .desc_size = sizeof(omega_type_desc_t), .size = 8, .align = 8 },
    [mfLdouble] = { .desc_size = sizeof(omega_type_desc_t), .size = 16, .align = 16 },

    {}
};

static omega_type_desc_t *aarch64_type_desc[] =
{
    aarch64_types_desc_defs + 0,
    aarch64_types_desc_defs + 1,
    aarch64_types_desc_defs + 2,
    aarch64_types_desc_defs + 3,
    aarch64_types_desc_defs + 4,
    aarch64_types_desc_defs + 5,
    aarch64_types_desc_defs + 6,
    aarch64_types_desc_defs + 7,
    aarch64_types_desc_defs + 8,
    aarch64_types_desc_defs + 9,
    aarch64_types_desc_defs + 10,
    aarch64_types_desc_defs + 11,
    aarch64_types_desc_defs + 12,
    aarch64_types_desc_defs + 13,
    aarch64_types_desc_defs + 14,
    aarch64_types_desc_defs + 15,
    aarch64_types_desc_defs + 16,
    aarch64_types_desc_defs + 17,
    NULL,
};

typedef struct aarch64_register_allocator aarch64_register_allocator_t;

#define GPR_CNT 32
#define SIMD_CNT 32

struct aarch64_register_allocator {
    omega_register_allocator_t base;

    register_file_entry_t GPR[GPR_CNT];
    register_file_entry_t SIMD[SIMD_CNT];
};

static regid_t aarch64_cookie2regid(
    aarch64_register_allocator_t *ctx, mInstr_t *dish)
{
    if( dish->type == mVoid )
    {
        return 0;
    }

    if( dish->type <= mPointer )
    {
        int i;
        for(i=0; i<GPR_CNT; i++)
        {
            if( memcmp(&dish->cookie, &ctx->GPR[i].value_current, ZSALT_LEN) )
                continue;

            return (ctx->GPR[i].regid & 0xffff) | (aarch64_type_desc[dish->type]->size << 16);
        }
    }
    else if( dish->type <= mfLdouble )
    {
        int i;
        for(i=0; i<SIMD_CNT; i++)
        {
            if( memcmp(&dish->cookie, &ctx->SIMD[i].value_current, ZSALT_LEN) )
                continue;

            return (ctx->SIMD[i].regid & 0xffff) | (aarch64_type_desc[dish->type]->size << 16);
        }
    }

    return 0;
}

static cookie_t aarch64_getregcookie(
    aarch64_register_allocator_t *ctx, regid_t regid)
{
    regid &= 0xffff;
    if( regid > GPR_CNT + SIMD_CNT ) return (cookie_t){};

    if( regid >= GPR_CNT )
        return ctx->SIMD[regid - GPR_CNT].value_current;

    return ctx->GPR[regid].value_current;
}

static int aarch64_setregcookie(
    aarch64_register_allocator_t *ctx, regid_t regid, mInstr_t *dish)
{
    regid &= 0xffff;
    if( regid > GPR_CNT + SIMD_CNT ) return s2_access_error;

    if( regid >= GPR_CNT )
        memcpy(&ctx->SIMD[regid - GPR_CNT].value_current,
               &dish->cookie, ZSALT_LEN);

    else
        memcpy(&ctx->GPR[regid].value_current,
               &dish->cookie, ZSALT_LEN);

    return s2_access_success;
}

static void aarch64_markregister(
    aarch64_register_allocator_t *ctx, regid_t regid)
{
    regid &= 0xffff;
    if( regid > GPR_CNT + SIMD_CNT ) return;

    if( regid >= GPR_CNT )
    {
        ctx->SIMD[regid - GPR_CNT].mark = 1;
    }
    else ctx->GPR[regid].mark = 1;
}

static regid_t aarch64_getavailable(
    aarch64_register_allocator_t *ctx, mInstr_t *dish)
{
    if( dish->type == mVoid )
    {
        return -1;
    }

    if( dish->type <= mPointer )
    {
        int i;
        for(i=0; i<GPR_CNT; i++)
        {
            if( ctx->GPR[i].mark )
                continue;

            return (ctx->GPR[i].regid & 0xffff) | (aarch64_type_desc[dish->type]->size << 16);
        }
    }
    else if( dish->type <= mfLdouble )
    {
        int i;
        for(i=0; i<SIMD_CNT; i++)
        {
            if( ctx->SIMD[i].mark )
                continue;

            return (ctx->SIMD[i].regid & 0xffff) | (aarch64_type_desc[dish->type]->size << 16);
        }
    }

    return 0;
}

static void aarch64_clearallmarks(
    aarch64_register_allocator_t *ctx, omega_regset_t regset)
{
    int ri;

    for(ri=9; ri<=15; ri++)
        ctx->GPR[ri].mark = 0;

    for(ri=16; ri<=31; ri++)
        ctx->SIMD[ri].mark = 0;

    if( regset & omega_regset_callee_saved_GPR )
        for(ri=19; ri<=28; ri++)
            ctx->GPR[ri].mark = 0;

    if( regset & omega_regset_callee_saved_FPR )
        for(ri=8; ri<=15; ri++)
            ctx->SIMD[ri].mark = 0;
}

static void aarch64_initregalloc(
    aarch64_register_allocator_t *ctx, omega_regset_t regset)
{
    int ri;

    memset(ctx, 0, sizeof(*ctx));

    assert( GPR_CNT == 32 && SIMD_CNT == 32);
    for(ri=0; ri<32; ri++)
    {
        ctx->GPR[ri].regid = ri + 0x80000;
        ctx->SIMD[ri].regid = ri + 0x100020;
        ctx->GPR[ri].mark = ctx->SIMD[ri].mark = 1;
    }

    aarch64_clearallmarks(ctx, regset);

    ctx->base.initregalloc = (omega_initregalloc_t)aarch64_initregalloc;

    ctx->base.cookie2regid = (omega_cookie2regid_t)aarch64_cookie2regid;
    ctx->base.getregcookie = (omega_getregcookie_t)aarch64_getregcookie;
    ctx->base.setregcookie = (omega_setregcookie_t)aarch64_setregcookie;

    ctx->base.markregister = (omega_markregister_t)aarch64_markregister;
    ctx->base.getavailable = (omega_getavailable_t)aarch64_getavailable;
    ctx->base.clearallmarks = (omega_clearallmarks_t)aarch64_clearallmarks;

    ctx->base.intersect = NULL; // 2026-09-25 TODO: Implement it!
    ctx->base.invalidate = NULL; // 2026-10-07 TODO: Implement it!
}

static aarch64_register_allocator_t *aarch64_regalloc_create()
{
    aarch64_register_allocator_t *ret = calloc(1, sizeof(aarch64_register_allocator_t));
    aarch64_initregalloc(ret, 0);
    return ret;
}

static void aarch64_aggregate_type_mapreduce_func(
    int misc,
    dcc_tydecl_info_t *lr,
    dcc_tydecl_info_t *nt)
{
    // Map.
    if( nt->machine_specific1 )
    {
        // If it's already carrying an HFA classification,
        // don't change it at this step.
    }
    else
    {
        nt->machine_specific1 =
            ((nt->type <= mPointer || nt->type >= mfLdouble) ?
             -1 : // Integer types don't spontaneously form HVA.
             (int64_t)nt->type * 65536  +
             nt->size / aarch64_type_desc[ nt->type ]->size );
    }

    if( nt->machine_specific1 % 65536 > 4 )
        // AAPCS64 says HFA has at most 4 uniquely addressable units.
        nt->machine_specific1 = -1;

    if( lr && nt->machine_specific1 != (uint64_t)-1 )
    {
        // Reduce.
        short t1 = lr->machine_specific1 / 65536, t2 = nt->machine_specific1 / 65536;
        // The counting from the previous clause is one-based,
        // the total number of uniquely addressable member
        // must be less than or equal to 4.

        if( t1 == t2 || // type homogeneity test.
            lr->machine_specific1 == 0 ) // initializedness test.
        {
            // struct(1) or union(2): take the size (accumulated so far) from `lr->size`.
            if( misc == 1 || misc == 2 ) lr->machine_specific1 = lr->size;
            else TODO( 2026-11-27: No implementation..? );

            if( lr->machine_specific1 != (uint64_t)-1 )
                lr->machine_specific1 /= aarch64_type_desc[ t2 ]->size;
        }
        else lr->machine_specific1 = -1;

        if( lr->machine_specific1 != (uint64_t)-1 )
            lr->machine_specific1 += (int64_t)t2 * 65536;

        if( lr->machine_specific1 % 65536 > 4 )
            // AAPCS64 says HFA has at most 4 uniquely addressable units.
            lr->machine_specific1 = -1;
    }
    else
        lr->machine_specific1 = -1;
}

typedef struct aarch64_func_args_placer aarch64_func_args_placer_t;
struct aarch64_func_args_placer {
    omega_func_args_placer_t base;

    lalr_prod_t *specifier;
    lalr_prod_t *declarator;

    regid_t NGRN;
    regid_t NSRN;
    regid_t NPRN; // 2026-10-23: currently unsupported.
    regid_t NSAA;
};

static int aarch64_supply_prototype(
    aarch64_func_args_placer_t *ctx,
    lalr_prod_t *specifier,
    lalr_prod_t *declarator)
{
    if( ctx->specifier ) s2obj_release(ctx->specifier->pobj);
    if( ctx->declarator ) s2obj_release(ctx->declarator->pobj);
    ctx->specifier = specifier;
    ctx->declarator = declarator;
    if( ctx->specifier ) s2obj_retain(ctx->specifier->pobj);
    if( ctx->declarator ) s2obj_retain(ctx->declarator->pobj);
    return 0;
}


dccOmega_t OmegaAArch64 = {
    .char_is_signed = false,
    .stack_align = 16,
    .types_descs = aarch64_type_desc,
    .aggregate_type_mapreduce = aarch64_aggregate_type_mapreduce_func,
    .create_register_allocator_ctx = (create_register_allocator_ctx_func)aarch64_regalloc_create,
};
