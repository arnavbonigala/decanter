struct VI { float2 pos : POSITION; float4 col : COLOR; };
struct VO { float4 pos : SV_Position; float4 col : COLOR; };

VO vs_color(VI i) { VO o; o.pos = float4(i.pos, 0.5, 1); o.col = i.col; return o; }
float4 ps_color(VO i) : SV_Target { return i.col; }

struct VD { float3 pos : POSITION; float4 col : COLOR; };
VO vs_depth(VD i) { VO o; o.pos = float4(i.pos, 1); o.col = i.col; return o; }

struct VT { float4 pos : SV_Position; float2 uv : TEXCOORD; };
VT vs_full(uint id : SV_VertexID) {
    VT o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}
Texture2D tex : register(t0);
SamplerState smp : register(s0);
float4 ps_tex(VT i) : SV_Target { return tex.Sample(smp, i.uv); }

cbuffer lod : register(b0) { float level; float3 pad; };
float4 ps_lod(VT i) : SV_Target { return tex.SampleLevel(smp, i.uv, level); }

cbuffer cb : register(b0) { float4 tint; float4 offset; };
float4 ps_cb(VT i) : SV_Target { return tint * float4(i.uv, 1, 1) + offset; }

struct VIN { float2 pos : POSITION; float4 col : COLOR; float2 ofs : INSTOFS; };
VO vs_inst(VIN i) { VO o; o.pos = float4(i.pos + i.ofs, 0.5, 1); o.col = i.col; return o; }

RWTexture2D<float4> utex : register(u0);
[numthreads(8, 8, 1)] void cs_tex(uint3 t : SV_DispatchThreadID) {
    utex[t.xy] = float4(t.x / 64.0, t.y / 64.0, (t.x ^ t.y) / 64.0, 1);
}

RWStructuredBuffer<uint> ubuf : register(u0);
[numthreads(64, 1, 1)] void cs_buf(uint3 t : SV_DispatchThreadID) {
    ubuf[t.x] = t.x * t.x + 7;
}

struct GP { float4 pos : SV_Position; float4 col : COLOR; };
VO vs_point(VI i) { VO o; o.pos = float4(i.pos, 0.5, 1); o.col = i.col; return o; }
[maxvertexcount(4)] void gs_quad(point VO p[1], inout TriangleStream<GP> s) {
    float d = 0.25;
    GP v; v.col = p[0].col;
    v.pos = p[0].pos + float4(-d, d, 0, 0); s.Append(v);
    v.pos = p[0].pos + float4(d, d, 0, 0); s.Append(v);
    v.pos = p[0].pos + float4(-d, -d, 0, 0); s.Append(v);
    v.pos = p[0].pos + float4(d, -d, 0, 0); s.Append(v);
}

StructuredBuffer<float4> sb : register(t0);
float4 ps_sbuf(VT i) : SV_Target { return sb[(uint)(i.pos.x / 8)]; }

Buffer<float4> vpos : register(t0);
VO vs_pull(uint id : SV_VertexID) { VO o; float4 p = vpos[id]; o.pos = float4(p.xy, 0.5, 1); o.col = float4(p.zw, 1 - p.z, 1); return o; }

RWTexture2D<float4> ps_uav_out : register(u1);
float4 ps_uav(VT i) : SV_Target { ps_uav_out[uint2(i.pos.xy)] = float4(i.uv, 0.5, 1); return float4(1, 0, 1, 1); }

RWByteAddressBuffer counter : register(u0);
[numthreads(64, 1, 1)] void cs_atomic(uint3 t : SV_DispatchThreadID) {
    uint old;
    counter.InterlockedAdd(0, 1, old);
    counter.InterlockedAdd(4 + (t.x % 8) * 4, t.x, old);
    counter.InterlockedMax(40, t.x * 3, old);
}

Texture2DArray ta : register(t0);
float4 ps_array(VT i) : SV_Target { return ta.SampleLevel(smp, float3(i.uv, floor(i.uv.x * 4)), 0); }

struct VOA { float4 pos : SV_Position; float4 col : COLOR; uint rt : SV_RenderTargetArrayIndex; };
VOA vs_layer(VI i) { VOA o; o.pos = float4(i.pos, 0.5, 1); o.col = i.col; o.rt = 2; return o; }
float4 ps_layer(VOA i) : SV_Target { return i.col; }

TextureCube tc : register(t0);
float4 ps_cube(VT i) : SV_Target {
    float2 a = (i.uv + 0.01) * float2(6.2831853, 3.1415926);
    float3 d = float3(cos(a.x) * sin(a.y), cos(a.y), sin(a.x) * sin(a.y));
    return tc.SampleLevel(smp, d, 0);
}

