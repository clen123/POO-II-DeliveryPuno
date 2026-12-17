#include "serializadorcliente.h"
#include "../binario.h"

std::string SerializadorCliente::archivo(const std::string& _raiz) { return _raiz + "/clientes/clientes.bin"; }

bool SerializadorCliente::guardar(const std::string& _raiz, const std::vector<ClientePtr>& _lista) {
    binario::Escritor w(archivo(_raiz));
    w.u32(static_cast<uint32_t>(_lista.size()));
    for (const ClientePtr& c : _lista) {
        w.texto(c->getNombre());
        w.texto(c->getTelefono());
        w.texto(c->getDireccion());
        w.texto(c->getUsuario());
        w.f64(c->getUbicacion().getLatitud());
        w.f64(c->getUbicacion().getLongitud());
    }
    return w.cerrar();
}

bool SerializadorCliente::cargar(const std::string& _raiz, std::vector<ClientePtr>& _lista) {
    binario::Lector r(archivo(_raiz));
    std::vector<ClientePtr> lista;
    const uint32_t n = r.ok() ? r.cantidad() : 0;
    for (uint32_t k = 0; k < n && r.ok(); k++) {
        std::string nombre = r.texto(), tel = r.texto(), dir = r.texto(), usuario = r.texto();
        const double lat = r.f64(), lon = r.f64();
        auto c = std::make_shared<Cliente>(nombre, tel, dir, Ubicacion(lat, lon));
        c->setUsuario(usuario);
        lista.push_back(c);
    }
    if (!r.ok()) return false;
    _lista = lista;
    return true;
}
