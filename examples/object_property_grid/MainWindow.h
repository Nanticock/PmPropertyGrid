#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "ObjectPropertyGrid/ObjectPropertyGrid.h"

#include <QMainWindow>
#include <QTreeWidget>

namespace Ui
{
class MainWindow;
}

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void objectsTreeSelectionChanged();
    void selectedObjectNamesChanged(const PM::PropertyContext &context);

private:
    static QIcon getWidgetIcon(QWidget *widget);
    static QString getWidgetDisplayName(const QString &objectName);

    static void addWidgetToTree(QTreeWidgetItem *parentItem, QWidget *widget);

private:
    Ui::MainWindow *ui;

    ObjectPropertyGrid propertyGrid;
};

#endif // MAINWINDOW_H
