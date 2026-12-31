#include "MainWindow.h"

#include "application/CatalogService.h"
#include "application/IdAllocator.h"
#include "domain/MusicCollection.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    music::domain::MusicCollection collection;
    music::application::IdAllocator idAllocator(collection);
    music::application::CatalogService catalogService(
        collection,
        idAllocator
    );

    music::app::MainWindow window(catalogService);
    window.show();

    return app.exec();
}