#pragma once
#include <QObject>
#include <QString>
#include <QTimer>
#include "../model/orden.h"

// Simula el ciclo de vida de UNA orden: PENDIENTE -> PREPARANDO -> EN_CAMINO -> ENTREGADO.
// El tiempo es simulado: _minutosPorSegundo minutos de la orden pasan cada segundo real.
class SimuladorOrden : public QObject {
    Q_OBJECT
public:
    SimuladorOrden(OrdenPtr _orden, double _minutosPorSegundo, QObject* _parent = nullptr);
    // Minutos que la orden pasa en su estado actual (el viaje se calcula a 30 km/h)
    static int duracionEstado(const Orden& _orden);
    void iniciar();
signals:
    void estadoCambiado(const QString& idOrden, int minutosEnEstado);
    void progreso(const QString& idOrden, double fraccion);     // solo durante EN_CAMINO (0.0 a 1.0)
    void finalizada(const QString& idOrden, int minutosTotales);
private slots:
    void tick();
private:
    OrdenPtr orden;
    QTimer timer;
    double minutosPorSegundo;
    double restante = 0.0;
    double duracionActual = 0.0;
    int total = 0;
};
