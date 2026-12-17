#pragma once
#include <string>
#include <vector>
#include "../../model/orden.h"

// Serializa las ordenes (con sus detalles) en <raiz>/ordenes/ordenes.bin.
// El cliente, el establecimiento y el mensajero se guardan por nombre y cada detalle por el id del item del menu;
// al cargar se buscan en las listas recibidas. Las ordenes cuyos datos ya no existen se omiten.
class SerializadorOrden {
public:
    static std::string archivo(const std::string& _raiz);
    static bool guardar(const std::string& _raiz, const std::vector<OrdenPtr>& _lista);
    static bool cargar(const std::string& _raiz, std::vector<OrdenPtr>& _lista,
                       const std::vector<EstablecimientoPtr>& _establecimientos,
                       const std::vector<ClientePtr>& _clientes,
                       const std::vector<MensajeroPtr>& _mensajeros);
};
