import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
Item {
    id: editor
    property var controller
    property var theme
    onThemeChanged: if(chart) chart.requestPaint()
    property var styleNames
    property int selectedLayer: 0
    readonly property var layerList: controller ? controller.layers : []
    readonly property var selected: layerList[selectedLayer] || null
    readonly property real length: {
        let end=Math.max(1,controller ? controller.duration : 0)
        for(let l of layerList) { end=Math.max(end,l.start,l.end); for(let k of l.keys) end=Math.max(end,k.time) }
        return end
    }
    property real zoom: 1
    property real viewStart: 0
    readonly property real viewLength: length / zoom
    property real keyTime: -1
    property int beatSource: 0
    property var waveformData: []
    property bool showWaveform: true
    property bool dragging: false
    property real dragFrom: -1
    property real dragTarget: -1
    property int dragLayer: -1
    property int dragProperty: -1
    function refreshWaveform() {
        if (!controller || !chart) return
        waveformData=controller.waveform(viewStart,viewStart+viewLength,Math.max(1,Math.min(2048,Math.floor((chart.width-chart.plotLeft-6)/2))))
        chart.requestPaint()
    }
    Timer { id: waveRefresh; interval: 30; repeat: false; onTriggered: editor.refreshWaveform() }
    onWaveformDataChanged: if(chart) chart.requestPaint()
    onShowWaveformChanged: if(chart) chart.requestPaint()
    onViewLengthChanged: if(waveRefresh) waveRefresh.restart()

    property bool showBeats: true
    readonly property var beatMarkers: controller ? (beatSource===0 ? controller.onsetMarkers : controller.gridMarkers) : []
    onBeatMarkersChanged: if(chart) chart.requestPaint()
    onShowBeatsChanged: if(chart) chart.requestPaint()
    readonly property var trackKeys: selected && prop ? selected.keys.filter(k => k.property === prop.currentIndex).sort((a,b)=>a.time-b.time) : []
    readonly property var chosenKey: trackKeys.find(k=>Math.abs(k.time-keyTime)<0.000001) || null
    function selectKey(k) { keyTime=k.time; if(k.time<viewStart || k.time>viewStart+viewLength) viewStart=Math.max(0,Math.min(length-viewLength,k.time-viewLength/2)); if(controller.loaded) controller.seek(k.time); chart.requestPaint() }
    function goKey(direction) {
        let t=chosenKey ? chosenKey.time : controller.position
        let candidates=trackKeys.filter(k=>direction<0?k.time<t-0.000001:k.time>t+0.000001)
        if(candidates.length) selectKey(direction<0?candidates[candidates.length-1]:candidates[0])
    }
    onSelectedLayerChanged: { keyTime=-1; if(chart) chart.requestPaint() }
    onZoomChanged: { viewStart=Math.max(0,Math.min(length-viewLength,controller.position-viewLength/2)); chart.requestPaint() }
    onViewStartChanged: { if(chart) chart.requestPaint(); if(waveRefresh) waveRefresh.restart() }
    onLengthChanged: { viewStart=Math.max(0,Math.min(viewStart,length-viewLength)); if(chart) chart.requestPaint() }
    readonly property var propertyNames: ["투명도 (%)", "크기 (%)", "X (%)", "Y (%)", "회전 (°)", "감도 (%)", "반경 (%)", "글로우 (%)", "색상 Hue (°)", "모션 프리셋", "줌 ±", "흔들림 ±", "회전 속도 ±", "잔상 ±", "글리치 ±"]
    Connections {
        target: editor.controller
        function onLayersChanged() { editor.selectedLayer = Math.max(0, Math.min(editor.selectedLayer, editor.layerList.length-1)); if(!editor.chosenKey) editor.keyTime=-1; chart.requestPaint() }
        function onMediaChanged() { chart.requestPaint() }
        function onWaveformChanged() { waveRefresh.restart() }
    }
    ColumnLayout {
        anchors.fill: parent; anchors.margins: 6; spacing: 4
        RowLayout {
            Layout.fillWidth: true
            Button { text: "+ 레이어"; enabled: !controller.busy && layerList.length < 6; onClicked: { let i=controller.addLayer(); if(i>=0) editor.selectedLayer=i } }
            Button { text: "복제"; enabled: !!selected && !controller.busy && layerList.length < 6; onClicked: { let i=controller.duplicateLayer(selectedLayer); if(i>=0) editor.selectedLayer=i } }
            Button { text: "삭제"; enabled: layerList.length > 1 && !controller.busy; onClicked: { let i=controller.deleteLayer(selectedLayer); if(i>=0) editor.selectedLayer=i } }
            Button { text: "↑"; enabled: selectedLayer>0 && !controller.busy; onClicked: editor.selectedLayer=controller.moveLayer(selectedLayer,-1) }
            Button { text: "↓"; enabled: selectedLayer<layerList.length-1 && !controller.busy; onClicked: editor.selectedLayer=controller.moveLayer(selectedLayer,1) }
            Item { Layout.fillWidth: true }
            Button { text:"↶"; enabled: controller.canUndo && !controller.busy && !controller.playing; onClicked:controller.undoTimeline(); ToolTip.visible:hovered; ToolTip.text:"타임라인 실행 취소" }
            Button { text:"↷"; enabled: controller.canRedo && !controller.busy && !controller.playing; onClicked:controller.redoTimeline(); ToolTip.visible:hovered; ToolTip.text:"타임라인 다시 실행" }
            Label { text: layerList.length + "/6"; color: editor.theme.muted }
        }
        RowLayout {
            Layout.fillWidth: true; enabled: !!selected && !controller.busy
            CheckBox { text: "표시"; checked: !!selected && selected.enabled; onClicked: controller.setLayerMeta(selectedLayer,"enabled",checked) }
            TextField { Layout.fillWidth: true; text: selected ? selected.name : ""; placeholderText: "이름"; onEditingFinished: controller.setLayerMeta(selectedLayer,"name",text) }
            ComboBox { Layout.preferredWidth: 128; model: ["프로젝트 스타일"].concat(editor.styleNames || []); currentIndex: selected ? selected.style+1 : 0; onActivated: controller.setLayerMeta(selectedLayer,"style",currentIndex-1) }
            Label { text: "시작" }
            TextField { Layout.preferredWidth: 53; text: selected ? Number(selected.start).toFixed(2) : "0"; onEditingFinished: if(text.trim()!=="" && isFinite(Number(text))) controller.setLayerMeta(selectedLayer,"start",Number(text)) }
            Label { text: "종료" }
            TextField { Layout.preferredWidth: 57; text: selected ? Number(selected.end).toFixed(2) : "-1"; ToolTip.visible: hovered; ToolTip.text: "-1 = 곡 끝"; onEditingFinished: if(text.trim()!=="" && isFinite(Number(text))) controller.setLayerMeta(selectedLayer,"end",Number(text)) }
        }
        RowLayout {
            Layout.fillWidth: true
            Button { text: controller.beatInfo.ready ? "재분석" : "비트 분석"; enabled: controller.loaded && !controller.busy; onClicked: controller.analyzeBeatSync() }
            Label {
                Layout.fillWidth: true; elide: Text.ElideRight; color: editor.theme.muted
                text: !controller.beatInfo.ready ? "음원 분석 후 타임라인에 비트 표시" :
                    (controller.beatInfo.bpm>0 ? "≈ "+controller.beatInfo.bpm.toFixed(1)+" BPM · " : "BPM 미확정 · ")+controller.beatInfo.onsets+" onset"
                ToolTip.visible: beatHover.hovered
                ToolTip.text: "추정 BPM은 두 배/절반으로 해석될 수 있습니다. 신뢰도 지표: "+Math.round(controller.beatInfo.confidence*100)+"%"
                HoverHandler { id: beatHover }
            }
            CheckBox { text:"마커"; checked:editor.showBeats; onClicked:editor.showBeats=checked }
            Button { text: "자동 키 생성"; enabled: !!selected && controller.beatInfo.ready && controller.beatInfo.onsets>0 && !controller.busy && !controller.playing
                onClicked: { beatStart.text=String(controller.settings.clipStart); let end=controller.settings.clipEnd; beatEnd.text=String(end===""?controller.duration:Number(end)); beatDialog.open() } }
        }
        Dialog {
            id: beatDialog; modal: true; title: "비트 싱크 자동화"; standardButtons: Dialog.Ok | Dialog.Cancel
            x: Math.max(0,(parent.width-width)/2); y: Math.max(0,(parent.height-height)/2)
            ColumnLayout {
                spacing: 7
                Label { text: "선택 레이어 · "+(selected?selected.name:""); font.bold: true }
                Label { text: "마커 소스" }
                ComboBox { id: beatMode; Layout.fillWidth: true; model: ["온셋 (실제 타격음)", "BPM 그리드 (추정)"]; currentIndex: editor.beatSource
                    onActivated: editor.beatSource=currentIndex }
                Label { text: "효과 / 적용 간격" }
                RowLayout {
                    ComboBox { id: beatProfile; model:["크기 펄스","글로우 펄스","크기 + 글로우"]; currentIndex:2 }
                    ComboBox { id: beatEvery; model:["매 1개","매 2개","매 4개","매 8개","매 16개"] }
                }
                RowLayout { Label {text:"강도"} Slider {id:beatStrength; from:5;to:100;value:65;stepSize:5;Layout.fillWidth:true} Label{text:Math.round(beatStrength.value)+"%"} }
                RowLayout { Label{text:"시작 (초)"} TextField{id:beatStart;Layout.preferredWidth:80} Label{text:"종료"} TextField{id:beatEnd;Layout.preferredWidth:80} }
                Label { text:"기존 키가 있는 대상 트랙은 변경하지 않습니다."; color:editor.theme.muted; wrapMode:Text.WordWrap; Layout.preferredWidth:310 }
                Label { visible:beatMode.currentIndex===1 && controller.beatInfo.grid===0; text:"신뢰할 수 있는 BPM 그리드 없음"; color:"#ff9d72" }
            }
            onAccepted: {
                let s=Number(beatStart.text), e=Number(beatEnd.text)
                editor.beatSource=beatMode.currentIndex
                if(beatStart.text.trim()!==""&&beatEnd.text.trim()!==""&&isFinite(s)&&isFinite(e)) {
                    if(controller.generateBeatSync(selectedLayer,beatMode.currentIndex,beatProfile.currentIndex,Math.pow(2,beatEvery.currentIndex),beatStrength.value,s,e)) {
                        prop.currentIndex=beatProfile.currentIndex===1?7:1; editor.keyTime=-1
                    }
                }
            }
        }
        Canvas {
            id: chart
            Layout.fillWidth: true; Layout.fillHeight: true; Layout.minimumHeight: 126
            readonly property real plotLeft: 116
            readonly property real ruler: 23
            readonly property real waveH: editor.showWaveform?48:0
            readonly property real plotTop: ruler+waveH
            readonly property real trackH: Math.max(1,(height-plotTop)/Math.max(1,layerList.length))
            function tx(t) { return plotLeft + (t-editor.viewStart)/editor.viewLength*Math.max(1,width-plotLeft-6) }
            onWidthChanged: {requestPaint(); waveRefresh.restart()}
            onHeightChanged: requestPaint()
            Component.onCompleted: { requestPaint(); waveRefresh.restart() }
            onPaint: {
                let c=getContext("2d"); c.clearRect(0,0,width,height)
                c.fillStyle=editor.theme.graph; c.fillRect(0,0,width,height)
                c.font="10px sans-serif"; c.textAlign="left"
                c.fillStyle=editor.theme.toolbar; c.fillRect(0,0,width,ruler)
                c.fillStyle=editor.theme.muted; c.fillText("TIME",9,15)
                if(editor.showWaveform) {
                    c.fillStyle=editor.theme.raised; c.fillRect(0,ruler,width,waveH-1)
                    c.fillStyle=editor.theme.text; c.fillText("AUDIO",9,ruler+20)
                    let middle=ruler+waveH/2, amp=(waveH-8)/2
                    c.strokeStyle=editor.theme.grid; c.beginPath(); c.moveTo(plotLeft,middle); c.lineTo(width-6,middle); c.stroke()
                    c.strokeStyle=editor.theme.accent; c.lineWidth=1
                    let count=editor.waveformData.length/2
                    if(count) {
                        c.beginPath()
                        for(let i=0;i<count;i++) {
                            let x=plotLeft+(i+.5)/count*(width-plotLeft-6)
                            let low=editor.waveformData[2*i],high=editor.waveformData[2*i+1]
                            c.moveTo(x,middle-high*amp); c.lineTo(x,middle-low*amp)
                        }
                        c.stroke()
                    }
                }
                // Grid adapts to zoom; readable time labels remain above the waveform.
                let step=editor.viewLength/6
                let mag=Math.pow(10,Math.floor(Math.log10(Math.max(.001,step))))
                let interval=([1,2,5,10].find(v=>v*mag>=step)||10)*mag
                for(let tick=Math.ceil(editor.viewStart/interval)*interval;tick<=editor.viewStart+editor.viewLength+0.000001;tick+=interval) {
                    let x=tx(tick)
                    c.strokeStyle=editor.theme.grid; c.beginPath(); c.moveTo(x,ruler); c.lineTo(x,height); c.stroke()
                    c.fillStyle=editor.theme.muted; c.fillText(tick.toFixed(1)+"s",Math.min(x+2,width-31),13)
                }
                for(let i=0;i<layerList.length;i++) {
                    let l=layerList[i], y=plotTop+i*trackH, x=Math.max(plotLeft,tx(l.start)), end=Math.min(width-6,tx(l.end<0?editor.length:l.end))
                    if(i===editor.selectedLayer) { c.fillStyle=editor.theme.selection; c.fillRect(0,y,width,trackH-1) }
                    c.fillStyle=l.enabled?editor.theme.text:editor.theme.muted
                    c.fillText(String(l.name).slice(0,15),8,y+Math.min(trackH-2,15))
                    c.fillStyle=l.enabled?(i===editor.selectedLayer?editor.theme.clip:editor.theme.node):editor.theme.raised
                    if(end>=x) c.fillRect(x,y+3,Math.max(2,end-x),Math.max(1,trackH-6))
                    for(let k of l.keys) {
                        let isDrag=editor.dragging&&i===editor.dragLayer&&k.property===editor.dragProperty&&Math.abs(k.time-editor.dragFrom)<0.000001
                        let kx=tx(isDrag?editor.dragTarget:k.time), ky=y+trackH/2, r=Math.max(2,Math.min(4,trackH/3))
                        if(kx<plotLeft || kx>width-6) continue
                        c.fillStyle=isDrag?"#ff7e53":i===editor.selectedLayer && k.property===prop.currentIndex && Math.abs(k.time-editor.keyTime)<0.000001 ? "#ff7e53" : k.property===prop.currentIndex?editor.theme.key:editor.theme.text
                        c.beginPath(); c.moveTo(kx,ky-r); c.lineTo(kx+r,ky); c.lineTo(kx,ky+r); c.lineTo(kx-r,ky); c.closePath(); c.fill()
                    }
                }
                c.strokeStyle=editor.theme.border; c.beginPath(); c.moveTo(plotLeft,0); c.lineTo(plotLeft,height); c.stroke()
                if(editor.dragging) {
                    let x=tx(editor.dragTarget)
                    c.strokeStyle="#ff7e53"; c.beginPath(); c.moveTo(x,ruler); c.lineTo(x,height); c.stroke()
                    c.fillStyle="#ff7e53"; c.fillText(editor.dragTarget.toFixed(3)+"s",Math.min(x+5,width-56),ruler+12)
                }
                if(editor.showBeats) {
                    let last=-10
                    c.fillStyle=editor.beatSource===0?"#8de8c8":"#8db9ff"
                    for(let t of editor.beatMarkers) {
                        let x=tx(t)
                        if(x<plotLeft||x>width-6||x-last<3) continue
                        c.fillRect(x,ruler-5,1,5); last=x
                    }
                }
                let px=tx(controller.position)
                if(px<plotLeft || px>width-6) return
                c.strokeStyle="#ffb36a"; c.lineWidth=1; c.beginPath(); c.moveTo(px,0); c.lineTo(px,height); c.stroke()
            }
            MouseArea {
                anchors.fill: parent; enabled: !controller.busy
                property real pressX: 0
                property bool keyPressed: false
                function timeAt(x) { return Math.max(0,Math.min(controller.loaded?controller.duration:editor.length,editor.viewStart+(x-chart.plotLeft)/Math.max(1,chart.width-chart.plotLeft-6)*editor.viewLength)) }
                onPressed: function(m) {
                    pressX=m.x; keyPressed=false; editor.dragging=false; editor.dragFrom=-1
                    if(m.y>=chart.plotTop && layerList.length) editor.selectedLayer=Math.min(layerList.length-1,Math.floor((m.y-chart.plotTop)/chart.trackH))
                    if(m.x<chart.plotLeft || m.y<chart.plotTop || controller.playing) return
                    let t=timeAt(m.x),keys=editor.trackKeys.filter(k=>Math.abs(chart.tx(k.time)-m.x)<8)
                    keys.sort((a,b)=>Math.abs(a.time-t)-Math.abs(b.time-t))
                    if(keys.length) {
                        keyPressed=true; editor.dragFrom=keys[0].time; editor.dragTarget=editor.dragFrom
                        editor.dragLayer=editor.selectedLayer; editor.dragProperty=prop.currentIndex; editor.keyTime=keys[0].time
                        chart.requestPaint()
                    }
                }
                onPositionChanged: function(m) {
                    if(!pressed||!keyPressed||controller.playing) return
                    if(Math.abs(m.x-pressX)>4) editor.dragging=true
                    if(editor.dragging) {
                        let t=timeAt(m.x),fps=controller.settings.fps
                        if(editor.showBeats&&snapBeat.checked) {
                            let near=editor.beatMarkers.filter(k=>Math.abs(chart.tx(k)-m.x)<7).sort((a,b)=>Math.abs(a-t)-Math.abs(b-t))
                            if(near.length) t=near[0]
                        }
                        editor.dragTarget=Math.min(controller.loaded?controller.duration:86400,Math.round(t*fps)/fps)
                        chart.requestPaint()
                    }
                }
                onReleased: function(m) {
                    if(editor.dragging && keyPressed) {
                        let target=editor.dragTarget
                        if(controller.moveKeyframe(editor.dragLayer,editor.dragProperty,editor.dragFrom,target)) {
                            let keys=editor.trackKeys.slice().sort((a,b)=>Math.abs(a.time-target)-Math.abs(b.time-target))
                            if(keys.length) editor.selectKey(keys[0])
                        }
                    } else if(keyPressed) {
                        let k=editor.trackKeys.find(k=>Math.abs(k.time-editor.dragFrom)<0.000001)
                        if(k)editor.selectKey(k)
                    } else if(m.x>=chart.plotLeft && controller.loaded) {
                        let t=timeAt(m.x)
                        if(m.y<chart.plotTop && editor.showBeats && snapBeat.checked) {
                            let near=editor.beatMarkers.filter(k=>Math.abs(chart.tx(k)-m.x)<7).sort((a,b)=>Math.abs(a-t)-Math.abs(b-t))
                            if(near.length)t=near[0]
                        }
                        editor.keyTime=-1; controller.seek(t)
                    }
                    editor.dragging=false; keyPressed=false; chart.requestPaint()
                }
                onCanceled: { editor.dragging=false; keyPressed=false; chart.requestPaint() }
            }
        }
        RowLayout {
            Layout.fillWidth: true
            Label { text: "확대" }
            ComboBox { model: ["1×","2×","4×","8×","16×","32×"]; onActivated: editor.zoom=Math.pow(2,currentIndex); Layout.preferredWidth: 65 }
            Slider { Layout.fillWidth: true; from: 0; to: Math.max(0.001,editor.length-editor.viewLength); value: editor.viewStart; enabled: editor.zoom>1; onMoved: editor.viewStart=value }
            Label { text: editor.viewStart.toFixed(1)+"–"+(editor.viewStart+editor.viewLength).toFixed(1)+"s"; color: editor.theme.muted }
            CheckBox { id:snapBeat; text:"Snap"; checked:true; ToolTip.visible:hovered; ToolTip.text:"비트 마커 및 프레임에 스냅" }
            CheckBox {text:"파형"; checked:editor.showWaveform; onClicked:editor.showWaveform=checked}
            Button { text: "◀◆"; enabled: !!selected && !controller.busy && !controller.playing; onClicked: editor.goKey(-1) }
            Button { text: "◆▶"; enabled: !!selected && !controller.busy && !controller.playing; onClicked: editor.goKey(1) }
        }
        RowLayout {
            Layout.fillWidth: true; enabled: !!selected && !controller.busy && !controller.playing
            ComboBox { id: prop; Layout.preferredWidth: 120; model: editor.propertyNames; onCurrentIndexChanged: { editor.keyTime=-1; if(chart) chart.requestPaint() } }
            TextField {
                id: val; Layout.preferredWidth: 60; visible: prop.currentIndex!==9
                text: chosenKey ? Number(chosenKey.value).toFixed(2) : selected ? Number(controller.layerValue(selectedLayer,prop.currentIndex,controller.position)).toFixed(2) : ""
                selectByMouse: true
                ToolTip.visible: hovered
                ToolTip.text: { let r=controller.propertyBounds(prop.currentIndex); return r.min+" ~ "+r.max }
            }
            ComboBox { id: motion; visible: prop.currentIndex===9; Layout.preferredWidth: 80; model: ["상속","Off","Drift","Orbit","Impact","Glitch"]; currentIndex: prop.currentIndex===9 && selected ? Math.round(chosenKey?chosenKey.value:controller.layerValue(selectedLayer,9,controller.position))+1 : 0 }
            Button { text: "기본값"; onClicked: { let v=prop.currentIndex===9?motion.currentIndex-1:Number(val.text); if((prop.currentIndex===9||val.text.trim()!=="")&&isFinite(v)) controller.setLayerValue(selectedLayer,prop.currentIndex,v) } }
            ComboBox { id: interp; Layout.preferredWidth: 90; model: ["Hold","Linear","Smooth","Ease In","Ease Out"]; currentIndex: chosenKey?chosenKey.interpolation:1; enabled: prop.currentIndex!==9 }
            Button { text: "◆ 적용"; enabled: controller.loaded || !!chosenKey; onClicked: {
                let v=prop.currentIndex===9?motion.currentIndex-1:Number(val.text), t=chosenKey?chosenKey.time:controller.position
                if((prop.currentIndex===9||val.text.trim()!=="") && isFinite(v) && controller.addKeyframe(selectedLayer,prop.currentIndex,t,v,prop.currentIndex===9?0:interp.currentIndex)) {
                    let snap=chosenKey?chosenKey.time:Math.min(Math.round(t*controller.settings.fps)/controller.settings.fps,controller.loaded?controller.duration:86400)
                    let keys=editor.trackKeys.slice().sort((a,b)=>Math.abs(a.time-snap)-Math.abs(b.time-snap)); if(keys.length) editor.selectKey(keys[0])
                }
            } }
            Button { text: "삭제"; enabled: !!chosenKey; onClicked: { if(controller.deleteKeyframe(selectedLayer,prop.currentIndex,chosenKey.time)) editor.keyTime=-1 } }
        }
        RowLayout {
            Layout.fillWidth: true; enabled: !!selected && !controller.busy && !controller.playing
            Label { text: chosenKey?"선택 ◆ "+chosenKey.time.toFixed(3)+"s":"재생 위치 "+controller.position.toFixed(3)+"s"; color: editor.theme.muted }
            TextField { id: targetTime; Layout.preferredWidth: 72; enabled: !!chosenKey; text: chosenKey?chosenKey.time.toFixed(3):""; placeholderText: "초" }
            Button { text: "이동"; enabled: !!chosenKey; onClicked: {
                let t=Number(targetTime.text)
                if(targetTime.text.trim()!=="" && isFinite(t) && controller.moveKeyframe(selectedLayer,prop.currentIndex,chosenKey.time,t)) {
                    let snap=Math.min(Math.round(t*controller.settings.fps)/controller.settings.fps,controller.loaded?controller.duration:86400)
                    let keys=editor.trackKeys.slice().sort((a,b)=>Math.abs(a.time-snap)-Math.abs(b.time-snap)); if(keys.length) editor.selectKey(keys[0])
                }
            } }
            Button { text: "새 키"; enabled: !!chosenKey; onClicked: editor.keyTime=-1; ToolTip.visible:hovered; ToolTip.text:"선택 해제 후 현재 위치에 추가" }
            Item { Layout.fillWidth: true }
            Button { text: "트랙 초기화"; enabled: trackKeys.length>0; onClicked: clearConfirm.open() }
            Dialog { id: clearConfirm; title: "키프레임 초기화"; standardButtons: Dialog.Ok | Dialog.Cancel; modal:true; Label { text:"선택 속성의 모든 키프레임을 삭제합니다." } onAccepted: { controller.clearKeyframes(selectedLayer,prop.currentIndex); editor.keyTime=-1 } }
        }
    }
}
