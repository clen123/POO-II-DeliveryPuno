#include "servicioasignacion.h"
#include <algorithm>
#include <iterator>

MensajeroPtr ServicioAsignacion::buscarMasCercano(const Ubicacion& _origen, const std::vector<MensajeroPtr>& _lista) {
    // 1) copy_if: solo los disponibles   2) min_element: el de menor distancia
    std::vector<MensajeroPtr> libres;
    std::copy_if(_lista.begin(), _lista.end(), std::back_inserter(libres),
                 [](const MensajeroPtr& m) { return m->estaDisponible(); });
    if (libres.empty()) return nullptr;
    auto it = std::min_element(libres.begin(), libres.end(),
                               [&](const MensajeroPtr& a, const MensajeroPtr& b) {
                                   return _origen.distanciaA(a->getUbicacion()) < _origen.distanciaA(b->getUbicacion());
                               });
    return *it;
}
void ServicioAsignacion::asignar(const OrdenPtr& _orden, const MensajeroPtr& _m) {
    _orden->setMensajero(_m);
    _m->cambiarEstado(EstadoMensajero::OCUPADO);
}
void ServicioAsignacion::liberar(const MensajeroPtr& _m) {
    _m->cambiarEstado(EstadoMensajero::DISPONIBLE);
}
