#!/bin/sh

implexpr="$( sed -En 's#X[(] *([[:alnum:]_]+).*#-e \1#p' c-semantics-*.bits.h )"

grep -E ^void c-grammar.h | grep -Ev $implexpr -e degenerate
