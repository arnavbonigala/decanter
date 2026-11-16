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
