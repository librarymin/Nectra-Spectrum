#include "qt_renderer.hpp"
#include "bloom.hpp"
#include <QColor>
#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>
#include <QFont>
#include <QFontMetrics>
#include <algorithm>
#include <cmath>
#include <exception>
#include <chrono>
#include <cstring>
#include <stdexcept>
namespace {
QColor color(prism::Color c,float opacity=1){return QColor::fromRgbF(std::clamp(c.r,0.f,1.f),std::clamp(c.g,0.f,1.f),std::clamp(c.b,0.f,1.f),std::clamp(c.a*opacity,0.f,1.f));}
QPointF point(prism::Vec v){return {v.x,v.y};}
void cover(QPainter& p,const QImage& im,QRectF rect){if(im.isNull())return;double f=std::max(rect.width()/im.width(),rect.height()/im.height());QSizeF size(im.width()*f,im.height()*f);p.drawImage(QRectF(rect.center()-QPointF(size.width()/2,size.height()/2),size),im);}
void primitive(QPainter& p,const prism::Primitive& v,float width,QColor c){
 QPen pen(c,width,Qt::SolidLine,v.kind==prism::Kind::FlatLine?Qt::FlatCap:Qt::RoundCap,Qt::RoundJoin);p.setPen(pen);p.setBrush(Qt::NoBrush);
 switch(v.kind){case prism::Kind::FlatLine:case prism::Kind::Line:p.drawLine(point(v.from),point(v.to));break;case prism::Kind::Ring:p.drawEllipse(point(v.from),v.radius,v.radius);break;case prism::Kind::Dot:p.setPen(Qt::NoPen);p.setBrush(c);p.drawEllipse(point(v.from),v.radius+width/2,v.radius+width/2);break;}
}
}
namespace {
QImage composeBackground(const prism::Scene& scene,const prism::Settings& settings,const QImage& bg,bool transparent){
 QImage im(scene.width,scene.height,transparent?QImage::Format_RGBA8888_Premultiplied:QImage::Format_RGBA8888);
 if(transparent){im.fill(Qt::transparent);return im;}
 im.fill(color(scene.background));QPainter p(&im);p.setRenderHints(QPainter::Antialiasing|QPainter::SmoothPixmapTransform);
 float s=std::min(scene.width,scene.height);QPointF c=point(scene.center);
 if(!bg.isNull()){cover(p,bg,QRectF(0,0,scene.width,scene.height));p.fillRect(im.rect(),QColor::fromRgbF(0,0,0,std::clamp(settings.dim/100.f,0.f,.9f)));}
 else if(scene.backgroundMode==2){QRadialGradient halo(point(scene.backgroundCenter),s*.8f);halo.setColorAt(0,color(scene.accent,scene.backgroundGlow));halo.setColorAt(1,color(scene.accent,0));p.fillRect(im.rect(),halo);}
 else if(scene.backgroundMode==0){QRadialGradient halo(c,s*.72);halo.setColorAt(0,color(scene.accent,.14f));halo.setColorAt(.52,color(scene.primary,.035f));halo.setColorAt(1,QColor(0,0,0,75));p.fillRect(im.rect(),halo);}
 p.end();return im;
}
QImage renderComposed(const prism::Scene& scene,const prism::Settings& settings,const QImage& bg,const QImage& art,prism::gpu::LayerView gpuLayer,bool transparent,QtBackgroundCache* cache){
 QImage im;
 // Cache only static background modes (or a fixed imported background image).
 // Reuse immutable QImage storage; painting detaches, protecting the cached pixels.
 if(cache&&!transparent&&(!bg.isNull()||scene.backgroundMode==0)){
  const auto key=prism::exporting::backgroundKey(scene,settings,!bg.isNull(),static_cast<std::uint64_t>(bg.cacheKey()));
  if(cache->image.isNull()||!(cache->key==key)){cache->key=key;cache->image=composeBackground(scene,settings,bg,false);}
  im=cache->image;
 }else{if(cache)cache->image=QImage();im=composeBackground(scene,settings,bg,transparent);}
 QPainter p(&im);p.setRenderHints(QPainter::Antialiasing|QPainter::SmoothPixmapTransform);float s=std::min(scene.width,scene.height);QPointF c=point(scene.center);
 if(!art.isNull()){float radius=scene.linear?scene.innerRadius*.6f:scene.innerRadius;QPointF ac=scene.linear?c-QPointF(0,s*.11):c;QRectF rect(ac-QPointF(radius,radius),QSizeF(radius*2,radius*2));QPainterPath clip;clip.addEllipse(rect);p.save();p.setClipPath(clip);cover(p,art,rect);if(settings.showText)p.fillRect(rect,QColor(0,0,0,75));p.restore();}
 prism::gpu::Layer cpuBloom;
 if(!gpuLayer.valid()&&(scene.bloom.quality==1||(scene.bloom.enabled&&scene.bloom.strength>0))&&!scene.objects.empty()){cpuBloom=prism::gpu::applyBloom(prism::gpu::referenceLayer(scene),scene.bloom);gpuLayer=prism::gpu::view(cpuBloom);}
 if(gpuLayer.valid()&&gpuLayer.width==scene.width&&gpuLayer.height==scene.height){
  const QImage layer(gpuLayer.bytes.data(),scene.width,scene.height,static_cast<qsizetype>(gpuLayer.stride),QImage::Format_RGBA8888_Premultiplied);
  p.drawImage(QPointF(0,0),layer);
 }else{for(const auto& v:scene.objects){if(v.glow>.3f){primitive(p,v,v.width+v.glow*1.8f,color(v.color,.07f));primitive(p,v,v.width+v.glow*.8f,color(v.color,.16f));}primitive(p,v,v.width,color(v.color));}}
 if(settings.showText){const auto title=QString::fromUtf8(settings.title.data(),static_cast<qsizetype>(settings.title.size()));const auto artist=QString::fromUtf8(settings.artist.data(),static_cast<qsizetype>(settings.artist.size()));float centerY=scene.linear?c.y()-s*.10f:c.y(),width=scene.linear?std::min(float(scene.width)*.79f,s):scene.innerRadius*1.83f;
  QFont font("Segoe UI");font.setPixelSize(std::max(9,int(s*.045f)));font.setWeight(QFont::DemiBold);p.setFont(font);bool light=!transparent&&bg.isNull()&&art.isNull()&&(scene.background.r*.2126f+scene.background.g*.7152f+scene.background.b*.0722f)>.65f;p.setPen(light?QColor("#263345"):QColor(Qt::white));QFontMetrics fm(font);const auto elided=fm.elidedText(title,Qt::ElideRight,std::max(10,int(width)));p.drawText(QRectF(c.x()-width/2,centerY-s*.05f,width,s*.063f),Qt::AlignCenter,elided);
  font.setWeight(QFont::Normal);font.setPixelSize(std::max(8,int(s*.018f)));p.setFont(font);p.setPen(QColor(light?"#53647e":"#c7cedc"));p.drawText(QRectF(c.x()-width/2,centerY+s*.016f,width,s*.04f),Qt::AlignCenter,QFontMetrics(font).elidedText(artist,Qt::ElideRight,std::max(10,int(width))));}
 p.end();return transparent?im.convertToFormat(QImage::Format_RGBA8888):im;
}

}
QImage renderQt(const prism::Scene& scene,const prism::Settings& settings,const QImage& bg,const QImage& art,const prism::gpu::Layer* gpuLayer,bool transparent){
 return renderComposed(scene,settings,bg,art,gpuLayer?prism::gpu::view(*gpuLayer):prism::gpu::LayerView{},transparent,nullptr);
}
bool verifyExportBackgroundCache(){
 prism::Settings settings;settings.showText=false;
 prism::Scene scene;scene.width=127;scene.height=73;scene.center={63,36};scene.background={.03f,.05f,.09f,1};scene.accent={.2f,.6f,.9f,1};scene.primary={.8f,.3f,.5f,1};
 scene.objects.push_back({prism::Kind::Line,{20,20},{100,50},0,3,{1,.2f,.4f,.7f},0});
 QImage bg(53,59,QImage::Format_RGBA8888);bg.fill(QColor(32,90,120,200));
 QtBackgroundCache cache;
 auto same=[&](const QImage& image,bool transparent){
  return renderComposed(scene,settings,image,{},{},transparent,&cache)==renderQt(scene,settings,image,{},nullptr,transparent);
 };
 for(int mode=0;mode<3;++mode){
  scene.backgroundMode=mode;
  if(!same({},false)||!same({},false))return false;
  scene.center.x+=1;scene.accent.r+=.1f;scene.backgroundCenter={30,40};scene.backgroundGlow=.15f;
  if(!same({},false)||!same(bg,false)||!same(bg,false))return false;
  settings.dim+=7;if(!same(bg,false)||!same(bg,true)||!same({},false))return false;
 }
 // Verify Qt composition with a non-owning padded row view: including
 // imported background, artwork, text and transparent exports.
 auto raw=prism::gpu::referenceLayer(scene);
 constexpr std::size_t stride=512;
 std::vector<unsigned char> padded(stride*scene.height,0xa5);
 for(int y=0;y<scene.height;++y)std::memcpy(padded.data()+y*stride,raw.rgba.data()+y*scene.width*4,scene.width*4);
 prism::gpu::LayerView pixels{scene.width,scene.height,stride,padded};
 settings.showText=true;scene.innerRadius=20;
 for(bool alpha:{false,true}){
  auto direct=renderComposed(scene,settings,bg,bg,pixels,alpha,nullptr);
  auto copied=renderQt(scene,settings,bg,bg,&raw,alpha);
  if(direct.isNull()||direct!=copied)return false;
 }
 // CPU stream path must preserve all output pixels, order and early stop.
 QtRenderer renderer;renderer.enableExportCache(true);
 std::vector<prism::Scene> scenes{scene,scene,scene};scenes[1].center.x+=2;scenes[2].center.y+=3;
 std::size_t count=0;
 if(!renderer.streamBatch(scenes,settings,bg,bg,"cpu",false,[&](QImage image,QString){
  return count<scenes.size()&&image==renderQt(scenes[count++],settings,bg,bg);
 })||count!=scenes.size())return false;
 count=0;
 if(renderer.streamBatch(scenes,settings,bg,bg,"cpu",false,[&](QImage,QString){++count;return false;})||count!=1)return false;
 return true;
}

