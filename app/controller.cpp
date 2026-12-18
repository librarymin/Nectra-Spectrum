#include "controller.hpp"
#include "encoding.hpp"
#include "output_presets.hpp"
#include "direct_plan.hpp"
#include "native_encoder.hpp"
#include "design.hpp"
#include "motion.hpp"
#include "qt_renderer.hpp"
#include <QBuffer>
#include <QtGlobal>
#include <QColor>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImageReader>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMutexLocker>
#include <QPainter>
#include <QBrush>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>
#include <QCoreApplication>
#include <QStringList>
#include <QTemporaryFile>
#include <QTemporaryDir>
#include <QDateTime>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <exception>
#include <thread>
#include <chrono>
#include "frame_queue.hpp"
#include "export_pipeline.hpp"
#include "export_duration.hpp"
// Qt defines signals as a macro; the portable Scene has a field named signals.
#undef signals
namespace {
const QStringList styles={"bars","wave","dots","double","linear","waveform","orb","landscape","radar","particles"};
const QStringList sourceNames={"sub","bass","mid","treble","full","beat"};
const QStringList effectNames={"spectrum","pulse","particles","shockwave","bloom","rotation","zoom","chroma"};
const QStringList effectLabels={"Spectrum","Pulse","Particles","Shockwave","Bloom","Rotation","Camera","Chroma"};
const QStringList resolutions={"1920x1080","1280x720","1080x1920","1080x1080","3840x2160"};
const QStringList encoders={"auto","cpu","nvenc","direct"};
const QStringList designKeys={"style","count","radius","barLength","glow","dim","mirror","showText","postBloom","renderQuality","opticalHalo","prismaticCore","particleDepth","echoTint","bloomStrength","bloomThreshold","bloomRadius","particleDensity","particleSpeed","particleTrail","particleMode","particleLife","particleSize","motionZoom","motionShake","motionSpin","echoAmount","echoMs","glitchAmount","color1","color2","color3","bgColor","colorMode","gradientMid","gradientAngle","barWidth","barGap","barCap","barDirection","backgroundMode","backgroundIntensity","backgroundSpeed"};
const int maxPersonalPresets=64;
QString presetName(const QString& name){auto n=name.trimmed();if(n.isEmpty()||n.size()>64)return {};for(const QChar c:n)if(c.category()==QChar::Other_Control)return {};return n;}
QString findPreset(const QJsonObject& data,const QString& name){for(auto it=data.constBegin();it!=data.constEnd();++it)if(it.key().compare(name,Qt::CaseInsensitive)==0)return it.key();return {};}
const QStringList codecs={"h264","hevc","av1","prores","png"};
const QStringList containers={"mp4","mkv"};
const QStringList graphicsOptions={"auto","cpu","d3d12"};
QString ffmpeg(){auto x=qEnvironmentVariable("NECTRA_SPECTRUM_FFMPEG");if(x.isEmpty())x=qEnvironmentVariable("PRISM_FFMPEG");if(!x.isEmpty())return x;
#ifdef Q_OS_WIN
 auto local=QDir(QCoreApplication::applicationDirPath()).filePath("ffmpeg.exe");if(QFileInfo(local).isFile())return local;
#endif
 return QStringLiteral("ffmpeg");}
QString colorString(prism::Color c){return QColor::fromRgbF(c.r,c.g,c.b).name();}
prism::Color readColor(const QVariant& v,prism::Color fallback){QColor c(v.toString());return c.isValid()?prism::Color{(float)c.redF(),(float)c.greenF(),(float)c.blueF(),1}:fallback;}
double number(QVariant v,double fallback,double lo,double hi){bool ok=false;double d=v.toDouble(&ok);return ok&&std::isfinite(d)?std::clamp(d,lo,hi):fallback;}
QString toQString(const std::string& s){return QString::fromUtf8(s.data(),static_cast<qsizetype>(s.size()));}
std::string toStd(QString s){return s.left(100).toUtf8().toStdString();}
QJsonValue imageJSON(const QImage& im){if(im.isNull())return QJsonValue();QByteArray b;QBuffer buffer(&b);buffer.open(QIODevice::WriteOnly);if(!im.save(&buffer,"PNG"))return QJsonValue();return "data:image/png;base64,"+QString::fromLatin1(b.toBase64());}
QImage decodeImage(const QJsonValue& value){QString v=value.toString();if(!v.startsWith("data:image/")||v.size()>30*1024*1024)return {};auto pos=v.indexOf(";base64,");if(pos<0)return {};QByteArray data=QByteArray::fromBase64(v.mid(pos+8).toLatin1());QBuffer buffer(&data);buffer.open(QIODevice::ReadOnly);QImageReader rd(&buffer);auto size=rd.size();if(!size.isValid()||qint64(size.width())*size.height()>30000000)return {};if(size.width()>1800||size.height()>1800)rd.setScaledSize(size.scaled(1800,1800,Qt::KeepAspectRatio));return rd.read();}
QImage readImage(const QString& file){QImageReader rd(file);rd.setAutoTransform(true);QSize size=rd.size();if(!size.isValid()||qint64(size.width())*size.height()>100000000)return {};if(size.width()>1800||size.height()>1800)rd.setScaledSize(size.scaled(1800,1800,Qt::KeepAspectRatio));return rd.read();}
QJsonArray timelineJson(const prism::Timeline& timeline){
 QJsonArray output;for(const auto& l:timeline.layers){QJsonArray values,keys;for(int i=0;i<prism::propertyCount;i++){values.append(double(l.values[i]));for(auto k:l.tracks[i])keys.append(QJsonObject{{"property",i},{"time",k.time},{"value",double(k.value)},{"interpolation",static_cast<int>(k.interpolation)}});}
 output.append(QJsonObject{{"id",int(l.id)},{"name",toQString(l.name)},{"enabled",l.enabled},{"style",l.style},{"start",l.start},{"end",l.end},{"values",values},{"keys",keys}});}
 return output;
}
prism::Timeline readTimeline(QJsonArray a){prism::Timeline t;t.layers.clear();
 for(int i=0;i<a.size()&&i<int(prism::maxLayers);i++){if(!a[i].isObject())continue;auto o=a[i].toObject();prism::Layer l;l.id=static_cast<uint32_t>(std::clamp(o.value("id").toInt(i+1),1,1000000000));l.name=toStd(o.value("name").toString(QString("Spectrum %1").arg(i+1)));l.enabled=o.value("enabled").toBool(true);l.style=std::clamp(o.value("style").toInt(-1),-1,9);l.start=o.value("start").toDouble(0);l.end=o.value("end").toDouble(-1);auto values=o.value("values").toArray();for(int j=0;j<prism::propertyCount&&j<values.size();j++)if(values[j].isDouble())l.setBase(static_cast<prism::Property>(j),float(values[j].toDouble()));auto keys=o.value("keys").toArray();for(int j=0;j<keys.size()&&j<prism::propertyCount*512;j++){auto k=keys[j].toObject();int prop=k.value("property").toInt(-1);if(prop<0||prop>=prism::propertyCount||!k.value("time").isDouble()||!k.value("value").isDouble())continue;l.setKey(static_cast<prism::Property>(prop),k.value("time").toDouble(),float(k.value("value").toDouble()),static_cast<prism::Interpolation>(std::clamp(k.value("interpolation").toInt(1),0,4)));}t.layers.push_back(std::move(l));}
 t.normalize();return t;
}
QJsonArray nodeJson(const prism::NodeLayout& layout){QJsonArray a;for(auto p:layout.nodes)a.append(QJsonObject{{"x",double(p.x)},{"y",double(p.y)}});return a;}
prism::NodeLayout readNodes(const QJsonArray& a){prism::NodeLayout l;for(int i=0;i<a.size()&&i<int(l.nodes.size());i++){auto o=a[i].toObject();if(o.value("x").isDouble()&&o.value("y").isDouble())l.move(i,float(o.value("x").toDouble()),float(o.value("y").toDouble()));}return l;}

}
Controller::Controller(QObject* parent):QObject(parent){
 if(QCoreApplication::arguments().contains("--smoke-test"))graphics="cpu";
 uiTheme=QSettings().value(QStringLiteral("uiTheme"),QStringLiteral("dark")).toString();if(uiTheme!="dark"&&uiTheme!="light"&&uiTheme!="pastel")uiTheme="dark";
 player.setAudioOutput(&speaker);speaker.setVolume(.8);
 connect(&player,&QMediaPlayer::positionChanged,this,[this]{emit mediaChanged();});
 connect(&player,&QMediaPlayer::playbackStateChanged,this,[this]{previewMedia.reset();emit mediaChanged();});
 connect(&player,&QMediaPlayer::errorOccurred,this,[this](QMediaPlayer::Error,const QString& msg){setStatus("재생 오류: "+msg);});
 decoder.setProcessChannelMode(QProcess::SeparateChannels);
 connect(&decoder,&QProcess::readyReadStandardOutput,this,[this]{decodeData+=decoder.readAllStandardOutput();if(decodeData.size()>700000000){decoder.kill();setStatus("음원 길이 제한 초과");}});
 connect(&decoder,&QProcess::errorOccurred,this,[this](QProcess::ProcessError err){if(err==QProcess::FailedToStart){decodeActive=false;decodeData.clear();setStatus("FFmpeg가 PATH에 있는지 확인하세요.");}});
 connect(&decoder,qOverload<int,QProcess::ExitStatus>(&QProcess::finished),this,[this](int code,QProcess::ExitStatus exit){
  decodeData+=decoder.readAllStandardOutput();decodeActive=false;
  if(code||exit!=QProcess::NormalExit||decodeData.isEmpty()||decodeData.size()%4||decodeData.size()>700000000){decodeData.clear();setStatus("음원 분석 실패 또는 취소: "+QString::fromUtf8(decoder.readAllStandardError()).right(220));return;}
  auto pcm=std::make_shared<std::vector<float>>(static_cast<size_t>(decodeData.size()/4));std::memcpy(pcm->data(),decodeData.constData(),static_cast<size_t>(decodeData.size()));decodeData.clear();previewEngine.clearAudioCache();samples=pcm;waveEnvelope.build(*pcm);history.reset(timeline);emit historyChanged();emit waveformChanged();beatAnalysis={};beatReady=false;emit beatChanged();audioPath=pendingPath;audioName_=QFileInfo(audioPath).fileName();
  if(!preserveProject){config.title=toStd(QFileInfo(audioPath).completeBaseName());config.artist.clear();clipStart=0;clipEnd=-1;}else{clipStart=std::clamp(clipStart,0.,duration());if(clipEnd>=0)clipEnd=std::clamp(clipEnd,0.,duration());}preserveProject=false;
  player.setSource(QUrl::fromLocalFile(audioPath));previewEngine.reset();emit settingsChanged();emit mediaChanged();setStatus("음원 분석 완료");renderPreview(true);
 });
 // Personal library is local to the application profile; never loaded from a project.
 auto stored=QSettings().value("personalDesignsV1").toByteArray();
 if(stored.size()<=1024*1024){auto library=QJsonDocument::fromJson(stored).object();for(auto it=library.constBegin();it!=library.constEnd()&&personalDesigns_.size()<maxPersonalPresets;++it)
  if(presetName(it.key())==it.key()&&!it.key().isEmpty()&&it.value().isObject()&&findPreset(personalDesigns_,it.key()).isEmpty())personalDesigns_.insert(it.key(),it.value());}
 recent_=QSettings().value("recentProjects").toStringList();recent_.removeDuplicates();while(recent_.size()>10)recent_.removeLast();
 recoveryPending_=!recoveryPath().isEmpty()&&QFileInfo::exists(recoveryPath());
 connect(this,&Controller::settingsChanged,this,&Controller::markDirty);
 connect(this,&Controller::routesChanged,this,&Controller::markDirty);
 connect(this,&Controller::layersChanged,this,&Controller::markDirty);
 connect(this,&Controller::nodesChanged,this,&Controller::markDirty);
 autosaveTimer.setInterval(60000);connect(&autosaveTimer,&QTimer::timeout,this,&Controller::autosave);autosaveTimer.start();
 previewFps_=QSettings().value("previewFps",60).toInt()==30?30:60;
 previewClock.start();timer.setTimerType(Qt::PreciseTimer);timer.setSingleShot(true);
 connect(&timer,&QTimer::timeout,this,&Controller::previewTick);renderPreview(true);timer.start(0);
}
Controller::~Controller(){autosaveTimer.stop();autosave();timer.stop();if(decoder.state()!=QProcess::NotRunning){decoder.kill();decoder.waitForFinished(3000);}abortBeat=true;if(beatWorker){beatWorker->wait();delete beatWorker;beatWorker=nullptr;}abortRender=true;if(worker){worker->wait();delete worker;worker=nullptr;}}
QVariantMap Controller::beatInfo()const{return {{"ready",beatReady},{"bpm",beatAnalysis.bpm},{"confidence",beatAnalysis.confidence},{"onsets",int(beatAnalysis.onsets.size())},{"grid",int(beatAnalysis.grid.size())}};}
QVariantList Controller::onsetMarkers()const{QVariantList list;for(auto m:beatAnalysis.onsets)list.push_back(m.time);return list;}
QVariantList Controller::gridMarkers()const{QVariantList list;for(auto m:beatAnalysis.grid)list.push_back(m.time);return list;}
void Controller::analyzeBeatSync(){
 if(busy()||!loaded()||beatWorker)return;
 player.pause();auto pcm=samples;abortBeat=false;beatAnalyzing=true;progress_=0;setStatus("비트 / BPM 오프라인 분석 중…");
 auto output=std::make_shared<prism::BeatAnalysis>();auto error=std::make_shared<QString>();
 beatWorker=QThread::create([this,pcm,output,error]{
  try{*output=prism::analyzeBeats(*pcm,[this](double fraction){
   if(abortBeat.load())return false;
   QMetaObject::invokeMethod(this,[this,fraction]{if(beatAnalyzing)progressUpdate(fraction*100,"비트 / BPM 오프라인 분석 중…");},Qt::QueuedConnection);
   return true;
  });}catch(const std::exception& e){*error=QString::fromUtf8(e.what());}
 });
 connect(beatWorker,&QThread::finished,this,[this,output,error]{
  auto thread=beatWorker;beatWorker=nullptr;if(thread)thread->deleteLater();beatAnalyzing=false;
  if(abortBeat.load()||output->cancelled){progress_=0;setStatus("비트 분석 취소");return;}
  if(!error->isEmpty()){progress_=0;setStatus("비트 분석 실패: "+*error);return;}
  beatAnalysis=std::move(*output);beatReady=true;progress_=100;emit beatChanged();
  setStatus(beatAnalysis.onsets.empty()?"온셋 없음: 음원 확인":"비트 분석 완료 · "+QString::number(int(beatAnalysis.onsets.size()))+"개 온셋");
 });beatWorker->start();
}
bool Controller::generateBeatSync(int layer,int source,int profile,int every,double strength,double start,double end){
 if(busy()||playing()||!loaded()||!beatReady||layer<0||layer>=int(timeline.layers.size()))return false;
 auto& l=timeline.layers[layer];
 start=std::max(start,l.start);if(l.end>=0)end=std::min(end,l.end);
 prism::BeatOptions o{static_cast<prism::BeatSource>(source),static_cast<prism::BeatProfile>(profile),start,end,fps,every,float(strength)};
 auto r=prism::generateBeatKeys(l,beatAnalysis,o);
 using S=prism::BeatStatus;
 if(r.status==S::Ok){updateLayers(true);setStatus("비트 싱크 적용 · "+QString::number(r.pulses)+"회 / "+QString::number(r.keys)+"개 키");return true;}
 if(r.status==S::Occupied)setStatus("대상 크기/글로우 트랙에 키가 있습니다. 빈 트랙을 선택하거나 직접 초기화하세요.");
 else if(r.status==S::TooMany)setStatus("512개 키 한도 초과: 구간을 줄이거나 간격을 늘려 주세요.");
 else if(r.status==S::NoMarkers)setStatus("선택 구간에 적용 가능한 비트가 없습니다.");
 else setStatus("비트 싱크 구간 / 설정 확인");
 return false;
}
void Controller::setStatus(QString s){status_=std::move(s);emit jobChanged();}
void Controller::progressUpdate(double p,QString text){progress_=p;setStatus(std::move(text));}
QVariantMap Controller::settings()const{return {{"style",static_cast<int>(config.style)},{"count",config.count},{"radius",config.radius},{"sensitivity",config.sensitivity},{"headroom",config.headroom},{"barLength",config.barLength},{"smooth",config.smooth},{"enhanced",config.enhanced},{"responseProfile",config.responseProfile},{"transientAmount",config.transientAmount},{"autoGain",config.autoGain},{"attackMs",config.attackMs},{"releaseMs",config.releaseMs},{"noiseFloor",config.noiseFloor},{"spectralTilt",config.spectralTilt},{"glow",config.glow},{"postBloom",config.postBloom},{"renderQuality",config.renderQuality},{"opticalHalo",config.opticalHalo},{"prismaticCore",config.prismaticCore},{"particleDepth",config.particleDepth},{"echoTint",config.echoTint},{"bloomStrength",config.bloomStrength},{"bloomThreshold",config.bloomThreshold},{"bloomRadius",config.bloomRadius},{"particleDensity",config.particleDensity},{"particleSpeed",config.particleSpeed},{"particleTrail",config.particleTrail},{"particleMode",config.particleMode},{"particleLife",config.particleLife},{"particleSize",config.particleSize},{"motionZoom",config.motionZoom},{"motionShake",config.motionShake},{"motionSpin",config.motionSpin},{"echoAmount",config.echoAmount},{"echoMs",config.echoMs},{"glitchAmount",config.glitchAmount},{"dim",config.dim},{"mirror",config.mirror},{"showText",config.showText},{"color1",colorString(config.primary)},{"color2",colorString(config.accent)},{"bgColor",colorString(config.background)},{"color3",colorString(config.middle)},{"colorMode",config.colorMode},{"gradientMid",config.gradientMid},{"gradientAngle",config.gradientAngle},{"barWidth",config.barWidth},{"barGap",config.barGap},{"barCap",config.barCap},{"barDirection",config.barDirection},{"backgroundMode",config.backgroundMode},{"backgroundIntensity",config.backgroundIntensity},{"backgroundSpeed",config.backgroundSpeed},{"uiTheme",uiTheme},{"title",toQString(config.title)},{"artist",toQString(config.artist)},{"resolution",resolution},{"fps",fps},{"quality",quality},{"encoder",encoder},{"codec",codecName},{"container",containerName},{"bitDepth",bitDepth},{"transparent",transparent},{"graphics",graphics},{"clipStart",clipStart},{"clipEnd",clipEnd<0?QVariant(QString()):QVariant(clipEnd)}};}
QVariantList Controller::routes()const{QVariantList out;for(int i=0;i<8;i++)out.push_back(QVariantMap{{"name",effectLabels[i]},{"source",static_cast<int>(config.graph[i].source)+1},{"strength",config.graph[i].strength*100}});return out;}
QVariantList Controller::layers()const{QVariantList output;for(const auto& l:timeline.layers){QVariantList values,keys;for(int i=0;i<prism::propertyCount;i++){values.push_back(double(l.values[i]));for(auto k:l.tracks[i])keys.push_back(QVariantMap{{"property",i},{"time",k.time},{"value",double(k.value)},{"interpolation",int(k.interpolation)}});}output.push_back(QVariantMap{{"id",int(l.id)},{"name",toQString(l.name)},{"enabled",l.enabled},{"style",l.style},{"start",l.start},{"end",l.end},{"values",values},{"keys",keys}});}return output;}
QVariantList Controller::nodes()const{QVariantList output;const QStringList labels={"Sub","Bass","Mid","Treble","Full","Onset"};for(int i=0;i<14;i++){auto p=layout.nodes[i];QVariantMap n{{"id",i},{"x",double(p.x)},{"y",double(p.y)},{"label",i<6?labels[i]:effectLabels[i-6]},{"sourceNode",i<6}};if(i>=6){n["source"]=int(config.graph[i-6].source);n["strength"]=double(config.graph[i-6].strength*100);}output.push_back(n);}return output;}
void Controller::updateLayers(bool resetMotion){history.record(timeline);emit historyChanged();if(resetMotion)previewEngine.reset();emit layersChanged();if(!playing())renderPreview(true);}
QVariantList Controller::waveform(double start,double end,int columns)const{
 QVariantList result;auto values=waveEnvelope.slice(start,end,columns);result.reserve(qsizetype(values.size()*2));
 for(auto v:values){result.push_back(double(v.min));result.push_back(double(v.max));}return result;
}
void Controller::undoTimeline(){if(busy()||playing())return;if(history.undo(timeline)){updateLayers(true);setStatus("타임라인 실행 취소");}}
void Controller::redoTimeline(){if(busy()||playing())return;if(history.redo(timeline)){updateLayers(true);setStatus("타임라인 다시 실행");}}
int Controller::addLayer(){if(busy())return -1;int i=timeline.append();if(i>=0)updateLayers();return i;}
int Controller::duplicateLayer(int i){if(busy()||i<0)return -1;int j=timeline.duplicate(size_t(i));if(j>=0)updateLayers();return j;}
int Controller::deleteLayer(int i){if(busy()||i<0)return -1;int j=timeline.erase(size_t(i));if(j>=0)updateLayers();return j;}
int Controller::moveLayer(int i,int delta){if(busy()||i<0)return -1;int j=timeline.move(size_t(i),std::clamp(delta,-1,1));if(j>=0)updateLayers();return j;}
void Controller::setLayerMeta(int i,const QString& key,const QVariant& v){if(busy()||i<0||i>=int(timeline.layers.size()))return;auto& l=timeline.layers[i];
 if(key=="name"){auto s=v.toString().trimmed();if(!s.isEmpty())l.name=toStd(s);}
 else if(key=="enabled")l.enabled=v.toBool();else if(key=="style")l.style=int(number(v,l.style,-1,9));
 else if(key=="start"){l.start=number(v,l.start,0,loaded()?duration():86400);if(l.end>=0&&l.end<l.start)l.end=l.start;}
 else if(key=="end"){l.end=v.toString().isEmpty()||v.toDouble()<0?-1:number(v,l.end,l.start,loaded()?std::max(l.start,duration()):86400);}
 else return;updateLayers();}
