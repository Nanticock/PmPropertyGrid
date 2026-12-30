#include "MainWindow.h"
#include "ui_MainWindow.h"

#include <QTreeWidgetItem>
#include <QVBoxLayout>

namespace
{
static const QHash<QString, QString> s_widgetIcons = {
    //
    {"QCalendarWidget", "calendarwidget.png"},
    {"QCheckBox", "checkbox.png"},
    {"QColumnView", "columnview.png"},
    {"QComboBox", "combobox.png"},
    {"QCommandLinkButton", "commandlinkbutton.png"},
    {"QDateEdit", "dateedit.png"},
    {"QDateTimeEdit", "datetimeedit.png"},
    {"QDial", "dial.png"},
    {"QDialogButtonBox", "dialogbuttonbox.png"},
    {"QDockWidget", "dockwidget.png"},
    {"QDoubleSpinBox", "doublespinbox.png"},
    {"QFontComboBox", "fontcombobox.png"},
    {"QFrame", "frame.png"},
    {"QGraphicsView", "graphicsview.png"},
    {"QGroupBox", "groupbox.png"},
    {"QScrollBar", "hscrollbar.png"},
    {"QSlider", "hslider.png"},
    {"QLabel", "label.png"},
    {"QLCDNumber", "lcdnumber.png"},
    {"QLineEdit", "lineedit.png"},
    {"QListWidget", "listbox.png"},
    {"QListView", "listview.png"},
    {"QMdiArea", "mdiarea.png"},
    {"QPlainTextEdit", "plaintextedit.png"},
    {"QProgressBar", "progress.png"},
    {"QPushButton", "pushbutton.png"},
    {"QRadioButton", "radiobutton.png"},
    {"QScrollArea", "scrollarea.png"},
    {"QSpacerItem", "spacer.png"},
    {"QSpinBox", "spinbox.png"},
    {"QTableWidget", "table.png"},
    {"QTabWidget", "tabwidget.png"},
    {"QTextEdit", "textedit.png"},
    {"QTimeEdit", "timeedit.png"},
    {"QToolBox", "toolbox.png"},
    {"QToolButton", "toolbutton.png"},
    {"QWidget", "widget.png"},
    {"QStackedWidget", "widgetstack.png"} //
};
}

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent), ui(new Ui::MainWindow), propertyGrid(this)
{
    ui->setupUi(this);

    // Place propertyGrid inside the Properties dock
    propertyGrid.layout()->setContentsMargins(0, 0, 0, 0);
    ui->dockWidget_2->setWidget(&propertyGrid);

    // Populate tree with central widget hierarchy
    ui->treeWidget->setHeaderLabels({"Object", "Class"});
    ui->treeWidget->setSelectionMode(QAbstractItemView::ExtendedSelection);

    // Instead of adding the central widget itself, add its direct children
    const QList<QWidget *> children = ui->centralwidget->findChildren<QWidget *>(QString(), Qt::FindDirectChildrenOnly);
    for (QWidget *child : children)
        addWidgetToTree(ui->treeWidget->invisibleRootItem(), child);

    ui->treeWidget->resizeColumnToContents(0);

    // Default selection: first item
    if (ui->treeWidget->topLevelItemCount() > 0)
    {
        ui->treeWidget->setCurrentItem(ui->treeWidget->topLevelItem(0));
        QObject *obj = ui->treeWidget->topLevelItem(0)->data(0, Qt::UserRole).value<QObject *>();

        if (obj)
            propertyGrid.setSelectedObject(obj);
    }

    // Sync selection with property grid
    connect(ui->treeWidget, &QTreeWidget::itemSelectionChanged, this, &MainWindow::objectsTreeSelectionChanged);
    connect(&propertyGrid, &PM::PropertyGrid::propertyValueChanged, this, &MainWindow::selectedObjectNamesChanged);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::selectedObjectNamesChanged(const PM::PropertyContext &context)
{
    if (context.property().name() != "objectName")
        return;

    if (!context.value().canConvert<QString>())
        return;

    const QList<QTreeWidgetItem *> &selectedTreeItems = ui->treeWidget->selectedItems();

    for (QTreeWidgetItem *item : selectedTreeItems)
    {
        QObject *obj = item->data(0, Qt::UserRole).value<QObject *>();
        if (obj == nullptr)
            continue;

        item->setText(0, getWidgetDisplayName(context.value().toString()));
    }
}

QIcon MainWindow::getWidgetIcon(QWidget *widget)
{
    if (widget == nullptr)
        return QIcon();

    const QString className = widget->metaObject()->className();
    const QString iconFileName = s_widgetIcons.value(className, "widget.png");

    const QString iconPath = QString(":/images/widgets/%1").arg(iconFileName);
    return QIcon(iconPath);
}

QString MainWindow::getWidgetDisplayName(const QString &objectName)
{
    if (objectName.isEmpty())
        return "<unnamed>";

    return objectName;
}

void MainWindow::objectsTreeSelectionChanged()
{
    QList<QObject *> selectedObjects;

    const QList<QTreeWidgetItem *> &selectedTreeItems = ui->treeWidget->selectedItems();
    for (QTreeWidgetItem *item : selectedTreeItems)
    {
        QObject *obj = item->data(0, Qt::UserRole).value<QObject *>();
        if (obj)
            selectedObjects.append(obj);
    }

    if (selectedObjects.isEmpty())
        propertyGrid.setSelectedObjects({});
    else if (selectedObjects.size() == 1)
        propertyGrid.setSelectedObject(selectedObjects.first());
    else
        propertyGrid.setSelectedObjects(selectedObjects);
}

void MainWindow::addWidgetToTree(QTreeWidgetItem *parentItem, QWidget *widget)
{
    if (widget == nullptr)
        return;

    const QString displayName = getWidgetDisplayName(widget->objectName());
    const QString className = widget->metaObject()->className();

    auto *item = new QTreeWidgetItem(parentItem, {displayName, className});
    item->setData(0, Qt::UserRole, QVariant::fromValue(static_cast<QObject *>(widget)));
    item->setIcon(0, getWidgetIcon(widget));

    const QList<QWidget *> children = widget->findChildren<QWidget *>(QString(), Qt::FindDirectChildrenOnly);
    for (QWidget *child : children)
        addWidgetToTree(item, child);
}
