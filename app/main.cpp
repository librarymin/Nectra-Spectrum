#include "controller.hpp"
#include "qt_renderer.hpp"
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
 QGuiApplication::setApplicationDisplayName("Nectra Spectrum");app.setApplicationName("Prism Spectrum Studio");app.setOrganizationName("Prism");app.setApplicationVersion("1.0.0-RC1");
 QTemporaryDir smokeDir;
 if(smoke){
  if(!verifyExportBackgroundCache())return 12;
  if(!smokeDir.isValid())return 2;
  app.setApplicationName("Nectra-Spectrum-Smoke-"+QUuid::createUuid().toString(QUuid::WithoutBraces));
  QSettings::setDefaultFormat(QSettings::IniFormat);QSettings::setPath(QSettings::IniFormat,QSettings::UserScope,smokeDir.path());
  // Exercise real QSaveFile recovery across controller lifetimes, without the user's projects.
  {Controller c;c.setValue("title","Smoke recovery title");c.setValue("radius",42);c.setValue("renderQuality",1);c.setValue("responseProfile",2);c.setValue("transientAmount",75);c.applyOpticsPreset(2);if(!c.projectDirty())return 3;}
  {Controller c;if(!c.recoveryAvailable())return 4;c.setValue("title","new unsaved session");if(!c.discardChangesForClose()||!c.recoveryAvailable()||c.projectDirty())return 18;}
  {Controller c;if(!c.recoveryAvailable())return 4;c.recoverProject();
   if(c.recoveryAvailable()||!c.projectDirty()||c.settings().value("title").toString()!="Smoke recovery title"||c.settings().value("renderQuality").toInt()!=1||c.settings().value("responseProfile").toInt()!=2||c.settings().value("transientAmount").toInt()!=75||c.settings().value("particleDepth").toInt()!=95||c.settings().value("opticalHalo").toInt()!=82)return 5;
   const auto project=QUrl::fromLocalFile(smokeDir.filePath("smoke.prism.json"));c.saveProject(project);
   if(c.projectDirty()||!QFileInfo::exists(project.toLocalFile())||c.recentProjects().size()!=1)return 6;
   c.setValue("title","temporary");c.setValue("renderQuality",0);c.setValue("responseProfile",0);c.setValue("transientAmount",0);c.applyOpticsPreset(0);c.loadRecent(0);
   if(c.projectDirty()||c.settings().value("title").toString()!="Smoke recovery title"||c.settings().value("renderQuality").toInt()!=1||c.settings().value("responseProfile").toInt()!=2||c.settings().value("transientAmount").toInt()!=75||c.settings().value("particleDepth").toInt()!=95||c.settings().value("opticalHalo").toInt()!=82||c.recentProjects().size()!=1)return 7;
   if(c.projectPath()!=QFileInfo(project.toLocalFile()).absoluteFilePath())return 13;
   c.setValue("title","Quick saved");if(!c.saveCurrentProject()||c.projectDirty())return 13;
   c.setValue("title","Not saved");c.loadRecent(0);if(c.settings().value("title").toString()!="Quick saved")return 13;
   c.setValue("color1","#abcdef");c.setValue("radius",29);c.setValue("style",4);
   if(!c.storePersonalPreset("  Smoke design  ")||c.storePersonalPreset("smoke design")||c.storePersonalPreset("   ")||c.personalPresets().size()!=1)return 14;
   if(!c.renamePersonalPreset("Smoke design","My visual")||c.personalPresets().value(0)!="My visual")return 14;
   c.setValue("color1","#000000");c.setValue("radius",20);c.setValue("style",0);c.setValue("title","Keep title");
   c.setValue("encoder","cpu");c.setValue("graphics","cpu");c.setValue("clipStart",2);
   c.applyExportPreset(3);
   if(c.settings().value("codec").toString()!="av1"||c.settings().value("fps").toInt()!=60||c.settings().value("quality").toInt()!=24||c.settings().value("resolution").toString()!="3840x2160"||c.settings().value("encoder").toString()!="cpu"||c.settings().value("graphics").toString()!="cpu"||c.settings().value("clipStart").toInt()!=2)return 15;
   if(!c.applyPersonalPreset("My visual")||c.settings().value("color1").toString()!="#abcdef"||c.settings().value("radius").toInt()!=29||c.settings().value("style").toInt()!=4||c.settings().value("title").toString()!="Keep title"||c.settings().value("codec").toString()!="av1")return 16;
   c.applyExportPreset(5);if(c.settings().value("codec").toString()!="png"||!c.settings().value("transparent").toBool())return 15;
   c.applyExportPreset(0);if(c.settings().value("codec").toString()!="h264"||c.settings().value("transparent").toBool())return 15;
   if(!c.saveCurrentProject())return 13;
   c.setValue("radius",33);if(!c.discardChangesForClose()||c.projectDirty())return 18;
   c.loadRecent(0);if(c.settings().value("radius").toInt()!=29)return 18;

  }
 }
 QQuickStyle::setStyle("Basic");qmlRegisterType<PreviewItem>("Nectra.Spectrum",1,0,"SpectrumPreview");
 Controller studio;if(smoke&&studio.recoveryAvailable())return 8;
 if(smoke){
  if(studio.personalPresets().value(0)!="My visual"||!studio.applyPersonalPreset("My visual")||studio.settings().value("color1").toString()!="#abcdef"||!studio.removePersonalPreset("My visual")||!studio.personalPresets().isEmpty())return 17;
  // Keep the GUI smoke session clean; this path is isolated from normal user settings.
  studio.saveProject(QUrl::fromLocalFile(smokeDir.filePath("gui.prism.json")));
 }
 if(smoke){const auto presets=studio.designPresetList();if(presets.size()!=18)return 11;for(const auto& item:presets){const auto url=item.toMap().value("thumbnail").toString();if(!QFileInfo::exists(":"+url.mid(4)))return 11;}}
 if(smoke){studio.setPreviewFps(30);if(studio.previewFps()!=30)return 9;studio.setPreviewFps(60);if(studio.previewFps()!=60)return 9;}
 QQmlApplicationEngine engine;engine.rootContext()->setContextProperty("studio",&studio);
 engine.load(QUrl(QStringLiteral("qrc:/qml/Main.qml")));if(engine.rootObjects().isEmpty())return 1;
 if(smoke)QTimer::singleShot(2500,&app,[&]{app.exit(studio.measuredPreviewFps()>0&&studio.previewFrameMs()>0?0:10);});
 return app.exec();
}
