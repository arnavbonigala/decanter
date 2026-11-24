cbuffer K : register(b0) { uint mulk; uint addk; };
RWByteAddressBuffer outb : register(u0);
[numthreads(64, 1, 1)]
void cs_root(uint3 id : SV_DispatchThreadID) { outb.Store(id.x * 4, id.x * mulk + addk); }

StructuredBuffer<float4> inb : register(t0);
RWStructuredBuffer<float4> outs : register(u1);
[numthreads(16, 1, 1)]
void cs_table(uint3 id : SV_DispatchThreadID) { outs[id.x] = inb[id.x] * 2.0 + float4(id.x, 0, 0, 1); }

RWTexture2D<float4> img : register(u0);
[numthreads(8, 8, 1)]
void cs_tex(uint3 id : SV_DispatchThreadID) { img[id.xy] = float4(id.x / 63.0, id.y / 63.0, 0.5, 1.0); }

struct VO { float4 pos : SV_Position; float4 col : COLOR; };
VO vs_tri(float2 p : POSITION, float4 c : COLOR) { VO o; o.pos = float4(p, 0, 1); o.col = c; return o; }
float4 ps_tri(VO i) : SV_Target { return i.col; }

Texture2D<float4> tex : register(t0);
SamplerState smp : register(s0);
VO vs_quad(uint id : SV_VertexID) { VO o; float2 uv = float2((id << 1) & 2, id & 2); o.pos = float4(uv * float2(2, -2) + float2(-1, 1), 0, 1); o.col = float4(uv, 0, 1); return o; }
float4 ps_tex(VO i) : SV_Target { return tex.Sample(smp, i.col.xy); }

struct VD { float4 pos : SV_Position; float4 col : COLOR; };
cbuffer Q : register(b0) { float4 qcol; float qz; float3 qpad; };
VD vs_depth(uint id : SV_VertexID) { VD o; float2 uv = float2((id << 1) & 2, id & 2); o.pos = float4(uv * float2(2, -2) + float2(-1, 1), qz, 1); o.col = qcol; return o; }
float4 ps_col(VD i) : SV_Target { return i.col; }

struct VI { float4 pos : SV_Position; float4 col : COLOR; float2 uv : TEXCOORD0; };
VI vs_inst(float2 p : POSITION, float2 off : OFFSET, float4 c : COLOR, uint iid : SV_InstanceID) { VI o; o.pos = float4(p * 0.25 + off, 0, 1); o.col = c * (1.0 - iid * 0.2); o.uv = p; return o; }
float4 ps_inst(VI i) : SV_Target { return i.col; }

Texture2D<float4> texs[2] : register(t0, space1);
SamplerState smps[2] : register(s0, space1);
float4 ps_array(VO i) : SV_Target { return i.col.x < 0.5 ? texs[0].Sample(smps[0], i.col.xy * 3.7) : texs[1].Sample(smps[1], i.col.xy * 3.7); }

RWStructuredBuffer<uint> counter : register(u0);
[numthreads(32, 1, 1)]
void cs_atomic(uint3 id : SV_DispatchThreadID) { uint old; InterlockedAdd(counter[0], id.x, old); InterlockedMax(counter[1], id.x * 3); InterlockedOr(counter[2 + (id.x & 7)], 1u << (id.x >> 3)); }

Buffer<float4> typed : register(t0);
RWBuffer<uint> typed_out : register(u0);
[numthreads(8, 1, 1)]
void cs_typed(uint3 id : SV_DispatchThreadID) { float4 v = typed[id.x]; typed_out[id.x] = (uint)(v.x * 100) + (uint)(v.w * 10); }

groupshared float gs_data[64];
[numthreads(64, 1, 1)]
void cs_shared(uint3 id : SV_DispatchThreadID, uint gi : SV_GroupIndex) { gs_data[gi] = gi * 1.5; GroupMemoryBarrierWithGroupSync(); outb.Store(id.x * 4, asuint(gs_data[63 - gi] + gs_data[(gi + 1) & 63])); }

Texture2D<float4> utex[] : register(t0, space2);
SamplerState usmp : register(s0, space2);
cbuffer UK : register(b0, space2) { uint ubase; uint umul; };
float4 ps_unb(VO i) : SV_Target { uint k = ((uint)i.pos.x >> 4) + ((uint)i.pos.y >> 5) * 4; return utex[NonUniformResourceIndex(ubase + k % 3)].Sample(usmp, i.col.xy * 1.5) * (umul / 4.0); }

