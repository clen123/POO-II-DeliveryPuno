#pragma once
#include <QWidget>
#include <vector>
#include "../model/orden.h"

class ControladorDelivery;
class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QPushButton;
class QSpinBox;
class QTableWidget;

// Vista del cliente: elegir donde pedir, ver el menu, armar el carrito y pagar.
// El cliente es el de la cuenta con la que se inicio sesion; el administrador elige a nombre de quien pide.
class PedidoTab : public QWidget {
    Q_OBJECT
public:
    PedidoTab(ControladorDelivery* _controlador, bool _esAdmin, const QString& _usuario, QWidget* _parent = nullptr);
signals:
    void pedidoConfirmado(const QString& idOrden);
private slots:
    void recargarCombos();
    void alCambiarTipo();
    void alCambiarEstablecimiento();
    void completarPerfil();
    void agregarProducto();
    void quitarProducto();
    void confirmarYPagar();
    void cancelarPedido();
    void alCambiarPago();
private:
    void mostrarMenu();
    void actualizarCarrito();
    void actualizarEstado();
    EstablecimientoPtr establecimientoActual() const;
    ClientePtr clienteActual() const;

    ControladorDelivery* controlador;
    bool esAdmin;
    QString usuario;
    OrdenPtr orden;                                  // carrito actual (nullptr hasta que se agrega el primer producto)
    std::vector<EstablecimientoPtr> estabMostrados;
    QComboBox* comboTipo;
    QComboBox* comboEstab;
    QComboBox* comboCliente;                         // solo lo usa el administrador
    QLabel* lblCliente;
    QPushButton* btnPerfil;
    QTableWidget* tablaMenu;
    QSpinBox* spinCantidad;
    QPushButton* btnAgregar;
    QTableWidget* tablaCarrito;
    QPushButton* btnQuitar;
    QLabel* lblResumen;
    QComboBox* comboPago;
    QDoubleSpinBox* spinPaga;
    QPushButton* btnPagar;
    QPushButton* btnCancelar;
};
