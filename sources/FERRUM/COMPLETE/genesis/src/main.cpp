/*
 * GENESIS C++ EDITION -- Entry Point
 * Grid-evolution explorer. First-light: Cellular Automata.
 * Future families: L-systems, reaction-diffusion, DLA.
 *
 * ARMISTICE Protocol // PHOENIX // GENESIS
 * AUTHOR: Star Seeker
 */

#include <QApplication>
#include <QDebug>
#include "armistice/armistice_runtime.h"

#ifdef QT_STATICPLUGIN
#include <QtPlugin>
Q_IMPORT_PLUGIN(QWindowsIntegrationPlugin)
Q_IMPORT_PLUGIN(QModernWindowsStylePlugin)
Q_IMPORT_PLUGIN(QICOPlugin)
#endif

#include "genesis_studio.h"
#include "armistice/armistice_launcher.h"
#include "armistice/armistice_logging.h"
#include "armistice/armistice_theme.h"

class GenesisLauncher : public ArmisticeLauncher {
public:
    GenesisLauncher() : ArmisticeLauncher(
        "ARMISTICE // GENESIS",
        "GRID EVOLUTION v1.0",
        "PHOENIX",
        "[1] INITIATE SEQUENCE"
    ) {}

    void launchAction() override {
        emit launched(QString());
        close();
    }
};

int main(int argc, char *argv[]) {
    QApplication::setHighDpiScaleFactorRoundingPolicy(
        Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);

    QApplication app(argc, argv);
    app.setApplicationName("Genesis");
    app.setOrganizationName("Armistice");
    if (!Armistice::Runtime::initialize(QStringLiteral("genesis"))) {
        qCritical().noquote() << Armistice::Runtime::error();
        return 2;
    }
    app.setStyleSheet(Armistice::mundaneCss());
    Armistice::Logger::init("GENESIS");

    auto *launcher = new GenesisLauncher;
    QObject::connect(launcher, &ArmisticeLauncher::launched,
                     [](const QString &) {
        auto *studio = new GenesisStudio;
        studio->show();
    });
    launcher->show();
    return app.exec();
}
