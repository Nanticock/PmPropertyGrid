#include "PropertyContext.h"
#include "PropertyContext_p.h"

#include "PropertyGrid.h"

using namespace PM;

PropertyContextPrivate::PropertyContextPrivate(const Property &property, const QVariant &value, void *object, PropertyGrid *propertyGrid) :
    property(property),
    value(value),
    object(object),
    propertyGrid(propertyGrid),
    m_valueChangedHandler(PropertyContextPrivate::defaultValueChangedHandler())
{
}

PropertyContext PropertyContextPrivate::clone() const
{
    PropertyContext result;
    result.d = std::make_shared<PropertyContextPrivate>(*this);
    result.d->m_valueChangedHandler = defaultValueChangedHandler();

    return result;
}

PropertyContext &PropertyContextPrivate::invalidContext()
{
    static PropertyContext result;

    return result;
}

PropertyContext PropertyContextPrivate::createContext(const Property &property)
{
    return PropertyContext(property, QVariant(), nullptr, nullptr);
}

PropertyContext PropertyContextPrivate::createContext(const PropertyContext &other, const QVariant &newValue)
{
    PropertyContext result = other.d->clone();
    result.d->value = newValue;

    return result;
}

PropertyContext PropertyContextPrivate::createContext(const Property &property, const QVariant &value, void *object, PropertyGrid *propertyGrid)
{
    return PropertyContext(property, value, object, propertyGrid);
}

void PropertyContextPrivate::setValue(PropertyContext &context, const QVariant &value)
{
    context.d->value = value;
    notifyValueChanged(context, value);
}

PropertyContextPrivate::valueChangedSlot_t PropertyContextPrivate::defaultValueChangedHandler()
{
    static valueChangedSlot_t result = [](const QVariant &) {};

    return result;
}

void PropertyContextPrivate::removeValueChangedHandler(const PropertyContext &context)
{
    context.d->m_valueChangedHandler = {};
}

void PropertyContextPrivate::setValueChangedHandler(const PropertyContext &context, const valueChangedSlot_t &slot)
{
    context.d->m_valueChangedHandler = slot;
}

void PropertyContextPrivate::notifyValueChanged(const PropertyContext &context, const QVariant &newValue)
{
    context.d->m_valueChangedHandler(newValue);
}

Property PropertyContext::property() const
{
    return d->property;
}

QVariant PropertyContext::value() const
{
    return d->value;
}

bool PropertyContext::isValid() const
{
    return !d->property.name().isEmpty();
}

PropertyGrid *PropertyContext::propertyGrid() const
{
    return d->propertyGrid;
}

PropertyContext::PropertyContext() : PropertyContext(Property(), QVariant(), nullptr, nullptr)
{
}

PropertyContext::PropertyContext(const Property &property, const QVariant &value, void *object, PropertyGrid *propertyGrid) :
    d(std::make_shared<PropertyContextPrivate>(property, value, object, propertyGrid))
{
}

void *PropertyContext::getValueObject_impl() const
{
    return d->object;
}
