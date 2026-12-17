#include "mainwindow.h"
#include "../serializar/serializador.h"
#include <QAction>
#include <QCloseEvent>
#include <QFileDialog>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QStatusBar>
#include <QTabWidget>
#include "entidadestab.h"
#include "pedidotab.h"
#include "seguimientotab.h"
#include "transaccionestab.h"
#include "../controller/controladordelivery.h"

MainWindow::MainWindow(ControladorDelivery* _controlador, BaseDatos& _bd, const QString& _usuario, const QString& _rol, QWidget* _parent)
    : QMainWindow(_parent), controlador(_controlador) {
    const bool esAdmin = (_rol == "ADMIN");
    setWindowTitle("Delivery Puno");
    resize(1200, 760);

    pestanas = new QTabWidget();
    auto* pedido = new PedidoTab(controlador, esAdmin, _usuario);
    seguimiento = new SeguimientoTab(controlador, esAdmin, _usuario);
    pestanas->addTab(pedido, "Hacer pedido");
    pestanas->addTab(seguimiento, "Seguimiento");
    if (esAdmin) {
        pestanas->addTab(new EntidadesTab(controlador), "Gestion (admin)");
        pestanas->addTab(new TransaccionesTab(controlador, _bd), "Transacciones (admin)");
    }
    setCentralWidget(pestanas);

    // Al confirmar un pedido se pasa a la pestana de seguimiento para ver el trazado
    connect(pedido, &PedidoTab::pedidoConfirmado, this, [this](const QString& id) {
        pestanas->setCurrentWidget(seguimiento);
        seguimiento->seguir(id);
    });

    QMenu* menuArchivo = menuBar()->addMenu("Archivo");
    if (esAdmin) {
        connect(menuArchivo->addAction("Serializar datos (guardar .bin)"), &QAction::triggered, this, &MainWindow::exportarDatos);
        connect(menuArchivo->addAction("Deserializar datos (cargar .bin)"), &QAction::triggered, this, &MainWindow::importarDatos);
        menuArchivo->addSeparator();
    }
    connect(menuArchivo->addAction("Cerrar sesion"), &QAction::triggered, this, &MainWindow::cerrarSesion);
    connect(menuArchivo->addAction("Salir"), &QAction::triggered, this, &QWidget::close);

    // Boton visible de cerrar sesion (esquina superior derecha): vuelve al login sin cerrar la aplicacion
    auto* botonSesion = new QPushButton("Cerrar sesion");
    botonSesion->setCursor(Qt::PointingHandCursor);
    botonSesion->setStyleSheet("QPushButton { background:#c0392b; color:white; border:none; padding:5px 14px; margin:2px 6px; border-radius:4px; font-weight:bold; }"
                               "QPushButton:hover { background:#e74c3c; }");
    connect(botonSesion, &QPushButton::clicked, this, &MainWindow::cerrarSesion);
    menuBar()->setCornerWidget(botonSesion, Qt::TopRightCorner);

    statusBar()->showMessage("Usuario: " + _usuario + "  |  Rol: " + _rol);
}

bool MainWindow::cierraSesion() const { return sesionCerrada; }

void MainWindow::exportarDatos() {
    const QString carpeta = QString::fromStdString(Serializador::raizPorDefecto());
    if (controlador->guardarDatos()) statusBar()->showMessage("Datos serializados (.bin) en " + carpeta, 6000);
    else QMessageBox::warning(this, "Serializar", "No se pudieron escribir los archivos .bin en:\n" + carpeta);
}

void MainWindow::importarDatos() {
    const QString carpeta = QString::fromStdString(Serializador::raizPorDefecto());
    if (controlador->cargarDatos()) statusBar()->showMessage("Datos cargados desde los .bin de " + carpeta + " (mensajeros en DISPONIBLE)", 6000);
    else QMessageBox::warning(this, "Deserializar", "No se pudieron leer los archivos .bin de:\n" + carpeta +
                                                    "\n(o hay ordenes en curso).");
}

void MainWindow::cerrarSesion() {
    sesionCerrada = true;
    close();
}

void MainWindow::closeEvent(QCloseEvent* _e) {
    emit cerrada();
    _e->accept();
}
