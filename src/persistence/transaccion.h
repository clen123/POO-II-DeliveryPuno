#pragma once
#include <QString>
#include "../model/orden.h"

// Registro de una orden entregada tal como se guarda en la base de datos (tabla "transacciones")
struct Transaccion {
    QString orden;
    QString cliente;
    QString establecimiento;
    QString mensajero;
    double distanciaKm = 0.0;
    double total = 0.0;
    QString estado;
    QString items;
    QString pago;
    QString fecha;

    static Transaccion desdeOrden(const Orden& _orden);
};
