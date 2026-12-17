#include "mapawidget.h"
#include <QMouseEvent>
#include <QNetworkAccessManager>
#include <QNetworkDiskCache>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>
#include <QWheelEvent>
#include <algorithm>
#include <cmath>
#include <vector>
#include "../controller/controladordelivery.h"
#include "utilsvista.h"

namespace {
const double PI = 3.14159265358979323846;
const int TAM_TESELA = 256;
const int ZOOM_MIN = 13;   // a este zoom solo cabe la zona de Puno (no se puede alejar hasta ver el mundo)
const int ZOOM_MAX = 18;

// Zona de cobertura: ciudad de Puno y alrededores. Fuera de este rectangulo no se muestra ni se descarga mapa.
const double PUNO_LAT_MIN = -15.90, PUNO_LAT_MAX = -15.78;
const double PUNO_LON_MIN = -70.10, PUNO_LON_MAX = -69.95;
bool dentroDePuno(double _lat, double _lon) {
    return _lat >= PUNO_LAT_MIN && _lat <= PUNO_LAT_MAX && _lon >= PUNO_LON_MIN && _lon <= PUNO_LON_MAX;
}

// Proyeccion Web Mercator: (lat, lon) -> pixel del "mundo" completo a ese zoom
QPointF mundo(double _lat, double _lon, int _z) {
    _lat = std::max(-85.0511, std::min(85.0511, _lat));
    const double n = std::ldexp(static_cast<double>(TAM_TESELA), _z);
    const double s = std::sin(_lat * PI / 180.0);
    return QPointF((_lon + 180.0) / 360.0 * n, (0.5 - std::log((1.0 + s) / (1.0 - s)) / (4.0 * PI)) * n);
}
void deMundo(const QPointF& _p, int _z, double& _lat, double& _lon) {
    const double n = std::ldexp(static_cast<double>(TAM_TESELA), _z);
    _lon = _p.x() / n * 360.0 - 180.0;
    _lat = std::atan(std::sinh(PI * (1.0 - 2.0 * _p.y() / n))) * 180.0 / PI;
}
QPointF posicion(const QMouseEvent* _e) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    return _e->position();
#else
    return _e->localPos();
#endif
}
QPointF posicion(const QWheelEvent* _e) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    return _e->position();
#else
    return _e->posF();
#endif
}

const QColor COL_ESTAB(26, 115, 232);
const QColor COL_CLIENTE(24, 128, 56);
const QColor COL_LIBRE(242, 153, 0);
const QColor COL_OCUPADO(217, 48, 37);

// Marcador tipo "pin" de mapa con una letra dentro. _punta es el punto exacto de la coordenada.
void dibujarPin(QPainter& _p, const QPointF& _punta, const QColor& _color, const QString& _letra, double _e = 1.0) {
    const double r = 11.0 * _e;
    const QPointF cabeza(_punta.x(), _punta.y() - 21.0 * _e);
    QPainterPath trazo;
    trazo.addEllipse(cabeza, r, r);
    QPainterPath cola;
    cola.moveTo(cabeza.x() - r * 0.8, cabeza.y() + r * 0.6);
    cola.lineTo(_punta);
    cola.lineTo(cabeza.x() + r * 0.8, cabeza.y() + r * 0.6);
    cola.closeSubpath();
    trazo = trazo.united(cola);
    _p.setPen(QPen(Qt::white, 2));
    _p.setBrush(_color);
    _p.drawPath(trazo);
    _p.setPen(Qt::white);
    QFont f = _p.font();
    f.setBold(true);
    f.setPointSizeF(std::max(6.0, 9.0 * _e));
    _p.setFont(f);
    _p.drawText(QRectF(cabeza.x() - r, cabeza.y() - r, 2 * r, 2 * r), Qt::AlignCenter, _letra);
}

// Etiqueta con fondo blanco a la derecha del pin
void dibujarEtiqueta(QPainter& _p, const QPointF& _punta, const QString& _texto, const QColor& _borde) {
    QFont f = _p.font();
    f.setBold(true);
    f.setPointSizeF(8.5);
    _p.setFont(f);
    const QFontMetrics fm(f);
    const int w = fm.horizontalAdvance(_texto) + 12;
    const QRectF r(_punta.x() + 14, _punta.y() - 36, w, fm.height() + 6);
    _p.setPen(QPen(_borde, 1.5));
    _p.setBrush(QColor(255, 255, 255, 235));
    _p.drawRoundedRect(r, 5, 5);
    _p.setPen(QColor(32, 33, 36));
    _p.drawText(r, Qt::AlignCenter, _texto);
}
}  // namespace

