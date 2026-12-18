import QtQuick
import QtQml.Models
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import Nectra.Spectrum 1.0

ApplicationWindow {
    id: root
    visible: true
    width: 1440
    height: 950
    minimumWidth: 1160
    minimumHeight: 780
    title: "Nectra Spectrum v1.0.0-RC1" + (studio.projectDirty ? " *" : "")
    property bool closeAuthorized: false
    property bool closeAfterSave: false
    onClosing: function(event) {
        if (closeAuthorized) return
        if (studio.busy) { event.accepted = false; busyClose.open(); return }
        if (studio.projectDirty) { event.accepted = false; closeConfirm.open() }
    }
    function finishClose() { closeAuthorized = true; root.close() }
    readonly property var theme: studio.settings.uiTheme === "pastel" ? ({
        canvas:"#eaf1fc",panel:"#ffffff",toolbar:"#f7fbff",raised:"#e7effb",border:"#d0ddef",text:"#253956",muted:"#596d8a",accent:"#337fc1",highlight:"#9cd0f7",highlightText:"#173650",graph:"#f1f6ff",grid:"#d8e4f5",selection:"#d5e6fb",clip:"#588fcb",node:"#e0ebfa",key:"#a05d26"
    }) : studio.settings.uiTheme === "light" ? ({
        canvas:"#f1f3f6",panel:"#ffffff",toolbar:"#fafbfc",raised:"#e9edf3",border:"#d2d8e1",text:"#263345",muted:"#65758c",accent:"#305c9b",highlight:"#b9d4f8",highlightText:"#20334f",graph:"#f5f7fa",grid:"#dce2ea",selection:"#e0e9f6",clip:"#6385b3",node:"#e7edf6",key:"#99601d"
    }) : ({
        canvas:"#10141c",panel:"#1a202c",toolbar:"#141a24",raised:"#252f40",border:"#303645",text:"#e5e7ef",muted:"#929aab",accent:"#95ebd7",highlight:"#8fe9d1",highlightText:"#142b29",graph:"#11151e",grid:"#303847",selection:"#273348",clip:"#507bd3",node:"#29303d",key:"#fbc580"
    })
    color: theme.canvas
    palette.window: theme.panel
    palette.windowText: theme.text
    palette.base: theme.panel
    palette.alternateBase: theme.raised
    palette.text: theme.text
    palette.button: theme.raised
    palette.buttonText: theme.text
    palette.highlight: theme.highlight
    palette.highlightedText: theme.highlightText
    readonly property color muted: theme.muted
    readonly property color accent: theme.accent
    readonly property var styleNames: ["원형 바", "원형 파형", "원형 도트", "양방향 바", "직선 바", "시간영역 파형", "구체", "스펙트럼 지형", "레이더", "파티클 링"]
    readonly property var sourceNames: ["연결 없음", "극저음", "저음", "중음", "고음", "전체 에너지", "온셋"]
    readonly property var signalNames: ["20–70 Hz", "70–250 Hz", "250 Hz–2 kHz", "2–16 kHz", "Full energy", "Onset"]
    readonly property bool alphaFormat: studio.settings.codec === "prores" || studio.settings.codec === "png"
    readonly property bool sequenceFormat: studio.settings.codec === "png"
    readonly property bool depthFormat: studio.settings.codec === "hevc" || studio.settings.codec === "av1"
    readonly property var resolutions: ["1920x1080", "1280x720", "1080x1920", "1080x1080", "3840x2160"]
    function clock(s) { let t = Math.max(0, Math.floor(s)); return Math.floor(t/60) + ":" + String(t%60).padStart(2, "0") }
    function timecode(s) {
        let fps=studio.settings.fps, f=Math.max(0,Math.floor(s*fps+0.000001)), t=Math.floor(f/fps)
        return String(Math.floor(t/3600)).padStart(2,"0")+":"+String(Math.floor(t/60)%60).padStart(2,"0")+":"+String(t%60).padStart(2,"0")+":"+String(f%fps).padStart(2,"0")
    }

    component SectionTitle: Label { font.pixelSize: 15; font.bold: true; color: root.theme.text; Layout.topMargin: 10; Layout.bottomMargin: 2 }
    component SubLabel: Label { font.pixelSize: 11; color: root.muted }
    component SettingSlider: ColumnLayout {
        id: settingSlider
        property string settingKey
        property string label
        property real low: 0
        property real high: 100
        property real increment: 1
        property string suffix: "%"
        Layout.fillWidth: true
        spacing: 1
        RowLayout {
            Layout.fillWidth: true
            Label { text: settingSlider.label; font.pixelSize: 12; Layout.fillWidth: true }
            Label { text: Math.round(control.value) + settingSlider.suffix; color: root.accent; font.pixelSize: 11 }
        }
        Slider {
            id: control
            Layout.fillWidth: true
            from: settingSlider.low; to: settingSlider.high; stepSize: settingSlider.increment
            value: Number(studio.settings[settingSlider.settingKey])
            enabled: !studio.busy
            onMoved: studio.setValue(settingSlider.settingKey, value)
        }
    }
    component SettingText: ColumnLayout {
        id: settingText
        property string settingKey
        property string label
        Layout.fillWidth: true
        spacing: 3
        SubLabel { text: settingText.label }
        TextField {
            Layout.fillWidth: true
            text: String(studio.settings[settingText.settingKey])
            enabled: !studio.busy
            onEditingFinished: studio.setValue(settingText.settingKey, text)
        }
    }

    component ColorField: RowLayout {
        id: colorField
        property string settingKey
        property string label
        Layout.fillWidth: true
        Label { text: colorField.label; Layout.preferredWidth: 52; color: root.muted; font.pixelSize: 11 }
        Rectangle {
            Layout.preferredWidth: 30; Layout.preferredHeight: 28; radius: 5
            color: studio.settings[colorField.settingKey]; border.color: root.theme.border
            MouseArea { anchors.fill: parent; enabled: !studio.busy; onClicked: { picker.key=colorField.settingKey; picker.selectedColor=studio.settings[picker.key]; picker.open() } }
        }
        TextField { Layout.fillWidth: true; text: studio.settings[colorField.settingKey]; enabled: !studio.busy; onEditingFinished: studio.setValue(colorField.settingKey,text) }
    }
    ColorDialog { id: picker; property string key: "color1"; title: "색상 선택"; onAccepted: studio.setValue(key,selectedColor.toString()) }
    FileDialog { id: presetOpen; title: "디자인 프리셋 불러오기"; nameFilters: ["Spectrum design (*.prismdesign.json *.json)"]; onAccepted: studio.loadDesignPreset(selectedFile) }
    FileDialog { id: presetSave; title: "디자인 프리셋 저장"; fileMode: FileDialog.SaveFile; defaultSuffix: "json"; nameFilters: ["Spectrum design (*.prismdesign.json *.json)"]; onAccepted: studio.saveDesignPreset(selectedFile) }
    FileDialog { id: fileOpen; title: "음원 열기"; nameFilters: ["Audio files (*.mp3 *.wav *.flac *.m4a *.aac *.ogg *.opus *.aiff)", "All files (*)"]; onAccepted: studio.loadAudio(selectedFile) }
    FileDialog { id: projectOpen; title: "Spectrum 프로젝트 불러오기"; nameFilters: ["Spectrum project (*.json)", "All files (*)"]; onAccepted: root.requestProject(selectedFile, -1, false) }
    FileDialog { id: projectSave; title: "프로젝트 저장"; fileMode: FileDialog.SaveFile; defaultSuffix: "json"; nameFilters: ["Spectrum project (*.prism.json *.json)"]; onAccepted: {
        let saved = studio.saveProject(selectedFile)
        if (root.closeAfterSave && saved) root.finishClose()
        root.closeAfterSave = false
    }
    onRejected: root.closeAfterSave = false
    }
    FileDialog { id: videoSave; title: "영상 저장"; fileMode: FileDialog.SaveFile; defaultSuffix: studio.settings.codec === "prores" ? "mov" : studio.settings.container; nameFilters: studio.settings.codec === "prores" ? ["QuickTime ProRes (*.mov)"] : studio.settings.container === "mkv" ? ["Matroska video (*.mkv)"] : ["MP4 video (*.mp4)"]; onAccepted: studio.exportVideo(selectedFile) }
    FolderDialog { id: sequenceFolder; title: "PNG 시퀀스 상위 폴더 선택"; onAccepted: studio.exportVideo(selectedFolder) }
    FileDialog { id: bgOpen; title: "배경 이미지"; nameFilters: ["Images (*.png *.jpg *.jpeg *.webp *.bmp)"]; onAccepted: studio.setImage("background", selectedFile) }
    FileDialog { id: artOpen; title: "앨범 이미지"; nameFilters: ["Images (*.png *.jpg *.jpeg *.webp *.bmp)"]; onAccepted: studio.setImage("art", selectedFile) }

    Dialog {
        id: busyClose
        anchors.centerIn: parent
        modal: true
        title: "작업 진행 중"
        standardButtons: Dialog.Ok
        Label { width: 340; wrapMode: Text.Wrap; text: "작업 완료를 기다리거나 하단 취소 버튼으로 작업을 중단한 뒤 종료해 주세요." }
    }
    Dialog {
        id: closeConfirm
        anchors.centerIn: parent
        modal: true
        title: "저장하지 않은 변경 사항"
        ColumnLayout {
            spacing: 12
            Label { Layout.preferredWidth: 360; wrapMode: Text.Wrap; text: "종료하기 전에 프로젝트를 저장할까요?" }
            RowLayout {
                Layout.fillWidth: true
                Button {
                    text: "저장"; highlighted: true; Layout.fillWidth: true
                    onClicked: {
                        closeConfirm.close()
                        if (studio.projectPath === "") { root.closeAfterSave = true; projectSave.open() }
                        else if (studio.saveCurrentProject()) root.finishClose()
                    }
                }
                Button {
                    text: "저장 안 함"
                    onClicked: { if (studio.discardChangesForClose()) { closeConfirm.close(); root.finishClose() } }
                }
                Button { text: "취소"; onClicked: closeConfirm.close() }
            }
        }
    }
    function quickSave() {
        if (studio.projectPath === "") projectSave.open()
        else studio.saveCurrentProject()
    }
    Dialog {
        id: personalDelete
        anchors.centerIn: parent
        modal: true
        title: "내 프리셋 삭제"
        property string presetName
        standardButtons: Dialog.Yes | Dialog.No
        Label { width: 300; wrapMode: Text.Wrap; text: personalDelete.presetName + " 프리셋을 삭제할까요?" }
        onAccepted: studio.removePersonalPreset(presetName)
    }
    function requestProject(url, recentIndex, recovery) {
        replaceDialog.projectUrl = url
        replaceDialog.recentIndex = recentIndex
        replaceDialog.recovery = recovery
        if (studio.projectDirty) replaceDialog.open()
        else replaceDialog.openRequested()
    }
    Dialog {
        id: replaceDialog
        anchors.centerIn: parent
        modal: true
        title: "현재 프로젝트 변경 사항"
        property url projectUrl
        property int recentIndex: -1
        property bool recovery: false
        function openRequested() {
            if (recovery) studio.recoverProject()
            else if (recentIndex >= 0) studio.loadRecent(recentIndex)
            else studio.loadProject(projectUrl)
        }
        standardButtons: Dialog.Ok | Dialog.Cancel
        Label { text: "저장하지 않은 변경 사항을 버리고 프로젝트를 불러올까요?"; wrapMode: Text.WordWrap; width: 340 }
        onAccepted: openRequested()
    }
    Dialog {
        id: discardDialog
        anchors.centerIn: parent
        modal: true
        title: "복구 파일 삭제"
        standardButtons: Dialog.Yes | Dialog.No
        Label { text: "이전 세션의 자동 저장본을 삭제할까요?"; wrapMode: Text.WordWrap; width: 310 }
        onAccepted: studio.discardRecovery()
    }
    menuBar: MenuBar {
        Menu {
            title: "프로젝트"
            MenuItem { text: "불러오기…"; enabled: !studio.busy; onTriggered: projectOpen.open() }
            MenuItem { text: "저장"; enabled: !studio.busy; onTriggered: root.quickSave() }
            MenuItem { text: "다른 이름으로 저장…"; enabled: !studio.busy; onTriggered: projectSave.open() }
            Menu {
                id: recentMenu
                title: "최근 프로젝트"
                enabled: !studio.busy && studio.recentProjects.length > 0
                Instantiator {
                    model: studio.recentProjects
                    delegate: MenuItem {
                        required property string modelData
                        required property int index
                        text: modelData
                        onTriggered: root.requestProject("", index, false)
                    }
                    onObjectAdded: (index, object) => recentMenu.insertItem(index, object)
                    onObjectRemoved: (index, object) => recentMenu.removeItem(object)
                }
            }
            MenuSeparator {}
            MenuItem { text: "자동 저장본 복구"; enabled: studio.recoveryAvailable && !studio.busy; onTriggered: root.requestProject("", -1, true) }
            MenuItem { text: "이전 자동 저장본 삭제…"; enabled: studio.recoveryAvailable && !studio.busy; onTriggered: discardDialog.open() }
        }
    }
    Dialog {
        id: paletteGallery
        anchors.centerIn: parent
        modal: true
        width: Math.min(root.width - 60, 880)
        height: Math.min(root.height - 60, 650)
        title: "색상 프리셋 갤러리"
        standardButtons: Dialog.Close
        contentItem: GridView {
            id: galleryGrid
            clip: true
            model: studio.designPresetList
            cellWidth: width / Math.max(2, Math.floor(width / 180))
            cellHeight: 143
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar {}
            delegate: ItemDelegate {
                id: paletteTile
                required property int index
                required property var modelData
                width: galleryGrid.cellWidth - 5
                height: galleryGrid.cellHeight - 5
                padding: 6
                enabled: !studio.busy
                highlighted: designPreset.currentIndex === index
                background: Rectangle {
                    radius: 6
                    color: paletteTile.highlighted || paletteTile.hovered ? root.theme.selection : root.theme.panel
                    border.color: paletteTile.highlighted ? root.accent : root.theme.border
                }
                contentItem: ColumnLayout {
                    spacing: 3
                    Image {
                        Layout.fillWidth: true; Layout.fillHeight: true
                        source: paletteTile.modelData.thumbnail
                        fillMode: Image.PreserveAspectFit
                        smooth: true
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        Label { text: paletteTile.modelData.name; font.pixelSize: 12; Layout.fillWidth: true; elide: Text.ElideRight }
                        Repeater {
                            model: [paletteTile.modelData.primary, paletteTile.modelData.middle, paletteTile.modelData.accent]
                            delegate: Rectangle { required property string modelData; width: 10; height: 10; radius: 3; color: modelData }
                        }
                    }
                }
                onClicked: {
                    designPreset.currentIndex = index
                    studio.applyDesignPreset(index)
                    paletteGallery.close()
                }
            }
        }
    }
    Shortcut { sequence: StandardKey.Save; enabled: !studio.busy; onActivated: root.quickSave() }
    Shortcut { sequence: StandardKey.SaveAs; enabled: !studio.busy; onActivated: projectSave.open() }
    Shortcut { sequence: StandardKey.Open; enabled: !studio.busy; onActivated: projectOpen.open() }
    Shortcut { sequence: StandardKey.Undo; enabled: studio.canUndo && !studio.busy && !studio.playing; onActivated: studio.undoTimeline() }
    Shortcut { sequence: StandardKey.Redo; enabled: studio.canRedo && !studio.busy && !studio.playing; onActivated: studio.redoTimeline() }
    header: ToolBar {
        background: Rectangle { color: root.theme.toolbar; border.color: root.theme.border }
        contentItem: RowLayout {
            spacing: 12
            Label { text: "◈"; color: root.accent; font.pixelSize: 27; Layout.leftMargin: 18 }
            ColumnLayout {
                spacing: 0
                Label { text: "Nectra Spectrum"; font.pixelSize: 17; font.bold: true }
                SubLabel { text: "WORKSPACE · v1.0.0-RC1" }
            }
            Item { Layout.fillWidth: true }
            ComboBox { Layout.preferredWidth: 110; model:["Dark","Light","Pastel Sky"]; currentIndex:Math.max(0,["dark","light","pastel"].indexOf(studio.settings.uiTheme)); enabled:!studio.busy; onActivated:studio.setValue("uiTheme",["dark","light","pastel"][currentIndex]) }
            Button { text: "음원 열기"; enabled: !studio.busy; onClicked: fileOpen.open() }
            Button { text: "프로젝트 불러오기"; enabled: !studio.busy; onClicked: projectOpen.open() }
            Button { text: "저장"; enabled: !studio.busy; onClicked: root.quickSave() }
            Button {
                text: root.sequenceFormat ? "PNG 시퀀스 출력" : "영상 렌더링 · " + studio.settings.codec.toUpperCase()
                highlighted: true
                enabled: studio.loaded && !studio.busy
                onClicked: { if(root.sequenceFormat) sequenceFolder.open(); else videoSave.open() }
                Layout.rightMargin: 16
            }
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.margins: 14
        spacing: 12
        SplitView {
            id: workspace
            orientation: Qt.Vertical
            Layout.fillWidth: true
            Layout.fillHeight: true
            handle: Rectangle { implicitHeight: 7; color: root.theme.canvas; Rectangle { anchors.centerIn:parent; width:45;height:3;radius:2;color:root.theme.border } }
            Item {
                SplitView.fillWidth: true
                SplitView.minimumHeight: 210
                SplitView.preferredHeight: Math.max(210,workspace.height*.47)
                ColumnLayout {
                    anchors.fill: parent
                    spacing: 6

            RowLayout {
                Layout.fillWidth: true
                Label { text: "미리보기"; font.pixelSize: 16; font.bold: true; Layout.fillWidth: true }
                Label { text: studio.beatInfo.ready && studio.beatInfo.bpm>0 ? "BPM ≈ "+Math.round(studio.beatInfo.bpm)+" (분석)" : studio.bpm > 0 ? "BPM ≈ " + Math.round(studio.bpm)+" (실시간)" : "BPM —"; color: root.accent; font.pixelSize: 12 }
                ComboBox {
                    Layout.preferredWidth: 88
                    model: ["30 FPS", "60 FPS"]
                    currentIndex: studio.previewFps === 60 ? 1 : 0
                    enabled: !studio.busy
                    onActivated: studio.setPreviewFps(currentIndex === 1 ? 60 : 30)
                    ToolTip.visible: hovered; ToolTip.text: "미리보기 목표 FPS (영상 출력 FPS와 별개)"
                }
                SubLabel {
                    text: studio.busy || (studio.loaded && !studio.playing) ? "미리보기 정지" :
                        studio.measuredPreviewFps > 0 ? studio.measuredPreviewFps.toFixed(1) + " FPS · " + studio.previewFrameMs.toFixed(1) + " ms" : "FPS 측정 중"
                    color: studio.measuredPreviewFps >= studio.previewFps * 0.9 ? root.accent : root.muted
                    ToolTip.visible: previewStatsHover.hovered
                    ToolTip.text: "실제 생성된 미리보기 프레임 및 평균 처리 시간. 모니터 표시 FPS와 다를 수 있습니다."
                    HoverHandler { id: previewStatsHover }
                }
                SubLabel { text: studio.settings.resolution + " · 출력 " + studio.settings.fps + " FPS" }
            }
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumHeight: 100
                color: "#080b12"; radius: 10; border.color: root.theme.border
                SpectrumPreview { anchors.fill: parent; anchors.margins: 4; controller: studio }
            }
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 81
                color: root.theme.raised; border.color: root.theme.border; radius: 8
                ColumnLayout {
                    anchors.fill: parent; anchors.margins: 10; spacing: 5
                    RowLayout {
                        Layout.fillWidth: true
                        Label { text: studio.loaded ? studio.audioName : "음원 선택 · 데모 미리보기"; font.bold: true; Layout.fillWidth: true; elide: Text.ElideRight }
                        Label { text: root.timecode(studio.position)+" / "+root.clock(studio.duration); font.family:"Consolas"; color:root.accent; font.pixelSize:13 }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        Button { text: studio.playing ? "Ⅱ" : "▶"; enabled: studio.loaded && !studio.busy; onClicked: studio.togglePlay(); Layout.preferredWidth: 45 }
                        Button { text: "↺"; enabled: studio.loaded && !studio.busy; onClicked: studio.seek(0); Layout.preferredWidth: 38 }
                        Button { text:"‹"; enabled:studio.loaded && !studio.busy && !studio.playing; onClicked:studio.seek(Math.max(0,(Math.round(studio.position*studio.settings.fps)-1)/studio.settings.fps)); ToolTip.visible:hovered;ToolTip.text:"이전 프레임" }
                        Button { text:"›"; enabled:studio.loaded && !studio.busy && !studio.playing; onClicked:studio.seek(Math.min(studio.duration,(Math.round(studio.position*studio.settings.fps)+1)/studio.settings.fps)); ToolTip.visible:hovered;ToolTip.text:"다음 프레임" }
                        Slider { Layout.fillWidth: true; from: 0; to: Math.max(.01, studio.duration); value: studio.position; enabled: studio.loaded && !studio.busy; onPressedChanged: if (!pressed) studio.seek(value); onMoved: if (!pressed) studio.seek(value) }
                    }
                }
            }
                }
            }
            Rectangle {
                SplitView.fillWidth: true
                SplitView.fillHeight: true
                SplitView.minimumHeight: 395
                color: root.theme.panel; radius: 9; border.color: root.theme.border
                ColumnLayout {
                    anchors.fill: parent; anchors.margins: 5; spacing: 4
                    TabBar {
                        id: editorTabs; Layout.fillWidth: true
                        TabButton { text: "레이어 / 타임라인" }
                        TabButton { text: "노드 그래프" }
                        TabButton { text: "오디오 라우팅" }
                    }
                    StackLayout {
                        Layout.fillWidth: true; Layout.fillHeight: true; currentIndex: editorTabs.currentIndex
                        TimelineEditor { controller: studio; styleNames: root.styleNames; theme: root.theme }
                        NodeEditor { controller: studio; theme: root.theme }
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                color: root.theme.panel; radius: 9; border.color: root.theme.border
                ColumnLayout {
                    anchors.fill: parent; anchors.margins: 12; spacing: 8
                    RowLayout {
                        Layout.fillWidth: true
                        Label { text: "Audio reactive routing"; font.bold: true; font.pixelSize: 15; Layout.fillWidth: true }
                        Button { text: "기본 연결 복원"; enabled: !studio.busy; onClicked: studio.resetRoutes() }
                    }
                    RowLayout {
                        Layout.fillWidth: true; Layout.fillHeight: true; spacing: 20
                        ColumnLayout {
                            Layout.preferredWidth: 152; Layout.alignment: Qt.AlignTop
                            Label { text: "오디오 분석"; font.bold: true; color: root.accent; font.pixelSize: 12 }
                            Repeater {
                                model: 6
                                delegate: ColumnLayout {
                                    required property int index
                                    Layout.fillWidth: true; spacing: 2
                                    SubLabel { text: root.signalNames[index] }
                                    ProgressBar { Layout.fillWidth: true; from: 0; to: 1; value: studio.meters[index] || 0 }
                                }
                            }
                            Item { Layout.fillHeight: true }
                        }
                        Rectangle { Layout.preferredWidth: 1; Layout.fillHeight: true; color: root.theme.border }
                        ScrollView {
                            id: routesScroll
                            Layout.fillWidth: true; Layout.fillHeight: true; clip: true
                            ColumnLayout {
                                width: routesScroll.availableWidth
                                Repeater {
                                    model: studio.routes
                                    delegate: RowLayout {
                                        required property int index
                                        required property var modelData
                                        Layout.fillWidth: true; spacing: 8
                                        Label { text: modelData.name; Layout.preferredWidth: 98; font.pixelSize: 12 }
                                        ComboBox {
                                            id: src
                                            Layout.preferredWidth: 130
                                            model: root.sourceNames
                                            currentIndex: modelData.source
                                            enabled: !studio.busy
                                            onActivated: studio.setRoute(index, currentIndex, strength.value)
                                        }
                                        Slider {
                                            id: strength
                                            Layout.fillWidth: true; from: 0; to: 100; value: modelData.strength
                                            enabled: !studio.busy
                                            onPressedChanged: if (!pressed) studio.setRoute(index, src.currentIndex, value)
                                            onMoved: if (!pressed) studio.setRoute(index, src.currentIndex, value)
                                        }
                                        Label { text: Math.round(strength.value) + "%"; Layout.preferredWidth: 34; font.pixelSize: 11; color: root.accent }
                                    }
                                }
                            }
                        }
                    }
                }
            }
                    }
                }
            }
        }
        Rectangle {
            Layout.preferredWidth: 350
            Layout.minimumWidth: 320
            Layout.fillHeight: true
            color: root.theme.panel; radius: 8; border.color: root.theme.border
            ColumnLayout {
                anchors.fill: parent; anchors.margins: 10; spacing: 7
                RowLayout {
                    Layout.fillWidth:true
                    Label {text:"Inspector";font.pixelSize:17;font.bold:true;Layout.fillWidth:true}
                    SubLabel {text:root.styleNames[studio.settings.style]}
                }
                TabBar {
                    id: inspectorTabs; Layout.fillWidth:true
                    TabButton {text:"스펙트럼"}
                    TabButton {text:"모션"}
                    TabButton {text:"디자인"}
                    TabButton {text:"출력"}
                }
                StackLayout {
                    Layout.fillWidth:true; Layout.fillHeight:true; currentIndex:inspectorTabs.currentIndex
                    ScrollView {
                        id: inspectorScroll0
                        Layout.fillWidth:true; Layout.fillHeight:true; clip:true
                        ColumnLayout {
                            width: inspectorScroll0.availableWidth; spacing:7
                    SectionTitle { text: "스펙트럼 설정" }
                    ComboBox { Layout.fillWidth: true; model: root.styleNames; currentIndex: studio.settings.style; enabled: !studio.busy; onActivated: studio.setValue("style", currentIndex) }
                    SettingSlider { settingKey: "count"; label: "요소 개수"; low: 48; high: 240; increment: 4; suffix: "" }
                    SettingSlider { settingKey: "radius"; label: "원 크기"; low: 15; high: 38 }
                    SettingSlider { settingKey: "sensitivity"; label: "반응 강도"; low: 20; high: 220 }
                    SettingSlider { settingKey: "headroom"; label: "피크 헤드룸"; low: 0; high: 30; suffix: " dB" }
                    SettingSlider { settingKey: "barLength"; label: "원형 바 최대 길이"; low: 25; high: 100 }
                    SettingSlider { settingKey: "barWidth"; label: "바 두께"; low: 20; high: 250 }
                    SettingSlider { settingKey: "barGap"; label: "최소 간격"; low: 0; high: 90 }
                    SubLabel { text: "바 끝 모양" }
                    ComboBox { Layout.fillWidth:true; model:["둥근 끝","평평한 끝"]; currentIndex:studio.settings.barCap; enabled:!studio.busy; onActivated:studio.setValue("barCap",currentIndex) }
                    SubLabel { text: "원형 바 방향" }
                    ComboBox { Layout.fillWidth:true; model:["기본 / 바깥쪽","안쪽","양방향"]; currentIndex:studio.settings.barDirection; enabled:!studio.busy; onActivated:studio.setValue("barDirection",currentIndex) }
                    SubLabel { text: "분석 모드" }
                    ComboBox { Layout.fillWidth: true; model: ["Enhanced · 로그 대역", "Legacy · 기존 분석"]; currentIndex: studio.settings.enhanced ? 0 : 1; enabled: !studio.busy; onActivated: studio.setValue("enhanced", currentIndex === 0) }
                    SettingSlider { visible: !studio.settings.enhanced; settingKey: "smooth"; label: "부드러움"; low: 0; high: 94 }
                    SubLabel { visible: studio.settings.enhanced; text: "음악 반응 프로필" }
                    ComboBox { visible: studio.settings.enhanced; Layout.fillWidth: true; model: ["Enhanced · 기존 반응", "Balanced · 대역별 균형", "Impact · 빠른 타격감", "Fluid · 부드러운 잔상"]; currentIndex: studio.settings.responseProfile; enabled: !studio.busy; onActivated: studio.setValue("responseProfile", currentIndex) }
                    SettingSlider { visible: studio.settings.enhanced && studio.settings.responseProfile > 0; settingKey: "transientAmount"; label: "트랜지언트 강조"; low: 0; high: 100; suffix: " %" }
                    CheckBox { visible: studio.settings.enhanced; text: "자동 감도 (느린 AGC)"; checked: studio.settings.autoGain; enabled: !studio.busy; onClicked: studio.setValue("autoGain",checked) }
                    SubLabel { visible: studio.settings.enhanced; text: "자동 보정 " + (studio.gainDb >= 0 ? "+" : "") + studio.gainDb.toFixed(1) + " dB"; color: root.accent }
                    SettingSlider { visible: studio.settings.enhanced; settingKey: "attackMs"; label: "Attack · 상승"; low: 5; high: 250; suffix: " ms" }
                    SettingSlider { visible: studio.settings.enhanced; settingKey: "releaseMs"; label: "Release · 하강"; low: 20; high: 1500; suffix: " ms" }
                    SettingSlider { visible: studio.settings.enhanced; settingKey: "noiseFloor"; label: "노이즈 게이트"; low: -100; high: -45; suffix: " dBFS" }
                    SettingSlider { visible: studio.settings.enhanced; settingKey: "spectralTilt"; label: "고역 보정"; low: 0; high: 6; suffix: " dB/oct" }
                    SettingSlider { settingKey: "glow"; label: "발광 효과" }
                    RowLayout { Layout.fillWidth: true; SubLabel { text: "실시간 피크"; Layout.fillWidth: true } Label { text: Math.round(studio.peak*100) + "%"; color: root.accent } }
                    ProgressBar { Layout.fillWidth: true; from: 0; to: 1; value: studio.peak }
                    CheckBox { text: "좌우 대칭"; checked: studio.settings.mirror; enabled: !studio.busy; onClicked: studio.setValue("mirror", checked) }
                        }
                    }
                    ScrollView {
                        id: inspectorScroll1
                        Layout.fillWidth:true; Layout.fillHeight:true; clip:true
                        ColumnLayout {
                            width: inspectorScroll1.availableWidth; spacing:7
                    SectionTitle { text: "렌더링 품질" }
                    ComboBox {
                        Layout.fillWidth: true; model: ["Classic · 기존 품질", "Cinematic · 고정밀 Glow / AA"]
                        currentIndex: studio.settings.renderQuality
                        enabled: !studio.busy
                        onActivated: studio.setValue("renderQuality", currentIndex)
                    }
                    SubLabel { text: studio.settings.renderQuality === 1 ? "4샘플 AA · FP16 Bloom · 디더링" : "기존 품질과 호환 · 빠른 렌더링" }
                    SectionTitle { text: "광학 효과" }
                    ComboBox { id: opticsPreset; Layout.fillWidth:true; model:["Off","Prism","Nebula","Glass"]; enabled:!studio.busy; onActivated:studio.applyOpticsPreset(currentIndex) }
                    Button { Layout.fillWidth:true; text:"광학 프리셋 적용"; enabled:!studio.busy; onClicked:studio.applyOpticsPreset(opticsPreset.currentIndex) }
                    SettingSlider { settingKey:"opticalHalo"; label:"궤도 광륜 · Halo" }
                    SettingSlider { settingKey:"prismaticCore"; label:"스펙트럼 발광 코어" }
                    SettingSlider { settingKey:"particleDepth"; label:"파티클 입체감" }
                    SettingSlider { settingKey:"echoTint"; label:"에코 색상 변화"; visible:studio.settings.echoAmount>0 }
                    SectionTitle { text: "Bloom 및 파티클" }
                    CheckBox { text: "Bloom 후처리 사용"; checked: studio.settings.postBloom; enabled: !studio.busy; onClicked: studio.setValue("postBloom", checked) }
                    SettingSlider { settingKey: "bloomStrength"; label: "Bloom 강도" }
                    SettingSlider { settingKey: "bloomThreshold"; label: "밝기 임계값"; high: 95 }
                    SettingSlider { settingKey: "bloomRadius"; label: "Bloom 반경 (FHD 기준)"; low: 1; high: 40; suffix: " px" }
                    SettingSlider { settingKey: "particleDensity"; label: "파티클 밀도"; low: 0; high: 300 }
                    SettingSlider { settingKey: "particleSpeed"; label: "파티클 속도"; low: 10; high: 300 }
                    SettingSlider { settingKey: "particleTrail"; label: "파티클 잔상" }
                    SubLabel { text: "파티클 이동" }
                    ComboBox { Layout.fillWidth:true; model:["방사형","궤도 회전","중심 흡입","비트 분출"]; currentIndex:studio.settings.particleMode; enabled:!studio.busy; onActivated:studio.setValue("particleMode",currentIndex) }
                    SettingSlider { settingKey:"particleLife"; label:"파티클 수명"; low:25; high:200 }
                    SettingSlider { settingKey:"particleSize"; label:"파티클 크기"; low:25; high:300 }
                    Rectangle { Layout.fillWidth:true; Layout.preferredHeight:1; color:root.theme.border }
                    SectionTitle { text: "모션 그래픽" }
                    ComboBox { id: motionPreset; Layout.fillWidth:true; model:["Off","Drift","Orbit","Impact","Glitch"]; enabled:!studio.busy; onActivated:studio.applyMotionPreset(currentIndex) }
                    Button { Layout.fillWidth:true; text:"모션 프리셋 적용"; enabled:!studio.busy; onClicked:studio.applyMotionPreset(motionPreset.currentIndex) }
                    SettingSlider { settingKey:"motionZoom"; label:"저음·비트 줌" }
                    SettingSlider { settingKey:"motionShake"; label:"비트 카메라 흔들림" }
                    SettingSlider { settingKey:"motionSpin"; label:"회전 속도 / 방향"; low:-100; high:100 }
                    SettingSlider { settingKey:"echoAmount"; label:"스펙트럼 에코" }
                    SettingSlider { settingKey:"echoMs"; label:"에코 길이"; low:100; high:1000; increment:50; suffix:" ms"; visible:studio.settings.echoAmount>0 }
                    SettingSlider { settingKey:"glitchAmount"; label:"비트 RGB 글리치" }

                        }
                    }
                    ScrollView {
                        id: inspectorScroll2
                        Layout.fillWidth:true; Layout.fillHeight:true; clip:true
                        ColumnLayout {
                            width: inspectorScroll2.availableWidth; spacing:7
                    SectionTitle { text: "디자인 프리셋" }
                    RowLayout {
                        Layout.fillWidth: true
                        ComboBox { id: designPreset; Layout.fillWidth: true; model: studio.designPresetList; textRole: "name"; enabled: !studio.busy; onActivated: studio.applyDesignPreset(currentIndex) }
                        Button { text: "갤러리"; enabled: !studio.busy; onClicked: paletteGallery.open() }
                    }
                    Image {
                        Layout.fillWidth: true; Layout.preferredHeight: 100
                        source: designPreset.currentIndex >= 0 ? studio.designPresetList[designPreset.currentIndex].thumbnail : ""
                        fillMode: Image.PreserveAspectFit
                        smooth: true
                    }
                    SubLabel { text: "원형 스펙트럼 예시 · 현재 스타일은 유지됩니다."; Layout.fillWidth: true; wrapMode: Text.Wrap }
                    RowLayout { Layout.fillWidth: true; Button { text:"적용"; Layout.fillWidth:true; enabled:!studio.busy; onClicked:studio.applyDesignPreset(designPreset.currentIndex) } Button { text:"저장"; enabled:!studio.busy; onClicked:presetSave.open() } Button { text:"불러오기"; enabled:!studio.busy; onClicked:presetOpen.open() } }
                    SectionTitle { text: "내 디자인 프리셋" }
                    ComboBox {
                        id: personalPreset
                        Layout.fillWidth: true
                        model: studio.personalPresets
                        enabled: !studio.busy && count > 0
                        displayText: count > 0 ? currentText : "저장된 프리셋 없음"
                    }
                    TextField { id: personalName; Layout.fillWidth: true; placeholderText: "프리셋 이름"; maximumLength: 64; enabled: !studio.busy }
                    RowLayout {
                        Layout.fillWidth: true
                        Button { text: "새로 저장"; Layout.fillWidth: true; enabled: !studio.busy && personalName.text.trim().length > 0; onClicked: { if (studio.storePersonalPreset(personalName.text)) { personalPreset.currentIndex = personalPreset.find(personalName.text.trim()); personalName.clear() } } }
                        Button { text: "적용"; enabled: !studio.busy && personalPreset.currentIndex >= 0; onClicked: studio.applyPersonalPreset(personalPreset.currentText) }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        Button { text: "이름 변경"; Layout.fillWidth: true; enabled: !studio.busy && personalPreset.currentIndex >= 0 && personalName.text.trim().length > 0; onClicked: { if (studio.renamePersonalPreset(personalPreset.currentText, personalName.text)) { personalPreset.currentIndex = personalPreset.find(personalName.text.trim()); personalName.clear() } } }
                        Button { text: "삭제"; enabled: !studio.busy && personalPreset.currentIndex >= 0; onClicked: { personalDelete.presetName = personalPreset.currentText; personalDelete.open() } }
                    }
                    SectionTitle { text: "색상 및 이미지" }
                    Rectangle {
                        Layout.fillWidth: true; Layout.preferredHeight: 34; radius:6; border.color:root.theme.border
                        gradient: Gradient { orientation: Gradient.Horizontal; GradientStop { position:0;color:studio.settings.color1 } GradientStop { position:studio.settings.colorMode===0?0:studio.settings.gradientMid/100;color:studio.settings.colorMode===0?studio.settings.color1:studio.settings.color3 } GradientStop { position:1;color:studio.settings.color2 } }
                    }
                    SubLabel { text: "그라데이션 모드" }
                    ComboBox { Layout.fillWidth:true; model:["2색 기본","3색 원형","3색 주파수","3색 레벨"]; currentIndex:studio.settings.colorMode; enabled:!studio.busy; onActivated:studio.setValue("colorMode",currentIndex) }
                    ColorField { settingKey:"color1"; label:"시작색" }
                    ColorField { settingKey:"color3"; label:"중간색"; visible:studio.settings.colorMode!==0 }
                    ColorField { settingKey:"color2"; label:"끝색" }
                    SettingSlider { settingKey:"gradientMid"; label:"중간색 위치"; low:10; high:90; visible:studio.settings.colorMode!==0 }
                    SettingSlider { settingKey:"gradientAngle"; label:"색상 회전"; low:0; high:360; suffix:"°"; visible:studio.settings.colorMode<2 }
                    ColorField { settingKey:"bgColor"; label:"배경색" }
                    SubLabel { text: "배경 스타일" }
                    ComboBox { Layout.fillWidth:true; model:["기본 헤일로","단색","움직이는 그라데이션"]; currentIndex:studio.settings.backgroundMode; enabled:!studio.busy; onActivated:studio.setValue("backgroundMode",currentIndex) }
                    SettingSlider { visible:studio.settings.backgroundMode===2; settingKey:"backgroundIntensity"; label:"배경 그라데이션" }
                    SettingSlider { visible:studio.settings.backgroundMode===2; settingKey:"backgroundSpeed"; label:"배경 이동 속도"; high:200 }
                    RowLayout { Layout.fillWidth: true; Button { text: "배경 이미지"; Layout.fillWidth: true; enabled: !studio.busy; onClicked: bgOpen.open() } Button { text: "제거"; enabled: !studio.busy; onClicked: studio.clearImage("background") } }
                    SettingSlider { settingKey: "dim"; label: "배경 어둡기"; high: 90 }
                    RowLayout { Layout.fillWidth: true; Button { text: "중앙 이미지"; Layout.fillWidth: true; enabled: !studio.busy; onClicked: artOpen.open() } Button { text: "제거"; enabled: !studio.busy; onClicked: studio.clearImage("art") } }
                    SettingText { settingKey: "title"; label: "곡 제목" }
                    SettingText { settingKey: "artist"; label: "아티스트" }
                    CheckBox { text: "제목 표시"; checked: studio.settings.showText; enabled: !studio.busy; onClicked: studio.setValue("showText", checked) }
                        }
                    }
                    ScrollView {
                        id: inspectorScroll3
                        Layout.fillWidth:true; Layout.fillHeight:true; clip:true
                        ColumnLayout {
                            width: inspectorScroll3.availableWidth; spacing:7
                    SectionTitle { text: "오프라인 출력" }
                    SubLabel { text: "빠른 출력 설정" }
                    ComboBox {
                        id: outputPreset
                        Layout.fillWidth: true
                        model: ["720p30 · H.264 표준", "1080p30 · H.264", "1080p60 · H.264", "4K60 · AV1 최고 품질", "세로 1080×1920 · 60 FPS", "투명 PNG · 1080p60"]
                        currentIndex: -1
                        displayText: currentIndex < 0 ? "출력 프리셋 선택" : currentText
                        enabled: !studio.busy
                        onActivated: { studio.applyExportPreset(currentIndex); currentIndex = -1 }
                    }
                    SubLabel { text: "화면 해상도" }
                    ComboBox { Layout.fillWidth: true; model: root.resolutions; currentIndex: Math.max(0,root.resolutions.indexOf(studio.settings.resolution)); enabled: !studio.busy; onActivated: studio.setValue("resolution", currentText) }
                    SubLabel { text: "프레임 레이트" }
                    ComboBox { Layout.fillWidth: true; model: ["30", "60"]; currentIndex: studio.settings.fps === 60 ? 1 : 0; enabled: !studio.busy; onActivated: studio.setValue("fps", Number(currentText)) }
                    SubLabel { text: "품질" }
                    ComboBox { Layout.fillWidth: true; model: ["표준", "고화질", "최고 품질"]; currentIndex: studio.settings.quality >= 24 ? 2 : studio.settings.quality >= 12 ? 1 : 0; enabled: !studio.busy; onActivated: studio.setValue("quality", [6,12,24][currentIndex]) }
                    SubLabel { text: "그래픽 렌더러" }
                    ComboBox { Layout.fillWidth: true; model: ["자동 (DirectX 12 우선)", "CPU / QPainter", "DirectX 12 강제"]; currentIndex: Math.max(0, ["auto","cpu","d3d12"].indexOf(studio.settings.graphics)); enabled: !studio.busy; onActivated: studio.setValue("graphics", ["auto","cpu","d3d12"][currentIndex]) }
                    SubLabel { text: studio.graphicsStatus; wrapMode: Text.WrapAnywhere; Layout.fillWidth: true }
                    SubLabel { text: "영상 코덱" }
                    ComboBox { Layout.fillWidth: true; model: ["H.264 / AVC", "H.265 / HEVC", "AV1", "ProRes 4444 / MOV", "PNG 시퀀스"]; currentIndex: Math.max(0,["h264","hevc","av1","prores","png"].indexOf(studio.settings.codec)); enabled: !studio.busy; onActivated: studio.setValue("codec", ["h264","hevc","av1","prores","png"][currentIndex]) }
                    SubLabel { text: "파일 컨테이너"; visible: !root.alphaFormat }
                    ComboBox { Layout.fillWidth: true; visible: !root.alphaFormat; model: ["MP4", "MKV (Matroska)"]; currentIndex: studio.settings.container === "mkv" ? 1 : 0; enabled: !studio.busy; onActivated: studio.setValue("container", ["mp4","mkv"][currentIndex]) }
                    SubLabel { text: "색상 비트 깊이"; visible: root.depthFormat }
                    ComboBox { Layout.fillWidth: true; visible: root.depthFormat; model: ["8-bit", "10-bit"]; currentIndex: studio.settings.bitDepth === 10 ? 1 : 0; enabled: !studio.busy; onActivated: studio.setValue("bitDepth", currentIndex === 1 ? 10 : 8) }
                    SubLabel { visible: root.depthFormat && studio.settings.bitDepth === 10; text: "10-bit 코덱 출력 · 현재 8-bit 렌더 프레임을 변환"; wrapMode: Text.Wrap; Layout.fillWidth: true }
                    CheckBox { text: "투명 배경 (알파 채널)"; visible: root.alphaFormat; checked: studio.settings.transparent; enabled: !studio.busy; onClicked: studio.setValue("transparent",checked) }
                    SubLabel { visible: root.alphaFormat; text: root.sequenceFormat ? "PNG RGB/RGBA · 무음 · 새 폴더 생성" : "ProRes 4444 · MOV · CPU 인코딩"; Layout.fillWidth: true; wrapMode: Text.Wrap }
                    SubLabel { text: "인코딩 장치"; visible: !root.alphaFormat }
                    ComboBox { Layout.fillWidth: true; visible: !root.alphaFormat; model: ["자동 (NVENC 우선)", "CPU", "NVIDIA NVENC", "Native NVENC (실험적)"]; currentIndex: ["auto","cpu","nvenc","direct"].indexOf(studio.settings.encoder); enabled: !studio.busy; onActivated: studio.setValue("encoder", ["auto","cpu","nvenc","direct"][currentIndex]) }
                    Label { visible: !root.alphaFormat && studio.settings.encoder==="direct"; Layout.fillWidth:true; wrapMode:Text.WordWrap; text:"Native: " + (studio.nativeEncoderAvailable() ? "SDK 포함" : "SDK 미포함 · FFmpeg NVENC로 전환") + " · H.264/HEVC/AV1 8-bit · 단색 배경, 이미지/제목 없음. 미지원 시 FFmpeg NVENC로 전환."; font.pixelSize: 11 }
                    RowLayout {
                        Layout.fillWidth: true
                        SettingText { settingKey: "clipStart"; label: "시작 (초)" }
                        SettingText { settingKey: "clipEnd"; label: "끝 (초, 빈칸 = 끝)" }
                    }
                    SubLabel { text: "영상은 재생하지 않아도 프레임별로 렌더링됩니다."; wrapMode: Text.Wrap; Layout.fillWidth: true }
                        }
                    }
                }
            }
        }
    }
    footer: ToolBar {
        background: Rectangle { color: root.theme.toolbar; border.color: root.theme.border }
        contentItem: RowLayout {
            spacing: 12
            Button { visible: studio.recoveryAvailable; enabled: !studio.busy; highlighted: true; text: "복구할 작업 있음"; onClicked: root.requestProject("", -1, true) }
            Button { visible: studio.recoveryAvailable; enabled: !studio.busy; text: "삭제"; onClicked: discardDialog.open() }
            Label { text: studio.projectDirty ? "변경됨" : "저장 상태"; color: studio.projectDirty ? root.accent : root.muted; font.pixelSize: 11 }
            Label {
                id: exportStatusLabel
                text: studio.status; elide: Text.ElideRight; Layout.fillWidth: true; Layout.leftMargin: 14; font.pixelSize: 12
                HoverHandler { id: exportStatusHover }
                ToolTip.visible: exportStatusHover.hovered && exportStatusLabel.truncated
                ToolTip.text: exportStatusLabel.text
                ToolTip.delay: 300
            }
            ProgressBar { Layout.preferredWidth: 180; visible: studio.busy; from: 0; to: 100; value: studio.progress; indeterminate: studio.decoding }
            Button { text: "취소"; visible: studio.busy; onClicked: studio.cancel() }
            SubLabel { text: studio.graphicsStatus; elide: Text.ElideRight; Layout.maximumWidth: 360; Layout.rightMargin: 14; visible: !studio.busy }
        }
    }
}
