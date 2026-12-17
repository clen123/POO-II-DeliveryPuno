#include "serializador.h"
#include "clientes/serializadorcliente.h"
#include "establecimientos/serializadorestablecimiento.h"
#include "mensajeros/serializadormensajero.h"
#include "ordenes/serializadororden.h"

std::string Serializador::raizPorDefecto() {
#ifdef RAIZ_PROYECTO
    return std::string(RAIZ_PROYECTO) + "/src/serializar";
#else
    return "serializar";
#endif
}

bool Serializador::guardarTodo(const std::string& _raiz,
                               const std::vector<EstablecimientoPtr>& _establecimientos,
                               const std::vector<ClientePtr>& _clientes,
                               const std::vector<MensajeroPtr>& _mensajeros,
                               const std::vector<OrdenPtr>& _ordenes) {
    bool ok = SerializadorEstablecimiento::guardar(_raiz, _establecimientos);
    ok = SerializadorCliente::guardar(_raiz, _clientes) && ok;
    ok = SerializadorMensajero::guardar(_raiz, _mensajeros) && ok;
    ok = SerializadorOrden::guardar(_raiz, _ordenes) && ok;
    return ok;
}

bool Serializador::cargarTodo(const std::string& _raiz,
                              std::vector<EstablecimientoPtr>& _establecimientos,
                              std::vector<ClientePtr>& _clientes,
                              std::vector<MensajeroPtr>& _mensajeros,
                              std::vector<OrdenPtr>& _ordenes) {
    std::vector<EstablecimientoPtr> est;
    std::vector<ClientePtr> cli;
    std::vector<MensajeroPtr> men;
    std::vector<OrdenPtr> ord;
    if (!SerializadorEstablecimiento::cargar(_raiz, est)) return false;
    if (!SerializadorCliente::cargar(_raiz, cli)) return false;
    if (!SerializadorMensajero::cargar(_raiz, men)) return false;
    if (!SerializadorOrden::cargar(_raiz, ord, est, cli, men)) return false;
    _establecimientos = est;
    _clientes = cli;
    _mensajeros = men;
    _ordenes = ord;
    return true;
}
