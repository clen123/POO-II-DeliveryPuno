#include "pedidotab.h"
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>
#include "dialogoformulario.h"
#include "utilsvista.h"
#include "../controller/controladordelivery.h"

PedidoTab::PedidoTab(ControladorDelivery* _controlador, bool _esAdmin, const QString& _usuario, QWidget* _parent)
    : QWidget(_parent), controlador(_controlador), esAdmin(_esAdmin), usuario(_usuario) {
    auto* raiz = new QVBoxLayout(this);

    // --- 1. Donde pedir ---
    auto* gbDatos = new QGroupBox("1. Elige donde quieres pedir");
    auto* fila1 = new QHBoxLayout(gbDatos);
    comboTipo = new QComboBox();
    comboEstab = new QComboBox();
    comboCliente = new QComboBox();
    lblCliente = new QLabel();
    btnPerfil = new QPushButton("Completar mi perfil de cliente");
    fila1->addWidget(new QLabel("Tipo:"));
    fila1->addWidget(comboTipo);
    fila1->addWidget(new QLabel("Establecimiento:"));
    fila1->addWidget(comboEstab, 1);
    if (esAdmin) {
        fila1->addWidget(new QLabel("Pedido a nombre de:"));
        fila1->addWidget(comboCliente, 1);
    } else {
        fila1->addWidget(lblCliente, 1);
        fila1->addWidget(btnPerfil);
    }
    raiz->addWidget(gbDatos);

    // --- 2 y 3. Menu y carrito ---
    auto* medio = new QHBoxLayout();
    auto* gbMenu = new QGroupBox("2. Menu (doble clic para agregar)");
    auto* vMenu = new QVBoxLayout(gbMenu);
    tablaMenu = crearTabla({"#", "Categoria", "Producto", "Descripcion", "Precio"});
    vMenu->addWidget(tablaMenu);
    auto* filaAgregar = new QHBoxLayout();
    spinCantidad = new QSpinBox();
    spinCantidad->setRange(1, 99);
    btnAgregar = new QPushButton("Agregar al carrito");
    filaAgregar->addWidget(new QLabel("Cantidad:"));
    filaAgregar->addWidget(spinCantidad);
    filaAgregar->addWidget(btnAgregar);
    filaAgregar->addStretch();
    vMenu->addLayout(filaAgregar);
    medio->addWidget(gbMenu, 3);

    auto* gbCarrito = new QGroupBox("3. Tu carrito");
    auto* vCarrito = new QVBoxLayout(gbCarrito);
    tablaCarrito = crearTabla({"Cant.", "Producto", "Subtotal"});
    vCarrito->addWidget(tablaCarrito);
    btnQuitar = new QPushButton("Quitar seleccionado");
    vCarrito->addWidget(btnQuitar);
    lblResumen = new QLabel();
    lblResumen->setWordWrap(true);
    vCarrito->addWidget(lblResumen);
    medio->addWidget(gbCarrito, 2);
    raiz->addLayout(medio, 1);

    // --- 4. Pago ---
    auto* gbPago = new QGroupBox("4. Pago");
    auto* filaPago = new QHBoxLayout(gbPago);
    comboPago = new QComboBox();
    comboPago->addItems({"Efectivo", "Yape / Plin", "Tarjeta"});
    spinPaga = new QDoubleSpinBox();
    spinPaga->setRange(0, 100000);
    spinPaga->setDecimals(2);
    spinPaga->setPrefix("S/ ");
    btnPagar = new QPushButton("Confirmar y pagar");
    btnCancelar = new QPushButton("Cancelar pedido");
    filaPago->addWidget(new QLabel("Metodo:"));
    filaPago->addWidget(comboPago);
    filaPago->addWidget(new QLabel("Paga con:"));
    filaPago->addWidget(spinPaga);
    filaPago->addStretch();
    filaPago->addWidget(btnCancelar);
    filaPago->addWidget(btnPagar);
    raiz->addWidget(gbPago);

    connect(comboTipo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &PedidoTab::alCambiarTipo);
    connect(comboEstab, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &PedidoTab::alCambiarEstablecimiento);
    connect(comboPago, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &PedidoTab::alCambiarPago);
    connect(btnPerfil, &QPushButton::clicked, this, &PedidoTab::completarPerfil);
    connect(btnAgregar, &QPushButton::clicked, this, &PedidoTab::agregarProducto);
    connect(tablaMenu, &QTableWidget::cellDoubleClicked, this, [this]() { agregarProducto(); });
    connect(btnQuitar, &QPushButton::clicked, this, &PedidoTab::quitarProducto);
    connect(btnPagar, &QPushButton::clicked, this, &PedidoTab::confirmarYPagar);
    connect(btnCancelar, &QPushButton::clicked, this, &PedidoTab::cancelarPedido);
    connect(controlador, &ControladorDelivery::catalogoCambiado, this, &PedidoTab::recargarCombos);

    recargarCombos();
    actualizarEstado();
}

