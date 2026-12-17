#pragma once
#include <QHeaderView>
#include <QStringList>
#include <QTableWidget>
#include <string>

inline QString qs(const std::string& _s) { return QString::fromStdString(_s); }
inline QString solesQ(double _v) { return "S/ " + QString::number(_v, 'f', 2); }

// Tabla de solo lectura con seleccion por fila
inline QTableWidget* crearTabla(const QStringList& _columnas) {
    auto* t = new QTableWidget(0, _columnas.size());
    t->setHorizontalHeaderLabels(_columnas);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setSelectionMode(QAbstractItemView::SingleSelection);
    t->horizontalHeader()->setStretchLastSection(true);
    t->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    t->verticalHeader()->setVisible(false);
    return t;
}
inline void agregarFila(QTableWidget* _t, const QStringList& _celdas) {
    int fila = _t->rowCount();
    _t->insertRow(fila);
    for (int i = 0; i < _celdas.size(); i++) _t->setItem(fila, i, new QTableWidgetItem(_celdas[i]));
}
