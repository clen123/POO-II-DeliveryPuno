#pragma once
#include <QWidget>

class BaseDatos;
class ControladorDelivery;
class QLabel;
class QTableWidget;

// Vista de persistencia: lee las transacciones guardadas en la base de datos SQLite
class TransaccionesTab : public QWidget {
    Q_OBJECT
public:
    TransaccionesTab(ControladorDelivery* _controlador, BaseDatos& _bd, QWidget* _parent = nullptr);
public slots:
    void actualizar();
private:
    BaseDatos& bd;
    QTableWidget* tabla;
    QLabel* lblConteo;
};