void Controller::setLayerValue(int i,int property,double v){if(busy()||i<0||i>=int(timeline.layers.size())||property<0||property>=prism::propertyCount||!std::isfinite(v))return;timeline.layers[i].setBase(static_cast<prism::Property>(property),float(v));updateLayers();}
double Controller::layerValue(int i,int p,double t)const{if(i<0||i>=int(timeline.layers.size())||p<0||p>=prism::propertyCount)return 0;return timeline.layers[i].value(static_cast<prism::Property>(p),t);}
bool Controller::addKeyframe(int i,int p,double time,double v,int interpolation){if(busy()||i<0||i>=int(timeline.layers.size())||p<0||p>=prism::propertyCount||!std::isfinite(time)||!std::isfinite(v)||interpolation<0||interpolation>4)return false;if(time<0||time>(loaded()?duration():86400))return false;const auto& track=timeline.layers[i].tracks[p];if(std::none_of(track.begin(),track.end(),[&](const prism::Keyframe& k){return std::abs(k.time-time)<1e-6;}))time=std::min(std::round(time*fps)/fps,loaded()?duration():86400.);bool ok=timeline.layers[i].setKey(static_cast<prism::Property>(p),time,float(v),static_cast<prism::Interpolation>(interpolation));if(ok){updateLayers();setStatus("키프레임 추가 · "+QString::number(time,'f',2)+"초");}return ok;}
bool Controller::deleteKeyframe(int i,int p,double time){if(busy()||i<0||i>=int(timeline.layers.size())||p<0||p>=prism::propertyCount)return false;bool ok=timeline.layers[i].removeKey(static_cast<prism::Property>(p),time,.06);if(ok){updateLayers();setStatus("키프레임 삭제");}else setStatus("현재 위치 ±0.06초에 해당 키프레임이 없습니다.");return ok;}
bool Controller::moveKeyframe(int i,int p,double from,double to){
 if(busy()||playing()||i<0||i>=int(timeline.layers.size())||p<0||p>=prism::propertyCount||!std::isfinite(to)||to<0||to>(loaded()?duration():86400))return false;
 to=std::min(std::round(to*fps)/fps,loaded()?duration():86400.);
 bool ok=timeline.layers[i].moveKey(static_cast<prism::Property>(p),from,to);
 if(ok){updateLayers(true);setStatus("키프레임 이동 · "+QString::number(to,'f',3)+"초");}else setStatus("키프레임 이동 실패 (원본 또는 대상 위치 확인)");
 return ok;
}
bool Controller::clearKeyframes(int i,int p){if(busy()||playing()||i<0||i>=int(timeline.layers.size())||p<0||p>=prism::propertyCount)return false;
 bool ok=timeline.layers[i].clearTrack(static_cast<prism::Property>(p));if(ok){updateLayers(true);setStatus("선택 속성의 키프레임 초기화");}return ok;}
