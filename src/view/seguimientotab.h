#pragma once
#include <QWidget>

class ControladorDelivery;
class LineaTiempoWidget;
class MapaWidget;
class QDoubleSpinBox;
class QLabel;
class QPlainTextEdit;
class QTableWidget;

// Vista de seguimiento: mapa GPS, lista de ordenes, detalle con el mensajero asignado,
// linea de tiempo de estados y bitacora del trazado.
// El administrador ve todas las ordenes; el cliente solo las suyas.
class SeguimientoTab : public QWidget {
    Q_OBJECT
public:
    SeguimientoTab(ControladorDelivery* _controlador, bool _esAdmin, const QString& _usuario, QWidget* _parent = nullptr);
    void seguir(const QString& _idOrden);
private slots:
    void refrescarTabla();
    void alSeleccionar();
    void actualizarDetalle();
    void agregarLog(const QString& _texto);
    void procesarPendientes();
private:
    ControladorDelivery* controlador;
    bool esAdmin;
    QString usuario;
    MapaWidget* mapa;
    QTableWidget* tabla;
    LineaTiempoWidget* lineaTiempo;
    QLabel* lblDetalle;
    QPlainTextEdit* log;
    QDoubleSpinBox* spinEscala;
};
