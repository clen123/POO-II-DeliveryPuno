#pragma once
#include <string>
#include <vector>
#include "../../model/persona.h"

// Serializa los clientes en <raiz>/clientes/clientes.bin
class SerializadorCliente {
public:
    static std::string archivo(const std::string& _raiz);
    static bool guardar(const std::string& _raiz, const std::vector<ClientePtr>& _lista);
    static bool cargar(const std::string& _raiz, std::vector<ClientePtr>& _lista);
};
