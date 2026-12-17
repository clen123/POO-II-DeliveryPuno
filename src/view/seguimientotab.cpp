#include "seguimientotab.h"
#include <QDoubleSpinBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSplitter>
#include <QTime>
#include <QVBoxLayout>
#include "lineatiempowidget.h"
#include "mapawidget.h"
#include "utilsvista.h"
#include "../controller/controladordelivery.h"

SeguimientoTab::SeguimientoTab(ControladorDelivery* _controlador, bool _esAdmin, const QString& _usuario, QWidget* _parent)
    : QWidget(_parent), controlador(_controlador), esAdmin(_esAdmin), usuario(_usuario) {
    auto* raiz = new QVBoxLayout(this);

    auto* arriba = new QSplitter(Qt::Horizontal);
    mapa = new MapaWidget(controlador);
    arriba->addWidget(mapa);

    // Panel derecho: ordenes, linea de tiempo y detalle
    auto* panel = new QWidget();
    auto* vPanel = new QVBoxLayout(panel);
    vPanel->setContentsMargins(0, 0, 0, 0);
    vPanel->addWidget(new QLabel(esAdmin ? "<b>Todas las ordenes</b>" : "<b>Mis pedidos</b>"));
    if (esAdmin) tabla = crearTabla({"Orden", "Cliente", "Establecimiento", "Mensajero", "Estado", "Total"});
    else tabla = crearTabla({"Orden", "Establecimiento", "Mensajero", "Estado", "Total"});
    vPanel->addWidget(tabla, 2);
    lineaTiempo = new LineaTiempoWidget();
    vPanel->addWidget(lineaTiempo);
    lblDetalle = new QLabel();
    lblDetalle->setWordWrap(true);
    lblDetalle->setTextFormat(Qt::RichText);
    lblDetalle->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    vPanel->addWidget(lblDetalle, 1);
    panel->setMinimumWidth(430);
    arriba->addWidget(panel);
    arriba->setStretchFactor(0, 3);
    arriba->setStretchFactor(1, 2);
    arriba->setSizes({700, 480});

    // Controles tecnicos: solo el administrador
    auto* controles = new QHBoxLayout();
    spinEscala = new QDoubleSpinBox();
    spinEscala->setRange(0.2, 60.0);
    spinEscala->setValue(0.6);   // una entrega completa dura unos 25 segundos
    spinEscala->setSuffix(" min/seg");
    if (esAdmin) {
        controles->addWidget(new QLabel("Velocidad de la simulacion:"));
        controles->addWidget(spinEscala);
        controles->addStretch();
        auto* btnPend = new QPushButton("Procesar ordenes pendientes");
        connect(btnPend, &QPushButton::clicked, this, &SeguimientoTab::procesarPendientes);
        controles->addWidget(btnPend);
    }
    log = new QPlainTextEdit();
    log->setReadOnly(true);

    raiz->addWidget(arriba, 4);
    if (esAdmin) raiz->addLayout(controles);
    raiz->addWidget(new QLabel("Trazado de la orden:"));
    raiz->addWidget(log, 1);

    connect(controlador, &ControladorDelivery::ordenActualizada, this, &SeguimientoTab::refrescarTabla);
    connect(controlador, &ControladorDelivery::progresoEntrega, mapa, &MapaWidget::actualizarProgreso);
    connect(controlador, &ControladorDelivery::mensajerosCambiado, mapa, &MapaWidget::refrescar);
    connect(controlador, &ControladorDelivery::catalogoCambiado, mapa, &MapaWidget::refrescar);
    connect(controlador, &ControladorDelivery::mensaje, this, &SeguimientoTab::agregarLog);
    connect(tabla, &QTableWidget::itemSelectionChanged, this, &SeguimientoTab::alSeleccionar);
    connect(spinEscala, QOverload<double>::of(&QDoubleSpinBox::valueChanged), controlador, &ControladorDelivery::setEscalaTiempo);
    controlador->setEscalaTiempo(spinEscala->value());
    refrescarTabla();
}

