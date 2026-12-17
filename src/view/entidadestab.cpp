#include "entidadestab.h"
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTabWidget>
#include <QVBoxLayout>
#include "dialogoformulario.h"
#include "utilsvista.h"
#include "../controller/controladordelivery.h"

EntidadesTab::EntidadesTab(ControladorDelivery* _controlador, QWidget* _parent) : QWidget(_parent), controlador(_controlador) {
    auto* raiz = new QVBoxLayout(this);
    auto* paginas = new QTabWidget();
    paginas->addTab(crearPaginaEstablecimientos(), "Establecimientos y menus");
    paginas->addTab(crearPaginaClientes(), "Clientes");
    paginas->addTab(crearPaginaMensajeros(), "Mensajeros");
    raiz->addWidget(paginas);

    connect(controlador, &ControladorDelivery::catalogoCambiado, this, [this]() {
        refrescarEstablecimientos();
        refrescarClientes();
    });
    connect(controlador, &ControladorDelivery::mensajerosCambiado, this, &EntidadesTab::refrescarMensajeros);
    refrescarEstablecimientos();
    refrescarClientes();
    refrescarMensajeros();
}

bool EntidadesTab::confirmar(const QString& _texto) {
    return QMessageBox::question(this, "Confirmar", _texto) == QMessageBox::Yes;
}

static QPushButton* boton(QHBoxLayout* _fila, const QString& _texto) {
    auto* b = new QPushButton(_texto);
    _fila->addWidget(b);
    return b;
}

// ---------------- Establecimientos ----------------
QWidget* EntidadesTab::crearPaginaEstablecimientos() {
    auto* pagina = new QWidget();
    auto* h = new QHBoxLayout(pagina);

    auto* izq = new QVBoxLayout();
    izq->addWidget(new QLabel("<b>Establecimientos</b>"));
    tablaEstab = crearTabla({"Nombre", "Tipo", "Latitud", "Longitud"});
    izq->addWidget(tablaEstab);
    auto* f1 = new QHBoxLayout();
    connect(boton(f1, "Agregar"), &QPushButton::clicked, this, &EntidadesTab::agregarEstablecimiento);
    connect(boton(f1, "Editar"), &QPushButton::clicked, this, &EntidadesTab::editarEstablecimiento);
    connect(boton(f1, "Eliminar"), &QPushButton::clicked, this, &EntidadesTab::eliminarEstablecimiento);
    izq->addLayout(f1);
    h->addLayout(izq, 1);

    auto* der = new QVBoxLayout();
    der->addWidget(new QLabel("<b>Menu del establecimiento seleccionado</b>"));
    tablaMenu = crearTabla({"#", "Categoria", "Producto", "Descripcion", "Precio"});
    der->addWidget(tablaMenu);
    auto* f2 = new QHBoxLayout();
    connect(boton(f2, "Agregar item"), &QPushButton::clicked, this, &EntidadesTab::agregarItem);
    connect(boton(f2, "Eliminar item"), &QPushButton::clicked, this, &EntidadesTab::eliminarItem);
    der->addLayout(f2);
    h->addLayout(der, 1);

    connect(tablaEstab, &QTableWidget::itemSelectionChanged, this, &EntidadesTab::refrescarMenu);
    return pagina;
}

void EntidadesTab::refrescarEstablecimientos() {
    int sel = tablaEstab->currentRow();
    tablaEstab->blockSignals(true);
    tablaEstab->setRowCount(0);
    for (const EstablecimientoPtr& e : controlador->establecimientos()) {
        agregarFila(tablaEstab, {qs(e->getNombre()), qs(e->getTipo()), QString::number(e->getUbicacion().getLatitud(), 'f', 4),
                                 QString::number(e->getUbicacion().getLongitud(), 'f', 4)});
    }
    if (sel >= 0 && sel < tablaEstab->rowCount()) tablaEstab->selectRow(sel);
    tablaEstab->blockSignals(false);
    refrescarMenu();
}

void EntidadesTab::refrescarMenu() {
    tablaMenu->setRowCount(0);
    int i = tablaEstab->currentRow();
    if (i < 0 || i >= static_cast<int>(controlador->establecimientos().size())) return;
    int n = 1;
    for (const ItemMenuPtr& it : controlador->establecimientos()[i]->verMenu()) {
        agregarFila(tablaMenu, {QString::number(n++), qs(it->getCategoria()), qs(it->getNombre()), qs(it->getDescripcion()), solesQ(it->getPrecio())});
    }
}

void EntidadesTab::agregarEstablecimiento() {
    DialogoFormulario d("Agregar establecimiento",
                        {DialogoFormulario::texto("Nombre"), DialogoFormulario::texto("Tipo (Tienda, Restaurante, ...)"),
                         DialogoFormulario::decimal("Latitud", -90, 90), DialogoFormulario::decimal("Longitud", -180, 180)}, this);
    if (d.exec() != QDialog::Accepted) return;
    QStringList v = d.valores();
    controlador->registrarEstablecimiento(v[0].toStdString(), v[1].toStdString(), v[2].toDouble(), v[3].toDouble());
    QMessageBox::information(this, "Establecimiento", "Registrado. Ahora puedes agregarle items a su menu.");
}

