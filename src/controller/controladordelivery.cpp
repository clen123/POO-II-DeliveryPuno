#include "controladordelivery.h"
#include <QDebug>
#include <algorithm>
#include "simuladororden.h"
#include "servicioasignacion.h"
#include "../persistence/basedatos.h"
#include "../serializar/serializador.h"

// Quita un elemento de un vector de shared_ptr (los objetos viejos siguen vivos mientras
// alguna orden los use, por eso se usan shared_ptr).
template <typename T>
static bool quitarDeLista(std::vector<std::shared_ptr<T>>& _lista, const std::shared_ptr<T>& _elemento) {
    auto it = std::find(_lista.begin(), _lista.end(), _elemento);
    if (it == _lista.end()) return false;
    _lista.erase(it);
    return true;
}

ControladorDelivery::ControladorDelivery(BaseDatos& _bd, QObject* _parent)
    : QObject(_parent), bd(_bd), calculadora(3.0, 1.5), escalaTiempo(0.6) {
    contadorOrdenes = bd.contarTransacciones();
    // Cualquier cambio en las entidades se guarda solo en SQLite
    connect(this, &ControladorDelivery::catalogoCambiado, this, &ControladorDelivery::persistirEntidades);
    connect(this, &ControladorDelivery::mensajerosCambiado, this, &ControladorDelivery::persistirEntidades);
    // Las ordenes tambien se serializan solas (.bin) cada vez que cambian
    connect(this, &ControladorDelivery::ordenActualizada, this, [this](const QString&) {
        if (persistenciaActiva) guardarDatos();
    });
}

void ControladorDelivery::persistirEntidades() {
    if (!persistenciaActiva) return;
    if (!bd.guardarEntidades(establecimientos_, clientes_, mensajeros_)) {
        emit mensaje("Error al guardar en la base de datos: " + bd.ultimoError());
    }
    // Ademas se serializan los objetos en archivos .bin (carpeta serializar)
    if (!guardarDatos()) emit mensaje("Aviso: no se pudieron escribir los archivos .bin de la carpeta serializar.");
}

// ---------------- Consultas ----------------
const std::vector<EstablecimientoPtr>& ControladorDelivery::establecimientos() const { return establecimientos_; }
const std::vector<ClientePtr>& ControladorDelivery::clientes() const { return clientes_; }
const std::vector<MensajeroPtr>& ControladorDelivery::mensajeros() const { return mensajeros_; }
const std::vector<OrdenPtr>& ControladorDelivery::ordenes() const { return ordenes_; }

OrdenPtr ControladorDelivery::buscarOrden(const QString& _id) const {
    auto it = std::find_if(ordenes_.begin(), ordenes_.end(),
                           [&](const OrdenPtr& o) { return QString::fromStdString(o->getId()) == _id; });
    return it == ordenes_.end() ? nullptr : *it;
}

ClientePtr ControladorDelivery::buscarClientePorUsuario(const QString& _usuario) const {
    if (_usuario.isEmpty()) return nullptr;
    auto it = std::find_if(clientes_.begin(), clientes_.end(),
                           [&](const ClientePtr& c) { return QString::fromStdString(c->getUsuario()) == _usuario; });
    return it == clientes_.end() ? nullptr : *it;
}

std::vector<std::string> ControladorDelivery::tiposEstablecimiento() const {
    std::vector<std::string> tipos;
    for (const EstablecimientoPtr& e : establecimientos_) tipos.push_back(e->getTipo());
    std::sort(tipos.begin(), tipos.end());
    tipos.erase(std::unique(tipos.begin(), tipos.end()), tipos.end());
    return tipos;
}

std::vector<EstablecimientoPtr> ControladorDelivery::establecimientosDeTipo(const std::string& _tipo) const {
    std::vector<EstablecimientoPtr> filtrados;
    std::copy_if(establecimientos_.begin(), establecimientos_.end(), std::back_inserter(filtrados),
                 [&](const EstablecimientoPtr& e) { return e->getTipo() == _tipo; });
    return filtrados;
}

