/* DannyNiu/NJF, 2026-08-23. Public Domain. */

#include "c-semantics.errchk.bits.h"

// Binary Arithmetic Expressions (Partially Implemented 2026-10-16).

X( addexpr_add,

   VarDecls, (mInstr_t **dish = (mInstr_t **)&node->value;),
   ProbeActions, (
       OpTerm(0) OpTerm(2)
       *dish = MetaInstrADD(node, ctx->abi_oracle, ctx->ctx_tu);
       if( ++ *CookieTable_pEntry(&ctx->consumer_stats, &dish[0]->cookie) > 1 ) dish[0]->reuseCandidate = true; ),

   Exhalation, (BinaryOperation_Exhalation(node, ctx, operand_index)),
    )

X( addexpr_subtract,

   VarDecls, (mInstr_t **dish = (mInstr_t **)&node->value;),
   ProbeActions, (
       OpTerm(0) OpTerm(2)
       *dish = MetaInstrSUB(node, ctx->abi_oracle, ctx->ctx_tu);
       if( ++ *CookieTable_pEntry(&ctx->consumer_stats, &dish[0]->cookie) > 1 ) dish[0]->reuseCandidate = true; ),

   Exhalation, (BinaryOperation_Exhalation(node, ctx, operand_index)),
    )

X( mulexpr_multiply,

   VarDecls, (mInstr_t **dish = (mInstr_t **)&node->value;),
   ProbeActions, (
       OpTerm(0) OpTerm(2)
       *dish = MetaInstrMUL(node, ctx->abi_oracle, ctx->ctx_tu);
       if( ++ *CookieTable_pEntry(&ctx->consumer_stats, &dish[0]->cookie) > 1 ) dish[0]->reuseCandidate = true; ),

   Exhalation, (BinaryOperation_Exhalation(node, ctx, operand_index)),
    )

X( mulexpr_divide,

   VarDecls, (mInstr_t **dish = (mInstr_t **)&node->value;),
   ProbeActions, (
       OpTerm(0) OpTerm(2)
       *dish = MetaInstrDIV(node, ctx->abi_oracle, ctx->ctx_tu);
       if( ++ *CookieTable_pEntry(&ctx->consumer_stats, &dish[0]->cookie) > 1 ) dish[0]->reuseCandidate = true; ),

   Exhalation, (BinaryOperation_Exhalation(node, ctx, operand_index)),
    )

X( mulexpr_remainder,

   VarDecls, (mInstr_t **dish = (mInstr_t **)&node->value;),
   ProbeActions, (
       OpTerm(0) OpTerm(2)
       *dish = MetaInstrREM(node, ctx->abi_oracle, ctx->ctx_tu);
       if( ++ *CookieTable_pEntry(&ctx->consumer_stats, &dish[0]->cookie) > 1 ) dish[0]->reuseCandidate = true; ),

   Exhalation, (BinaryOperation_Exhalation(node, ctx, operand_index)),
    )

// Integer Literals (Work-In-Progress 2026-10-16).

X( const_binlit,

   VarDecls, (mInstr_t **dish = (mInstr_t **)&node->value;),
   ProbeActions, (
       *dish = MetaInstrIMM(node->terms[0].terminal, ctx->abi_oracle, ctx->ctx_tu);
       if( ++ *CookieTable_pEntry(&ctx->consumer_stats, &dish[0]->cookie) > 1 ) dish[0]->reuseCandidate = true; ),

   Exhalation, (TerminalLeaf_Exhalation(node, ctx, operand_index)),
    )

X( const_octlit,

   VarDecls, (mInstr_t **dish = (mInstr_t **)&node->value;),
   ProbeActions, (
       *dish = MetaInstrIMM(node->terms[0].terminal, ctx->abi_oracle, ctx->ctx_tu);
       if( ++ *CookieTable_pEntry(&ctx->consumer_stats, &dish[0]->cookie) > 1 ) dish[0]->reuseCandidate = true; ),

   Exhalation, (TerminalLeaf_Exhalation(node, ctx, operand_index)),
    )

X( const_declit,

   VarDecls, (mInstr_t **dish = (mInstr_t **)&node->value;),
   ProbeActions, (
       *dish = MetaInstrIMM(node->terms[0].terminal, ctx->abi_oracle, ctx->ctx_tu);
       if( ++ *CookieTable_pEntry(&ctx->consumer_stats, &dish[0]->cookie) > 1 ) dish[0]->reuseCandidate = true; ),

   Exhalation, (TerminalLeaf_Exhalation(node, ctx, operand_index)),
    )

X( const_hexlit,

   VarDecls, (mInstr_t **dish = (mInstr_t **)&node->value;),
   ProbeActions, (
       *dish = MetaInstrIMM(node->terms[0].terminal, ctx->abi_oracle, ctx->ctx_tu);
       if( ++ *CookieTable_pEntry(&ctx->consumer_stats, &dish[0]->cookie) > 1 ) dish[0]->reuseCandidate = true; ),

   Exhalation, (TerminalLeaf_Exhalation(node, ctx, operand_index)),
    )