QVariantMap Controller::propertyBounds(int p)const{auto r=prism::propertyRange(static_cast<prism::Property>(p));return {{"min",r.min},{"max",r.max},{"initial",r.initial}};}
void Controller::moveNode(int i,double x,double y){if(!busy()&&layout.move(i,float(x),float(y)))emit nodesChanged();}
void Controller::connectNode(int source,int effect){if(!busy()&&prism::connectRoute(config.graph,source,effect)){emit routesChanged();emit nodesChanged();if(!playing())renderPreview(true);}}
void Controller::disconnectNode(int effect){if(!busy()&&prism::disconnectRoute(config.graph,effect)){emit routesChanged();emit nodesChanged();if(!playing())renderPreview(true);}}
void Controller::resetNodeLayout(){if(busy())return;layout=prism::NodeLayout{};emit nodesChanged();}
QVariantList Controller::meters()const{QVariantList out;for(float v:latest.signals)out.push_back(v);return out;}
void Controller::setValue(const QString& k,const QVariant& v){if(busy())return;
 if(k=="style")config.style=static_cast<prism::Style>(int(number(v,(int)config.style,0,9)));
 else if(k=="count")config.count=int(number(v,config.count,48,240));
 else if(k=="radius")config.radius=number(v,config.radius,15,38);
 else if(k=="sensitivity")config.sensitivity=number(v,config.sensitivity,20,220);
 else if(k=="headroom")config.headroom=number(v,config.headroom,0,30);
 else if(k=="barLength")config.barLength=number(v,config.barLength,25,100);
 else if(k=="smooth")config.smooth=number(v,config.smooth,0,94);
 else if(k=="enhanced")config.enhanced=v.toBool();
 else if(k=="responseProfile")config.responseProfile=std::clamp(v.toInt(),0,3);
 else if(k=="transientAmount")config.transientAmount=number(v,config.transientAmount,0,100);
 else if(k=="autoGain")config.autoGain=v.toBool();
 else if(k=="attackMs")config.attackMs=number(v,config.attackMs,5,250);
 else if(k=="releaseMs")config.releaseMs=number(v,config.releaseMs,20,1500);
 else if(k=="noiseFloor")config.noiseFloor=number(v,config.noiseFloor,-100,-45);
 else if(k=="spectralTilt")config.spectralTilt=number(v,config.spectralTilt,0,6);
 else if(k=="glow")config.glow=number(v,config.glow,0,100);
 else if(k=="postBloom")config.postBloom=v.toBool();
 else if(k=="renderQuality")config.renderQuality=int(number(v,config.renderQuality,0,1));
 else if(k=="opticalHalo")config.opticalHalo=number(v,config.opticalHalo,0,100);
 else if(k=="prismaticCore")config.prismaticCore=number(v,config.prismaticCore,0,100);
 else if(k=="particleDepth")config.particleDepth=number(v,config.particleDepth,0,100);
 else if(k=="echoTint")config.echoTint=number(v,config.echoTint,0,100);
 else if(k=="bloomStrength")config.bloomStrength=number(v,config.bloomStrength,0,100);
 else if(k=="bloomThreshold")config.bloomThreshold=number(v,config.bloomThreshold,0,95);
 else if(k=="bloomRadius")config.bloomRadius=number(v,config.bloomRadius,1,40);
 else if(k=="particleDensity")config.particleDensity=number(v,config.particleDensity,0,300);
 else if(k=="particleSpeed")config.particleSpeed=number(v,config.particleSpeed,10,300);
 else if(k=="particleTrail")config.particleTrail=number(v,config.particleTrail,0,100);
 else if(k=="particleMode")config.particleMode=int(number(v,config.particleMode,0,3));
 else if(k=="particleLife")config.particleLife=number(v,config.particleLife,25,200);
 else if(k=="particleSize")config.particleSize=number(v,config.particleSize,25,300);
 else if(k=="motionZoom")config.motionZoom=number(v,config.motionZoom,0,100);
 else if(k=="motionShake")config.motionShake=number(v,config.motionShake,0,100);
 else if(k=="motionSpin")config.motionSpin=number(v,config.motionSpin,-100,100);
 else if(k=="echoAmount")config.echoAmount=number(v,config.echoAmount,0,100);
 else if(k=="echoMs")config.echoMs=number(v,config.echoMs,100,1000);
 else if(k=="glitchAmount")config.glitchAmount=number(v,config.glitchAmount,0,100);
 else if(k=="dim")config.dim=number(v,config.dim,0,90);
 else if(k=="mirror")config.mirror=v.toBool();else if(k=="showText")config.showText=v.toBool();
 else if(k=="uiTheme"){auto theme=v.toString();if(theme=="dark"||theme=="light"||theme=="pastel"){uiTheme=theme;QSettings().setValue("uiTheme",theme);const bool old=loadingProject;loadingProject=true;emit settingsChanged();loadingProject=old;}return;}
 else if(k=="colorMode")config.colorMode=int(number(v,config.colorMode,0,3));
 else if(k=="gradientMid")config.gradientMid=number(v,config.gradientMid,10,90);
 else if(k=="gradientAngle")config.gradientAngle=number(v,config.gradientAngle,0,360);
 else if(k=="barWidth")config.barWidth=number(v,config.barWidth,20,250);
 else if(k=="barGap")config.barGap=number(v,config.barGap,0,90);
 else if(k=="barCap")config.barCap=int(number(v,config.barCap,0,1));
 else if(k=="barDirection")config.barDirection=int(number(v,config.barDirection,0,2));
 else if(k=="backgroundMode")config.backgroundMode=int(number(v,config.backgroundMode,0,2));
 else if(k=="backgroundIntensity")config.backgroundIntensity=number(v,config.backgroundIntensity,0,100);
 else if(k=="backgroundSpeed")config.backgroundSpeed=number(v,config.backgroundSpeed,0,200);
 else if(k=="color3")config.middle=readColor(v,config.middle);
 else if(k=="color1")config.primary=readColor(v,config.primary);else if(k=="color2")config.accent=readColor(v,config.accent);else if(k=="bgColor")config.background=readColor(v,config.background);
 else if(k=="title")config.title=toStd(v.toString());else if(k=="artist")config.artist=toStd(v.toString());
 else if(k=="resolution"&&resolutions.contains(v.toString()))resolution=v.toString();
 else if(k=="fps")fps=v.toInt()==60?60:30;else if(k=="quality")quality=int(number(v,quality,6,24));
 else if(k=="encoder"&&encoders.contains(v.toString()))encoder=v.toString();
 else if(k=="codec"&&codecs.contains(v.toString()))codecName=v.toString();
 else if(k=="container"&&containers.contains(v.toString()))containerName=v.toString();
 else if(k=="bitDepth")bitDepth=v.toInt()==10?10:8;
 else if(k=="transparent")transparent=v.toBool();
 else if(k=="graphics"&&graphicsOptions.contains(v.toString()))graphics=v.toString();
 else if(k=="clipStart")clipStart=number(v,clipStart,0,loadingProject?86400:(loaded()?duration():3600));
 else if(k=="clipEnd")clipEnd=v.toString().isEmpty()?-1:number(v,clipEnd,0,loadingProject?86400:(loaded()?duration():3600));
 if(!loadingProject){emit settingsChanged();if(!playing())renderPreview(true);}
}
bool Controller::nativeEncoderAvailable()const{return prism::gpu::DirectEncoder::compiled();}
void Controller::applyOpticsPreset(int index){
 if(busy()||!prism::applyOpticsPreset(config,index))return;
 emit settingsChanged();if(!playing())renderPreview(true);setStatus("광학 효과 프리셋 적용");
}
void Controller::applyMotionPreset(int index){
 if(busy()||!prism::applyMotionPreset(config,index))return;
 previewEngine.reset();emit settingsChanged();if(!playing())renderPreview(true);
 setStatus("모션 프리셋 적용 완료");
}
QVariantList Controller::designPresetList()const{
 QVariantList out;
 for(int i=0;i<int(prism::designPresets.size());++i){
  const auto name=prism::designPresets[size_t(i)];prism::Settings preset;prism::applyDesignPreset(preset,i);
  out.push_back(QVariantMap{{"name",QString::fromUtf8(name.data(),qsizetype(name.size()))},{"thumbnail",QString("qrc:/qml/presets/%1.png").arg(i)},{"primary",colorString(preset.primary)},{"middle",colorString(preset.middle)},{"accent",colorString(preset.accent)},{"background",colorString(preset.background)}});
 }
 return out;
}
void Controller::applyDesignPreset(int index){
 if(busy()||!prism::applyDesignPreset(config,index))return;
 emit settingsChanged();if(!playing())renderPreview(true);setStatus("디자인 프리셋 적용");
}
QJsonObject Controller::currentDesign()const{
 auto all=settings();QJsonObject data;for(const auto& k:designKeys)data.insert(k,QJsonValue::fromVariant(all.value(k)));return data;
}
bool Controller::applyDesignData(const QJsonObject& data){
 if(busy())return false;auto existing=settings();bool hasKnown=false;
 for(const auto& k:designKeys){if(!data.contains(k))continue;hasKnown=true;auto target=QJsonValue::fromVariant(existing.value(k)),value=data.value(k);
  if(value.type()!=target.type()||(value.isString()&&!QColor(value.toString()).isValid())){setStatus("프리셋 값 오류: "+k);return false;}}
 if(!hasKnown){setStatus("디자인 설정이 없는 프리셋입니다.");return false;}
 loadingProject=true;config.opticalHalo=0;config.prismaticCore=0;config.particleDepth=0;config.echoTint=0;
 for(const auto& k:designKeys)if(data.contains(k))setValue(k,data.value(k).toVariant());
 loadingProject=false;emit settingsChanged();if(!playing())renderPreview(true);return true;
}
QStringList Controller::personalPresets()const{return personalDesigns_.keys();}
bool Controller::writePersonalDesigns(const QJsonObject& next){
 auto bytes=QJsonDocument(next).toJson(QJsonDocument::Compact);if(bytes.size()>1024*1024)return false;
 QSettings store;store.setValue("personalDesignsV1",bytes);store.sync();
 if(store.status()!=QSettings::NoError){setStatus("내 프리셋 저장 실패");return false;}
 personalDesigns_=next;emit personalPresetsChanged();return true;
}
bool Controller::storePersonalPreset(const QString& name){
 if(busy())return false;auto key=presetName(name);
 if(key.isEmpty()||!findPreset(personalDesigns_,key).isEmpty()||personalDesigns_.size()>=maxPersonalPresets){setStatus("새 이름(1–64자)을 입력하세요. 최대 64개 저장 가능");return false;}
 auto next=personalDesigns_;next.insert(key,currentDesign());if(!writePersonalDesigns(next))return false;setStatus("내 프리셋 저장: "+key);return true;
}
bool Controller::applyPersonalPreset(const QString& name){
 auto key=findPreset(personalDesigns_,name);if(key.isEmpty()||!applyDesignData(personalDesigns_.value(key).toObject()))return false;
 setStatus("내 프리셋 적용: "+key);return true;
}
bool Controller::renamePersonalPreset(const QString& name,const QString& replacement){
 if(busy())return false;auto key=findPreset(personalDesigns_,name),newKey=presetName(replacement),collision=findPreset(personalDesigns_,newKey);
 if(key.isEmpty()||newKey.isEmpty()||(!collision.isEmpty()&&collision!=key)){setStatus("사용 가능한 새 이름을 입력하세요.");return false;}
 if(key==newKey)return true;auto next=personalDesigns_;auto data=next.take(key);next.insert(newKey,data);
 if(!writePersonalDesigns(next))return false;setStatus("내 프리셋 이름 변경: "+newKey);return true;
}
bool Controller::removePersonalPreset(const QString& name){
 if(busy())return false;auto key=findPreset(personalDesigns_,name);if(key.isEmpty())return false;
 auto next=personalDesigns_;next.remove(key);if(!writePersonalDesigns(next))return false;setStatus("내 프리셋 삭제: "+key);return true;
}
void Controller::applyExportPreset(int index){
 if(busy())return;auto p=prism::outputPreset(index);if(!p)return;
 // Explicit output settings only. Keep renderer, device, clip range and appearance.
 resolution=QString::fromLatin1(p->resolution.data(),qsizetype(p->resolution.size()));fps=p->fps;quality=p->quality;
 codecName=QString::fromLatin1(p->codec.data(),qsizetype(p->codec.size()));containerName="mp4";bitDepth=8;transparent=p->transparent;
 emit settingsChanged();if(!playing())renderPreview(true);setStatus("출력 프리셋 적용");
}
void Controller::saveDesignPreset(const QUrl& url){
 if(busy()||!url.isLocalFile())return;
 QJsonObject root{{"schema","prism-design"},{"version",1},{"design",currentDesign()}};
 QSaveFile file(url.toLocalFile());auto bytes=QJsonDocument(root).toJson();if(!file.open(QIODevice::WriteOnly)||file.write(bytes)!=bytes.size()||!file.commit()){setStatus("프리셋 저장 실패");return;}setStatus("디자인 프리셋 저장 완료");
}
void Controller::loadDesignPreset(const QUrl& url){
 if(busy()||!url.isLocalFile())return;QFile file(url.toLocalFile());
 if(!file.open(QIODevice::ReadOnly)||file.size()>256*1024){setStatus("프리셋 읽기 실패");return;}
 QJsonParseError error;auto root=QJsonDocument::fromJson(file.readAll(),&error).object();
 if(error.error!=QJsonParseError::NoError||root.value("schema").toString()!="prism-design"||root.value("version").toInt()!=1||!root.value("design").isObject()){setStatus("프리셋 형식 오류");return;}
 if(applyDesignData(root.value("design").toObject()))setStatus("디자인 프리셋 불러오기 완료");
}
void Controller::setRoute(int i,int source,double strength){if(busy()||i<0||i>=8||source<0||source>6)return;config.graph[i]={static_cast<prism::Source>(source-1),float(number(strength,0,0,100)/100)};emit routesChanged();emit nodesChanged();if(!playing())renderPreview(true);}
void Controller::resetRoutes(){if(busy())return;config.graph=prism::Settings{}.graph;emit routesChanged();emit nodesChanged();renderPreview(true);}
void Controller::loadAudio(const QUrl& url){if(busy()||!url.isLocalFile())return;auto file=url.toLocalFile();if(!QFileInfo(file).isFile()){setStatus("음원 파일 없음");return;}player.stop();pendingPath=file;decodeData.clear();decodeActive=true;progress_=0;setStatus("FFmpeg 음원 디코딩 중…");decoder.start(ffmpeg(),{"-hide_banner","-loglevel","error","-i",file,"-map","0:a:0","-vn","-ac","1","-ar","48000","-f","f32le","pipe:1"});}
void Controller::togglePlay(){if(!loaded()||busy())return;if(playing()){player.pause();}else{if(position()>=duration()-.05)seek(0);player.play();}emit mediaChanged();}
void Controller::seek(double sec){if(!loaded()||busy()||!std::isfinite(sec))return;player.setPosition(qRound64(std::clamp(sec,0.,duration())*1000));previewMedia.reset();previewEngine.reset();renderPreview(true);}
void Controller::setImage(const QString& type,const QUrl& url){if(busy()||!url.isLocalFile())return;QImage image=readImage(url.toLocalFile());if(image.isNull()){setStatus("이미지 파일을 읽을 수 없습니다.");return;}if(type=="background")background=image;else if(type=="art")artwork=image;else return;markDirty();renderPreview(true);}
void Controller::clearImage(const QString& type){if(busy())return;if(type=="background")background={};else if(type=="art")artwork={};else return;markDirty();renderPreview(true);}
void Controller::resetPreviewMeasurement(){
 previewFrames_=0;previewRenderSum_=0;previewWindow_=previewClock.nsecsElapsed();
 measuredPreviewFps_=0;previewFrameMs_=0;emit previewChanged();
}
void Controller::setPreviewFps(int rate){
 if(rate!=30&&rate!=60)return;
 if(rate==previewFps_)return;
 previewFps_=rate;QSettings().setValue("previewFps",rate);
 previewActive_=false;resetPreviewMeasurement();timer.start(0);
}
void Controller::previewTick(){
 const auto now=previewClock.nsecsElapsed();
 if(busy()||(loaded()&&!playing())){
  if(previewActive_){previewActive_=false;previewMedia.reset();resetPreviewMeasurement();}
  timer.start(100);return;
 }
 if(!previewActive_){
  previewActive_=true;previewCadence.reset(now,previewFps_);
  previewLastTick_=now;resetPreviewMeasurement();
 }
 if(!loaded())demoTime+=std::clamp(double(now-previewLastTick_)*1e-9,0.,.1);
 previewLastTick_=now;
 renderPreview();
 const auto done=previewClock.nsecsElapsed();
 ++previewFrames_;previewRenderSum_+=double(done-now)*1e-6;
 const double elapsed=double(done-previewWindow_)*1e-9;
 if(elapsed>=1.0){measuredPreviewFps_=previewFrames_/elapsed;previewFrameMs_=previewRenderSum_/previewFrames_;previewFrames_=0;previewRenderSum_=0;previewWindow_=done;emit previewChanged();}
 timer.start(previewCadence.delayMs(done));
}
void Controller::renderPreview(bool force){
 const auto parts=resolution.split('x');const int ow=parts.value(0).toInt(),oh=parts.value(1).toInt();const bool cpuPreview=graphics=="cpu"||graphicsStatus_.startsWith("CPU")||graphicsStatus_.startsWith("GPU 미리보기 실패");const double ratio=std::min((cpuPreview?640.:960.)/std::max(1,ow),(cpuPreview?360.:540.)/std::max(1,oh));int w=std::max(2,int(ow*ratio)),h=std::max(2,int(oh*ratio));
 double t=loaded()?(playing()&&!force?previewMedia.position(position(),previewClock.nsecsElapsed(),duration()):position()):demoTime;std::span<const float> pcm=loaded()?std::span<const float>(*samples):std::span<const float>{};
 if(force&&loaded()&&!playing()){previewEngine.reset();int warmup=config.echoAmount>0?std::clamp(int(std::ceil(config.echoMs*.03f)),5,30):5;
 for(const auto& l:timeline.layers){auto preset=int(prism::Property::MotionPreset),echo=int(prism::Property::Echo);if(l.values[preset]>=0||!l.tracks[preset].empty()||l.values[echo]>0||!l.tracks[echo].empty())warmup=30;}
 for(int j=warmup;j>0;j--)previewEngine.frame(config,timeline,pcm,std::max(0.,t-j/30.),w,h);}
 latest=previewEngine.frame(config,timeline,pcm,t,w,h,!loaded());try{frame_=previewRenderer.render(latest,config,background,artwork,graphics,transparent&&prism::encoding::alphaCapable(prism::encoding::codec(codecName.toStdString())));graphicsStatus_=previewRenderer.status();}catch(const std::exception& e){graphicsStatus_="GPU 미리보기 실패 · CPU / "+QString::fromUtf8(e.what());frame_=renderQt(latest,config,background,artwork,nullptr,transparent&&prism::encoding::alphaCapable(prism::encoding::codec(codecName.toStdString())));}emit frameChanged();
}
QString Controller::recoveryPath()const{auto dir=QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);return dir.isEmpty()?QString():QDir(dir).filePath("recovery.prism.json");}
void Controller::markDirty(){if(loadingProject)return;autosaved_=false;if(!dirty_){dirty_=true;emit sessionChanged();}}
void Controller::rememberProject(const QString& path){auto absolute=QFileInfo(path).absoluteFilePath();recent_.removeAll(absolute);recent_.prepend(absolute);while(recent_.size()>10)recent_.removeLast();QSettings().setValue("recentProjects",recent_);emit sessionChanged();}
void Controller::clearRecoveryFile(){if(!QFileInfo::exists(recoveryPath())||QFile::remove(recoveryPath())){recoveryPending_=false;autosaved_=false;}else{recoveryPending_=true;}emit sessionChanged();}
QJsonObject Controller::projectDocument()const{auto s=QJsonObject::fromVariantMap(settings());s.remove("uiTheme");s["style"]=styles.value(static_cast<int>(config.style));QJsonObject graph;for(int i=0;i<8;i++){auto r=config.graph[i];graph[effectNames[i]]=QJsonObject{{"source",r.source==prism::Source::None?QJsonValue():QJsonValue(sourceNames.value(static_cast<int>(r.source)))},{"strength",r.strength*100}};}
 return QJsonObject{{"schema","prism-spectrum"},{"version",8},{"settings",s},{"graph",graph},{"layers",timelineJson(timeline)},{"nodeLayout",nodeJson(layout)},{"images",QJsonObject{{"background",imageJSON(background)},{"art",imageJSON(artwork)}}}};}
