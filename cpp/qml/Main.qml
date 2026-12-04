import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Window

ApplicationWindow {
    id: root
    width: 1680
    height: 1020
    minimumWidth: 1180
    minimumHeight: 760
    property bool _geomReady: false
    onWidthChanged: if (_geomReady) saveGeomTimer.restart()
    onHeightChanged: if (_geomReady) saveGeomTimer.restart()
    onXChanged: if (_geomReady) saveGeomTimer.restart()
    onYChanged: if (_geomReady) saveGeomTimer.restart()
    Component.onCompleted: {
        if (controller.windowWidth > 0) root.width = controller.windowWidth
        if (controller.windowHeight > 0) root.height = controller.windowHeight
        root.x = controller.windowX
        root.y = controller.windowY
        if (controller.windowMaximized) showMaximized()
        _geomReady = true
    }

    Timer {
        id: saveGeomTimer
        interval: 400; repeat: false
        onTriggered: controller.saveWindowGeometry(root.x, root.y, root.width, root.height, root.windowMaximized)
    }
    onVisibilityChanged: if (_geomReady) saveGeomTimer.restart()
    visible: true
    // The app draws its own title / close bar so every surface follows the
    // same palette, typography and button language as the rest of the UI.
    flags: Qt.Window | Qt.FramelessWindowHint
    color: cBg0
    title: (controller.fileName.length ? controller.fileName : "Untitled.chl") + " — CHMax Studio"

    // ── Theme tokens ───────────────────────────────────────────────
    property bool darkMode: controller.dark
    property real ui: controller.uiScale
    function s(v) { return Math.max(1, Math.round(v * ui)) }

    readonly property color cBg0: darkMode ? "#0b1018" : "#eef3f9"
    readonly property color cBg1: darkMode ? "#121a26" : "#f7fbff"
    readonly property color cPanel: darkMode ? "#151f2d" : "#ffffff"
    readonly property color cPanelAlt: darkMode ? "#1a2636" : "#f4f8fc"
    readonly property color cGlass: darkMode ? "#22ffffff" : "#18ffffff"
    readonly property color cBorder: darkMode ? "#263449" : "#d8e2ee"
    readonly property color cBorderSoft: darkMode ? "#1d293b" : "#e6edf5"
    readonly property color cText: darkMode ? "#eef4ff" : "#182230"
    readonly property color cMuted: darkMode ? "#94a7bf" : "#607386"
    readonly property color cAccent: darkMode ? "#5cc8ff" : "#0a84ff"
    readonly property color cAccent2: darkMode ? "#7c5cff" : "#5e5ce6"
    readonly property color cGood: darkMode ? "#34d399" : "#16a34a"
    readonly property color cWarn: darkMode ? "#fbbf24" : "#d97706"
    readonly property color cDanger: darkMode ? "#fb7185" : "#e11d48"
    readonly property color cSelected: darkMode ? "#264766" : "#dceeff"
    readonly property color cHover: darkMode ? "#1d2d40" : "#edf5ff"
    readonly property color cShadow: darkMode ? "#40000000" : "#18000000"

    property int editRow: -1
    property var editObj: ({})
    property var colWidths: ({})
    property var colLabels: controller.columnLabels()
    property int dataRev: 0
    property bool windowMaximized: visibility === Window.Maximized
    readonly property real tableAvailableWidth: tableView.width > 0 ? tableView.width : Math.max(s(640), root.width - s(340))
    readonly property real tableContentWidth: root.colsTotalWidth(root.colLabels, root.tableAvailableWidth)

    function toggleMaximize() {
        if (windowMaximized) showNormal()
        else showMaximized()
    }

    // ── Column sizing ──────────────────────────────────────────────
    // Shared by the header and every row so resizing keeps them aligned.
    // Explicit widths are stored per editor mode, so Channels, Transponders
    // and Favourites each remember their own table layout.
    function colKey(index) { return String(controller.mode) + ":" + index }

    function columnWeight(label) {
        var l = String(label).toLowerCase()
        if (l.indexOf("name") !== -1) return 2.8
        if (l.indexOf("provider") !== -1) return 1.8
        if (l.indexOf("sat") !== -1) return 1.4
        if (l.indexOf("freq") !== -1) return 1.0
        if (l.indexOf("pol") !== -1) return 0.5
        if (l.indexOf("sr") !== -1 || l.indexOf("symbol") !== -1) return 0.8
        if (l.indexOf("type") !== -1) return 0.7
        if (l.indexOf("cas") !== -1) return 0.8
        if (l.indexOf("nid") !== -1 || l.indexOf("tid") !== -1) return 0.8
        if (l.indexOf("sid") !== -1 || l.indexOf("pmt") !== -1) return 0.8
        if (l.indexOf("index") !== -1) return 0.6
        if (l.indexOf("t2-mi") !== -1) return 1.5
        if (l.indexOf("multistream") !== -1) return 1.3
        return 1.0
    }

    function autoColumnSpace(labels, available) {
        var explicit = 0
        var weight = 0
        for (var i = 0; i < labels.length; i++) {
            var w = colWidths[colKey(i)]
            if (w !== undefined && isFinite(w) && w > 0) explicit += w
            else weight += columnWeight(labels[i])
        }
        return {space: Math.max(0, available - explicit), weight: weight}
    }

    function colW(index, labels, available) {
        labels = labels || colLabels || []
        if (!(available > 0) || !isFinite(available)) available = 1200
        var w = colWidths[colKey(index)]
        if (w !== undefined && isFinite(w) && w >= s(48)) return w
        var info = autoColumnSpace(labels, available)
        if (info.weight <= 0)
            return Math.max(s(64), available / Math.max(1, labels.length))
        return Math.max(s(64), info.space * columnWeight(labels[index]) / info.weight)
    }

    function colsTotalWidth(labels, available) {
        labels = labels || colLabels || []
        if (!(available > 0) || !isFinite(available)) available = 1200
        var sum = 0
        for (var i = 0; i < labels.length; i++) sum += colW(i, labels, available)
        return Math.max(available, sum)
    }

    function cell(row, col) {
        var v = controller.cellText(row, col)
        return v === undefined || v === null ? "" : String(v)
    }

    function setColW(index, w) {
        var cw = Object.assign({}, colWidths)
        cw[colKey(index)] = Math.max(s(48), w)
        colWidths = cw
    }

    function clearColW(index) {
        var cw = Object.assign({}, colWidths)
        delete cw[colKey(index)]
        colWidths = cw
    }

    // Preferred field order for the generic editor.  Fields not listed keep
    // their original object order after the known ones.  Internal type markers
    // are hidden (implied by the editor mode); everything else stays editable.
    function orderedEditKeys(obj) {
        var keys = Object.keys(obj || {})
        var skip = { "Type": true, "type": true }
        var order = [
            "Name", "Provider",
            "Freq", "SR", "FEC", "Pol",
            "SatIndex", "TPIndex",
            "plsNumber", "msTp", "msIsid", "tsnTp", "tsnId",
            "SID", "PmtPID", "PcrPID", "VideoPID", "TTXPID",
            "TVType", "VideoType", "CA", "Lock", "Skip", "Hide",
            "t2miPg", "t2miPlpId", "t2miPayloadPid",
            "Angle", "Band", "Index"
        ]
        var out = []
        for (var i = 0; i < order.length; i++) {
            if (keys.indexOf(order[i]) !== -1 && !skip[order[i]]) out.push(order[i])
        }
        for (var j = 0; j < keys.length; j++) {
            var k = keys[j]
            if (!skip[k] && out.indexOf(k) === -1) out.push(k)
        }
        return out
    }

    function openEdit() {
        var row = firstSelectedRow()
        if (row < 0) return
        editRow = row
        editObj = controller.objectForEdit(row)
        editDialog.open()
    }

    function firstSelectedRow() {
        for (var i = 0; i < tableView.count; i++) if (controller.isRowSelected(i)) return i
        return -1
    }

    function applyEdit() {
        controller.applyObjectEdit(editRow, editObj)
        editDialog.close()
    }

    function t2miSummary(tpIndex) {
        var map = controller.t2miSummaryMap()
        return map[String(tpIndex)] || null
    }

    function selectedTpIndex() {
        var row = firstSelectedRow()
        if (row < 0) return -1
        var obj = controller.objectForEdit(row)
        var raw = controller.mode === 1 ? obj["Index"] : obj["TPIndex"]
        var index = parseInt(raw)
        return isNaN(index) ? -1 : index
    }

    function openMultistream() {
        var index = selectedTpIndex()
        if (index < 0) return
        var tp = controller.transponderDetails(index)
        msDialog.tpIndex = index
        msDialog.pls = String(tp["plsNumber"] ?? 262142)
        msDialog.msTp = String(tp["msTp"] ?? 0)
        msDialog.msIsid = String(tp["msIsid"] ?? 0)
        msDialog.tsnTp = String(tp["tsnTp"] ?? 0)
        msDialog.tsnId = String(tp["tsnId"] ?? 0)
        msDialog.open()
    }

    function openT2mi() {
        var row = firstSelectedRow()
        if (row < 0) return
        var index = selectedTpIndex()
        if (index < 0) return
        var obj = controller.objectForEdit(row)
        t2miDialog.tpIndex = index
        if (controller.mode === 0) {
            t2miDialog.fromChannel = true
            t2miDialog.pg = String(obj["t2miPg"] ?? 0)
            t2miDialog.plp = String(obj["t2miPlpId"] ?? 0)
            t2miDialog.pid = String(obj["t2miPayloadPid"] ?? 0)
            t2miDialog.applyAll = false
        } else {
            var summary = t2miSummary(index)
            t2miDialog.fromChannel = false
            t2miDialog.pg = String(summary ? summary.pg : 0)
            t2miDialog.plp = String(summary ? summary.plp : 0)
            t2miDialog.pid = String(summary ? summary.pid : 0)
            t2miDialog.applyAll = true
        }
        t2miDialog.enable = !(parseInt(t2miDialog.pg) === 0 && parseInt(t2miDialog.plp) === 0)
        t2miDialog.open()
    }

    // ── Background ─────────────────────────────────────────────────
    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0.0; color: darkMode ? "#0a0f17" : "#eaf2fb" }
            GradientStop { position: 0.45; color: darkMode ? "#0e1621" : "#f3f8fd" }
            GradientStop { position: 1.0; color: darkMode ? "#111b29" : "#e8f0f8" }
        }
    }
    // Ambient accent blobs
    Rectangle {
        width: parent.width * 0.35; height: width; radius: width/2
        x: parent.width * 0.55; y: -height * 0.35
        color: darkMode ? "#1a5cc8ff" : "#140a84ff"
        opacity: 0.8
        Behavior on opacity { NumberAnimation { duration: 600 } }
    }
    Rectangle {
        width: parent.width * 0.25; height: width; radius: width/2
        x: -width * 0.2; y: parent.height * 0.55
        color: darkMode ? "#147c5cff" : "#105e5ce6"
    }

    // ── File dialogs / menus / edit dialogs ────────────────────────
    function openWithSystemDialog() {
        var p = controller.openFileDialog()
        if (p && p.length > 0) controller.openFile(p)
    }
    function saveAsWithSystemDialog() {
        var p = controller.saveFileDialog()
        if (p && p.length > 0) controller.saveFile(p)
    }
    function exportWithSystemDialog() {
        var p = controller.exportFileDialog()
        if (p && p.length > 0) controller.exportCsv(p)
    }
    // Fallback invisible placeholders for shortcut refs
    Item { id: openDialog; function open() { root.openWithSystemDialog() } }
    Item { id: saveAsDialog; function open() { root.saveAsWithSystemDialog() } }
    Item { id: exportDialog; function open() { root.exportWithSystemDialog() } }

    Menu {
        id: addMenu
        MenuItem { text: "📡  Add Satellite"; onTriggered: satDialog.openNew() }
        MenuItem { text: "📶  Add Transponder"; onTriggered: tpDialog.openNew() }
        MenuItem { text: "📺  Add Channel"; onTriggered: chDialog.openNew() }
        MenuItem { text: "⭐  Add Favourite"; onTriggered: controller.addFavorite() }
    }

    Menu {
        id: rowMenu
        MenuItem { text: "Edit"; onTriggered: root.openEdit() }
        MenuItem { text: "Duplicate"; onTriggered: controller.duplicateSelection() }
        MenuItem { text: "Delete"; onTriggered: controller.deleteSelection() }
        MenuSeparator {}
        MenuItem { text: "Multistream…"; enabled: controller.mode !== 2; onTriggered: root.openMultistream() }
        MenuItem { text: "T2-MI…"; enabled: controller.mode !== 2; onTriggered: root.openT2mi() }
        MenuSeparator {}
        MenuItem { text: "Move Up"; onTriggered: controller.moveSelection(-1) }
        MenuItem { text: "Move Down"; onTriggered: controller.moveSelection(1) }
    }

    Menu {
        id: paramsMenu
        MenuItem { text: "Multistream Parameters…"; enabled: controller.mode !== 2; onTriggered: root.openMultistream() }
        MenuItem { text: "T2-MI Parameters…"; enabled: controller.mode !== 2; onTriggered: root.openT2mi() }
    }

    Menu {
        id: satMenu
        MenuItem { text: "Move satellite up"; enabled: categoryList.canMoveSatellite(); onTriggered: controller.moveSatellite(categoryList.selectedSatelliteIndex(), -1) }
        MenuItem { text: "Move satellite down"; enabled: categoryList.canMoveSatellite(); onTriggered: controller.moveSatellite(categoryList.selectedSatelliteIndex(), 1) }
        MenuSeparator {}
        MenuItem { text: "Sort satellites alphabetically"; onTriggered: controller.sortSatellites("name") }
        MenuItem { text: "Sort satellites by orbital position"; onTriggered: controller.sortSatellites("position") }
    }

    Menu {
        id: fileMenu
        MenuItem { text: "Open…"; onTriggered: root.openWithSystemDialog() }
        MenuItem { text: "Save"; onTriggered: controller.filePath ? controller.saveFile("") : saveAsDialog.open() }
        MenuItem { text: "Save As…"; onTriggered: root.saveAsWithSystemDialog() }
        MenuSeparator {}
        MenuItem { text: "Export CSV…"; onTriggered: exportDialog.open() }
        MenuItem { text: "Reload"; onTriggered: controller.reload() }
        MenuSeparator {}
        MenuItem { text: "Close"; onTriggered: root.close() }
    }
    Menu {
        id: editMenu
        MenuItem { text: "Undo"; enabled: controller.canUndo; onTriggered: controller.undo() }
        MenuItem { text: "Redo"; enabled: controller.canRedo; onTriggered: controller.redo() }
        MenuSeparator {}
        MenuItem { text: "Add Satellite"; onTriggered: satDialog.openNew() }
        MenuItem { text: "Add Transponder"; onTriggered: tpDialog.openNew() }
        MenuItem { text: "Add Channel"; onTriggered: chDialog.openNew() }
        MenuSeparator {}
        MenuItem { text: "Delete Selection"; enabled: controller.hasSelection; onTriggered: controller.deleteSelection() }
        MenuItem { text: "Duplicate Selection"; enabled: controller.hasSelection; onTriggered: controller.duplicateSelection() }
        MenuSeparator {}
        Menu { title: "Sort Channels"
            enabled: controller.mode === 0
            MenuItem { text: "By Name"; onTriggered: controller.sortChannels("name") }
            MenuItem { text: "By Frequency"; onTriggered: controller.sortChannels("frequency") }
            MenuItem { text: "By Provider"; onTriggered: controller.sortChannels("provider") }
            MenuItem { text: "By SID"; onTriggered: controller.sortChannels("sid") }
        }
    }
    Menu {
        id: viewMenu
        MenuItem { text: "Channels"; onTriggered: controller.setMode(0) }
        MenuItem { text: "Transponders"; onTriggered: controller.setMode(1) }
        MenuItem { text: "Favourites"; onTriggered: controller.setMode(2) }
        MenuSeparator {}
        MenuItem { text: "Toggle Theme"; onTriggered: controller.dark = !controller.dark }
    }
    Menu {
        id: toolsMenu
        MenuItem { text: "Validate"; onTriggered: { validateDialog.text = controller.validate(); validateDialog.open() } }
        MenuItem { text: "Renumber"; onTriggered: controller.renumber() }
        MenuSeparator {}
        MenuItem { text: "Multistream Parameters…"; enabled: controller.mode !== 2; onTriggered: root.openMultistream() }
        MenuItem { text: "T2-MI Parameters…"; enabled: controller.mode !== 2; onTriggered: root.openT2mi() }
    }

    Menu {
        id: sortChannelsMenu
        MenuItem { text: "Sort by Name"; onTriggered: controller.sortChannels("name") }
        MenuItem { text: "Sort by Frequency"; onTriggered: controller.sortChannels("frequency") }
        MenuItem { text: "Sort by Provider"; onTriggered: controller.sortChannels("provider") }
        MenuItem { text: "Sort by SID"; onTriggered: controller.sortChannels("sid") }
    }

    // ── Reusable dialog chrome (same title/close bar as the app) ──
    component DialogActionButton: Rectangle {
        id: dab
        property string text: ""
        property bool primary: false
        signal clicked()
        implicitWidth: Math.max(s(92), dabLabel.implicitWidth + s(28))
        implicitHeight: s(34)
        radius: s(9)
        color: dabMa.pressed ? (primary ? Qt.rgba(root.cAccent.r, root.cAccent.g, root.cAccent.b, 0.32) : root.cSelected)
               : dabMa.containsMouse ? (primary ? Qt.rgba(root.cAccent.r, root.cAccent.g, root.cAccent.b, 0.24) : root.cHover)
               : (primary ? Qt.rgba(root.cAccent.r, root.cAccent.g, root.cAccent.b, 0.18) : root.cPanelAlt)
        border.color: primary ? Qt.rgba(root.cAccent.r, root.cAccent.g, root.cAccent.b, 0.45) : root.cBorderSoft
        Behavior on color { ColorAnimation { duration: 120 } }
        Label { id: dabLabel; anchors.centerIn: parent; text: dab.text; color: primary ? root.cAccent : root.cText; font.pixelSize: s(12); font.bold: primary }
        MouseArea { id: dabMa; anchors.fill: parent; hoverEnabled: true; onClicked: dab.clicked() }
    }

    component GlassDialog: Dialog {
        id: glassDialog
        modal: true
        anchors.centerIn: Overlay.overlay
        padding: s(18)
        background: Rectangle {
            radius: s(16); color: root.cPanel; border.color: root.cBorder
            Rectangle { anchors.fill: parent; radius: parent.radius; color: root.cGlass }
            Rectangle { anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top; height: s(2); radius: 2
                gradient: Gradient { orientation: Gradient.Horizontal; GradientStop { position:0; color: root.cAccent } GradientStop { position:1; color: root.cAccent2 } } }
        }
        header: Rectangle {
            implicitHeight: s(48); color: "transparent"
            Label {
                anchors.left: parent.left; anchors.leftMargin: s(18); anchors.verticalCenter: parent.verticalCenter
                text: glassDialog.title; color: root.cText; font.pixelSize: s(15); font.bold: true
            }
            Rectangle {
                id: dialogClose
                width: s(28); height: s(28); radius: s(8)
                anchors.right: parent.right; anchors.rightMargin: s(12); anchors.verticalCenter: parent.verticalCenter
                color: dialogCloseMa.pressed ? Qt.rgba(root.cDanger.r, root.cDanger.g, root.cDanger.b, 0.22)
                       : dialogCloseMa.containsMouse ? Qt.rgba(root.cDanger.r, root.cDanger.g, root.cDanger.b, 0.14) : "transparent"
                Label { anchors.centerIn: parent; text: "✕"; color: dialogCloseMa.containsMouse ? root.cDanger : root.cMuted; font.pixelSize: s(12); font.bold: true }
                MouseArea { id: dialogCloseMa; anchors.fill: parent; hoverEnabled: true; onClicked: glassDialog.close() }
            }
            Rectangle { anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom; height: 1; color: root.cBorderSoft }
        }
        footer: Rectangle {
            implicitHeight: s(58); color: "transparent"
            Rectangle { anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top; height: 1; color: root.cBorderSoft }
            Row {
                anchors.right: parent.right; anchors.rightMargin: s(16); anchors.verticalCenter: parent.verticalCenter; spacing: s(8)
                DialogActionButton {
                    visible: (glassDialog.standardButtons & Dialog.Cancel) === Dialog.Cancel
                    text: "Cancel"
                    onClicked: glassDialog.reject()
                }
                DialogActionButton {
                    visible: (glassDialog.standardButtons & Dialog.Ok) === Dialog.Ok
                    text: "OK"; primary: true
                    onClicked: glassDialog.accept()
                }
            }
        }
    }

    GlassDialog {
        id: validateDialog
        property string text: ""
        title: "Validation"
        standardButtons: Dialog.Ok
        width: Math.min(root.width * 0.7, 720)
        contentItem: ScrollView { implicitHeight: 320; TextArea { text: validateDialog.text; readOnly: true; wrapMode: Text.Wrap; color: root.cText; background: Rectangle { color: root.cPanelAlt; radius: s(8) } } }
    }

    // ── Edit dialogs (compact modern) ──────────────────────────────
    GlassDialog {
        id: editDialog
        standardButtons: Dialog.Ok | Dialog.Cancel
        width: Math.min(root.width * 0.72, 960)
        title: controller.mode === 0 ? "Edit Channel" : controller.mode === 1 ? "Edit Transponder" : "Edit Favourite"
        onAccepted: root.applyEdit()
        property var editKeys: []
        onOpened: { editKeys = root.orderedEditKeys(root.editObj || {}); editLoader.active = true }
        onClosed: { editLoader.active = false; editKeys = [] }
        contentItem: ColumnLayout {
            spacing: s(10)
            Label {
                Layout.fillWidth: true; wrapMode: Text.Wrap
                text: controller.mode === 0 ? "Edit channel parameters. Type fields are managed by the editor."
                     : controller.mode === 1 ? "Edit transponder parameters (frequency, symbol rate, FEC, polarisation, multistream)."
                     : "Edit favourite list details."
                color: root.cMuted; font.pixelSize: s(11)
            }
            Loader {
                id: editLoader
                Layout.fillWidth: true
                active: false
                sourceComponent: ScrollView {
                    implicitWidth: Math.min(root.width * 0.68, 920)
                    implicitHeight: Math.min(root.height * 0.72, 640)
                    clip: true
                    contentWidth: availableWidth
                    GridLayout {
                        width: Math.max(parent.width - s(24), s(600))
                        columns: 2
                        columnSpacing: s(18)
                        rowSpacing: s(12)
                        Repeater {
                            model: editDialog.editKeys
                            delegate: RowLayout {
                                Layout.fillWidth: true
                                spacing: s(10)
                                property string k: modelData
                                Label {
                                    text: k
                                    color: root.cMuted
                                    Layout.preferredWidth: s(180)
                                    font.pixelSize: s(12)
                                    font.bold: ["Freq","SR","Pol","FEC","plsNumber","msTp","msIsid","tsnTp","tsnId","t2miPg","t2miPlpId","t2miPayloadPid","Name"].indexOf(k) !== -1
                                    elide: Text.ElideRight
                                }
                                TextField {
                                    Layout.fillWidth: true
                                    text: String((root.editObj || {})[k] ?? "")
                                    onTextEdited: { var o = Object.assign({}, root.editObj); o[k] = text; root.editObj = o }
                                    color: root.cText; font.pixelSize: s(12)
                                    selectByMouse: true
                                    background: Rectangle { radius: s(8); color: root.cPanelAlt; border.color: parent.activeFocus ? root.cAccent : root.cBorderSoft }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    GlassDialog {
        id: satDialog
        standardButtons: Dialog.Ok | Dialog.Cancel
        property bool isNew: true
        property string name: ""; property string angle: ""; property string band: "KU"
        title: isNew ? "Add Satellite" : "Edit Satellite"
        width: Math.min(root.width * 0.5, 560)
        function openNew() { isNew = true; name = ""; angle = ""; band = "KU"; open() }
        onAccepted: {
            var obj = {"Name": name, "SatAngle": angle, "Band": band}
            controller.addSatellite()
        }
        contentItem: GridLayout {
            columns: 2; columnSpacing: s(12); rowSpacing: s(10)
            Label { text: "Name"; color: root.cMuted } TextField { Layout.fillWidth: true; text: satDialog.name; onTextEdited: satDialog.name=text; color: root.cText; background: Rectangle { radius:s(8); color:root.cPanelAlt; border.color: parent.activeFocus?root.cAccent:root.cBorderSoft } }
            Label { text: "Orbital angle"; color: root.cMuted } TextField { Layout.fillWidth: true; text: satDialog.angle; onTextEdited: satDialog.angle=text; color: root.cText; background: Rectangle { radius:s(8); color:root.cPanelAlt; border.color: parent.activeFocus?root.cAccent:root.cBorderSoft } }
            Label { text: "Band"; color: root.cMuted } ComboBox { Layout.fillWidth: true; model: ["KU","C","Ka","unknown"]; editable: true; currentIndex: Math.max(0, model.indexOf(satDialog.band)); onAccepted: satDialog.band=currentText; onActivated: satDialog.band=currentText }
            Label { Layout.columnSpan: 2; text: "Angle stored as receiver expects (e.g. 3300 = 33.0°E)."; color: root.cMuted; font.pixelSize: s(11); wrapMode: Text.Wrap; Layout.fillWidth: true }
        }
    }

    GlassDialog {
        id: tpDialog
        standardButtons: Dialog.Ok | Dialog.Cancel
        property bool isNew: true
        property var satModel: []
        property int satIndex: 0
        property string freq: ""; property string sr: ""; property string pol: "H"; property string fec: "Auto"
        title: isNew ? "Add Transponder" : "Edit Transponder"
        width: Math.min(root.width * 0.55, 640)
        function openNew() { satModel = controller.satellites(); isNew = true; freq=""; sr=""; pol="H"; fec="Auto"; satIndex = satModel.length ? satModel[0].index : 0; open() }
        onAccepted: { controller.addTransponder() }
        contentItem: GridLayout {
            columns: 2; columnSpacing: s(12); rowSpacing: s(10)
            Label { text: "Satellite"; color: root.cMuted }
            ComboBox { Layout.fillWidth: true; model: tpDialog.satModel.map(function(s){return "#"+s.index+" - "+s.name}); currentIndex: { for(var i=0;i<tpDialog.satModel.length;i++) if(tpDialog.satModel[i].index==tpDialog.satIndex) return i; return 0 } onActivated: if(tpDialog.satModel[currentIndex]) tpDialog.satIndex = tpDialog.satModel[currentIndex].index }
            Label { text: "Frequency"; color: root.cMuted } TextField { Layout.fillWidth: true; text: tpDialog.freq; onTextEdited: tpDialog.freq=text; color: root.cText; background: Rectangle { radius:s(8); color:root.cPanelAlt; border.color: parent.activeFocus?root.cAccent:root.cBorderSoft } }
            Label { text: "Symbol rate"; color: root.cMuted } TextField { Layout.fillWidth: true; text: tpDialog.sr; onTextEdited: tpDialog.sr=text; color: root.cText; background: Rectangle { radius:s(8); color:root.cPanelAlt; border.color: parent.activeFocus?root.cAccent:root.cBorderSoft } }
            Label { text: "Polarization"; color: root.cMuted } ComboBox { Layout.fillWidth: true; model: ["H","V","L","R"]; currentIndex: Math.max(0, model.indexOf(tpDialog.pol)); onActivated: tpDialog.pol=currentText }
            Label { text: "FEC"; color: root.cMuted } TextField { Layout.fillWidth: true; text: tpDialog.fec; onTextEdited: tpDialog.fec=text; color: root.cText; background: Rectangle { radius:s(8); color:root.cPanelAlt; border.color: parent.activeFocus?root.cAccent:root.cBorderSoft } }
        }
    }

    GlassDialog {
        id: chDialog
        standardButtons: Dialog.Ok | Dialog.Cancel
        property bool isNew: true
        property var tpModel: []
        property int tpIndex: 0
        property string name: ""; property string serviceType: "1"; property string sid: ""; property string pmt: ""
        title: isNew ? "Add Channel" : "Edit Channel"
        width: Math.min(root.width * 0.58, 680)
        function openNew() { tpModel = controller.allTransponders(); isNew = true; name=""; serviceType="1"; sid=""; pmt=""; tpIndex = tpModel.length ? tpModel[0].index : 0; open() }
        onAccepted: { controller.addChannel() }
        contentItem: GridLayout {
            columns: 2; columnSpacing: s(12); rowSpacing: s(10)
            Label { text: "Transponder"; color: root.cMuted }
            ComboBox { Layout.fillWidth: true; model: chDialog.tpModel.map(function(t){return "#"+t.index+" - "+t.label}); currentIndex: { for(var i=0;i<chDialog.tpModel.length;i++) if(chDialog.tpModel[i].index==chDialog.tpIndex) return i; return 0 } onActivated: if(chDialog.tpModel[currentIndex]) chDialog.tpIndex = chDialog.tpModel[currentIndex].index }
            Label { text: "Name"; color: root.cMuted } TextField { Layout.fillWidth: true; text: chDialog.name; onTextEdited: chDialog.name=text; color: root.cText; background: Rectangle { radius:s(8); color:root.cPanelAlt; border.color: parent.activeFocus?root.cAccent:root.cBorderSoft } }
            Label { text: "Service type"; color: root.cMuted } TextField { Layout.fillWidth: true; text: chDialog.serviceType; onTextEdited: chDialog.serviceType=text; color: root.cText; background: Rectangle { radius:s(8); color:root.cPanelAlt; border.color: parent.activeFocus?root.cAccent:root.cBorderSoft } }
            Label { text: "SID"; color: root.cMuted } TextField { Layout.fillWidth: true; text: chDialog.sid; onTextEdited: chDialog.sid=text; color: root.cText; background: Rectangle { radius:s(8); color:root.cPanelAlt; border.color: parent.activeFocus?root.cAccent:root.cBorderSoft } }
            Label { text: "PMT PID"; color: root.cMuted } TextField { Layout.fillWidth: true; text: chDialog.pmt; onTextEdited: chDialog.pmt=text; color: root.cText; background: Rectangle { radius:s(8); color:root.cPanelAlt; border.color: parent.activeFocus?root.cAccent:root.cBorderSoft } }
        }
    }

    GlassDialog {
        id: msDialog
        standardButtons: Dialog.Ok | Dialog.Cancel
        property int tpIndex: -1
        property string pls: "262142"
        property string msTp: "0"
        property string msIsid: "0"
        property string tsnTp: "0"
        property string tsnId: "0"
        title: "Multistream Parameters — TP #" + tpIndex
        width: Math.min(root.width * 0.52, 600)
        onAccepted: controller.setMultistream(tpIndex,
            parseInt(pls || "0"), parseInt(msTp || "0"), parseInt(msIsid || "0"),
            parseInt(tsnTp || "0"), parseInt(tsnId || "0"))
        contentItem: ColumnLayout {
            spacing: s(10)
            GridLayout {
                Layout.fillWidth: true
                columns: 2; columnSpacing: s(12); rowSpacing: s(10)
                Label { text: "PLS number"; color: root.cMuted }
                TextField { Layout.fillWidth: true; text: msDialog.pls; onTextEdited: msDialog.pls = text; color: root.cText; background: Rectangle { radius:s(8); color:root.cPanelAlt; border.color: parent.activeFocus?root.cAccent:root.cBorderSoft } }
                Label { text: "MS TP"; color: root.cMuted }
                TextField { Layout.fillWidth: true; text: msDialog.msTp; onTextEdited: msDialog.msTp = text; color: root.cText; background: Rectangle { radius:s(8); color:root.cPanelAlt; border.color: parent.activeFocus?root.cAccent:root.cBorderSoft } }
                Label { text: "MS ISID"; color: root.cMuted }
                TextField { Layout.fillWidth: true; text: msDialog.msIsid; onTextEdited: msDialog.msIsid = text; color: root.cText; background: Rectangle { radius:s(8); color:root.cPanelAlt; border.color: parent.activeFocus?root.cAccent:root.cBorderSoft } }
                Label { text: "TSN TP"; color: root.cMuted }
                TextField { Layout.fillWidth: true; text: msDialog.tsnTp; onTextEdited: msDialog.tsnTp = text; color: root.cText; background: Rectangle { radius:s(8); color:root.cPanelAlt; border.color: parent.activeFocus?root.cAccent:root.cBorderSoft } }
                Label { text: "TSN ID"; color: root.cMuted }
                TextField { Layout.fillWidth: true; text: msDialog.tsnId; onTextEdited: msDialog.tsnId = text; color: root.cText; background: Rectangle { radius:s(8); color:root.cPanelAlt; border.color: parent.activeFocus?root.cAccent:root.cBorderSoft } }
            }
            Label {
                Layout.fillWidth: true; wrapMode: Text.Wrap
                text: "Defaults are PLS 262142 and 0 for every MS/TSN field. These map directly to the receiver's plsNumber, msTp, msIsid, tsnTp and tsnId keys."
                color: root.cMuted; font.pixelSize: s(11)
            }
            RowLayout {
                Layout.fillWidth: true
                Item { Layout.fillWidth: true }
                Label {
                    text: "Reset to defaults"
                    color: resetMa.containsMouse ? root.cAccent : root.cMuted
                    font.pixelSize: s(11); font.underline: resetMa.containsMouse
                    MouseArea { id: resetMa; anchors.fill: parent; anchors.margins: -s(4); hoverEnabled: true
                        onClicked: { msDialog.pls = "262142"; msDialog.msTp = "0"; msDialog.msIsid = "0"; msDialog.tsnTp = "0"; msDialog.tsnId = "0" }
                    }
                }
            }
        }
    }

    GlassDialog {
        id: t2miDialog
        standardButtons: Dialog.Ok | Dialog.Cancel
        property int tpIndex: -1
        property bool fromChannel: false
        property bool enable: false
        property bool applyAll: true
        property string pg: "0"
        property string plp: "0"
        property string pid: "4096"
        title: "T2-MI Parameters — TP #" + tpIndex
        width: Math.min(root.width * 0.5, 560)
        onAccepted: controller.setT2mi(tpIndex, parseInt(pg || "0"), parseInt(plp || "0"),
                                        parseInt(pid || "0"), enable, applyAll)
        contentItem: ColumnLayout {
            spacing: s(10)
            GridLayout {
                Layout.fillWidth: true
                columns: 2; columnSpacing: s(12); rowSpacing: s(10)
                Label { text: "Enable T2-MI"; color: root.cMuted }
                CheckBox { checked: t2miDialog.enable; onToggled: t2miDialog.enable = checked }
                Label { text: "PG (program)"; color: root.cMuted }
                TextField { Layout.fillWidth: true; text: t2miDialog.pg; enabled: t2miDialog.enable; onTextEdited: t2miDialog.pg = text; color: root.cText; background: Rectangle { radius:s(8); color:root.cPanelAlt; border.color: parent.activeFocus?root.cAccent:root.cBorderSoft } }
                Label { text: "PLP"; color: root.cMuted }
                TextField { Layout.fillWidth: true; text: t2miDialog.plp; enabled: t2miDialog.enable; onTextEdited: t2miDialog.plp = text; color: root.cText; background: Rectangle { radius:s(8); color:root.cPanelAlt; border.color: parent.activeFocus?root.cAccent:root.cBorderSoft } }
                Label { text: "Payload PID"; color: root.cMuted }
                TextField { Layout.fillWidth: true; text: t2miDialog.pid; enabled: t2miDialog.enable; onTextEdited: t2miDialog.pid = text; color: root.cText; background: Rectangle { radius:s(8); color:root.cPanelAlt; border.color: parent.activeFocus?root.cAccent:root.cBorderSoft } }
            }
            CheckBox {
                text: "Apply to every channel on this transponder"
                checked: t2miDialog.applyAll
                enabled: controller.mode === 0
                onToggled: t2miDialog.applyAll = checked
            }
            Label {
                Layout.fillWidth: true; wrapMode: Text.Wrap
                text: "Stored in each channel as t2miPg, t2miPlpId and t2miPayloadPid. Disabling clears all three values, matching the CHMax list format."
                color: root.cMuted; font.pixelSize: s(11)
            }
        }
    }

    // ── Reusable UI components ──────────────────────────────────────
    component GlassPanel: Rectangle {
        property real pad: s(12)
        radius: s(14)
        color: root.cPanel
        border.color: root.cBorder
        border.width: 1
        Rectangle { anchors.fill: parent; radius: parent.radius; gradient: Gradient { GradientStop { position:0; color: root.cGlass } GradientStop { position:1; color:"transparent" } } }
    }

    component IconBtn: Rectangle {
        id: iconBtn
        property string icon: ""
        property string tip: ""
        property bool active: false
        property bool danger: false
        signal clicked()
        width: s(34); height: s(34); radius: s(10)
        color: !enabled ? "transparent" : (iconBtnMa.pressed ? Qt.rgba(root.cAccent.r, root.cAccent.g, root.cAccent.b, 0.22) : iconBtnMa.containsMouse ? root.cHover : active ? Qt.rgba(root.cAccent.r, root.cAccent.g, root.cAccent.b, 0.14) : "transparent")
        border.color: active ? Qt.rgba(root.cAccent.r, root.cAccent.g, root.cAccent.b, 0.35) : "transparent"
        scale: iconBtnMa.pressed ? 0.94 : 1.0
        Behavior on color { ColorAnimation { duration: 140 } }
        Behavior on scale { NumberAnimation { duration: 100; easing.type: Easing.OutCubic } }
        opacity: enabled ? 1 : 0.38
        Label { anchors.centerIn: parent; text: iconBtn.icon; font.pixelSize: s(15); color: danger ? root.cDanger : active ? root.cAccent : root.cText }
        MouseArea { id: iconBtnMa; anchors.fill: parent; hoverEnabled: true; onClicked: iconBtn.clicked() }
        ToolTip.visible: iconBtnMa.containsMouse && tip.length > 0
        ToolTip.text: tip
        ToolTip.delay: 500
    }

    component SmallBtn: Rectangle {
        id: sbtn
        property string text: ""
        property string tip: ""
        signal clicked()
        implicitWidth: Math.max(s(24), sbtnLabel.implicitWidth + s(10))
        implicitHeight: s(22)
        radius: s(7)
        opacity: enabled ? 1 : 0.4
        color: !enabled ? "transparent" : sbtnMa.pressed ? Qt.rgba(root.cAccent.r, root.cAccent.g, root.cAccent.b, 0.2)
               : sbtnMa.containsMouse ? root.cHover : root.cPanelAlt
        border.color: sbtnMa.containsMouse ? Qt.rgba(root.cAccent.r, root.cAccent.g, root.cAccent.b, 0.28) : root.cBorderSoft
        Behavior on color { ColorAnimation { duration: 120 } }
        Label { id: sbtnLabel; anchors.centerIn: parent; text: sbtn.text; color: root.cMuted; font.pixelSize: s(10); font.bold: true }
        MouseArea { id: sbtnMa; anchors.fill: parent; hoverEnabled: true; enabled: sbtn.enabled; onClicked: sbtn.clicked() }
        ToolTip.visible: sbtnMa.containsMouse && tip.length > 0
        ToolTip.text: tip
        ToolTip.delay: 500
    }

    component WindowButton: Rectangle {
        id: winBtn
        property string glyph: ""
        property bool danger: false
        signal clicked()
        width: s(32); height: s(26); radius: s(7)
        color: winBtnMa.pressed ? (danger ? Qt.rgba(root.cDanger.r, root.cDanger.g, root.cDanger.b, 0.28) : Qt.rgba(root.cAccent.r, root.cAccent.g, root.cAccent.b, 0.22))
               : winBtnMa.containsMouse ? (danger ? Qt.rgba(root.cDanger.r, root.cDanger.g, root.cDanger.b, 0.16) : root.cHover) : "transparent"
        Behavior on color { ColorAnimation { duration: 120 } }
        Label {
            anchors.centerIn: parent; text: winBtn.glyph
            color: winBtn.danger && winBtnMa.containsMouse ? root.cDanger : root.cText
            font.pixelSize: s(12); font.bold: true
        }
        MouseArea { id: winBtnMa; anchors.fill: parent; hoverEnabled: true; onClicked: winBtn.clicked() }
    }

    component Pill: Rectangle {
        property string text: ""
        property color tint: root.cAccent
        implicitHeight: s(24); implicitWidth: pillLbl.implicitWidth + s(14)
        radius: height/2
        color: Qt.rgba(tint.r, tint.g, tint.b, 0.12)
        border.color: Qt.rgba(tint.r, tint.g, tint.b, 0.28)
        Label { id: pillLbl; anchors.centerIn: parent; text: parent.text; color: parent.tint; font.pixelSize: s(10); font.bold: true }
    }

    component SectionLabel: Label {
        color: root.cMuted; font.pixelSize: s(10); font.bold: true; font.letterSpacing: 1.1
    }

    component MenuBarItem: Rectangle {
        id: mbi
        property string label: ""
        signal clicked()
        implicitWidth: mbiLabel.implicitWidth + s(18)
        implicitHeight: s(28); radius: s(8)
        color: mbiMa.pressed ? root.cSelected : mbiMa.containsMouse ? root.cHover : "transparent"
        border.color: mbiMa.containsMouse ? root.cBorderSoft : "transparent"
        Behavior on color { ColorAnimation { duration: 100 } }
        Label { id: mbiLabel; anchors.centerIn: parent; text: mbi.label; color: root.cText; font.pixelSize: s(12) }
        MouseArea { id: mbiMa; anchors.fill: parent; hoverEnabled: true; onClicked: mbi.clicked() }
    }

    // subtle modern background accents
    Rectangle { width: s(460); height: s(460); radius: width/2; x: -s(120); y: -s(140); color: Qt.rgba(root.cAccent.r, root.cAccent.g, root.cAccent.b, 0.07) }
    Rectangle { width: s(380); height: s(380); radius: width/2; anchors.right: parent.right; anchors.bottom: parent.bottom; anchors.rightMargin: -s(80); anchors.bottomMargin: -s(100); color: Qt.rgba(root.cAccent2.r, root.cAccent2.g, root.cAccent2.b, 0.06) }

    // ── Main layout ────────────────────────────────────────────────
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: s(10)
        spacing: s(10)

        // ── Custom title / close bar ───────────────────────────────
        GlassPanel {
            Layout.fillWidth: true
            Layout.preferredHeight: s(38)
            pad: 0

            MouseArea {
                id: titleDrag
                anchors.fill: parent
                acceptedButtons: Qt.LeftButton
                onPressed: root.startSystemMove()
                onDoubleClicked: root.toggleMaximize()
            }

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: s(10)
                anchors.rightMargin: s(6)
                spacing: s(8)

                Rectangle {
                    width: s(22); height: s(22); radius: s(6)
                    gradient: Gradient { GradientStop { position:0; color: root.cAccent } GradientStop { position:1; color: root.cAccent2 } }
                    Label { anchors.centerIn: parent; text: "◈"; color: "white"; font.pixelSize: s(11); font.bold: true }
                }
                Label { text: "CHMax Studio"; color: root.cText; font.pixelSize: s(12); font.bold: true }
                Rectangle { width: 1; height: s(18); color: root.cBorder }
                Label {
                    text: controller.fileName.length ? controller.filePath : "No file loaded"
                    color: root.cMuted; font.pixelSize: s(10); elide: Text.ElideMiddle
                    Layout.maximumWidth: s(460)
                }
                Item { Layout.fillWidth: true }
                Label { text: controller.statusText; color: root.cMuted; font.pixelSize: s(10); elide: Text.ElideRight; Layout.maximumWidth: s(240) }
                WindowButton { glyph: "—"; onClicked: root.showMinimized() }
                WindowButton { glyph: root.windowMaximized ? "❐" : "□"; onClicked: root.toggleMaximize() }
                WindowButton { glyph: "✕"; danger: true; onClicked: root.close() }
            }
        }

        // ── Menu toolbar ───────────────────────────────────────────
        GlassPanel {
            Layout.fillWidth: true
            Layout.preferredHeight: s(40)
            pad: 0
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: s(10); anchors.rightMargin: s(10)
                spacing: s(2)
                MenuBarItem { label: "File"; onClicked: fileMenu.popup() }
                MenuBarItem { label: "Edit"; onClicked: editMenu.popup() }
                MenuBarItem { label: "View"; onClicked: viewMenu.popup() }
                MenuBarItem { label: "Satellite"; onClicked: satMenu.popup() }
                MenuBarItem { label: "Tools"; onClicked: toolsMenu.popup() }
                Item { Layout.fillWidth: true }
                Pill { text: controller.mode === 0 ? "Channels" : controller.mode === 1 ? "Transponders" : "Favourites"; tint: root.cAccent2 }
                Label { text: controller.fileName.length ? controller.fileName : "Untitled.chl"; color: root.cMuted; font.pixelSize: s(11) }
            }
        }

        // ── Top command bar ────────────────────────────────────────
        GlassPanel {
            Layout.fillWidth: true
            Layout.preferredHeight: s(64)
            pad: s(10)

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: s(14)
                anchors.rightMargin: s(14)
                spacing: s(10)

                IconBtn { icon: "📂"; tip: "Open (Ctrl+O)"; onClicked: root.openWithSystemDialog() }
                IconBtn { icon: "💾"; tip: "Save (Ctrl+S)"; onClicked: controller.filePath ? controller.saveFile("") : saveAsDialog.open() }
                IconBtn { icon: "📝"; tip: "Save As"; onClicked: root.saveAsWithSystemDialog() }
                IconBtn { icon: "＋"; tip: "Add"; active: false; onClicked: addMenu.open() }

                Rectangle { width: 1; Layout.fillHeight: true; Layout.topMargin: s(10); Layout.bottomMargin: s(10); color: root.cBorder }

                IconBtn { icon: "↶"; tip: "Undo"; enabled: controller.canUndo; onClicked: controller.undo() }
                IconBtn { icon: "↷"; tip: "Redo"; enabled: controller.canRedo; onClicked: controller.redo() }

                Rectangle { width: 1; Layout.fillHeight: true; Layout.topMargin: s(10); Layout.bottomMargin: s(10); color: root.cBorder }

                IconBtn { icon: "⚙"; tip: "Stream parameters"; active: paramsMenu.visible; onClicked: paramsMenu.popup() }
                IconBtn { icon: "☰"; tip: "Menu"; onClicked: toolsMenu.popup() }

                Item { Layout.fillWidth: true }

                // Mode pills
                Row {
                    spacing: s(6)
                    Repeater {
                        model: [{k:0, t:"Channels", ic:"📺"}, {k:1, t:"Transponders", ic:"📶"}, {k:2, t:"Favourites", ic:"⭐"}]
                        delegate: Rectangle {
                            id: modePill
                            property bool active: controller.mode === modelData.k
                            width: modeLbl.implicitWidth + s(30); height: s(34); radius: s(10)
                            color: active ? Qt.rgba(root.cAccent.r, root.cAccent.g, root.cAccent.b, 0.16) : (pillMa.containsMouse ? root.cHover : "transparent")
                            border.color: active ? Qt.rgba(root.cAccent.r, root.cAccent.g, root.cAccent.b, 0.4) : "transparent"
                            Behavior on color { ColorAnimation { duration: 150 } }
                            scale: pillMa.pressed ? 0.96 : 1.0
                            Behavior on scale { NumberAnimation { duration: 100 } }
                            Row { anchors.centerIn: parent; spacing: s(6)
                                Label { text: modelData.ic; font.pixelSize: s(12) }
                                Label { id: modeLbl; text: modelData.t; color: modePill.active ? root.cAccent : root.cText; font.pixelSize: s(12); font.bold: modePill.active }
                            }
                            MouseArea { id: pillMa; anchors.fill: parent; hoverEnabled: true; onClicked: controller.setMode(modelData.k) }
                        }
                    }
                }

                Item { Layout.fillWidth: true }

                Pill { text: controller.hasSelection ? "SELECTED" : "READY"; tint: controller.hasSelection ? root.cAccent : root.cGood }
                IconBtn { icon: root.darkMode ? "☀" : "☾"; tip: "Toggle theme"; onClicked: controller.dark = !controller.dark }

                // Scale
                Rectangle {
                    width: s(120); height: s(34); radius: s(10); color: root.cPanelAlt; border.color: root.cBorderSoft
                    RowLayout {
                        anchors.fill: parent; anchors.leftMargin: s(8); anchors.rightMargin: s(8)
                        Label { text: "A"; color: root.cMuted; font.pixelSize: s(10) }
                        Slider { Layout.fillWidth: true; from: 0.8; to: 1.6; stepSize: 0.05; value: controller.uiScale; onMoved: controller.setUiScale(value) }
                        Label { text: "A"; color: root.cMuted; font.pixelSize: s(14); font.bold: true }
                    }
                }
            }
        }

        // ── Tab strip ──────────────────────────────────────────────
        GlassPanel {
            Layout.fillWidth: true
            Layout.preferredHeight: s(46)
            visible: true
            RowLayout {
                anchors.fill: parent; anchors.leftMargin: s(10); anchors.rightMargin: s(10); spacing: s(6)
                Repeater {
                    id: tabRepeater
                    model: controller.tabs()
                    delegate: Rectangle {
                        property bool active: modelData.active
                        Layout.preferredHeight: s(32)
                        Layout.preferredWidth: Math.max(s(150), tabLabel.implicitWidth + s(52))
                        radius: s(9)
                        color: active ? Qt.rgba(root.cAccent.r, root.cAccent.g, root.cAccent.b, 0.14) : (tabMa.containsMouse ? root.cHover : "transparent")
                        border.color: active ? Qt.rgba(root.cAccent.r, root.cAccent.g, root.cAccent.b, 0.35) : "transparent"
                        Behavior on color { ColorAnimation { duration: 120 } }
                        Rectangle { visible: active; anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom; anchors.leftMargin: s(10); anchors.rightMargin: s(10); height: 2; radius: 1; color: root.cAccent }
                        RowLayout {
                            anchors.fill: parent; anchors.leftMargin: s(12); anchors.rightMargin: s(8)
                            Label { id: tabLabel; text: modelData.name; color: active ? root.cAccent : root.cText; font.pixelSize: s(11); font.bold: active; elide: Text.ElideMiddle; Layout.fillWidth: true }
                            Label { text: "×"; color: tabCloseMa.containsMouse ? root.cDanger : root.cMuted; font.pixelSize: s(13)
                                MouseArea { id: tabCloseMa; anchors.fill: parent; anchors.margins: -s(4); hoverEnabled: true; onClicked: { var idx = index; Qt.callLater(function() { controller.closeTab(idx) }) } } }
                        }
                        MouseArea { id: tabMa; anchors.fill: parent; hoverEnabled: true; z: -1; onClicked: controller.setActiveTab(index) }
                    }
                }
                Item { Layout.fillWidth: true }
                Label { text: controller.statusText; color: root.cMuted; font.pixelSize: s(11); elide: Text.ElideRight; Layout.maximumWidth: s(400) }
            }
        }

        // ── Main content ───────────────────────────────────────────
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: s(10)

            // ── Sidebar ────────────────────────────────────────────
            GlassPanel {
                id: sidebarPanel
                Layout.preferredWidth: sidebarWidthPx
                Layout.minimumWidth: s(220)
                Layout.maximumWidth: Math.max(s(260), root.width - s(620))
                Layout.fillHeight: true
                clip: true
                property real sidebarWidthPx: Math.max(s(220), Math.min(s(560), controller.sidebarWidth * ui))

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: s(12)
                    spacing: s(10)

                    RowLayout {
                        Layout.fillWidth: true
                        SectionLabel { text: "LIBRARY" }
                        Item { Layout.fillWidth: true }
                        SmallBtn { text: "A↕"; tip: "Sort satellites A-Z"; onClicked: controller.sortSatellites("name") }
                        SmallBtn { text: "°↕"; tip: "Sort satellites by orbital position"; onClicked: controller.sortSatellites("position") }
                        SmallBtn { text: "▲"; tip: "Move selected satellite up (Alt+Up)"; enabled: categoryList.canMoveSatellite(); onClicked: controller.moveSatellite(categoryList.selectedSatelliteIndex(), -1) }
                        SmallBtn { text: "▼"; tip: "Move selected satellite down (Alt+Down)"; enabled: categoryList.canMoveSatellite(); onClicked: controller.moveSatellite(categoryList.selectedSatelliteIndex(), 1) }
                        Pill { text: String(controller.visibleCount) + " / " + String(controller.totalCount); tint: root.cAccent }
                    }
                    Label { text: "Arrows navigate · Alt+Up/Down moves satellite · right-click for menu"; color: root.cMuted; font.pixelSize: s(9); wrapMode: Text.Wrap; Layout.fillWidth: true }

                    TextField {
                        id: sideSearch
                        Layout.fillWidth: true
                        placeholderText: "Filter list..."
                        text: controller.searchText
                        onTextEdited: controller.setSearchText(text)
                        color: root.cText; font.pixelSize: s(12)
                        leftPadding: s(12); rightPadding: s(12); topPadding: s(8); bottomPadding: s(8)
                        background: Rectangle { radius: s(10); color: root.cPanelAlt; border.color: parent.activeFocus ? root.cAccent : root.cBorderSoft
                            Behavior on border.color { ColorAnimation { duration: 150 } } }
                    }

                    Rectangle { Layout.fillWidth: true; height: 1; color: root.cBorderSoft }

                    ListView {
                        id: categoryList
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        spacing: s(4)
                        model: controller.categories()
                        boundsBehavior: Flickable.StopAtBounds
                        activeFocusOnTab: true
                        focus: false
                        keyNavigationEnabled: false
                        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded; minimumSize: 0.08 }
                        function currentCategoryIndex() {
                            for (var i = 0; i < model.length; i++)
                                if (model[i].key === controller.category) return i
                            return -1
                        }
                        function moveCategory(delta) {
                            if (!model.length) return
                            var base = currentIndex >= 0 ? currentIndex : currentCategoryIndex()
                            if (base < 0) base = 0
                            var next = Math.max(0, Math.min(model.length - 1, base + delta))
                            currentIndex = next
                            controller.setCategory(model[next].key)
                            positionViewAtIndex(next, ListView.Contain)
                        }
                        function selectedSatelliteIndex() {
                            var i = currentCategoryIndex()
                            if (i < 0 || !model[i]) return -1
                            var key = String(model[i].key || "")
                            if (key.indexOf("sat:") === 0) return parseInt(key.substring(4))
                            if (key.indexOf("tpsat:") === 0) return parseInt(key.substring(6))
                            return -1
                        }
                        function canMoveSatellite() {
                            return selectedSatelliteIndex() >= 0
                        }
                        Keys.onPressed: (event) => {
                            if (event.key === Qt.Key_Up) { moveCategory(-1); event.accepted = true }
                            else if (event.key === Qt.Key_Down) { moveCategory(1); event.accepted = true }
                            else if (event.key === Qt.Key_PageUp) { moveCategory(-8); event.accepted = true }
                            else if (event.key === Qt.Key_PageDown) { moveCategory(8); event.accepted = true }
                            else if (event.key === Qt.Key_Home) { moveCategory(-999999); event.accepted = true }
                            else if (event.key === Qt.Key_End) { moveCategory(999999); event.accepted = true }
                            else if ((event.modifiers & Qt.AltModifier) && event.key === Qt.Key_Up && canMoveSatellite()) {
                                controller.moveSatellite(selectedSatelliteIndex(), -1); event.accepted = true
                            } else if ((event.modifiers & Qt.AltModifier) && event.key === Qt.Key_Down && canMoveSatellite()) {
                                controller.moveSatellite(selectedSatelliteIndex(), 1); event.accepted = true
                            } else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
                                moveCategory(0); event.accepted = true
                            }
                        }

                        delegate: Rectangle {
                            id: catDelegate
                            width: categoryList.width
                            height: s(38)
                            radius: s(10)
                            property bool active: modelData.key === controller.category
                            color: active ? Qt.rgba(root.cAccent.r, root.cAccent.g, root.cAccent.b, 0.14) : (catMouse.containsMouse ? root.cHover : "transparent")
                            border.color: active ? Qt.rgba(root.cAccent.r, root.cAccent.g, root.cAccent.b, 0.3) : "transparent"
                            Behavior on color { ColorAnimation { duration: 120 } }
                            Behavior on border.color { ColorAnimation { duration: 120 } }

                            Rectangle {
                                visible: active
                                width: s(3); height: s(18); radius: 2
                                anchors.left: parent.left; anchors.leftMargin: s(6); anchors.verticalCenter: parent.verticalCenter
                                gradient: Gradient { GradientStop { position:0; color: root.cAccent } GradientStop { position:1; color: root.cAccent2 } }
                            }

                            RowLayout {
                                anchors.fill: parent; anchors.leftMargin: s(14); anchors.rightMargin: s(10)
                                Label { text: modelData.label; color: active ? root.cText : root.cMuted; font.pixelSize: s(12); font.bold: active; elide: Text.ElideRight; Layout.fillWidth: true }
                                Rectangle {
                                    implicitWidth: Math.max(s(24), cnt.implicitWidth + s(10)); height: s(20); radius: s(10)
                                    color: active ? Qt.rgba(root.cAccent.r, root.cAccent.g, root.cAccent.b, 0.2) : root.cPanelAlt
                                    Label { id: cnt; anchors.centerIn: parent; text: modelData.count; color: active ? root.cAccent : root.cMuted; font.pixelSize: s(10); font.bold: true }
                                }
                            }
                            MouseArea {
                                id: catMouse; anchors.fill: parent; hoverEnabled: true
                                acceptedButtons: Qt.LeftButton | Qt.RightButton
                                onClicked: (mouse) => {
                                    categoryList.forceActiveFocus()
                                    categoryList.currentIndex = index
                                    controller.setCategory(modelData.key)
                                    if (mouse.button === Qt.RightButton) satMenu.popup()
                                }
                            }
                        }
                    }

                    Rectangle { Layout.fillWidth: true; height: 1; color: root.cBorderSoft }

                    // Quick actions
                    SectionLabel { text: "QUICK ACTIONS" }
                    GridLayout {
                        Layout.fillWidth: true; columns: 2; columnSpacing: s(6); rowSpacing: s(6)
                        Repeater {
                            model: [
                                {t:"Validate", fn: function(){ validateDialog.text = controller.validate(); validateDialog.open() }},
                                {t:"Export CSV", fn: function(){ exportDialog.open() }},
                                {t:"Reload", fn: function(){ controller.reload() }},
                                {t:"Renumber", fn: function(){ controller.renumber() }}
                            ]
                            delegate: Rectangle {
                                Layout.fillWidth: true; height: s(32); radius: s(8)
                                color: qaMa.pressed ? Qt.rgba(root.cAccent.r, root.cAccent.g, root.cAccent.b, 0.18) : qaMa.containsMouse ? root.cHover : root.cPanelAlt
                                border.color: root.cBorderSoft
                                Behavior on color { ColorAnimation { duration: 120 } }
                                Label { anchors.centerIn: parent; text: modelData.t; color: root.cText; font.pixelSize: s(11) }
                                MouseArea { id: qaMa; anchors.fill: parent; hoverEnabled: true; onClicked: modelData.fn() }
                            }
                        }
                    }
                }
            }

            // Sidebar <-> main splitter
            Rectangle {
                Layout.preferredWidth: s(8)
                Layout.fillHeight: true
                radius: s(4)
                color: sidebarSplitMa.containsMouse || sidebarSplitMa.pressed ? Qt.rgba(root.cAccent.r, root.cAccent.g, root.cAccent.b, 0.18) : "transparent"
                Rectangle { anchors.centerIn: parent; width: s(2); height: s(42); radius: 1; color: sidebarSplitMa.containsMouse || sidebarSplitMa.pressed ? root.cAccent : root.cBorderSoft }
                MouseArea {
                    id: sidebarSplitMa
                    anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.SplitHCursor
                    property real startX: 0; property real startW: 0
                    onPressed: (mouse) => { startX = mapToItem(root.contentItem, mouse.x, 0).x; startW = sidebarPanel.Layout.preferredWidth }
                    onPositionChanged: (mouse) => {
                        if (!pressed) return
                        var cur = mapToItem(root.contentItem, mouse.x, 0).x
                        controller.setSidebarWidth((startW + (cur - startX)) / ui)
                    }
                }
            }

            // ── Table + summary area ───────────────────────────────
            GlassPanel {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumHeight: s(300)
                pad: 0

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: s(12)
                    spacing: s(10)

                    // Toolbar row
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: s(6)

                        Repeater {
                            model: [
                                {ic:"↶", tip:"Undo", en: controller.canUndo, fn:function(){ controller.undo() }},
                                {ic:"↷", tip:"Redo", en: controller.canRedo, fn:function(){ controller.redo() }},
                                {ic:"＋", tip:"Add", en: true, fn:function(){ addMenu.open() }},
                                {ic:"✎", tip:"Edit", en: controller.hasSelection, fn:function(){ root.openEdit() }},
                                {ic:"⎘", tip:"Duplicate", en: controller.hasSelection, fn:function(){ controller.duplicateSelection() }},
                                {ic:"🗑", tip:"Delete", en: controller.hasSelection, fn:function(){ controller.deleteSelection() }, danger:true}
                            ]
                            delegate: IconBtn { icon: modelData.ic; tip: modelData.tip; enabled: modelData.en; danger: modelData.danger || false; onClicked: modelData.fn() }
                        }

                        IconBtn { icon: "⇅"; tip: "Sort channels"; visible: controller.mode === 0; onClicked: sortChannelsMenu.popup() }

                        Item { Layout.fillWidth: true }

                        // Search
                        Rectangle {
                            Layout.preferredWidth: s(340); height: s(36); radius: s(10)
                            color: root.cPanelAlt; border.color: searchField.activeFocus ? root.cAccent : root.cBorderSoft
                            Behavior on border.color { ColorAnimation { duration: 150 } }
                            RowLayout {
                                anchors.fill: parent; anchors.leftMargin: s(10); anchors.rightMargin: s(10); spacing: s(6)
                                Label { text: "⌕"; color: root.cMuted; font.pixelSize: s(14) }
                                TextField {
                                    id: searchField
                                    Layout.fillWidth: true; Layout.fillHeight: true
                                    placeholderText: "Search name, provider, frequency..."
                                    text: controller.searchText
                                    onTextEdited: controller.setSearchText(text)
                                    background: null; color: root.cText; font.pixelSize: s(12)
                                    verticalAlignment: Text.AlignVCenter
                                }
                                Label { visible: searchField.text.length > 0; text: "✕"; color: clearMa.containsMouse ? root.cDanger : root.cMuted; font.pixelSize: s(12)
                                    MouseArea { id: clearMa; anchors.fill: parent; anchors.margins: -4; hoverEnabled: true; onClicked: { searchField.text=""; controller.setSearchText("") } } }
                            }
                        }

                        Pill { text: String(controller.visibleCount) + " rows"; tint: root.cAccent }
                    }

                    // Table header
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: s(38)
                        radius: s(10)
                        color: root.cPanelAlt
                        border.color: root.cBorderSoft
                        clip: true

                        Flickable {
                            id: headerFlick
                            anchors.fill: parent
                            contentWidth: root.tableContentWidth
                            contentHeight: height
                            clip: true
                            interactive: false
                            contentX: tableView.contentX

                            Row {
                                id: headerRow
                                height: parent.height
                                width: root.tableContentWidth

                                Repeater {
                                    id: headerRepeater
                                    model: root.colLabels
                                    delegate: Rectangle {
                                        id: hdrCell
                                        width: root.colW(index, root.colLabels, root.tableAvailableWidth)
                                        height: headerRow.height
                                        color: headerMouse.containsMouse ? root.cHover : "transparent"
                                        radius: s(8)
                                        property int colIndex: index
                                        readonly property bool sorted: controller.sortColumn === colIndex

                                        Rectangle {
                                            visible: sorted
                                            anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom
                                            anchors.leftMargin: s(6); anchors.rightMargin: s(6)
                                            height: s(2); radius: 1
                                            gradient: Gradient { orientation: Gradient.Horizontal; GradientStop { position:0; color: root.cAccent } GradientStop { position:1; color: root.cAccent2 } }
                                        }

                                        Row {
                                            anchors.left: parent.left; anchors.leftMargin: s(10); anchors.right: resizeHandle.left
                                            anchors.verticalCenter: parent.verticalCenter; spacing: s(4)
                                            Label { text: modelData; color: sorted ? root.cAccent : root.cMuted; font.pixelSize: s(11); font.bold: true; elide: Text.ElideRight }
                                            Label { visible: sorted; text: controller.sortOrder === 0 ? "▲" : "▼"; color: root.cAccent; font.pixelSize: s(9) }
                                        }

                                        MouseArea { id: headerMouse; anchors.fill: parent; anchors.rightMargin: s(8); hoverEnabled: true; onClicked: controller.sortByColumn(colIndex) }

                                        Rectangle {
                                            id: resizeHandle
                                            width: s(8); anchors.right: parent.right; anchors.top: parent.top; anchors.bottom: parent.bottom
                                            color: "transparent"
                                            Rectangle { anchors.centerIn: parent; width: 1; height: parent.height - s(12); color: resizeMa.containsMouse || resizeMa.pressed ? root.cAccent : root.cBorderSoft }
                                            MouseArea {
                                                id: resizeMa; anchors.fill: parent; anchors.margins: -2
                                                hoverEnabled: true; cursorShape: Qt.SplitHCursor
                                                property real startX: 0; property real startW: 0
                                                onPressed: (mouse) => { startX = resizeMa.mapToItem(headerRow, mouse.x, 0).x; startW = hdrCell.width }
                                                onPositionChanged: (mouse) => {
                                                    if (!pressed) return
                                                    var cur = resizeMa.mapToItem(headerRow, mouse.x, 0).x
                                                    root.setColW(colIndex, startW + (cur - startX))
                                                }
                                                onDoubleClicked: root.clearColW(colIndex)
                                                ToolTip.visible: containsMouse
                                                ToolTip.text: "Drag to resize · double-click to reset"
                                                ToolTip.delay: 700
                                            }
                                        }
                                        Behavior on color { ColorAnimation { duration: 120 } }
                                    }
                                }
                            }
                        }
                    }

                    // Table body
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.minimumHeight: s(220)
                        radius: s(12)
                        color: Qt.rgba(root.cPanel.r, root.cPanel.g, root.cPanel.b, 0.72)
                        border.color: root.cBorderSoft
                        clip: true

                        ListView {
                            id: tableView
                            anchors.fill: parent
                            anchors.margins: s(4)
                            clip: true
                            model: controller.tableModel
                            spacing: s(2)
                            boundsBehavior: Flickable.StopAtBounds
                            reuseItems: false
                            currentIndex: -1
                            property int selAnchor: -1
                            readonly property real pageStep: Math.max(1, Math.floor(height / s(38)))
                            focus: true
                            activeFocusOnTab: true
                            flickableDirection: Flickable.HorizontalAndVerticalFlick
                            contentWidth: root.tableContentWidth
                            onActiveFocusChanged: if (activeFocus && currentIndex < 0 && count > 0) {
                                currentIndex = 0; selAnchor = 0; controller.selectRows([0])
                            }

                            ScrollBar.vertical: ScrollBar { id: vbar; policy: ScrollBar.AlwaysOn; minimumSize: 0.05; active: true }
                            ScrollBar.horizontal: ScrollBar { id: hbar; policy: tableView.contentWidth > tableView.width + 2 ? ScrollBar.AlwaysOn : ScrollBar.AsNeeded; minimumSize: 0.1 }

                            // Move the current row and keep the viewport in sync. With
                            // extend == true the selection grows from the anchor row to
                            // the new row (Shift+Arrow), otherwise only the new row is
                            // selected and becomes the fresh anchor.
                            function moveSel(delta, extend) {
                                if (count <= 0) return
                                var base = currentIndex < 0 ? firstSelectedRow() : currentIndex
                                if (base < 0) base = 0
                                var next = Math.max(0, Math.min(count - 1, base + delta))
                                if (next === currentIndex && !extend) return
                                currentIndex = next
                                if (extend && selAnchor >= 0) {
                                    var lo = Math.min(selAnchor, next)
                                    var hi = Math.max(selAnchor, next)
                                    var rows = []
                                    for (var i = lo; i <= hi; i++) rows.push(i)
                                    controller.selectRows(rows)
                                } else {
                                    selAnchor = next
                                    controller.selectRows([next])
                                }
                                currentIndex = next
                                positionViewAtIndex(next, ListView.Contain)
                            }
                            function selectAt(index, extend) {
                                if (count <= 0) return
                                var next = Math.max(0, Math.min(count - 1, index))
                                currentIndex = next
                                if (extend && selAnchor >= 0) {
                                    var lo = Math.min(selAnchor, next)
                                    var hi = Math.max(selAnchor, next)
                                    var rows = []
                                    for (var i = lo; i <= hi; i++) rows.push(i)
                                    controller.selectRows(rows)
                                } else {
                                    selAnchor = next
                                    controller.selectRows([next])
                                }
                                currentIndex = next
                                positionViewAtIndex(next, ListView.Contain)
                            }
                            function scrollHorizontal(delta) {
                                contentX = Math.max(0, Math.min(contentWidth - width, contentX + delta))
                            }
                            Keys.onPressed: (event) => {
                                var shift = (event.modifiers & Qt.ShiftModifier) !== 0
                                var ctrl = (event.modifiers & Qt.ControlModifier) !== 0
                                if (event.key === Qt.Key_Up) { moveSel(-1, shift); event.accepted = true }
                                else if (event.key === Qt.Key_Down) { moveSel(1, shift); event.accepted = true }
                                else if (event.key === Qt.Key_PageUp) { moveSel(-pageStep, shift); event.accepted = true }
                                else if (event.key === Qt.Key_PageDown) { moveSel(pageStep, shift); event.accepted = true }
                                else if (event.key === Qt.Key_Home) {
                                    if (ctrl) { contentX = 0 }
                                    else { selectAt(0, shift); positionViewAtBeginning() }
                                    event.accepted = true
                                } else if (event.key === Qt.Key_End) {
                                    if (ctrl) { contentX = Math.max(0, contentWidth - width) }
                                    else { selectAt(count - 1, shift); positionViewAtEnd() }
                                    event.accepted = true
                                } else if (event.key === Qt.Key_Left) {
                                    scrollHorizontal(shift ? -s(160) : -s(48)); event.accepted = true
                                } else if (event.key === Qt.Key_Right) {
                                    scrollHorizontal(shift ? s(160) : s(48)); event.accepted = true
                                } else if (event.key === Qt.Key_Space) {
                                    if (currentIndex >= 0 && currentIndex < count)
                                        controller.selectRows([currentIndex])
                                    event.accepted = true
                                } else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
                                    root.openEdit(); event.accepted = true
                                }
                            }
                            Keys.onReleased: (event) => {
                                if (event.key === Qt.Key_Up || event.key === Qt.Key_Down
                                        || event.key === Qt.Key_PageUp || event.key === Qt.Key_PageDown
                                        || event.key === Qt.Key_Home || event.key === Qt.Key_End) {
                                    root.dataRev++
                                }
                            }

                            delegate: Rectangle {
                                id: rowDelegate
                                required property int index
                                property int rowIndex: index
                                width: root.tableContentWidth
                                height: s(36)
                                radius: s(8)
                                property bool selected: { root.dataRev; return controller.isRowSelected(rowIndex) }
                                property bool hovered: rowMouse.containsMouse

                                color: selected ? root.cSelected : (hovered ? root.cHover : (rowIndex % 2 === 0 ? "transparent" : Qt.rgba(root.cPanelAlt.r, root.cPanelAlt.g, root.cPanelAlt.b, 0.45)))
                                border.color: selected ? root.cAccent : "transparent"
                                border.width: selected ? 1 : 0

                                Rectangle {
                                    visible: rowDelegate.selected
                                    width: s(3); height: parent.height - s(10); radius: 2
                                    anchors.left: parent.left; anchors.leftMargin: s(2); anchors.verticalCenter: parent.verticalCenter
                                    color: root.cAccent
                                }

                                Row {
                                    anchors.fill: parent
                                    Repeater {
                                        model: root.colLabels.length
                                        delegate: Item {
                                            property int colIndex: index
                                            width: root.colW(colIndex, root.colLabels, root.tableAvailableWidth)
                                            height: rowDelegate.height
                                            Label {
                                                anchors.fill: parent
                                                verticalAlignment: Text.AlignVCenter
                                                leftPadding: s(8); rightPadding: s(4)
                                                text: { root.dataRev; return root.cell(rowDelegate.rowIndex, colIndex) }
                                                color: root.cText
                                                font.pixelSize: s(12)
                                                elide: Text.ElideRight
                                                wrapMode: Text.NoWrap
                                            }
                                        }
                                    }
                                }

                                MouseArea {
                                    id: rowMouse
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    acceptedButtons: Qt.LeftButton | Qt.RightButton
                                    onClicked: (mouse) => {
                                        tableView.forceActiveFocus()
                                        var row = rowDelegate.rowIndex
                                        if (mouse.button === Qt.RightButton) {
                                            if (!controller.isRowSelected(row)) {
                                                tableView.selAnchor = row
                                                controller.selectRows([row])
                                            }
                                            tableView.currentIndex = row
                                            root.dataRev++
                                            rowMenu.popup()
                                            return
                                        }
                                        if ((mouse.modifiers & Qt.ShiftModifier) !== 0 && tableView.selAnchor >= 0) {
                                            var lo = Math.min(tableView.selAnchor, row)
                                            var hi = Math.max(tableView.selAnchor, row)
                                            var rows = []
                                            for (var i = lo; i <= hi; i++) rows.push(i)
                                            controller.selectRows(rows)
                                        } else {
                                            tableView.selAnchor = row
                                            controller.selectRows([row])
                                        }
                                        tableView.currentIndex = row
                                        root.dataRev++
                                    }
                                    onDoubleClicked: {
                                        tableView.forceActiveFocus()
                                        tableView.selAnchor = rowDelegate.rowIndex
                                        controller.selectRows([rowDelegate.rowIndex])
                                        tableView.currentIndex = rowDelegate.rowIndex
                                        root.openEdit()
                                    }
                                }
                            }

                            Label {
                                anchors.centerIn: parent
                                visible: tableView.count === 0
                                text: "No entries match the current filter"
                                color: root.cMuted; font.pixelSize: s(13)
                            }
                        }
                    }

                    // Inspector splitter
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: s(8)
                        radius: s(4)
                        color: inspectorSplitMa.containsMouse || inspectorSplitMa.pressed ? Qt.rgba(root.cAccent.r, root.cAccent.g, root.cAccent.b, 0.18) : "transparent"
                        Rectangle { anchors.centerIn: parent; width: s(42); height: s(2); radius: 1; color: inspectorSplitMa.containsMouse || inspectorSplitMa.pressed ? root.cAccent : root.cBorderSoft }
                        MouseArea {
                            id: inspectorSplitMa
                            anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.SplitVCursor
                            property real startY: 0; property real startH: 0
                            onPressed: (mouse) => { startY = mapToItem(root.contentItem, 0, mouse.y).y; startH = inspectorPanel.Layout.preferredHeight }
                            onPositionChanged: (mouse) => {
                                if (!pressed) return
                                var cur = mapToItem(root.contentItem, 0, mouse.y).y
                                controller.setInspectorHeight((startH - (cur - startY)) / ui)
                            }
                        }
                    }

                    // Summary / inspector panel
                    Rectangle {
                        id: inspectorPanel
                        Layout.fillWidth: true
                        Layout.preferredHeight: Math.max(s(120), Math.min(s(520), controller.inspectorHeight * ui))
                        Layout.minimumHeight: s(120)
                        Layout.maximumHeight: s(520)
                        radius: s(12)
                        color: root.cPanelAlt
                        border.color: root.cBorderSoft
                        clip: true

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: s(12)
                            spacing: s(8)

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: s(8)
                                Rectangle {
                                    width: s(6); height: s(6); radius: 3; color: root.cAccent
                                    SequentialAnimation on opacity { loops: Animation.Infinite; NumberAnimation { to: 0.3; duration: 900 } NumberAnimation { to: 1.0; duration: 900 } }
                                }
                                SectionLabel { text: "DETAILS INSPECTOR" }
                                Item { Layout.fillWidth: true }
                                Pill { visible: controller.hasSelection; text: "Selected"; tint: root.cAccent2 }
                            }

                            Rectangle { Layout.fillWidth: true; height: 1; color: root.cBorderSoft }

                            Label {
                                visible: inspectorRepeater.count === 0
                                text: "Select a row to inspect channel, transponder, or satellite details."
                                color: root.cMuted; font.pixelSize: s(12)
                                Layout.fillWidth: true; Layout.fillHeight: true
                                verticalAlignment: Text.AlignVCenter
                            }

                            Flickable {
                                id: inspectorFlick
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                visible: inspectorRepeater.count > 0
                                clip: true
                                contentWidth: inspectorGrid.implicitWidth
                                contentHeight: inspectorGrid.implicitHeight
                                boundsBehavior: Flickable.StopAtBounds
                                ScrollBar.horizontal: ScrollBar { policy: ScrollBar.AsNeeded; minimumSize: 0.1 }
                                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded; minimumSize: 0.2 }

                                Grid {
                                    id: inspectorGrid
                                    rows: 2
                                    rowSpacing: s(6)
                                    columnSpacing: s(6)
                                    flow: Grid.LeftToRight

                                    Repeater {
                                        id: inspectorRepeater
                                        function refresh() {
                                            var row = firstSelectedRow()
                                            if (row < 0) { model = []; return }
                                            var obj = controller.rowDetails(row)
                                            var priority = (controller.mode === 0)
                                                ? ["Name","Provider","Freq","SR","FEC","Pol","SatIndex","TPIndex","SID","PmtPID","VideoPID","PcrPID","TVType","VideoType","CA","Lock","Skip","Hide","t2miPg","t2miPlpId","t2miPayloadPid","Index"]
                                                : (controller.mode === 1)
                                                    ? ["Freq","SR","FEC","Pol","SatIndex","plsNumber","msTp","msIsid","tsnTp","tsnId","Index"]
                                                    : ["Name","Index"]
                                            var out = []
                                            var seen = {}
                                            for (var i = 0; i < priority.length; i++) {
                                                var k = priority[i]
                                                if (obj[k] !== undefined) { out.push({key: k, value: String(obj[k])}); seen[k] = true }
                                            }
                                            for (var k2 in obj) {
                                                if (seen[k2] || k2 === "type" || k2 === "Type") continue
                                                out.push({key: k2, value: String(obj[k2])})
                                            }
                                            model = out
                                        }
                                        model: []
                                        delegate: Rectangle {
                                            width: Math.max(s(96), Math.min(s(220), detailCol.implicitWidth + s(18)))
                                            height: s(42)
                                            radius: s(8)
                                            color: root.cPanelAlt
                                            border.color: index === 0 ? Qt.rgba(root.cAccent.r, root.cAccent.g, root.cAccent.b, 0.35) : root.cBorderSoft

                                            Column {
                                                id: detailCol
                                                anchors.left: parent.left; anchors.right: parent.right
                                                anchors.leftMargin: s(8); anchors.rightMargin: s(8)
                                                anchors.verticalCenter: parent.verticalCenter
                                                spacing: s(1)
                                                Label { text: modelData.key; color: index === 0 ? root.cAccent : root.cMuted; font.pixelSize: s(8); font.bold: true; font.letterSpacing: 0.4; elide: Text.ElideRight; width: parent.width }
                                                Label { text: modelData.value; color: root.cText; font.pixelSize: s(11); elide: Text.ElideRight; width: parent.width }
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

    // ── Frameless window resize handles ─────────────────────────────
    MouseArea {
        width: s(5); anchors.left: parent.left; anchors.top: parent.top; anchors.bottom: parent.bottom
        visible: !root.windowMaximized; z: 5000; cursorShape: Qt.SizeHorCursor
        onPressed: root.startSystemResize(Qt.LeftEdge)
    }
    MouseArea {
        width: s(5); anchors.right: parent.right; anchors.top: parent.top; anchors.bottom: parent.bottom
        visible: !root.windowMaximized; z: 5000; cursorShape: Qt.SizeHorCursor
        onPressed: root.startSystemResize(Qt.RightEdge)
    }
    MouseArea {
        height: s(5); anchors.top: parent.top; anchors.left: parent.left; anchors.right: parent.right
        visible: !root.windowMaximized; z: 5000; cursorShape: Qt.SizeVerCursor
        onPressed: root.startSystemResize(Qt.TopEdge)
    }
    MouseArea {
        height: s(5); anchors.bottom: parent.bottom; anchors.left: parent.left; anchors.right: parent.right
        visible: !root.windowMaximized; z: 5000; cursorShape: Qt.SizeVerCursor
        onPressed: root.startSystemResize(Qt.BottomEdge)
    }
    MouseArea {
        width: s(9); height: s(9); anchors.left: parent.left; anchors.top: parent.top
        visible: !root.windowMaximized; z: 5001; cursorShape: Qt.SizeFDiagCursor
        onPressed: root.startSystemResize(Qt.LeftEdge | Qt.TopEdge)
    }
    MouseArea {
        width: s(9); height: s(9); anchors.right: parent.right; anchors.top: parent.top
        visible: !root.windowMaximized; z: 5001; cursorShape: Qt.SizeBDiagCursor
        onPressed: root.startSystemResize(Qt.RightEdge | Qt.TopEdge)
    }
    MouseArea {
        width: s(9); height: s(9); anchors.left: parent.left; anchors.bottom: parent.bottom
        visible: !root.windowMaximized; z: 5001; cursorShape: Qt.SizeBDiagCursor
        onPressed: root.startSystemResize(Qt.LeftEdge | Qt.BottomEdge)
    }
    MouseArea {
        width: s(9); height: s(9); anchors.right: parent.right; anchors.bottom: parent.bottom
        visible: !root.windowMaximized; z: 5001; cursorShape: Qt.SizeFDiagCursor
        onPressed: root.startSystemResize(Qt.RightEdge | Qt.BottomEdge)
    }

    // ── Drop, shortcuts, connections ───────────────────────────────
    DropArea {
        anchors.fill: parent
        keys: ["text/uri-list"]
        onDropped: (drop) => {
            if (drop.hasUrls && drop.urls.length > 0) {
                var u = drop.urls[0].toString()
                if (u.startsWith("file://")) u = u.substring(7)
                controller.openFile(u)
            }
        }
        Rectangle {
            anchors.fill: parent; color: "#300a84ff"; visible: parent.containsDrag
            Label { anchors.centerIn: parent; text: "Drop CHL file to open"; color: "white"; font.pixelSize: s(28); font.bold: true }
        }
    }

    Shortcut { sequences: [StandardKey.Open]; onActivated: openDialog.open() }
    Shortcut { sequences: [StandardKey.Save]; onActivated: controller.filePath ? controller.saveFile("") : saveAsDialog.open() }
    Shortcut { sequence: "Ctrl+Shift+S"; onActivated: saveAsDialog.open() }
    Shortcut { sequences: [StandardKey.Undo]; onActivated: controller.undo() }
    Shortcut { sequences: [StandardKey.Redo]; onActivated: controller.redo() }
    Shortcut { sequences: [StandardKey.Delete]; onActivated: controller.deleteSelection() }
    Shortcut { sequence: "Ctrl+D"; onActivated: controller.duplicateSelection() }
    Shortcut { sequence: "Ctrl+N"; onActivated: controller.newFile() }
    Shortcut { sequence: "Ctrl+F"; onActivated: searchField.forceActiveFocus() }
    Shortcut { sequence: "Ctrl+E"; onActivated: exportDialog.open() }
    Shortcut { sequence: "F5"; onActivated: controller.reload() }
    Shortcut { sequence: "Ctrl+A"; onActivated: controller.selectAll() }

    Connections {
        target: controller
        function onCountsChanged() { categoryList.model = controller.categories(); tableView.forceLayout(); inspectorRepeater.refresh() }
        function onModeChanged() { root.colLabels = controller.columnLabels(); categoryList.model = controller.categories(); inspectorRepeater.refresh() }
        function onCategoryChanged() { categoryList.model = controller.categories(); inspectorRepeater.refresh() }
        function onModelChanged() {
            root.colLabels = controller.columnLabels()
            tableView.model = controller.tableModel
            tableView.selAnchor = -1
            tableView.currentIndex = -1
            tableView.forceLayout()
            inspectorRepeater.refresh()
        }
        function onSelectionChanged() {
            var r = root.firstSelectedRow()
            // Keep the keyboard cursor on the row the user actually moved to;
            // only fall back to the first selected row when the cursor is not
            // part of the current (possibly Shift-extended) selection.
            if (r >= 0 && (tableView.currentIndex < 0 || !controller.isRowSelected(tableView.currentIndex)))
                tableView.currentIndex = r
            inspectorRepeater.refresh()
        }
        function onTabsChanged() { tabRepeater.model = controller.tabs() }
        function onFilePathChanged() { tabRepeater.model = controller.tabs() }
    }
}
