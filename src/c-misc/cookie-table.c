/* DannyNiu/NJF, 2026-08-08. Public Domain */

#include "cookie-table.h"

uint8_t zsalt[ZSALT_LEN] = {0};

cookie_t CookieXor(cookie_t a, cookie_t b)
{
    unsigned i;
    for(i=0; i<sizeof(a.cookie_bits); i++)
        a.cookie_bits[i] ^= b.cookie_bits[i];
    a.cookie_type ^= b.cookie_type;
    return a;
}

void CookieTable_Destroy(CookieTable *tab)
{
    int i;
    for(i=0; i<256; i++)
    {
        if( tab->entries[i].subtable )
        {
            assert( tab->entries[i].info == 0 );
            CookieTable_Destroy(tab->entries[i].subtable);
            free(tab->entries[i].subtable);
        }
    }
    memset(tab, 0, sizeof(CookieTable));
}

intptr_t *CookieTable_pEntry(CookieTable *root, const void *cookie)
{
    int level = 0;
    const uint8_t *cptr = cookie;
    CookieTable *tab = root, *tmp;

    while( true )
    {
        assert( level + 1 < 16 );

        // available entry, fill cookie first.
        if( tab->entries[ cptr[level] ].info == 0 &&
            !tab->entries[ cptr[level] ].subtable )
            memcpy(&tab->entries[ cptr[level] ].cookie, cookie, 16);

        // cookie matches, this is the entry.
        if( memcmp(cookie, &tab->entries[ cptr[level] ].cookie, 16) == 0 )
            return &tab->entries[ cptr[level] ].info;

        // already-resolved collision, continue.
        if( (tmp = tab->entries[ cptr[level] ].subtable) )
        {
            tab = tmp;
            level ++;
            continue;
        }

        // try to resolve collision.
        tmp = calloc(1, sizeof(CookieTable));
        assert( tmp );

        memcpy(tmp->entries + cptr[level+1],
               tab->entries + cptr[level],
               sizeof(struct CookieTableEntry));

        memset(tab->entries + cptr[level], 0,
               sizeof(struct CookieTableEntry));
        tab->entries[ cptr[level] ].subtable = tmp;

        level ++;
        continue;
    }
}

static inline uint32_t rotl(uint32_t a, int s)
{
    return (a << s) | (a >> (32 - s));
}

uint32_t RiceFry(uint32_t u, uint32_t v, uint32_t w, uint32_t c)
{
    register uint32_t x, y, z;

    x = rotl(u, 3) + (v & w);
    y = rotl(v, 8) + (u & w);
    z = rotl(w, 9) + (u & v);

    u = rotl(x, 13) ^ (y + z);
    v = rotl(y, 16) ^ (x + z);
    w = rotl(z, 19) ^ (x + y);

    return (x ^ y ^ z) ^ (u + v + w + c);
}

#include <s2dict.h>
#define GOLDEN_RATIO 0x93e77900

static cookie_t RiceFryEnc(cookie_t x, char funcname[4], int reverse, int klen, const uint8_t key[klen])
{
    int i;
    uint32_t *X = (uint32_t *)&x;

    if( !reverse )
    {
        for(i=0; i<4; i++)
        {
            X[i & 3] ^= RiceFry(
                X[(i + 1) & 3],
                X[(i + 2) & 3],
                X[(i + 3) & 3],
                GOLDEN_RATIO | funcname[i]);
        }

        for(i=0; i<klen; i++)
        {
            X[i & 3] ^= RiceFry(
                X[(i + 1) & 3],
                X[(i + 2) & 3],
                X[(i + 3) & 3],
                GOLDEN_RATIO | key[i]);
        }

        for(i=0; i<4; i++)
        {
            X[i & 3] ^= RiceFry(
                X[(i + 1) & 3],
                X[(i + 2) & 3],
                X[(i + 3) & 3],
                GOLDEN_RATIO | funcname[i]);
        }
    }
    else
    {
        for(i=4; i-->0; )
        {
            X[i & 3] ^= RiceFry(
                X[(i + 1) & 3],
                X[(i + 2) & 3],
                X[(i + 3) & 3],
                GOLDEN_RATIO | funcname[i]);
        }

        for(i=klen; i-->0; )
        {
            X[i & 3] ^= RiceFry(
                X[(i + 1) & 3],
                X[(i + 2) & 3],
                X[(i + 3) & 3],
                GOLDEN_RATIO | key[i]);
        }

        for(i=4; i-->0; )
        {
            X[i & 3] ^= RiceFry(
                X[(i + 1) & 3],
                X[(i + 2) & 3],
                X[(i + 3) & 3],
                GOLDEN_RATIO | funcname[i]);
        }
    }

    return x;
}

cookie_t RiceFry_MPad(cookie_t x)
{
    return RiceFryEnc(x, "mpad", false, S2_DICT_HASH_MAX, s2dict_siphash_key);
}

cookie_t RiceFry_Enciph(cookie_t x, cookie_t tweak)
{
    x = CookieXor(x, tweak);
    x = RiceFryEnc(CookieXor(x, tweak), "ciph", false, S2_DICT_HASH_MAX, s2dict_siphash_key);
    return CookieXor(x, tweak);
}

cookie_t RiceFry_Deciph(cookie_t x, cookie_t tweak)
{
    x = CookieXor(x, tweak);
    x = RiceFryEnc(CookieXor(x, tweak), "ciph", true, S2_DICT_HASH_MAX, s2dict_siphash_key);
    return CookieXor(x, tweak);
}

cookie_t RiceFry_BinOp(cookie_t a, cookie_t b, short opcode, bool is_commutative)
{
    cookie_t tweak;
    short *T = (void *)&tweak;
    uint16_t *A = (void *)&a, *B = (void *)&b;
    size_t i;

    *T = opcode;
    tweak.cookie_type = cookie_type_opcode_tweak;

    a = RiceFry_Enciph(a, tweak);
    b = RiceFry_Deciph(b, tweak);

    for(i=0; i*sizeof(uint16_t)<sizeof(cookie_t); i+=sizeof(uint16_t))
    {
        A[i] = is_commutative ? A[i] + B[i] : A[i] - B[i];
    }
    return a;
}

cookie_t RiceFry_BinOpUndo(cookie_t a, cookie_t b, short opcode, bool is_commutative)
{
    cookie_t tweak;
    short *T = (void *)&tweak;
    uint16_t *A = (void *)&a, *B = (void *)&b;
    size_t i;

    *T = opcode;
    tweak.cookie_type = cookie_type_opcode_tweak;

    b = RiceFry_Enciph(b, tweak);

    for(i=0; i*sizeof(uint16_t)<sizeof(cookie_t); i+=sizeof(uint16_t))
    {
        A[i] = is_commutative ? A[i] - B[i] : A[i] + B[i];
    }

    a = RiceFry_Deciph(a, tweak);
    return a;
}
