#pragma once
#include <QWidget>

class ControladorDelivery;
class QTableWidget;

// Vista del administrador: gestion de establecimientos (y su menu), clientes y mensajeros
class EntidadesTab : public QWidget {
    Q_OBJECT
public:
    explicit EntidadesTab(ControladorDelivery* _controlador, QWidget* _parent = nullptr);
private slots:
    void refrescarEstablecimientos();
    void refrescarMenu();
    void refrescarClientes();
    void refrescarMensajeros();
    void agregarEstablecimiento();
    void editarEstablecimiento();
    void eliminarEstablecimiento();
    void agregarItem();
    void eliminarItem();
    void agregarCliente();
    void eliminarCliente();
    void agregarMensajero();
    void editarMensajero();
    void cambiarEstadoMensajero();
    void eliminarMensajero();
private:
    QWidget* crearPaginaEstablecimientos();
    QWidget* crearPaginaClientes();
    QWidget* crearPaginaMensajeros();
    bool confirmar(const QString& _texto);

    ControladorDelivery* controlador;
    QTableWidget* tablaEstab;
    QTableWidget* tablaMenu;
    QTableWidget* tablaClientes;
    QTableWidget* tablaMensajeros;
};
