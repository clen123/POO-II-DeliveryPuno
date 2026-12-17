#pragma once
#include <QDialog>

class BaseDatos;
class ControladorDelivery;
class QLineEdit;

// Funcionalidad adicional 1: inicio de sesion con roles (ADMIN / CLIENTE) validado contra SQLite
class LoginDialog : public QDialog {
    Q_OBJECT
public:
    LoginDialog(BaseDatos& _bd, ControladorDelivery& _controlador, QWidget* _parent = nullptr);
    QString usuario() const;
    QString rol() const;
private slots:
    void ingresar();
    void crearCuenta();
private:
    BaseDatos& bd;
    ControladorDelivery& controlador;
    QLineEdit* editUsuario;
    QLineEdit* editClave;
    QString rolObtenido;
};
