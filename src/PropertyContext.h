#ifndef PROPERTYCONTEXT_H
#define PROPERTYCONTEXT_H

#include "Property.h"

#include <QPointer>

#include <memory>

namespace PM
{
class PropertyGrid;
class PropertyContextPrivate;

class PropertyContext
{
    friend class PM::PropertyContextPrivate;

public:
    Property property() const;
    QVariant value() const;

    bool isValid() const;

    template <typename T>
    T object() const;

    PropertyGrid *propertyGrid() const;

private: // TODO: wouldn't this cause problems when writing unit tests for user property editors?
    PropertyContext();
    PropertyContext(const Property &property, const QVariant &value, void *object, PropertyGrid *propertyGrid);

    template <typename T>
    T getObjectValue(std::true_type pointerType) const;
    template <typename T>
    T getObjectValue(std::false_type pointerType) const;

    void *getValueObject_impl() const;

private:
    std::shared_ptr<PropertyContextPrivate> d;
};
} // namespace PM

template <typename T>
inline T PM::PropertyContext::object() const // WARNING: this function doesn't perform any checks for type-safety
{
    return getObjectValue<T>(std::is_pointer<T>());
}

template <typename T>
inline T PM::PropertyContext::getObjectValue(std::false_type) const
{
    T *result = static_cast<T *>(getValueObject_impl());
    if (result == nullptr)
        return T();

    return *result;
}

template <typename T>
inline T PM::PropertyContext::getObjectValue(std::true_type pointerType) const
{
    return static_cast<T>(getValueObject_impl());
}

#endif // PROPERTYCONTEXT_H
