#include "serializadororden.h"
#include "../binario.h"

namespace {
int numeroEstado(EstadoOrden _e) {
    switch (_e) {
        case EstadoOrden::PENDIENTE: return 0;
        case EstadoOrden::PREPARANDO: return 1;
        case EstadoOrden::EN_CAMINO: return 2;
        case EstadoOrden::ENTREGADO: return 3;
    }
    return 0;
}
}

std::string SerializadorOrden::archivo(const std::string& _raiz) { return _raiz + "/ordenes/ordenes.bin"; }

bool SerializadorOrden::guardar(const std::string& _raiz, const std::vector<OrdenPtr>& _lista) {
    binario::Escritor w(archivo(_raiz));
    w.u32(static_cast<uint32_t>(_lista.size()));
    for (const OrdenPtr& o : _lista) {
        w.texto(o->getId());
        w.texto(o->getCliente()->getNombre());
        w.texto(o->getEstablecimiento()->getNombre());
        w.texto(o->getMensajero() ? o->getMensajero()->getNombre() : std::string());
        w.i32(numeroEstado(o->getEstado()));
        w.f64(o->getDistanciaKm());
        w.f64(o->getTarifaEntrega());
        w.texto(o->getMetodoPago());
        w.u8(o->estaConfirmada() ? 1 : 0);
        w.f64(o->getDistanciaMensajeroKm());
        w.u32(static_cast<uint32_t>(o->getDetalles().size()));
        for (const DetalleOrden& d : o->getDetalles()) {
            w.texto(d.getItem()->getId());
            w.i32(d.getCantidad());
        }
    }
    return w.cerrar();
}

bool SerializadorOrden::cargar(const std::string& _raiz, std::vector<OrdenPtr>& _lista,
                               const std::vector<EstablecimientoPtr>& _establecimientos,
                               const std::vector<ClientePtr>& _clientes,
                               const std::vector<MensajeroPtr>& _mensajeros) {
    binario::Lector r(archivo(_raiz));
    std::vector<OrdenPtr> lista;
    const uint32_t n = r.ok() ? r.cantidad() : 0;
    for (uint32_t k = 0; k < n && r.ok(); k++) {
        std::string id = r.texto(), nomCli = r.texto(), nomEst = r.texto(), nomMen = r.texto();
        const int estado = r.i32();
        const double distancia = r.f64(), tarifa = r.f64();
        std::string pago = r.texto();
        const bool confirmada = r.u8() == 1;
        const double distMen = r.f64();
        struct Linea { std::string id; int cantidad; };
        std::vector<Linea> lineas;
        const uint32_t m = r.cantidad();
        for (uint32_t j = 0; j < m && r.ok(); j++) {
            Linea l;
            l.id = r.texto();
            l.cantidad = r.i32();
            lineas.push_back(l);
        }
        if (!r.ok()) break;

        EstablecimientoPtr est;
        for (const auto& e : _establecimientos) if (e->getNombre() == nomEst) { est = e; break; }
        ClientePtr cli;
        for (const auto& c : _clientes) if (c->getNombre() == nomCli) { cli = c; break; }
        if (!est || !cli) continue;

        auto orden = std::make_shared<Orden>(cli, est, distancia, tarifa);
        orden->setId(id);
        orden->setMetodoPago(pago);
        orden->setConfirmada(confirmada);
        orden->setDistanciaMensajeroKm(distMen);
        for (const auto& mj : _mensajeros) if (!nomMen.empty() && mj->getNombre() == nomMen) { orden->setMensajero(mj); break; }
        bool valida = true;
        for (const Linea& l : lineas) {
            ItemMenuPtr item;
            for (const auto& i : est->verMenu()) if (i->getId() == l.id) { item = i; break; }
            if (!item) { valida = false; break; }
            orden->agregarItem(item, l.cantidad);
        }
        if (!valida) continue;
        for (int i = 0; i < estado; i++) orden->avanzarEstado();   // el estado solo avanza hacia adelante
        lista.push_back(orden);
    }
    if (!r.ok()) return false;
    _lista = lista;
    return true;
}
