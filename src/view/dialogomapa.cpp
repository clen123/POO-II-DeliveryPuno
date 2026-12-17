#include "dialogomapa.h"
#include <QDialogButtonBox>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include "mapawidget.h"

DialogoMapa::DialogoMapa(double _lat, double _lon, bool _hayPunto, QWidget* _parent) : QDialog(_parent), lat(_lat), lon(_lon) {
    setWindowTitle("Elegir ubicacion en el mapa");
    resize(760, 560);
    auto* layout = new QVBoxLayout(this);
    layout->addWidget(new QLabel("Haz clic en el mapa para marcar la ubicacion. Rueda del mouse = zoom, arrastrar = mover."));
    mapa = new MapaWidget(nullptr);
    mapa->activarSeleccion(true);
    layout->addWidget(mapa, 1);
    lblCoordenadas = new QLabel("Aun no elegiste ninguna ubicacion.");
    layout->addWidget(lblCoordenadas);
    auto* botones = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    btnAceptar = botones->button(QDialogButtonBox::Ok);
    btnAceptar->setEnabled(false);
    connect(botones, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(botones, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(botones);
    connect(mapa, &MapaWidget::puntoElegido, this, &DialogoMapa::alElegir);

    if (_hayPunto) {
        mapa->setVista(_lat, _lon, 16);
        mapa->setPuntoElegido(_lat, _lon);
        alElegir(_lat, _lon);
    } else {
        mapa->setVista(-15.8402, -70.0219, 14);   // Puno
    }
}

void DialogoMapa::alElegir(double _lat, double _lon) {
    lat = _lat;
    lon = _lon;
    lblCoordenadas->setText(QString("Ubicacion elegida: latitud %1, longitud %2").arg(_lat, 0, 'f', 6).arg(_lon, 0, 'f', 6));
    btnAceptar->setEnabled(true);
}

double DialogoMapa::latitud() const { return lat; }
double DialogoMapa::longitud() const { return lon; }
