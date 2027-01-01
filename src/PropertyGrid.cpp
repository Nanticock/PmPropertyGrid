#include "PropertyGrid.h"
#include "PropertyGrid_p.h"

#include "PropertyContext_p.h"
#include "PropertyGridTreeItem_p.h"
#include "PropertyGridTreeModel_p.h"
#include "QtCompat_p.h"

#include <QComboBox>
#include <QLineEdit>
#include <QMessageBox>
#include <QPainter>

namespace
{
// FIXME: make this high-DPI aware
const std::uint32_t PROPERTY_EDITOR_DECORATION_WIDTH = 20;
const std::uint32_t PROPERTY_EDITOR_DECORATION_HEIGHT = 16;

const char PROPERTY_EDITOR_WIDGET_CHILD_STYLE_SHEET[] = R"(
                margin: 0px;
                padding: 0px;
        )";
} // namespace

using namespace PM;

internal::PropertyEditorComboBox::PropertyEditorComboBox(QWidget *parent) :
    QComboBox(parent),
    m_dropDownWidget(nullptr),
    m_dropDownFrame(nullptr, Qt::Popup)
{
    setEditable(true);

    m_frameLayout.setContentsMargins(0, 0, 0, 0);
    m_dropDownFrame.setFrameStyle(QFrame::StyledPanel);
    m_dropDownFrame.setLayout(&m_frameLayout);

    // NOTE: This step is crucial as on Qt6 for some reason the background color of the
    //       Combobox becomes transparent. This produces a nasty overlapping text effect
    //       that makes the cell contents unreadable in edit mode.
    //       Here we just force the combobox to have the same background color as any LineEdit
    useLineEditBackground();
}

QWidget *internal::PropertyEditorComboBox::dropDownWidget() const
{
    return m_dropDownWidget;
}

void internal::PropertyEditorComboBox::setDropDownWidget(QWidget *value)
{
    m_frameLayout.takeAt(0);

    m_dropDownWidget = value;

    if (m_dropDownWidget == nullptr)
        return;

    m_frameLayout.addWidget(m_dropDownWidget);
}

void internal::PropertyEditorComboBox::showPopup()
{
    if (m_dropDownWidget == nullptr)
    {
        QComboBox::showPopup();
        return;
    }

    if (m_dropDownFrame.isVisible())
        return;

    const QRect rect = this->rect();
    const QPoint belowComboBox = mapToGlobal(QPoint(0, rect.height()));

    m_dropDownFrame.move(belowComboBox);
    m_dropDownFrame.setFixedWidth(rect.width());

    m_dropDownFrame.show();
}

void internal::PropertyEditorComboBox::hidePopup()
{
    if (m_dropDownWidget == nullptr)
    {
        QComboBox::hidePopup();
        return;
    }

    m_dropDownFrame.hide();
}

void internal::PropertyEditorComboBox::useLineEditBackground()
{
    const QPalette lineEditPalette = lineEdit()->palette();

    QPalette p = palette();
    p.setColor(QPalette::Base, lineEditPalette.color(QPalette::Base));

    setPalette(p);
}

internal::PropertyEditorLineEdit::PropertyEditorLineEdit(QWidget *parent) : QWidget(parent), m_button(parent), m_lineEdit(parent)
{
    m_lineEdit.setFrame(false);
    QColor inactiveWindowColor = m_lineEdit.palette().color(QPalette::AlternateBase);

    // FIXME: there is an offset of -1px below the m_line edit that needs to be fixed
    static QString stylesheet = "border-bottom: 1px solid %1;\n%2";
    m_lineEdit.setStyleSheet(stylesheet.arg(inactiveWindowColor.name(), PROPERTY_EDITOR_WIDGET_CHILD_STYLE_SHEET));

    m_button.setText("...");
    m_button.setVisible(false);
    m_button.setMinimumHeight(m_lineEdit.sizeHint().height());
    m_button.setMinimumWidth(m_button.minimumHeight());

    QHBoxLayout *layout = new QHBoxLayout();
    layout->setContentsMargins(QMargins());
    layout->setSpacing(0);
    layout->addWidget(&m_lineEdit, 1);
    layout->addWidget(&m_button, 0);

    setLayout(layout);
    setMinimumHeight(m_lineEdit.sizeHint().height());
}

QToolButton *internal::PropertyEditorLineEdit::button() const
{
    return const_cast<QToolButton *>(&m_button);
}

