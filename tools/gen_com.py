import re, sys, os

WANT = ["IUnknown", "IDXGIObject", "IDXGIFactory", "IDXGIFactory1", "IDXGIAdapter", "IDXGIAdapter1", "IDXGIOutput", "IDXGIOutput1",
        "IDXGIDeviceSubObject", "IDXGISwapChain", "IDXGISwapChain1", "IDXGIFactory2", "IDXGIDevice", "IDXGIDevice1", "IDXGISurface", "ID3D11DeviceChild", "ID3D11Device",
        "ID3D11DeviceContext", "ID3D11Resource", "ID3D11Buffer", "ID3D11Texture1D", "ID3D11Texture2D", "ID3D11Texture3D",
        "ID3D11View", "ID3D11ShaderResourceView", "ID3D11RenderTargetView", "ID3D11DepthStencilView",
        "ID3D11UnorderedAccessView", "ID3D11VertexShader", "ID3D11PixelShader", "ID3D11GeometryShader", "ID3D11HullShader",
        "ID3D11DomainShader", "ID3D11ComputeShader", "ID3D11InputLayout", "ID3D11SamplerState", "ID3D11BlendState",
        "ID3D11DepthStencilState", "ID3D11RasterizerState", "ID3D11Asynchronous", "ID3D11Query", "ID3D11Predicate",
        "ID3D11Counter", "ID3D11ClassLinkage", "ID3D11CommandList", "IDirectInput8W", "IDirectInputDevice8W",
        "IDXGIFactory3", "IDXGIFactory4", "IDXGIFactory5", "IDXGIFactory6", "IDXGIAdapter2", "IDXGIAdapter3", "IDXGIAdapter4",
        "IDXGISwapChain2", "IDXGISwapChain3", "IDXGISwapChain4", "IDXGIOutput2", "IDXGIOutput3", "IDXGIOutput4", "IDXGIOutput5", "IDXGIOutput6",
        "ID3D12Object", "ID3D12DeviceChild", "ID3D12Pageable", "ID3D12Heap", "ID3D12Heap1", "ID3D12Resource", "ID3D12Resource1",
        "ID3D12Resource2", "ID3D12CommandAllocator", "ID3D12Fence", "ID3D12Fence1", "ID3D12PipelineState", "ID3D12DescriptorHeap",
        "ID3D12QueryHeap", "ID3D12CommandSignature", "ID3D12CommandList", "ID3D12GraphicsCommandList", "ID3D12GraphicsCommandList1",
        "ID3D12GraphicsCommandList2", "ID3D12GraphicsCommandList3", "ID3D12GraphicsCommandList4", "ID3D12GraphicsCommandList5",
        "ID3D12GraphicsCommandList6", "ID3D12CommandQueue", "ID3D12RootSignature", "ID3D12RootSignatureDeserializer",
        "ID3D12VersionedRootSignatureDeserializer", "ID3D12Device", "ID3D12Device1", "ID3D12Device2", "ID3D12Device3", "ID3D12Device4",
        "ID3D12Device5", "ID3D12Device6", "ID3D12Device7", "ID3D12Device8", "ID3D12Device9", "ID3D12PipelineLibrary", "ID3D12PipelineLibrary1",
        "ID3D12Debug", "ID3D12Debug1", "ID3D12Debug3", "ID3D12InfoQueue", "ID3D12DebugDevice", "ID3D10Blob",
        "ID3D11DeviceContext1", "ID3D11DeviceContext2", "ID3D11DeviceContext3", "ID3D11DeviceContext4",
        "ID3D11Device1", "ID3D11Device2", "ID3D11Device3", "ID3D11Device4", "ID3D11Device5",
        "ID3D11BlendState1", "ID3D11RasterizerState1", "ID3D11RasterizerState2", "ID3D11Texture2D1", "ID3D11Texture3D1",
        "ID3D11ShaderResourceView1", "ID3D11RenderTargetView1", "ID3D11UnorderedAccessView1", "ID3D11Query1", "ID3D11Fence", "ID3DDeviceContextState",
        "IDXGIDevice2", "IDXGIDevice3", "IDXGIDevice4", "IDXGIResource", "IDXGIResource1", "IDXGISurface1", "IDXGISurface2",
        "ID3D11ShaderReflection", "ID3D11ShaderReflectionConstantBuffer", "ID3D11ShaderReflectionVariable", "ID3D11ShaderReflectionType", "ID3D11Multithread", "ID3DUserDefinedAnnotation"]


IIDS = {}


def parse(text):
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    text = re.sub(r"//[^\n]*", "", text)
    for m in re.finditer(r"uuid\(([0-9a-fA-F-]{36})\)[^\]]*\]\s*interface\s+(\w+)", text):
        IIDS[m.group(2)] = m.group(1).lower()
    text = re.sub(r"\[[^\]]*\]", "", text)
    out = {}
    for m in re.finditer(r"interface\s+(\w+)\s*:\s*(\w+)\s*\{(.*?)\n\}", text, re.S):
        name, base, body = m.group(1), m.group(2), m.group(3)
        methods = []
        for st in body.split(";"):
            st = " ".join(st.split())
            mm = re.match(r"(.+?)\s+\*?\s*(\w+)\s*\((.*)\)$", st)
            if not mm:
                continue
            ret, meth, args = mm.group(1).strip(), mm.group(2), mm.group(3).strip()
            nargs = 0 if args in ("", "void") else args.count(",") + 1
            methods.append((meth, ret, nargs))
        out[name] = (base, methods)
    return out


