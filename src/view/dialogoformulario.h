#pragma once
#include <QDialog>
#include <QList>
#include <functional>
#include <QStringList>

class QLineEdit;
class QComboBox;

struct CampoFormulario {
    enum Tipo { Texto, Decimal, Opcion, Clave };
    QString etiqueta;
    Tipo tipo = Texto;
    QString valor;                 // valor inicial
    double min = -1e9;             // solo Decimal
    double max = 1e9;              // solo Decimal
    QStringList opciones;          // solo Opcion
};

// Formulario generico con validacion (texto no vacio, numeros dentro de un rango)
class DialogoFormulario : public QDialog {
    Q_OBJECT
public:
    DialogoFormulario(const QString& _titulo, const QList<CampoFormulario>& _campos, QWidget* _parent = nullptr);
    QStringList valores() const;
    // Validacion extra al pulsar Aceptar: devuelve el mensaje de error ("" si todo esta bien)
    void setValidador(std::function<QString(const QStringList&)> _validador);
    static CampoFormulario texto(const QString& _etiqueta, const QString& _valor = "");
    static CampoFormulario decimal(const QString& _etiqueta, double _min, double _max, const QString& _valor = "");
    static CampoFormulario clave(const QString& _etiqueta);
    static CampoFormulario opcion(const QString& _etiqueta, const QStringList& _opciones, const QString& _valor = "");
private slots:
    void validarYAceptar();
    void elegirEnMapa();
private:
    QList<CampoFormulario> campos;
    QList<QLineEdit*> edits;        // nullptr si el campo es Opcion
    QList<QComboBox*> combos;       // nullptr si el campo no es Opcion
    std::function<QString(const QStringList&)> validador;
    int indiceLat = -1;             // campos "Latitud" y "Longitud" (si existen, se ofrece elegir en el mapa)
    int indiceLon = -1;
};
