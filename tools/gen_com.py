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
        "ID3D12Debug", "ID3D12Debug1", "ID3D12Debug3", "ID3D12InfoQueue", "ID3D12DebugDevice", "ID3D10Blob"]


def parse(text):
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    text = re.sub(r"//[^\n]*", "", text)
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


def main(idldir, outpath):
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
    lines.append("const com_iface com_ifaces[] = {")
    for n, ms in tables:
        lines.append(f'    {{ "{n}", m_{n}, {len(ms)} }},')
    lines.append("};")
    lines.append(f"const int com_nifaces = {len(tables)};")
    os.makedirs(os.path.dirname(outpath), exist_ok=True)
    open(outpath, "w").write("\n".join(lines) + "\n")
    for n, ms in tables:
        print(n, len(ms))


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2])