EstablecimientoPtr PedidoTab::establecimientoActual() const {
    int i = comboEstab->currentIndex();
    if (i < 0 || i >= static_cast<int>(estabMostrados.size())) return nullptr;
    return estabMostrados[i];
}

// El cliente es el de la cuenta (o el elegido por el administrador)
ClientePtr PedidoTab::clienteActual() const {
    if (esAdmin) {
        int i = comboCliente->currentIndex();
        if (i < 0 || i >= static_cast<int>(controlador->clientes().size())) return nullptr;
        return controlador->clientes()[i];
    }
    return controlador->buscarClientePorUsuario(usuario);
}

// Llena los combos con los datos del controlador conservando lo que estaba elegido
void PedidoTab::recargarCombos() {
    if (orden) return;   // con un pedido en curso los combos estan bloqueados
    QString tipoAnterior = comboTipo->currentText();
    QString clienteAnterior = comboCliente->currentText();

    comboTipo->blockSignals(true);
    comboTipo->clear();
    for (const std::string& t : controlador->tiposEstablecimiento()) comboTipo->addItem(qs(t));
    int it = comboTipo->findText(tipoAnterior);
    comboTipo->setCurrentIndex(it >= 0 ? it : (comboTipo->count() > 0 ? 0 : -1));
    comboTipo->blockSignals(false);

    if (esAdmin) {
        comboCliente->clear();
        for (const ClientePtr& c : controlador->clientes()) comboCliente->addItem(qs(c->getNombre()) + " - " + qs(c->getDireccion()));
        int ic = comboCliente->findText(clienteAnterior);
        if (ic >= 0) comboCliente->setCurrentIndex(ic);
    } else {
        ClientePtr c = clienteActual();
        lblCliente->setText(c ? "Entrega a: <b>" + qs(c->getNombre()) + "</b> - " + qs(c->getDireccion())
                              : "<span style='color:#d93025'>Tu cuenta aun no tiene un perfil de cliente.</span>");
        btnPerfil->setVisible(!c);
    }
    alCambiarTipo();
}

void PedidoTab::alCambiarTipo() {
    if (orden) return;
    QString estAnterior = comboEstab->currentText();
    comboEstab->blockSignals(true);
    comboEstab->clear();
    estabMostrados.clear();
    if (comboTipo->currentIndex() >= 0) {
        estabMostrados = controlador->establecimientosDeTipo(comboTipo->currentText().toStdString());
        for (const EstablecimientoPtr& e : estabMostrados) comboEstab->addItem(qs(e->getNombre()));
    }
    int ie = comboEstab->findText(estAnterior);
    comboEstab->setCurrentIndex(ie >= 0 ? ie : (comboEstab->count() > 0 ? 0 : -1));
    comboEstab->blockSignals(false);
    alCambiarEstablecimiento();
}

void PedidoTab::alCambiarEstablecimiento() {
    mostrarMenu();
    actualizarEstado();
}

void PedidoTab::mostrarMenu() {
    tablaMenu->setRowCount(0);
    EstablecimientoPtr e = establecimientoActual();
    if (!e) return;
    int n = 1;
    for (const ItemMenuPtr& it : e->verMenu()) {
        agregarFila(tablaMenu, {QString::number(n++), qs(it->getCategoria()), qs(it->getNombre()), qs(it->getDescripcion()), solesQ(it->getPrecio())});
    }
}

// Para cuentas antiguas que no tienen perfil de cliente
void PedidoTab::completarPerfil() {
    DialogoFormulario d("Completar perfil de cliente",
                        {DialogoFormulario::texto("Nombre completo"), DialogoFormulario::texto("Telefono"), DialogoFormulario::texto("Direccion de entrega"),
                         DialogoFormulario::decimal("Latitud", -90, 90), DialogoFormulario::decimal("Longitud", -180, 180)}, this);
    if (d.exec() != QDialog::Accepted) return;
    QStringList v = d.valores();
    controlador->registrarCliente(v[0].toStdString(), v[1].toStdString(), v[2].toStdString(), v[3].toDouble(), v[4].toDouble(), usuario.toStdString());
}

// El carrito se crea solo al agregar el primer producto
void PedidoTab::agregarProducto() {
    EstablecimientoPtr e = establecimientoActual();
    int fila = tablaMenu->currentRow();
    if (!e || fila < 0 || fila >= static_cast<int>(e->verMenu().size())) {
        QMessageBox::information(this, "Producto", "Selecciona un producto del menu.");
        return;
    }
    if (!orden) {
        ClientePtr cliente = clienteActual();
        if (!cliente) {
            QMessageBox::warning(this, "Cliente", esAdmin ? "Registra un cliente en la pestana de gestion." : "Completa tu perfil de cliente para poder pedir.");
            return;
        }
        orden = controlador->crearOrden(cliente, e);
    }
    orden->agregarItem(e->verMenu()[fila], spinCantidad->value());
    actualizarCarrito();
    actualizarEstado();
}

