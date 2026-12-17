#pragma once
#include <QObject>
#include <QString>
#include <map>
#include <string>
#include <vector>
#include "../model/orden.h"
#include "calculadoratarifa.h"

class BaseDatos;
class SimuladorOrden;

// CONTROLADOR (MVC): une el modelo con las vistas. Las vistas solo llaman a estos metodos
// y reaccionan a las senales; no contienen reglas de negocio.
class ControladorDelivery : public QObject {
    Q_OBJECT
public:
    explicit ControladorDelivery(BaseDatos& _bd, QObject* _parent = nullptr);

    // --- Consultas ---
    const std::vector<EstablecimientoPtr>& establecimientos() const;
    const std::vector<ClientePtr>& clientes() const;
    const std::vector<MensajeroPtr>& mensajeros() const;
    const std::vector<OrdenPtr>& ordenes() const;
    OrdenPtr buscarOrden(const QString& _id) const;
    // Cliente vinculado a una cuenta de usuario (nullptr si la cuenta no tiene perfil de cliente)
    ClientePtr buscarClientePorUsuario(const QString& _usuario) const;
    std::vector<std::string> tiposEstablecimiento() const;
    std::vector<EstablecimientoPtr> establecimientosDeTipo(const std::string& _tipo) const;

    // --- Gestion de entidades ---
    EstablecimientoPtr registrarEstablecimiento(const std::string& _nombre, const std::string& _tipo, double _lat, double _lon);
    void editarEstablecimiento(const EstablecimientoPtr& _e, const std::string& _nombre, const std::string& _tipo, double _lat, double _lon);
    bool eliminarEstablecimiento(const EstablecimientoPtr& _e);
    void agregarItemMenu(const EstablecimientoPtr& _e, const std::string& _nombre, const std::string& _categoria,
                         const std::string& _descripcion, double _precio);
    bool eliminarItemMenu(const EstablecimientoPtr& _e, int _indice);

    ClientePtr registrarCliente(const std::string& _nombre, const std::string& _telefono, const std::string& _direccion, double _lat, double _lon,
                                const std::string& _usuario = "");
    bool eliminarCliente(const ClientePtr& _c);

    // --- Cuentas (login) ---
    // Devuelve el motivo del error ("" si los datos son validos)
    QString validarNuevaCuenta(const QString& _usuario, const QString& _clave, const QString& _confirmacion) const;
    // Crea el usuario (rol CLIENTE) y su perfil de cliente vinculado
    bool crearCuentaCliente(const QString& _usuario, const QString& _clave, const QString& _confirmacion, const std::string& _nombre,
                            const std::string& _telefono, const std::string& _direccion, double _lat, double _lon, QString& _error);

    MensajeroPtr registrarMensajero(const std::string& _nombre, const std::string& _telefono, const std::string& _licencia,
                                    const std::string& _placa, const std::string& _tipoVehiculo, const std::string& _modelo,
                                    double _lat, double _lon);
    void editarMensajero(const MensajeroPtr& _m, const std::string& _nombre, const std::string& _telefono, const std::string& _licencia,
                         const std::string& _placa, const std::string& _tipoVehiculo, const std::string& _modelo, double _lat, double _lon);
    void cambiarEstadoMensajero(const MensajeroPtr& _m, EstadoMensajero _estado);
    bool eliminarMensajero(const MensajeroPtr& _m);

    // --- Ordenes ---
    // Crea el carrito (borrador): calcula distancia y tarifa. Aun no forma parte de las ordenes del sistema.
    OrdenPtr crearOrden(const ClientePtr& _cliente, const EstablecimientoPtr& _establecimiento);
    // Registra la orden (ya pagada), busca el mensajero mas cercano y comienza la simulacion.
    // Devuelve false si no habia mensajero libre (la orden queda PENDIENTE).
    bool confirmarOrden(const OrdenPtr& _orden, const std::string& _metodoPago);
    // Reintenta las ordenes PENDIENTES que no tienen mensajero. Devuelve cuantas se asignaron.
    int procesarPendientes(bool _avisar = true);
    void setEscalaTiempo(double _minutosPorSegundo);

    // --- Persistencia ---
    // Carga las entidades desde SQLite. Devuelve false si la base de datos todavia no tiene datos iniciales.
    bool cargarDesdeBaseDatos();
    // Inserta los datos iniciales (4 establecimientos, 2 clientes, 3 mensajeros) y los guarda en SQLite
    void cargarDatosIniciales();
    // --- Serializacion (JSON): exportar / importar manualmente ---
    // Serializacion binaria (.bin) en src/serializar/<tipo>/<tipo>.bin
    bool guardarDatos();
    bool cargarDatos();

signals:
    void catalogoCambiado();       // establecimientos, menus o clientes
    void mensajerosCambiado();     // mensajeros (estado, ubicacion, altas y bajas)
    void ordenActualizada(const QString& idOrden);
    void progresoEntrega(const QString& idOrden, double fraccion);
    void transaccionGuardada();
    void mensaje(const QString& texto);

private slots:
    // Guarda en SQLite el estado de las entidades (se llama sola cuando algo cambia)
    void persistirEntidades();
private:
    bool procesarOrden(const OrdenPtr& _orden);
    void alEstadoCambiar(const OrdenPtr& _orden, int _minutos);
    void guardarTransaccion(const OrdenPtr& _orden);

    BaseDatos& bd;
    std::vector<EstablecimientoPtr> establecimientos_;
    std::vector<ClientePtr> clientes_;
    std::vector<MensajeroPtr> mensajeros_;
    std::vector<OrdenPtr> ordenes_;
    std::map<std::string, SimuladorOrden*> simuladores;
    CalculadoraTarifa calculadora;
    int contadorOrdenes;
    double escalaTiempo;
    bool persistenciaActiva = true;
};
