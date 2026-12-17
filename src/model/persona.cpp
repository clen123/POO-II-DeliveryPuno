#include "persona.h"
#include <utility>

Persona::Persona(std::string _nombre, std::string _telefono)
    : nombre(std::move(_nombre)), telefono(std::move(_telefono)) {}
const std::string& Persona::getNombre() const { return nombre; }
const std::string& Persona::getTelefono() const { return telefono; }
void Persona::setNombre(std::string _nombre) { nombre = std::move(_nombre); }
void Persona::setTelefono(std::string _telefono) { telefono = std::move(_telefono); }

Cliente::Cliente(std::string _nombre, std::string _telefono, std::string _direccion, Ubicacion _ubicacion)
    : Persona(std::move(_nombre), std::move(_telefono)), direccion(std::move(_direccion)), ubicacion(_ubicacion) {}
const std::string& Cliente::getDireccion() const { return direccion; }
const Ubicacion& Cliente::getUbicacion() const { return ubicacion; }
const std::string& Cliente::getUsuario() const { return usuario; }
void Cliente::setUsuario(std::string _usuario) { usuario = std::move(_usuario); }
