#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <oleauto.h>

static HANDLE lg;
static void L(const char* fmt, ...) {
    char b[1100];
    va_list ap;
    va_start(ap, fmt);
    int n = wvsprintfA(b, fmt, ap);
    va_end(ap);
    if (n < 0) n = 0;
    b[n++] = '\n';
    DWORD w;
    WriteFile(lg, b, (DWORD)n, &w, NULL);
}

static void test_safearray(void) {
    SAFEARRAYBOUND b[2] = { { 3, 1 }, { 4, -2 } };
    SAFEARRAY* sa = SafeArrayCreate(VT_I4, 2, b);
    L("create ok %d dims %u elem %u feat %x locks %u", sa != NULL, sa->cDims, sa->cbElements, sa->fFeatures, sa->cLocks);
    L("bounds stored %u/%d %u/%d", sa->rgsabound[0].cElements, sa->rgsabound[0].lLbound, sa->rgsabound[1].cElements, sa->rgsabound[1].lLbound);
    LONG lo = 0, hi = 0;
    HRESULT r1 = SafeArrayGetLBound(sa, 1, &lo), r2 = SafeArrayGetUBound(sa, 1, &hi);
    L("dim1 %x %x lo %d hi %d", r1, r2, lo, hi);
    r1 = SafeArrayGetLBound(sa, 2, &lo), r2 = SafeArrayGetUBound(sa, 2, &hi);
    L("dim2 %x %x lo %d hi %d", r1, r2, lo, hi);
    L("dim3 %x %x", SafeArrayGetLBound(sa, 3, &lo), SafeArrayGetUBound(sa, 0, &hi));
    L("getdim %u elemsize %u nulldim %u", SafeArrayGetDim(sa), SafeArrayGetElemsize(sa), SafeArrayGetDim(NULL));
    VARTYPE vt = 0;
    L("vartype %x %u", SafeArrayGetVartype(sa, &vt), vt);
    for (LONG i = 1; i <= 3; i++)
        for (LONG j = -2; j <= 1; j++) {
            LONG idx[2] = { i, j }, v = i * 100 + j;
            HRESULT r = SafeArrayPutElement(sa, idx, &v);
            if (r) L("put %d %d %x", i, j, r);
        }
    LONG bad[2] = { 4, 0 }, v = 0;
    L("put out of range %x", SafeArrayPutElement(sa, bad, &v));
    bad[0] = 1; bad[1] = 2;
    L("get out of range %x", SafeArrayGetElement(sa, bad, &v));
    LONG* data = NULL;
    L("access %x locks %u", SafeArrayAccessData(sa, (void**)&data), sa->cLocks);
    char line[256];
    int o = 0;
    for (int k = 0; k < 12; k++) o += wsprintfA(line + o, "%d ", data[k]);
    L("layout %s", line);
    L("destroy locked %x", SafeArrayDestroy(sa));
    L("unaccess %x %x", SafeArrayUnaccessData(sa), SafeArrayUnlock(sa));
    LONG idx[2] = { 2, 0 };
    void* p = NULL;
    L("ptrofindex %x off %d", SafeArrayPtrOfIndex(sa, idx, &p), (int)((char*)p - (char*)sa->pvData));
    L("get %x %d", SafeArrayGetElement(sa, idx, &v), v);
    SAFEARRAY* cp = NULL;
    L("copy %x same %d", SafeArrayCopy(sa, &cp), cp && cp->pvData != sa->pvData);
    L("copy get %x %d dims %u feat %x", SafeArrayGetElement(cp, idx, &v), v, cp->cDims, cp->fFeatures);
    SAFEARRAYBOUND nb = { 2, 5 };
    L("redim %x", SafeArrayRedim(cp, &nb));
    L("redim bounds %u/%d %u/%d", cp->rgsabound[0].cElements, cp->rgsabound[0].lLbound, cp->rgsabound[1].cElements, cp->rgsabound[1].lLbound);
    L("destroy %x %x null %x", SafeArrayDestroy(sa), SafeArrayDestroy(cp), SafeArrayDestroy(NULL));

    SAFEARRAY* vb = SafeArrayCreateVector(VT_BSTR, 0, 3);
    L("vector ok %d dims %u elem %u feat %x", vb != NULL, vb->cDims, vb->cbElements, vb->fFeatures);
    L("vector vartype %x %u", SafeArrayGetVartype(vb, &vt), vt);
    BSTR s = SysAllocString(L"hello");
    LONG i0 = 1;
    L("put bstr %x", SafeArrayPutElement(vb, &i0, s));
    SysFreeString(s);
    BSTR got = NULL;
    L("get bstr %x len %u", SafeArrayGetElement(vb, &i0, &got), SysStringLen(got));
    SysFreeString(got);
    i0 = 0;
    got = (BSTR)1;
    L("get empty bstr %x null %d untouched %d len %u", SafeArrayGetElement(vb, &i0, &got), got == NULL, got == (BSTR)1, got && got != (BSTR)1 ? SysStringLen(got) : 99);
    SAFEARRAY* vc = NULL;
    L("copy bstr %x", SafeArrayCopy(vb, &vc));
    i0 = 1;
    BSTR* bd = NULL;
    SafeArrayAccessData(vc, (void**)&bd);
    BSTR* bo = NULL;
    SafeArrayAccessData(vb, (void**)&bo);
    L("deep copy %d len %u", bd[1] != bo[1], SysStringLen(bd[1]));
    SafeArrayUnaccessData(vc);
    SafeArrayUnaccessData(vb);
    L("destroy vectors %x %x", SafeArrayDestroy(vb), SafeArrayDestroy(vc));

    SAFEARRAY* vv = SafeArrayCreateVector(VT_VARIANT, 0, 2);
    L("variant vector elem %u feat %x", vv->cbElements, vv->fFeatures);
    VARIANT var;
    VariantInit(&var);
    var.vt = VT_BSTR;
    var.bstrVal = SysAllocString(L"xyz");
    i0 = 0;
    L("put variant %x", SafeArrayPutElement(vv, &i0, &var));
    VariantClear(&var);
    VARIANT out;
    VariantInit(&out);
    L("get variant %x vt %u len %u", SafeArrayGetElement(vv, &i0, &out), out.vt, SysStringLen(out.bstrVal));
    VariantClear(&out);
    VARIANT arr;
    VariantInit(&arr);
    arr.vt = VT_ARRAY | VT_VARIANT;
    arr.parray = vv;
    VARIANT arr2;
    VariantInit(&arr2);
    L("variantcopy array %x vt %x newarray %d", VariantCopy(&arr2, &arr), arr2.vt, arr2.parray && arr2.parray != vv);
    L("variantclear arrays %x %x", VariantClear(&arr), VariantClear(&arr2));

    SAFEARRAY* d = NULL;
    L("allocdesc %x dims %u feat %x", SafeArrayAllocDescriptor(1, &d), d->cDims, d->fFeatures);
    d->cbElements = 2;
    d->rgsabound[0].cElements = 5;
    d->rgsabound[0].lLbound = 0;
    L("allocdata %x data %d", SafeArrayAllocData(d), d->pvData != NULL);
    L("vartype nohave %x", SafeArrayGetVartype(d, &vt));
    L("destroydata %x data %d", SafeArrayDestroyData(d), d->pvData != NULL);
    L("destroydesc %x", SafeArrayDestroyDescriptor(d));
    L("allocdesc zero %x", SafeArrayAllocDescriptor(0, &d));
    L("allocdescex %x", SafeArrayAllocDescriptorEx(VT_I2, 1, &d));
    L("ex feat %x", d->fFeatures);
    L("ex vartype %x %u", SafeArrayGetVartype(d, &vt), vt);
    SafeArrayDestroyDescriptor(d);
    SAFEARRAYBOUND eb = { 0, 0 };
    SAFEARRAY* e = SafeArrayCreate(VT_UI1, 1, &eb);
    L("empty ok %d data %d", e != NULL, e && e->pvData != NULL);
    SafeArrayDestroy(e);
    L("create empty vt %d", SafeArrayCreate(VT_EMPTY, 1, b) == NULL);
    L("lock unlock %x %x %x", SafeArrayLock(NULL), SafeArrayUnlock(NULL), SafeArrayGetUBound(NULL, 1, &hi));
}

int main(void) {
    lg = CreateFileA("v32.log", GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, 0, NULL);
    L("== safearray");
    test_safearray();
    L("== done");
    CloseHandle(lg);
    return 0;
}
