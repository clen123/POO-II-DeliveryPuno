#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QEventLoop>
#include <QMessageBox>
#include "controller/controladordelivery.h"
#include "persistence/basedatos.h"
#include "view/logindialog.h"
#include "view/mainwindow.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setQuitOnLastWindowClosed(false);
    app.setApplicationName("DeliveryPuno");   // la cache de teselas del mapa se guarda con este nombre
    app.setOrganizationName("DeliveryPuno");
    QDir::setCurrent(QCoreApplication::applicationDirPath());

    // La base de datos viene ya creada en el proyecto: database/delivery.db (RAIZ_PROYECTO lo define CMake).
    // Si no se conoce la carpeta del proyecto, se usa una carpeta "database" junto al ejecutable (y se crea sola).
#ifdef RAIZ_PROYECTO
    const QString carpetaBd = QString::fromUtf8(RAIZ_PROYECTO) + "/database";
#else
    const QString carpetaBd = QCoreApplication::applicationDirPath() + "/database";
#endif
    QDir().mkpath(carpetaBd);
    BaseDatos bd(carpetaBd + "/delivery.db");
    if (!bd.abrir()) {
        QMessageBox::critical(nullptr, "Base de datos", "No se pudo abrir SQLite:\n" + bd.ultimoError());
        return 1;
    }
    ControladorDelivery controlador(bd);

    // Si la base de datos es nueva se llenan sus tablas con los datos iniciales; si no, se cargan los guardados
    if (!controlador.cargarDesdeBaseDatos()) controlador.cargarDatosIniciales();

    // Ciclo: login -> ventana principal -> (cerrar sesion vuelve al login)
    while (true) {
        LoginDialog login(bd, controlador);
        if (login.exec() != QDialog::Accepted) break;

        MainWindow ventana(&controlador, bd, login.usuario(), login.rol());
        QEventLoop bucle;
        QObject::connect(&ventana, &MainWindow::cerrada, &bucle, &QEventLoop::quit);
        ventana.show();
        bucle.exec();
        if (!ventana.cierraSesion()) break;
    }
    return 0;   // los cambios ya estan guardados en SQLite
}
