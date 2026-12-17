#include "serializadormensajero.h"
#include "../binario.h"

std::string SerializadorMensajero::archivo(const std::string& _raiz) { return _raiz + "/mensajeros/mensajeros.bin"; }

bool SerializadorMensajero::guardar(const std::string& _raiz, const std::vector<MensajeroPtr>& _lista) {
    binario::Escritor w(archivo(_raiz));
    w.u32(static_cast<uint32_t>(_lista.size()));
    for (const MensajeroPtr& m : _lista) {
        w.texto(m->getNombre());
        w.texto(m->getTelefono());
        w.texto(m->getLicencia());
        w.texto(m->getVehiculo().getPlaca());
        w.texto(m->getVehiculo().getTipo());
        w.texto(m->getVehiculo().getModelo());
        w.f64(m->getUbicacion().getLatitud());
        w.f64(m->getUbicacion().getLongitud());
        w.u8(m->getEstado() == EstadoMensajero::OCUPADO ? 1 : 0);
    }
    return w.cerrar();
}

bool SerializadorMensajero::cargar(const std::string& _raiz, std::vector<MensajeroPtr>& _lista) {
    binario::Lector r(archivo(_raiz));
    std::vector<MensajeroPtr> lista;
    const uint32_t n = r.ok() ? r.cantidad() : 0;
    for (uint32_t k = 0; k < n && r.ok(); k++) {
        std::string nombre = r.texto(), tel = r.texto(), lic = r.texto(), placa = r.texto(), tipo = r.texto(), modelo = r.texto();
        const double lat = r.f64(), lon = r.f64();
        const uint8_t estado = r.u8();
        auto m = std::make_shared<Mensajero>(nombre, tel, lic, Vehiculo(placa, tipo, modelo), Ubicacion(lat, lon));
        m->cambiarEstado(estado == 1 ? EstadoMensajero::OCUPADO : EstadoMensajero::DISPONIBLE);
        lista.push_back(m);
    }
    if (!r.ok()) return false;
    _lista = lista;
    return true;
}
