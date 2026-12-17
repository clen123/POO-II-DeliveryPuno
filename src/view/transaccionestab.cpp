#include "transaccionestab.h"
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include "utilsvista.h"
#include "../controller/controladordelivery.h"
#include "../persistence/basedatos.h"

TransaccionesTab::TransaccionesTab(ControladorDelivery* _controlador, BaseDatos& _bd, QWidget* _parent)
    : QWidget(_parent), bd(_bd) {
    auto* raiz = new QVBoxLayout(this);
    auto* fila = new QHBoxLayout();
    auto* btn = new QPushButton("Leer / actualizar");
    lblConteo = new QLabel();
    fila->addWidget(new QLabel("Transacciones guardadas en la base de datos (SQLite):"));
    fila->addWidget(btn);
    fila->addStretch();
    fila->addWidget(lblConteo);
    raiz->addLayout(fila);
    tabla = crearTabla({"Orden", "Cliente", "Establecimiento", "Mensajero", "Km", "Total (S/)", "Estado", "Items", "Pago", "Fecha"});
    raiz->addWidget(tabla);

    connect(btn, &QPushButton::clicked, this, &TransaccionesTab::actualizar);
    connect(_controlador, &ControladorDelivery::transaccionGuardada, this, &TransaccionesTab::actualizar);
    actualizar();
}

void TransaccionesTab::actualizar() {
    std::vector<Transaccion> lista = bd.leerTransacciones();
    tabla->setRowCount(0);
    for (const Transaccion& t : lista) {
        agregarFila(tabla, {t.orden, t.cliente, t.establecimiento, t.mensajero, QString::number(t.distanciaKm, 'f', 2),
                            QString::number(t.total, 'f', 2), t.estado, t.items, t.pago, t.fecha});
    }
    lblConteo->setText("Transacciones guardadas: " + QString::number(lista.size()));
}
