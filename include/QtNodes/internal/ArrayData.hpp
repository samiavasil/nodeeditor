#pragma once

#include "NodeData.hpp"

#include <QtCore/QString>
#include <QtCore/QVector>
#include <QtGlobal>

#include <memory>
#include <utility>

namespace QtNodes {

/**
 * @brief Typed container of NodeData elements as one graph data type (REQ-SW-PL-112).
 *
 * Generalizes FrameWindowData: carries N elements of the SAME NodeData type as
 * a single block. Each item holds the shared_ptr the producer published plus an
 * optional arrival timestamp (ms), so metadata like a video frame timestamp is
 * preserved. Zero-copy: only reference counts are bumped, payloads are never
 * copied.
 *
 * The container is element-type-specific at runtime: type().id is
 * "array:<elementTypeId>" (e.g. "array:video-frame"), so an Array<video-frame>
 * can never connect to an Array<image>. The element type is fixed at
 * construction (or inferred from the first item) and is reported even when the
 * container is empty, which lets an empty-but-typed container flow.
 *
 * An element is transported as shared_ptr<NodeData> (type-erased) because the
 * graph delivers values as shared_ptr<NodeData>. Copy/assignment are deleted so
 * a container is never duplicated by value.
 *
 * The graph model uses this type for the scalar T -> Array<T>(1) auto-wrap
 * (DataFlowGraphModel::connectionPossible / delivery), which is why the class
 * lives next to NodeData in QtNodesCore. Daqster re-exports it through
 * src/plugins/common/NodeDataTypes/ArrayData.h.
 */
class ArrayData : public NodeData
{
public:
    struct Item
    {
        std::shared_ptr<NodeData> data;
        qint64 timestampMs = 0;
    };

    ArrayData() = default;

    /// An empty container that already knows its element type (may flow typed).
    explicit ArrayData(NodeDataType elementType)
        : m_elementType(std::move(elementType))
    {
        rebuildType();
    }

    /// A container pre-filled with items. The element type is taken from
    /// elementType (preferred) or, if its id is empty, from the first non-null
    /// item.
    ArrayData(NodeDataType elementType, QVector<Item> items)
        : m_elementType(std::move(elementType))
        , m_items(std::move(items))
    {
        if (m_elementType.id.isEmpty()) {
            for (const auto &it : m_items) {
                if (it.data) {
                    m_elementType = it.data->type();
                    break;
                }
            }
        }
        rebuildType();
    }

    ArrayData(const ArrayData &) = delete;
    ArrayData &operator=(const ArrayData &) = delete;

    NodeDataType type() const override { return m_type; }

    /// The element type this container carries (id may be empty only when the
    /// container was default-constructed and never typed).
    const NodeDataType &elementType() const { return m_elementType; }

    /// Items in arrival order (oldest first). Never copied.
    const QVector<Item> &items() const { return m_items; }

    bool isEmpty() const { return m_items.isEmpty(); }
    int count() const { return m_items.size(); }

    qint64 firstTimestampMs() const { return m_items.isEmpty() ? -1 : m_items.first().timestampMs; }
    qint64 lastTimestampMs() const { return m_items.isEmpty() ? -1 : m_items.last().timestampMs; }

    /// Deterministic container type id for a given element type id.
    static QString typeIdFor(const QString &elementTypeId)
    {
        return QStringLiteral("array:%1").arg(elementTypeId);
    }

    /// Deterministic container NodeDataType for a given element type.
    static NodeDataType typeFor(const NodeDataType &elementType)
    {
        const QString name = elementType.name.isEmpty() ? elementType.id : elementType.name;
        return {typeIdFor(elementType.id), QStringLiteral("Array<%1>").arg(name)};
    }

    /// True when @p type is a container type produced by this class.
    static bool isArrayType(const NodeDataType &t) { return isArrayTypeId(t.id); }
    static bool isArrayTypeId(const QString &id)
    {
        return id.startsWith(QStringLiteral("array:"));
    }

    /// Element type id carried by an array type id ("array:x" -> "x"). Empty if
    /// not an array type id.
    static QString elementTypeIdFromArrayTypeId(const QString &arrayTypeId)
    {
        const QString prefix = QStringLiteral("array:");
        if (!arrayTypeId.startsWith(prefix))
            return {};
        return arrayTypeId.mid(prefix.size());
    }

    /// Build a 1-element container wrapping @p data (auto-wrap). The element
    /// type is taken from the data; returns nullptr for a null data.
    static std::shared_ptr<ArrayData> wrap(const std::shared_ptr<NodeData> &data,
                                           qint64 timestampMs = 0)
    {
        if (!data)
            return nullptr;
        QVector<Item> items;
        items.push_back(Item{data, timestampMs});
        return std::make_shared<ArrayData>(data->type(), std::move(items));
    }

private:
    void rebuildType()
    {
        if (!m_elementType.id.isEmpty())
            m_type = typeFor(m_elementType);
    }

    NodeDataType m_elementType;
    NodeDataType m_type; // "array:<element>" / "Array<...>"
    QVector<Item> m_items;
};

} // namespace QtNodes
