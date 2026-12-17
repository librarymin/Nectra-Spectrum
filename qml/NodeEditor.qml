import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
Item {
    id: editor
    property var controller
    property var theme
    onThemeChanged: if(wires) wires.requestPaint()
    property int pendingSource: -1
    readonly property var colors: ["#75baf8","#e7b06b","#83d4af","#db9fe6","#94a4f7","#fc7e99"]
    Connections { target: controller; function onNodesChanged() { wires.requestPaint() } }
    ColumnLayout {
        anchors.fill: parent; anchors.margins: 6; spacing: 4
        RowLayout {
            Layout.fillWidth: true
            Label { Layout.fillWidth: true; text: editor.pendingSource>=0 ? "연결할 효과 입력 포트를 선택하세요." : "노드 드래그 · 출력 → 입력 연결 · 입력만 클릭하면 해제"; elide: Text.ElideRight; color: editor.theme.muted; font.pixelSize: 12 }
            Button { text: "취소"; enabled: editor.pendingSource>=0; onClicked: editor.pendingSource=-1 }
            Button { text: "배치 초기화"; enabled: !controller.busy; onClicked: { editor.pendingSource=-1; controller.resetNodeLayout() } }
        }
        Rectangle {
            id: graph
            Layout.fillWidth: true; Layout.fillHeight: true; color: editor.theme.graph; radius: 4; clip: true
            Canvas {
                id: wires; anchors.fill: parent
                onWidthChanged: requestPaint(); onHeightChanged: requestPaint()
                onPaint: {
                    let c=getContext("2d"); c.clearRect(0,0,width,height)
                    c.strokeStyle=editor.theme.grid; c.lineWidth=1
                    for(let x=0;x<width;x+=24) { c.beginPath(); c.moveTo(x,0); c.lineTo(x,height); c.stroke() }
                    for(let y=0;y<height;y+=24) { c.beginPath(); c.moveTo(0,y); c.lineTo(width,y); c.stroke() }
                    for(let i=6;i<controller.nodes.length;i++) {
                        let source=controller.nodes[i].source, a=source>=0?nodes.itemAt(source):null, b=nodes.itemAt(i)
                        if(source<0 || !a || !b) continue
                        let x1=a.x+a.width-1,y1=a.y+a.height/2,x2=b.x+1,y2=b.y+b.height/2, d=Math.max(28,Math.abs(x2-x1)*.4)
                        c.strokeStyle=editor.colors[source]; c.lineWidth=2
                        c.beginPath(); c.moveTo(x1,y1); c.bezierCurveTo(x1+d,y1,x2-d,y2,x2,y2); c.stroke()
                    }
                }
            }
            Repeater {
                id: nodes
                model: controller ? controller.nodes : []
                onItemAdded: wires.requestPaint()
                onItemRemoved: wires.requestPaint()
                delegate: Rectangle {
                    id: node
                    required property int index
                    required property var modelData
                    width: Math.min(126,graph.width*.35); height: Math.min(29,Math.max(19,(graph.height-5)/8))
                    x: modelData.x*Math.max(0,graph.width-width); y: modelData.y*Math.max(0,graph.height-height)
                    color: modelData.sourceNode ? editor.theme.selection : editor.theme.node
                    border.color: modelData.sourceNode ? editor.colors[index] : editor.theme.border
                    radius: 4
                    onXChanged: wires.requestPaint()
                    onYChanged: wires.requestPaint()
                    MouseArea {
                        anchors.fill: parent; enabled: !controller.busy
                        drag.target: node; drag.minimumX: 0; drag.maximumX: Math.max(0,graph.width-node.width); drag.minimumY: 0; drag.maximumY: Math.max(0,graph.height-node.height)
                        onReleased: {
                            let nx=node.x/Math.max(1,graph.width-node.width), ny=node.y/Math.max(1,graph.height-node.height)
                            if(Math.abs(nx-modelData.x)+Math.abs(ny-modelData.y)>.001) controller.moveNode(index,nx,ny)
                        }
                    }
                    Label { anchors.centerIn: parent; width: parent.width-24; horizontalAlignment: Text.AlignHCenter; elide: Text.ElideRight; font.pixelSize: 11; text: modelData.label; color: editor.theme.text }
                    Rectangle {
                        width: 13; height: 13; radius: 7; y: (parent.height-height)/2
                        x: modelData.sourceNode ? parent.width-width/2-1 : -width/2+1
                        color: modelData.sourceNode ? editor.colors[index] : (modelData.source>=0 ? editor.colors[modelData.source] : editor.theme.muted)
                        border.width: modelData.sourceNode && editor.pendingSource===index ? 3 : 1
                        border.color: editor.theme.text
                        MouseArea {
                            anchors.fill: parent; enabled: !controller.busy
                            onClicked: {
                                if(modelData.sourceNode) editor.pendingSource=editor.pendingSource===index?-1:index
                                else if(editor.pendingSource>=0) {controller.connectNode(editor.pendingSource,index-6); editor.pendingSource=-1}
                                else controller.disconnectNode(index-6)
                                wires.requestPaint()
                            }
                        }
                    }
                }
            }
        }
    }
}
