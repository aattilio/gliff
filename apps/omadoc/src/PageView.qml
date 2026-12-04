import QtQuick
import QtQuick.Controls

Item {
    id: page
    property int pageIndex: 0
    property real displayScale: 1
    property int renderWidth: 0

    width: Math.max(1, Math.round(backend.pageWidth(pageIndex) * displayScale))
    height: Math.max(1, Math.round(backend.pageHeight(pageIndex) * displayScale))

    function updateRenderWidth() {
        renderWidth = Math.ceil(width * Screen.devicePixelRatio / 64) * 64
    }

    onWidthChanged: renderTimer.restart()
    Component.onCompleted: updateRenderWidth()
    Timer { id: renderTimer; interval: 120; onTriggered: page.updateRenderWidth() }

    Rectangle {
        anchors.fill: parent
        anchors.margins: -2
        color: "#60000000"
        radius: 2
    }
    Rectangle { anchors.fill: parent; color: "white" }

    Image {
        id: shown
        anchors.fill: parent
        cache: true
        smooth: true
    }

    Image {
        id: loader
        visible: false
        asynchronous: true
        cache: true
        source: page.renderWidth > 0
            ? "image://pages/" + backend.generation + "/" + page.pageIndex + "/" + page.renderWidth
            : ""
        onStatusChanged: if (status === Image.Ready) shown.source = source
    }

    Connections {
        target: backend
        function onDocumentChanged() { shown.source = "" }
    }

    Repeater {
        model: {
            return backend.generation >= 0 ? backend.formFieldsForPage(page.pageIndex) : [];
        }
        delegate: Item {
            id: fieldRoot
            required property var modelData
            x: modelData.x * page.width
            y: (1 - modelData.y - modelData.height) * page.height
            width: Math.max(1, modelData.width * page.width)
            height: Math.max(1, modelData.height * page.height)
            property var liveValue: {
                return backend.formsRevision >= 0 ? backend.formFieldValue(modelData.id) : undefined;
            }

            TextField {
                anchors.fill: parent
                visible: fieldRoot.modelData.type === "text"
                text: fieldRoot.modelData.value
                readOnly: fieldRoot.modelData.readOnly
                font.pixelSize: Math.max(8, Math.min(16, height * 0.62))
                leftPadding: 2
                rightPadding: 2
                topPadding: 0
                bottomPadding: 0
                selectByMouse: true
                background: Rectangle {
                    color: "white"
                    border.color: parent.activeFocus ? "#d8a900" : "#66888888"
                    border.width: 1
                }
                onEditingFinished: backend.setFormText(fieldRoot.modelData.id, text)
            }

            ComboBox {
                anchors.fill: parent
                visible: fieldRoot.modelData.type === "choice"
                model: fieldRoot.modelData.choices
                editable: Boolean(fieldRoot.modelData.editable)
                currentIndex: editable ? -1 : Number(fieldRoot.liveValue)
                editText: editable ? String(fieldRoot.liveValue) : ""
                enabled: !fieldRoot.modelData.readOnly
                font.pixelSize: Math.max(8, Math.min(14, height * 0.6))
                onActivated: backend.setFormChoice(fieldRoot.modelData.id, index)
                onAccepted: backend.setFormChoiceText(fieldRoot.modelData.id, editText)
            }

            CheckBox {
                anchors.centerIn: parent
                width: Math.min(parent.width, parent.height)
                height: width
                visible: fieldRoot.modelData.type === "button"
                checked: Boolean(fieldRoot.liveValue)
                enabled: !fieldRoot.modelData.readOnly
                onClicked: backend.setFormButton(fieldRoot.modelData.id, checked)
            }

            RadioButton {
                anchors.centerIn: parent
                width: Math.min(parent.width, parent.height)
                height: width
                visible: fieldRoot.modelData.type === "radio"
                checked: Boolean(fieldRoot.liveValue)
                enabled: !fieldRoot.modelData.readOnly
                onClicked: backend.setFormButton(fieldRoot.modelData.id, true)
            }

            Button {
                anchors.fill: parent
                visible: fieldRoot.modelData.type === "push"
                text: fieldRoot.modelData.caption
                enabled: false
                font.pixelSize: Math.max(8, Math.min(14, height * 0.6))
            }

            Rectangle {
                anchors.fill: parent
                visible: fieldRoot.modelData.type === "signature"
                color: "#10d8a900"
                border.color: "#66d8a900"
                border.width: 1
            }
        }
    }
}
