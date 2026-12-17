#pragma once
#include "prism.hpp"
#include "backend.hpp"
#include <QImage>
#include <QString>
#include <memory>
#include <vector>
QImage renderQt(const prism::Scene&,const prism::Settings&,const QImage& background={},const QImage& artwork={},const prism::gpu::Layer* gpuLayer=nullptr,bool transparent=false);
// One context per thread: independently owns a GPU device, queue, and fences.
// auto tries hardware once then retains a CPU fallback; forced d3d12 throws.
class QtRenderer {
 std::unique_ptr<prism::gpu::Renderer> gpu;
 QString mode_,status_="CPU";
 QString failure;
 bool attempted=false;
 void prepare(const QString& mode);
public:
 QImage render(const prism::Scene&,const prism::Settings&,const QImage&,const QImage&,const QString& mode,bool transparent=false);
 unsigned preferredDepth(int width,int height,const QString& mode);
 std::vector<QImage> renderBatch(const std::vector<prism::Scene>&,const prism::Settings&,const QImage&,const QImage&,const QString& mode,bool transparent=false);
 QString status()const{return status_;}
 void reset();
};