// ---------------- Establecimientos ----------------
EstablecimientoPtr ControladorDelivery::registrarEstablecimiento(const std::string& _nombre, const std::string& _tipo, double _lat, double _lon) {
    auto e = std::make_shared<Establecimiento>(_nombre, _tipo, Ubicacion(_lat, _lon));
    establecimientos_.push_back(e);
    emit catalogoCambiado();
    return e;
}
void ControladorDelivery::editarEstablecimiento(const EstablecimientoPtr& _e, const std::string& _nombre, const std::string& _tipo, double _lat, double _lon) {
    _e->setNombre(_nombre);
    _e->setTipo(_tipo);
    _e->setUbicacion(Ubicacion(_lat, _lon));
    emit catalogoCambiado();
}
bool ControladorDelivery::eliminarEstablecimiento(const EstablecimientoPtr& _e) {
    bool ok = quitarDeLista(establecimientos_, _e);
    if (ok) emit catalogoCambiado();
    return ok;
}
void ControladorDelivery::agregarItemMenu(const EstablecimientoPtr& _e, const std::string& _nombre, const std::string& _categoria,
                                          const std::string& _descripcion, double _precio) {
    _e->agregarItem(_nombre, _categoria, _descripcion, _precio);
    emit catalogoCambiado();
}
bool ControladorDelivery::eliminarItemMenu(const EstablecimientoPtr& _e, int _indice) {
    bool ok = _e->eliminarItem(_indice);
    if (ok) emit catalogoCambiado();
    return ok;
}

// ---------------- Clientes ----------------
ClientePtr ControladorDelivery::registrarCliente(const std::string& _nombre, const std::string& _telefono, const std::string& _direccion, double _lat, double _lon,
                                                 const std::string& _usuario) {
    auto c = std::make_shared<Cliente>(_nombre, _telefono, _direccion, Ubicacion(_lat, _lon));
    c->setUsuario(_usuario);
    clientes_.push_back(c);
    emit catalogoCambiado();
    return c;
}
bool ControladorDelivery::eliminarCliente(const ClientePtr& _c) {
    bool ok = quitarDeLista(clientes_, _c);
    if (ok) emit catalogoCambiado();
    return ok;
}

// ---------------- Cuentas ----------------
QString ControladorDelivery::validarNuevaCuenta(const QString& _usuario, const QString& _clave, const QString& _confirmacion) const {
    const QString u = _usuario.trimmed();
    if (u.isEmpty()) return "El usuario no puede quedar vacio.";
    if (u.contains(' ')) return "El usuario no puede tener espacios.";
    if (_clave.size() < 4) return "La clave debe tener al menos 4 caracteres.";
    if (_clave != _confirmacion) return "Las claves no coinciden.";
    if (bd.existeUsuario(u)) return "Ese usuario ya existe. Elige otro.";
    return QString();
}

bool ControladorDelivery::crearCuentaCliente(const QString& _usuario, const QString& _clave, const QString& _confirmacion, const std::string& _nombre,
                                             const std::string& _telefono, const std::string& _direccion, double _lat, double _lon, QString& _error) {
    _error = validarNuevaCuenta(_usuario, _clave, _confirmacion);
    if (!_error.isEmpty()) return false;
    const QString u = _usuario.trimmed();
    if (!bd.crearUsuario(u, _clave, "CLIENTE")) {
        _error = "No se pudo crear la cuenta: " + bd.ultimoError();
        return false;
    }
    registrarCliente(_nombre, _telefono, _direccion, _lat, _lon, u.toStdString());
    return true;
}

