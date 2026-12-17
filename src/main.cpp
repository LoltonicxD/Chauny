#include "DataStore.h"
#include "LoginDialog.h"
#include "MainWindow.h"
#include "Theme.h"

#include <QApplication>
#include <QLocale>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QLocale::setDefault(QLocale(QLocale::French, QLocale::France));
    QApplication::setOrganizationName("SpectacleChauny");
    QApplication::setApplicationName("RegieChauny");
    QApplication::setApplicationDisplayName("Régie Chauny");
    app.setStyle("Fusion");
    app.setStyleSheet(Theme::styleSheet());

    DataStore store;
    store.start();

    MainWindow window(&store);

    auto login = [&]() -> bool {
        LoginDialog dlg;
        if (dlg.exec() != QDialog::Accepted) return false;
        window.setSession(dlg.session());
        window.show();
        return true;
    };

    QObject::connect(&window, &MainWindow::logoutRequested, [&] {
        window.hide();
        if (!login()) app.quit();
    });

    if (!login()) return 0;
    return app.exec();
}
