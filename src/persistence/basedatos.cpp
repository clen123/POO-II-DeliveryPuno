#include "basedatos.h"
#include <QCryptographicHash>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>

BaseDatos::BaseDatos(const QString& _ruta) : nombreConexion("delivery_puno"), ruta(_ruta) {}

BaseDatos::~BaseDatos() {
    {
        QSqlDatabase db = QSqlDatabase::database(nombreConexion, false);
        if (db.isValid() && db.isOpen()) db.close();
    }
    QSqlDatabase::removeDatabase(nombreConexion);
}

QString BaseDatos::hash(const QString& _clave) {
    return QString(QCryptographicHash::hash(_clave.toUtf8(), QCryptographicHash::Sha256).toHex());
}

bool BaseDatos::crearTablas() {
    QSqlQuery q(QSqlDatabase::database(nombreConexion));
    const QStringList sentencias = {
        "PRAGMA foreign_keys = ON",
        "CREATE TABLE IF NOT EXISTS usuarios ("
        "usuario TEXT PRIMARY KEY, clave_hash TEXT NOT NULL, rol TEXT NOT NULL)",
        "CREATE TABLE IF NOT EXISTS establecimientos ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, nombre TEXT NOT NULL, tipo TEXT NOT NULL, "
        "latitud REAL NOT NULL, longitud REAL NOT NULL)",
        "CREATE TABLE IF NOT EXISTS items_menu ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, "
        "establecimiento_id INTEGER NOT NULL REFERENCES establecimientos(id) ON DELETE CASCADE, "
        "codigo TEXT, nombre TEXT NOT NULL, categoria TEXT, descripcion TEXT, precio REAL NOT NULL)",
        "CREATE TABLE IF NOT EXISTS clientes ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, usuario TEXT, nombre TEXT NOT NULL, telefono TEXT, "
        "direccion TEXT, latitud REAL NOT NULL, longitud REAL NOT NULL)",
        "CREATE TABLE IF NOT EXISTS mensajeros ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, nombre TEXT NOT NULL, telefono TEXT, licencia TEXT, "
        "placa TEXT, tipo_vehiculo TEXT, modelo TEXT, latitud REAL NOT NULL, longitud REAL NOT NULL)",
        "CREATE TABLE IF NOT EXISTS transacciones ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, orden TEXT, cliente TEXT, establecimiento TEXT, "
        "mensajero TEXT, distancia_km REAL, total REAL, estado TEXT, items TEXT, pago TEXT, fecha TEXT)",
        "CREATE TABLE IF NOT EXISTS meta (clave TEXT PRIMARY KEY, valor TEXT)"};
    for (const QString& s : sentencias) {
        if (!q.exec(s)) {
            error = q.lastError().text();
            return false;
        }
    }
    return true;
}

bool BaseDatos::abrir() {
    QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE", nombreConexion);
    db.setDatabaseName(ruta);
    if (!db.open()) {
        error = db.lastError().text();
        return false;
    }
    if (!crearTablas()) return false;
    // Usuarios por defecto la primera vez
    QSqlQuery q(db);
    if (q.exec("SELECT COUNT(*) FROM usuarios") && q.next() && q.value(0).toInt() == 0) {
        crearUsuario("admin", "1234", "ADMIN");
        crearUsuario("cliente", "1234", "CLIENTE");
    }
    return true;
}

// ---------------- Usuarios ----------------
QString BaseDatos::autenticar(const QString& _usuario, const QString& _clave) const {
    QSqlQuery q(QSqlDatabase::database(nombreConexion));
    q.prepare("SELECT rol FROM usuarios WHERE usuario = ? AND clave_hash = ?");
    q.addBindValue(_usuario);
    q.addBindValue(hash(_clave));
    if (q.exec() && q.next()) return q.value(0).toString();
    return QString();
}

bool BaseDatos::crearUsuario(const QString& _usuario, const QString& _clave, const QString& _rol) {
    QSqlQuery q(QSqlDatabase::database(nombreConexion));
    q.prepare("INSERT INTO usuarios (usuario, clave_hash, rol) VALUES (?, ?, ?)");
    q.addBindValue(_usuario);
    q.addBindValue(hash(_clave));
    q.addBindValue(_rol);
    if (!q.exec()) {
        error = q.lastError().text();
        return false;
    }
    return true;
}

bool BaseDatos::existeUsuario(const QString& _usuario) const {
    QSqlQuery q(QSqlDatabase::database(nombreConexion));
    q.prepare("SELECT 1 FROM usuarios WHERE usuario = ?");
    q.addBindValue(_usuario);
    return q.exec() && q.next();
}