struct UKS { uint4 v; };
Buffer<uint> ubufs[] : register(t0, space3);
RWStructuredBuffer<uint> uouts[] : register(u0, space3);
ConstantBuffer<UKS> ucbs[] : register(b0, space3);
[numthreads(16, 1, 1)]
void cs_unb(uint3 id : SV_DispatchThreadID) { uint v = ubufs[NonUniformResourceIndex(id.x & 3)][id.x] + ucbs[NonUniformResourceIndex(id.x >> 3)].v.x * 1000; uouts[NonUniformResourceIndex(id.x & 1)][id.x >> 1] = v; }

[maxvertexcount(4)]
void gs_quad(point VO p[1], uint pid : SV_PrimitiveID, inout TriangleStream<VO> s) {
    VO o;
    o.col = p[0].col * (pid == 1 ? 0.5 : 1.0);
    float2 c = p[0].pos.xy;
    o.pos = float4(c + float2(-0.2, -0.2), 0, 1); s.Append(o);
    o.pos = float4(c + float2(-0.2, 0.2), 0, 1); s.Append(o);
    o.pos = float4(c + float2(0.2, -0.2), 0, 1); s.Append(o);
    o.pos = float4(c + float2(0.2, 0.2), 0, 1); s.Append(o);
}
[maxvertexcount(6)]
void gs_dup(triangle VO t[3], inout TriangleStream<VO> s) {
    for (int k = 0; k < 2; k++) {
        for (int i = 0; i < 3; i++) { VO o; o.pos = t[i].pos + float4(k * 0.9 - 0.45, 0, 0, 0); o.col = k ? t[i].col.bgra : t[i].col; s.Append(o); }
        s.RestartStrip();
    }
}

struct HSC { float e[3] : SV_TessFactor; float inner : SV_InsideTessFactor; };
struct CP { float4 pos : POS; float4 col : COLOR; };
CP vs_tess(float2 p : POSITION, float4 c : COLOR) { CP o; o.pos = float4(p, 0.5, 1); o.col = c; return o; }
HSC hsc_tri(InputPatch<CP, 3> p) { HSC o; o.e[0] = 2; o.e[1] = 3; o.e[2] = 4; o.inner = 3; return o; }
[domain("tri")] [partitioning("integer")] [outputtopology("triangle_cw")] [outputcontrolpoints(3)] [patchconstantfunc("hsc_tri")]
CP hs_tri(InputPatch<CP, 3> p, uint id : SV_OutputControlPointID) { CP o = p[id]; o.col = p[id].col * 0.5 + 0.25; return o; }
[domain("tri")] VO ds_tri(HSC c, float3 b : SV_DomainLocation, const OutputPatch<CP, 3> p) {
    VO o; o.pos = p[0].pos * b.x + p[1].pos * b.y + p[2].pos * b.z; o.col = float4(b, 1) * p[0].col.x; return o;
}
struct HSQ { float e[4] : SV_TessFactor; float inner[2] : SV_InsideTessFactor; };
HSQ hsc_quad(InputPatch<CP, 4> p) { HSQ o; o.e[0] = 3; o.e[1] = 2; o.e[2] = 3; o.e[3] = 2; o.inner[0] = 3; o.inner[1] = 2; return o; }
[domain("quad")] [partitioning("integer")] [outputtopology("triangle_cw")] [outputcontrolpoints(4)] [patchconstantfunc("hsc_quad")]
CP hs_quad(InputPatch<CP, 4> p, uint id : SV_OutputControlPointID) { return p[id]; }
[domain("quad")] VO ds_quad(HSQ c, float2 uv : SV_DomainLocation, const OutputPatch<CP, 4> p) {
    VO o; o.pos = lerp(lerp(p[0].pos, p[1].pos, uv.x), lerp(p[3].pos, p[2].pos, uv.x), uv.y); o.col = float4(uv, p[0].col.z, 1); return o;
}

cbuffer IK : register(b0) { float4 ikcol; float2 ikoff; };
VD vs_ik(float2 p : POSITION) { VD o; o.pos = float4(p + ikoff, 0, 1); o.col = ikcol; return o; }

