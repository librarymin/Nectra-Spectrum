// One instanced quad covers each line capsule, dot or ring. All coordinates
// are in output pixels. Render target is transparent RGBA8 premultiplied.
cbuffer Surface : register(b0) { float2 viewportSize; float cinematic; }
struct VertexInput {
 float2 fromPoint : FROMPOINT;
 float2 toPoint : TOPOINT;
 float4 parameters : PARAMETERS; // radius, width, glow, kind (0 line, 1 dot, 2 ring, 3 flat line)
 float4 color : COLOR;
};
struct PixelInput {
 float4 position : SV_POSITION;
 nointerpolation float2 fromPoint : FROMPOINT;
 nointerpolation float2 toPoint : TOPOINT;
 nointerpolation float4 parameters : PARAMETERS;
 nointerpolation float4 color : COLOR;
};
PixelInput VSMain(VertexInput v, uint vertexId : SV_VertexID) {
 static const float2 corners[6] = {
  float2(0,0),float2(1,0),float2(0,1),
  float2(0,1),float2(1,0),float2(1,1)
 };
 float kind=v.parameters.w;
 float halfWidth=(kind==1.0) ? v.parameters.x : v.parameters.y*0.5;
 float extent=halfWidth + ((kind==2.0)?v.parameters.x:0.0) + v.parameters.z + 1.0;
 float2 endPoint=(kind==0.0||kind==3.0)?v.toPoint:v.fromPoint;
 float2 lo=min(v.fromPoint,endPoint)-extent;
 float2 hi=max(v.fromPoint,endPoint)+extent;
 float2 q=lerp(lo,hi,corners[vertexId]);
 PixelInput o;
 o.position=float4(q.x*2.0/viewportSize.x-1.0,1.0-q.y*2.0/viewportSize.y,0,1);
 o.fromPoint=v.fromPoint;o.toPoint=v.toPoint;o.parameters=v.parameters;o.color=v.color;
 return o;
}
float coverageAt(PixelInput p,float2 offset,bool highQuality) {
 float kind=p.parameters.w;
 float halfWidth=(kind==1.0)?p.parameters.x:p.parameters.y*0.5;
 float2 d=p.position.xy+offset-p.fromPoint;
 if(kind==0.0) {
  float2 v=p.toPoint-p.fromPoint;
  float l=dot(v,v);
  d-=v*((l>1e-8)?saturate(dot(d,v)/max(l,1e-8)):0.0);
 }
 float dist=length(d);
 if(kind==3.0) {
  float2 v=p.toPoint-p.fromPoint;
  float l=length(v);
  float along=l>1e-5?dot(d,v)/l:d.x;
  float across=l>1e-5?(d.x*v.y-d.y*v.x)/l:d.y;
  float2 q=float2(abs(along-l*0.5)-l*0.5,abs(across)-halfWidth);
  dist=halfWidth+length(max(q,0.0))+min(max(q.x,q.y),0.0);
 }
 if(kind==2.0)dist=abs(dist-p.parameters.x);
 float a=highQuality?saturate((halfWidth+0.25-dist)*2.0):saturate(halfWidth+0.5-dist);
 if(p.parameters.z>0.0 && dist>=halfWidth) {
  float t=saturate(1.0-(dist-halfWidth)/p.parameters.z);
  a=max(a,t*t*0.23);
 }
 a*=p.color.a;
 return a;
}
float4 PSMain(PixelInput p) : SV_TARGET {
 float a;
 if(cinematic>0.5){
  a=0.25*(coverageAt(p,float2(-0.125,-0.375),true)+coverageAt(p,float2(0.375,-0.125),true)+coverageAt(p,float2(-0.375,0.125),true)+coverageAt(p,float2(0.125,0.375),true));
 }else a=coverageAt(p,float2(0,0),false);
 return float4(p.color.rgb*a,a);
}