MapaWidget::MapaWidget(ControladorDelivery* _controlador, QWidget* _parent)
    : QWidget(_parent), controlador(_controlador) {
    setMinimumSize(420, 320);
    setMouseTracking(false);
    setCursor(Qt::OpenHandCursor);

    red = new QNetworkAccessManager(this);
    auto* cache = new QNetworkDiskCache(this);
    cache->setCacheDirectory(QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + "/teselas");
    cache->setMaximumCacheSize(100LL * 1024 * 1024);
    red->setCache(cache);
    connect(red, &QNetworkAccessManager::finished, this, &MapaWidget::alTesela);

    // Si fallo la descarga (sin internet) se vuelve a intentar cada cierto tiempo
    reintento = new QTimer(this);
    reintento->setInterval(15000);
    connect(reintento, &QTimer::timeout, this, [this]() {
        if (fallidas.isEmpty()) return;
        fallidas.clear();
        update();
    });
    reintento->start();

    btnMas = new QPushButton("+", this);
    btnMenos = new QPushButton("-", this);
    btnCentrar = new QPushButton("Centrar", this);
    btnMas->setFixedSize(32, 32);
    btnMenos->setFixedSize(32, 32);
    btnCentrar->setFixedSize(64, 32);
    btnMas->move(10, 10);
    btnMenos->move(10, 46);
    btnCentrar->move(10, 82);
    connect(btnMas, &QPushButton::clicked, this, [this]() { cambiarZoom(zoom + 1, QPointF(width() / 2.0, height() / 2.0)); });
    connect(btnMenos, &QPushButton::clicked, this, [this]() { cambiarZoom(zoom - 1, QPointF(width() / 2.0, height() / 2.0)); });
    connect(btnCentrar, &QPushButton::clicked, this, [this]() {
        if (seleccion && hayPunto) setVista(latP, lonP, std::max(zoom, 16));
        else {
            manual = false;
            ajustarVista();
        }
    });
}

// Mantiene el centro de la vista dentro de la zona de Puno
void MapaWidget::limitarCentro() {
    latC = std::max(PUNO_LAT_MIN, std::min(PUNO_LAT_MAX, latC));
    lonC = std::max(PUNO_LON_MIN, std::min(PUNO_LON_MAX, lonC));
}

// ---------------- API ----------------
void MapaWidget::seguirOrden(const QString& _id) {
    idSeguida = _id;
    fraccion = 0.0;
    manual = false;
    ajustarVista();
}
void MapaWidget::actualizarProgreso(const QString& _id, double _fraccion) {
    if (_id == idSeguida) {
        fraccion = _fraccion;
        update();
    }
}
void MapaWidget::refrescar() {
    if (!manual && !seleccion) ajustarVista();
    else update();
}
void MapaWidget::activarSeleccion(bool _activo) {
    seleccion = _activo;
    setCursor(_activo ? Qt::CrossCursor : Qt::OpenHandCursor);
}
void MapaWidget::setPuntoElegido(double _lat, double _lon) {
    hayPunto = true;
    latP = _lat;
    lonP = _lon;
    update();
}
void MapaWidget::setVista(double _lat, double _lon, int _zoom) {
    latC = _lat;
    lonC = _lon;
    zoom = std::max(ZOOM_MIN, std::min(ZOOM_MAX, _zoom));
    limitarCentro();
    manual = true;
    update();
}

