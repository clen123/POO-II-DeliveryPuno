#pragma once

// Coordenada GPS (grados decimales)
class Ubicacion {
private:
    double latitud = 0.0;
    double longitud = 0.0;
public:
    Ubicacion() = default;
    Ubicacion(double _latitud, double _longitud);
    double getLatitud() const;
    double getLongitud() const;
    // Distancia en km (formula de Haversine)
    double distanciaA(const Ubicacion& _otra) const;
    // Punto intermedio entre dos ubicaciones (_t de 0 a 1), usado para animar el recorrido
    static Ubicacion interpolar(const Ubicacion& _a, const Ubicacion& _b, double _t);
};
