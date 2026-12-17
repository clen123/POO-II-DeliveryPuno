#include "dialogoformulario.h"
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>
#include "dialogomapa.h"

CampoFormulario DialogoFormulario::texto(const QString& _etiqueta, const QString& _valor) {
    CampoFormulario c; c.etiqueta = _etiqueta; c.tipo = CampoFormulario::Texto; c.valor = _valor; return c;
}
CampoFormulario DialogoFormulario::decimal(const QString& _etiqueta, double _min, double _max, const QString& _valor) {
    CampoFormulario c; c.etiqueta = _etiqueta; c.tipo = CampoFormulario::Decimal; c.min = _min; c.max = _max; c.valor = _valor; return c;
}
CampoFormulario DialogoFormulario::clave(const QString& _etiqueta) {
    CampoFormulario c; c.etiqueta = _etiqueta; c.tipo = CampoFormulario::Clave; return c;
}
CampoFormulario DialogoFormulario::opcion(const QString& _etiqueta, const QStringList& _opciones, const QString& _valor) {
    CampoFormulario c; c.etiqueta = _etiqueta; c.tipo = CampoFormulario::Opcion; c.opciones = _opciones; c.valor = _valor; return c;
}

DialogoFormulario::DialogoFormulario(const QString& _titulo, const QList<CampoFormulario>& _campos, QWidget* _parent)
    : QDialog(_parent), campos(_campos) {
    setWindowTitle(_titulo);
    setMinimumWidth(380);
    auto* layout = new QVBoxLayout(this);
    auto* form = new QFormLayout();
    for (const CampoFormulario& c : campos) {
        if (c.tipo == CampoFormulario::Opcion) {
            auto* cb = new QComboBox();
            cb->addItems(c.opciones);
            int idx = cb->findText(c.valor);
            if (idx >= 0) cb->setCurrentIndex(idx);
            form->addRow(c.etiqueta, cb);
            combos.append(cb);
            edits.append(nullptr);
        } else {
            auto* le = new QLineEdit(c.valor);
            if (c.tipo == CampoFormulario::Clave) le->setEchoMode(QLineEdit::Password);
            form->addRow(c.etiqueta, le);
            edits.append(le);
            combos.append(nullptr);
        }
    }
    layout->addLayout(form);
    for (int i = 0; i < campos.size(); i++) {
        if (campos[i].etiqueta == "Latitud") indiceLat = i;
        if (campos[i].etiqueta == "Longitud") indiceLon = i;
    }
    if (indiceLat >= 0 && indiceLon >= 0) {
        auto* btnMapa = new QPushButton("Elegir ubicacion en el mapa...");
        connect(btnMapa, &QPushButton::clicked, this, &DialogoFormulario::elegirEnMapa);
        layout->addWidget(btnMapa);
    }
    auto* botones = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(botones, &QDialogButtonBox::accepted, this, &DialogoFormulario::validarYAceptar);
    connect(botones, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(botones);
}

void DialogoFormulario::validarYAceptar() {
    for (int i = 0; i < campos.size(); i++) {
        const CampoFormulario& c = campos[i];
        if (c.tipo == CampoFormulario::Opcion) continue;
        QString t = edits[i]->text().trimmed();
        if (c.tipo == CampoFormulario::Texto || c.tipo == CampoFormulario::Clave) {
            if (t.isEmpty()) {
                QMessageBox::warning(this, "Dato requerido", "El campo \"" + c.etiqueta + "\" no puede quedar vacio.");
                return;
            }
        } else {
            bool ok = false;
            double v = t.replace(',', '.').toDouble(&ok);
            if (!ok) {
                QMessageBox::warning(this, "Numero invalido", "El campo \"" + c.etiqueta + "\" debe ser un numero.");
                return;
            }
            if (v < c.min || v > c.max) {
                QMessageBox::warning(this, "Valor fuera de rango",
                                     "El campo \"" + c.etiqueta + "\" debe estar entre " + QString::number(c.min) + " y " + QString::number(c.max) + ".");
                return;
            }
        }
    }
    if (validador) {
        const QString mensaje = validador(valores());
        if (!mensaje.isEmpty()) {
            QMessageBox::warning(this, "Revisa los datos", mensaje);
            return;
        }
    }
    accept();
}

void DialogoFormulario::setValidador(std::function<QString(const QStringList&)> _validador) { validador = std::move(_validador); }

// Abre el mapa para elegir latitud y longitud con un clic
void DialogoFormulario::elegirEnMapa() {
    bool okLat = false, okLon = false;
    double lat = edits[indiceLat]->text().trimmed().replace(',', '.').toDouble(&okLat);
    double lon = edits[indiceLon]->text().trimmed().replace(',', '.').toDouble(&okLon);
    const bool hayPunto = okLat && okLon && lat >= -90 && lat <= 90 && lon >= -180 && lon <= 180;
    DialogoMapa d(lat, lon, hayPunto, this);
    if (d.exec() != QDialog::Accepted) return;
    edits[indiceLat]->setText(QString::number(d.latitud(), 'f', 6));
    edits[indiceLon]->setText(QString::number(d.longitud(), 'f', 6));
}

QStringList DialogoFormulario::valores() const {
    QStringList r;
    for (int i = 0; i < campos.size(); i++) {
        if (campos[i].tipo == CampoFormulario::Opcion) r << combos[i]->currentText();
        else if (campos[i].tipo == CampoFormulario::Decimal) r << edits[i]->text().trimmed().replace(',', '.');
        else if (campos[i].tipo == CampoFormulario::Clave) r << edits[i]->text();
        else r << edits[i]->text().trimmed();
    }
    return r;
}
