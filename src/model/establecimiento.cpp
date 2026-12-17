#include "establecimiento.h"
#include <utility>

ItemMenu::ItemMenu(std::string _id, std::string _nombre, std::string _categoria, std::string _descripcion, double _precio)
    : id(std::move(_id)), nombre(std::move(_nombre)), categoria(std::move(_categoria)),
      descripcion(std::move(_descripcion)), precio(_precio) {}
const std::string& ItemMenu::getId() const { return id; }
const std::string& ItemMenu::getNombre() const { return nombre; }
const std::string& ItemMenu::getCategoria() const { return categoria; }
const std::string& ItemMenu::getDescripcion() const { return descripcion; }
double ItemMenu::getPrecio() const { return precio; }

Establecimiento::Establecimiento(std::string _nombre, std::string _tipo, Ubicacion _ubicacion)
    : nombre(std::move(_nombre)), tipo(std::move(_tipo)), ubicacion(_ubicacion) {}
const std::vector<ItemMenuPtr>& Establecimiento::verMenu() const { return menu; }
void Establecimiento::agregarItem(ItemMenuPtr _item) { menu.push_back(std::move(_item)); }
void Establecimiento::agregarItem(const std::string& _nombre, const std::string& _categoria, const std::string& _descripcion, double _precio) {
    std::string id = std::to_string(menu.size() + 1);
    menu.push_back(std::make_shared<ItemMenu>(id, _nombre, _categoria, _descripcion, _precio));
}
bool Establecimiento::eliminarItem(int _indice) {
    if (_indice < 0 || _indice >= static_cast<int>(menu.size())) return false;
    menu.erase(menu.begin() + _indice);
    return true;
}
const std::string& Establecimiento::getNombre() const { return nombre; }
const std::string& Establecimiento::getTipo() const { return tipo; }
const Ubicacion& Establecimiento::getUbicacion() const { return ubicacion; }
void Establecimiento::setNombre(std::string _nombre) { nombre = std::move(_nombre); }
void Establecimiento::setTipo(std::string _tipo) { tipo = std::move(_tipo); }
void Establecimiento::setUbicacion(Ubicacion _ubicacion) { ubicacion = _ubicacion; }
