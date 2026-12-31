#include "ObjectPropertyGrid.h"

#include <QMetaProperty>

namespace PM
{
namespace internal
{
    inline QMetaType::Type qMetaPropertyType(const QMetaProperty &property)
    {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        return QMetaType::Type(property.metaType().id());
#else
        return QMetaType::Type(property.type());
#endif
    }
} // namespace internal
} // namespace PM

ObjectPropertyGrid::ObjectPropertyGrid(QWidget *parent) : PM::PropertyGrid(parent)
{
    setShowCategories(false);
}

void ObjectPropertyGrid::setSelectedObject(QObject *object)
{
    m_objects.clear();

    if (object != nullptr)
        m_objects.append(object);

    updateProperties();
}

void ObjectPropertyGrid::setSelectedObjects(const QObjectList &objects)
{
    m_objects = objects;

    updateProperties();
}

QObjectList ObjectPropertyGrid::selectedObjects() const
{
    return m_objects;
}

QObject *ObjectPropertyGrid::selectedObject() const
{
    return m_objects.isEmpty() ? nullptr : m_objects.first();
}

void ObjectPropertyGrid::updateProperties()
{
    clearProperties();

    const auto &objectConnections = m_objectsConnections;
    for (const auto &connection : objectConnections)
        disconnect(connection);

    m_objectsConnections.clear();

    if (m_objects.isEmpty())
        return;

    const QList<QMetaProperty> commonProperties = getCommonProperties(m_objects);
    for (const QMetaProperty &metaProperty : commonProperties)
    {
        const PM::Property gridProperty = createGridProperty(metaProperty);
        const QVariant propertyValue = getMergedPropertyValue(m_objects, metaProperty);
        addProperty(gridProperty, propertyValue);

        // make sure to propagate properties values that are changed in the UI to the underlying objects
        m_objectsConnections << connect(this, &PM::PropertyGrid::propertyValueChanged, this,
                                        [this](const PM::PropertyContext &context)
                                        {
                                            const auto &objects = m_objects;
                                            for (QObject *obj : objects)
                                                obj->setProperty(context.property().name().toUtf8().constData(), context.value());
                                        });
    }
}

QList<QMetaProperty> ObjectPropertyGrid::getCommonProperties(const QObjectList &objects)
{
    // Return list of all common readable properties across selected objects
    // only properties that are common between all objects gets returned

    QList<QMetaProperty> result;
    if (objects.isEmpty())
        return result;

    const QMetaObject *meta = objects.first()->metaObject();
    for (int i = 0; i < meta->propertyCount(); ++i)
    {
        QMetaProperty prop = meta->property(i);
        if (!prop.isReadable())
            continue;

        const char *name = prop.name();
        bool common = true;
        for (QObject *obj : objects)
        {
            if (obj->metaObject()->indexOfProperty(name) >= 0)
                continue;

            common = false;
            break;
        }

        if (common)
            result.append(prop);
    }

    return result;
}

PM::Property ObjectPropertyGrid::createGridProperty(const QMetaProperty &metaObjectProperty)
{
    PM::Property result(metaObjectProperty.name(), PM::internal::qMetaPropertyType(metaObjectProperty));

    if (!metaObjectProperty.isWritable())
        result.addAttribute(PM::ReadOnlyAttribute());

    const QString description = QString("Property '%1' of type (%2)").arg(metaObjectProperty.name()).arg(metaObjectProperty.typeName());
    result.addAttribute(PM::DescriptionAttribute(description));

    return result;
}

QVariant ObjectPropertyGrid::getMergedPropertyValue(const QObjectList &objects, const QMetaProperty &prop)
{
    // Return merged value for a given property across selected objects
    // If the property value is the same then we return it, if it's different we return an invalid variant

    if (objects.isEmpty())
        return QVariant();

    const char *name = prop.name();
    const QVariant firstValue = objects.first()->property(name);

    for (QObject *obj : objects)
    {
        if (obj->property(name) == firstValue)
            continue;

        return QVariant(); // blank if different
    }

    return firstValue;
}