QLineEdit *internal::PropertyEditorLineEdit::lineEdit() const
{
    return const_cast<QLineEdit *>(&m_lineEdit);
}

internal::PropertyEditorWidget::PropertyEditorWidget(PropertyContext &context, QWidget *parent) : QWidget(parent), m_context(context)
{
    PropertyContextPrivate::setValueChangedHandler(propertyContext(),
                                                   [this](const QVariant &value)
                                                   {
                                                       setUiValue(value); //
                                                   });
    connect(this, &PropertyEditorWidget::uiValueChanged, this, &PropertyEditorWidget::onUiValueChanged);

    setAutoFillBackground(true); // FIXME: we are not supposed to use this here
    setFocusPolicy(Qt::StrongFocus);
    setMinimumHeight(m_dropDownComboBox.sizeHint().height());

    QHBoxLayout *layout = new QHBoxLayout();
    layout->setContentsMargins(QMargins());
    layout->addWidget(&m_propertylineEdit, 1);
    layout->addWidget(&m_dropDownComboBox, 1);
    setLayout(layout);

    setEditStyle(); // FIXME: find a cleaner solution
    initializeWidgetData();

    connect(m_propertylineEdit.lineEdit(), &QLineEdit::editingFinished, this, &PropertyEditorWidget::onTextEditingFinished);
    connect(m_dropDownComboBox.lineEdit(), &QLineEdit::editingFinished, this, &PropertyEditorWidget::onTextEditingFinished);

    if (m_context.propertyGrid() != nullptr) // TODO: figure out how to write this in a cleaner way
    {
        connect(m_context.propertyGrid(), &PropertyGrid::propertyValueChanged, this,
                [this](const PropertyContext &context)
                {
                    setUiValue(context.value()); //
                });
    }

    connect(m_propertylineEdit.button(), &QToolButton::clicked, this, &PropertyEditorWidget::onLineEditButtonClicked);

    connect(&m_dropDownComboBox, qOverload<int>(&PropertyEditorComboBox::currentIndexChanged), this,
            &PropertyEditorWidget::onDropDownComboBoxCurrentIndexChanged);
}

internal::PropertyEditorWidget::~PropertyEditorWidget()
{
    PropertyContextPrivate::removeValueChangedHandler(propertyContext());
}

QVariant internal::PropertyEditorWidget::uiValue() const
{
    return m_uiValue;
}

void internal::PropertyEditorWidget::setUiValue(const QVariant &newValue)
{
    if (m_uiValue == newValue)
        return;

    m_uiValue = newValue;
    emit uiValueChanged();
}

QString internal::PropertyEditorWidget::text() const
{
    switch (editStyle())
    {
    case PropertyEditor::None:
        Q_FALLTHROUGH();
    case PropertyEditor::Modal:
        return m_propertylineEdit.lineEdit()->text();

    case PropertyEditor::DropDown:
        return m_dropDownComboBox.lineEdit()->text();

    default:
        break;
    }

    return "";
}

void internal::PropertyEditorWidget::setText(const QString &value)
{
    if (text() == value)
        return;

    switch (editStyle())
    {
    case PropertyEditor::None:
        Q_FALLTHROUGH();
    case PropertyEditor::Modal:
        m_propertylineEdit.lineEdit()->setText(value);
        break;

    case PropertyEditor::DropDown:
    {
        m_dropDownComboBox.setCurrentText(value);

        int currentIndex = m_dropDownComboBox.findText(value);
        if (currentIndex != -1)
            m_dropDownComboBox.setCurrentIndex(currentIndex);
    }
    break;

    default:
        return;
    }

    emit textChanged();
}

PropertyContext &internal::PropertyEditorWidget::defaultContext()
{
    static PropertyContext instance = PropertyContextPrivate::invalidContext();

    return instance;
}

PropertyEditor::EditStyle internal::PropertyEditorWidget::editStyle() const
{
    return propertyEditor()->getEditStyle(propertyContext());
}

std::shared_ptr<PropertyEditor> internal::PropertyEditorWidget::propertyEditor() const
{
    QPointer<PropertyGrid> propertyGrid = m_context.propertyGrid();

    if (propertyGrid.isNull())
        return PropertyGridPrivate::defaultPropertyEditor();

    PropertyGridPrivate &propertyGridImpl = PropertyGridPrivate::getImpl(*propertyGrid);

    return propertyGridImpl.getEditorForProperty(propertyContext());
}

