#ifndef PROPERTYCONTEXT_P_H
#define PROPERTYCONTEXT_P_H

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

namespace PM
{
class PropertyContextPrivate
{
public:
    using valueChangedSlot_t = std::function<void(const QVariant &)>;

public:
    Property property;
    QVariant value;
    void *object; // TODO: use std::any
    QPointer<PropertyGrid> propertyGrid;

public:
    PropertyContextPrivate(const Property &property, const QVariant &value, void *object, PropertyGrid *propertyGrid);

    PropertyContext clone() const;

    static PropertyContext &invalidContext();

    static PropertyContext createContext(const Property &property);
    static PropertyContext createContext(const PropertyContext &other, const QVariant &newValue);
    static PropertyContext createContext(const Property &property, const QVariant &value, void *object, PropertyGrid *propertyGrid);

    static void setValue(PropertyContext &context, const QVariant &value);

    static valueChangedSlot_t defaultValueChangedHandler();

    static void removeValueChangedHandler(const PropertyContext &context);
    static void setValueChangedHandler(const PropertyContext &context, const valueChangedSlot_t &slot);

    static void notifyValueChanged(const PropertyContext &context, const QVariant &newValue);

private:
    std::function<void(const QVariant &)> m_valueChangedHandler;
};
} // namespace PM

#endif // PROPERTYCONTEXT_P_H