// Encuadra todos los puntos importantes: los de la orden seguida o, si no hay, todas las entidades
void MapaWidget::ajustarVista() {
    std::vector<Ubicacion> pts;
    OrdenPtr orden = (controlador && !idSeguida.isEmpty()) ? controlador->buscarOrden(idSeguida) : nullptr;
    if (orden) {
        pts.push_back(orden->getEstablecimiento()->getUbicacion());
        pts.push_back(orden->getCliente()->getUbicacion());
        if (orden->getMensajero()) pts.push_back(orden->getMensajero()->getUbicacion());
    } else if (controlador) {
        for (const auto& e : controlador->establecimientos()) pts.push_back(e->getUbicacion());
        for (const auto& c : controlador->clientes()) pts.push_back(c->getUbicacion());
        for (const auto& m : controlador->mensajeros()) pts.push_back(m->getUbicacion());
    }
    if (pts.empty()) {
        latC = -15.8402;
        lonC = -70.0219;
        zoom = 14;
        update();
        return;
    }
    auto latMM = std::minmax_element(pts.begin(), pts.end(), [](const Ubicacion& a, const Ubicacion& b) { return a.getLatitud() < b.getLatitud(); });
    auto lonMM = std::minmax_element(pts.begin(), pts.end(), [](const Ubicacion& a, const Ubicacion& b) { return a.getLongitud() < b.getLongitud(); });
    const double minLat = latMM.first->getLatitud(), maxLat = latMM.second->getLatitud();
    const double minLon = lonMM.first->getLongitud(), maxLon = lonMM.second->getLongitud();

    const double margenX = 90.0, margenY = 80.0;
    const double dispX = std::max(60.0, width() - 2 * margenX), dispY = std::max(60.0, height() - 2 * margenY);
    int z = 17;
    for (; z > ZOOM_MIN; z--) {
        QPointF a = mundo(maxLat, minLon, z), b = mundo(minLat, maxLon, z);
        if (std::abs(b.x() - a.x()) <= dispX && std::abs(b.y() - a.y()) <= dispY) break;
    }
    zoom = z;
    QPointF a = mundo(maxLat, minLon, z), b = mundo(minLat, maxLon, z);
    deMundo(QPointF((a.x() + b.x()) / 2.0, (a.y() + b.y()) / 2.0), z, latC, lonC);
    limitarCentro();
    update();
}

// ---------------- Coordenadas ----------------
QPointF MapaWidget::aPantalla(double _lat, double _lon) const {
    const QPointF c = mundo(latC, lonC, zoom), p = mundo(_lat, _lon, zoom);
    return QPointF(width() / 2.0 + p.x() - c.x(), height() / 2.0 + p.y() - c.y());
}
void MapaWidget::dePantalla(const QPointF& _p, double& _lat, double& _lon) const {
    const QPointF c = mundo(latC, lonC, zoom);
    deMundo(QPointF(c.x() + _p.x() - width() / 2.0, c.y() + _p.y() - height() / 2.0), zoom, _lat, _lon);
}
void MapaWidget::cambiarZoom(int _nuevo, const QPointF& _ancla) {
    _nuevo = std::max(ZOOM_MIN, std::min(ZOOM_MAX, _nuevo));
    if (_nuevo == zoom) return;
    double la, lo;
    dePantalla(_ancla, la, lo);   // el punto bajo el cursor debe quedarse bajo el cursor
    zoom = _nuevo;
    const QPointF w = mundo(la, lo, zoom);
    deMundo(QPointF(w.x() - (_ancla.x() - width() / 2.0), w.y() - (_ancla.y() - height() / 2.0)), zoom, latC, lonC);
    limitarCentro();
    manual = true;
    update();
}

// ---------------- Teselas OpenStreetMap ----------------
void MapaWidget::pedirTesela(int _z, int _x, int _y, const QString& _clave) {
    if (pendientes.contains(_clave) || fallidas.contains(_clave)) return;
    pendientes.insert(_clave);
    QNetworkRequest req(QUrl(QString("https://tile.openstreetmap.org/%1/%2/%3.png").arg(_z).arg(_x).arg(_y)));
    req.setRawHeader("User-Agent", "DeliveryPuno/2.0 (proyecto universitario; Qt)");
    req.setAttribute(QNetworkRequest::CacheLoadControlAttribute, QNetworkRequest::PreferCache);
    QNetworkReply* r = red->get(req);
    r->setProperty("clave", _clave);
}

void MapaWidget::alTesela(QNetworkReply* _respuesta) {
    const QString clave = _respuesta->property("clave").toString();
    pendientes.remove(clave);
    QPixmap pm;
    if (_respuesta->error() == QNetworkReply::NoError && pm.loadFromData(_respuesta->readAll())) {
        if (teselas.size() > 400) teselas.clear();
        teselas.insert(clave, pm);
        exitos++;
    } else {
        fallidas.insert(clave);
    }
    _respuesta->deleteLater();
    update();
}

