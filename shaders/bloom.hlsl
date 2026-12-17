// Fullscreen three-pass half-resolution bloom.
Texture2D<float4> sourceTexture : register(t0);
Texture2D<float4> glowTexture : register(t1);
SamplerState linearClamp : register(s0);
cbuffer BloomConstants : register(b0) {
 float2 stepUV;
 float threshold;
 float gain;
 float mode; // 0: bright horizontal + downsample, 1: vertical, 2: composite, 3: opaque output
 float bgR;
 float bgG;
 float bgB;
};
struct Fullscreen { float4 position : SV_POSITION; float2 uv : TEXCOORD0; };
Fullscreen BloomVS(uint id:SV_VertexID){
 Fullscreen o;
 float2 uv=float2((id<<1)&2,id&2);
 o.uv=uv;
 o.position=float4(uv.x*2-1,1-uv.y*2,0,1);
 return o;
}
float4 extract(float4 p){
 float factor=smoothstep(threshold,min(1.0,threshold+0.2),max(p.r,max(p.g,p.b)));
 return p*factor;
}
float4 BloomPS(Fullscreen p):SV_TARGET{
 if(mode>2.5){
  float4 fg=sourceTexture.Load(int3(int2(p.position.xy),0));
  return float4(saturate(fg.rgb+float3(bgR,bgG,bgB)*(1-fg.a)),1);
 }
 if(mode>1.5){
  float4 base=sourceTexture.Sample(linearClamp,p.uv);
  float4 halo=saturate(glowTexture.Sample(linearClamp,p.uv)*gain);
  return base+halo*(1.0-base.a);
 }
 const float weights[5]={0.06,0.24,0.4,0.24,0.06};
 float4 result=0;
 [unroll] for(int i=0;i<5;i++){
  float4 q=sourceTexture.Sample(linearClamp,p.uv+float(i-2)*stepUV);
  if(mode<0.5)q=extract(q);
  result+=q*weights[i];
 }
 return result;
}
