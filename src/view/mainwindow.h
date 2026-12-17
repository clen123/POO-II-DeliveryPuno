#pragma once
#include <QMainWindow>

class BaseDatos;
class ControladorDelivery;
class SeguimientoTab;
class QTabWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow(ControladorDelivery* _controlador, BaseDatos& _bd, const QString& _usuario, const QString& _rol, QWidget* _parent = nullptr);
    bool cierraSesion() const;
signals:
    void cerrada();
protected:
    void closeEvent(QCloseEvent* _e) override;
private slots:
    void exportarDatos();
    void importarDatos();
    void cerrarSesion();
private:
    ControladorDelivery* controlador;
    SeguimientoTab* seguimiento;
    QTabWidget* pestanas;
    bool sesionCerrada = false;
};
