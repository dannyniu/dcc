src_common_cpp="$(. ../cpp-c/cpp-c-src-common.inc ; echo "$src_common")"

src_common="\
${src_common_cpp}
c-misc/cookie-table.c
c-misc/vlong.c
c-misc/mini.c
c-misc/omega.c
c-semantics-xhale.c
mental-eval-decl.c
mental-eval-expr.c
mental-sematrav.c
mini-gen.c
stack-parts.c
pgm-cgen-abi-spec/omega-aarch64.c
"

memintercept='-DINTERCEPT_MEM_CALLS'
#memintercept=''

sanitizers='-fsanitize=address'
#sanitizers=''

libs_common=''
libs=''

case "$(uname -s)" in
    Linux)
        libs_common=-lm
        ;;

    CYGWIN_NT-*|MINGW*_NT-*)
        libs_common="-lpthread -lws2_32"
        ;;
esac

LD_sv="$LD"
LD=ld_add_libs

ld_add_libs() {
    ${LD_sv:-cc} "$@" $libs_common $libs
}
