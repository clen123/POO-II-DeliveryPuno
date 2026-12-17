#pragma once
#include <QHash>
#include <QPixmap>
#include <QPoint>
#include <QSet>
#include <QString>
#include <QWidget>

class ControladorDelivery;
class QNetworkAccessManager;
class QNetworkReply;
class QPushButton;
class QTimer;

// Mapa GPS limitado a Puno (no se puede alejar ni mover fuera de la ciudad): muestra calles reales de OpenStreetMap (teselas descargadas con QNetworkAccessManager y guardadas
// en cache de disco) y dibuja encima establecimientos, clientes, mensajeros y la ruta de la orden seguida.
// Sin internet muestra una cuadricula simple con los mismos marcadores.
class MapaWidget : public QWidget {
    Q_OBJECT
public:
    // _controlador puede ser nullptr (por ejemplo en el selector de ubicacion)
    explicit MapaWidget(ControladorDelivery* _controlador, QWidget* _parent = nullptr);
    void seguirOrden(const QString& _id);
    // Modo "elegir ubicacion": un clic en el mapa emite puntoElegido()
    void activarSeleccion(bool _activo);
    void setPuntoElegido(double _lat, double _lon);
    void setVista(double _lat, double _lon, int _zoom);
public slots:
    void actualizarProgreso(const QString& _id, double _fraccion);
    void refrescar();
    void ajustarVista();   // encuadra automaticamente los puntos importantes
signals:
    void puntoElegido(double lat, double lon);
protected:
    void paintEvent(QPaintEvent*) override;
    void resizeEvent(QResizeEvent*) override;
    void wheelEvent(QWheelEvent* _e) override;
    void mousePressEvent(QMouseEvent* _e) override;
    void mouseMoveEvent(QMouseEvent* _e) override;
    void mouseReleaseEvent(QMouseEvent* _e) override;
private slots:
    void alTesela(QNetworkReply* _respuesta);
private:
    QPointF aPantalla(double _lat, double _lon) const;
    void dePantalla(const QPointF& _p, double& _lat, double& _lon) const;
    void cambiarZoom(int _nuevo, const QPointF& _ancla);
    void limitarCentro();   // el mapa no puede salir de la zona de Puno
    void pedirTesela(int _z, int _x, int _y, const QString& _clave);
    void dibujarTeselas(QPainter& _p);
    void dibujarEntidades(QPainter& _p);
    void dibujarLeyenda(QPainter& _p);

    ControladorDelivery* controlador;
    double latC = -15.8402, lonC = -70.0219;   // centro de la vista (Puno)
    int zoom = 14;
    bool manual = false;       // true si el usuario movio el mapa (se deja de encuadrar solo)
    bool seleccion = false;
    bool hayPunto = false;
    double latP = 0.0, lonP = 0.0;
    QString idSeguida;
    double fraccion = 0.0;

    QNetworkAccessManager* red;
    QHash<QString, QPixmap> teselas;
    QSet<QString> pendientes;
    QSet<QString> fallidas;
    int exitos = 0;
    QTimer* reintento;

    bool arrastrando = false;
    bool movido = false;
    QPoint pressPos, ultimoPos;
    QPushButton* btnMas;
    QPushButton* btnMenos;
    QPushButton* btnCentrar;
};