void PedidoTab::quitarProducto() {
    if (!orden) return;
    int fila = tablaCarrito->currentRow();
    if (fila < 0 || !orden->quitarDetalle(fila)) {
        QMessageBox::information(this, "Carrito", "Selecciona una linea del carrito.");
        return;
    }
    if (orden->getDetalles().empty()) orden.reset();   // carrito vacio = sin pedido en curso
    actualizarCarrito();
    actualizarEstado();
}

void PedidoTab::actualizarCarrito() {
    tablaCarrito->setRowCount(0);
    if (!orden) {
        lblResumen->clear();
        return;
    }
    for (const DetalleOrden& d : orden->getDetalles()) {
        agregarFila(tablaCarrito, {QString::number(d.getCantidad()), qs(d.getItem()->getNombre()), solesQ(d.calcularSubtotal())});
    }
    lblResumen->setText(QString("Distancia: %1 km | Entrega: %2\nSubtotal: %3 | <b>TOTAL: %4</b>")
                            .arg(orden->getDistanciaKm(), 0, 'f', 2).arg(solesQ(orden->getTarifaEntrega()))
                            .arg(solesQ(orden->calcularSubtotal())).arg(solesQ(orden->calcularTotal())));
    if (comboPago->currentIndex() == 0) spinPaga->setValue(orden->calcularTotal());
}

void PedidoTab::actualizarEstado() {
    bool enCurso = (orden != nullptr);
    bool puedeAgregar = establecimientoActual() != nullptr && clienteActual() != nullptr;
    comboTipo->setEnabled(!enCurso);
    comboEstab->setEnabled(!enCurso);
    comboCliente->setEnabled(!enCurso);
    btnAgregar->setEnabled(puedeAgregar);
    spinCantidad->setEnabled(puedeAgregar);
    btnQuitar->setEnabled(enCurso);
    btnPagar->setEnabled(enCurso);
    btnCancelar->setEnabled(enCurso);
    comboPago->setEnabled(enCurso);
    spinPaga->setEnabled(enCurso && comboPago->currentIndex() == 0);
    if (!enCurso) {
        tablaCarrito->setRowCount(0);
        lblResumen->setText("Tu carrito esta vacio. Elige un producto del menu y pulsa \"Agregar al carrito\".");
    }
}

void PedidoTab::alCambiarPago() {
    spinPaga->setEnabled(orden && comboPago->currentIndex() == 0);
}

void PedidoTab::cancelarPedido() {
    orden.reset();
    actualizarEstado();
    recargarCombos();
}

void PedidoTab::confirmarYPagar() {
    if (!orden) return;
    if (orden->getDetalles().empty()) {
        QMessageBox::warning(this, "Carrito vacio", "Agrega al menos un producto antes de confirmar.");
        return;
    }
    double total = orden->calcularTotal();

    // Boleta
    QString boleta = "Cliente: " + qs(orden->getCliente()->getNombre()) + " | " + qs(orden->getCliente()->getDireccion()) +
                     "\nEstablecimiento: " + qs(orden->getEstablecimiento()->getNombre()) + "\n\n";
    for (const DetalleOrden& d : orden->getDetalles()) {
        boleta += QString("  %1 x %2 (%3 c/u) = %4\n").arg(d.getCantidad()).arg(qs(d.getItem()->getNombre()))
                      .arg(solesQ(d.getItem()->getPrecio())).arg(solesQ(d.calcularSubtotal()));
    }
    boleta += "\nSubtotal: " + solesQ(orden->calcularSubtotal()) + "\nEntrega (" + QString::number(orden->getDistanciaKm(), 'f', 2) +
              " km): " + solesQ(orden->getTarifaEntrega()) + "\nTOTAL A PAGAR: " + solesQ(total);
    if (QMessageBox::question(this, "Resumen del pedido", boleta + "\n\nConfirmar y pagar?") != QMessageBox::Yes) return;

    std::string metodo;
    int idx = comboPago->currentIndex();
    if (idx == 0) {
        double paga = spinPaga->value();
        if (paga + 0.001 < total) {
            QMessageBox::warning(this, "Monto insuficiente", "Faltan " + solesQ(total - paga) + ".");
            return;
        }
        QMessageBox::information(this, "Pago", "Pago recibido. Vuelto: " + solesQ(redondear2(paga - total)));
        metodo = "EFECTIVO";
    } else if (idx == 1) {
        QMessageBox::information(this, "Pago", "Pago de " + solesQ(total) + " recibido por Yape/Plin.");
        metodo = "YAPE/PLIN";
    } else {
        QMessageBox::information(this, "Pago", "Pago de " + solesQ(total) + " aprobado con tarjeta.");
        metodo = "TARJETA";
    }

    OrdenPtr confirmada = orden;
    orden.reset();
    controlador->confirmarOrden(confirmada, metodo);
    emit pedidoConfirmado(qs(confirmada->getId()));
    actualizarEstado();
    recargarCombos();
}