// ---------------- Transacciones ----------------
bool BaseDatos::guardarTransaccion(const Transaccion& _t) {
    QSqlQuery q(QSqlDatabase::database(nombreConexion));
    q.prepare("INSERT INTO transacciones (orden, cliente, establecimiento, mensajero, distancia_km, total, estado, items, pago, fecha) "
              "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?)");
    q.addBindValue(_t.orden);
    q.addBindValue(_t.cliente);
    q.addBindValue(_t.establecimiento);
    q.addBindValue(_t.mensajero);
    q.addBindValue(_t.distanciaKm);
    q.addBindValue(_t.total);
    q.addBindValue(_t.estado);
    q.addBindValue(_t.items);
    q.addBindValue(_t.pago);
    q.addBindValue(_t.fecha);
    if (!q.exec()) {
        error = q.lastError().text();
        return false;
    }
    return true;
}

std::vector<Transaccion> BaseDatos::leerTransacciones() const {
    std::vector<Transaccion> lista;
    QSqlQuery q(QSqlDatabase::database(nombreConexion));
    if (!q.exec("SELECT orden, cliente, establecimiento, mensajero, distancia_km, total, estado, items, pago, fecha "
                "FROM transacciones ORDER BY id")) return lista;
    while (q.next()) {
        Transaccion t;
        t.orden = q.value(0).toString();
        t.cliente = q.value(1).toString();
        t.establecimiento = q.value(2).toString();
        t.mensajero = q.value(3).toString();
        t.distanciaKm = q.value(4).toDouble();
        t.total = q.value(5).toDouble();
        t.estado = q.value(6).toString();
        t.items = q.value(7).toString();
        t.pago = q.value(8).toString();
        t.fecha = q.value(9).toString();
        lista.push_back(t);
    }
    return lista;
}

int BaseDatos::contarTransacciones() const {
    QSqlQuery q(QSqlDatabase::database(nombreConexion));
    if (q.exec("SELECT COUNT(*) FROM transacciones") && q.next()) return q.value(0).toInt();
    return 0;
}

// ---------------- Entidades ----------------
bool BaseDatos::estaSembrada() const {
    QSqlQuery q(QSqlDatabase::database(nombreConexion));
    return q.exec("SELECT valor FROM meta WHERE clave = 'sembrada'") && q.next() && q.value(0).toString() == "1";
}

bool BaseDatos::marcarSembrada() {
    QSqlQuery q(QSqlDatabase::database(nombreConexion));
    if (!q.exec("INSERT OR REPLACE INTO meta (clave, valor) VALUES ('sembrada', '1')")) {
        error = q.lastError().text();
        return false;
    }
    return true;
}

bool BaseDatos::guardarEntidades(const std::vector<EstablecimientoPtr>& _establecimientos,
                                 const std::vector<ClientePtr>& _clientes,
                                 const std::vector<MensajeroPtr>& _mensajeros) {
    QSqlDatabase db = QSqlDatabase::database(nombreConexion);
    if (!db.transaction()) {
        error = db.lastError().text();
        return false;
    }
    QSqlQuery q(db);
    bool ok = q.exec("DELETE FROM items_menu") && q.exec("DELETE FROM establecimientos") &&
              q.exec("DELETE FROM clientes") && q.exec("DELETE FROM mensajeros");

    for (const EstablecimientoPtr& e : _establecimientos) {
        if (!ok) break;
        q.prepare("INSERT INTO establecimientos (nombre, tipo, latitud, longitud) VALUES (?, ?, ?, ?)");
        q.addBindValue(QString::fromStdString(e->getNombre()));
        q.addBindValue(QString::fromStdString(e->getTipo()));
        q.addBindValue(e->getUbicacion().getLatitud());
        q.addBindValue(e->getUbicacion().getLongitud());
        ok = q.exec();
        const QVariant idEstab = q.lastInsertId();
        for (const ItemMenuPtr& i : e->verMenu()) {
            if (!ok) break;
            q.prepare("INSERT INTO items_menu (establecimiento_id, codigo, nombre, categoria, descripcion, precio) VALUES (?, ?, ?, ?, ?, ?)");
            q.addBindValue(idEstab);
            q.addBindValue(QString::fromStdString(i->getId()));
            q.addBindValue(QString::fromStdString(i->getNombre()));
            q.addBindValue(QString::fromStdString(i->getCategoria()));
            q.addBindValue(QString::fromStdString(i->getDescripcion()));
            q.addBindValue(i->getPrecio());
            ok = q.exec();
        }
    }
    for (const ClientePtr& c : _clientes) {
        if (!ok) break;
        q.prepare("INSERT INTO clientes (usuario, nombre, telefono, direccion, latitud, longitud) VALUES (?, ?, ?, ?, ?, ?)");
        q.addBindValue(QString::fromStdString(c->getUsuario()));
        q.addBindValue(QString::fromStdString(c->getNombre()));
        q.addBindValue(QString::fromStdString(c->getTelefono()));
        q.addBindValue(QString::fromStdString(c->getDireccion()));
        q.addBindValue(c->getUbicacion().getLatitud());
        q.addBindValue(c->getUbicacion().getLongitud());
        ok = q.exec();
    }
    for (const MensajeroPtr& m : _mensajeros) {
        if (!ok) break;
        q.prepare("INSERT INTO mensajeros (nombre, telefono, licencia, placa, tipo_vehiculo, modelo, latitud, longitud) VALUES (?, ?, ?, ?, ?, ?, ?, ?)");
        q.addBindValue(QString::fromStdString(m->getNombre()));
        q.addBindValue(QString::fromStdString(m->getTelefono()));
        q.addBindValue(QString::fromStdString(m->getLicencia()));
        q.addBindValue(QString::fromStdString(m->getVehiculo().getPlaca()));
        q.addBindValue(QString::fromStdString(m->getVehiculo().getTipo()));
        q.addBindValue(QString::fromStdString(m->getVehiculo().getModelo()));
        q.addBindValue(m->getUbicacion().getLatitud());
        q.addBindValue(m->getUbicacion().getLongitud());
        ok = q.exec();
    }
    if (!ok) {
        error = q.lastError().text();
        db.rollback();
        return false;
    }
    if (!db.commit()) {
        error = db.lastError().text();
        return false;
    }
    return true;
}

