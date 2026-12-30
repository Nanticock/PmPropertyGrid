#include "PropertyGridTreeItem_p.h"

#include "PropertyContext_p.h"
#include "PropertyGrid_p.h"

#include <QFont>
#include <QGuiApplication>
#include <QPalette>

using namespace PM;

internal::PropertyGridTreeItem::Column::Column() : flags(Qt::ItemIsSelectable | Qt::ItemIsEnabled)
{
}

int internal::PropertyGridTreeItem::childrenCount(bool showTransientItems) const
{
    if (showTransientItems)
        return int(children.size());

    int result = 0;

    for (const std::unique_ptr<PropertyGridTreeItem> &child : children)
        result += child->isTransient ? child->childrenCount(showTransientItems) : 1;

    return result;
}

bool internal::PropertyGridTreeItem::insertChildren(int position, int count, int columns)
{
    if (position < 0 || position > children.size())
        return false;

    for (int row = 0; row < count; ++row)
    {
        auto newItem = std::make_unique<PropertyGridTreeItem>();
        newItem->parent = this;
        children.insert(children.begin() + position, std::move(newItem));
    }

    return true;
}

internal::PropertyGridTreeItem *internal::PropertyGridTreeItem::getChild(std::size_t index, bool showTransientItems) const
{
    // TODO: implement caching using an `isDirty` flag to make this function ~O(1)

    std::size_t currentIndex = 0;
    for (const auto &child : children)
    {
        if (showTransientItems || !child->isTransient)
        {
            if (currentIndex == index)
                return child.get();

            currentIndex++;
        }
        else if (!showTransientItems && child->isTransient)
        {
            // Handle the children of transient items directly here
            for (const auto &grandChild : child->children)
            {
                if (currentIndex == index)
                    return grandChild.get();

                currentIndex++;
            }
        }
    }

    return nullptr; // Index out of range
}

internal::PropertyGridTreeItem *internal::PropertyGridTreeItem::addChild(const PropertyContext &context)
{
    if (!insertChildren(int(children.size()), 1, 2))
        return nullptr;

    std::unique_ptr<PM::internal::PropertyGridTreeItem> &newChild = children.back();
    newChild->context = context;

    return newChild.get();
}

QVariant internal::PropertyGridTreeItem::value() const
{
    return columns[1].data[Qt::EditRole];
}

void internal::PropertyGridTreeItem::setValue(const QVariant &newValue)
{
    columns[1].data[Qt::EditRole] = newValue;
}

QFont internal::PropertyGridTreeItem::font() const
{
    const QFont defaultFont = QGuiApplication::font();

    return columns[0].data.value(Qt::FontRole, defaultFont).value<QFont>();
}

void internal::PropertyGridTreeItem::setFont(const QFont &newValue)
{
    if (newValue == font())
        return;

    setDataForAllColumns(Qt::FontRole, newValue);
}

QColor internal::PropertyGridTreeItem::backgroundColor() const
{
    const QColor defaultBackgroundColor = QGuiApplication::palette().color(QPalette::Base);

    return columns[0].data.value(Qt::BackgroundRole, defaultBackgroundColor).value<QColor>();
}

void internal::PropertyGridTreeItem::setBackgroundColor(const QColor &newValue)
{
    if (newValue == backgroundColor())
        return;

    setDataForAllColumns(Qt::BackgroundRole, newValue);
}

QVariant internal::PropertyGridTreeItem::getColumnData(int columnIndex, Qt::ItemDataRole role) const
{
    if (columnIndex == 0 && role == Qt::DisplayRole)
        return context.property().name();

    // in case the user didn't provide any data for the display role, we return the value of the edit role
    if (role == Qt::DisplayRole && !columns[columnIndex].data.contains(Qt::DisplayRole)) // FIXME: stop using that
        role = Qt::EditRole;

    return columns[columnIndex].data[role];
}

void internal::PropertyGridTreeItem::setColumnData(int columnIndex, Qt::ItemDataRole role, const QVariant &newValue)
{
    if (columnIndex == 0 && role == Qt::DisplayRole)
    {
        context.property().name() = newValue.toString();
        return;
    }

    if (newValue.isValid())
        columns[columnIndex].data[role] = newValue;
    else // if the new value is invalid, remove it from the data to optimize space
        columns[columnIndex].data.remove(role);
}

void internal::PropertyGridTreeItem::setDataForAllColumns(Qt::ItemDataRole role, const QVariant &newValue)
{
    setColumnData(0, role, newValue);
    setColumnData(1, role, newValue);
}

Qt::ItemFlags internal::PropertyGridTreeItem::flags(int columnIndex) const
{
    return columns[columnIndex].flags;
}

void internal::PropertyGridTreeItem::setFlags(int columnIndex, Qt::ItemFlags value)
{
    columns[columnIndex].flags = value;
}

int internal::PropertyGridTreeItem::indexInParent(bool showTransientItems) const
{
    //
    // FIXME: This function is so expensive. When a user is trying to add
    //        large collection of properties this function becomnes a bottleneck
    //        We need to optimize it.
    //

    if (parent == nullptr)
        return -1;

    int currentIndex = 0;
    for (const auto &child : parent->children)
    {
        if (showTransientItems || !child->isTransient)
        {
            if (child.get() == this)
                return currentIndex;

            currentIndex++;
        }
        else if (!showTransientItems && child->isTransient)
        {
            for (const auto &grandChild : child->children)
            {
                if (grandChild.get() == this)
                    return currentIndex;

                currentIndex++;
            }
        }
    }

    return -1;
}

QColor internal::PropertyGridTreeItem::gridLinesColor() const
{
    if (context.propertyGrid() == nullptr)
        return QGuiApplication::palette().color(QPalette::Inactive, QPalette::Window);

    const PropertyGridPrivate &propertyGridPrivate = PropertyGridPrivate::getImpl(*context.propertyGrid());
    return propertyGridPrivate.gridLinesColor();
}

internal::PropertyGridTreeItem::PropertyGridTreeItem() : context(PM::PropertyContextPrivate::invalidContext()), parent(nullptr), isTransient(false)
{
}

internal::PropertyGridTreeItem::PropertyGridTreeItem(const internal::PropertyGridTreeItem &other) :
    context(other.context),
    parent(other.parent),
    isTransient(other.isTransient)
{
    columns[0] = other.columns[0];
    columns[1] = other.columns[1];

    for (const auto &child : other.children)
        children.push_back(std::make_unique<PropertyGridTreeItem>(*child));
}