void EntidadesTab::editarEstablecimiento() {
    int i = tablaEstab->currentRow();
    if (i < 0) { QMessageBox::information(this, "Editar", "Selecciona un establecimiento."); return; }
    EstablecimientoPtr e = controlador->establecimientos()[i];
    DialogoFormulario d("Editar establecimiento",
                        {DialogoFormulario::texto("Nombre", qs(e->getNombre())), DialogoFormulario::texto("Tipo", qs(e->getTipo())),
                         DialogoFormulario::decimal("Latitud", -90, 90, QString::number(e->getUbicacion().getLatitud(), 'f', 4)),
                         DialogoFormulario::decimal("Longitud", -180, 180, QString::number(e->getUbicacion().getLongitud(), 'f', 4))}, this);
    if (d.exec() != QDialog::Accepted) return;
    QStringList v = d.valores();
    controlador->editarEstablecimiento(e, v[0].toStdString(), v[1].toStdString(), v[2].toDouble(), v[3].toDouble());
}

void EntidadesTab::eliminarEstablecimiento() {
    int i = tablaEstab->currentRow();
    if (i < 0) { QMessageBox::information(this, "Eliminar", "Selecciona un establecimiento."); return; }
    EstablecimientoPtr e = controlador->establecimientos()[i];
    if (confirmar("Eliminar " + qs(e->getNombre()) + "?")) controlador->eliminarEstablecimiento(e);
}

void EntidadesTab::agregarItem() {
    int i = tablaEstab->currentRow();
    if (i < 0) { QMessageBox::information(this, "Item", "Selecciona primero un establecimiento."); return; }
    DialogoFormulario d("Agregar item al menu",
                        {DialogoFormulario::texto("Nombre del item"), DialogoFormulario::texto("Categoria (Pollos, Bebidas, ...)"),
                         DialogoFormulario::texto("Descripcion"), DialogoFormulario::decimal("Precio (S/)", 0.01, 100000)}, this);
    if (d.exec() != QDialog::Accepted) return;
    QStringList v = d.valores();
    controlador->agregarItemMenu(controlador->establecimientos()[i], v[0].toStdString(), v[1].toStdString(), v[2].toStdString(), v[3].toDouble());
}

void EntidadesTab::eliminarItem() {
    int i = tablaEstab->currentRow();
    int j = tablaMenu->currentRow();
    if (i < 0 || j < 0) { QMessageBox::information(this, "Item", "Selecciona un item del menu."); return; }
    controlador->eliminarItemMenu(controlador->establecimientos()[i], j);
}

// ---------------- Clientes ----------------
QWidget* EntidadesTab::crearPaginaClientes() {
    auto* pagina = new QWidget();
    auto* v = new QVBoxLayout(pagina);
    tablaClientes = crearTabla({"Nombre", "Telefono", "Direccion", "Latitud", "Longitud", "Usuario (cuenta)"});
    v->addWidget(tablaClientes);
    auto* f = new QHBoxLayout();
    connect(boton(f, "Registrar cliente"), &QPushButton::clicked, this, &EntidadesTab::agregarCliente);
    connect(boton(f, "Eliminar"), &QPushButton::clicked, this, &EntidadesTab::eliminarCliente);
    f->addStretch();
    v->addLayout(f);
    return pagina;
}

void EntidadesTab::refrescarClientes() {
    tablaClientes->setRowCount(0);
    for (const ClientePtr& c : controlador->clientes()) {
        agregarFila(tablaClientes, {qs(c->getNombre()), qs(c->getTelefono()), qs(c->getDireccion()),
                                    QString::number(c->getUbicacion().getLatitud(), 'f', 4), QString::number(c->getUbicacion().getLongitud(), 'f', 4),
                                    c->getUsuario().empty() ? QString("(sin cuenta)") : qs(c->getUsuario())});
    }
}

void EntidadesTab::agregarCliente() {
    DialogoFormulario d("Registrar cliente",
                        {DialogoFormulario::texto("Nombre"), DialogoFormulario::texto("Telefono"), DialogoFormulario::texto("Direccion"),
                         DialogoFormulario::decimal("Latitud", -90, 90), DialogoFormulario::decimal("Longitud", -180, 180)}, this);
    if (d.exec() != QDialog::Accepted) return;
    QStringList v = d.valores();
    controlador->registrarCliente(v[0].toStdString(), v[1].toStdString(), v[2].toStdString(), v[3].toDouble(), v[4].toDouble());
}

void EntidadesTab::eliminarCliente() {
    int i = tablaClientes->currentRow();
    if (i < 0) { QMessageBox::information(this, "Eliminar", "Selecciona un cliente."); return; }
    ClientePtr c = controlador->clientes()[i];
    if (confirmar("Eliminar a " + qs(c->getNombre()) + "?")) controlador->eliminarCliente(c);
}

