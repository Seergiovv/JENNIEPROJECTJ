#ifndef PROYECTJ_FAN_H
#define PROYECTJ_FAN_H

#include <string>

struct ResultadoGananciaFans {
    int fansGanados = 0;
    int fansTotales = 0;
    int nivelAnterior = 0;
    int nivelActual = 0;
    bool subioNivel = false;
    int fansEnNivelActual = 0;
    int fansNecesariosSiguienteNivel = 0;
    std::string etiquetaFama;
};

class Fan {
private:
    int fansTotales = 0;
    int nivel = 0;

public:
    Fan() = default;
    explicit Fan(int fansIniciales);
    Fan(int fansIniciales, int nivelGuardado);

    int getFans() const { return fansTotales; }
    int getNivel() const { return nivel; }

    void setFans(int nuevosFans);
    void setNivel(int nuevoNivel);

    // Fans acumulados necesarios para alcanzar un nivel concreto (0 -> 0 fans)
    static int fansAcumuladosParaNivel(int nivelObjetivo);

    // Fans requeridos entre `nivelActual` y `nivelActual + 1` (curva progresiva)
    static int fansRequeridosParaSubir(int nivelActual);

    // Calcula el nivel correspondiente a un total de fans acumulados
    static int calcularNivelDesdeFans(int fansAcumulados);

    // Etiqueta de fama según nivel (escalable en el futuro)
    static std::string obtenerEtiquetaFama(int nivel);

    // Fans restantes dentro del nivel actual y total del tramo
    int fansDentroDeNivel() const;
    int fansRequeridosTramoActual() const;
    double porcentajeProgresoNivel() const;
    std::string getEtiquetaFama() const;

    // Aplica una ganancia de fans y devuelve el detalle de subida de nivel
    ResultadoGananciaFans sumarFans(int cantidad);
};

#endif // PROYECTJ_FAN_H