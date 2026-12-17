#pragma once
#include <QDialog>

class MapaWidget;
class QLabel;
class QPushButton;

// Dialogo para elegir una ubicacion GPS haciendo clic en el mapa
class DialogoMapa : public QDialog {
    Q_OBJECT
public:
    // Si _hayPunto es true el mapa se abre centrado en (_lat, _lon) con ese punto marcado
    DialogoMapa(double _lat, double _lon, bool _hayPunto, QWidget* _parent = nullptr);
    double latitud() const;
    double longitud() const;
private slots:
    void alElegir(double _lat, double _lon);
private:
    MapaWidget* mapa;
    QLabel* lblCoordenadas;
    QPushButton* btnAceptar;
    double lat;
    double lon;
};
