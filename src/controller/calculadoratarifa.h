#pragma once
#include "../model/tipos.h"

class CalculadoraTarifa {
private:
    double tarifaBase;
    double tarifaPorKm;
public:
    CalculadoraTarifa(double _tarifaBase, double _tarifaPorKm) : tarifaBase(_tarifaBase), tarifaPorKm(_tarifaPorKm) {}
    double calcular(double _distanciaKm) const { return redondear2(tarifaBase + tarifaPorKm * _distanciaKm); }
};