// ---------------- Mensajeros ----------------
MensajeroPtr ControladorDelivery::registrarMensajero(const std::string& _nombre, const std::string& _telefono, const std::string& _licencia,
                                                     const std::string& _placa, const std::string& _tipoVehiculo, const std::string& _modelo,
                                                     double _lat, double _lon) {
    auto m = std::make_shared<Mensajero>(_nombre, _telefono, _licencia, Vehiculo(_placa, _tipoVehiculo, _modelo), Ubicacion(_lat, _lon));
    mensajeros_.push_back(m);
    emit mensajerosCambiado();
    procesarPendientes(false);   // si habia ordenes esperando, el nuevo mensajero las toma
    return m;
}
void ControladorDelivery::editarMensajero(const MensajeroPtr& _m, const std::string& _nombre, const std::string& _telefono, const std::string& _licencia,
                                          const std::string& _placa, const std::string& _tipoVehiculo, const std::string& _modelo, double _lat, double _lon) {
    _m->setNombre(_nombre);
    _m->setTelefono(_telefono);
    _m->setLicencia(_licencia);
    _m->setVehiculo(Vehiculo(_placa, _tipoVehiculo, _modelo));
    _m->setUbicacion(Ubicacion(_lat, _lon));
    emit mensajerosCambiado();
}
void ControladorDelivery::cambiarEstadoMensajero(const MensajeroPtr& _m, EstadoMensajero _estado) {
    _m->cambiarEstado(_estado);
    emit mensajerosCambiado();
    if (_estado == EstadoMensajero::DISPONIBLE) procesarPendientes(false);
}
bool ControladorDelivery::eliminarMensajero(const MensajeroPtr& _m) {
    bool ok = quitarDeLista(mensajeros_, _m);
    if (ok) emit mensajerosCambiado();
    return ok;
}

// ---------------- Ordenes ----------------
OrdenPtr ControladorDelivery::crearOrden(const ClientePtr& _cliente, const EstablecimientoPtr& _establecimiento) {
    double distancia = _establecimiento->getUbicacion().distanciaA(_cliente->getUbicacion());
    double tarifa = calculadora.calcular(distancia);
    return std::make_shared<Orden>(_cliente, _establecimiento, distancia, tarifa);
}

bool ControladorDelivery::confirmarOrden(const OrdenPtr& _orden, const std::string& _metodoPago) {
    contadorOrdenes++;
    _orden->setId("ORD-" + std::to_string(contadorOrdenes));
    _orden->setMetodoPago(_metodoPago);
    _orden->setConfirmada(true);
    ordenes_.push_back(_orden);
    emit mensaje("Orden " + QString::fromStdString(_orden->getId()) + " creada. Distancia: " +
                 QString::fromStdString(dec(_orden->getDistanciaKm())) + " km | Tarifa de entrega: " +
                 QString::fromStdString(soles(_orden->getTarifaEntrega())));
    emit ordenActualizada(QString::fromStdString(_orden->getId()));
    return procesarOrden(_orden);
}

bool ControladorDelivery::procesarOrden(const OrdenPtr& _orden) {
    const QString id = QString::fromStdString(_orden->getId());
    MensajeroPtr m = ServicioAsignacion::buscarMasCercano(_orden->getEstablecimiento()->getUbicacion(), mensajeros_);
    if (!m) {
        emit mensaje("No hay mensajeros disponibles. La orden " + id + " queda PENDIENTE hasta que haya uno libre.");
        return false;
    }
    double distMensajero = m->getUbicacion().distanciaA(_orden->getEstablecimiento()->getUbicacion());
    _orden->setDistanciaMensajeroKm(distMensajero);
    ServicioAsignacion::asignar(_orden, m);
    emit mensajerosCambiado();
    emit mensaje("Mensajero mas cercano para " + id + ": " + QString::fromStdString(m->getNombre()) + " (" +
                 QString::fromStdString(m->getVehiculo().getTipo() + " " + m->getVehiculo().getModelo() + ", placa " + m->getVehiculo().getPlaca()) +
                 ") a " + QString::fromStdString(dec(distMensajero)) + " km del establecimiento");
    emit mensaje("Mensajero " + QString::fromStdString(m->getNombre()) + ": DISPONIBLE -> OCUPADO");
    emit mensaje("Iniciando simulacion de la orden " + id + " | Estado: " + QString::fromStdString(estadoATexto(_orden->getEstado())));

    auto* sim = new SimuladorOrden(_orden, escalaTiempo, this);
    simuladores[_orden->getId()] = sim;
    connect(sim, &SimuladorOrden::estadoCambiado, this, [this, _orden](const QString&, int minutos) { alEstadoCambiar(_orden, minutos); });
    connect(sim, &SimuladorOrden::progreso, this, &ControladorDelivery::progresoEntrega);
    connect(sim, &SimuladorOrden::finalizada, this, [this, _orden](const QString& idOrden, int total) {
        emit mensaje("Orden " + idOrden + ": tiempo total estimado " + QString::number(total) + " min");
        SimuladorOrden* s = simuladores[_orden->getId()];
        simuladores.erase(_orden->getId());
        s->deleteLater();
    });
    sim->iniciar();
    emit ordenActualizada(id);
    return true;
}

