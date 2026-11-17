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