#if __SHADER_TARGET_MAJOR > 6 || __SHADER_TARGET_MINOR >= 6
cbuffer HK : register(b0) { uint hk_tex; uint hk_samp; uint hk_buf; uint hk_out; uint hk_cb; };
[numthreads(16, 1, 1)]
void cs_heap(uint3 id : SV_DispatchThreadID) {
    Texture2D<float4> t = ResourceDescriptorHeap[NonUniformResourceIndex(hk_tex + (id.x & 1))];
    SamplerState s = SamplerDescriptorHeap[hk_samp];
    ByteAddressBuffer bb = ResourceDescriptorHeap[hk_buf];
    RWStructuredBuffer<uint> o = ResourceDescriptorHeap[hk_out];
    ConstantBuffer<UKS> kk = ResourceDescriptorHeap[hk_cb];
    float4 c = t.SampleLevel(s, float2((id.x * 4 + 2.5) / 64.0, 0.3), 0);
    o[id.x] = (uint)(c.x * 255) + ((uint)(c.y * 255) << 8) + bb.Load(id.x * 4) * 65536 + kk.v.y;
}
float4 ps_heap(VO i) : SV_Target {
    Texture2D<float4> t = ResourceDescriptorHeap[NonUniformResourceIndex(hk_tex + ((uint)i.pos.x >> 5))];
    SamplerState s = SamplerDescriptorHeap[hk_samp];
    return t.Sample(s, i.col.xy * 1.5);
}
[numthreads(16, 1, 1)]
void cs_hatom(uint3 id : SV_DispatchThreadID) {
    RWByteAddressBuffer o = ResourceDescriptorHeap[hk_out];
    uint old;
    o.InterlockedAdd(0, id.x, old);
    o.InterlockedMax(4, id.x * 3);
    o.Store(8 + id.x * 4, old < 200 ? 1 : 0);
    RWStructuredBuffer<uint> s = ResourceDescriptorHeap[hk_out + 1];
    InterlockedOr(s[id.x & 3], 1u << id.x);
}
float4 ps_col66(VD i) : SV_Target { return i.col * 0.5 + qcol * 0.25; }
[numthreads(64, 1, 1)]
void cs_root66(uint3 id : SV_DispatchThreadID) { outb.Store(id.x * 4, id.x * mulk + addk + 7); }
#endif

[numthreads(64, 1, 1)]
void cs_wave(uint3 id : SV_DispatchThreadID) {
    uint i = id.x, b = i * 64;
    outb.Store(b + 0, WaveActiveSum(i));
    outb.Store(b + 4, WavePrefixSum(i));
    outb.Store(b + 8, WaveActiveBallot(i & 1).x);
    outb.Store(b + 12, WaveReadLaneAt(i * 3, 5));
    outb.Store(b + 16, WaveReadLaneFirst(i + 100));
    outb.Store(b + 20, (WaveIsFirstLane() ? 1 : 0) | (WaveActiveAllEqual(i / 32) ? 2 : 0) | (WaveActiveAnyTrue(i == 7) ? 4 : 0) | (WaveActiveAllTrue(i < 40) ? 8 : 0));
    outb.Store(b + 24, WaveActiveMax(i ^ 5) + WaveActiveMin(i + 3) * 1000);
    outb.Store(b + 28, WaveActiveBitOr(1u << (i & 7)) + (WaveActiveBitAnd(~(1u << (i & 15))) >> 8) + (WaveActiveBitXor(i) << 24));
    outb.Store(b + 32, WaveActiveCountBits(i % 3 == 0) + WavePrefixCountBits(i & 1) * 256);
    outb.Store(b + 36, asuint(WaveActiveSum((float)i * 0.5) + WavePrefixProduct(i < 4 ? 2.0f : 1.0f)));
    outb.Store(b + 40, WaveGetLaneCount() * 1000 + WaveGetLaneIndex());
    outb.Store(b + 44, (uint)WaveActiveMin((int)i - 20) + (uint)WaveActiveMax(-(int)i) * 7);
    uint d = 0;
    if (i & 1) d = WaveActiveSum(i) + WaveReadLaneFirst(i) * 10000 + WaveActiveCountBits(true) * 1000000;
    else if (i % 4 == 0) d = WavePrefixSum(1u) + (WaveIsFirstLane() ? 500 : 0);
    outb.Store(b + 48, d);
    outb.Store(b + 52, WaveActiveProduct(i < 3 ? i + 2 : 1u) + WavePrefixProduct(i % 8 == 1 ? 3u : 1u) * 100);
    outb.Store(b + 56, asuint(WaveActiveMax(i == 9 ? 2.5f : -1.0f)));
    outb.Store(b + 60, WaveActiveBallot(i > 40).y);
}
float4 ps_quad(VO i) : SV_Target {
    float x = i.pos.x, y = i.pos.y;
    float4 c = float4(QuadReadAcrossX(x) / 64, QuadReadAcrossY(y) / 64, QuadReadAcrossDiagonal(x + y) / 128, QuadReadLaneAt(x * 2 + y, 2) / 192);
    return WaveActiveAllTrue(true) ? c : c * 0.5;
}
[numthreads(32, 1, 1)]
void cs_int64(uint3 id : SV_DispatchThreadID) {
    uint64_t v = (uint64_t)(id.x + 1) * 0x9E3779B97F4A7C15ull;
    v ^= v >> 29;
    v += (uint64_t)id.x << 40;
    int64_t s = (int64_t)v >> 7;
    uint64_t m = WaveActiveSum((uint64_t)id.x << 33);
    uint b = id.x * 64;
    outb.Store2(b + 0, uint2((uint)v, (uint)(v >> 32)));
    outb.Store2(b + 8, uint2((uint)s, (uint)((uint64_t)s >> 32)));
    outb.Store2(b + 16, uint2((uint)m, (uint)(m >> 32) + (v > 0x8000000000000000ull ? 0x10000000u : 0u)));
    uint64_t p = WavePrefixSum(v) ^ WaveReadLaneAt(v, 7) ^ WaveActiveBitOr(1ull << (id.x + 20));
    outb.Store2(b + 24, uint2((uint)p, (uint)(p >> 32)));
    int64_t mx = WaveActiveMax(s) - WaveActiveMin(-s);
    outb.Store2(b + 32, uint2((uint)mx, (uint)((uint64_t)mx >> 32)));
    uint64_t d = 0;
    if (id.x % 3 == 1) d = WavePrefixSum((uint64_t)id.x << 31) + WaveReadLaneFirst(v) + WavePrefixProduct((uint64_t)id.x | 1);
    outb.Store2(b + 40, uint2((uint)d, (uint)(d >> 32)));
    uint64_t q = WaveActiveProduct((uint64_t)(id.x & 3) + 1) + WaveActiveBitAnd(~(1ull << (id.x + 30))) + WaveActiveBitXor(v);
    outb.Store2(b + 48, uint2((uint)q, (uint)(q >> 32)));
    outb.Store2(b + 56, uint2(WaveActiveAllEqual(v >> 60) ? 1u : 0u, WaveActiveAllEqual((uint64_t)7 << 40) ? 1u : 0u));
}