void ControladorDelivery::alEstadoCambiar(const OrdenPtr& _orden, int _minutos) {
    const QString id = QString::fromStdString(_orden->getId());
    emit mensaje("Orden " + id + " | Estado: " + QString::fromStdString(estadoATexto(_orden->getEstado())) +
                 " (despues de " + QString::number(_minutos) + " min)");
    if (_orden->getEstado() == EstadoOrden::ENTREGADO && _orden->getMensajero()) {
        MensajeroPtr m = _orden->getMensajero();
        m->setUbicacion(_orden->getCliente()->getUbicacion());   // queda donde entrego
        ServicioAsignacion::liberar(m);
        emit mensaje("Mensajero " + QString::fromStdString(m->getNombre()) + ": OCUPADO -> DISPONIBLE");
        guardarTransaccion(_orden);
        emit mensajerosCambiado();
        procesarPendientes(false);   // el mensajero liberado toma automaticamente una orden que estaba esperando
    }
    emit ordenActualizada(id);
}

void ControladorDelivery::guardarTransaccion(const OrdenPtr& _orden) {
    Transaccion t = Transaccion::desdeOrden(*_orden);
    bool ok = bd.guardarTransaccion(t);
    emit mensaje(QString("Orden %1 guardada en la base de datos%2")
                     .arg(t.orden, ok ? "." : " (con errores: " + bd.ultimoError() + ")"));
    emit transaccionGuardada();
}

int ControladorDelivery::procesarPendientes(bool _avisar) {
    int asignadas = 0;
    int encontradas = 0;
    std::vector<OrdenPtr> copia = ordenes_;
    for (const OrdenPtr& o : copia) {
        if (o->estaConfirmada() && o->getEstado() == EstadoOrden::PENDIENTE && !o->getMensajero() && !o->getDetalles().empty()) {
            encontradas++;
            if (procesarOrden(o)) asignadas++;
        }
    }
    if (encontradas == 0 && _avisar) emit mensaje("No hay ordenes pendientes.");
    return asignadas;
}

void ControladorDelivery::setEscalaTiempo(double _minutosPorSegundo) { escalaTiempo = _minutosPorSegundo; }

// ---------------- Serializacion ----------------
bool ControladorDelivery::guardarDatos() {
    return Serializador::guardarTodo(Serializador::raizPorDefecto(), establecimientos_, clientes_, mensajeros_, ordenes_);
}
bool ControladorDelivery::cargarDatos() {
    if (!simuladores.empty()) {
        emit mensaje("Hay ordenes en curso: espera a que terminen antes de cargar los datos serializados.");
        return false;
    }
    std::vector<OrdenPtr> cargadas;
    if (!Serializador::cargarTodo(Serializador::raizPorDefecto(), establecimientos_, clientes_, mensajeros_, cargadas)) return false;
    // Las simulaciones no se serializan: solo se recuperan las ordenes ya entregadas (historial) y las pendientes sin mensajero
    ordenes_.clear();
    for (const OrdenPtr& o : cargadas) {
        const bool entregada = o->getEstado() == EstadoOrden::ENTREGADO;
        const bool pendiente = o->getEstado() == EstadoOrden::PENDIENTE && !o->getMensajero();
        if (entregada || pendiente) ordenes_.push_back(o);
    }
    for (const MensajeroPtr& m : mensajeros_) m->cambiarEstado(EstadoMensajero::DISPONIBLE);
    emit catalogoCambiado();
    emit mensajerosCambiado();
    return true;
}

