#pragma once
#include <memory>
#include <string>
#include <vector>
#include "tipos.h"
#include "persona.h"
#include "mensajero.h"
#include "establecimiento.h"

class DetalleOrden {
private:
    ItemMenuPtr item;
    int cantidad;
public:
    DetalleOrden(ItemMenuPtr _item, int _cantidad);
    void sumarCantidad(int _extra);
    double calcularSubtotal() const;
    const ItemMenuPtr& getItem() const;
    int getCantidad() const;
};

class Orden {
private:
    std::string id;
    ClientePtr cliente;
    EstablecimientoPtr establecimiento;
    MensajeroPtr mensajero;
    std::vector<DetalleOrden> detalles;
    EstadoOrden estado;
    double distanciaKm;
    double tarifaEntrega;
    std::string metodoPago;
    bool confirmada;   // false mientras es solo un carrito (borrador)
    double distanciaMensajeroKm = 0.0;   // distancia mensajero -> establecimiento al momento de asignarlo
public:
    Orden(ClientePtr _cliente, EstablecimientoPtr _establecimiento, double _distanciaKm, double _tarifaEntrega);
    void agregarItem(const ItemMenuPtr& _item, int _cantidad);
    bool quitarDetalle(int _indice);
    double calcularSubtotal() const;
    double calcularTotal() const;
    void avanzarEstado();
    const std::string& getId() const;
    void setId(std::string _id);
    const ClientePtr& getCliente() const;
    const EstablecimientoPtr& getEstablecimiento() const;
    const MensajeroPtr& getMensajero() const;
    void setMensajero(MensajeroPtr _mensajero);
    EstadoOrden getEstado() const;
    double getDistanciaKm() const;
    double getTarifaEntrega() const;
    const std::string& getMetodoPago() const;
    void setMetodoPago(std::string _metodo);
    bool estaConfirmada() const;
    void setConfirmada(bool _c);
    const std::vector<DetalleOrden>& getDetalles() const;
    double getDistanciaMensajeroKm() const;
    void setDistanciaMensajeroKm(double _km);
};
using OrdenPtr = std::shared_ptr<Orden>;
