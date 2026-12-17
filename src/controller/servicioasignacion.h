#pragma once
#include <vector>
#include "../model/orden.h"

class ServicioAsignacion {
public:
    // Mensajero DISPONIBLE mas cercano al origen (nullptr si no hay ninguno)
    static MensajeroPtr buscarMasCercano(const Ubicacion& _origen, const std::vector<MensajeroPtr>& _lista);
    static void asignar(const OrdenPtr& _orden, const MensajeroPtr& _m);
    static void liberar(const MensajeroPtr& _m);
};