bool Controller::writeProject(const QString& path,const QJsonObject& document)const{QSaveFile out(path);auto bytes=QJsonDocument(document).toJson(QJsonDocument::Compact);if(bytes.size()>65*1024*1024)return false;return out.open(QIODevice::WriteOnly)&&out.write(bytes)==bytes.size()&&out.commit();}
void Controller::autosave(){if(!dirty_||autosaved_||recoveryPending_)return;auto path=recoveryPath();if(path.isEmpty()||!QDir().mkpath(QFileInfo(path).absolutePath()))return;auto doc=projectDocument();doc["recoveryAudioPath"]=audioPath;if(writeProject(path,doc))autosaved_=true;}
void Controller::discardRecovery(){if(busy())return;clearRecoveryFile();setStatus(recoveryPending_?"복구 파일 삭제 실패":"복구 파일 삭제 완료");}
void Controller::recoverProject(){if(!busy()&&recoveryPending_)readProject(recoveryPath(),true);}
void Controller::loadRecent(int index){if(index>=0&&index<recent_.size())loadProject(QUrl::fromLocalFile(recent_[index]));}
bool Controller::discardChangesForClose(){
 if(busy())return false;
 // A pre-existing, unclaimed recovery belongs to a different session.
 if(!recoveryPending_){clearRecoveryFile();if(recoveryPending_){recoveryPending_=false;emit sessionChanged();setStatus("자동 저장본 삭제 실패 · 다시 시도하세요.");return false;}}
 dirty_=false;autosaved_=false;emit sessionChanged();return true;
}
bool Controller::saveCurrentProject(){if(busy()||projectPath_.isEmpty())return false;return saveProject(QUrl::fromLocalFile(projectPath_));}
bool Controller::saveProject(const QUrl& url){if(busy()||!url.isLocalFile())return false;auto path=url.toLocalFile();if(QFileInfo(path).absoluteFilePath()==QFileInfo(recoveryPath()).absoluteFilePath()){setStatus("자동 저장 파일은 직접 덮어쓸 수 없습니다.");return false;}if(!writeProject(path,projectDocument())){setStatus("프로젝트 저장 실패");return false;}projectPath_=QFileInfo(path).absoluteFilePath();dirty_=false;if(!recoveryPending_)clearRecoveryFile();rememberProject(path);setStatus("프로젝트 저장 완료 (음원 별도)");return true;}
void Controller::loadProject(const QUrl& url){if(!busy()&&url.isLocalFile())readProject(url.toLocalFile(),false);}
bool Controller::readProject(const QString& path,bool recovery){QFile file(path);if(!file.open(QIODevice::ReadOnly)||file.size()>65*1024*1024){setStatus("프로젝트를 열 수 없습니다.");return false;}QJsonParseError error;auto root=QJsonDocument::fromJson(file.readAll(),&error).object();file.close();if(error.error!=QJsonParseError::NoError||root.value("schema").toString()!="prism-spectrum"||(root.value("version").toInt()!=2&&root.value("version").toInt()!=3&&root.value("version").toInt()!=4&&root.value("version").toInt()!=5&&root.value("version").toInt()!=6&&root.value("version").toInt()!=7&&root.value("version").toInt()!=8)||!root.value("settings").isObject()||!root.value("graph").isObject()){setStatus("Spectrum JSON 형식 오류");return false;}
 // Batch update without rendering each control.
 auto s=root.value("settings").toObject().toVariantMap();auto previous=player.playbackState();player.pause();loadingProject=true;
 auto recoverySource=recovery?root.value("recoveryAudioPath").toString():QString();
 if(recovery&&recoverySource!=audioPath){player.stop();player.setSource(QUrl());samples.reset();waveEnvelope.clear();previewEngine.clearAudioCache();audioPath.clear();audioName_.clear();beatAnalysis={};beatReady=false;emit mediaChanged();emit waveformChanged();emit beatChanged();}
 config=prism::Settings{};config.enhanced=root.value("version").toInt()>=6;
 config.opticalHalo=0;config.prismaticCore=0;config.particleDepth=0;config.echoTint=0;
 resolution="1920x1080";encoder="auto";codecName="h264";containerName="mp4";bitDepth=8;transparent=false;fps=30;quality=12;clipStart=0;clipEnd=-1;
 graphics=QCoreApplication::arguments().contains("--smoke-test")?"cpu":"auto";
 for(auto it=s.begin();it!=s.end();++it){if(it.key()=="style"){auto idx=styles.indexOf(it.value().toString());if(idx>=0)config.style=static_cast<prism::Style>(idx);}else if(it.key()!="uiTheme")setValue(it.key(),it.value());}
 auto graph=root.value("graph").toObject();for(int i=0;i<8;i++){auto item=graph.value(effectNames[i]).toObject();if(!item.contains("source")||!item.value("strength").isDouble())continue;auto src=item.value("source");int j=src.isNull()?-1:sourceNames.indexOf(src.toString());if(j<0&&!src.isNull())continue;config.graph[i]={static_cast<prism::Source>(j),float(number(item.value("strength").toVariant(),0,0,100)/100)};}
 timeline=readTimeline(root.value("layers").toArray());history.reset(timeline);emit historyChanged();layout=readNodes(root.value("nodeLayout").toArray());previewEngine.reset();auto images=root.value("images").toObject();background=decodeImage(images.value("background"));artwork=decodeImage(images.value("art"));preserveProject=!loaded();emit settingsChanged();emit routesChanged();emit nodesChanged();emit layersChanged();loadingProject=false;
 if(recovery){projectPath_.clear();recoveryPending_=false;dirty_=true;autosaved_=true;emit sessionChanged();if(!recoverySource.isEmpty()&&QFileInfo(recoverySource).isFile()&&recoverySource!=audioPath){preserveProject=true;loadAudio(QUrl::fromLocalFile(recoverySource));}else{setStatus("프로젝트 복구 완료 · 필요하면 음원을 다시 연결하세요.");}renderPreview(true);}
 else{projectPath_=QFileInfo(path).absoluteFilePath();dirty_=false;if(!recoveryPending_)clearRecoveryFile();rememberProject(path);renderPreview(true);if(previous==QMediaPlayer::PlayingState)player.play();setStatus("프로젝트 불러오기 완료");}return true;
}
void Controller::cancel(){if(beatAnalyzing){abortBeat=true;setStatus("비트 분석 취소 중…");}if(decodeActive){decoder.kill();setStatus("디코딩 취소 중…");}if(rendering){abortRender=true;setStatus("렌더링 취소 중…");}}
void Controller::finishExport(QString message,bool ok){rendering=false;progress_=ok?100:0;setStatus(std::move(message));}
void Controller::exportVideo(const QUrl& url){
 if(busy()||worker||!loaded()||!url.isLocalFile())return;using namespace prism::encoding;
 const auto selectedCodec=codec(codecName.toStdString());const auto selectedContainer=effectiveContainer(selectedCodec,container(containerName.toStdString()));
 const bool sequence=selectedCodec==Codec::PNG,alpha=transparent&&alphaCapable(selectedCodec);
 if(!sequence&&!QFileInfo(audioPath).isFile()){setStatus("원본 음원이 이동 또는 삭제되었습니다. 다시 연결하세요.");return;}
 const int depth=depthSelectable(selectedCodec)?bitDepth:8;
 QString dest=url.toLocalFile(),ext=toQString(extension(selectedContainer));
 if(sequence){
  if(!QFileInfo(dest).isDir()){setStatus("PNG 시퀀스의 상위 폴더를 선택하세요.");return;}
  dest=QDir(dest).filePath("Nectra-Spectrum-Sequence-"+QDateTime::currentDateTime().toString("yyyyMMdd-hhmmss-zzz"));
 }else if(!dest.endsWith(ext,Qt::CaseInsensitive)){if(dest.endsWith(".mp4",Qt::CaseInsensitive)||dest.endsWith(".mkv",Qt::CaseInsensitive)||dest.endsWith(".mov",Qt::CaseInsensitive)){setStatus("선택한 컨테이너와 파일 확장자가 다릅니다.");return;}dest+=ext;}
 if(QFileInfo::exists(dest)){setStatus("이미 파일 또는 폴더가 있습니다. 다른 이름으로 저장해 주세요.");return;}
 const double start=std::clamp(clipStart,0.,duration()),end=clipEnd<0?duration():std::clamp(clipEnd,0.,duration());if(end-start<.1){setStatus("출력 구간은 0.1초 이상이어야 합니다.");return;}
 const auto dims=resolution.split('x');const int w=dims.value(0).toInt(),h=dims.value(1).toInt(),rate=fps,q=quality;const auto mode=alphaCapable(selectedCodec)?QString("cpu"):encoder,path=audioPath,gpuMode=graphics;const auto p=config;const auto projectTimeline=timeline;auto pcm=samples;const auto bg=background,art=artwork;
 player.pause();rendering=true;abortRender=false;progressUpdate(0,"오프라인 렌더링 준비");
 worker=QThread::create([this,p,projectTimeline,pcm,bg,art,w,h,rate,q,start,end,mode,path,dest,gpuMode,selectedCodec,selectedContainer,ext,sequence,alpha,depth]{
  auto report=[this](double progress,QString text){QMetaObject::invokeMethod(this,[this,progress,text=std::move(text)]{progressUpdate(progress,text);},Qt::QueuedConnection);};
  auto finish=[this](QString msg,bool success){QMetaObject::invokeMethod(this,[this,msg=std::move(msg),success]{finishExport(msg,success);},Qt::QueuedConnection);};
  try{
  using namespace prism::encoding;
  const auto exportStarted=std::chrono::steady_clock::now();
  const auto options=candidates(selectedCodec,prism::encoding::mode(mode.toStdString()),q);
  auto makeArgs=[](const std::vector<std::string>& list){QStringList result;for(const auto& arg:list)result.append(toQString(arg));return result;};
  const QString label=toQString(codecLabel(selectedCodec))+(depthSelectable(selectedCodec)&&depth==10?" · 10-bit":"")+(alpha?" · Alpha":"");
  QString directFallback;
  if(mode=="direct"){
   // Native mode is opt-in; never silently discard text/images or change color depth.
   DirectRequest request;request.codec=selectedCodec;request.container=selectedContainer;
   request.depth=depth;request.width=w;request.height=h;request.fps=rate;request.quality=q;
   request.backgroundMode=p.backgroundMode;request.showText=p.showText;request.transparent=alpha;
   request.backgroundImage=!bg.isNull();request.artwork=!art.isNull();request.cpuGraphics=gpuMode=="cpu";
   directFallback=toQString(directRejection(request));
   if(directFallback.isEmpty()&&!prism::gpu::DirectEncoder::compiled())directFallback="Native NVENC SDK backend not built";
   if(directFallback.isEmpty()){
    try{
     QTemporaryDir directTmp(QFileInfo(dest).absolutePath()+"/.prism-native-XXXXXX");
     if(!directTmp.isValid())throw std::runtime_error("Cannot create native export directory");
     const QString elementary=directTmp.filePath("video."+toQString(directDemuxer(selectedCodec)));
     const QString output=directTmp.filePath("video"+ext);
     const int frames=prism::exporting::frameCount(start,end,rate);
     auto started=std::chrono::steady_clock::now();
     QString adapter;double renderTotal=0,encodeTotal=0;std::uint64_t compressedBytes=0;
     // Verify stream-copy framing and mux support on the first two packets,
     // before committing to a long render. Final mux must report exact count.
     auto checkedMux=[&](QStringList arguments,const QString& file,int expected){
      QProcess mux;mux.setProcessChannelMode(QProcess::SeparateChannels);
      DirectMuxProgress stats;QByteArray diag;
      arguments.prepend("pipe:1");arguments.prepend("-progress");arguments.prepend("-nostats");
      mux.start(ffmpeg(),arguments);if(!mux.waitForStarted(5000))throw std::runtime_error("FFmpeg mux start failed");
      auto consume=[&]{
       const auto log=mux.readAllStandardOutput();stats.feed({log.constData(),static_cast<std::size_t>(log.size())});
       diag+=mux.readAllStandardError();if(diag.size()>4000)diag=diag.right(4000);
       return !log.isEmpty();
      };
      auto activity=std::chrono::steady_clock::now();
      while(mux.state()!=QProcess::NotRunning&&!abortRender){
       mux.waitForFinished(250);
       if(consume())activity=std::chrono::steady_clock::now();
       if(std::chrono::steady_clock::now()-activity>std::chrono::seconds(30)){mux.kill();mux.waitForFinished(3000);throw std::runtime_error("Native mux timeout");}
      }
      if(abortRender){mux.kill();mux.waitForFinished(3000);return false;}
      consume();
      if(mux.exitStatus()!=QProcess::NormalExit||mux.exitCode()!=0||QFileInfo(file).size()<100||!stats.complete(expected))
       throw std::runtime_error(("Native mux/frame count failed: "+QString::fromUtf8(diag).right(220)).toStdString());
      return true;
     };
     {
      prism::gpu::DirectEncoder native(request);adapter=QString::fromStdString(native.adapter());
      QFile packets(elementary);if(!packets.open(QIODevice::WriteOnly))throw std::runtime_error("Cannot open compressed stream");
      prism::LayeredEngine engine;
      const int probeFrames=std::min(2,frames);QByteArray prefix;
      for(int i=0;i<frames&&!abortRender;i++){
       auto scene=engine.frame(p,projectTimeline,*pcm,start+i/double(rate),w,h);
       auto data=native.encode(scene);
       if(data.empty()||packets.write(reinterpret_cast<const char*>(data.data()),qsizetype(data.size()))!=qsizetype(data.size()))throw std::runtime_error("Compressed stream write failed");
       const auto timing=native.timings();renderTotal+=timing.renderMs;encodeTotal+=timing.encodeMs;compressedBytes+=timing.bytes;
       if(i<probeFrames){
        prefix.append(reinterpret_cast<const char*>(data.data()),qsizetype(data.size()));
        if(i+1==probeFrames){
         const auto prefixPath=directTmp.filePath("prefix."+toQString(directDemuxer(selectedCodec))),testOutput=directTmp.filePath("prefix"+ext);
         QFile probeFile(prefixPath);if(!probeFile.open(QIODevice::WriteOnly)||probeFile.write(prefix)!=prefix.size()||!probeFile.flush())throw std::runtime_error("Native mux probe write failed");
         probeFile.close();prefix.clear();prefix.squeeze();
         QStringList probeArgs={"-hide_banner","-loglevel","error","-y"};
         probeArgs+=makeArgs(directInputArgs(selectedCodec,rate));probeArgs<< "-i" << prefixPath << "-map" << "0:v:0" << "-an";
         probeArgs+=makeArgs(directMuxArgs(selectedContainer,selectedCodec));probeArgs<<testOutput;
         if(!checkedMux(probeArgs,testOutput,probeFrames)){finish("렌더링 취소됨",false);return;}
        }
       }
       if(i%std::max(1,rate/4)==0||i+1==frames){
        double elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-started).count();
        report(95.*(i+1)/frames,QString("Native NVENC · %1/%2 · %3 fps · %4 · Render %5 ms · Encode %6 ms").arg(i+1).arg(frames).arg((i+1)/std::max(.001,elapsed),0,'f',1).arg(adapter).arg(renderTotal/(i+1),0,'f',1).arg(encodeTotal/(i+1),0,'f',1));
       }
      }
      if(abortRender){finish("렌더링 취소됨",false);return;}
      native.finish();if(!packets.flush())throw std::runtime_error("Compressed stream flush failed");
      packets.close();
     }
     // Only the encoded elementary stream is read by FFmpeg. It does not
     // re-encode video; it encodes audio and muxes into the chosen container.
     report(96,"Native NVENC · 오디오 및 컨테이너 합성");
     QStringList ma={"-hide_banner","-loglevel","error","-y"};
     ma+=makeArgs(directInputArgs(selectedCodec,rate));
     ma+=QStringList{"-i",elementary,"-ss",QString::number(start,'f',6),"-t",QString::number(end-start,'f',6),"-i",path,"-map","0:v:0","-map","1:a:0"};
     ma+=makeArgs(directMuxArgs(selectedContainer,selectedCodec));ma<<output;
     if(!checkedMux(ma,output,frames)){finish("렌더링 취소됨",false);return;}
     if(abortRender){finish("렌더링 취소됨",false);return;}
     if(!QFile::rename(output,dest)){finish("출력 파일 저장 실패",false);return;}
     finish("Native NVENC 영상 완료 · "+adapter+" · "+label+QString(" · %1 frames · Render %2 ms · Encode %3 ms · %4 MB · 전체 %5초").arg(frames).arg(renderTotal/frames,0,'f',1).arg(encodeTotal/frames,0,'f',1).arg(compressedBytes/1e6,0,'f',1).arg(std::chrono::duration<double>(std::chrono::steady_clock::now()-exportStarted).count(),0,'f',1),true);return;
    }catch(const std::exception& e){directFallback=QString::fromUtf8(e.what());}
   }
   if(abortRender){finish("렌더링 취소됨",false);return;}
   report(0,"Native NVENC 미사용: "+directFallback+" · FFmpeg NVENC로 전환");
  }
  Plan chosen;QString probeErrors;
  // Real encode at the requested dimensions/fps, including container and audio.
  // Preflight writes to a disposable file, not the user's destination.
  for(const auto& plan:options){
   if(abortRender)break;
   report(0,label+" · "+toQString(plan.encoder)+" 초기화 확인 중");
   QTemporaryDir trial(QFileInfo(dest).absolutePath()+"/.prism-probe-XXXXXX");
   if(!trial.isValid()){finish("출력 폴더에 파일을 만들 수 없습니다.",false);return;}
   const QString trialPath=trial.filePath(sequence?"frame_%06d.png":"probe"+ext);
   QProcess probe;probe.setProcessChannelMode(QProcess::SeparateChannels);
   QStringList testArgs={"-hide_banner","-loglevel","error","-y","-f","lavfi","-i","color=size="+QString::number(w)+"x"+QString::number(h)+":rate="+QString::number(rate)};
   if(!sequence)testArgs+=QStringList{"-f","lavfi","-i","anullsrc=r=48000:cl=stereo","-map","0:v:0","-map","1:a:0","-t","0.1"};
   testArgs+=QStringList{"-frames:v","2"};
   testArgs+=makeArgs(outputArgs(selectedCodec,selectedContainer,plan,depth,alpha));testArgs<<trialPath;
   probe.start(ffmpeg(),testArgs);
   bool started=probe.waitForStarted(3000);QByteArray diagnostics;int waited=0;
   while(started&&probe.state()!=QProcess::NotRunning&&!abortRender&&waited<30000){probe.waitForFinished(250);waited+=250;diagnostics+=probe.readAllStandardError();if(diagnostics.size()>4000)diagnostics=diagnostics.right(4000);}
   if(probe.state()!=QProcess::NotRunning){probe.kill();probe.waitForFinished(2000);}
   diagnostics+=probe.readAllStandardError();
   if(!abortRender&&started&&waited<30000&&probe.exitStatus()==QProcess::NormalExit&&probe.exitCode()==0&&QFileInfo(sequence?trial.filePath("frame_000000.png"):trialPath).size()>100){chosen=plan;break;}
   probeErrors+=toQString(plan.encoder)+": "+QString::fromUtf8(diagnostics).right(200)+"\n";
  }
  if(abortRender){finish("렌더링 취소됨",false);return;}
  if(chosen.encoder.empty()){finish(label+" 인코더 초기화 실패 — FFmpeg와 GPU 드라이버를 확인하세요. "+probeErrors.right(600),false);return;}
  const QString actual=label+" / "+toQString(chosen.encoder)+(directFallback.isEmpty()?QString():QString(" (Native fallback: ")+directFallback+")");
  QTemporaryDir tmp(QFileInfo(dest).absolutePath()+"/.prism-XXXXXX");
  if(!tmp.isValid()){finish("출력 폴더에 파일을 만들 수 없습니다.",false);return;}
  const QString temp=tmp.filePath(sequence?"frame_%06d.png":"video"+ext);
  const int count=prism::exporting::frameCount(start,end,rate);
  QProcess enc;enc.setProcessChannelMode(QProcess::SeparateChannels);
  QStringList args={"-hide_banner","-loglevel","error","-y","-nostats","-progress","pipe:1","-f","rawvideo","-pixel_format","rgba","-video_size",QString::number(w)+"x"+QString::number(h),"-framerate",QString::number(rate),"-i","pipe:0"};
  if(!sequence)args+=QStringList{"-ss",QString::number(start,'f',6),"-t",QString::number(end-start,'f',6),"-i",path,"-map","0:v:0","-map","1:a:0"};
  args+=makeArgs(outputArgs(selectedCodec,selectedContainer,chosen,depth,alpha));if(sequence)args+=QStringList{"-frames:v",QString::number(count)};args<<temp;
  enc.start(ffmpeg(),args);if(!enc.waitForStarted(5000)){finish("FFmpeg 실행 실패",false);return;}
  using Clock=std::chrono::steady_clock;
  const bool baseline=qEnvironmentVariableIntValue("NECTRA_SPECTRUM_EXPORT_BASELINE")==1;
  const bool staged=baseline||qEnvironmentVariableIntValue("NECTRA_SPECTRUM_EXPORT_V25")==1;
  auto nanos=[](Clock::time_point t){return std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-t).count();};
  std::atomic<std::uint64_t> dspNs{0},renderNs{0},generated{0},pushNs{0};
  std::uint64_t pipeNs=0,popNs=0;
  auto profile=[&](int sent){const auto n=std::max<std::uint64_t>(1,generated.load());return QString(" · DSP %1 ms · 합성/GPU %2 ms · PIPE %3 ms · 큐 대기 R/E %4/%5 ms").arg(double(dspNs.load())/1e6/n,0,'f',1).arg(double(renderNs.load())/1e6/n,0,'f',1).arg(double(pipeNs)/1e6/std::max(1,sent),0,'f',1).arg(double(pushNs.load())/1e6/n,0,'f',1).arg(double(popNs)/1e6/std::max(1,sent),0,'f',1);};
  struct Packet {int index=0;QImage image;QString renderer;};
  const size_t capacity=prism::frameQueueCapacity(static_cast<size_t>(w)*h*4);
  prism::FrameQueue<Packet> queue(capacity);
  QString producerError,error,lastRenderer;QByteArray err;
  const auto begun=Clock::now();
  std::jthread producer([&]{
   try{
    prism::LayeredEngine engine;QtRenderer outputRenderer;outputRenderer.enableExportCache(!baseline);
    const bool forceSync=qEnvironmentVariableIntValue("PRISM_GPU_SYNC")==1;
    for(int i=0;i<count&&!abortRender;){
     const unsigned batchDepth=forceSync?1:outputRenderer.preferredDepth(w,h,gpuMode);
     const auto analysisStart=Clock::now();
     std::vector<prism::Scene> scenes;scenes.reserve(batchDepth);
     for(unsigned j=0;j<batchDepth&&i+int(j)<count&&!abortRender;++j)
      scenes.push_back(engine.frame(p,projectTimeline,*pcm,start+(i+j)/double(rate),w,h));
     if(abortRender)break;
     dspNs.fetch_add(nanos(analysisStart));
     auto publish=[&](QImage img,QString renderer){
      if(img.isNull()||img.width()!=w||img.height()!=h||img.format()!=QImage::Format_RGBA8888||img.bytesPerLine()!=w*4)throw std::runtime_error("Invalid RGBA frame");
      const auto waitStart=Clock::now();
      const bool ok=queue.push(Packet{i,std::move(img),std::move(renderer)},abortRender);
      pushNs.fetch_add(nanos(waitStart));
      if(ok)++i;
      return ok;
     };
     bool stopped=false;
     if(staged){
      const auto renderStart=Clock::now();
      auto images=outputRenderer.renderBatch(scenes,p,bg,art,gpuMode,alpha);
      renderNs.fetch_add(nanos(renderStart));generated.fetch_add(images.size());
      if(images.size()!=scenes.size())throw std::runtime_error("GPU batch frame count mismatch");
      for(auto& img:images)if(!publish(std::move(img),outputRenderer.status())){stopped=true;break;}
     }else{
      auto renderStart=Clock::now();
      const int before=i;
      stopped=!outputRenderer.streamBatch(scenes,p,bg,art,gpuMode,alpha,[&](QImage img,QString renderer){
       renderNs.fetch_add(nanos(renderStart));generated.fetch_add(1);
       const bool ok=publish(std::move(img),std::move(renderer));
       renderStart=Clock::now();return ok;
      });
      if(!stopped&&i-before!=int(scenes.size()))throw std::runtime_error("GPU stream frame count mismatch");
     }
     if(stopped)break;
    }

   }catch(const std::exception& e){producerError=QString::fromUtf8(e.what());}
   catch(...){producerError="Unknown renderer error";}
   queue.close();
  });
  // Cancel before jthread joins even if a consumer operation throws.
  struct QueueGuard {prism::FrameQueue<Packet>& q;~QueueGuard(){q.cancel();}} guard{queue};
  DirectMuxProgress encodedProgress;
  auto readDiagnostics=[&]{
   auto out=enc.readAllStandardOutput();encodedProgress.feed({out.constData(),static_cast<std::size_t>(out.size())});
   err+=enc.readAllStandardError();if(err.size()>4000)err=err.right(4000);
   return !out.isEmpty();
  };
  int sent=0;Packet packet;
  try{
   for(;;){
    const auto waitStart=Clock::now();
    const bool available=queue.pop(packet,abortRender);
    popNs+=nanos(waitStart);
    if(!available)break;
    if(packet.index!=sent||enc.state()==QProcess::NotRunning){error="FFmpeg 프레임 순서 또는 인코딩 오류";break;}
    const char* data=reinterpret_cast<const char*>(packet.image.constBits());
    const qsizetype bytes=packet.image.sizeInBytes();qsizetype offset=0;
    const auto pipeStart=Clock::now();
    auto lastProgress=pipeStart;
    // Feed a bounded window rather than synchronously draining every 1 MiB.
    // Drain the frame completely before releasing its QImage or counting it.
    while((offset<bytes||enc.bytesToWrite()>0)&&!abortRender){
     if(enc.state()==QProcess::NotRunning){error="FFmpeg 출력 종료";break;}
     const auto pending=std::max<qsizetype>(0,enc.bytesToWrite());
     const auto remaining=static_cast<std::size_t>(bytes-offset);
     const auto allowed=baseline?(pending==0?std::min<std::size_t>(remaining,1024*1024):0):prism::exporting::writeAllowance(remaining,static_cast<std::size_t>(pending));
     if(allowed){
      const auto written=enc.write(data+offset,static_cast<qsizetype>(allowed));
      if(written<0){error="프레임 전송 실패";break;}
      if(written>0){offset+=written;lastProgress=Clock::now();continue;}
     }
     const auto before=enc.bytesToWrite();
     if(before>0)enc.waitForBytesWritten(250);else{enc.waitForBytesWritten(50);QThread::msleep(5);}readDiagnostics();
     if(enc.bytesToWrite()<before)lastProgress=Clock::now();
     if(enc.state()==QProcess::NotRunning){error="FFmpeg 출력 종료";break;}
     if(Clock::now()-lastProgress>std::chrono::seconds(30)){error="FFmpeg 전송 시간 초과";break;}
    }
    pipeNs+=nanos(pipeStart);
    if(abortRender||!error.isEmpty())break;
    readDiagnostics();++sent;lastRenderer=packet.renderer;
    if(sent%std::max(1,rate/4)==0||sent==count){
     double elapsed=std::chrono::duration<double>(Clock::now()-begun).count(),speed=sent/std::max(.001,elapsed);
     report(95.*sent/count,QString("%1 / %2 · %3 fps · ETA %4초 · %5").arg(sent).arg(count).arg(speed,0,'f',1).arg((count-sent)/speed,0,'f',0).arg(actual)+" · "+lastRenderer+profile(sent));
    }
   }
  }catch(const std::exception& e){error=QString::fromUtf8(e.what());}catch(...){error="Unknown encoder error";}
  queue.cancel();producer.join();
  if(error.isEmpty()&&!producerError.isEmpty())error=producerError;
  if(error.isEmpty()&&sent!=count&&!abortRender)error="출력 프레임 수 불일치";
  const double exportSeconds=std::chrono::duration<double>(Clock::now()-begun).count();
  const QString throughput=QString(" · %1 fps (전송) · 큐 %2/%3").arg(sent/std::max(.001,exportSeconds),0,'f',1).arg(qulonglong(queue.highWater())).arg(qulonglong(capacity))+profile(sent)+(baseline?" · Baseline":staged?" · v0.25 staged":" · Streaming");
  if(abortRender||!error.isEmpty()){enc.kill();enc.waitForFinished(3000);finish(abortRender?"렌더링 취소됨":error+" "+QString::fromUtf8(err+enc.readAllStandardError()).right(200),false);return;}
  report(96,"인코딩 마무리 · 컨테이너 저장 중");
  enc.closeWriteChannel();auto lastActivity=Clock::now();
  while(enc.state()!=QProcess::NotRunning&&!abortRender){
   enc.waitForFinished(500);if(readDiagnostics())lastActivity=Clock::now();
   if(enc.state()!=QProcess::NotRunning&&Clock::now()-lastActivity>std::chrono::minutes(2)){
    enc.kill();enc.waitForFinished(3000);finish("FFmpeg 마무리 시간 초과 (2분간 진행 신호 없음)",false);return;
   }
  }
  if(abortRender){enc.kill();enc.waitForFinished(3000);finish("렌더링 취소됨",false);return;}
  readDiagnostics();
  if(enc.exitStatus()!=QProcess::NormalExit||enc.exitCode()!=0){finish("인코딩 오류: "+QString::fromUtf8(err+enc.readAllStandardError()).right(220),false);return;}
  if(!encodedProgress.complete(count)){finish("인코더 최종 프레임 수 불일치",false);return;}
  const QString elapsed=QString(" · 전체 %1초").arg(std::chrono::duration<double>(Clock::now()-exportStarted).count(),0,'f',1);
  if(sequence){
   const auto frames=QDir(tmp.path()).entryList(QStringList{"frame_*.png"},QDir::Files);
   if(frames.size()!=count||!QFileInfo::exists(tmp.filePath(QString("frame_%1.png").arg(count-1,6,10,QChar('0'))))){finish("PNG 프레임 수 불일치",false);return;}
   QSaveFile manifest(tmp.filePath("sequence.json"));
   QJsonObject metadata{{"schema","prism-sequence"},{"fps",rate},{"width",w},{"height",h},{"frames",count},{"firstFrame",0},{"clipStart",start},{"clipEnd",end},{"transparent",alpha},{"pattern","frame_%06d.png"},{"audioIncluded",false}};
   auto manifestBytes=QJsonDocument(metadata).toJson();
   if(!manifest.open(QIODevice::WriteOnly)||manifest.write(manifestBytes)!=manifestBytes.size()||!manifest.commit()){finish("시퀀스 메타데이터 저장 실패",false);return;}
   if(abortRender){finish("렌더링 취소됨",false);return;}
   if(QFileInfo::exists(dest)||!QDir().rename(tmp.path(),dest)){finish("시퀀스 폴더 저장 실패",false);return;}
   tmp.setAutoRemove(false);finish("PNG 시퀀스 완료 · "+QString::number(count)+" 프레임"+throughput+elapsed+" · "+dest,true);return;
  }
  if(abortRender){finish("렌더링 취소됨",false);return;}
  if(QFileInfo(temp).size()<100||!QFile::rename(temp,dest)){finish("출력 파일 저장 실패",false);return;}
  finish("영상 렌더링 완료 · "+actual+" · "+lastRenderer+throughput+elapsed,true);
  }catch(const std::exception& e){finish("출력 작업 실패: "+QString::fromUtf8(e.what()),false);}
  catch(...){finish("알 수 없는 출력 작업 오류",false);}
 });
 connect(worker,&QThread::finished,this,[this]{auto thread=worker;worker=nullptr;if(thread)thread->deleteLater();});worker->start();
}
PreviewItem::PreviewItem(QQuickItem* parent):QQuickPaintedItem(parent){setAntialiasing(true);}
void PreviewItem::setController(QObject* obj){auto ctl=qobject_cast<Controller*>(obj);if(ctl==controller_)return;disconnect(connection);controller_=ctl;if(ctl){auto copy=[this]{QMutexLocker lock(&mutex);image=controller_->currentFrame();update();};connection=connect(ctl,&Controller::frameChanged,this,copy);copy();}emit controllerChanged();}
void PreviewItem::paint(QPainter* p){QImage copy;{QMutexLocker lock(&mutex);copy=image;}p->fillRect(boundingRect(),QColor("#080b12"));if(copy.isNull())return;QSizeF sz=copy.size();sz.scale(boundingRect().size(),Qt::KeepAspectRatio);QRectF rect(boundingRect().center()-QPointF(sz.width()/2,sz.height()/2),sz);p->save();p->setClipRect(rect);
 if(copy.hasAlphaChannel()){QImage tile(24,24,QImage::Format_RGB32);tile.fill(QColor("#3d4652"));QPainter checker(&tile);checker.fillRect(12,0,12,12,QColor("#25303b"));checker.fillRect(0,12,12,12,QColor("#25303b"));checker.end();QBrush brush;brush.setTextureImage(tile);p->fillRect(rect,brush);}
 p->drawImage(rect,copy);p->restore();}
