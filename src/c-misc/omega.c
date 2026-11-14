/* DannyNiu/NJF, 2026-10-23. Public Domain. */

#include "omega.h"

static void dcc_tydecl_finalf(dcc_tydecl_info_t *info)
{
    if( info->member_names ) s2obj_release(info->member_names->pobj);
    // info->specs is unowned (or it's supposed to be as of 2026-11-10).
}

dcc_tydecl_info_t *dcc_tydecl_create()
{
    dcc_tydecl_info_t *ret = (dcc_tydecl_info_t *)s2gc_obj_alloc(
        S2_OBJ_TYPE_TYDECL_INFO, sizeof(dcc_tydecl_info_t));

    ret->base.finalf = (s2func_final_t)dcc_tydecl_finalf;
    return ret;
}

void fprint_tydecl(FILE *fp, dcc_tydecl_info_t *x, int indentlevel)
{
    if( !x )
    {
        fprintf(fp, "%*s $?/?, #?/?, @?, not-prod.\n", indentlevel, "");
        return;
    }
    fprintf(fp, "%*s\t type:%d, size:%lld/%lld, align:%lld/%lld, offset:%lld, *%lld:%lld, %s. ; %ld\n",
            indentlevel + 1, "", x->type,
            x->size, x->size_ofbase, x->align, x->align_ofbase,
            x->baseaddr, x->machine_specific1, x->machine_specific2,
            x->is_complete ? "complete" : "incomplete", x->ctxinfo);
}