Texture2DArray<float4> vt_arr : register(t0);
TextureCube<float4> vt_cube : register(t1);
Texture3D<float4> vt_vol : register(t2);
Texture2D<float4> vt_null : register(t3);
Texture2D<float> vt_d24 : register(t4);
Texture2D<uint2> vt_s8 : register(t5);
Buffer<float4> vt_nbuf : register(t6);
Texture2D<float4> vt_mip : register(t7);
Texture2D<float> vt_d32 : register(t8);
Texture2D<uint2> vt_s32 : register(t9);
[numthreads(16, 1, 1)]
void cs_views(uint3 id : SV_DispatchThreadID) {
    uint i = id.x, b = i * 160;
    float2 uv = float2((i % 4) + 0.5, (i / 4) + 0.5) / 4;
    const float3 dirs[6] = { float3(1, 0, 0), float3(-1, 0, 0), float3(0, 1, 0), float3(0, -1, 0), float3(0, 0, 1), float3(0, 0, -1) };
    float3 dir = dirs[i % 6];
    dir += (1 - abs(dir)) * float3(uv - 0.5, uv.x - 0.5) * 0.5;
    int3 px = int3(i * 4, i * 3, 0);
    uint w, h, e, l, w3, h3, d3, l3;
    vt_arr.GetDimensions(0, w, h, e, l);
    vt_vol.GetDimensions(0, w3, h3, d3, l3);
    uint mw, mh, ml;
    vt_mip.GetDimensions(0, mw, mh, ml);
    outb.Store4(b + 0, asuint(vt_arr.SampleLevel(smp, float3(uv, i % 3), 0)));
    outb.Store4(b + 16, asuint(vt_cube.SampleLevel(smp, dir, 0)));
    outb.Store4(b + 32, asuint(vt_vol.SampleLevel(smp, float3(uv, ((i % 4) + 0.5) / 4), 0)));
    outb.Store4(b + 48, asuint(vt_null.SampleLevel(smp, uv, 0) + vt_null.Load(int3(i % 4, 0, 0)) + vt_nbuf[i] + float4(0, 0, 0, 0.5)));
    outb.Store4(b + 64, uint4(asuint(vt_d24.Load(px)), vt_s8.Load(px).y, asuint(vt_d32.Load(px)), vt_s32.Load(px).y));
    outb.Store4(b + 80, asuint(vt_mip.SampleLevel(smp, uv, 0)));
    outb.Store4(b + 96, uint4(w, h, e, l));
    outb.Store4(b + 112, uint4(w3, h3, d3, l3));
    outb.Store4(b + 128, uint4(mw, mh, ml, 0));
    outb.Store4(b + 144, asuint(vt_arr.Load(int4(i % 4, i / 4, 2, 0)) + vt_vol.Load(int4(i % 4, 3, i / 4, 0))));
}
RWTexture3D<float4> vu_vol : register(u0);
RWTexture2DArray<float4> vu_mip : register(u1);
[numthreads(4, 4, 4)]
void cs_vol(uint3 id : SV_DispatchThreadID) {
    vu_vol[id] = float4(id / 4.0, 1) * 0.5 + vu_vol[id] * 0.5;
    if (id.z == 0) vu_mip[uint3(id.xy, 0)] = float4(id.yx / 4.0, 0.75, 1);
}