void MapaWidget::dibujarTeselas(QPainter& _p) {
    const int n = 1 << zoom;
    const QPointF c = mundo(latC, lonC, zoom);
    const double ox = c.x() - width() / 2.0, oy = c.y() - height() / 2.0;   // pixel del mundo en la esquina superior izquierda
    const int tx0 = static_cast<int>(std::floor(ox / TAM_TESELA)), tx1 = static_cast<int>(std::floor((ox + width()) / TAM_TESELA));
    const int ty0 = static_cast<int>(std::floor(oy / TAM_TESELA)), ty1 = static_cast<int>(std::floor((oy + height()) / TAM_TESELA));
    _p.fillRect(rect(), QColor(232, 236, 228));
    // Rectangulo de Puno en pixeles del mundo a este zoom: las teselas fuera de el no se piden ni se dibujan
    const QPointF esqSup = mundo(PUNO_LAT_MAX, PUNO_LON_MIN, zoom), esqInf = mundo(PUNO_LAT_MIN, PUNO_LON_MAX, zoom);
    for (int ty = ty0; ty <= ty1; ty++) {
        if (ty < 0 || ty >= n) continue;
        if ((ty + 1) * TAM_TESELA < esqSup.y() || ty * TAM_TESELA > esqInf.y()) continue;
        for (int tx = tx0; tx <= tx1; tx++) {
            if ((tx + 1) * TAM_TESELA < esqSup.x() || tx * TAM_TESELA > esqInf.x()) continue;
            const int txw = ((tx % n) + n) % n;
            const QString clave = QString("%1/%2/%3").arg(zoom).arg(txw).arg(ty);
            const QPoint destino(static_cast<int>(std::lround(tx * TAM_TESELA - ox)), static_cast<int>(std::lround(ty * TAM_TESELA - oy)));
            auto it = teselas.constFind(clave);
            if (it != teselas.constEnd()) {
                _p.drawPixmap(destino, it.value());
            } else {
                // Cuadricula simple mientras llega la tesela (o si no hay internet)
                _p.setPen(QPen(QColor(205, 212, 200), 1));
                _p.setBrush(Qt::NoBrush);
                _p.drawRect(QRect(destino, QSize(TAM_TESELA, TAM_TESELA)));
                pedirTesela(zoom, txw, ty, clave);
            }
        }
    }
}

// ---------------- Dibujo ----------------
void MapaWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    dibujarTeselas(p);
    if (controlador) dibujarEntidades(p);

    if (seleccion && hayPunto) {
        QPointF c = aPantalla(latP, lonP);
        dibujarPin(p, c, QColor(217, 48, 37), "P", 1.3);
    }
    if (!seleccion) dibujarLeyenda(p);

    // Aviso sin conexion y atribucion obligatoria de OpenStreetMap
    QFont f = p.font();
    f.setBold(false);
    f.setPointSizeF(8);
    p.setFont(f);
    if (exitos == 0 && !fallidas.isEmpty()) {
        const QString aviso = "Sin conexion: mostrando mapa simple. Con internet se cargan las calles de Puno.";
        QFontMetrics fm(f);
        QRectF r((width() - fm.horizontalAdvance(aviso) - 16) / 2.0, 8, fm.horizontalAdvance(aviso) + 16, fm.height() + 8);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 243, 205, 240));
        p.drawRoundedRect(r, 5, 5);
        p.setPen(QColor(102, 77, 3));
        p.drawText(r, Qt::AlignCenter, aviso);
    }
    const QString atrib = QString::fromUtf8("\xC2\xA9 OpenStreetMap contributors");
    QFontMetrics fm(f);
    QRectF ra(width() - fm.horizontalAdvance(atrib) - 12, height() - fm.height() - 8, fm.horizontalAdvance(atrib) + 10, fm.height() + 4);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(255, 255, 255, 200));
    p.drawRect(ra);
    p.setPen(QColor(60, 64, 67));
    p.drawText(ra, Qt::AlignCenter, atrib);
}

