#include "lineatiempowidget.h"
#include <QPainter>

LineaTiempoWidget::LineaTiempoWidget(QWidget* _parent) : QWidget(_parent) {
    setMinimumHeight(74);
    setMaximumHeight(74);
}

void LineaTiempoWidget::setEstado(int _indice, bool _esperando) {
    indice = _indice;
    esperando = _esperando;
    update();
}

void LineaTiempoWidget::paintEvent(QPaintEvent*) {
    static const char* nombres[4] = {"Pendiente", "Preparando", "En camino", "Entregado"};
    const QColor verde(24, 128, 56), azul(26, 115, 232), naranja(242, 153, 0), gris(189, 193, 198);
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const double margen = 48.0;
    const double paso = (width() - 2 * margen) / 3.0;
    const double y = 24.0;

    // Lineas que unen los pasos
    for (int i = 0; i < 3; i++) {
        const bool hecho = (indice >= 0) && (i < indice || indice == 3);
        p.setPen(QPen(hecho ? verde : gris, 4, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(QPointF(margen + i * paso, y), QPointF(margen + (i + 1) * paso, y));
    }
    QFont f = p.font();
    f.setPointSizeF(8.0);
    for (int i = 0; i < 4; i++) {
        const QPointF c(margen + i * paso, y);
        const bool completado = (indice >= 0) && (i < indice || indice == 3);
        const bool actual = (indice >= 0) && (i == indice) && indice < 3;
        QColor col = completado ? verde : (actual ? (esperando ? naranja : azul) : gris);
        p.setPen(QPen(Qt::white, 2));
        p.setBrush(col);
        p.drawEllipse(c, actual ? 13 : 10, actual ? 13 : 10);
        if (completado) {   // marca de verificacion dibujada con lineas
            p.setPen(QPen(Qt::white, 2.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.drawLine(QPointF(c.x() - 4.5, c.y()), QPointF(c.x() - 1.5, c.y() + 3.5));
            p.drawLine(QPointF(c.x() - 1.5, c.y() + 3.5), QPointF(c.x() + 5, c.y() - 3.5));
        } else if (actual) {
            p.setPen(Qt::NoPen);
            p.setBrush(Qt::white);
            p.drawEllipse(c, 4, 4);
        }
        f.setBold(actual);
        p.setFont(f);
        p.setPen(actual || completado ? palette().color(QPalette::WindowText) : QColor(128, 134, 139));
        p.drawText(QRectF(c.x() - paso / 2, y + 18, paso, 20), Qt::AlignCenter, nombres[i]);
    }
}
