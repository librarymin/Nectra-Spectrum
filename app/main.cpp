#include "controller.hpp"
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QTemporaryDir>
#include <QStandardPaths>
#include <QSettings>
#include <QUuid>
#include <QFileInfo>
#include <cstring>

int main(int argc,char**argv){
 bool smoke=false;for(int i=1;i<argc;++i)if(std::strcmp(argv[i],"--smoke-test")==0)smoke=true;
 if(smoke){qputenv("QT_QPA_PLATFORM","offscreen");qputenv("QT_QUICK_BACKEND","software");QStandardPaths::setTestModeEnabled(true);}
 QGuiApplication app(argc,argv);// Legacy application/organization IDs intentionally preserve QSettings and recovery paths.
 QGuiApplication::setApplicationDisplayName("Nectra Spectrum");app.setApplicationName("Prism Spectrum Studio");app.setOrganizationName("Prism");app.setApplicationVersion("0.22.2");
 QTemporaryDir smokeDir;
 if(smoke){
  if(!smokeDir.isValid())return 2;
  app.setApplicationName("Nectra-Spectrum-Smoke-"+QUuid::createUuid().toString(QUuid::WithoutBraces));
  QSettings::setDefaultFormat(QSettings::IniFormat);QSettings::setPath(QSettings::IniFormat,QSettings::UserScope,smokeDir.path());
  // Exercise real QSaveFile recovery across controller lifetimes, without the user's projects.
  {Controller c;c.setValue("title","Smoke recovery title");c.setValue("radius",42);if(!c.projectDirty())return 3;}
  {Controller c;if(!c.recoveryAvailable())return 4;c.setValue("title","new unsaved session");}
  {Controller c;if(!c.recoveryAvailable())return 4;c.recoverProject();
   if(c.recoveryAvailable()||!c.projectDirty()||c.settings().value("title").toString()!="Smoke recovery title")return 5;
   const auto project=QUrl::fromLocalFile(smokeDir.filePath("smoke.prism.json"));c.saveProject(project);
   if(c.projectDirty()||!QFileInfo::exists(project.toLocalFile())||c.recentProjects().size()!=1)return 6;
   c.setValue("title","temporary");c.loadRecent(0);
   if(c.projectDirty()||c.settings().value("title").toString()!="Smoke recovery title"||c.recentProjects().size()!=1)return 7;
  }
 }
 QQuickStyle::setStyle("Basic");qmlRegisterType<PreviewItem>("Nectra.Spectrum",1,0,"SpectrumPreview");
 Controller studio;if(smoke&&studio.recoveryAvailable())return 8;
 if(smoke){const auto presets=studio.designPresetList();if(presets.size()!=18)return 11;for(const auto& item:presets){const auto url=item.toMap().value("thumbnail").toString();if(!QFileInfo::exists(":"+url.mid(4)))return 11;}}
 if(smoke){studio.setPreviewFps(30);if(studio.previewFps()!=30)return 9;studio.setPreviewFps(60);if(studio.previewFps()!=60)return 9;}
 QQmlApplicationEngine engine;engine.rootContext()->setContextProperty("studio",&studio);
 engine.load(QUrl(QStringLiteral("qrc:/qml/Main.qml")));if(engine.rootObjects().isEmpty())return 1;
 if(smoke)QTimer::singleShot(2500,&app,[&]{app.exit(studio.measuredPreviewFps()>0&&studio.previewFrameMs()>0?0:10);});
 return app.exec();
}
