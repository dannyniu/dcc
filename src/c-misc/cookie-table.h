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

    // 2026-11-16:
    // There are 2 kinds of non-random cookies:
    // 1. pre-padded cookies - these would go through `RiceFry_MPad`,
    // 2. certain tweaks - these go to the `tweak` parameters RiceFry functions.
    //
    // Only non-random cookies are eligible for `cookie_type`,
    // and there shall be 3 nul bytes at position 12 thru 14 inclusive
    // for integrity validation, to prove they're not pseudo-random cookies.

    // Re-noted 2026-11-25, was `cookie_type_hash_tweak`:
    // Placed on tweaks. The tweak payload contains one of the opcodes
    // from the "c-misc/mini.h" header.
    cookie_type_opcode_tweak,

    // Added 2026-11-28:
    // TODO: describe me and document this.
    cookie_type_tydecl_tweak,

    // Added 2026-11-16:
    // Placed on tweaks, to tweak pre-padded cookies.
    // Tweak payload contains bits for domain separation.
    cookie_type_domlabel,

    // Added 2026-11-26:
    // Placed on tweaks. Payload contains `offsetof(aggr,field)`.
    cookie_type_memberid,

    // Placed on pre-padded cookies with constant literal payloads.
    cookie_type_constlit,

    // Similar to 'constlit', except for instruction immediate value
    // payloads synthesized by the compiler.
    cookie_type_synthimm,

    // Placed on pre-padded cookies.
    // leaf nodes that aren't 'safe' in the HTTP sense of the term. e.g.:
    // - loads from `volatile`s.
    // - return value of non-[[unsequenced]] function calls.
    cookie_type_distinct,

    // Placed on pre-padded cookies.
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
