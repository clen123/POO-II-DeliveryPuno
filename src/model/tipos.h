#pragma once
#include <string>
#include <cmath>
#include <cstdio>

enum class EstadoMensajero { DISPONIBLE, OCUPADO };
enum class EstadoOrden { PENDIENTE, PREPARANDO, EN_CAMINO, ENTREGADO };

std::string estadoATexto(EstadoOrden _estado);
std::string estadoMensajeroATexto(EstadoMensajero _estado);

// Utilidades de formato (dinero y numeros siempre con 2 decimales)
inline std::string dec(double _v, int _n = 2) {
    char buffer[64];
    snprintf(buffer, sizeof(buffer), "%.*f", _n, _v);
    return std::string(buffer);
}
inline std::string soles(double _v) { return "S/ " + dec(_v); }
inline double redondear2(double _v) { return std::round(_v * 100.0) / 100.0; }
