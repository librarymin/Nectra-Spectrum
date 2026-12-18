// Fullscreen three-pass half-resolution bloom.
Texture2D<float4> sourceTexture : register(t0);
Texture2D<float4> glowTexture : register(t1);
SamplerState linearClamp : register(s0);
cbuffer BloomConstants : register(b0) {
 float2 stepUV;
 float threshold;
 float gain;
 float mode; // 0/1/2 classic, 3 opaque output, 4/5/6 cinematic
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
 if(mode==3.0){
  float4 fg=sourceTexture.Load(int3(int2(p.position.xy),0));
  return float4(saturate(fg.rgb+float3(bgR,bgG,bgB)*(1-fg.a)),1);
 }
 if(mode==2.0||mode==6.0){
  float4 base=sourceTexture.Sample(linearClamp,p.uv);
  float4 halo=saturate(glowTexture.Sample(linearClamp,p.uv)*gain);
  float4 result=base+halo*(1.0-base.a);
  if(mode==6.0 && halo.a>0.0 && base.a<1.0){
   // A stable 4x4 ordered pattern at the final RGBA8 quantization boundary.
   const float bayer[16]={0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5};
   int2 xy=int2(p.position.xy)&int2(3,3);
   result=saturate(result+(bayer[xy.y*4+xy.x]-7.5)/(16.0*255.0));
  }
  return result;
 }
 if(mode>=4.0){
  const float wide[9]={0.035,0.065,0.115,0.17,0.23,0.17,0.115,0.065,0.035};
  float4 outColor=0;
  [unroll] for(int j=0;j<9;j++){
   float4 q=sourceTexture.Sample(linearClamp,p.uv+float(j-4)*stepUV);
   if(mode==4.0)q=extract(q);
   outColor+=q*wide[j];
  }
  return outColor;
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
