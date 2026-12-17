#include "simuladororden.h"
#include <algorithm>
#include <cmath>

static const int INTERVALO_MS = 100;

SimuladorOrden::SimuladorOrden(OrdenPtr _orden, double _minutosPorSegundo, QObject* _parent)
    : QObject(_parent), orden(std::move(_orden)), minutosPorSegundo(_minutosPorSegundo) {
    timer.setInterval(INTERVALO_MS);
    connect(&timer, &QTimer::timeout, this, &SimuladorOrden::tick);
}

int SimuladorOrden::duracionEstado(const Orden& _orden) {
    switch (_orden.getEstado()) {
        case EstadoOrden::PENDIENTE:  return 1;
        case EstadoOrden::PREPARANDO: return 10;
        case EstadoOrden::EN_CAMINO: {
            int minutos = static_cast<int>(std::ceil(_orden.getDistanciaKm() / 30.0 * 60.0));
            return std::max(1, minutos);
        }
        case EstadoOrden::ENTREGADO:  return 0;
    }
    return 0;
}

void SimuladorOrden::iniciar() {
    duracionActual = restante = duracionEstado(*orden);
    total = 0;
    timer.start();
}

void SimuladorOrden::tick() {
    restante -= minutosPorSegundo * INTERVALO_MS / 1000.0;
    const QString id = QString::fromStdString(orden->getId());
    if (orden->getEstado() == EstadoOrden::EN_CAMINO) {
        double fraccion = 1.0 - restante / duracionActual;
        emit progreso(id, std::min(1.0, std::max(0.0, fraccion)));
    }
    if (restante > 0.0) return;

    int minutos = static_cast<int>(duracionActual);
    total += minutos;
    orden->avanzarEstado();
    emit estadoCambiado(id, minutos);
    if (orden->getEstado() == EstadoOrden::ENTREGADO) {
        timer.stop();
        emit finalizada(id, total);
    } else {
        duracionActual = restante = duracionEstado(*orden);
    }
}
