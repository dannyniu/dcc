/* DannyNiu/NJF, 2026-06-10. Public Domain. */

# if defined(_WIN32)
#   include "cxing-stdlib-proc-WinNT.bits.h"

# elif __has_include(<unistd.h>)
#   include "cxing-stdlib-proc-Posix.bits.h"

# else
#   error "Process management hasn't been implemented for this platform yet."
# endif

struct value_nativeobj CxingProc_ChDir(
    int argn, struct value_nativeobj args[])
{
    AssertArgN(1);
    AssertArgImpl(0, s2impl_str, "string");

    if( chdir(s2data_weakmap(args[0].proper.p)) == 0 )
    {
        return (struct value_nativeobj){
            .proper.l = 0,
            .type = (const void *)&type_nativeobj_long };
    }
    else
    {
        return (struct value_nativeobj){
            .proper.l = errno,
            .type = (const void *)&type_nativeobj_null };
    }
}

struct value_nativeobj CxingProc_GetCWD(
    int argn, struct value_nativeobj args[])
{
    size_t sz = 1024;
    int err_sv;
    s2data_t *ret = s2data_create(sz);

    (void)argn;
    (void)args;

    if( !ret )
    {
        return (struct value_nativeobj){
            .proper.l = errno,
            .type = (const void *)&type_nativeobj_null };
    }

    s2obj_keep(ret->pobj);
    s2obj_release(ret->pobj);

    while( true )
    {
        if( !getcwd(s2data_weakmap(ret), sz) )
        {
            if( errno == ERANGE )
            {
                if( s2data_trunc(ret, sz += 512) != 0 )
                    break;
                continue;
            }
            else break;
        }

        if( s2data_trunc(ret, strlen(s2data_weakmap(ret))) != 0 )
            break;

        return (struct value_nativeobj){
            .proper.p = ret,
            .type = (const void *)&type_nativeobj_s2impl_str };
    }

    err_sv = errno;
    s2obj_leave(ret->pobj);
    return (struct value_nativeobj){
        .proper.l = err_sv,
        .type = (const void *)&type_nativeobj_null };
}

struct value_nativeobj CxingProc_GetEnv(
    int argn, struct value_nativeobj args[])
{
    const char *s;
    s2data_t *ret;
    size_t sz;

    AssertArgN(1);
    AssertArgImpl(0, s2impl_str, "string");

    s = getenv(s2data_weakmap(args[0].proper.p));

    if( !s )
    {
        return (struct value_nativeobj){
            .proper.p = NULL,
            .type = (const void *)&type_nativeobj_morgoth };
    }

    ret = s2data_create(sz = strlen(s));
    if( !ret )
    {
        return (struct value_nativeobj){
            .proper.l = errno,
            .type = (const void *)&type_nativeobj_null };
    }

    s2obj_keep(ret->pobj);
    s2obj_release(ret->pobj);

    memcpy(s2data_weakmap(ret), s, sz);
    return (struct value_nativeobj){
        .proper.p = ret,
        .type = (const void *)&type_nativeobj_s2impl_str };
}

struct value_nativeobj CxingProc_PutEnv(
    int argn, struct value_nativeobj args[])
{
    char *newenv;
    int err_sv = 0;

    AssertArgN(1);
    AssertArgImpl(0, s2impl_str, "string");

    // `putenv` takes ownership of its argument on success,
    // a separate `newenv` is therefore needed.
    newenv = calloc(1, s2data_len(args[0].proper.p)+1);

    do
    {
        if( !newenv )
        {
            err_sv = errno;
            break;
        }

        strcpy(newenv, s2data_weakmap(args[0].proper.p));

        if( putenv(newenv) != 0 )
        {
            err_sv = errno;
            free(newenv);
            break;
        }

        break;
    }
    while( false );

    if( err_sv != 0 )
    {
        return (struct value_nativeobj){
            .proper.l = err_sv,
            .type = (const void *)&type_nativeobj_null };
    }
    else
    {
        return (struct value_nativeobj){
            .proper.l = 0,
            .type = (const void *)&type_nativeobj_long };
    }
}

cxing_builtin_def_t CxingStdlibProcBuiltins[] = {
    { "CmdInterp", (struct value_nativeobj){
            .proper.p = CmdInterp,
            .type = (const void *)&type_nativeobj_subr } },

    { "chdir", (struct value_nativeobj){
            .proper.p = CxingProc_ChDir,
            .type = (const void*)&type_nativeobj_subr } },

    { "getcwd", (struct value_nativeobj){
            .proper.p = CxingProc_GetCWD,
            .type = (const void*)&type_nativeobj_subr } },

    { "getenv", (struct value_nativeobj){
            .proper.p = CxingProc_GetEnv,
            .type = (const void*)&type_nativeobj_subr } },

    { "putenv", (struct value_nativeobj){
            .proper.p = CxingProc_PutEnv,
            .type = (const void*)&type_nativeobj_subr } },

    {}
};
