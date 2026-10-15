#pragma once

#include <memory>

#include <QtCore/QObject>
#include <QtCore/QString>
#include <QtCore/QVariant>

#include "Export.hpp"

class QWidget;

namespace QtNodes {

/**
 * The `NodeRole::Widget` payload is an opaque handle to the widget a delegate
 * model owns. QtNodesCore does not link QtWidgets and only forward-declares
 * `QWidget`, so the pointer travels as `void *` instead of `QWidget *`.
 *
 * Declaring `QWidget *` as a metatype in the core (Q_DECLARE_OPAQUE_POINTER +
 * Q_DECLARE_METATYPE) makes QtNodesCore register `"QWidget*"` with TypeFlags
 * 0x104, while QtWidgets itself registers the very same name as a QObject
 * pointer (0x10c). Qt5 treats that flag mismatch as a fatal binary-compatibility
 * break (`QMetaType::registerType: Binary compatibility break`), so the core
 * must never touch the `QWidget *` metatype. GUI translation units still get
 * Qt's own, consistent registration for `QWidget *`.
 */
inline QVariant widgetRoleData(QWidget *widget)
{
    return QVariant::fromValue(static_cast<void *>(widget));
}

inline QWidget *widgetFromRoleData(const QVariant &data)
{
    return static_cast<QWidget *>(data.value<void *>());
}

/**
 * `id` represents an internal unique data type for the given port.
 * `name` is a normal text description.
 */
struct NODE_EDITOR_PUBLIC NodeDataType
{
    QString id;
    QString name;
};

/**
 * Class represents data transferred between nodes.
 * @param type is used for comparing the types
 * The actual data is stored in subtypes
 */
class NODE_EDITOR_PUBLIC NodeData
{
public:
    virtual ~NodeData() = default;

    virtual bool sameType(NodeData const &nodeData) const
    {
        return (this->type().id == nodeData.type().id);
    }

    /// Type for inner use
    virtual NodeDataType type() const = 0;
};

} // namespace QtNodes
Q_DECLARE_METATYPE(QtNodes::NodeDataType)
Q_DECLARE_METATYPE(std::shared_ptr<QtNodes::NodeData>)
