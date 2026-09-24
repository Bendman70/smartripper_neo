/****************************************************************************
** Meta object code from reading C++ file 'DvdReaderBackend.h'
**
** Created by: The Qt Meta Object Compiler version 69 (Qt 6.11.2)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../../../src/header/DvdReaderBackend.h"
#include <QtCore/qmetatype.h>

#include <QtCore/qtmochelpers.h>

#include <memory>


#include <QtCore/qxptype_traits.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'DvdReaderBackend.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 69
#error "This file was generated using the moc from 6.11.2. It"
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
struct qt_meta_tag_ZN16DvdReaderBackendE_t {};
} // unnamed namespace

template <> constexpr inline auto DvdReaderBackend::qt_create_metaobjectdata<qt_meta_tag_ZN16DvdReaderBackendE_t>()
{
    namespace QMC = QtMocConstants;
    QtMocHelpers::StringRefStorage qt_stringData {
        "DvdReaderBackend",
        "dvdTitleChanged",
        "",
        "appendToConsole",
        "message",
        "operationModeChanged",
        "mode",
        "requestTreeSelection",
        "titleIndex",
        "pgcIndex",
        "angleIndex",
        "combinedStreamModelChanged",
        "selectStreamForFilters",
        "index",
        "prepareFilterOptionsForActiveStream",
        "addFilterToActiveStream",
        "filterId",
        "removeSelectedFilter",
        "filterIndex",
        "openAndParseDvd",
        "strDevicePath",
        "getSystemMountPoint",
        "parseDvdMetadata",
        "mountPath",
        "loadDvdData",
        "selectTitleOrAngle",
        "setOperationMode",
        "dvdTitle",
        "titleModel",
        "QAbstractListModel*",
        "chapterModel",
        "ChapterModel*",
        "combinedStreamModel",
        "CombinedStreamModel*",
        "filterManager",
        "StreamFilterManager*",
        "OperationMode",
        "ModeMovie",
        "ModeSeries",
        "ModeBackup"
    };

    QtMocHelpers::UintData qt_methods {
        // Signal 'dvdTitleChanged'
        QtMocHelpers::SignalData<void()>(1, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'appendToConsole'
        QtMocHelpers::SignalData<void(const QString &)>(3, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QString, 4 },
        }}),
        // Signal 'operationModeChanged'
        QtMocHelpers::SignalData<void(int)>(5, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Int, 6 },
        }}),
        // Signal 'requestTreeSelection'
        QtMocHelpers::SignalData<void(int, int, int)>(7, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Int, 8 }, { QMetaType::Int, 9 }, { QMetaType::Int, 10 },
        }}),
        // Signal 'combinedStreamModelChanged'
        QtMocHelpers::SignalData<void()>(11, 2, QMC::AccessPublic, QMetaType::Void),
        // Method 'selectStreamForFilters'
        QtMocHelpers::MethodData<void(int)>(12, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Int, 13 },
        }}),
        // Method 'prepareFilterOptionsForActiveStream'
        QtMocHelpers::MethodData<void()>(14, 2, QMC::AccessPublic, QMetaType::Void),
        // Method 'addFilterToActiveStream'
        QtMocHelpers::MethodData<void(const QString &)>(15, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QString, 16 },
        }}),
        // Method 'removeSelectedFilter'
        QtMocHelpers::MethodData<void(int)>(17, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Int, 18 },
        }}),
        // Method 'openAndParseDvd'
        QtMocHelpers::MethodData<bool(const QString &)>(19, 2, QMC::AccessPublic, QMetaType::Bool, {{
            { QMetaType::QString, 20 },
        }}),
        // Method 'getSystemMountPoint'
        QtMocHelpers::MethodData<QString()>(21, 2, QMC::AccessPublic, QMetaType::QString),
        // Method 'parseDvdMetadata'
        QtMocHelpers::MethodData<void(const QString &)>(22, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QString, 23 },
        }}),
        // Method 'loadDvdData'
        QtMocHelpers::MethodData<void()>(24, 2, QMC::AccessPublic, QMetaType::Void),
        // Method 'selectTitleOrAngle'
        QtMocHelpers::MethodData<void(int, int, int)>(25, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Int, 8 }, { QMetaType::Int, 9 }, { QMetaType::Int, 10 },
        }}),
        // Method 'setOperationMode'
        QtMocHelpers::MethodData<void(int)>(26, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Int, 6 },
        }}),
    };
    QtMocHelpers::UintData qt_properties {
        // property 'dvdTitle'
        QtMocHelpers::PropertyData<QString>(27, QMetaType::QString, QMC::DefaultPropertyFlags, 0),
        // property 'titleModel'
        QtMocHelpers::PropertyData<QAbstractListModel*>(28, 0x80000000 | 29, QMC::DefaultPropertyFlags | QMC::EnumOrFlag | QMC::Constant),
        // property 'chapterModel'
        QtMocHelpers::PropertyData<ChapterModel*>(30, 0x80000000 | 31, QMC::DefaultPropertyFlags | QMC::EnumOrFlag | QMC::Constant),
        // property 'combinedStreamModel'
        QtMocHelpers::PropertyData<CombinedStreamModel*>(32, 0x80000000 | 33, QMC::DefaultPropertyFlags | QMC::EnumOrFlag | QMC::Constant),
        // property 'filterManager'
        QtMocHelpers::PropertyData<StreamFilterManager*>(34, 0x80000000 | 35, QMC::DefaultPropertyFlags | QMC::EnumOrFlag | QMC::Constant),
    };
    QtMocHelpers::UintData qt_enums {
        // enum 'OperationMode'
        QtMocHelpers::EnumData<enum OperationMode>(36, 36, QMC::EnumFlags{}).add({
            {   37, OperationMode::ModeMovie },
            {   38, OperationMode::ModeSeries },
            {   39, OperationMode::ModeBackup },
        }),
    };
    return QtMocHelpers::metaObjectData<DvdReaderBackend, qt_meta_tag_ZN16DvdReaderBackendE_t>(QMC::MetaObjectFlag{}, qt_stringData,
            qt_methods, qt_properties, qt_enums);
}
Q_CONSTINIT const QMetaObject DvdReaderBackend::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN16DvdReaderBackendE_t>.stringdata,
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN16DvdReaderBackendE_t>.data,
    qt_static_metacall,
    nullptr,
    qt_staticMetaObjectRelocatingContent<qt_meta_tag_ZN16DvdReaderBackendE_t>.metaTypes,
    nullptr
} };

void DvdReaderBackend::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    auto *_t = static_cast<DvdReaderBackend *>(_o);
    if (_c == QMetaObject::InvokeMetaMethod) {
        switch (_id) {
        case 0: _t->dvdTitleChanged(); break;
        case 1: _t->appendToConsole((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1]))); break;
        case 2: _t->operationModeChanged((*reinterpret_cast<std::add_pointer_t<int>>(_a[1]))); break;
        case 3: _t->requestTreeSelection((*reinterpret_cast<std::add_pointer_t<int>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<int>>(_a[2])),(*reinterpret_cast<std::add_pointer_t<int>>(_a[3]))); break;
        case 4: _t->combinedStreamModelChanged(); break;
        case 5: _t->selectStreamForFilters((*reinterpret_cast<std::add_pointer_t<int>>(_a[1]))); break;
        case 6: _t->prepareFilterOptionsForActiveStream(); break;
        case 7: _t->addFilterToActiveStream((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1]))); break;
        case 8: _t->removeSelectedFilter((*reinterpret_cast<std::add_pointer_t<int>>(_a[1]))); break;
        case 9: { bool _r = _t->openAndParseDvd((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1])));
            if (_a[0]) *reinterpret_cast<bool*>(_a[0]) = std::move(_r); }  break;
        case 10: { QString _r = _t->getSystemMountPoint();
            if (_a[0]) *reinterpret_cast<QString*>(_a[0]) = std::move(_r); }  break;
        case 11: _t->parseDvdMetadata((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1]))); break;
        case 12: _t->loadDvdData(); break;
        case 13: _t->selectTitleOrAngle((*reinterpret_cast<std::add_pointer_t<int>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<int>>(_a[2])),(*reinterpret_cast<std::add_pointer_t<int>>(_a[3]))); break;
        case 14: _t->setOperationMode((*reinterpret_cast<std::add_pointer_t<int>>(_a[1]))); break;
        default: ;
        }
    }
    if (_c == QMetaObject::IndexOfMethod) {
        if (QtMocHelpers::indexOfMethod<void (DvdReaderBackend::*)()>(_a, &DvdReaderBackend::dvdTitleChanged, 0))
            return;
        if (QtMocHelpers::indexOfMethod<void (DvdReaderBackend::*)(const QString & )>(_a, &DvdReaderBackend::appendToConsole, 1))
            return;
        if (QtMocHelpers::indexOfMethod<void (DvdReaderBackend::*)(int )>(_a, &DvdReaderBackend::operationModeChanged, 2))
            return;
        if (QtMocHelpers::indexOfMethod<void (DvdReaderBackend::*)(int , int , int )>(_a, &DvdReaderBackend::requestTreeSelection, 3))
            return;
        if (QtMocHelpers::indexOfMethod<void (DvdReaderBackend::*)()>(_a, &DvdReaderBackend::combinedStreamModelChanged, 4))
            return;
    }
    if (_c == QMetaObject::RegisterPropertyMetaType) {
        switch (_id) {
        default: *reinterpret_cast<int*>(_a[0]) = -1; break;
        case 2:
            *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< ChapterModel* >(); break;
        case 3:
            *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< CombinedStreamModel* >(); break;
        case 1:
            *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< QAbstractListModel* >(); break;
        case 4:
            *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< StreamFilterManager* >(); break;
        }
    }
    if (_c == QMetaObject::ReadProperty) {
        void *_v = _a[0];
        switch (_id) {
        case 0: *reinterpret_cast<QString*>(_v) = _t->getDvdTitle(); break;
        case 1: *reinterpret_cast<QAbstractListModel**>(_v) = _t->titleModel(); break;
        case 2: *reinterpret_cast<ChapterModel**>(_v) = _t->chapterModel(); break;
        case 3: *reinterpret_cast<CombinedStreamModel**>(_v) = _t->combinedStreamModel(); break;
        case 4: *reinterpret_cast<StreamFilterManager**>(_v) = _t->filterManager(); break;
        default: break;
        }
    }
}

const QMetaObject *DvdReaderBackend::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *DvdReaderBackend::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_staticMetaObjectStaticContent<qt_meta_tag_ZN16DvdReaderBackendE_t>.strings))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int DvdReaderBackend::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 15)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 15;
    }
    if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 15)
            *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType();
        _id -= 15;
    }
    if (_c == QMetaObject::ReadProperty || _c == QMetaObject::WriteProperty
            || _c == QMetaObject::ResetProperty || _c == QMetaObject::BindableProperty
            || _c == QMetaObject::RegisterPropertyMetaType) {
        qt_static_metacall(this, _c, _id, _a);
        _id -= 5;
    }
    return _id;
}

// SIGNAL 0
void DvdReaderBackend::dvdTitleChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 0, nullptr);
}

// SIGNAL 1
void DvdReaderBackend::appendToConsole(const QString & _t1)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 1, nullptr, _t1);
}

// SIGNAL 2
void DvdReaderBackend::operationModeChanged(int _t1)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 2, nullptr, _t1);
}

// SIGNAL 3
void DvdReaderBackend::requestTreeSelection(int _t1, int _t2, int _t3)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 3, nullptr, _t1, _t2, _t3);
}

// SIGNAL 4
void DvdReaderBackend::combinedStreamModelChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 4, nullptr);
}
QT_WARNING_POP
