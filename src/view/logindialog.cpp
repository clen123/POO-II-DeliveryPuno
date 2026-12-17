#include "logindialog.h"
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>
#include "dialogoformulario.h"
#include "../controller/controladordelivery.h"
#include "../persistence/basedatos.h"

LoginDialog::LoginDialog(BaseDatos& _bd, ControladorDelivery& _controlador, QWidget* _parent)
    : QDialog(_parent), bd(_bd), controlador(_controlador) {
    setWindowTitle("Delivery Puno - Iniciar sesion");
    setMinimumWidth(340);
    auto* layout = new QVBoxLayout(this);
    auto* titulo = new QLabel("<h2>DELIVERY PUNO</h2>");
    titulo->setAlignment(Qt::AlignCenter);
    layout->addWidget(titulo);

    auto* form = new QFormLayout();
    editUsuario = new QLineEdit();
    editClave = new QLineEdit();
    editClave->setEchoMode(QLineEdit::Password);
    editUsuario->setPlaceholderText("Tu usuario");
    editClave->setPlaceholderText("Tu clave");
    form->addRow("Usuario:", editUsuario);
    form->addRow("Clave:", editClave);
    layout->addLayout(form);

    auto* botones = new QDialogButtonBox();
    auto* btnIngresar = botones->addButton("Ingresar", QDialogButtonBox::AcceptRole);
    auto* btnCuenta = botones->addButton("Crear cuenta de cliente", QDialogButtonBox::ActionRole);
    botones->addButton(QDialogButtonBox::Cancel);
    connect(btnIngresar, &QPushButton::clicked, this, &LoginDialog::ingresar);
    connect(btnCuenta, &QPushButton::clicked, this, &LoginDialog::crearCuenta);
    connect(botones, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(editClave, &QLineEdit::returnPressed, this, &LoginDialog::ingresar);
    layout->addWidget(botones);
}

void LoginDialog::ingresar() {
    QString rol = bd.autenticar(editUsuario->text().trimmed(), editClave->text());
    if (rol.isEmpty()) {
        QMessageBox::warning(this, "Acceso denegado", "Usuario o clave incorrectos.");
        editClave->clear();
        return;
    }
    rolObtenido = rol;
    accept();
}

void LoginDialog::crearCuenta() {
    DialogoFormulario d("Crear cuenta de cliente",
                        {DialogoFormulario::texto("Usuario"), DialogoFormulario::clave("Clave (minimo 4 caracteres)"),
                         DialogoFormulario::clave("Confirmar clave"), DialogoFormulario::texto("Nombre completo"),
                         DialogoFormulario::texto("Telefono"), DialogoFormulario::texto("Direccion de entrega"),
                         DialogoFormulario::decimal("Latitud", -90, 90), DialogoFormulario::decimal("Longitud", -180, 180)},
                        this);
    // Las reglas (usuario libre, clave de 4+ caracteres, claves iguales) las valida el controlador
    d.setValidador([this](const QStringList& v) { return controlador.validarNuevaCuenta(v[0], v[1], v[2]); });
    if (d.exec() != QDialog::Accepted) return;
    const QStringList v = d.valores();
    QString error;
    if (controlador.crearCuentaCliente(v[0], v[1], v[2], v[3].toStdString(), v[4].toStdString(), v[5].toStdString(), v[6].toDouble(), v[7].toDouble(), error)) {
        QMessageBox::information(this, "Cuenta creada", "Ya puedes iniciar sesion como " + v[0] + ".");
        editUsuario->setText(v[0]);
        editClave->clear();
        editClave->setFocus();
    } else {
        QMessageBox::warning(this, "No se pudo crear", error);
    }
}

QString LoginDialog::usuario() const { return editUsuario->text().trimmed(); }
QString LoginDialog::rol() const { return rolObtenido; }