def parse_h(text):
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    out = {}
    for m in re.finditer(r"DECLARE_INTERFACE_?\((\w+)(?:\s*,\s*(\w+))?\)\s*\{(.*?)\n\}", text, re.S):
        name, base, body = m.group(1), m.group(2), m.group(3)
        methods = []
        for mm in re.finditer(r"STDMETHOD(_)?\(\s*(?:([^,()]+?)\s*,\s*)?(\w+)\s*\)\s*\((.*?)\)\s*PURE", body, re.S):
            meth = mm.group(3)
            ret = mm.group(2).strip() if mm.group(1) else "HRESULT"
            args = " ".join(mm.group(4).split())
            args = re.sub(r"^THIS_?\s*", "", args)
            nargs = 0 if args in ("", "void") else args.count(",") + 1
            methods.append((meth, ret, nargs))
        if base == "IUnknown":
            methods = [mt for mt in methods if mt[0] not in ("QueryInterface", "AddRef", "Release")]
        out[name] = (base, methods)
    return out


def main(idldir, outpath):
    IIDS["IUnknown"] = "00000000-0000-0000-c000-000000000046"
    ifs = {"IUnknown": (None, [("QueryInterface", "HRESULT", 2), ("AddRef", "ULONG", 0), ("Release", "ULONG", 0)])}
    ifs["IDirectInput8W"] = ("IUnknown", [(m, "HRESULT", 0) for m in ("CreateDevice", "EnumDevices", "GetDeviceStatus",
                             "RunControlPanel", "Initialize", "FindDevice", "EnumDevicesBySemantics", "ConfigureDevices")])
    ifs["IDirectInputDevice8W"] = ("IUnknown", [(m, "HRESULT", 0) for m in (
        "GetCapabilities", "EnumObjects", "GetProperty", "SetProperty", "Acquire", "Unacquire", "GetDeviceState",
        "GetDeviceData", "SetDataFormat", "SetEventNotification", "SetCooperativeLevel", "GetObjectInfo", "GetDeviceInfo",
        "RunControlPanel", "Initialize", "CreateEffect", "EnumEffects", "GetEffectInfo", "GetForceFeedbackState",
        "SendForceFeedbackCommand", "EnumCreatedEffectObjects", "Escape", "Poll", "SendDeviceEffect", "EnumEffectsInFile",
        "WriteEffectToFile", "BuildActionMap", "SetActionMap", "GetImageInfo")])
    for f in sorted(os.listdir(idldir)):
        if f.endswith(".h"):
            ifs.update(parse_h(open(os.path.join(idldir, f)).read()))
            for g in re.finditer(r"DEFINE_GUID\(IID_(\w+?)(?:_v4[03])?,\s*0x(\w+),\s*0x(\w+),\s*0x(\w+),((?:\s*0x\w+,?){8})\)", open(os.path.join(idldir, f)).read()):
                if g.group(0).find("_v40") >= 0 or g.group(0).find("_v43") >= 0:
                    continue
                n = g.group(1).replace("_v46", "")
                tail = [int(x, 16) for x in re.findall(r"0x(\w+)", g.group(5))]
                IIDS[n] = f"{int(g.group(2), 16):08x}-{int(g.group(3), 16):04x}-{int(g.group(4), 16):04x}-{tail[0]:02x}{tail[1]:02x}-" + "".join(f"{t:02x}" for t in tail[2:])
        if f.endswith(".idl"):
            for k, v in parse(open(os.path.join(idldir, f)).read()).items():
                if k != "IUnknown":
                    ifs[k] = v

    def chain(n):
        base, methods = ifs[n]
        return (chain(base) if base else []) + [(n, m) for m in methods]

    lines = ['#include "../../host/com.h"', ""]
    tables = []
    for n in WANT:
        if n not in ifs:
            sys.exit(f"missing interface {n}")
        ms = chain(n)
        for i, (owner, (meth, ret, nargs)) in enumerate(ms):
            kind = "COM_HR" if ret == "HRESULT" else "COM_VOID" if ret == "void" else "COM_VAL"
            lines.append(f"static void g_{n}_{i}(y0_ctx* c) {{ com_call(c, \"{n}\", \"{meth}\", {kind}); }}")
        tables.append((n, ms))
    lines.append("")
    for n, ms in tables:
        entries = ", ".join(f'{{ "{meth}", g_{n}_{i} }}' for i, (_, (meth, _, _)) in enumerate(ms))
        lines.append(f"static const com_method m_{n}[] = {{ {entries} }};")
    def gb(g):
        h = g.replace("-", "")
        b = bytes.fromhex(h)
        le = b[3::-1] + b[5:3:-1] + b[7:5:-1] + b[8:]
        return "{ " + ", ".join(f"0x{x:02x}" for x in le) + " }"
    lines.append("const com_iface com_ifaces[] = {")
    for n, ms in tables:
        base = ifs[n][0]
        iid = gb(IIDS[n]) if n in IIDS else "{ 0 }"
        lines.append(f'    {{ "{n}", m_{n}, {len(ms)}, {f"{chr(34)}{base}{chr(34)}" if base else "0"}, {iid}, {int(n in IIDS)} }},')
    lines.append("};")
    lines.append("const com_iid com_iids[] = {")
    for n in sorted(IIDS):
        lines.append(f'    {{ "{n}", {f"{chr(34)}{ifs[n][0]}{chr(34)}" if n in ifs and ifs[n][0] else "0"}, {gb(IIDS[n])} }},')
    lines.append("};")
    lines.append(f"const int com_niids = {len(IIDS)};")
    lines.append(f"const int com_nifaces = {len(tables)};")
    os.makedirs(os.path.dirname(outpath), exist_ok=True)
    open(outpath, "w").write("\n".join(lines) + "\n")
    for n, ms in tables:
        print(n, len(ms))


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2])
