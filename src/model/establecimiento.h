#pragma once
#include <memory>
#include <string>
#include <vector>
#include "ubicacion.h"

class ItemMenu {
private:
    std::string id;
    std::string nombre;
    std::string categoria;
    std::string descripcion;
    double precio;
public:
    ItemMenu(std::string _id, std::string _nombre, std::string _categoria, std::string _descripcion, double _precio);
    const std::string& getId() const;
    const std::string& getNombre() const;
    const std::string& getCategoria() const;
    const std::string& getDescripcion() const;
    double getPrecio() const;
};
using ItemMenuPtr = std::shared_ptr<ItemMenu>;

// Tienda, restaurante, polleria, farmacia... con su menu (items disponibles)
class Establecimiento {
private:
    std::string nombre;
    std::string tipo;
    Ubicacion ubicacion;
    std::vector<ItemMenuPtr> menu;
public:
    Establecimiento(std::string _nombre, std::string _tipo, Ubicacion _ubicacion);
    const std::vector<ItemMenuPtr>& verMenu() const;
    void agregarItem(ItemMenuPtr _item);
    void agregarItem(const std::string& _nombre, const std::string& _categoria, const std::string& _descripcion, double _precio);
    bool eliminarItem(int _indice);
    const std::string& getNombre() const;
    const std::string& getTipo() const;
    const Ubicacion& getUbicacion() const;
    void setNombre(std::string _nombre);
    void setTipo(std::string _tipo);
    void setUbicacion(Ubicacion _ubicacion);
};
using EstablecimientoPtr = std::shared_ptr<Establecimiento>;