void SeguimientoTab::seguir(const QString& _idOrden) {
    mapa->seguirOrden(_idOrden);
    for (int i = 0; i < tabla->rowCount(); i++) {
        if (tabla->item(i, 0)->text() == _idOrden) tabla->selectRow(i);
    }
    actualizarDetalle();
}

void SeguimientoTab::refrescarTabla() {
    int filaSel = tabla->currentRow();
    QString idSel = filaSel >= 0 ? tabla->item(filaSel, 0)->text() : QString();
    tabla->blockSignals(true);
    tabla->setRowCount(0);
    for (const OrdenPtr& o : controlador->ordenes()) {
        // El cliente solo ve sus propias ordenes
        if (!esAdmin && qs(o->getCliente()->getUsuario()) != usuario) continue;
        QString mensajero = o->getMensajero() ? qs(o->getMensajero()->getNombre()) : "(sin asignar)";
        QStringList fila = {qs(o->getId())};
        if (esAdmin) fila << qs(o->getCliente()->getNombre());
        fila << qs(o->getEstablecimiento()->getNombre()) << mensajero << qs(estadoATexto(o->getEstado())) << solesQ(o->calcularTotal());
        agregarFila(tabla, fila);
        if (qs(o->getId()) == idSel) tabla->selectRow(tabla->rowCount() - 1);
    }
    tabla->blockSignals(false);
    mapa->refrescar();
    actualizarDetalle();
}

void SeguimientoTab::alSeleccionar() {
    int fila = tabla->currentRow();
    if (fila >= 0) mapa->seguirOrden(tabla->item(fila, 0)->text());
    actualizarDetalle();
}

// Panel de detalle: mensajero asignado, distancias, tarifa y total de la orden seleccionada
void SeguimientoTab::actualizarDetalle() {
    int fila = tabla->currentRow();
    OrdenPtr o = fila >= 0 ? controlador->buscarOrden(tabla->item(fila, 0)->text()) : nullptr;
    if (!o) {
        lineaTiempo->setEstado(-1);
        lblDetalle->setText("<i>Selecciona un pedido para ver su detalle.</i>");
        return;
    }
    const bool esperando = !o->getMensajero() && o->getEstado() == EstadoOrden::PENDIENTE;
    lineaTiempo->setEstado(static_cast<int>(o->getEstado()), esperando);

    QString html = "<b>" + qs(o->getId()) + "</b> - " + qs(o->getEstablecimiento()->getNombre()) + " &rarr; " + qs(o->getCliente()->getNombre()) + "<br>";
    if (o->getMensajero()) {
        const MensajeroPtr m = o->getMensajero();
        html += "<b>Mensajero asignado:</b> " + qs(m->getNombre()) + " (" + qs(m->getVehiculo().getTipo() + " " + m->getVehiculo().getModelo()) +
                ", placa " + qs(m->getVehiculo().getPlaca()) + ")<br>"
                "<b>Distancia del mensajero al establecimiento:</b> " + QString::number(o->getDistanciaMensajeroKm(), 'f', 2) + " km<br>";
    } else if (esperando) {
        html += "<span style='color:#d93025'><b>Sin mensajero libre.</b> La orden esta PENDIENTE y se asignara sola cuando un mensajero quede disponible.</span><br>";
    }
    html += "<b>Ruta establecimiento &rarr; cliente:</b> " + QString::number(o->getDistanciaKm(), 'f', 2) + " km<br>"
            "<b>Tarifa de entrega:</b> " + solesQ(o->getTarifaEntrega()) + " | <b>Total:</b> " + solesQ(o->calcularTotal()) + "<br>"
            "<b>Pago:</b> " + qs(o->getMetodoPago());
    lblDetalle->setText(html);
}

void SeguimientoTab::agregarLog(const QString& _texto) {
    log->appendPlainText("[" + QTime::currentTime().toString("HH:mm:ss") + "] " + _texto);
}

void SeguimientoTab::procesarPendientes() {
    int n = controlador->procesarPendientes();
    agregarLog(QString::number(n) + " orden(es) pendiente(s) asignada(s).");
}