void MapaWidget::dibujarEntidades(QPainter& _p) {
    OrdenPtr orden = idSeguida.isEmpty() ? nullptr : controlador->buscarOrden(idSeguida);
    const bool enfocado = (orden != nullptr);

    // 1) Entidades que no son de la orden seguida: pequenas y sin nombre
    for (const auto& e : controlador->establecimientos()) {
        if (enfocado && e == orden->getEstablecimiento()) continue;
        dibujarPin(_p, aPantalla(e->getUbicacion().getLatitud(), e->getUbicacion().getLongitud()), COL_ESTAB, "E", enfocado ? 0.7 : 0.9);
        if (!enfocado) dibujarEtiqueta(_p, aPantalla(e->getUbicacion().getLatitud(), e->getUbicacion().getLongitud()), qs(e->getNombre()), COL_ESTAB);
    }
    for (const auto& c : controlador->clientes()) {
        if (enfocado && c == orden->getCliente()) continue;
        dibujarPin(_p, aPantalla(c->getUbicacion().getLatitud(), c->getUbicacion().getLongitud()), COL_CLIENTE, "C", enfocado ? 0.7 : 0.9);
        if (!enfocado) dibujarEtiqueta(_p, aPantalla(c->getUbicacion().getLatitud(), c->getUbicacion().getLongitud()), qs(c->getNombre()), COL_CLIENTE);
    }
    for (const auto& m : controlador->mensajeros()) {
        if (enfocado && m == orden->getMensajero()) continue;
        const QColor col = m->estaDisponible() ? COL_LIBRE : COL_OCUPADO;
        dibujarPin(_p, aPantalla(m->getUbicacion().getLatitud(), m->getUbicacion().getLongitud()), col, "M", enfocado ? 0.7 : 0.9);
        if (!enfocado) dibujarEtiqueta(_p, aPantalla(m->getUbicacion().getLatitud(), m->getUbicacion().getLongitud()), qs(m->getNombre()), col);
    }
    if (!orden) return;

    // 2) Ruta establecimiento -> cliente (linea recta: es la distancia que se cobra)
    const Ubicacion ue = orden->getEstablecimiento()->getUbicacion(), uc = orden->getCliente()->getUbicacion();
    const QPointF a = aPantalla(ue.getLatitud(), ue.getLongitud()), b = aPantalla(uc.getLatitud(), uc.getLongitud());
    _p.setBrush(Qt::NoBrush);
    _p.setPen(QPen(Qt::white, 8, Qt::SolidLine, Qt::RoundCap));
    _p.drawLine(a, b);
    _p.setPen(QPen(COL_ESTAB, 4, Qt::SolidLine, Qt::RoundCap));
    _p.drawLine(a, b);

    // 3) Pastilla con la distancia en el centro de la ruta
    {
        QFont f = _p.font();
        f.setBold(true);
        f.setPointSizeF(9);
        _p.setFont(f);
        const QString txt = QString::number(orden->getDistanciaKm(), 'f', 2) + " km";
        const QFontMetrics fm(f);
        const QPointF m = (a + b) / 2.0;
        const QRectF r(m.x() - fm.horizontalAdvance(txt) / 2.0 - 8, m.y() - fm.height() / 2.0 - 3, fm.horizontalAdvance(txt) + 16, fm.height() + 6);
        _p.setPen(Qt::NoPen);
        _p.setBrush(QColor(32, 33, 36, 235));
        _p.drawRoundedRect(r, 9, 9);
        _p.setPen(Qt::white);
        _p.drawText(r, Qt::AlignCenter, txt);
    }

    // 4) Entidades de la orden, con nombre
    dibujarPin(_p, a, COL_ESTAB, "E", 1.15);
    dibujarEtiqueta(_p, a, qs(orden->getEstablecimiento()->getNombre()), COL_ESTAB);
    dibujarPin(_p, b, COL_CLIENTE, "C", 1.15);
    dibujarEtiqueta(_p, b, qs(orden->getCliente()->getNombre()), COL_CLIENTE);
    if (orden->getMensajero()) {
        const Ubicacion um = orden->getMensajero()->getUbicacion();
        const QPointF pm = aPantalla(um.getLatitud(), um.getLongitud());
        if (orden->getEstado() != EstadoOrden::EN_CAMINO) {
            dibujarPin(_p, pm, COL_OCUPADO, "M", 1.15);
            dibujarEtiqueta(_p, pm, qs(orden->getMensajero()->getNombre()), COL_OCUPADO);
        }
    }

    // 5) Mensajero en movimiento durante EN_CAMINO
    if (orden->getEstado() == EstadoOrden::EN_CAMINO) {
        const Ubicacion pos = Ubicacion::interpolar(ue, uc, fraccion);
        const QPointF c = aPantalla(pos.getLatitud(), pos.getLongitud());
        _p.setPen(QPen(Qt::white, 3));
        _p.setBrush(QColor(255, 200, 0));
        _p.drawEllipse(c, 12, 12);
        _p.setPen(QColor(32, 33, 36));
        QFont f = _p.font();
        f.setBold(true);
        f.setPointSizeF(9);
        _p.setFont(f);
        _p.drawText(QRectF(c.x() - 12, c.y() - 12, 24, 24), Qt::AlignCenter, "M");
        QString nombre = orden->getMensajero() ? qs(orden->getMensajero()->getNombre()) : QString("Mensajero");
        dibujarEtiqueta(_p, QPointF(c.x(), c.y() + 8), nombre + " - en camino", QColor(180, 130, 0));
    }
}

