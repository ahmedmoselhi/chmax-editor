import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Window

ApplicationWindow {
    id: root
    width: 1500
    height: 960
    minimumWidth: 1100
    minimumHeight: 720
    visible: true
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

    function colW(index, totalWidth, labels) {
        var k = String(controller.mode) + ":" + index
        if (colWidths[k] !== undefined && isFinite(colWidths[k]) && colWidths[k] > 40) return colWidths[k]
        var n = labels && labels.length ? labels.length : 1
        var base = (totalWidth !== undefined && totalWidth !== null && isFinite(totalWidth) && totalWidth > 0) ? totalWidth : (tableView.width > 0 ? tableView.width : 1200)
        var w = base / Math.max(1, n)
        return Math.max(s(80), isFinite(w) ? w : s(100))
    }
    function cell(row, col) {
        var v = controller.cellText(row, col)
        return v === undefined || v === null ? "" : String(v)
    }
    function setColW(index, w) {
        var k = String(controller.mode) + ":" + index
        var cw = Object.assign({}, colWidths)
        cw[k] = Math.max(s(60), w)
        colWidths = cw
    }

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
        return 1.0
    }

    function columnWidth(index, totalWidth, labels) {
        var totalW = 0
        for (var i = 0; i < labels.length; i++) totalW += columnWeight(labels[i])
        var w = totalWidth * columnWeight(labels[index]) / Math.max(1, totalW)
        return Math.max(s(72), w)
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
        var key = String(tpIndex)
        return map[key] || {count:0, plp:[], pids:[]}
    }

    function selectedT2MI() {
        var row = firstSelectedRow()
        if (row < 0 || controller.mode !== 0) return null
        var obj = controller.objectForEdit(row)
        var tp = obj["TPIndex"]
        if (tp === undefined || tp === null) return null
        var tpIndex = parseInt(tp)
        if (isNaN(tpIndex)) return null
        var summary = t2miSummary(tpIndex)
        return {tpIndex: tpIndex, summary: summary}
    }

    function applyT2MI() {
        var row = firstSelectedRow()
        if (row < 0) { t2miDialog.close(); return }
        var obj = controller.objectForEdit(row)
        var tpIndex = obj["TPIndex"]
        if (tpIndex === undefined) { t2miDialog.close(); return }
        var rows = []
        for (var i = 0; i < tableView.count; i++) rows.push(i)
        var count = 0
        for (var j = 0; j < rows.length; j++) {
            var r = rows[j]
            var o = controller.objectForEdit(r)
            if (String(o["TPIndex"]) !== String(tpIndex)) continue
            o["IsT2MI"] = t2miEnable.checked ? 1 : 0
            o["PLP"] = parseInt(plpField.text || "0")
            o["T2MI_PID"] = parseInt(pidField.text || "4096")
            controller.applyObjectEdit(r, o)
            count += 1
        }
        console.log("Applied T2-MI to " + count + " channel(s) on TP " + tpIndex)
        t2miDialog.close()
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
        MenuItem { text: "Move Up"; onTriggered: controller.moveSelection(-1) }
        MenuItem { text: "Move Down"; onTriggered: controller.moveSelection(1) }
    }

    Dialog {
        id: validateDialog
        property string text: ""
        title: "Validation"
        modal: true; standardButtons: Dialog.Ok
        width: Math.min(root.width * 0.7, 720)
        anchors.centerIn: Overlay.overlay
        contentItem: ScrollView { implicitHeight: 320; TextArea { text: validateDialog.text; readOnly: true; wrapMode: Text.Wrap; color: root.cText; background: Rectangle { color: root.cPanelAlt; radius: s(8) } } }
    }

    // ── Edit dialogs (compact modern) ──────────────────────────────
    component GlassDialog: Dialog {
        modal: true
        anchors.centerIn: Overlay.overlay
        standardButtons: Dialog.Ok | Dialog.Cancel
        background: Rectangle {
            radius: s(14); color: root.cPanel; border.color: root.cBorder
            Rectangle { anchors.fill: parent; radius: parent.radius; color: root.cGlass }
        }
        header: Rectangle {
            implicitHeight: s(44); color: "transparent"
            Label { anchors.left: parent.left; anchors.leftMargin: s(18); anchors.verticalCenter: parent.verticalCenter; text: parent.parent.title; color: root.cText; font.pixelSize: s(15); font.bold: true }
        }
    }

    Dialog {
        id: editDialog
        modal: true
        anchors.centerIn: Overlay.overlay
        width: Math.min(root.width * 0.6, 720)
        title: controller.mode === 0 ? "Edit Channel" : controller.mode === 1 ? "Edit Transponder" : "Edit Favourite"
        standardButtons: Dialog.Ok | Dialog.Cancel
        onAccepted: root.applyEdit()
        background: Rectangle { radius: s(14); color: root.cPanel; border.color: root.cBorder }
        property var editKeys: []
        onOpened: { editKeys = Object.keys(root.editObj || {}); editLoader.active = true }
        onClosed: { editLoader.active = false; editKeys = [] }
        contentItem: Loader {
            id: editLoader
            active: false
            sourceComponent: ScrollView {
                implicitHeight: Math.min(root.height * 0.65, 520)
                clip: true
                ListView {
                    model: editDialog.editKeys
                    spacing: s(6)
                    boundsBehavior: Flickable.StopAtBounds
                    delegate: RowLayout {
                        width: ListView.view.width
                        spacing: s(10)
                        property string k: modelData
                        Label { text: k; color: root.cMuted; Layout.preferredWidth: s(170); font.pixelSize: s(12); elide: Text.ElideRight }
                        TextField {
                            Layout.fillWidth: true
                            text: String((root.editObj || {})[k] ?? "")
                            onTextEdited: { var o = Object.assign({}, root.editObj); o[k] = text; root.editObj = o }
                            color: root.cText; font.pixelSize: s(12)
                            background: Rectangle { radius: s(8); color: root.cPanelAlt; border.color: parent.activeFocus ? root.cAccent : root.cBorderSoft }
                        }
                    }
                }
            }
        }
    }

    GlassDialog {
        id: satDialog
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

    Dialog {
        id: t2miDialog
        title: "T2-MI Parameters"
        modal: true; standardButtons: Dialog.Ok | Dialog.Cancel
        anchors.centerIn: Overlay.overlay
        width: Math.min(root.width * 0.45, 520)
        onAccepted: root.applyT2MI()
        background: Rectangle { radius: s(14); color: root.cPanel; border.color: root.cBorder }
        contentItem: GridLayout {
            columns: 2; columnSpacing: s(12); rowSpacing: s(10)
            Label { text: "Enable T2-MI"; color: root.cMuted } CheckBox { id: t2miEnable; checked: false }
            Label { text: "PLP"; color: root.cMuted } TextField { id: plpField; text: "0"; Layout.fillWidth: true; color: root.cText; background: Rectangle { radius:s(8); color:root.cPanelAlt; border.color: parent.activeFocus?root.cAccent:root.cBorderSoft } }
            Label { text: "PID"; color: root.cMuted } TextField { id: pidField; text: "4096"; Layout.fillWidth: true; color: root.cText; background: Rectangle { radius:s(8); color:root.cPanelAlt; border.color: parent.activeFocus?root.cAccent:root.cBorderSoft } }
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

    // ── Main layout ────────────────────────────────────────────────
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: s(10)
        spacing: s(10)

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

                // Brand
                Rectangle {
                    width: s(36); height: s(36); radius: s(10)
                    gradient: Gradient { GradientStop { position:0; color: root.cAccent } GradientStop { position:1; color: root.cAccent2 } }
                    Label { anchors.centerIn: parent; text: "◈"; color: "white"; font.pixelSize: s(18); font.bold: true }
                }
                ColumnLayout {
                    spacing: 0
                    Label { text: "CHMax Studio"; color: root.cText; font.pixelSize: s(16); font.bold: true }
                    Label { text: controller.fileName.length ? controller.filePath : "No file loaded"; color: root.cMuted; font.pixelSize: s(10); elide: Text.ElideMiddle; Layout.maximumWidth: s(360) }
                }

                Rectangle { width: 1; Layout.fillHeight: true; Layout.topMargin: s(10); Layout.bottomMargin: s(10); color: root.cBorder }

                IconBtn { icon: "📂"; tip: "Open (Ctrl+O)"; onClicked: root.openWithSystemDialog() }
                IconBtn { icon: "💾"; tip: "Save (Ctrl+S)"; onClicked: controller.filePath ? controller.saveFile("") : saveAsDialog.open() }
                IconBtn { icon: "📝"; tip: "Save As"; onClicked: root.saveAsWithSystemDialog() }
                IconBtn { icon: "＋"; tip: "Add"; active: false; onClicked: addMenu.open() }

                Rectangle { width: 1; Layout.fillHeight: true; Layout.topMargin: s(10); Layout.bottomMargin: s(10); color: root.cBorder }

                IconBtn { icon: "↶"; tip: "Undo"; enabled: controller.canUndo; onClicked: controller.undo() }
                IconBtn { icon: "↷"; tip: "Redo"; enabled: controller.canRedo; onClicked: controller.redo() }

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
            Layout.preferredHeight: s(42)
            visible: true
            RowLayout {
                anchors.fill: parent; anchors.leftMargin: s(8); anchors.rightMargin: s(8); spacing: s(4)
                Repeater {
                    id: tabRepeater
                    model: controller.tabs()
                    delegate: Rectangle {
                        property bool active: modelData.active
                        Layout.preferredHeight: s(30)
                        Layout.preferredWidth: tabLabel.implicitWidth + s(40)
                        radius: s(8)
                        color: active ? Qt.rgba(root.cAccent.r, root.cAccent.g, root.cAccent.b, 0.14) : (tabMa.containsMouse ? root.cHover : "transparent")
                        border.color: active ? Qt.rgba(root.cAccent.r, root.cAccent.g, root.cAccent.b, 0.35) : "transparent"
                        Behavior on color { ColorAnimation { duration: 120 } }
                        RowLayout {
                            anchors.fill: parent; anchors.leftMargin: s(10); anchors.rightMargin: s(6)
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
                Layout.preferredWidth: s(280)
                Layout.fillHeight: true
                clip: true

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: s(12)
                    spacing: s(10)

                    RowLayout {
                        Layout.fillWidth: true
                        SectionLabel { text: "LIBRARY" }
                        Item { Layout.fillWidth: true }
                        Pill { text: String(controller.visibleCount) + " / " + String(controller.totalCount); tint: root.cAccent }
                    }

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
                            MouseArea { id: catMouse; anchors.fill: parent; hoverEnabled: true; onClicked: controller.setCategory(modelData.key) }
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
                            contentWidth: headerRow.width
                            contentHeight: height
                            clip: true
                            interactive: false
                            contentX: tableView.contentX

                            Row {
                                id: headerRow
                                height: parent.height
                                property real colsWidth: {
                                    var labels = root.colLabels
                                    var _cw = root.colWidths
                                    var tw = tableView.width > 0 ? tableView.width : 1200
                                    var sum = 0
                                    for (var i = 0; i < labels.length; i++) sum += root.colW(i, tw, labels)
                                    return Math.max(tw, sum)
                                }
                                width: colsWidth

                                Repeater {
                                    id: headerRepeater
                                    model: root.colLabels
                                    delegate: Rectangle {
                                        id: hdrCell
                                        width: root.colW(index, headerRow.colsWidth, root.colLabels)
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
                            focus: true
                            activeFocusOnTab: true
                            flickableDirection: Flickable.HorizontalAndVerticalFlick
                            contentWidth: Math.max(width, headerRow.colsWidth)
                            onActiveFocusChanged: if (activeFocus && currentIndex < 0 && count > 0) { currentIndex = 0; controller.selectRows([0]) }

                            ScrollBar.vertical: ScrollBar { id: vbar; policy: ScrollBar.AlwaysOn; minimumSize: 0.05; active: true }
                            ScrollBar.horizontal: ScrollBar { id: hbar; policy: tableView.contentWidth > tableView.width + 2 ? ScrollBar.AlwaysOn : ScrollBar.AsNeeded; minimumSize: 0.1 }

                            function moveSel(delta) {
                                if (count <= 0) return
                                var base = currentIndex < 0 ? firstSelectedRow() : currentIndex
                                if (base < 0) base = 0
                                var next = Math.max(0, Math.min(count - 1, base + delta))
                                currentIndex = next
                                controller.selectRows([next])
                                positionViewAtIndex(next, ListView.Contain)
                            }
                            Keys.onPressed: (event) => {
                                if (event.key === Qt.Key_Up) { moveSel(-1); event.accepted = true }
                                else if (event.key === Qt.Key_Down) { moveSel(1); event.accepted = true }
                                else if (event.key === Qt.Key_Home) { if (count>0){ currentIndex=0; controller.selectRows([0]); positionViewAtBeginning() } event.accepted=true }
                                else if (event.key === Qt.Key_End) { if (count>0){ currentIndex=count-1; controller.selectRows([currentIndex]); positionViewAtEnd() } event.accepted=true }
                                else if (event.key === Qt.Key_PageUp) { moveSel(-12); event.accepted = true }
                                else if (event.key === Qt.Key_PageDown) { moveSel(12); event.accepted = true }
                                else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) { root.openEdit(); event.accepted = true }
                            }

                            delegate: Rectangle {
                                id: rowDelegate
                                required property int index
                                property int rowIndex: index
                                width: Math.max(tableView.width, headerRow.colsWidth)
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
                                    anchors.leftMargin: s(6)
                                    anchors.rightMargin: s(6)
                                    Repeater {
                                        model: root.colLabels.length
                                        delegate: Item {
                                            property int colIndex: index
                                            width: root.colW(colIndex, tableView.width, root.colLabels)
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
                                        controller.selectRows([rowDelegate.rowIndex])
                                        tableView.currentIndex = rowDelegate.rowIndex
                                        root.dataRev++
                                        if (mouse.button === Qt.RightButton) rowMenu.popup()
                                    }
                                    onDoubleClicked: {
                                        tableView.forceActiveFocus()
                                        controller.selectRows([rowDelegate.rowIndex])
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

                    // Summary / inspector panel
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: s(190)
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

                            ScrollView {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                visible: inspectorRepeater.count > 0
                                clip: true
                                ScrollBar.horizontal.policy: ScrollBar.AlwaysOff

                                Flow {
                                    width: parent.width
                                    spacing: s(8)

                                    Repeater {
                                        id: inspectorRepeater
                                        function refresh() {
                                            var row = firstSelectedRow()
                                            if (row < 0) { model = []; return }
                                            var obj = controller.rowDetails(row)
                                            var out = []
                                            for (var k in obj) out.push({key: k, value: String(obj[k])})
                                            model = out
                                        }
                                        model: []
                                        delegate: Rectangle {
                                            width: Math.max(s(180), Math.min(s(280), implicitW))
                                            property real implicitW: detailCol.implicitWidth + s(20)
                                            height: s(52)
                                            radius: s(10)
                                            color: root.cPanel
                                            border.color: root.cBorderSoft

                                            Column {
                                                id: detailCol
                                                anchors.left: parent.left; anchors.right: parent.right
                                                anchors.leftMargin: s(10); anchors.rightMargin: s(10)
                                                anchors.verticalCenter: parent.verticalCenter
                                                spacing: s(2)
                                                Label { text: modelData.key; color: root.cMuted; font.pixelSize: s(9); font.bold: true; font.letterSpacing: 0.5; elide: Text.ElideRight; width: parent.width }
                                                Label { text: modelData.value; color: root.cText; font.pixelSize: s(12); elide: Text.ElideRight; width: parent.width }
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
    Shortcut { sequence: StandardKey.Delete; onActivated: controller.deleteSelection() }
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
        function onModelChanged() { root.colLabels = controller.columnLabels(); tableView.model = controller.tableModel; tableView.forceLayout(); inspectorRepeater.refresh() }
        function onSelectionChanged() {
            var r = root.firstSelectedRow()
            if (r >= 0) tableView.currentIndex = r
            inspectorRepeater.refresh()
        }
        function onTabsChanged() { tabRepeater.model = controller.tabs() }
        function onFilePathChanged() { tabRepeater.model = controller.tabs() }
    }
}
