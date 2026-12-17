#pragma once
#include <memory>
#include <string>
#include "persona.h"
#include "tipos.h"

class Vehiculo {
private:
    std::string placa;
    std::string tipo;
    std::string modelo;
public:
    Vehiculo() = default;
    Vehiculo(std::string _placa, std::string _tipo, std::string _modelo);
    const std::string& getPlaca() const;
    const std::string& getTipo() const;
    const std::string& getModelo() const;
};

class Mensajero : public Persona {
private:
    Vehiculo vehiculo;
    EstadoMensajero estado;
    std::string licencia;
    Ubicacion ubicacion;
public:
    Mensajero(std::string _nombre, std::string _telefono, std::string _licencia, Vehiculo _vehiculo, Ubicacion _ubicacion);
    bool estaDisponible() const;
    void cambiarEstado(EstadoMensajero _nuevoEstado);
    EstadoMensajero getEstado() const;
    const std::string& getLicencia() const;
    void setLicencia(std::string _licencia);
    const Ubicacion& getUbicacion() const;
    void setUbicacion(Ubicacion _ubicacion);
    const Vehiculo& getVehiculo() const;
    void setVehiculo(Vehiculo _vehiculo);
};
using MensajeroPtr = std::shared_ptr<Mensajero>;