void MapaWidget::dibujarLeyenda(QPainter& _p) {
    struct Item { QColor color; QString texto; };
    const Item items[] = {{COL_ESTAB, "Establecimiento"}, {COL_CLIENTE, "Cliente"}, {COL_LIBRE, "Mensajero libre"}, {COL_OCUPADO, "Mensajero ocupado"}};
    QFont f = _p.font();
    f.setBold(false);
    f.setPointSizeF(8);
    _p.setFont(f);
    const QFontMetrics fm(f);
    const QRectF caja(10, height() - 4 * 18 - 22, 138, 4 * 18 + 12);
    _p.setPen(Qt::NoPen);
    _p.setBrush(QColor(255, 255, 255, 225));
    _p.drawRoundedRect(caja, 6, 6);
    double y = caja.top() + 14;
    for (const Item& it : items) {
        _p.setPen(Qt::NoPen);
        _p.setBrush(it.color);
        _p.drawEllipse(QPointF(caja.left() + 14, y - 3), 5, 5);
        _p.setPen(QColor(32, 33, 36));
        _p.drawText(QPointF(caja.left() + 26, y), it.texto);
        y += 18;
    }
}

// ---------------- Eventos ----------------
void MapaWidget::resizeEvent(QResizeEvent*) {
    if (!manual && !seleccion) ajustarVista();
}

void MapaWidget::wheelEvent(QWheelEvent* _e) {
    const int dy = _e->angleDelta().y();
    if (dy == 0) return;
    cambiarZoom(zoom + (dy > 0 ? 1 : -1), posicion(_e));
}

void MapaWidget::mousePressEvent(QMouseEvent* _e) {
    if (_e->button() != Qt::LeftButton) return;
    arrastrando = true;
    movido = false;
    pressPos = ultimoPos = posicion(_e).toPoint();
}

void MapaWidget::mouseMoveEvent(QMouseEvent* _e) {
    if (!arrastrando) return;
    const QPoint pos = posicion(_e).toPoint();
    if (!movido && (pos - pressPos).manhattanLength() > 4) {
        movido = true;
        setCursor(Qt::ClosedHandCursor);
    }
    if (!movido) return;
    const QPoint d = pos - ultimoPos;
    ultimoPos = pos;
    const QPointF c = mundo(latC, lonC, zoom);
    deMundo(QPointF(c.x() - d.x(), c.y() - d.y()), zoom, latC, lonC);
    limitarCentro();
    manual = true;
    update();
}

void MapaWidget::mouseReleaseEvent(QMouseEvent* _e) {
    if (_e->button() != Qt::LeftButton || !arrastrando) return;
    arrastrando = false;
    setCursor(seleccion ? Qt::CrossCursor : Qt::OpenHandCursor);
    if (!movido && seleccion) {
        double la, lo;
        dePantalla(posicion(_e), la, lo);
        if (!dentroDePuno(la, lo)) return;   // solo se pueden elegir ubicaciones dentro de Puno
        setPuntoElegido(la, lo);
        emit puntoElegido(la, lo);
    }
}
