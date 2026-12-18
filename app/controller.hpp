#pragma once
#include "prism.hpp"
#include "timeline.hpp"
#include "beat_sync.hpp"
#include "edit_history.hpp"
#include "waveform.hpp"
#include "qt_renderer.hpp"
#include "preview_clock.hpp"
#include <QElapsedTimer>
#include <QObject>
#include <QImage>
#include <QMediaPlayer>
#include <QAudioOutput>
#include <QProcess>
#include <QTimer>
#include <QThread>
#include <QUrl>
#include <QVariantMap>
#include <QVariantList>
#include <QStringList>
#include <QJsonObject>
#include <QQuickPaintedItem>
#include <QMutex>
#include <atomic>
#include <memory>
class Controller final: public QObject {
 Q_OBJECT
 Q_PROPERTY(QString projectPath READ projectPath NOTIFY sessionChanged)
 Q_PROPERTY(QStringList personalPresets READ personalPresets NOTIFY personalPresetsChanged)
 Q_PROPERTY(bool projectDirty READ projectDirty NOTIFY sessionChanged)
 Q_PROPERTY(bool recoveryAvailable READ recoveryAvailable NOTIFY sessionChanged)
 Q_PROPERTY(QStringList recentProjects READ recentProjects NOTIFY sessionChanged)
 Q_PROPERTY(int previewFps READ previewFps NOTIFY previewChanged)
 Q_PROPERTY(double measuredPreviewFps READ measuredPreviewFps NOTIFY previewChanged)
 Q_PROPERTY(double previewFrameMs READ previewFrameMs NOTIFY previewChanged)
 Q_PROPERTY(QVariantList designPresetList READ designPresetList CONSTANT)
 Q_PROPERTY(QVariantMap settings READ settings NOTIFY settingsChanged)
 Q_PROPERTY(QVariantList routes READ routes NOTIFY routesChanged)
 Q_PROPERTY(QVariantList layers READ layers NOTIFY layersChanged)
 Q_PROPERTY(QVariantList nodes READ nodes NOTIFY nodesChanged)
 Q_PROPERTY(QVariantList meters READ meters NOTIFY frameChanged)
 Q_PROPERTY(double peak READ peak NOTIFY frameChanged)
 Q_PROPERTY(double gainDb READ gainDb NOTIFY frameChanged)
 Q_PROPERTY(double bpm READ bpm NOTIFY frameChanged)
 Q_PROPERTY(bool canUndo READ canUndo NOTIFY historyChanged)
 Q_PROPERTY(bool canRedo READ canRedo NOTIFY historyChanged)
 Q_PROPERTY(QVariantMap beatInfo READ beatInfo NOTIFY beatChanged)
 Q_PROPERTY(QVariantList onsetMarkers READ onsetMarkers NOTIFY beatChanged)
 Q_PROPERTY(QVariantList gridMarkers READ gridMarkers NOTIFY beatChanged)
 Q_PROPERTY(double duration READ duration NOTIFY mediaChanged)
 Q_PROPERTY(double position READ position NOTIFY mediaChanged)
 Q_PROPERTY(bool loaded READ loaded NOTIFY mediaChanged)
 Q_PROPERTY(bool playing READ playing NOTIFY mediaChanged)
 Q_PROPERTY(bool busy READ busy NOTIFY jobChanged)
 Q_PROPERTY(bool decoding READ decoding NOTIFY jobChanged)
 Q_PROPERTY(double progress READ progress NOTIFY jobChanged)
 Q_PROPERTY(QString status READ status NOTIFY jobChanged)
 Q_PROPERTY(QString audioName READ audioName NOTIFY mediaChanged)
 Q_PROPERTY(QString graphicsStatus READ graphicsStatus NOTIFY frameChanged)
public:
 explicit Controller(QObject* parent=nullptr);~Controller() override;
 QVariantMap settings() const;QVariantList routes() const;QVariantList meters() const;QVariantList layers()const;QVariantList nodes()const;
 double peak()const{return latest.peak;} double gainDb()const{return latest.gainDb;} double bpm()const{return latest.bpm;}
 double duration()const{return samples?samples->size()/double(prism::sampleRate):0;}
 double position()const{return player.position()/1000.;}bool loaded()const{return samples&&!samples->empty();}
 bool playing()const{return player.playbackState()==QMediaPlayer::PlayingState;}
 bool busy()const{return rendering||decodeActive||beatAnalyzing;}bool decoding()const{return decodeActive;}
 double progress()const{return progress_;}QString status()const{return status_;}QString audioName()const{return audioName_;}QString graphicsStatus()const{return graphicsStatus_;}
 QImage currentFrame()const{return frame_;}
 QVariantMap beatInfo()const;
 QVariantList onsetMarkers()const;QVariantList gridMarkers()const;
 bool canUndo()const{return history.canUndo();}
 bool canRedo()const{return history.canRedo();}
 int previewFps()const{return previewFps_;}
 double measuredPreviewFps()const{return measuredPreviewFps_;}
 double previewFrameMs()const{return previewFrameMs_;}
 Q_INVOKABLE void setPreviewFps(int);
 Q_INVOKABLE void undoTimeline();
 Q_INVOKABLE void redoTimeline();
 Q_INVOKABLE QVariantList waveform(double start,double end,int columns)const;
 Q_INVOKABLE void analyzeBeatSync();
 Q_INVOKABLE bool generateBeatSync(int layer,int source,int profile,int every,double strength,double start,double end);
 QVariantList designPresetList()const;
 Q_INVOKABLE void applyDesignPreset(int);
 Q_INVOKABLE void applyMotionPreset(int);
 Q_INVOKABLE void applyOpticsPreset(int);
 Q_INVOKABLE bool nativeEncoderAvailable()const;
 QStringList personalPresets()const;
 Q_INVOKABLE bool storePersonalPreset(const QString&);
 Q_INVOKABLE bool applyPersonalPreset(const QString&);
 Q_INVOKABLE bool renamePersonalPreset(const QString&,const QString&);
 Q_INVOKABLE bool removePersonalPreset(const QString&);
 Q_INVOKABLE void applyExportPreset(int);
 Q_INVOKABLE void saveDesignPreset(const QUrl&);
 Q_INVOKABLE void loadDesignPreset(const QUrl&);
 Q_INVOKABLE void setValue(const QString&,const QVariant&);
 Q_INVOKABLE void setRoute(int effect,int source,double strength);
 Q_INVOKABLE void resetRoutes();
 Q_INVOKABLE int addLayer();
 Q_INVOKABLE int duplicateLayer(int);
 Q_INVOKABLE int deleteLayer(int);
 Q_INVOKABLE int moveLayer(int,int);
 Q_INVOKABLE void setLayerMeta(int,const QString&,const QVariant&);
 Q_INVOKABLE void setLayerValue(int,int,double);
 Q_INVOKABLE double layerValue(int,int,double)const;
 Q_INVOKABLE bool addKeyframe(int,int,double,double,int);
 Q_INVOKABLE bool deleteKeyframe(int,int,double);
 Q_INVOKABLE bool moveKeyframe(int,int,double,double);
 Q_INVOKABLE bool clearKeyframes(int,int);
 Q_INVOKABLE QVariantMap propertyBounds(int)const;
 Q_INVOKABLE void moveNode(int,double,double);
 Q_INVOKABLE void connectNode(int,int);
 Q_INVOKABLE void disconnectNode(int);
 Q_INVOKABLE void resetNodeLayout();
 Q_INVOKABLE void loadAudio(const QUrl&);
 Q_INVOKABLE void togglePlay();
 Q_INVOKABLE void seek(double);
 Q_INVOKABLE void setImage(const QString&,const QUrl&);
 Q_INVOKABLE void clearImage(const QString&);
 QString projectPath()const{return projectPath_;}
 Q_INVOKABLE bool saveCurrentProject();
 Q_INVOKABLE bool discardChangesForClose();
 bool projectDirty()const{return dirty_;}
 bool recoveryAvailable()const{return recoveryPending_;}
 QStringList recentProjects()const{return recent_;}
 Q_INVOKABLE void loadRecent(int index);
 Q_INVOKABLE void recoverProject();
 Q_INVOKABLE void discardRecovery();
 Q_INVOKABLE bool saveProject(const QUrl&);
 Q_INVOKABLE void loadProject(const QUrl&);
 Q_INVOKABLE void exportVideo(const QUrl&);
 Q_INVOKABLE void cancel();
signals:
 void personalPresetsChanged();
 void sessionChanged();void previewChanged();
 void beatChanged();void waveformChanged();void historyChanged();
 void settingsChanged();void routesChanged();void layersChanged();void nodesChanged();void frameChanged();void mediaChanged();void jobChanged();
private:
 prism::Settings config;prism::Timeline timeline;prism::TimelineHistory history;prism::WaveformEnvelope waveEnvelope;prism::NodeLayout layout;prism::LayeredEngine previewEngine{64};QtRenderer previewRenderer;prism::Scene latest;QImage frame_,background,artwork;
 QMediaPlayer player;QAudioOutput speaker;QProcess decoder;QTimer timer;
 prism::BeatAnalysis beatAnalysis;bool beatReady=false,beatAnalyzing=false;QThread* beatWorker=nullptr;std::atomic_bool abortBeat{false};
 QThread* worker=nullptr;std::atomic_bool abortRender{false};std::shared_ptr<const std::vector<float>> samples;
 QByteArray decodeData;QString audioPath,audioName_,pendingPath,status_="Nectra Spectrum ready — 음원을 불러오세요.";
 QString uiTheme="dark";QString resolution="1920x1080",encoder="auto",codecName="h264",containerName="mp4",graphics="auto",graphicsStatus_="Renderer ready";int fps=30,quality=12,bitDepth=8;bool transparent=false;double clipStart=0,clipEnd=-1,progress_=0,demoTime=0;
 bool rendering=false,decodeActive=false,loadingProject=false;bool preserveProject=false;
 QElapsedTimer previewClock;
 prism::PreviewCadence previewCadence;prism::PreviewMediaClock previewMedia;
 int previewFps_=60,previewFrames_=0;bool previewActive_=false;
 qint64 previewWindow_=0,previewLastTick_=0;double measuredPreviewFps_=0,previewFrameMs_=0,previewRenderSum_=0;
 void previewTick();void resetPreviewMeasurement();
 QString projectPath_;
 QJsonObject personalDesigns_;
 QJsonObject currentDesign()const;bool applyDesignData(const QJsonObject&);bool writePersonalDesigns(const QJsonObject&);
 QTimer autosaveTimer;QStringList recent_;bool dirty_=false,recoveryPending_=false,autosaved_=false;
 QString recoveryPath()const;void markDirty();void autosave();void rememberProject(const QString&);void clearRecoveryFile();
 QJsonObject projectDocument()const;bool writeProject(const QString&,const QJsonObject&)const;bool readProject(const QString&,bool recovery);
 void updateLayers(bool resetMotion=false);void renderPreview(bool force=false);void setStatus(QString);void progressUpdate(double,QString);void finishExport(QString,bool);
};
class PreviewItem: public QQuickPaintedItem {
 Q_OBJECT
 Q_PROPERTY(QObject* controller READ controller WRITE setController NOTIFY controllerChanged)
public:
 explicit PreviewItem(QQuickItem* parent=nullptr);
 QObject* controller()const{return controller_;}void setController(QObject*);
 void paint(QPainter*) override;
signals:void controllerChanged();
private:Controller* controller_=nullptr;QImage image;QMutex mutex;QMetaObject::Connection connection;
};
