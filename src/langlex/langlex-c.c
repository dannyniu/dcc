/* DannyNiu/NJF, 2024-12-26. Public Domain. */

#include <librematch.h>
#include "langlex-c.h"

#define LEX_ENUM(e) { .enumerant = e, .str = #e },
const struct lex_enum_strtab langlex_token_strtab[] = {
#include "langlex-c-def.inc"
    { 0, NULL },
};
#undef LEX_ENUM

#define Identifier "[_[:alpha:]][_[:alnum:]]*"
#define BinDigitSeq "[01]('?[01])*"
#define OctDigitSeq "[0-7]('?[0-7])*"
#define DecDigitSeq "[0-9]('?[0-9])*"
#define HexDigitSeq "[0-9a-z]('?[0-9a-z])*"

#define DecFracLit "(("DecDigitSeq")?[.]"DecDigitSeq"|"DecDigitSeq"[.])"
#define HexFracLit "(("HexDigitSeq")?[.]"HexDigitSeq"|"HexDigitSeq"[.])"

#define FpSuffixOpt "([fl][ij]?|[ij][fl]?)?"
#define IntSuffixOpt "(ull?|ll?u)?"

#define EscSeq "\\\\([\\\"\'?abfnrtv]|[0-7]{1,3}|o\\{[0-7]+\\}|x[0-9A-Fa-f]+|x\\{[0-9A-Fa-f]+\\})"

lex_elem_t CLexElems[] = {
    { .pattern = "(u8|[uUL])?\'([^\\\']|"EscSeq")*\'",
      .cflags = LIBREG_EXTENDED, .completion = langlex_charlit },
    { .pattern = "(u8|[uUL])?\"([^\\\"]|"EscSeq")*\"",
      .cflags = LIBREG_EXTENDED, .completion = langlex_strlit },

    { .pattern =
      // 2026-07-25: Not yet included: _Atomic, _Decimal*, (_T|t)hread_local
      "alignas|alignof|_Alignas|_Alignof|sizeof|_Countof|"
      "auto|bool|_Bool|struct|union|enum|true|false|nullptr|"
      "void|char|short|int|long|float|double|signed|unsigned|_Generic|_Imaginary|"
      "static_assert|_Static_assert|typeof(_unqual)?|"
      "return|break|continue|switch|case|default|"
      "if|else|while|do|for|goto|_Noreturn|"
      "extern|static|typedef|inline|register|const(expr)?|volatile|restrict",
      .cflags = LIBREG_EXTENDED, .completion = langlex_keyword },

    { .pattern = "/\\*([^*]|\\*[^/])*\\*/",
      .cflags = LIBREG_EXTENDED,
      .completion = langlex_comment },

    { .pattern = "//[^\n]*(\n|$)",
      .cflags = LIBREG_EXTENDED,
      .completion = langlex_comment },

    { .pattern = Identifier, .cflags = LIBREG_EXTENDED,
      .completion = langlex_identifier },

    { .pattern = "\\.?[0-9]('?[_0-9a-zA-Z]|[eEpP][-+]|\\.)*",
      .cflags = LIBREG_EXTENDED,
      .completion = langlex_ppnum },

    { .pattern =
      "%:%:|\\.{3,3}|(<<|>>|[-*/%+&^|])=|->|"
      "[+][+]|--|<<|>>|[<>=!]=|&&|[|][|]|::|"
      "##|<:|:>|<%|%>|%:|"
      "[[.].][.[.](){}.&*+[.-.]~!/%<>\\^|?:;=,#]",
      .cflags = LIBREG_EXTENDED, .completion = langlex_punct },

    // 2026-07-19 retro note for 2026-07-06:
    // angle-bracket form of {__has_}{include,embed}
    // needs such special treatment.
    // this is a completion with the lowest priority.
    { .pattern = ".",
      .cflags = LIBREG_EXTENDED,
      .completion = langlex_invalid },

    {},
};

lex_elem_t CNumLexElems[] = {
  { .pattern = "[1-9]('?[0-9])*"IntSuffixOpt,
    .cflags = LIBREG_ICASE|LIBREG_EXTENDED,
    .completion = langlex_declit },

  { .pattern = "(0('?[0-7])*|0o[0-7]('?[0-7])*)"IntSuffixOpt,
    .cflags = LIBREG_ICASE|LIBREG_EXTENDED,
    .completion = langlex_octlit },

  { .pattern = "0x"HexDigitSeq IntSuffixOpt,
    .cflags = LIBREG_ICASE|LIBREG_EXTENDED,
    .completion = langlex_hexlit },

  { .pattern = "0b"BinDigitSeq IntSuffixOpt,
    .cflags = LIBREG_ICASE|LIBREG_EXTENDED,
    .completion = langlex_binlit },

  { .pattern = DecFracLit"(e[-+]"DecDigitSeq")?"FpSuffixOpt,
    .cflags = LIBREG_ICASE|LIBREG_EXTENDED,
    .completion = langlex_decfplit },

  { .pattern = DecDigitSeq"(e[-+]"DecDigitSeq")"FpSuffixOpt,
    .cflags = LIBREG_ICASE|LIBREG_EXTENDED,
    .completion = langlex_decfplit },

  { .pattern = "0x"HexFracLit"p[-+]"HexDigitSeq FpSuffixOpt,
    .cflags = LIBREG_ICASE|LIBREG_EXTENDED,
    .completion = langlex_hexfplit },

  { .pattern = "0x"HexDigitSeq"p[-+]"HexDigitSeq FpSuffixOpt,
    .cflags = LIBREG_ICASE|LIBREG_EXTENDED,
    .completion = langlex_hexfplit },

  {},
};

int PPTokGraduate(lex_token_t *tok)
{
    libre_match_t matched;
    int i, subret;
    int record;
    ptrdiff_t best;
    lex_elem_t *LexElems = CLexElems;

    if( !tok ) return 0;

lex_start:
    record = -1;
    best = -1;
    for(i=0; LexElems[i].pattern; i++)
    {
        subret = libregexec(
            &LexElems[i].preg,
            s2data_weakmap(tok->str),
            1, &matched, LexElems[i].eflags);

        if( subret == 0 && matched.rm_so == 0 )
        {
            // Lex elements earlier in the list have
            // higher precedence, so don't use `>=`.
            if( matched.rm_eo > best )
            {
                best = matched.rm_eo;
                record = i;
            }
        }
    }

    if( record >= 0 )
    {
        i = record;
        matched.rm_so = 0;
        matched.rm_eo = best;
    }

    if( !LexElems[i].pattern )
        return -1;

    tok->completion = LexElems[i].completion;

    if( LexElems != CLexElems || tok->completion != langlex_ppnum )
        return 0;

    LexElems = CNumLexElems;
    goto lex_start;
}