PropertyContext internal::PropertyEditorWidget::propertyContext() const
{
    if (!m_context.isValid())
        return defaultContext();

    return m_context;
}

void internal::PropertyEditorWidget::onUiValueChanged()
{
    const QString valueAsString = valueToString(m_uiValue);

    setText(valueAsString);
}

void internal::PropertyEditorWidget::onTextEditingFinished()
{
    QString errorMessage;
    const std::shared_ptr<PropertyEditor> editor = propertyEditor();
    QVariant newValue = editor->fromString(text(), propertyContext(), &errorMessage);

    if (!errorMessage.isEmpty() || newValue == m_context.value())
        return;

    if (editor->toString(propertyContext()) == text())
        return;

    setUiValue(newValue);
}

void internal::PropertyEditorWidget::onLineEditButtonClicked()
{
    const PropertyContext context = propertyContext();
    QPointer<PropertyGrid> propertyGrid = context.propertyGrid();
    QPointer<PropertyEditorWidget> editorWidget(this);

    if (!context.isValid() || propertyGrid.isNull())
        return;

    const std::shared_ptr<PropertyEditor> editor = PropertyGridPrivate::getImpl(*propertyGrid).getEditorForProperty(context);
    if (propertyGrid.isNull() || editorWidget.isNull())
        return;

    const QVariant newValue = editor->modalClicked(context);

    if (propertyGrid.isNull() || editorWidget.isNull())
        return;

    PropertyGridPrivate::getImpl(*propertyGrid).setPropertyValue(context, newValue);
}

void internal::PropertyEditorWidget::onDropDownComboBoxCurrentIndexChanged(int index)
{
    // If the editor provided a dropdown widget, we don't need to update the ui value
    if (m_dropDownComboBox.dropDownWidget() != nullptr)
        return;

    // FIXME: this looks like it would be better if PropertyEditor::getDropDown returned a QVariantList
    const std::shared_ptr<PropertyEditor> editor = propertyEditor();
    const QVariant value = editor->fromString(m_dropDownComboBox.currentText(), propertyContext());
    setUiValue(value);
}

void internal::PropertyEditorWidget::setEditStyle()
{
    const PropertyEditor::EditStyle style = editStyle();

    m_dropDownComboBox.setVisible(style == PropertyEditor::DropDown);
    m_propertylineEdit.setVisible(style != PropertyEditor::DropDown);
    m_propertylineEdit.button()->setVisible(style == PropertyEditor::Modal);

    if (m_dropDownComboBox.isVisible())
        setFocusProxy(m_dropDownComboBox.lineEdit());
    else
        setFocusProxy(m_propertylineEdit.lineEdit());
}

void PM::internal::PropertyEditorWidget::initializeWidgetData()
{
    // TODO: modify the UI to:
    //       1. populate the values / widget of the dropdown combobox
    //       2. display the string representation for the current property context value

    const std::shared_ptr<PropertyEditor> editor = propertyEditor();
    const QString valueAsString = editor->toString(propertyContext());

    if (editor->getEditStyle(propertyContext()) == PM::PropertyEditor::DropDown)
    {
        auto dropDownData = editor->getDropDown(propertyContext());

        if (std::holds_alternative<QWidget *>(dropDownData))
        {
            m_dropDownComboBox.setDropDownWidget(std::get<QWidget *>(dropDownData));
            m_dropDownComboBox.setCurrentText(valueAsString);
        }
        else if (std::holds_alternative<QVariantList>(dropDownData))
        {
            // FIXME: should we use a QStringList instead of QVariantList?!!
            const QVariantList valuesList = std::get<QVariantList>(dropDownData);
            for (const QVariant &value : valuesList)
                m_dropDownComboBox.addItem(valueToString(value), value);
        }
    }

    setUiValue(m_context.value());
}

QString internal::PropertyEditorWidget::valueToString(const QVariant &value) const
{
    const PropertyContext newContext = PropertyContextPrivate::createContext(propertyContext(), value);
    const std::shared_ptr<PropertyEditor> editor = propertyEditor();

    return editor->toString(newContext);
}

QString internal::ModelIndexHelperFunctions::firstValueInRowAsString(const QModelIndex &index, Qt::ItemDataRole role)
{
    QVariant result = firstValueInRow(index, role);

    if (internal::getVariantTypeId(result) != qMetaTypeId<QString>())
        return "";

    return result.toString();
}

