#pragma once
#include <string>
#include <vector>
#include "../model/orden.h"

// Fachada de la serializacion. Cada tipo de objeto se guarda en un archivo .bin dentro de su propia subcarpeta:
//   serializar/establecimientos/establecimientos.bin   serializar/clientes/clientes.bin
//   serializar/mensajeros/mensajeros.bin               serializar/ordenes/ordenes.bin
class Serializador {
public:
    // Carpeta "serializar" del proyecto (src/serializar); si no se conoce, una carpeta "serializar" junto al ejecutable
    static std::string raizPorDefecto();

    static bool guardarTodo(const std::string& _raiz,
                            const std::vector<EstablecimientoPtr>& _establecimientos,
                            const std::vector<ClientePtr>& _clientes,
                            const std::vector<MensajeroPtr>& _mensajeros,
                            const std::vector<OrdenPtr>& _ordenes);
    // Carga los cuatro archivos; si alguno falta o esta danado devuelve false y no cambia nada
    static bool cargarTodo(const std::string& _raiz,
                           std::vector<EstablecimientoPtr>& _establecimientos,
                           std::vector<ClientePtr>& _clientes,
                           std::vector<MensajeroPtr>& _mensajeros,
                           std::vector<OrdenPtr>& _ordenes);
};
