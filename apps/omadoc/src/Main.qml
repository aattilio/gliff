import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: window
    width: 1120
    height: 820
    minimumWidth: 700
    minimumHeight: 480
    visible: true
    title: backend.hasDocument ? qsTr("%1 — Omadoc").arg(backend.fileName) : qsTr("Omadoc")
    color: theme.background

    Material.theme: theme.light ? Material.Light : Material.Dark
    Material.accent: theme.accent
    Material.roundedScale: theme.radius

    readonly property real fitScale: Math.min(1.25, Math.max(0.25, (pages.width - 64) / Math.max(1, backend.pageWidth(backend.currentPage))))
    property real zoom: 1
    readonly property real viewScale: fitScale * zoom

    function openPicker() {
        backend.openPicker()
    }

    function savePicker() {
        if (!backend.hasDocument || !backend.canSaveForms)
            return
        backend.savePicker()
    }

    function findInDocument() {
        if (backend.search(searchField.text))
            pages.positionViewAtIndex(backend.currentPage, ListView.Beginning)
    }

    header: ToolBar {
        Material.background: theme.darkBackground
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 12
            anchors.rightMargin: 12
            spacing: 8

            ToolButton { text: qsTr("Open"); onClicked: window.openPicker() }
            ToolButton {
                text: backend.dirty ? qsTr("Save copy…") : qsTr("Save copy")
                enabled: backend.canSaveForms
                onClicked: window.savePicker()
            }
            Rectangle { Layout.fillHeight: true; Layout.preferredWidth: 1; color: theme.foreground; opacity: 0.25 }

            ToolButton { text: "−"; enabled: backend.hasDocument; onClicked: window.zoom = Math.max(0.5, window.zoom - 0.1) }
            Label { text: Math.round(window.zoom * 100) + "%"; Layout.minimumWidth: 48; horizontalAlignment: Text.AlignHCenter }
            ToolButton { text: "+"; enabled: backend.hasDocument; onClicked: window.zoom = Math.min(2.5, window.zoom + 0.1) }

            TextField {
                id: searchField
                Layout.fillWidth: true
                Layout.maximumWidth: 280
                placeholderText: qsTr("Find in document")
                enabled: backend.hasDocument
                onAccepted: window.findInDocument()
            }
            ToolButton { text: qsTr("Find"); enabled: backend.hasDocument; onClicked: window.findInDocument() }

            Item { Layout.fillWidth: true }
            Label {
                visible: backend.hasDocument
                text: qsTr("Page %1 of %2").arg(backend.currentPage + 1).arg(backend.pageCount)
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: backend.notice ? 38 : 0
            visible: backend.notice.length > 0
            color: theme.lighterBackground
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 14
                anchors.rightMargin: 8
                Label { Layout.fillWidth: true; text: backend.notice; elide: Text.ElideRight }
                ToolButton { text: "×"; onClicked: backend.clearNotice() }
            }
        }

        Item {
            id: emptyState
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: !backend.hasDocument
            Column {
                anchors.centerIn: parent
                spacing: 12
                Label { anchors.horizontalCenter: parent.horizontalCenter; text: qsTr("Open a PDF to get started"); font.pixelSize: 22 * theme.textScale }
                Button { anchors.horizontalCenter: parent.horizontalCenter; text: qsTr("Open PDF"); onClicked: window.openPicker() }
                Label { anchors.horizontalCenter: parent.horizontalCenter; text: qsTr("Fill interactive forms, then save a copy."); opacity: 0.7 }
            }
        }

        ListView {
            id: pages
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: backend.hasDocument
            model: backend.pageCount
            spacing: 16
            clip: true
            currentIndex: backend.currentPage
            onCurrentIndexChanged: if (currentIndex >= 0) backend.setCurrentPage(currentIndex)
            onContentYChanged: {
                const index = indexAt(width / 2, contentY + height / 2)
                if (index >= 0)
                    backend.setCurrentPage(index)
            }

            delegate: Item {
                required property int index
                width: pages.width
                height: page.height + 24

                PageView {
                    id: page
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: 12
                    pageIndex: index
                    displayScale: window.viewScale
                }
            }
        }
    }

    Shortcut { sequence: StandardKey.Open; onActivated: window.openPicker() }
    Shortcut { sequence: "Ctrl+Shift+S"; onActivated: window.savePicker() }
    Shortcut { sequence: "Ctrl+F"; onActivated: searchField.forceActiveFocus() }
    Shortcut { sequence: "Ctrl++"; onActivated: window.zoom = Math.min(2.5, window.zoom + 0.1) }
    Shortcut { sequence: "Ctrl+-"; onActivated: window.zoom = Math.max(0.5, window.zoom - 0.1) }
    Shortcut { sequence: "PageDown"; onActivated: pages.positionViewAtIndex(Math.min(backend.pageCount - 1, backend.currentPage + 1), ListView.Beginning) }
    Shortcut { sequence: "PageUp"; onActivated: pages.positionViewAtIndex(Math.max(0, backend.currentPage - 1), ListView.Beginning) }
}
