#pragma once
#include <memory>
#include <string>
#include "ubicacion.h"

class Persona {
protected:
    std::string nombre;
    std::string telefono;
public:
    Persona(std::string _nombre, std::string _telefono);
    virtual ~Persona() = default;
    const std::string& getNombre() const;
    const std::string& getTelefono() const;
    void setNombre(std::string _nombre);
    void setTelefono(std::string _telefono);
};

class Cliente : public Persona {
private:
    std::string direccion;
    Ubicacion ubicacion;
    std::string usuario;   // cuenta de login vinculada ("" si el cliente no tiene cuenta)
public:
    Cliente(std::string _nombre, std::string _telefono, std::string _direccion, Ubicacion _ubicacion);
    const std::string& getDireccion() const;
    const Ubicacion& getUbicacion() const;
    const std::string& getUsuario() const;
    void setUsuario(std::string _usuario);
};
using ClientePtr = std::shared_ptr<Cliente>;
