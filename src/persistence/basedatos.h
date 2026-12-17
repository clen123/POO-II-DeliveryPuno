#pragma once
#include <QString>
#include <vector>
#include "transaccion.h"

// Acceso a SQLite (QtSql). Tablas: usuarios, establecimientos, items_menu, clientes, mensajeros,
// transacciones y meta. Todo el estado de la aplicacion vive aqui; el archivo se crea solo.
class BaseDatos {
private:
    QString nombreConexion;
    QString ruta;
    QString error;
    static QString hash(const QString& _clave);
    bool crearTablas();
public:
    explicit BaseDatos(const QString& _ruta);
    ~BaseDatos();
    // Abre (o crea) delivery.db, crea las tablas y los usuarios por defecto
    bool abrir();

    // --- Usuarios (login) ---
    // Devuelve el rol ("ADMIN" o "CLIENTE") si las credenciales son correctas; cadena vacia    si no
    QString autenticar(const QString& _usuario, const QString& _clave) const;
    bool crearUsuario(const QString& _usuario, const QString& _clave, const QString& _rol);
    bool existeUsuario(const QString& _usuario) const;

    // --- Transacciones (ordenes entregadas) ---
    bool guardarTransaccion(const Transaccion& _t);
    std::vector<Transaccion> leerTransacciones() const;
    int contarTransacciones() const;

    // --- Entidades (establecimientos con su menu, clientes y mensajeros) ---
    // "Sembrada" = ya se insertaron los datos iniciales alguna vez (asi, si el admin borra todo, no se vuelven a crear)
    bool estaSembrada() const;
    bool marcarSembrada();
    // Reemplaza el contenido de las tablas de entidades por el estado actual (en una sola transaccion SQL)
    bool guardarEntidades(const std::vector<EstablecimientoPtr>& _establecimientos,
                          const std::vector<ClientePtr>& _clientes,
                          const std::vector<MensajeroPtr>& _mensajeros);
    bool cargarEntidades(std::vector<EstablecimientoPtr>& _establecimientos,
                         std::vector<ClientePtr>& _clientes,
                         std::vector<MensajeroPtr>& _mensajeros) const;

    const QString& ultimoError() const;
};