QModelIndex internal::ModelIndexHelperFunctions::firstIndexInRow(const QModelIndex &index)
{
    QModelIndex result = index;

    if (result.column() != 0)
        result = PM::internal::siblingAtColumn(index, 0);

    return result;
}

QVariant internal::ModelIndexHelperFunctions::firstValueInRow(const QModelIndex &index, Qt::ItemDataRole role)
{
    QModelIndex resultIndex = firstIndexInRow(index);

    if (!resultIndex.isValid())
        return QVariant();

    return resultIndex.data(role);
}

QTreeWidgetItem *internal::ModelIndexHelperFunctions::treeItemFromIndex(const QModelIndex &index)
{
    if (!index.isValid())
        return nullptr;

    return reinterpret_cast<QTreeWidgetItem *>(index.internalPointer());
}

QColor internal::PropertyGridStyle::getGridLinesColor(const QPalette &palette)
{
    return palette.color(QPalette::Inactive, QPalette::Window);
}

void internal::PropertyGridStyle::drawPrimitive(PrimitiveElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    const QColor gridLinesColor = getGridLinesColor(option->palette);

    if (element == PE_IndicatorBranch)
    {
        // Left margin for branches indicators
        if (option->rect.x() == 0)
            painter->fillRect(option->rect, gridLinesColor);
    }
    else if (element == PE_PanelItemViewItem) // grid lines
    {
        painter->setPen(gridLinesColor);

        const QRect &rect = option->rect;
        painter->drawLine(rect.bottomLeft(), rect.bottomRight()); // horizontal grid lines
        painter->drawLine(rect.topRight(), rect.bottomRight());   // vertical grid lines
    }

    QProxyStyle::drawPrimitive(element, option, painter, widget);
}

internal::PropertyGridItemDelegate::PropertyGridItemDelegate(PropertyGrid *parent) :
    QStyledItemDelegate(parent),
    m_parentGrid(parent),
    m_referenceWidget(PropertyContextPrivate::invalidContext())
{
}

QWidget *internal::PropertyGridItemDelegate::createEditor(QWidget *parent, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    const PropertyGridPrivate &propertyGridPrivate = PropertyGridPrivate::getImpl(*m_parentGrid);
    PropertyContext &context = propertyGridPrivate.m_model.getItem(index)->context;

    return new PropertyEditorWidget(context, parent);
}

void internal::PropertyGridItemDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const
{
    Q_UNUSED(index)
    Q_UNUSED(editor)

    // NOTE: this is intentionaly left blank to remove un-necessary performance overhead
}

void internal::PropertyGridItemDelegate::setModelData(QWidget *editor, QAbstractItemModel *model, const QModelIndex &index) const
{
    PropertyEditorWidget *propertyEditorWidget = qobject_cast<PropertyEditorWidget *>(editor);

    PropertyContext context = propertyEditorWidget->propertyContext();

    PropertyGridPrivate &parentGridPrivate = PropertyGridPrivate::getImpl(*m_parentGrid);
    if (parentGridPrivate.setPropertyValue(context, propertyEditorWidget->uiValue()))
        return;

    QMessageBox::warning(m_parentGrid, "Warning", "Couldn't set data");

    // FIXME: Display an error message if the user input was invalid
}

QSize internal::PropertyGridItemDelegate::sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    QSize result = QStyledItemDelegate::sizeHint(option, index);
    result.setHeight(m_referenceWidget.minimumHeight());

    return result;
}

PropertyGridPrivate::PropertyGridPrivate(PropertyGrid *q) :
    q(q),
    ui(new Ui::PropertyGrid()),
    tableViewItemDelegate(q),
    m_propertyEditors(internal::defaultPropertyEditors())
{
}

std::shared_ptr<PropertyEditor> PropertyGridPrivate::defaultPropertyEditor()
{
    static std::shared_ptr<PropertyEditor> result = std::make_shared<PropertyEditor>();

    return result;
}

PropertyGridPrivate &PropertyGridPrivate::getImpl(const PropertyGrid &propertyGrid)
{
    return *propertyGrid.d;
}

void PropertyGridPrivate::closeEditor()
{
    QTreeView *treeView = ui->propertiesTreeView;

    treeView->closePersistentEditor(treeView->currentIndex());
}

