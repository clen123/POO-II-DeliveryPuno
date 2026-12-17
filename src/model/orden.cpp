#include "orden.h"
#include <algorithm>
#include <numeric>
#include <utility>

DetalleOrden::DetalleOrden(ItemMenuPtr _item, int _cantidad) : item(std::move(_item)), cantidad(_cantidad) {}
void DetalleOrden::sumarCantidad(int _extra) { cantidad += _extra; }
double DetalleOrden::calcularSubtotal() const { return item->getPrecio() * cantidad; }
const ItemMenuPtr& DetalleOrden::getItem() const { return item; }
int DetalleOrden::getCantidad() const { return cantidad; }

Orden::Orden(ClientePtr _cliente, EstablecimientoPtr _establecimiento, double _distanciaKm, double _tarifaEntrega)
    : cliente(std::move(_cliente)), establecimiento(std::move(_establecimiento)), mensajero(nullptr),
      estado(EstadoOrden::PENDIENTE), distanciaKm(_distanciaKm), tarifaEntrega(_tarifaEntrega), confirmada(false) {}

// Si el producto ya esta en el carrito solo se suma la cantidad (std::find_if)
void Orden::agregarItem(const ItemMenuPtr& _item, int _cantidad) {
    auto it = std::find_if(detalles.begin(), detalles.end(),
                           [&](const DetalleOrden& d) { return d.getItem() == _item; });
    if (it != detalles.end()) it->sumarCantidad(_cantidad);
    else detalles.emplace_back(_item, _cantidad);
}
bool Orden::quitarDetalle(int _indice) {
    if (_indice < 0 || _indice >= static_cast<int>(detalles.size())) return false;
    detalles.erase(detalles.begin() + _indice);
    return true;
}
// std::accumulate recorre los detalles y suma los subtotales
double Orden::calcularSubtotal() const {
    return std::accumulate(detalles.begin(), detalles.end(), 0.0,
                           [](double acc, const DetalleOrden& d) { return acc + d.calcularSubtotal(); });
}
double Orden::calcularTotal() const { return calcularSubtotal() + tarifaEntrega; }
void Orden::avanzarEstado() {
    if (estado == EstadoOrden::PENDIENTE) estado = EstadoOrden::PREPARANDO;
    else if (estado == EstadoOrden::PREPARANDO) estado = EstadoOrden::EN_CAMINO;
    else if (estado == EstadoOrden::EN_CAMINO) estado = EstadoOrden::ENTREGADO;
}
const std::string& Orden::getId() const { return id; }
void Orden::setId(std::string _id) { id = std::move(_id); }
const ClientePtr& Orden::getCliente() const { return cliente; }
const EstablecimientoPtr& Orden::getEstablecimiento() const { return establecimiento; }
const MensajeroPtr& Orden::getMensajero() const { return mensajero; }
void Orden::setMensajero(MensajeroPtr _mensajero) { mensajero = std::move(_mensajero); }
EstadoOrden Orden::getEstado() const { return estado; }
double Orden::getDistanciaKm() const { return distanciaKm; }
double Orden::getTarifaEntrega() const { return tarifaEntrega; }
const std::string& Orden::getMetodoPago() const { return metodoPago; }
void Orden::setMetodoPago(std::string _metodo) { metodoPago = std::move(_metodo); }
bool Orden::estaConfirmada() const { return confirmada; }
void Orden::setConfirmada(bool _c) { confirmada = _c; }
const std::vector<DetalleOrden>& Orden::getDetalles() const { return detalles; }
double Orden::getDistanciaMensajeroKm() const { return distanciaMensajeroKm; }
void Orden::setDistanciaMensajeroKm(double _km) { distanciaMensajeroKm = _km; }
