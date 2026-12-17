#pragma once
#include <string>
#include <vector>
#include "../../model/establecimiento.h"

// Serializa los establecimientos (con su menu) en <raiz>/establecimientos/establecimientos.bin
class SerializadorEstablecimiento {
public:
    static std::string archivo(const std::string& _raiz);
    static bool guardar(const std::string& _raiz, const std::vector<EstablecimientoPtr>& _lista);
    static bool cargar(const std::string& _raiz, std::vector<EstablecimientoPtr>& _lista);
};