void PropertyGridPrivate::updatePropertyValue(const QModelIndex &index, const QVariant &value)
{
    internal::PropertyGridTreeItem *item = m_model.getItem(index);

    if (item == nullptr)
        return;

    bool valueChanged = item->context.value() != value;

    PropertyContext &context = item->context;
    const std::shared_ptr<PropertyEditor> editor = getEditorForProperty(context);

    QModelIndex valueIndex = PM::internal::siblingAtColumn(index, 1);

    PropertyContextPrivate::setValue(context, value);

    m_model.setData(valueIndex, value, Qt::EditRole);
    m_model.setData(valueIndex, editor->toString(context), Qt::DisplayRole);
    m_model.setData(valueIndex, generateDecoration(editor->getPreviewIcon(context)), Qt::DecorationRole);

    if (!valueChanged)
        return;

    emit q->propertyValueChanged(context);
}

bool PropertyGridPrivate::setPropertyValue(const PropertyContext &context, const QVariant &value)
{
    const Property &property = context.property();
    if (internal::getVariantTypeId(value) != property.type() && !internal::canConvert(value, property.type()))
        return false;

    internal::PropertyGridTreeItem *propertyItem = m_model.getPropertyItem(property.name());

    if (propertyItem == nullptr)
        return false;

    const QModelIndex index = m_model.getItemIndex(propertyItem);

    updatePropertyValue(index, value);

    return true;
}

void PropertyGridPrivate::handleUiSelectionChange(const QModelIndex &current, const QModelIndex &previous)
{
    ui->propertyDescriptionLabel->setText("");
    ui->propertyNameLabel->setText(internal::ModelIndexHelperFunctions::firstValueInRowAsString(current, Qt::DisplayRole));

    internal::PropertyGridTreeItem *item = m_model.getItem(current);

    if (item == nullptr)
        return;

    QString propertyDescription;
    if (item->context.property().hasAttribute<DescriptionAttribute>())
        propertyDescription = item->context.property().getAttribute<DescriptionAttribute>().value;

    ui->propertyDescriptionLabel->setText(propertyDescription);
}

std::shared_ptr<PropertyEditor> PropertyGridPrivate::getEditorForProperty(const PropertyContext &context) const
{
    // TODO: in the future add the ability to have a special Attribute that can override the editor

    // NOTE: this function never returns nullptr

    for (auto editor = m_propertyEditors.begin(); editor != m_propertyEditors.end(); ++editor)
    {
        if (editor->second->canHandle(context))
            return editor->second;
    }

    // if no editor knows how to handle this data, return the default one
    return defaultPropertyEditor();
}

QColor PropertyGridPrivate::gridLinesColor() const
{
    return PM::internal::PropertyGridStyle::getGridLinesColor(q->palette());
}

QPixmap PropertyGridPrivate::generateDecoration(const QPixmap &pixmap)
{
    if (pixmap.isNull())
        return pixmap;

    QPixmap result(PROPERTY_EDITOR_DECORATION_WIDTH, PROPERTY_EDITOR_DECORATION_HEIGHT);
    result.fill(Qt::transparent);
    QPainter painter(&result);

    // Enable antialiasing for smoother scaling
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);

    QSize scaledSize = pixmap.size();
    scaledSize.scale(result.size(), Qt::KeepAspectRatio);

    QPixmap scaledPixmap = pixmap.scaled(scaledSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);

    QRect targetRect(QPoint(0, 0), scaledPixmap.size());
    targetRect.moveCenter(result.rect().center());

    // Draw the scaled pixmap
    painter.drawPixmap(targetRect, scaledPixmap);

    // Draw border
    painter.setRenderHint(QPainter::Antialiasing, false);
    painter.setPen(QApplication::palette().color(QPalette::WindowText));
    painter.drawRect(result.rect().adjusted(0, 0, -1, -1));

    return result;
}

