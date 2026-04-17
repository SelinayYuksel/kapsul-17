#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "myglwidget.h"

#include <QGridLayout>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    MyGLWidget *glWidget = new MyGLWidget(this);

    // ⚠️ centralwidget değil!
    QGridLayout *layout = new QGridLayout(ui->modelWidget);
    layout->setContentsMargins(0,0,0,0);
    layout->addWidget(glWidget);

    glWidget->loadModelParts(
        "/home/selinay/KapsulSon/models/platform.obj",
        "/home/selinay/KapsulSon/models/namlu.obj"
        );

    this->showMaximized();
}

MainWindow::~MainWindow()
{
    delete ui;
}
