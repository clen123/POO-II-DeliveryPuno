#pragma once
#include <QWidget>

// Linea de tiempo visual de los 4 estados de una orden:
// Pendiente -> Preparando -> En camino -> Entregado
class LineaTiempoWidget : public QWidget {
    Q_OBJECT
public:
    explicit LineaTiempoWidget(QWidget* _parent = nullptr);
    // _indice: 0 a 3 segun el estado; -1 = ninguna orden. _esperando: pendiente sin mensajero libre.
    void setEstado(int _indice, bool _esperando = false);
protected:
    void paintEvent(QPaintEvent*) override;
private:
    int indice = -1;
    bool esperando = false;
};