PropertyGrid::PropertyGrid(QWidget *parent) : QWidget(parent), d(new PropertyGridPrivate(this))
{
    d->ui->setupUi(this);

    d->ui->propertiesTreeView->setModel(&d->m_model);
    d->ui->propertiesTreeView->setStyle(&d->tableViewStyle);
    d->ui->propertiesTreeView->setItemDelegate(&d->tableViewItemDelegate);

    d->ui->propertiesTreeView->header()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    d->ui->propertiesTreeView->header()->setSectionResizeMode(1, QHeaderView::Stretch);

    connect(d->ui->propertiesTreeView->selectionModel(), &QItemSelectionModel::currentChanged, this,
            [this](const QModelIndex &current, const QModelIndex &previous)
            {
                d->handleUiSelectionChange(current, previous); //
            });

    // Clear the details panel when the model is reset (e.g., when properties are cleared)
    connect(&d->m_model, &QAbstractItemModel::modelReset, this,
            [this]
            {
                if (d->m_model.rowCount() != 0)
                    return;

                d->ui->propertyNameLabel->clear();
                d->ui->propertyDescriptionLabel->clear();
            });
}

PropertyGrid::~PropertyGrid()
{
    delete d;
}

void PropertyGrid::addProperty(const Property &property, const QVariant &value, void *object)
{
    // NEVER EVER allow any properties with empty names
    if (property.name().isEmpty())
        return;

    // property name is a unique identifier. duplicates are not allowed
    if (d->m_model.getPropertyItem(property.name()) != nullptr)
    {
        qWarning() << "property" << property.name() << "alrready exists!";
        return;
    }

    PropertyContext context = PropertyContextPrivate::createContext(property, value, object, this);

    const QModelIndex propertyIndex = d->m_model.addProperty(context);

    bool readOnly = property.hasAttribute<ReadOnlyAttribute>() && property.getAttribute<ReadOnlyAttribute>().value == true;

    QColor disabledTextColor = palette().color(QPalette::Disabled, QPalette::Text);
    if (readOnly)
        d->m_model.setDataForAllColumns(propertyIndex, disabledTextColor, Qt::ForegroundRole);

    d->updatePropertyValue(propertyIndex, value);

    if (d->m_model.showCategories())
        d->ui->propertiesTreeView->expandToDepth(0);
}

bool PropertyGrid::showCategories() const
{
    return d->m_model.showCategories();
}

void PropertyGrid::setShowCategories(bool value)
{
    d->m_model.setShowCategories(value);
}

bool PropertyGrid::setPropertyValue(const QString &propertyName, const QVariant &value)
{
    if (propertyName.trimmed().isEmpty())
        return false;

    internal::PropertyGridTreeItem *propertyItem = d->m_model.getPropertyItem(propertyName);

    if (propertyItem == nullptr)
        return false;

    return d->setPropertyValue(propertyItem->context, value);
}

PropertyContext PropertyGrid::getPropertyContext(const QString &propertyName) const
{
    internal::PropertyGridTreeItem *treeItem = d->m_model.getPropertyItem(propertyName);

    if (treeItem != nullptr)
        return treeItem->context;

    return PropertyContextPrivate::invalidContext();
}

void PropertyGrid::clearProperties()
{
    d->m_model.clearModel();
}

QStringList PropertyGrid::propertyNames() const
{
    return d->m_model.getPropertiesNames();
}

void PropertyGrid::replacePropertyEditor_impl(TypeId oldEditorTypeId, TypeId newEditorTypeId, std::shared_ptr<PropertyEditor> &&editor)
{
    if (d->m_propertyEditors.find(oldEditorTypeId) == d->m_propertyEditors.end())
    {
        qWarning() << "Cannot replace a non-existing editor";
        return;
    }

    d->m_propertyEditors.erase(oldEditorTypeId);

    // no need to add a new instance of the default property editor if the user specified it explicitly
    if (newEditorTypeId == internal::getTypeId<PropertyEditor>())
        return;

    addPropertyEditor_impl(newEditorTypeId, std::move(editor));
}

void PropertyGrid::addPropertyEditor_impl(TypeId typeId, std::shared_ptr<PropertyEditor> &&editor)
{
    // If the new editor already exists then there is no need to add it again
    if (d->m_propertyEditors.find(typeId) != d->m_propertyEditors.end())
        return;

    d->m_propertyEditors.emplace(typeId, std::move(editor));

    // Force all property entries in the view to get calculated using the updated editors list
    const QStringList names = propertyNames();
    for (const QString &propertyName : names)
    {
        const PropertyContext context = getPropertyContext(propertyName);
        internal::PropertyGridTreeItem *item = d->m_model.getPropertyItem(propertyName);
        const QModelIndex propertyIndex = d->m_model.getItemIndex(item);

        d->updatePropertyValue(propertyIndex, context.value());
    }
}