// Carga las entidades guardadas en SQLite. Devuelve false si la base de datos es nueva (aun sin datos iniciales).
bool ControladorDelivery::cargarDesdeBaseDatos() {
    if (!bd.estaSembrada()) return false;
    if (!bd.cargarEntidades(establecimientos_, clientes_, mensajeros_)) return false;
    // Las simulaciones no se guardan: al iniciar, todos los mensajeros estan libres
    for (const MensajeroPtr& m : mensajeros_) m->cambiarEstado(EstadoMensajero::DISPONIBLE);
    return true;
}

// Datos iniciales de la base de datos nueva. Estan pensados para la demostracion:
// la Polleria Titicaca queda a ~1.7 km de Ana Quispe (usuario "cliente") y los tres mensajeros estan
// a distintas distancias, asi se nota que se asigna el mas cercano (Carlos).
void ControladorDelivery::cargarDatosIniciales() {
    persistenciaActiva = false;   // se guarda una sola vez al final
    auto e1 = registrarEstablecimiento("Restaurante El Lago", "Restaurante", -15.8402, -70.0219);
    e1->agregarItem("Trucha frita", "Platos", "Trucha con papas y ensalada", 25.0);
    e1->agregarItem("Sopa de quinua", "Platos", "Plato de sopa tradicional", 12.0);
    e1->agregarItem("Chicha morada", "Bebidas", "Jarra de 1 litro", 8.0);

    auto e2 = registrarEstablecimiento("Polleria Titicaca", "Polleria", -15.8365, -70.0262);
    e2->agregarItem("1/4 de pollo", "Pollos", "Con papas y ensalada", 16.0);
    e2->agregarItem("1/2 pollo", "Pollos", "Con papas y ensalada", 30.0);
    e2->agregarItem("Pollo entero", "Pollos", "Con papas y ensalada", 55.0);
    e2->agregarItem("Porcion de papas", "Extras", "Papas fritas grandes", 8.0);
    e2->agregarItem("Gaseosa", "Bebidas", "Botella de 1.5 litros", 7.0);
    e2->agregarItem("Chicha morada", "Bebidas", "Jarra de 1 litro", 8.0);

    auto e3 = registrarEstablecimiento("Bodega San Martin", "Tienda", -15.8440, -70.0190);
    e3->agregarItem("Arroz", "Abarrotes", "Bolsa de 1 kg", 4.0);
    e3->agregarItem("Azucar", "Abarrotes", "Bolsa de 1 kg", 4.5);
    e3->agregarItem("Leche", "Lacteos", "Bolsa de 1 litro", 4.5);
    e3->agregarItem("Pan", "Panaderia", "Bolsa de 10 unidades", 5.0);

    auto e4 = registrarEstablecimiento("Farmacia Salud", "Farmacia", -15.8330, -70.0240);
    e4->agregarItem("Paracetamol", "Medicinas", "Caja de 10 tabletas", 6.0);
    e4->agregarItem("Alcohol", "Higiene", "Frasco de 250 ml", 5.0);
    e4->agregarItem("Mascarillas", "Higiene", "Paquete de 10", 8.0);

    // Ana esta vinculada al usuario "cliente" (el que se crea en la base de datos)
    registrarCliente("Ana Quispe", "951000111", "Av. El Sol 456", -15.8440, -70.0120, "cliente");
    registrarCliente("Luis Mamani", "951000222", "Jr. Lima 123", -15.8300, -70.0300);

    registrarMensajero("Carlos Ramos", "951222333", "LIC-001", "ABC-123", "Moto", "Honda", -15.8372, -70.0250);
    registrarMensajero("Jose Condori", "951666777", "LIC-003", "DEF-456", "Moto", "Yamaha", -15.8420, -70.0230);
    registrarMensajero("Maria Flores", "951444555", "LIC-002", "XYZ-789", "Bicicleta", "Trek", -15.8300, -70.0150);

    persistenciaActiva = true;
    persistirEntidades();
    bd.marcarSembrada();
}