void QtRenderer::reset(){gpu.reset();readback_={};backgroundCache_={};attempted=false;failure.clear();status_="CPU";mode_.clear();}
void QtRenderer::prepare(const QString& mode){
 if(mode_!=mode){reset();mode_=mode;}
 if(mode!="cpu"&&!attempted){attempted=true;try{gpu=std::make_unique<prism::gpu::Renderer>();}catch(const std::exception& e){failure=QString::fromUtf8(e.what());}}
}
QImage QtRenderer::render(const prism::Scene& scene,const prism::Settings& config,const QImage& bg,const QImage& artwork,const QString& mode,bool transparent){
 const auto started=std::chrono::steady_clock::now();
 auto timed=[&](QImage image,QString label,double gpuMs=-1){const double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-started).count();status_=label+" · render "+QString::number(ms,'f',1)+" ms";if(gpuMs>=0)status_+=" · GPU "+QString::number(gpuMs,'f',1)+" ms";return image;};
 prepare(mode);
 if(mode=="cpu")return timed(renderComposed(scene,config,bg,artwork,{},transparent,cacheBackground_?&backgroundCache_:nullptr),scene.bloom.enabled?"CPU / Bloom":"CPU / QPainter");
 if(gpu){try{gpu->submit(scene);if(cacheBackground_)gpu->collectInto(readback_);else readback_=gpu->collect();auto image=renderComposed(scene,config,bg,artwork,prism::gpu::view(readback_),transparent,cacheBackground_?&backgroundCache_:nullptr);if(!cacheBackground_)readback_={};return timed(std::move(image),"DirectX 12 / "+QString::fromStdString(gpu->adapter()),gpu->timings().gpuMs);}catch(const std::exception& e){failure=QString::fromUtf8(e.what());gpu.reset();readback_={};}}
 if(mode=="d3d12")throw std::runtime_error(("DirectX 12: "+failure).toUtf8().toStdString());
 return timed(renderComposed(scene,config,bg,artwork,{},transparent,cacheBackground_?&backgroundCache_:nullptr),"CPU fallback / "+failure);
}


