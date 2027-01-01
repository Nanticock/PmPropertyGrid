#ifndef PROPERTYGRIDTREEITEM_P_H
#define PROPERTYGRIDTREEITEM_P_H

//
//  W A R N I N G
//  -------------
//
// This file is not part of the PM::PropertyGrid API. It exists purely as an
// implementation detail. This header file may change from version to
// version without notice, or even be removed.
//
//

#include "PropertyContext.h"

#include <QList>
#include <QVariant>
#include <QVector>

namespace PM
{
namespace internal
{
    struct PropertyGridTreeItem
    {
        struct Column
        {
            Qt::ItemFlags flags;
            QHash<Qt::ItemDataRole, QVariant> data;

        public:
            Column();
        };

        PM::PropertyContext context;

        PropertyGridTreeItem *parent;
        std::vector<std::unique_ptr<PropertyGridTreeItem>> children;

        bool isTransient;

        // TODO: maybe add a flag to store if the node is expanded or collapsed?!!
        // TODO: maybe add an index container for the children to access them by name?!!

    public:
        int childrenCount(bool showTransientItems = true) const;
        PropertyGridTreeItem *getChild(std::size_t index, bool showTransientItems = true) const;

        bool insertChildren(int position, int count, int columns);
        PropertyGridTreeItem *addChild(const PM::PropertyContext &context);

        QFont font() const;
        void setFont(const QFont &newValue);

        QColor backgroundColor() const;
        void setBackgroundColor(const QColor &newValue);

        QVariant getColumnData(int columnIndex, Qt::ItemDataRole role) const;
        void setColumnData(int columnIndex, Qt::ItemDataRole role, const QVariant &newValue);

        Qt::ItemFlags flags(int columnIndex) const;
        void setFlags(int columnIndex, Qt::ItemFlags value);

        int indexInParent(bool showTransientItems = true) const;

        QColor gridLinesColor() const;

    public:
        PropertyGridTreeItem();
        PropertyGridTreeItem(const PropertyGridTreeItem &other);

    private:
        void setDataForAllColumns(Qt::ItemDataRole role, const QVariant &newValue);

    private:
        Column columns[2];
    };

} // namespace internal
} // namespace PM

#endif // PROPERTYGRIDTREEITEM_P_H
