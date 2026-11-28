/* DannyNiu/NJF, 2026-08-23. Public Domain. */

#include "c-semantics.errchk.bits.h"

// Binary Arithmetic Expressions (Partially Implemented 2026-10-16).

X( addexpr_add,

   VarDecls, (
       TypeAttributedValue_t **dish = (TypeAttributedValue_t **)&node->value;
       ),

   ProbeActions, (
       OpTerm(0); OpTerm(2);
       *dish = MetaMacroAddExpr(node, ctx);
       ),

   Exhalation, (BinaryOperation_Exhalation(node, ctx, operand_index)),
    )

X( addexpr_subtract,

   VarDecls, (
       TypeAttributedValue_t **dish = (TypeAttributedValue_t **)&node->value;
       ),

   ProbeActions, (
       OpTerm(0); OpTerm(2);
       *dish = MetaMacroSubExpr(node, ctx);
       ),

   Exhalation, (BinaryOperation_Exhalation(node, ctx, operand_index)),
    )

X( mulexpr_multiply,

   VarDecls, (
       TypeAttributedValue_t **dish = (TypeAttributedValue_t **)&node->value;
       ),

   ProbeActions, (
       OpTerm(0); OpTerm(2);
       *dish = MetaMacroMulExpr(node, ctx);
       ),

   Exhalation, (BinaryOperation_Exhalation(node, ctx, operand_index)),
    )

X( mulexpr_divide,

   VarDecls, (
       TypeAttributedValue_t **dish = (TypeAttributedValue_t **)&node->value;
       ),

   ProbeActions, (
       OpTerm(0); OpTerm(2);
       *dish = MetaMacroDivExpr(node, ctx);
       ),

   Exhalation, (BinaryOperation_Exhalation(node, ctx, operand_index)),
    )

X( mulexpr_remainder,

   VarDecls, (
       TypeAttributedValue_t **dish = (TypeAttributedValue_t **)&node->value;
       ),

   ProbeActions, (
       OpTerm(0); OpTerm(2);
       *dish = MetaMacroRemExpr(node, ctx);
       ),

   Exhalation, (BinaryOperation_Exhalation(node, ctx, operand_index)),
    )

X( shiftexpr_lshift,

   VarDecls, (
       TypeAttributedValue_t **dish = (TypeAttributedValue_t **)&node->value;
       ),

   ProbeActions, (
       OpTerm(0); OpTerm(2);
       *dish = MetaMacroLShift(node, ctx);
       ),

   Exhalation, (BinaryOperation_Exhalation(node, ctx, operand_index)),
    )

X( shiftexpr_rshift,

   VarDecls, (
       TypeAttributedValue_t **dish = (TypeAttributedValue_t **)&node->value;
       ),

   ProbeActions, (
       OpTerm(0); OpTerm(2); TODO( 2026-11-16. );
       *dish = MetaMacroLShift(node, ctx);
       ),

   Exhalation, (BinaryOperation_Exhalation(node, ctx, operand_index)),
    )

X( bitand_bitand,

   VarDecls, (
       TypeAttributedValue_t **dish = (TypeAttributedValue_t **)&node->value;
       ),

   ProbeActions, (
       OpTerm(0); OpTerm(2);
       *dish = MetaMacroBitAnd(node, ctx);
       ),

   Exhalation, (BinaryOperation_Exhalation(node, ctx, operand_index)),
    )

X( bitxor_bitxor,

   VarDecls, (
       TypeAttributedValue_t **dish = (TypeAttributedValue_t **)&node->value;
       ),

   ProbeActions, (
       OpTerm(0); OpTerm(2);
       *dish = MetaMacroXOR(node, ctx);
       ),

   Exhalation, (BinaryOperation_Exhalation(node, ctx, operand_index)),
    )

X( bitor_bitor,

   VarDecls, (
       TypeAttributedValue_t **dish = (TypeAttributedValue_t **)&node->value;
       ),

   ProbeActions, (
       OpTerm(0); OpTerm(2);
       *dish = MetaMacroBitOr(node, ctx);
       ),

   Exhalation, (BinaryOperation_Exhalation(node, ctx, operand_index)),
    )


// Integer Literals (Work-In-Progress 2026-10-16).

X( const_binlit,

   VarDecls, (
       TypeAttributedValue_t **dish = (TypeAttributedValue_t **)&node->value;
       ),

   ProbeActions, (
       *dish = MetaMacroIMM_NumLitFE(node->terms[0].terminal, ctx);
       ),

   Exhalation, (TerminalLeaf_Exhalation(node, ctx, operand_index)),
    )

X( const_octlit,

   VarDecls, (
       TypeAttributedValue_t **dish = (TypeAttributedValue_t **)&node->value;
       ),

   ProbeActions, (
       *dish = MetaMacroIMM_NumLitFE(node->terms[0].terminal, ctx);
       ),

   Exhalation, (TerminalLeaf_Exhalation(node, ctx, operand_index)),
    )

X( const_declit,

   VarDecls, (
       TypeAttributedValue_t **dish = (TypeAttributedValue_t **)&node->value;
       ),

   ProbeActions, (
       *dish = MetaMacroIMM_NumLitFE(node->terms[0].terminal, ctx);
       ),

   Exhalation, (TerminalLeaf_Exhalation(node, ctx, operand_index)),
    )

X( const_hexlit,

   VarDecls, (
       TypeAttributedValue_t **dish = (TypeAttributedValue_t **)&node->value;
       ),

   ProbeActions, (
       *dish = MetaMacroIMM_NumLitFE(node->terms[0].terminal, ctx);
       ),

   Exhalation, (TerminalLeaf_Exhalation(node, ctx, operand_index)),
    )


/* Local Variables: */
/* c-macro-names-with-semicolon: ("X") */
/* End: */