unsigned QtRenderer::preferredDepth(int w,int h,const QString& mode){prepare(mode);return gpu?gpu->capacity(w,h):1;}

std::vector<QImage> QtRenderer::renderBatch(const std::vector<prism::Scene>& scenes,const prism::Settings& config,const QImage& bg,const QImage& artwork,const QString& mode,bool transparent){
 std::vector<QImage> images;images.reserve(scenes.size());
 if(scenes.empty())return images;
 if(scenes.size()==1){images.push_back(render(scenes.front(),config,bg,artwork,mode,transparent));return images;}
 prepare(mode);
 if(gpu){
  try{
   const auto started=std::chrono::steady_clock::now();
   if(scenes.size()>gpu->capacity(scenes.front().width,scenes.front().height))throw std::logic_error("GPU batch too large");
   // Submit the whole bounded batch without waiting. The shared render targets
   // are used in direct-queue order; each slot owns upload/readback/query data.
   for(const auto& scene:scenes)gpu->submit(scene);
   double gpuMs=0;unsigned timed=0;
   for(const auto& scene:scenes){
    if(cacheBackground_)gpu->collectInto(readback_);else readback_=gpu->collect();const auto timing=gpu->timings();if(timing.gpuMs>=0){gpuMs+=timing.gpuMs;++timed;}
    images.push_back(renderComposed(scene,config,bg,artwork,prism::gpu::view(readback_),transparent,cacheBackground_?&backgroundCache_:nullptr));if(!cacheBackground_)readback_={};
   }
   const double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-started).count()/scenes.size();
   status_="DirectX 12 / "+QString::fromStdString(gpu->adapter())+" · async "+QString::number(qulonglong(scenes.size()))+" · "+QString::number(ms,'f',1)+" ms/frame";
   if(timed)status_+=" · GPU "+QString::number(gpuMs/timed,'f',1)+" ms";
   return images;
  }catch(const std::exception& e){failure=QString::fromUtf8(e.what());gpu.reset();readback_={};images.clear();}
 }
 if(mode=="d3d12")throw std::runtime_error(("DirectX 12: "+failure).toUtf8().toStdString());
 // No batch images have been published to the encoder yet. Re-render the
 // same scenes on CPU if auto mode failed; never re-run stateful analysis.
 for(const auto& scene:scenes)images.push_back(render(scene,config,bg,artwork,mode,transparent));
 return images;
}

