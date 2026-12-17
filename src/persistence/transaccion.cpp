#include "transaccion.h"
#include <QDateTime>

Transaccion Transaccion::desdeOrden(const Orden& _orden) {
    Transaccion t;
    t.orden = QString::fromStdString(_orden.getId());
    t.cliente = QString::fromStdString(_orden.getCliente()->getNombre());
    t.establecimiento = QString::fromStdString(_orden.getEstablecimiento()->getNombre());
    t.mensajero = _orden.getMensajero() ? QString::fromStdString(_orden.getMensajero()->getNombre()) : "SIN_ASIGNAR";
    t.distanciaKm = _orden.getDistanciaKm();
    t.total = _orden.calcularTotal();
    t.estado = QString::fromStdString(estadoATexto(_orden.getEstado()));
    QStringList partes;
    for (const DetalleOrden& d : _orden.getDetalles()) {
        partes << QString::fromStdString(d.getItem()->getNombre()) + " x" + QString::number(d.getCantidad());
    }
    t.items = partes.join(";");
    t.pago = _orden.getMetodoPago().empty() ? "SIN_PAGO" : QString::fromStdString(_orden.getMetodoPago());
    t.fecha = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss");
    return t;
}
