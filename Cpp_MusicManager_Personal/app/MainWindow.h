#pragma once

#include <QMainWindow>

class QStackedWidget;

namespace music::application
{
    class CatalogService;
}

namespace music::app
{
    class MainWindow : public QMainWindow
    {
    public:
        explicit MainWindow(
            music::application::CatalogService& catalogService,
            QWidget* parent = nullptr);

    private:
        music::application::CatalogService& catalogService_;
        QStackedWidget* pageStack_;
    };
}
