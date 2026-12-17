#pragma once
#include <string>
#include <vector>
#include "../../model/mensajero.h"

// Serializa los mensajeros (con su vehiculo y estado) en <raiz>/mensajeros/mensajeros.bin
class SerializadorMensajero {
public:
    static std::string archivo(const std::string& _raiz);
    static bool guardar(const std::string& _raiz, const std::vector<MensajeroPtr>& _lista);
    static bool cargar(const std::string& _raiz, std::vector<MensajeroPtr>& _lista);
};
