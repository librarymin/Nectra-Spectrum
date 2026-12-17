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
QImage renderQt(const prism::Scene& scene,const prism::Settings& settings,const QImage& bg,const QImage& art,const prism::gpu::Layer* gpuLayer,bool transparent){
 QImage im(scene.width,scene.height,transparent?QImage::Format_RGBA8888_Premultiplied:QImage::Format_RGBA8888);if(transparent)im.fill(Qt::transparent);else im.fill(color(scene.background));QPainter p(&im);p.setRenderHints(QPainter::Antialiasing|QPainter::SmoothPixmapTransform);float s=std::min(scene.width,scene.height);QPointF c=point(scene.center);
 if(!transparent&&!bg.isNull()){cover(p,bg,QRectF(0,0,scene.width,scene.height));p.fillRect(im.rect(),QColor::fromRgbF(0,0,0,std::clamp(settings.dim/100.f,0.f,.9f)));}
 else if(!transparent&&scene.backgroundMode==2){QRadialGradient halo(point(scene.backgroundCenter),s*.8f);halo.setColorAt(0,color(scene.accent,scene.backgroundGlow));halo.setColorAt(1,color(scene.accent,0));p.fillRect(im.rect(),halo);}
 else if(!transparent&&scene.backgroundMode==0){QRadialGradient halo(c,s*.72);halo.setColorAt(0,color(scene.accent,.14f));halo.setColorAt(.52,color(scene.primary,.035f));halo.setColorAt(1,QColor(0,0,0,75));p.fillRect(im.rect(),halo);}
 if(!art.isNull()){float radius=scene.linear?scene.innerRadius*.6f:scene.innerRadius;QPointF ac=scene.linear?c-QPointF(0,s*.11):c;QRectF rect(ac-QPointF(radius,radius),QSizeF(radius*2,radius*2));QPainterPath clip;clip.addEllipse(rect);p.save();p.setClipPath(clip);cover(p,art,rect);if(settings.showText)p.fillRect(rect,QColor(0,0,0,75));p.restore();}
 prism::gpu::Layer cpuBloom;
 if(!gpuLayer&&scene.bloom.enabled&&scene.bloom.strength>0&&!scene.objects.empty()){cpuBloom=prism::gpu::applyBloom(prism::gpu::referenceLayer(scene),scene.bloom);gpuLayer=&cpuBloom;}
 if(gpuLayer&&gpuLayer->width==scene.width&&gpuLayer->height==scene.height&&gpuLayer->rgba.size()==static_cast<size_t>(scene.width)*scene.height*4){
  const QImage layer(gpuLayer->rgba.data(),scene.width,scene.height,scene.width*4,QImage::Format_RGBA8888_Premultiplied);
  p.drawImage(QPointF(0,0),layer);
 }else{for(const auto& v:scene.objects){if(v.glow>.3f){primitive(p,v,v.width+v.glow*1.8f,color(v.color,.07f));primitive(p,v,v.width+v.glow*.8f,color(v.color,.16f));}primitive(p,v,v.width,color(v.color));}}
 if(settings.showText){const auto title=QString::fromUtf8(settings.title.data(),static_cast<qsizetype>(settings.title.size()));const auto artist=QString::fromUtf8(settings.artist.data(),static_cast<qsizetype>(settings.artist.size()));float centerY=scene.linear?c.y()-s*.10f:c.y(),width=scene.linear?std::min(float(scene.width)*.79f,s):scene.innerRadius*1.83f;
  QFont font("Segoe UI");font.setPixelSize(std::max(9,int(s*.045f)));font.setWeight(QFont::DemiBold);p.setFont(font);bool light=!transparent&&bg.isNull()&&art.isNull()&&(scene.background.r*.2126f+scene.background.g*.7152f+scene.background.b*.0722f)>.65f;p.setPen(light?QColor("#263345"):QColor(Qt::white));QFontMetrics fm(font);const auto elided=fm.elidedText(title,Qt::ElideRight,std::max(10,int(width)));p.drawText(QRectF(c.x()-width/2,centerY-s*.05f,width,s*.063f),Qt::AlignCenter,elided);
  font.setWeight(QFont::Normal);font.setPixelSize(std::max(8,int(s*.018f)));p.setFont(font);p.setPen(QColor(light?"#53647e":"#c7cedc"));p.drawText(QRectF(c.x()-width/2,centerY+s*.016f,width,s*.04f),Qt::AlignCenter,QFontMetrics(font).elidedText(artist,Qt::ElideRight,std::max(10,int(width))));}
 p.end();return transparent?im.convertToFormat(QImage::Format_RGBA8888):im;
}

void QtRenderer::reset(){gpu.reset();attempted=false;failure.clear();status_="CPU";mode_.clear();}
void QtRenderer::prepare(const QString& mode){
 if(mode_!=mode){reset();mode_=mode;}
 if(mode!="cpu"&&!attempted){attempted=true;try{gpu=std::make_unique<prism::gpu::Renderer>();}catch(const std::exception& e){failure=QString::fromUtf8(e.what());}}
}
QImage QtRenderer::render(const prism::Scene& scene,const prism::Settings& config,const QImage& bg,const QImage& artwork,const QString& mode,bool transparent){
 const auto started=std::chrono::steady_clock::now();
 auto timed=[&](QImage image,QString label,double gpuMs=-1){const double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-started).count();status_=label+" · render "+QString::number(ms,'f',1)+" ms";if(gpuMs>=0)status_+=" · GPU "+QString::number(gpuMs,'f',1)+" ms";return image;};
 prepare(mode);
 if(mode=="cpu")return timed(renderQt(scene,config,bg,artwork,nullptr,transparent),scene.bloom.enabled?"CPU / Bloom":"CPU / QPainter");
 if(gpu){try{auto layer=gpu->render(scene);return timed(renderQt(scene,config,bg,artwork,&layer,transparent),"DirectX 12 / "+QString::fromStdString(gpu->adapter()),gpu->timings().gpuMs);}catch(const std::exception& e){failure=QString::fromUtf8(e.what());gpu.reset();}}
 if(mode=="d3d12")throw std::runtime_error(("DirectX 12: "+failure).toUtf8().toStdString());
 return timed(renderQt(scene,config,bg,artwork,nullptr,transparent),"CPU fallback / "+failure);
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
    auto layer=gpu->collect();const auto timing=gpu->timings();if(timing.gpuMs>=0){gpuMs+=timing.gpuMs;++timed;}
    images.push_back(renderQt(scene,config,bg,artwork,&layer,transparent));
   }
   const double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-started).count()/scenes.size();
   status_="DirectX 12 / "+QString::fromStdString(gpu->adapter())+" · async "+QString::number(qulonglong(scenes.size()))+" · "+QString::number(ms,'f',1)+" ms/frame";
   if(timed)status_+=" · GPU "+QString::number(gpuMs/timed,'f',1)+" ms";
   return images;
  }catch(const std::exception& e){failure=QString::fromUtf8(e.what());gpu.reset();images.clear();}
 }
 if(mode=="d3d12")throw std::runtime_error(("DirectX 12: "+failure).toUtf8().toStdString());
 // No batch images have been published to the encoder yet. Re-render the
 // same scenes on CPU if auto mode failed; never re-run stateful analysis.
 for(const auto& scene:scenes)images.push_back(render(scene,config,bg,artwork,mode,transparent));
 return images;
}