struct MRT { float4 a : SV_Target0; float4 b : SV_Target1; };
MRT ps_mrt(VT i) { MRT o; o.a = float4(i.uv, 0, 1); o.b = float4(0, i.uv.yx, 1); return o; }

Texture2D<float> dtex : register(t0);
SamplerComparisonState cmp : register(s0);
float4 ps_shadow(VT i) : SV_Target { float s = dtex.SampleCmpLevelZero(cmp, i.uv, 0.5); return float4(s, s, s, 1); }

float4 ps_grad(VT i) : SV_Target { return float4(i.uv, 1 - i.uv.x, 0.5); }

float4 ps_gather(VT i) : SV_Target { return tex.GatherRed(smp, i.uv); }

struct VOI { float4 pos : SV_Position; nointerpolation uint inst : INST; };
VOI vs_iid(VI i, uint inst : SV_InstanceID) { VOI o; o.pos = float4(i.pos * 0.5 + float2(inst * 0.9 - 0.45, 0), 0.5, 1); o.inst = inst; return o; }
float4 ps_iid(VOI i, uint prim : SV_PrimitiveID) : SV_Target { return float4(i.inst * 0.5 + 0.25, prim * 0.25 + 0.25, 0, 1); }

float4 ps_discard(VT i) : SV_Target { if (frac(i.uv.x * 4) < 0.5) discard; return float4(1, 1, 0, 1); }

Texture3D t3 : register(t0);
float4 ps_3d(VT i) : SV_Target { return t3.SampleLevel(smp, float3(i.uv, i.uv.x * 0.7 + 0.1), 0); }

Texture2DMS<float4> msx : register(t0);
float4 ps_msload(VT i) : SV_Target { return msx.Load(int2(i.pos.xy), 2); }

float4 ps_addr(VT i) : SV_Target { return tex.Sample(smp, i.uv * 3 - 1); }

struct VOV { float4 pos : SV_Position; float4 col : COLOR; uint vp : SV_ViewportArrayIndex; };
VOV vs_vp(VI i, uint inst : SV_InstanceID) { VOV o; o.pos = float4(i.pos, 0.5, 1); o.col = i.col * (inst ? 0.5 : 1); o.vp = inst; return o; }
float4 ps_vp(VOV i) : SV_Target { return i.col; }

AppendStructuredBuffer<uint> app : register(u0);
[numthreads(16, 1, 1)] void cs_append(uint3 t : SV_DispatchThreadID) { if (t.x % 3 == 0) app.Append(t.x); }

RWTexture2D<float> rwf : register(u0);
[numthreads(8, 8, 1)] void cs_rmw(uint3 t : SV_DispatchThreadID) { rwf[t.xy] = rwf[t.xy] * 0.5 + t.x / 128.0; }

struct DS2 { float4 a : SV_Target0; float4 b : SV_Target1; };
DS2 ps_dual(VT i) { DS2 o; o.a = float4(1, 0.5, 0.25, 1); o.b = float4(i.uv, 0.5, 1); return o; }

float4 ps_sample_ops(VT i) : SV_Target {
    float4 a = tex.Sample(smp, i.uv, int2(1, 0));
    float4 b = tex.SampleGrad(smp, i.uv, float2(0.25, 0), float2(0, 0.25));
    float4 c = tex.Load(int3(i.pos.xy / 16, 0), int2(1, 1));
    return i.uv.x < 0.33 ? a : i.uv.x < 0.66 ? b : c;
}

uint4 ps_uint(VT i) : SV_Target { return uint4(i.pos.x, i.pos.y, 1234567, 0xffffffff); }

struct VH { float2 pos : POSITION; float4 col : COLOR; };
VO vs_vfmt(VH i) { VO o; o.pos = float4(i.pos, 0.5, 1); o.col = i.col; return o; }

struct HSC { float e[3] : SV_TessFactor; float inner : SV_InsideTessFactor; };
struct CP { float4 pos : POS; };
CP vs_tess(VI i) { CP o; o.pos = float4(i.pos, 0.5, 1); return o; }
HSC hsc(InputPatch<CP, 3> p) { HSC o; o.e[0] = o.e[1] = o.e[2] = 4; o.inner = 4; return o; }
[domain("tri")] [partitioning("integer")] [outputtopology("triangle_cw")] [outputcontrolpoints(3)] [patchconstantfunc("hsc")]
CP hs_tess(InputPatch<CP, 3> p, uint id : SV_OutputControlPointID) { return p[id]; }
[domain("tri")] VO ds_tess(HSC c, float3 b : SV_DomainLocation, const OutputPatch<CP, 3> p) {
    VO o; o.pos = p[0].pos * b.x + p[1].pos * b.y + p[2].pos * b.z; o.col = float4(b, 1); return o;
}