bool QtRenderer::streamBatch(const std::vector<prism::Scene>& scenes,const prism::Settings& config,const QImage& bg,const QImage& artwork,const QString& mode,bool transparent,const std::function<bool(QImage,QString)>& sink){
 if(scenes.empty())return true;
 prepare(mode);
 std::size_t done=0;
 auto fail=[&](const std::exception& e){failure=QString::fromUtf8(e.what());gpu.reset();readback_={};};
 if(gpu){
  try{
   if(scenes.size()>gpu->capacity(scenes.front().width,scenes.front().height))throw std::logic_error("GPU batch too large");
   for(const auto& scene:scenes)gpu->submit(scene);
  }catch(const std::exception& e){fail(e);}
  while(gpu&&done<scenes.size()){
   QImage image;
   try{
    const auto begun=std::chrono::steady_clock::now();
    const auto& scene=scenes[done];
    gpu->collectMapped([&](prism::gpu::LayerView pixels){
     image=renderComposed(scene,config,bg,artwork,pixels,transparent,cacheBackground_?&backgroundCache_:nullptr);
    });
    const auto ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begun).count();
    status_="DirectX 12 / "+QString::fromStdString(gpu->adapter())+" · mapped · async "+QString::number(qulonglong(scenes.size()))+" · "+QString::number(ms,'f',1)+" ms";
    const auto timing=gpu->timings();if(timing.gpuMs>=0)status_+=" · GPU "+QString::number(timing.gpuMs,'f',1)+" ms";
   }catch(const std::exception& e){fail(e);break;}
   // Publish OUTSIDE the GPU try/catch. Sink errors are not GPU failures.
   ++done;
   if(!sink(std::move(image),status_)){gpu.reset();return false;}
  }
 }
 if(done==scenes.size())return true;
 if(mode=="d3d12")throw std::runtime_error(("DirectX 12: "+failure).toUtf8().toStdString());
 // Earlier frames are already queued. Only render the unpublished tail.
 for(;done<scenes.size();++done){
  auto image=render(scenes[done],config,bg,artwork,mode,transparent);
  if(!sink(std::move(image),status_))return false;
 }
 return true;
}