// ---------------- Mensajeros ----------------
QWidget* EntidadesTab::crearPaginaMensajeros() {
    auto* pagina = new QWidget();
    auto* v = new QVBoxLayout(pagina);
    tablaMensajeros = crearTabla({"Nombre", "Telefono", "Licencia", "Vehiculo", "Placa", "Estado", "Latitud", "Longitud"});
    v->addWidget(tablaMensajeros);
    auto* f = new QHBoxLayout();
    connect(boton(f, "Registrar mensajero"), &QPushButton::clicked, this, &EntidadesTab::agregarMensajero);
    connect(boton(f, "Editar"), &QPushButton::clicked, this, &EntidadesTab::editarMensajero);
    connect(boton(f, "Cambiar estado"), &QPushButton::clicked, this, &EntidadesTab::cambiarEstadoMensajero);
    connect(boton(f, "Eliminar"), &QPushButton::clicked, this, &EntidadesTab::eliminarMensajero);
    f->addStretch();
    v->addLayout(f);
    return pagina;
}

void EntidadesTab::refrescarMensajeros() {
    int sel = tablaMensajeros->currentRow();
    tablaMensajeros->setRowCount(0);
    for (const MensajeroPtr& m : controlador->mensajeros()) {
        agregarFila(tablaMensajeros, {qs(m->getNombre()), qs(m->getTelefono()), qs(m->getLicencia()),
                                      qs(m->getVehiculo().getTipo() + " " + m->getVehiculo().getModelo()), qs(m->getVehiculo().getPlaca()),
                                      qs(estadoMensajeroATexto(m->getEstado())),
                                      QString::number(m->getUbicacion().getLatitud(), 'f', 4), QString::number(m->getUbicacion().getLongitud(), 'f', 4)});
    }
    if (sel >= 0 && sel < tablaMensajeros->rowCount()) tablaMensajeros->selectRow(sel);
}

void EntidadesTab::agregarMensajero() {
    DialogoFormulario d("Registrar mensajero",
                        {DialogoFormulario::texto("Nombre"), DialogoFormulario::texto("Telefono"), DialogoFormulario::texto("Licencia"),
                         DialogoFormulario::texto("Placa"), DialogoFormulario::texto("Tipo de vehiculo"), DialogoFormulario::texto("Modelo"),
                         DialogoFormulario::decimal("Latitud", -90, 90), DialogoFormulario::decimal("Longitud", -180, 180)}, this);
    if (d.exec() != QDialog::Accepted) return;
    QStringList v = d.valores();
    controlador->registrarMensajero(v[0].toStdString(), v[1].toStdString(), v[2].toStdString(), v[3].toStdString(), v[4].toStdString(),
                                    v[5].toStdString(), v[6].toDouble(), v[7].toDouble());
}

void EntidadesTab::editarMensajero() {
    int i = tablaMensajeros->currentRow();
    if (i < 0) { QMessageBox::information(this, "Editar", "Selecciona un mensajero."); return; }
    MensajeroPtr m = controlador->mensajeros()[i];
    DialogoFormulario d("Editar mensajero",
                        {DialogoFormulario::texto("Nombre", qs(m->getNombre())), DialogoFormulario::texto("Telefono", qs(m->getTelefono())),
                         DialogoFormulario::texto("Licencia", qs(m->getLicencia())), DialogoFormulario::texto("Placa", qs(m->getVehiculo().getPlaca())),
                         DialogoFormulario::texto("Tipo de vehiculo", qs(m->getVehiculo().getTipo())),
                         DialogoFormulario::texto("Modelo", qs(m->getVehiculo().getModelo())),
                         DialogoFormulario::decimal("Latitud", -90, 90, QString::number(m->getUbicacion().getLatitud(), 'f', 4)),
                         DialogoFormulario::decimal("Longitud", -180, 180, QString::number(m->getUbicacion().getLongitud(), 'f', 4))}, this);
    if (d.exec() != QDialog::Accepted) return;
    QStringList v = d.valores();
    controlador->editarMensajero(m, v[0].toStdString(), v[1].toStdString(), v[2].toStdString(), v[3].toStdString(), v[4].toStdString(),
                                 v[5].toStdString(), v[6].toDouble(), v[7].toDouble());
}

void EntidadesTab::cambiarEstadoMensajero() {
    int i = tablaMensajeros->currentRow();
    if (i < 0) { QMessageBox::information(this, "Estado", "Selecciona un mensajero."); return; }
    MensajeroPtr m = controlador->mensajeros()[i];
    DialogoFormulario d("Cambiar estado", {DialogoFormulario::opcion("Nuevo estado", {"DISPONIBLE", "OCUPADO"}, qs(estadoMensajeroATexto(m->getEstado())))}, this);
    if (d.exec() != QDialog::Accepted) return;
    controlador->cambiarEstadoMensajero(m, d.valores()[0] == "OCUPADO" ? EstadoMensajero::OCUPADO : EstadoMensajero::DISPONIBLE);
}

void EntidadesTab::eliminarMensajero() {
    int i = tablaMensajeros->currentRow();
    if (i < 0) { QMessageBox::information(this, "Eliminar", "Selecciona un mensajero."); return; }
    MensajeroPtr m = controlador->mensajeros()[i];
    if (confirmar("Eliminar a " + qs(m->getNombre()) + "?")) controlador->eliminarMensajero(m);
}
