#include "mensajero.h"
#include <utility>

Vehiculo::Vehiculo(std::string _placa, std::string _tipo, std::string _modelo)
    : placa(std::move(_placa)), tipo(std::move(_tipo)), modelo(std::move(_modelo)) {}
const std::string& Vehiculo::getPlaca() const { return placa; }
const std::string& Vehiculo::getTipo() const { return tipo; }
const std::string& Vehiculo::getModelo() const { return modelo; }

Mensajero::Mensajero(std::string _nombre, std::string _telefono, std::string _licencia, Vehiculo _vehiculo, Ubicacion _ubicacion)
    : Persona(std::move(_nombre), std::move(_telefono)), vehiculo(std::move(_vehiculo)),
      estado(EstadoMensajero::DISPONIBLE), licencia(std::move(_licencia)), ubicacion(_ubicacion) {}
bool Mensajero::estaDisponible() const { return estado == EstadoMensajero::DISPONIBLE; }
void Mensajero::cambiarEstado(EstadoMensajero _nuevoEstado) { estado = _nuevoEstado; }
EstadoMensajero Mensajero::getEstado() const { return estado; }
const std::string& Mensajero::getLicencia() const { return licencia; }
void Mensajero::setLicencia(std::string _licencia) { licencia = std::move(_licencia); }
const Ubicacion& Mensajero::getUbicacion() const { return ubicacion; }
void Mensajero::setUbicacion(Ubicacion _ubicacion) { ubicacion = _ubicacion; }
const Vehiculo& Mensajero::getVehiculo() const { return vehiculo; }
void Mensajero::setVehiculo(Vehiculo _vehiculo) { vehiculo = std::move(_vehiculo); }
