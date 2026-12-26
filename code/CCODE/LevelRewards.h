#ifndef PROYECTJ_LEVELREWARDS_H
#define PROYECTJ_LEVELREWARDS_H

#include <string>
#include <vector>

struct RecompensaNivel {
    int nivel = 0;
    std::string titulo;
    int jcoins = 0;
    int rubies = 0;
    int miniBoxes = 0;
    int specialBoxes = 0;
    int empoweredBoxes = 0;
    int chest = 0;

    bool tieneRecompensa() const {
        return jcoins > 0 || rubies > 0 || miniBoxes > 0 ||
               specialBoxes > 0 || empoweredBoxes > 0 || chest > 0;
    }

    std::string formatearResumen() const;
};

class LevelRewards {
public:
    // Devuelve la recompensa configurada para un nivel concreto (niveles 1..20 y escalado base)
    static RecompensaNivel obtenerRecompensaNivel(int nivel);

    // Devuelve todas las recompensas entre nivelAnterior (exclusivo) y nivelActual (inclusivo)
    static std::vector<RecompensaNivel> obtenerRecompensasEntreNiveles(int nivelAnterior, int nivelActual);

    // Devuelve el catálogo de los primeros 20 niveles para consulta o pruebas
    static std::vector<RecompensaNivel> obtenerPrimeros20Niveles();
};

#endif // PROYECTJ_LEVELREWARDS_H