/****************************************************************************
** Meta object code from reading C++ file 'qmlcontroller.h'
**
** Created by: The Qt Meta Object Compiler version 69 (Qt 6.10.2)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../src/qmlcontroller.h"
#include <QtCore/qmetatype.h>

#include <QtCore/qtmochelpers.h>

#include <memory>


#include <QtCore/qxptype_traits.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'qmlcontroller.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 69
#error "This file was generated using the moc from 6.10.2. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

#ifndef Q_CONSTINIT
#define Q_CONSTINIT
#endif

QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
QT_WARNING_DISABLE_GCC("-Wuseless-cast")
namespace {
struct qt_meta_tag_ZN13QmlControllerE_t {};
} // unnamed namespace

template <> constexpr inline auto QmlController::qt_create_metaobjectdata<qt_meta_tag_ZN13QmlControllerE_t>()
{
    namespace QMC = QtMocConstants;
    QtMocHelpers::StringRefStorage qt_stringData {
        "QmlController",
        "filePathChanged",
        "",
        "modeChanged",
        "windowGeometryChanged",
        "layoutChanged",
        "categoryChanged",
        "searchTextChanged",
        "sortChanged",
        "darkChanged",
        "uiScaleChanged",
        "countsChanged",
        "statusChanged",
        "selectionChanged",
        "undoChanged",
        "tabsChanged",
        "modelChanged",
        "errorOccurred",
        "message",
        "openFile",
        "path",
        "saveFile",
        "newFile",
        "closeTab",
        "index",
        "setActiveTab",
        "setMode",
        "mode",
        "setCategory",
        "category",
        "setSearchText",
        "text",
        "setDark",
        "dark",
        "setUiScale",
        "scale",
        "sortByColumn",
        "column",
        "selectRows",
        "QVariantList",
        "rows",
        "deleteSelection",
        "duplicateSelection",
        "undo",
        "redo",
        "renumber",
        "columnLabels",
        "cellText",
        "row",
        "rowDetails",
        "QVariantMap",
        "objectForEdit",
        "transponderDetails",
        "tabs",
        "isRowSelected",
        "satellites",
        "allTransponders",
        "addChannel",
        "addSatellite",
        "addTransponder",
        "addFavorite",
        "applyObjectEdit",
        "fields",
        "setFlag",
        "key",
        "value",
        "moveSelection",
        "delta",
        "exportCsv",
        "openFileDialog",
        "saveFileDialog",
        "exportFileDialog",
        "validate",
        "reload",
        "t2miSummaryMap",
        "setMultistream",
        "tpIndex",
        "plsNumber",
        "msTp",
        "msIsid",
        "tsnTp",
        "tsnId",
        "setT2mi",
        "pg",
        "plp",
        "pid",
        "enable",
        "allOnTransponder",
        "categories",
        "selectAll",
        "rebuild",
        "updateStatus",
        "saveWindowGeometry",
        "x",
        "y",
        "width",
        "height",
        "maximized",
        "setSidebarWidth",
        "setInspectorHeight",
        "moveSatellite",
        "satIndex",
        "sortSatellites",
        "sortChannels",
        "filePath",
        "fileName",
        "searchText",
        "sortColumn",
        "sortOrder",
        "uiScale",
        "totalCount",
        "visibleCount",
        "statusText",
        "hasSelection",
        "tableModel",
        "QAbstractItemModel*",
        "canUndo",
        "canRedo",
        "windowX",
        "windowY",
        "windowWidth",
        "windowHeight",
        "windowMaximized",
        "sidebarWidth",
        "inspectorHeight"
    };

    QtMocHelpers::UintData qt_methods {
        // Signal 'filePathChanged'
        QtMocHelpers::SignalData<void()>(1, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'modeChanged'
        QtMocHelpers::SignalData<void()>(3, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'windowGeometryChanged'
        QtMocHelpers::SignalData<void()>(4, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'layoutChanged'
        QtMocHelpers::SignalData<void()>(5, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'categoryChanged'
        QtMocHelpers::SignalData<void()>(6, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'searchTextChanged'
        QtMocHelpers::SignalData<void()>(7, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'sortChanged'
        QtMocHelpers::SignalData<void()>(8, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'darkChanged'
        QtMocHelpers::SignalData<void()>(9, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'uiScaleChanged'
        QtMocHelpers::SignalData<void()>(10, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'countsChanged'
        QtMocHelpers::SignalData<void()>(11, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'statusChanged'
        QtMocHelpers::SignalData<void()>(12, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'selectionChanged'
        QtMocHelpers::SignalData<void()>(13, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'undoChanged'
        QtMocHelpers::SignalData<void()>(14, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'tabsChanged'
        QtMocHelpers::SignalData<void()>(15, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'modelChanged'
        QtMocHelpers::SignalData<void()>(16, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'errorOccurred'
        QtMocHelpers::SignalData<void(const QString &)>(17, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QString, 18 },
        }}),
        // Method 'openFile'
        QtMocHelpers::MethodData<bool(const QString &)>(19, 2, QMC::AccessPublic, QMetaType::Bool, {{
            { QMetaType::QString, 20 },
        }}),
        // Method 'saveFile'
        QtMocHelpers::MethodData<bool(const QString &)>(21, 2, QMC::AccessPublic, QMetaType::Bool, {{
            { QMetaType::QString, 20 },
        }}),
        // Method 'saveFile'
        QtMocHelpers::MethodData<bool()>(21, 2, QMC::AccessPublic | QMC::MethodCloned, QMetaType::Bool),
        // Method 'newFile'
        QtMocHelpers::MethodData<void()>(22, 2, QMC::AccessPublic, QMetaType::Void),
        // Method 'closeTab'
        QtMocHelpers::MethodData<void(int)>(23, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Int, 24 },
        }}),
        // Method 'closeTab'
        QtMocHelpers::MethodData<void()>(23, 2, QMC::AccessPublic | QMC::MethodCloned, QMetaType::Void),
        // Method 'setActiveTab'
        QtMocHelpers::MethodData<void(int)>(25, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Int, 24 },
        }}),
        // Method 'setMode'
        QtMocHelpers::MethodData<void(int)>(26, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Int, 27 },
        }}),
        // Method 'setCategory'
        QtMocHelpers::MethodData<void(const QString &)>(28, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QString, 29 },
        }}),
        // Method 'setSearchText'
        QtMocHelpers::MethodData<void(const QString &)>(30, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QString, 31 },
        }}),
        // Method 'setDark'
        QtMocHelpers::MethodData<void(bool)>(32, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Bool, 33 },
        }}),
        // Method 'setUiScale'
        QtMocHelpers::MethodData<void(double)>(34, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Double, 35 },
        }}),
        // Method 'sortByColumn'
        QtMocHelpers::MethodData<void(int)>(36, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Int, 37 },
        }}),
        // Method 'selectRows'
        QtMocHelpers::MethodData<void(const QVariantList &)>(38, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 39, 40 },
        }}),
        // Method 'deleteSelection'
        QtMocHelpers::MethodData<void()>(41, 2, QMC::AccessPublic, QMetaType::Void),
        // Method 'duplicateSelection'
        QtMocHelpers::MethodData<void()>(42, 2, QMC::AccessPublic, QMetaType::Void),
        // Method 'undo'
        QtMocHelpers::MethodData<void()>(43, 2, QMC::AccessPublic, QMetaType::Void),
        // Method 'redo'
        QtMocHelpers::MethodData<void()>(44, 2, QMC::AccessPublic, QMetaType::Void),
        // Method 'renumber'
        QtMocHelpers::MethodData<void()>(45, 2, QMC::AccessPublic, QMetaType::Void),
        // Method 'columnLabels'
        QtMocHelpers::MethodData<QVariantList()>(46, 2, QMC::AccessPublic, 0x80000000 | 39),
        // Method 'cellText'
        QtMocHelpers::MethodData<QString(int, int)>(47, 2, QMC::AccessPublic, QMetaType::QString, {{
            { QMetaType::Int, 48 }, { QMetaType::Int, 37 },
        }}),
        // Method 'rowDetails'
        QtMocHelpers::MethodData<QVariantMap(int)>(49, 2, QMC::AccessPublic, 0x80000000 | 50, {{
            { QMetaType::Int, 48 },
        }}),
        // Method 'objectForEdit'
        QtMocHelpers::MethodData<QVariantMap(int)>(51, 2, QMC::AccessPublic, 0x80000000 | 50, {{
            { QMetaType::Int, 48 },
        }}),
        // Method 'transponderDetails'
        QtMocHelpers::MethodData<QVariantMap(int)>(52, 2, QMC::AccessPublic, 0x80000000 | 50, {{
            { QMetaType::Int, 24 },
        }}),
        // Method 'tabs'
        QtMocHelpers::MethodData<QVariantList()>(53, 2, QMC::AccessPublic, 0x80000000 | 39),
        // Method 'isRowSelected'
        QtMocHelpers::MethodData<bool(int)>(54, 2, QMC::AccessPublic, QMetaType::Bool, {{
            { QMetaType::Int, 48 },
        }}),
        // Method 'satellites'
        QtMocHelpers::MethodData<QVariantList()>(55, 2, QMC::AccessPublic, 0x80000000 | 39),
        // Method 'allTransponders'
        QtMocHelpers::MethodData<QVariantList()>(56, 2, QMC::AccessPublic, 0x80000000 | 39),
        // Method 'addChannel'
        QtMocHelpers::MethodData<void()>(57, 2, QMC::AccessPublic, QMetaType::Void),
        // Method 'addSatellite'
        QtMocHelpers::MethodData<void()>(58, 2, QMC::AccessPublic, QMetaType::Void),
        // Method 'addTransponder'
        QtMocHelpers::MethodData<void()>(59, 2, QMC::AccessPublic, QMetaType::Void),
        // Method 'addFavorite'
        QtMocHelpers::MethodData<void()>(60, 2, QMC::AccessPublic, QMetaType::Void),
        // Method 'applyObjectEdit'
        QtMocHelpers::MethodData<bool(int, const QVariantMap &)>(61, 2, QMC::AccessPublic, QMetaType::Bool, {{
            { QMetaType::Int, 48 }, { 0x80000000 | 50, 62 },
        }}),
        // Method 'setFlag'
        QtMocHelpers::MethodData<void(const QString &, int)>(63, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QString, 64 }, { QMetaType::Int, 65 },
        }}),
        // Method 'moveSelection'
        QtMocHelpers::MethodData<void(int)>(66, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Int, 67 },
        }}),
        // Method 'exportCsv'
        QtMocHelpers::MethodData<bool(const QString &)>(68, 2, QMC::AccessPublic, QMetaType::Bool, {{
            { QMetaType::QString, 20 },
        }}),
        // Method 'openFileDialog'
        QtMocHelpers::MethodData<QString()>(69, 2, QMC::AccessPublic, QMetaType::QString),
        // Method 'saveFileDialog'
        QtMocHelpers::MethodData<QString()>(70, 2, QMC::AccessPublic, QMetaType::QString),
        // Method 'exportFileDialog'
        QtMocHelpers::MethodData<QString()>(71, 2, QMC::AccessPublic, QMetaType::QString),
        // Method 'validate'
        QtMocHelpers::MethodData<QString()>(72, 2, QMC::AccessPublic, QMetaType::QString),
        // Method 'reload'
        QtMocHelpers::MethodData<void()>(73, 2, QMC::AccessPublic, QMetaType::Void),
        // Method 't2miSummaryMap'
        QtMocHelpers::MethodData<QVariantMap()>(74, 2, QMC::AccessPublic, 0x80000000 | 50),
        // Method 'setMultistream'
        QtMocHelpers::MethodData<void(int, int, int, int, int, int)>(75, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Int, 76 }, { QMetaType::Int, 77 }, { QMetaType::Int, 78 }, { QMetaType::Int, 79 },
            { QMetaType::Int, 80 }, { QMetaType::Int, 81 },
        }}),
        // Method 'setT2mi'
        QtMocHelpers::MethodData<void(int, int, int, int, bool, bool)>(82, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Int, 76 }, { QMetaType::Int, 83 }, { QMetaType::Int, 84 }, { QMetaType::Int, 85 },
            { QMetaType::Bool, 86 }, { QMetaType::Bool, 87 },
        }}),
        // Method 'categories'
        QtMocHelpers::MethodData<QVariantList()>(88, 2, QMC::AccessPublic, 0x80000000 | 39),
        // Method 'selectAll'
        QtMocHelpers::MethodData<void()>(89, 2, QMC::AccessPublic, QMetaType::Void),
        // Method 'rebuild'
        QtMocHelpers::MethodData<void()>(90, 2, QMC::AccessPublic, QMetaType::Void),
        // Method 'updateStatus'
        QtMocHelpers::MethodData<void()>(91, 2, QMC::AccessPublic, QMetaType::Void),
        // Method 'saveWindowGeometry'
        QtMocHelpers::MethodData<void(int, int, int, int, bool)>(92, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Int, 93 }, { QMetaType::Int, 94 }, { QMetaType::Int, 95 }, { QMetaType::Int, 96 },
            { QMetaType::Bool, 97 },
        }}),
        // Method 'setSidebarWidth'
        QtMocHelpers::MethodData<void(double)>(98, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Double, 95 },
        }}),
        // Method 'setInspectorHeight'
        QtMocHelpers::MethodData<void(double)>(99, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Double, 96 },
        }}),
        // Method 'moveSatellite'
        QtMocHelpers::MethodData<void(int, int)>(100, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Int, 101 }, { QMetaType::Int, 67 },
        }}),
        // Method 'sortSatellites'
        QtMocHelpers::MethodData<void(const QString &)>(102, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QString, 27 },
        }}),
        // Method 'sortChannels'
        QtMocHelpers::MethodData<void(const QString &)>(103, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QString, 27 },
        }}),
    };
    QtMocHelpers::UintData qt_properties {
        // property 'filePath'
        QtMocHelpers::PropertyData<QString>(104, QMetaType::QString, QMC::DefaultPropertyFlags, 0),
        // property 'fileName'
        QtMocHelpers::PropertyData<QString>(105, QMetaType::QString, QMC::DefaultPropertyFlags, 0),
        // property 'mode'
        QtMocHelpers::PropertyData<int>(27, QMetaType::Int, QMC::DefaultPropertyFlags | QMC::Writable | QMC::StdCppSet, 1),
        // property 'category'
        QtMocHelpers::PropertyData<QString>(29, QMetaType::QString, QMC::DefaultPropertyFlags | QMC::Writable | QMC::StdCppSet, 4),
        // property 'searchText'
        QtMocHelpers::PropertyData<QString>(106, QMetaType::QString, QMC::DefaultPropertyFlags | QMC::Writable | QMC::StdCppSet, 5),
        // property 'sortColumn'
        QtMocHelpers::PropertyData<int>(107, QMetaType::Int, QMC::DefaultPropertyFlags, 6),
        // property 'sortOrder'
        QtMocHelpers::PropertyData<int>(108, QMetaType::Int, QMC::DefaultPropertyFlags, 6),
        // property 'dark'
        QtMocHelpers::PropertyData<bool>(33, QMetaType::Bool, QMC::DefaultPropertyFlags | QMC::Writable | QMC::StdCppSet, 7),
        // property 'uiScale'
        QtMocHelpers::PropertyData<double>(109, QMetaType::Double, QMC::DefaultPropertyFlags | QMC::Writable | QMC::StdCppSet, 8),
        // property 'totalCount'
        QtMocHelpers::PropertyData<int>(110, QMetaType::Int, QMC::DefaultPropertyFlags, 9),
        // property 'visibleCount'
        QtMocHelpers::PropertyData<int>(111, QMetaType::Int, QMC::DefaultPropertyFlags, 9),
        // property 'statusText'
        QtMocHelpers::PropertyData<QString>(112, QMetaType::QString, QMC::DefaultPropertyFlags, 10),
        // property 'hasSelection'
        QtMocHelpers::PropertyData<bool>(113, QMetaType::Bool, QMC::DefaultPropertyFlags, 11),
        // property 'tableModel'
        QtMocHelpers::PropertyData<QAbstractItemModel*>(114, 0x80000000 | 115, QMC::DefaultPropertyFlags | QMC::EnumOrFlag, 14),
        // property 'canUndo'
        QtMocHelpers::PropertyData<bool>(116, QMetaType::Bool, QMC::DefaultPropertyFlags, 12),
        // property 'canRedo'
        QtMocHelpers::PropertyData<bool>(117, QMetaType::Bool, QMC::DefaultPropertyFlags, 12),
        // property 'windowX'
        QtMocHelpers::PropertyData<int>(118, QMetaType::Int, QMC::DefaultPropertyFlags, 2),
        // property 'windowY'
        QtMocHelpers::PropertyData<int>(119, QMetaType::Int, QMC::DefaultPropertyFlags, 2),
        // property 'windowWidth'
        QtMocHelpers::PropertyData<int>(120, QMetaType::Int, QMC::DefaultPropertyFlags, 2),
        // property 'windowHeight'
        QtMocHelpers::PropertyData<int>(121, QMetaType::Int, QMC::DefaultPropertyFlags, 2),
        // property 'windowMaximized'
        QtMocHelpers::PropertyData<bool>(122, QMetaType::Bool, QMC::DefaultPropertyFlags, 2),
        // property 'sidebarWidth'
        QtMocHelpers::PropertyData<double>(123, QMetaType::Double, QMC::DefaultPropertyFlags | QMC::Writable | QMC::StdCppSet, 3),
        // property 'inspectorHeight'
        QtMocHelpers::PropertyData<double>(124, QMetaType::Double, QMC::DefaultPropertyFlags | QMC::Writable | QMC::StdCppSet, 3),
    };
    QtMocHelpers::UintData qt_enums {
    };
    return QtMocHelpers::metaObjectData<QmlController, qt_meta_tag_ZN13QmlControllerE_t>(QMC::MetaObjectFlag{}, qt_stringData,
            qt_methods, qt_properties, qt_enums);
}
Q_CONSTINIT const QMetaObject QmlController::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN13QmlControllerE_t>.stringdata,
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN13QmlControllerE_t>.data,
    qt_static_metacall,
    nullptr,
    qt_staticMetaObjectRelocatingContent<qt_meta_tag_ZN13QmlControllerE_t>.metaTypes,
    nullptr
} };

void QmlController::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    auto *_t = static_cast<QmlController *>(_o);
    if (_c == QMetaObject::InvokeMetaMethod) {
        switch (_id) {
        case 0: _t->filePathChanged(); break;
        case 1: _t->modeChanged(); break;
        case 2: _t->windowGeometryChanged(); break;
        case 3: _t->layoutChanged(); break;
        case 4: _t->categoryChanged(); break;
        case 5: _t->searchTextChanged(); break;
        case 6: _t->sortChanged(); break;
        case 7: _t->darkChanged(); break;
        case 8: _t->uiScaleChanged(); break;
        case 9: _t->countsChanged(); break;
        case 10: _t->statusChanged(); break;
        case 11: _t->selectionChanged(); break;
        case 12: _t->undoChanged(); break;
        case 13: _t->tabsChanged(); break;
        case 14: _t->modelChanged(); break;
        case 15: _t->errorOccurred((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1]))); break;
        case 16: { bool _r = _t->openFile((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1])));
            if (_a[0]) *reinterpret_cast<bool*>(_a[0]) = std::move(_r); }  break;
        case 17: { bool _r = _t->saveFile((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1])));
            if (_a[0]) *reinterpret_cast<bool*>(_a[0]) = std::move(_r); }  break;
        case 18: { bool _r = _t->saveFile();
            if (_a[0]) *reinterpret_cast<bool*>(_a[0]) = std::move(_r); }  break;
        case 19: _t->newFile(); break;
        case 20: _t->closeTab((*reinterpret_cast<std::add_pointer_t<int>>(_a[1]))); break;
        case 21: _t->closeTab(); break;
        case 22: _t->setActiveTab((*reinterpret_cast<std::add_pointer_t<int>>(_a[1]))); break;
        case 23: _t->setMode((*reinterpret_cast<std::add_pointer_t<int>>(_a[1]))); break;
        case 24: _t->setCategory((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1]))); break;
        case 25: _t->setSearchText((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1]))); break;
        case 26: _t->setDark((*reinterpret_cast<std::add_pointer_t<bool>>(_a[1]))); break;
        case 27: _t->setUiScale((*reinterpret_cast<std::add_pointer_t<double>>(_a[1]))); break;
        case 28: _t->sortByColumn((*reinterpret_cast<std::add_pointer_t<int>>(_a[1]))); break;
        case 29: _t->selectRows((*reinterpret_cast<std::add_pointer_t<QVariantList>>(_a[1]))); break;
        case 30: _t->deleteSelection(); break;
        case 31: _t->duplicateSelection(); break;
        case 32: _t->undo(); break;
        case 33: _t->redo(); break;
        case 34: _t->renumber(); break;
        case 35: { QVariantList _r = _t->columnLabels();
            if (_a[0]) *reinterpret_cast<QVariantList*>(_a[0]) = std::move(_r); }  break;
        case 36: { QString _r = _t->cellText((*reinterpret_cast<std::add_pointer_t<int>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<int>>(_a[2])));
            if (_a[0]) *reinterpret_cast<QString*>(_a[0]) = std::move(_r); }  break;
        case 37: { QVariantMap _r = _t->rowDetails((*reinterpret_cast<std::add_pointer_t<int>>(_a[1])));
            if (_a[0]) *reinterpret_cast<QVariantMap*>(_a[0]) = std::move(_r); }  break;
        case 38: { QVariantMap _r = _t->objectForEdit((*reinterpret_cast<std::add_pointer_t<int>>(_a[1])));
            if (_a[0]) *reinterpret_cast<QVariantMap*>(_a[0]) = std::move(_r); }  break;
        case 39: { QVariantMap _r = _t->transponderDetails((*reinterpret_cast<std::add_pointer_t<int>>(_a[1])));
            if (_a[0]) *reinterpret_cast<QVariantMap*>(_a[0]) = std::move(_r); }  break;
        case 40: { QVariantList _r = _t->tabs();
            if (_a[0]) *reinterpret_cast<QVariantList*>(_a[0]) = std::move(_r); }  break;
        case 41: { bool _r = _t->isRowSelected((*reinterpret_cast<std::add_pointer_t<int>>(_a[1])));
            if (_a[0]) *reinterpret_cast<bool*>(_a[0]) = std::move(_r); }  break;
        case 42: { QVariantList _r = _t->satellites();
            if (_a[0]) *reinterpret_cast<QVariantList*>(_a[0]) = std::move(_r); }  break;
        case 43: { QVariantList _r = _t->allTransponders();
            if (_a[0]) *reinterpret_cast<QVariantList*>(_a[0]) = std::move(_r); }  break;
        case 44: _t->addChannel(); break;
        case 45: _t->addSatellite(); break;
        case 46: _t->addTransponder(); break;
        case 47: _t->addFavorite(); break;
        case 48: { bool _r = _t->applyObjectEdit((*reinterpret_cast<std::add_pointer_t<int>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QVariantMap>>(_a[2])));
            if (_a[0]) *reinterpret_cast<bool*>(_a[0]) = std::move(_r); }  break;
        case 49: _t->setFlag((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<int>>(_a[2]))); break;
        case 50: _t->moveSelection((*reinterpret_cast<std::add_pointer_t<int>>(_a[1]))); break;
        case 51: { bool _r = _t->exportCsv((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1])));
            if (_a[0]) *reinterpret_cast<bool*>(_a[0]) = std::move(_r); }  break;
        case 52: { QString _r = _t->openFileDialog();
            if (_a[0]) *reinterpret_cast<QString*>(_a[0]) = std::move(_r); }  break;
        case 53: { QString _r = _t->saveFileDialog();
            if (_a[0]) *reinterpret_cast<QString*>(_a[0]) = std::move(_r); }  break;
        case 54: { QString _r = _t->exportFileDialog();
            if (_a[0]) *reinterpret_cast<QString*>(_a[0]) = std::move(_r); }  break;
        case 55: { QString _r = _t->validate();
            if (_a[0]) *reinterpret_cast<QString*>(_a[0]) = std::move(_r); }  break;
        case 56: _t->reload(); break;
        case 57: { QVariantMap _r = _t->t2miSummaryMap();
            if (_a[0]) *reinterpret_cast<QVariantMap*>(_a[0]) = std::move(_r); }  break;
        case 58: _t->setMultistream((*reinterpret_cast<std::add_pointer_t<int>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<int>>(_a[2])),(*reinterpret_cast<std::add_pointer_t<int>>(_a[3])),(*reinterpret_cast<std::add_pointer_t<int>>(_a[4])),(*reinterpret_cast<std::add_pointer_t<int>>(_a[5])),(*reinterpret_cast<std::add_pointer_t<int>>(_a[6]))); break;
        case 59: _t->setT2mi((*reinterpret_cast<std::add_pointer_t<int>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<int>>(_a[2])),(*reinterpret_cast<std::add_pointer_t<int>>(_a[3])),(*reinterpret_cast<std::add_pointer_t<int>>(_a[4])),(*reinterpret_cast<std::add_pointer_t<bool>>(_a[5])),(*reinterpret_cast<std::add_pointer_t<bool>>(_a[6]))); break;
        case 60: { QVariantList _r = _t->categories();
            if (_a[0]) *reinterpret_cast<QVariantList*>(_a[0]) = std::move(_r); }  break;
        case 61: _t->selectAll(); break;
        case 62: _t->rebuild(); break;
        case 63: _t->updateStatus(); break;
        case 64: _t->saveWindowGeometry((*reinterpret_cast<std::add_pointer_t<int>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<int>>(_a[2])),(*reinterpret_cast<std::add_pointer_t<int>>(_a[3])),(*reinterpret_cast<std::add_pointer_t<int>>(_a[4])),(*reinterpret_cast<std::add_pointer_t<bool>>(_a[5]))); break;
        case 65: _t->setSidebarWidth((*reinterpret_cast<std::add_pointer_t<double>>(_a[1]))); break;
        case 66: _t->setInspectorHeight((*reinterpret_cast<std::add_pointer_t<double>>(_a[1]))); break;
        case 67: _t->moveSatellite((*reinterpret_cast<std::add_pointer_t<int>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<int>>(_a[2]))); break;
        case 68: _t->sortSatellites((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1]))); break;
        case 69: _t->sortChannels((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1]))); break;
        default: ;
        }
    }
    if (_c == QMetaObject::IndexOfMethod) {
        if (QtMocHelpers::indexOfMethod<void (QmlController::*)()>(_a, &QmlController::filePathChanged, 0))
            return;
        if (QtMocHelpers::indexOfMethod<void (QmlController::*)()>(_a, &QmlController::modeChanged, 1))
            return;
        if (QtMocHelpers::indexOfMethod<void (QmlController::*)()>(_a, &QmlController::windowGeometryChanged, 2))
            return;
        if (QtMocHelpers::indexOfMethod<void (QmlController::*)()>(_a, &QmlController::layoutChanged, 3))
            return;
        if (QtMocHelpers::indexOfMethod<void (QmlController::*)()>(_a, &QmlController::categoryChanged, 4))
            return;
        if (QtMocHelpers::indexOfMethod<void (QmlController::*)()>(_a, &QmlController::searchTextChanged, 5))
            return;
        if (QtMocHelpers::indexOfMethod<void (QmlController::*)()>(_a, &QmlController::sortChanged, 6))
            return;
        if (QtMocHelpers::indexOfMethod<void (QmlController::*)()>(_a, &QmlController::darkChanged, 7))
            return;
        if (QtMocHelpers::indexOfMethod<void (QmlController::*)()>(_a, &QmlController::uiScaleChanged, 8))
            return;
        if (QtMocHelpers::indexOfMethod<void (QmlController::*)()>(_a, &QmlController::countsChanged, 9))
            return;
        if (QtMocHelpers::indexOfMethod<void (QmlController::*)()>(_a, &QmlController::statusChanged, 10))
            return;
        if (QtMocHelpers::indexOfMethod<void (QmlController::*)()>(_a, &QmlController::selectionChanged, 11))
            return;
        if (QtMocHelpers::indexOfMethod<void (QmlController::*)()>(_a, &QmlController::undoChanged, 12))
            return;
        if (QtMocHelpers::indexOfMethod<void (QmlController::*)()>(_a, &QmlController::tabsChanged, 13))
            return;
        if (QtMocHelpers::indexOfMethod<void (QmlController::*)()>(_a, &QmlController::modelChanged, 14))
            return;
        if (QtMocHelpers::indexOfMethod<void (QmlController::*)(const QString & )>(_a, &QmlController::errorOccurred, 15))
            return;
    }
    if (_c == QMetaObject::RegisterPropertyMetaType) {
        switch (_id) {
        default: *reinterpret_cast<int*>(_a[0]) = -1; break;
        case 13:
            *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< QAbstractItemModel* >(); break;
        }
    }
    if (_c == QMetaObject::ReadProperty) {
        void *_v = _a[0];
        switch (_id) {
        case 0: *reinterpret_cast<QString*>(_v) = _t->filePath(); break;
        case 1: *reinterpret_cast<QString*>(_v) = _t->fileName(); break;
        case 2: *reinterpret_cast<int*>(_v) = _t->mode(); break;
        case 3: *reinterpret_cast<QString*>(_v) = _t->category(); break;
        case 4: *reinterpret_cast<QString*>(_v) = _t->searchText(); break;
        case 5: *reinterpret_cast<int*>(_v) = _t->sortColumn(); break;
        case 6: *reinterpret_cast<int*>(_v) = _t->sortOrder(); break;
        case 7: *reinterpret_cast<bool*>(_v) = _t->dark(); break;
        case 8: *reinterpret_cast<double*>(_v) = _t->uiScale(); break;
        case 9: *reinterpret_cast<int*>(_v) = _t->totalCount(); break;
        case 10: *reinterpret_cast<int*>(_v) = _t->visibleCount(); break;
        case 11: *reinterpret_cast<QString*>(_v) = _t->statusText(); break;
        case 12: *reinterpret_cast<bool*>(_v) = _t->hasSelection(); break;
        case 13: *reinterpret_cast<QAbstractItemModel**>(_v) = _t->tableModelObj(); break;
        case 14: *reinterpret_cast<bool*>(_v) = _t->canUndo(); break;
        case 15: *reinterpret_cast<bool*>(_v) = _t->canRedo(); break;
        case 16: *reinterpret_cast<int*>(_v) = _t->windowX(); break;
        case 17: *reinterpret_cast<int*>(_v) = _t->windowY(); break;
        case 18: *reinterpret_cast<int*>(_v) = _t->windowWidth(); break;
        case 19: *reinterpret_cast<int*>(_v) = _t->windowHeight(); break;
        case 20: *reinterpret_cast<bool*>(_v) = _t->windowMaximized(); break;
        case 21: *reinterpret_cast<double*>(_v) = _t->sidebarWidth(); break;
        case 22: *reinterpret_cast<double*>(_v) = _t->inspectorHeight(); break;
        default: break;
        }
    }
    if (_c == QMetaObject::WriteProperty) {
        void *_v = _a[0];
        switch (_id) {
        case 2: _t->setMode(*reinterpret_cast<int*>(_v)); break;
        case 3: _t->setCategory(*reinterpret_cast<QString*>(_v)); break;
        case 4: _t->setSearchText(*reinterpret_cast<QString*>(_v)); break;
        case 7: _t->setDark(*reinterpret_cast<bool*>(_v)); break;
        case 8: _t->setUiScale(*reinterpret_cast<double*>(_v)); break;
        case 21: _t->setSidebarWidth(*reinterpret_cast<double*>(_v)); break;
        case 22: _t->setInspectorHeight(*reinterpret_cast<double*>(_v)); break;
        default: break;
        }
    }
}

const QMetaObject *QmlController::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *QmlController::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_staticMetaObjectStaticContent<qt_meta_tag_ZN13QmlControllerE_t>.strings))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int QmlController::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 70)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 70;
    }
    if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 70)
            *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType();
        _id -= 70;
    }
    if (_c == QMetaObject::ReadProperty || _c == QMetaObject::WriteProperty
            || _c == QMetaObject::ResetProperty || _c == QMetaObject::BindableProperty
            || _c == QMetaObject::RegisterPropertyMetaType) {
        qt_static_metacall(this, _c, _id, _a);
        _id -= 23;
    }
    return _id;
}

// SIGNAL 0
void QmlController::filePathChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 0, nullptr);
}

// SIGNAL 1
void QmlController::modeChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 1, nullptr);
}

// SIGNAL 2
void QmlController::windowGeometryChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 2, nullptr);
}

// SIGNAL 3
void QmlController::layoutChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 3, nullptr);
}

// SIGNAL 4
void QmlController::categoryChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 4, nullptr);
}

// SIGNAL 5
void QmlController::searchTextChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 5, nullptr);
}

// SIGNAL 6
void QmlController::sortChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 6, nullptr);
}

// SIGNAL 7
void QmlController::darkChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 7, nullptr);
}

// SIGNAL 8
void QmlController::uiScaleChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 8, nullptr);
}

// SIGNAL 9
void QmlController::countsChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 9, nullptr);
}

// SIGNAL 10
void QmlController::statusChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 10, nullptr);
}

// SIGNAL 11
void QmlController::selectionChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 11, nullptr);
}

// SIGNAL 12
void QmlController::undoChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 12, nullptr);
}

// SIGNAL 13
void QmlController::tabsChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 13, nullptr);
}

// SIGNAL 14
void QmlController::modelChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 14, nullptr);
}

// SIGNAL 15
void QmlController::errorOccurred(const QString & _t1)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 15, nullptr, _t1);
}
QT_WARNING_POP
