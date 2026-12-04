#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p build
QTINC="${QT6_INCLUDE:-vendor/qt6/usr/include/x86_64-linux-gnu/qt6}"
QT_LIBS="${QT6_LIBS:-/usr/lib/x86_64-linux-gnu}"
MOC="${MOC:-vendor/qt6/usr/lib/qt6/libexec/moc}"
FLAGS="-std=c++17 -fPIC -O1 -I$QTINC -I$QTINC/QtCore -I$QTINC/QtGui -I$QTINC/QtWidgets -I$QTINC/QtQml -I$QTINC/QtQuick -I$QTINC/QtQuickControls2 -I$QTINC/QtNetwork -I. -Isrc"
"$MOC" -DQT_NO_DEBUG -I$QTINC -I$QTINC/QtCore -I$QTINC/QtGui -I$QTINC/QtQml -I$QTINC/QtQuick src/qmlcontroller.h -o build/moc_qmlcontroller.cpp
OBJS=()
for source in src/json.cpp src/chl.cpp src/theme_stub.cpp src/model.cpp src/qmlcontroller.cpp build/moc_qmlcontroller.cpp src/main_qml.cpp; do
  name=$(basename "$source" .cpp)
  g++ $FLAGS -c "$source" -o "build/${name}.o"
  OBJS+=("build/${name}.o")
done
g++ "${OBJS[@]}" -o build/chmax-editor-qml -L/usr/lib/x86_64-linux-gnu -Wl,-rpath,/usr/lib/x86_64-linux-gnu \
  -l:libQt6QuickControls2.so.6 -l:libQt6Quick.so.6 -l:libQt6Qml.so.6 -l:libQt6Network.so.6 -l:libQt6Gui.so.6 -l:libQt6Widgets.so.6 -l:libQt6Core.so.6
chmod +x build/chmax-editor-qml
echo "Built build/chmax-editor-qml"
# Also build byte-exact self-test tool (no Qt Quick needed)
g++ $FLAGS -std=c++17 -fPIC -O1 -I$QTINC -I$QTINC/QtCore -I$QTINC/QtGui -I. -Isrc \
  core_test.cpp src/json.cpp src/chl.cpp -o build/core_test -L/usr/lib/x86_64-linux-gnu -Wl,-rpath,/usr/lib/x86_64-linux-gnu \
  -l:libQt6Core.so.6
chmod +x build/core_test
echo "Built build/chmax-editor-qml and build/core_test"
