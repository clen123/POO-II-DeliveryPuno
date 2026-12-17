#include "tipos.h"

std::string estadoATexto(EstadoOrden _estado) {
    switch (_estado) {
        case EstadoOrden::PENDIENTE:  return "PENDIENTE";
        case EstadoOrden::PREPARANDO: return "PREPARANDO";
        case EstadoOrden::EN_CAMINO:  return "EN_CAMINO";
        case EstadoOrden::ENTREGADO:  return "ENTREGADO";
    }
    return "";
}
std::string estadoMensajeroATexto(EstadoMensajero _estado) {
    return _estado == EstadoMensajero::DISPONIBLE ? "DISPONIBLE" : "OCUPADO";
}
