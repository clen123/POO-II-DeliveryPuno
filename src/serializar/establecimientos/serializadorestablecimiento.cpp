#include "serializadorestablecimiento.h"
#include "../binario.h"

std::string SerializadorEstablecimiento::archivo(const std::string& _raiz) { return _raiz + "/establecimientos/establecimientos.bin"; }

bool SerializadorEstablecimiento::guardar(const std::string& _raiz, const std::vector<EstablecimientoPtr>& _lista) {
    binario::Escritor w(archivo(_raiz));
    w.u32(static_cast<uint32_t>(_lista.size()));
    for (const EstablecimientoPtr& e : _lista) {
        w.texto(e->getNombre());
        w.texto(e->getTipo());
        w.f64(e->getUbicacion().getLatitud());
        w.f64(e->getUbicacion().getLongitud());
        w.u32(static_cast<uint32_t>(e->verMenu().size()));
        for (const ItemMenuPtr& i : e->verMenu()) {
            w.texto(i->getId());
            w.texto(i->getNombre());
            w.texto(i->getCategoria());
            w.texto(i->getDescripcion());
            w.f64(i->getPrecio());
        }
    }
    return w.cerrar();
}

bool SerializadorEstablecimiento::cargar(const std::string& _raiz, std::vector<EstablecimientoPtr>& _lista) {
    binario::Lector r(archivo(_raiz));
    std::vector<EstablecimientoPtr> lista;
    const uint32_t n = r.ok() ? r.cantidad() : 0;
    for (uint32_t k = 0; k < n && r.ok(); k++) {
        std::string nombre = r.texto(), tipo = r.texto();
        const double lat = r.f64(), lon = r.f64();
        auto e = std::make_shared<Establecimiento>(nombre, tipo, Ubicacion(lat, lon));
        const uint32_t m = r.cantidad();
        for (uint32_t j = 0; j < m && r.ok(); j++) {
            std::string id = r.texto(), nom = r.texto(), cat = r.texto(), desc = r.texto();
            const double precio = r.f64();
            e->agregarItem(std::make_shared<ItemMenu>(id, nom, cat, desc, precio));
        }
        lista.push_back(e);
    }
    if (!r.ok()) return false;
    _lista = lista;
    return true;
}
