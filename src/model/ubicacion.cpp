#include "ubicacion.h"
#include <cmath>

Ubicacion::Ubicacion(double _latitud, double _longitud) {
    latitud = _latitud;
    longitud = _longitud;
}
double Ubicacion::getLatitud() const { return latitud; }
double Ubicacion::getLongitud() const { return longitud; }

double Ubicacion::distanciaA(const Ubicacion& _otra) const {
    const double RADIO_TIERRA_KM = 6371.0;
    const double PI = 3.14159265358979323846;
    double lat1 = latitud * PI / 180.0;
    double lat2 = _otra.latitud * PI / 180.0;
    double dLat = (_otra.latitud - latitud) * PI / 180.0;
    double dLon = (_otra.longitud - longitud) * PI / 180.0;
    double a = std::sin(dLat / 2) * std::sin(dLat / 2) +
               std::cos(lat1) * std::cos(lat2) * std::sin(dLon / 2) * std::sin(dLon / 2);
    double c = 2 * std::atan2(std::sqrt(a), std::sqrt(1 - a));
    return RADIO_TIERRA_KM * c;
}
Ubicacion Ubicacion::interpolar(const Ubicacion& _a, const Ubicacion& _b, double _t) {
    return Ubicacion(_a.latitud + (_b.latitud - _a.latitud) * _t,
                     _a.longitud + (_b.longitud - _a.longitud) * _t);
}