bool BaseDatos::cargarEntidades(std::vector<EstablecimientoPtr>& _establecimientos,
                                std::vector<ClientePtr>& _clientes,
                                std::vector<MensajeroPtr>& _mensajeros) const {
    QSqlDatabase db = QSqlDatabase::database(nombreConexion);
    std::vector<EstablecimientoPtr> est;
    std::vector<ClientePtr> cli;
    std::vector<MensajeroPtr> men;

    QSqlQuery q(db);
    if (!q.exec("SELECT id, nombre, tipo, latitud, longitud FROM establecimientos ORDER BY id")) return false;
    while (q.next()) {
        auto e = std::make_shared<Establecimiento>(q.value(1).toString().toStdString(), q.value(2).toString().toStdString(),
                                                   Ubicacion(q.value(3).toDouble(), q.value(4).toDouble()));
        QSqlQuery qi(db);
        qi.prepare("SELECT codigo, nombre, categoria, descripcion, precio FROM items_menu WHERE establecimiento_id = ? ORDER BY id");
        qi.addBindValue(q.value(0));
        if (qi.exec()) {
            while (qi.next()) {
                e->agregarItem(std::make_shared<ItemMenu>(qi.value(0).toString().toStdString(), qi.value(1).toString().toStdString(),
                                                          qi.value(2).toString().toStdString(), qi.value(3).toString().toStdString(),
                                                          qi.value(4).toDouble()));
            }
        }
        est.push_back(e);
    }
    if (!q.exec("SELECT usuario, nombre, telefono, direccion, latitud, longitud FROM clientes ORDER BY id")) return false;
    while (q.next()) {
        auto c = std::make_shared<Cliente>(q.value(1).toString().toStdString(), q.value(2).toString().toStdString(),
                                           q.value(3).toString().toStdString(), Ubicacion(q.value(4).toDouble(), q.value(5).toDouble()));
        c->setUsuario(q.value(0).toString().toStdString());
        cli.push_back(c);
    }
    if (!q.exec("SELECT nombre, telefono, licencia, placa, tipo_vehiculo, modelo, latitud, longitud FROM mensajeros ORDER BY id")) return false;
    while (q.next()) {
        men.push_back(std::make_shared<Mensajero>(q.value(0).toString().toStdString(), q.value(1).toString().toStdString(),
                                                  q.value(2).toString().toStdString(),
                                                  Vehiculo(q.value(3).toString().toStdString(), q.value(4).toString().toStdString(),
                                                           q.value(5).toString().toStdString()),
                                                  Ubicacion(q.value(6).toDouble(), q.value(7).toDouble())));
    }
    _establecimientos = est;
    _clientes = cli;
    _mensajeros = men;
    return true;
}

const QString& BaseDatos::ultimoError() const { return error; }
