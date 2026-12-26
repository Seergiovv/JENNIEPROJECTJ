#include "Fan.h"
#include <algorithm>

Fan::Fan(int fansIniciales) {
    setFans(fansIniciales);
}

Fan::Fan(int fansIniciales, int nivelGuardado)
    : fansTotales(std::max(0, fansIniciales)),
      nivel(std::max(0, nivelGuardado)) {
    int calculado = calcularNivelDesdeFans(fansTotales);
    if (calculado > nivel) {
        nivel = calculado;
    }
}

void Fan::setFans(int nuevosFans) {
    fansTotales = std::max(0, nuevosFans);
    nivel = calcularNivelDesdeFans(fansTotales);
}

void Fan::setNivel(int nuevoNivel) {
    nivel = std::max(0, nuevoNivel);
}

int Fan::fansRequeridosParaSubir(int nivelActual) {
    int n = std::max(0, nivelActual);
    // Crecimiento progresivo: base 50 + escalado lineal + cuadrático
    return 50 + (n * 35) + (n * n * 5);
}

int Fan::fansAcumuladosParaNivel(int nivelObjetivo) {
    if (nivelObjetivo <= 0) return 0;
    long long acumulado = 0;
    for (int n = 0; n < nivelObjetivo; ++n) {
        acumulado += fansRequeridosParaSubir(n);
    }
    return static_cast<int>(acumulado);
}

int Fan::calcularNivelDesdeFans(int fansAcumulados) {
    int fans = std::max(0, fansAcumulados);
    int lvl = 0;
    while (fans >= fansAcumuladosParaNivel(lvl + 1)) {
        ++lvl;
        if (lvl >= 999) break;
    }
    return lvl;
}

std::string Fan::obtenerEtiquetaFama(int nivel) {
    if (nivel < 5)  return "Desconocido";
    if (nivel < 15) return "Trainee";
    if (nivel < 30) return "Rookie";
    if (nivel < 50) return "Idol";
    return "Mainstream";
}

int Fan::fansDentroDeNivel() const {
    int baseNivel = fansAcumuladosParaNivel(nivel);
    return std::max(0, fansTotales - baseNivel);
}

int Fan::fansRequeridosTramoActual() const {
    return std::max(1, fansRequeridosParaSubir(nivel));
}

double Fan::porcentajeProgresoNivel() const {
    double pct = (static_cast<double>(fansDentroDeNivel()) / fansRequeridosTramoActual()) * 100.0;
    return std::clamp(pct, 0.0, 100.0);
}

std::string Fan::getEtiquetaFama() const {
    return obtenerEtiquetaFama(nivel);
}

ResultadoGananciaFans Fan::sumarFans(int cantidad) {
    ResultadoGananciaFans res;
    res.fansGanados = std::max(0, cantidad);
    res.nivelAnterior = nivel;

    fansTotales += res.fansGanados;
    int nuevoCalculado = calcularNivelDesdeFans(fansTotales);
    if (nuevoCalculado > nivel) {
        nivel = nuevoCalculado;
    }

    res.fansTotales = fansTotales;
    res.nivelActual = nivel;
    res.subioNivel = (nivel > res.nivelAnterior);
    res.fansEnNivelActual = fansDentroDeNivel();
    res.fansNecesariosSiguienteNivel = fansRequeridosTramoActual();
    res.etiquetaFama = getEtiquetaFama();
    return res;
}