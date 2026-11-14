/* DannyNiu/NJF, 2026-08-08. Public Domain */

#ifndef c_misc_cookie_table_h
#define c_misc_cookie_table_h 1

#include "../common.h"

#define ZSALT_LEN 16
extern uint8_t zsalt[ZSALT_LEN];

// Complete type, can be declared on-stack.
typedef struct CookieTable CookieTable;

// Complete type. `memcmp`-able.
typedef struct {
    uint8_t cookie_bits[15];
    uint8_t cookie_type;
} cookie_t;

static const cookie_t NulCookie = {};

cookie_t CookieXor(cookie_t a, cookie_t b);

// See "plan-2026-08-01.md" (or later document(s)).
enum {
    // in one sense, the cookie value is an/the invalid one.
    // in another sense, this is the 'uninitialized' value.
    cookie_type_invalid = 0,

    // deterministically hashed from operands - i.e. branch nodes.
    //
    // 2026-10-23 Note on this:
    // A set of pseudo-random permutations are being devised,
    // with the intent that they be more capable at identifying the
    // values in registers - bulk of the optimizations that're
    // right now viable, revolves around elimination of redundant
    // loads, stores, and computations.
    //- cookie_type_hashed, <-- was known by this name.
    // A (pseudo-)cookie of this type has its leading bytes written an
    // integer of the rank `short` , with the value of one of the opcodes
    // from the "c-misc/mini.h" header.
    cookie_type_hash_tweak,

    // 2026-10-23 TODO:
    // The rules of hashing of the rest of these cookie types
    // are to be specified/changed.

    // hashed from constant literal sources - i.e. leaf nodes.
    cookie_type_constlit,

    // leaf nodes that aren't 'safe' in the HTTP sense of the term. e.g.:
    // - loads from `volatile`s.
    // - return value of function calls.
    cookie_type_distinct,

    // an external declaration symbol to be relocated.
    cookie_type_relocsym,
};

// default-initialized (i.e. all-zero, `calloc`'d).
struct CookieTableEntry
{
    cookie_t cookie;

    // info>0, subtable==nullptr:
    // info contains stats for the cookie.
    //
    // info==0, subtable==nullptr:
    // entry is available.
    //
    // info==0, subtable!=nullptr:
    // there had been collision, consult subtable.
    intptr_t info;
    CookieTable *subtable;
};

struct CookieTable {
    struct CookieTableEntry entries[256];
};

// Just destroy content, doesn't do the freeing.
void CookieTable_Destroy(CookieTable *tab);

// Returns the memory location that keeps the stat of the cookie.
// This location may be moved on subsequent calls, but its value will be preserevd.
intptr_t *CookieTable_pEntry(CookieTable *root, const void *cookie);

// 2026-10-19:
// Everything below are of whimsical utility.

uint32_t RiceFry(uint32_t u, uint32_t v, uint32_t w, uint32_t c);
cookie_t RiceFry_MPad(cookie_t x);
cookie_t RiceFry_Enciph(cookie_t x, cookie_t tweak);
cookie_t RiceFry_Deciph(cookie_t x, cookie_t tweak);
cookie_t RiceFry_BinOp(cookie_t a, cookie_t b, short opcode, bool is_commutative);
cookie_t RiceFry_BinOpUndo(cookie_t a, cookie_t b, short opcode, bool is_commutative);

#endif // c_misc_cookie_table_h
