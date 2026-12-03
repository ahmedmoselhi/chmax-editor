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
        "categories",
        "selectAll",
        "rebuild",
        "updateStatus",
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
        "canRedo"
    };

    QtMocHelpers::UintData qt_methods {
        // Signal 'filePathChanged'
        QtMocHelpers::SignalData<void()>(1, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'modeChanged'
        QtMocHelpers::SignalData<void()>(3, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'categoryChanged'
        QtMocHelpers::SignalData<void()>(4, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'searchTextChanged'
        QtMocHelpers::SignalData<void()>(5, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'sortChanged'
        QtMocHelpers::SignalData<void()>(6, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'darkChanged'
        QtMocHelpers::SignalData<void()>(7, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'uiScaleChanged'
        QtMocHelpers::SignalData<void()>(8, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'countsChanged'
        QtMocHelpers::SignalData<void()>(9, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'statusChanged'
        QtMocHelpers::SignalData<void()>(10, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'selectionChanged'
        QtMocHelpers::SignalData<void()>(11, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'undoChanged'
        QtMocHelpers::SignalData<void()>(12, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'tabsChanged'
        QtMocHelpers::SignalData<void()>(13, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'modelChanged'
        QtMocHelpers::SignalData<void()>(14, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'errorOccurred'
        QtMocHelpers::SignalData<void(const QString &)>(15, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QString, 16 },
        }}),
        // Method 'openFile'
        QtMocHelpers::MethodData<bool(const QString &)>(17, 2, QMC::AccessPublic, QMetaType::Bool, {{
            { QMetaType::QString, 18 },
        }}),
        // Method 'saveFile'
        QtMocHelpers::MethodData<bool(const QString &)>(19, 2, QMC::AccessPublic, QMetaType::Bool, {{
            { QMetaType::QString, 18 },
        }}),
        // Method 'saveFile'
        QtMocHelpers::MethodData<bool()>(19, 2, QMC::AccessPublic | QMC::MethodCloned, QMetaType::Bool),
        // Method 'newFile'
        QtMocHelpers::MethodData<void()>(20, 2, QMC::AccessPublic, QMetaType::Void),
        // Method 'closeTab'
        QtMocHelpers::MethodData<void(int)>(21, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Int, 22 },
        }}),
        // Method 'closeTab'
        QtMocHelpers::MethodData<void()>(21, 2, QMC::AccessPublic | QMC::MethodCloned, QMetaType::Void),
        // Method 'setActiveTab'
        QtMocHelpers::MethodData<void(int)>(23, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Int, 22 },
        }}),
        // Method 'setMode'
        QtMocHelpers::MethodData<void(int)>(24, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Int, 25 },
        }}),
        // Method 'setCategory'
        QtMocHelpers::MethodData<void(const QString &)>(26, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QString, 27 },
        }}),
        // Method 'setSearchText'
        QtMocHelpers::MethodData<void(const QString &)>(28, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QString, 29 },
        }}),
        // Method 'setDark'
        QtMocHelpers::MethodData<void(bool)>(30, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Bool, 31 },
        }}),
        // Method 'setUiScale'
        QtMocHelpers::MethodData<void(double)>(32, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Double, 33 },
        }}),
        // Method 'sortByColumn'
        QtMocHelpers::MethodData<void(int)>(34, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Int, 35 },
        }}),
        // Method 'selectRows'
        QtMocHelpers::MethodData<void(const QVariantList &)>(36, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 37, 38 },
        }}),
        // Method 'deleteSelection'
        QtMocHelpers::MethodData<void()>(39, 2, QMC::AccessPublic, QMetaType::Void),
        // Method 'duplicateSelection'
        QtMocHelpers::MethodData<void()>(40, 2, QMC::AccessPublic, QMetaType::Void),
        // Method 'undo'
        QtMocHelpers::MethodData<void()>(41, 2, QMC::AccessPublic, QMetaType::Void),
        // Method 'redo'
        QtMocHelpers::MethodData<void()>(42, 2, QMC::AccessPublic, QMetaType::Void),
        // Method 'renumber'
        QtMocHelpers::MethodData<void()>(43, 2, QMC::AccessPublic, QMetaType::Void),
        // Method 'columnLabels'
        QtMocHelpers::MethodData<QVariantList()>(44, 2, QMC::AccessPublic, 0x80000000 | 37),
        // Method 'cellText'
        QtMocHelpers::MethodData<QString(int, int)>(45, 2, QMC::AccessPublic, QMetaType::QString, {{
            { QMetaType::Int, 46 }, { QMetaType::Int, 35 },
        }}),
        // Method 'rowDetails'
        QtMocHelpers::MethodData<QVariantMap(int)>(47, 2, QMC::AccessPublic, 0x80000000 | 48, {{
            { QMetaType::Int, 46 },
        }}),
        // Method 'objectForEdit'
        QtMocHelpers::MethodData<QVariantMap(int)>(49, 2, QMC::AccessPublic, 0x80000000 | 48, {{
            { QMetaType::Int, 46 },
        }}),
        // Method 'tabs'
        QtMocHelpers::MethodData<QVariantList()>(50, 2, QMC::AccessPublic, 0x80000000 | 37),
        // Method 'isRowSelected'
        QtMocHelpers::MethodData<bool(int)>(51, 2, QMC::AccessPublic, QMetaType::Bool, {{
            { QMetaType::Int, 46 },
        }}),
        // Method 'satellites'
        QtMocHelpers::MethodData<QVariantList()>(52, 2, QMC::AccessPublic, 0x80000000 | 37),
        // Method 'allTransponders'
        QtMocHelpers::MethodData<QVariantList()>(53, 2, QMC::AccessPublic, 0x80000000 | 37),
        // Method 'addChannel'
        QtMocHelpers::MethodData<void()>(54, 2, QMC::AccessPublic, QMetaType::Void),
        // Method 'addSatellite'
        QtMocHelpers::MethodData<void()>(55, 2, QMC::AccessPublic, QMetaType::Void),
        // Method 'addTransponder'
        QtMocHelpers::MethodData<void()>(56, 2, QMC::AccessPublic, QMetaType::Void),
        // Method 'addFavorite'
        QtMocHelpers::MethodData<void()>(57, 2, QMC::AccessPublic, QMetaType::Void),
        // Method 'applyObjectEdit'
        QtMocHelpers::MethodData<bool(int, const QVariantMap &)>(58, 2, QMC::AccessPublic, QMetaType::Bool, {{
            { QMetaType::Int, 46 }, { 0x80000000 | 48, 59 },
        }}),
        // Method 'setFlag'
        QtMocHelpers::MethodData<void(const QString &, int)>(60, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QString, 61 }, { QMetaType::Int, 62 },
        }}),
        // Method 'moveSelection'
        QtMocHelpers::MethodData<void(int)>(63, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Int, 64 },
        }}),
        // Method 'exportCsv'
        QtMocHelpers::MethodData<bool(const QString &)>(65, 2, QMC::AccessPublic, QMetaType::Bool, {{
            { QMetaType::QString, 18 },
        }}),
        // Method 'openFileDialog'
        QtMocHelpers::MethodData<QString()>(66, 2, QMC::AccessPublic, QMetaType::QString),
        // Method 'saveFileDialog'
        QtMocHelpers::MethodData<QString()>(67, 2, QMC::AccessPublic, QMetaType::QString),
        // Method 'exportFileDialog'
        QtMocHelpers::MethodData<QString()>(68, 2, QMC::AccessPublic, QMetaType::QString),
        // Method 'validate'
        QtMocHelpers::MethodData<QString()>(69, 2, QMC::AccessPublic, QMetaType::QString),
        // Method 'reload'
        QtMocHelpers::MethodData<void()>(70, 2, QMC::AccessPublic, QMetaType::Void),
        // Method 't2miSummaryMap'
        QtMocHelpers::MethodData<QVariantMap()>(71, 2, QMC::AccessPublic, 0x80000000 | 48),
        // Method 'categories'
        QtMocHelpers::MethodData<QVariantList()>(72, 2, QMC::AccessPublic, 0x80000000 | 37),
        // Method 'selectAll'
        QtMocHelpers::MethodData<void()>(73, 2, QMC::AccessPublic, QMetaType::Void),
        // Method 'rebuild'
        QtMocHelpers::MethodData<void()>(74, 2, QMC::AccessPublic, QMetaType::Void),
        // Method 'updateStatus'
        QtMocHelpers::MethodData<void()>(75, 2, QMC::AccessPublic, QMetaType::Void),
    };
    QtMocHelpers::UintData qt_properties {
        // property 'filePath'
        QtMocHelpers::PropertyData<QString>(76, QMetaType::QString, QMC::DefaultPropertyFlags, 0),
        // property 'fileName'
        QtMocHelpers::PropertyData<QString>(77, QMetaType::QString, QMC::DefaultPropertyFlags, 0),
        // property 'mode'
        QtMocHelpers::PropertyData<int>(25, QMetaType::Int, QMC::DefaultPropertyFlags | QMC::Writable | QMC::StdCppSet, 1),
        // property 'category'
        QtMocHelpers::PropertyData<QString>(27, QMetaType::QString, QMC::DefaultPropertyFlags | QMC::Writable | QMC::StdCppSet, 2),
        // property 'searchText'
        QtMocHelpers::PropertyData<QString>(78, QMetaType::QString, QMC::DefaultPropertyFlags | QMC::Writable | QMC::StdCppSet, 3),
        // property 'sortColumn'
        QtMocHelpers::PropertyData<int>(79, QMetaType::Int, QMC::DefaultPropertyFlags, 4),
        // property 'sortOrder'
        QtMocHelpers::PropertyData<int>(80, QMetaType::Int, QMC::DefaultPropertyFlags, 4),
        // property 'dark'
        QtMocHelpers::PropertyData<bool>(31, QMetaType::Bool, QMC::DefaultPropertyFlags | QMC::Writable | QMC::StdCppSet, 5),
        // property 'uiScale'
        QtMocHelpers::PropertyData<double>(81, QMetaType::Double, QMC::DefaultPropertyFlags | QMC::Writable | QMC::StdCppSet, 6),
        // property 'totalCount'
        QtMocHelpers::PropertyData<int>(82, QMetaType::Int, QMC::DefaultPropertyFlags, 7),
        // property 'visibleCount'
        QtMocHelpers::PropertyData<int>(83, QMetaType::Int, QMC::DefaultPropertyFlags, 7),
        // property 'statusText'
        QtMocHelpers::PropertyData<QString>(84, QMetaType::QString, QMC::DefaultPropertyFlags, 8),
        // property 'hasSelection'
        QtMocHelpers::PropertyData<bool>(85, QMetaType::Bool, QMC::DefaultPropertyFlags, 9),
        // property 'tableModel'
        QtMocHelpers::PropertyData<QAbstractItemModel*>(86, 0x80000000 | 87, QMC::DefaultPropertyFlags | QMC::EnumOrFlag, 12),
        // property 'canUndo'
        QtMocHelpers::PropertyData<bool>(88, QMetaType::Bool, QMC::DefaultPropertyFlags, 10),
        // property 'canRedo'
        QtMocHelpers::PropertyData<bool>(89, QMetaType::Bool, QMC::DefaultPropertyFlags, 10),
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
        case 2: _t->categoryChanged(); break;
        case 3: _t->searchTextChanged(); break;
        case 4: _t->sortChanged(); break;
        case 5: _t->darkChanged(); break;
        case 6: _t->uiScaleChanged(); break;
        case 7: _t->countsChanged(); break;
        case 8: _t->statusChanged(); break;
        case 9: _t->selectionChanged(); break;
        case 10: _t->undoChanged(); break;
        case 11: _t->tabsChanged(); break;
        case 12: _t->modelChanged(); break;
        case 13: _t->errorOccurred((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1]))); break;
        case 14: { bool _r = _t->openFile((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1])));
            if (_a[0]) *reinterpret_cast<bool*>(_a[0]) = std::move(_r); }  break;
        case 15: { bool _r = _t->saveFile((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1])));
            if (_a[0]) *reinterpret_cast<bool*>(_a[0]) = std::move(_r); }  break;
        case 16: { bool _r = _t->saveFile();
            if (_a[0]) *reinterpret_cast<bool*>(_a[0]) = std::move(_r); }  break;
        case 17: _t->newFile(); break;
        case 18: _t->closeTab((*reinterpret_cast<std::add_pointer_t<int>>(_a[1]))); break;
        case 19: _t->closeTab(); break;
        case 20: _t->setActiveTab((*reinterpret_cast<std::add_pointer_t<int>>(_a[1]))); break;
        case 21: _t->setMode((*reinterpret_cast<std::add_pointer_t<int>>(_a[1]))); break;
        case 22: _t->setCategory((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1]))); break;
        case 23: _t->setSearchText((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1]))); break;
        case 24: _t->setDark((*reinterpret_cast<std::add_pointer_t<bool>>(_a[1]))); break;
        case 25: _t->setUiScale((*reinterpret_cast<std::add_pointer_t<double>>(_a[1]))); break;
        case 26: _t->sortByColumn((*reinterpret_cast<std::add_pointer_t<int>>(_a[1]))); break;
        case 27: _t->selectRows((*reinterpret_cast<std::add_pointer_t<QVariantList>>(_a[1]))); break;
        case 28: _t->deleteSelection(); break;
        case 29: _t->duplicateSelection(); break;
        case 30: _t->undo(); break;
        case 31: _t->redo(); break;
        case 32: _t->renumber(); break;
        case 33: { QVariantList _r = _t->columnLabels();
            if (_a[0]) *reinterpret_cast<QVariantList*>(_a[0]) = std::move(_r); }  break;
        case 34: { QString _r = _t->cellText((*reinterpret_cast<std::add_pointer_t<int>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<int>>(_a[2])));
            if (_a[0]) *reinterpret_cast<QString*>(_a[0]) = std::move(_r); }  break;
        case 35: { QVariantMap _r = _t->rowDetails((*reinterpret_cast<std::add_pointer_t<int>>(_a[1])));
            if (_a[0]) *reinterpret_cast<QVariantMap*>(_a[0]) = std::move(_r); }  break;
        case 36: { QVariantMap _r = _t->objectForEdit((*reinterpret_cast<std::add_pointer_t<int>>(_a[1])));
            if (_a[0]) *reinterpret_cast<QVariantMap*>(_a[0]) = std::move(_r); }  break;
        case 37: { QVariantList _r = _t->tabs();
            if (_a[0]) *reinterpret_cast<QVariantList*>(_a[0]) = std::move(_r); }  break;
        case 38: { bool _r = _t->isRowSelected((*reinterpret_cast<std::add_pointer_t<int>>(_a[1])));
            if (_a[0]) *reinterpret_cast<bool*>(_a[0]) = std::move(_r); }  break;
        case 39: { QVariantList _r = _t->satellites();
            if (_a[0]) *reinterpret_cast<QVariantList*>(_a[0]) = std::move(_r); }  break;
        case 40: { QVariantList _r = _t->allTransponders();
            if (_a[0]) *reinterpret_cast<QVariantList*>(_a[0]) = std::move(_r); }  break;
        case 41: _t->addChannel(); break;
        case 42: _t->addSatellite(); break;
        case 43: _t->addTransponder(); break;
        case 44: _t->addFavorite(); break;
        case 45: { bool _r = _t->applyObjectEdit((*reinterpret_cast<std::add_pointer_t<int>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QVariantMap>>(_a[2])));
            if (_a[0]) *reinterpret_cast<bool*>(_a[0]) = std::move(_r); }  break;
        case 46: _t->setFlag((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<int>>(_a[2]))); break;
        case 47: _t->moveSelection((*reinterpret_cast<std::add_pointer_t<int>>(_a[1]))); break;
        case 48: { bool _r = _t->exportCsv((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1])));
            if (_a[0]) *reinterpret_cast<bool*>(_a[0]) = std::move(_r); }  break;
        case 49: { QString _r = _t->openFileDialog();
            if (_a[0]) *reinterpret_cast<QString*>(_a[0]) = std::move(_r); }  break;
        case 50: { QString _r = _t->saveFileDialog();
            if (_a[0]) *reinterpret_cast<QString*>(_a[0]) = std::move(_r); }  break;
        case 51: { QString _r = _t->exportFileDialog();
            if (_a[0]) *reinterpret_cast<QString*>(_a[0]) = std::move(_r); }  break;
        case 52: { QString _r = _t->validate();
            if (_a[0]) *reinterpret_cast<QString*>(_a[0]) = std::move(_r); }  break;
        case 53: _t->reload(); break;
        case 54: { QVariantMap _r = _t->t2miSummaryMap();
            if (_a[0]) *reinterpret_cast<QVariantMap*>(_a[0]) = std::move(_r); }  break;
        case 55: { QVariantList _r = _t->categories();
            if (_a[0]) *reinterpret_cast<QVariantList*>(_a[0]) = std::move(_r); }  break;
        case 56: _t->selectAll(); break;
        case 57: _t->rebuild(); break;
        case 58: _t->updateStatus(); break;
        default: ;
        }
    }
    if (_c == QMetaObject::IndexOfMethod) {
        if (QtMocHelpers::indexOfMethod<void (QmlController::*)()>(_a, &QmlController::filePathChanged, 0))
            return;
        if (QtMocHelpers::indexOfMethod<void (QmlController::*)()>(_a, &QmlController::modeChanged, 1))
            return;
        if (QtMocHelpers::indexOfMethod<void (QmlController::*)()>(_a, &QmlController::categoryChanged, 2))
            return;
        if (QtMocHelpers::indexOfMethod<void (QmlController::*)()>(_a, &QmlController::searchTextChanged, 3))
            return;
        if (QtMocHelpers::indexOfMethod<void (QmlController::*)()>(_a, &QmlController::sortChanged, 4))
            return;
        if (QtMocHelpers::indexOfMethod<void (QmlController::*)()>(_a, &QmlController::darkChanged, 5))
            return;
        if (QtMocHelpers::indexOfMethod<void (QmlController::*)()>(_a, &QmlController::uiScaleChanged, 6))
            return;
        if (QtMocHelpers::indexOfMethod<void (QmlController::*)()>(_a, &QmlController::countsChanged, 7))
            return;
        if (QtMocHelpers::indexOfMethod<void (QmlController::*)()>(_a, &QmlController::statusChanged, 8))
            return;
        if (QtMocHelpers::indexOfMethod<void (QmlController::*)()>(_a, &QmlController::selectionChanged, 9))
            return;
        if (QtMocHelpers::indexOfMethod<void (QmlController::*)()>(_a, &QmlController::undoChanged, 10))
            return;
        if (QtMocHelpers::indexOfMethod<void (QmlController::*)()>(_a, &QmlController::tabsChanged, 11))
            return;
        if (QtMocHelpers::indexOfMethod<void (QmlController::*)()>(_a, &QmlController::modelChanged, 12))
            return;
        if (QtMocHelpers::indexOfMethod<void (QmlController::*)(const QString & )>(_a, &QmlController::errorOccurred, 13))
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
        if (_id < 59)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 59;
    }
    if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 59)
            *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType();
        _id -= 59;
    }
    if (_c == QMetaObject::ReadProperty || _c == QMetaObject::WriteProperty
            || _c == QMetaObject::ResetProperty || _c == QMetaObject::BindableProperty
            || _c == QMetaObject::RegisterPropertyMetaType) {
        qt_static_metacall(this, _c, _id, _a);
        _id -= 16;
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
void QmlController::categoryChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 2, nullptr);
}

// SIGNAL 3
void QmlController::searchTextChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 3, nullptr);
}

// SIGNAL 4
void QmlController::sortChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 4, nullptr);
}

// SIGNAL 5
void QmlController::darkChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 5, nullptr);
}

// SIGNAL 6
void QmlController::uiScaleChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 6, nullptr);
}

// SIGNAL 7
void QmlController::countsChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 7, nullptr);
}

// SIGNAL 8
void QmlController::statusChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 8, nullptr);
}

// SIGNAL 9
void QmlController::selectionChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 9, nullptr);
}

// SIGNAL 10
void QmlController::undoChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 10, nullptr);
}

// SIGNAL 11
void QmlController::tabsChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 11, nullptr);
}

// SIGNAL 12
void QmlController::modelChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 12, nullptr);
}

// SIGNAL 13
void QmlController::errorOccurred(const QString & _t1)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 13, nullptr, _t1);
}
QT_WARNING_POP
