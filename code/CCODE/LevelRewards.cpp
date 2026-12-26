#include "LevelRewards.h"
#include <sstream>

std::string RecompensaNivel::formatearResumen() const {
    if (!tieneRecompensa()) {
        return "Sin recompensa especial";
    }

    std::vector<std::string> partes;
    if (jcoins > 0)         partes.push_back("+" + std::to_string(jcoins) + " JCoins");
    if (rubies > 0)         partes.push_back("+" + std::to_string(rubies) + (rubies == 1 ? " Rubí" : " Rubíes"));
    if (miniBoxes > 0)      partes.push_back("+" + std::to_string(miniBoxes) + (miniBoxes == 1 ? " Mini Box" : " Mini Boxes"));
    if (specialBoxes > 0)   partes.push_back("+" + std::to_string(specialBoxes) + (specialBoxes == 1 ? " Special Box" : " Special Boxes"));
    if (empoweredBoxes > 0) partes.push_back("+" + std::to_string(empoweredBoxes) + (empoweredBoxes == 1 ? " Empowered Box" : " Empowered Boxes"));
    if (chest > 0)          partes.push_back("+" + std::to_string(chest) + (chest == 1 ? " Chest" : " Chests"));

    std::ostringstream oss;
    for (size_t i = 0; i < partes.size(); ++i) {
        if (i > 0) oss << " · ";
        oss << partes[i];
    }
    return oss.str();
}

RecompensaNivel LevelRewards::obtenerRecompensaNivel(int nivel) {
    RecompensaNivel r;
    r.nivel = nivel;

    switch (nivel) {
        case 1:
            r.titulo = "Primeros pasos";
            r.jcoins = 250;
            break;
        case 2:
            r.titulo = "Ganando apoyo";
            r.jcoins = 300;
            break;
        case 3:
            r.titulo = "En el radar";
            r.jcoins = 350;
            break;
        case 4:
            r.titulo = "Calentando motores";
            r.jcoins = 400;
            break;
        case 5:
            r.titulo = "Etapa Trainee";
            r.jcoins = 600;
            r.miniBoxes = 1;
            break;
        case 6:
            r.titulo = "Práctica constante";
            r.jcoins = 450;
            break;
        case 7:
            r.titulo = "Primeros focos";
            r.jcoins = 500;
            break;
        case 8:
            r.titulo = "Brillo inicial";
            r.jcoins = 550;
            r.rubies = 1;
            break;
        case 9:
            r.titulo = "A un paso del top 10";
            r.jcoins = 600;
            break;
        case 10:
            r.titulo = "Hito Nivel 10";
            r.jcoins = 1000;
            r.specialBoxes = 1;
            break;
        case 11:
            r.titulo = "Rutina de ensayo";
            r.jcoins = 650;
            break;
        case 12:
            r.titulo = "Caja de apoyo";
            r.jcoins = 700;
            r.miniBoxes = 1;
            break;
        case 13:
            r.titulo = "Fandom creciente";
            r.jcoins = 750;
            break;
        case 14:
            r.titulo = "Pre-debut";
            r.jcoins = 800;
            break;
        case 15:
            r.titulo = "Etapa Rookie";
            r.jcoins = 1500;
            r.rubies = 1;
            r.specialBoxes = 1;
            break;
        case 16:
            r.titulo = "Escenario rookie";
            r.jcoins = 900;
            break;
        case 17:
            r.titulo = "Tendencia local";
            r.jcoins = 1000;
            break;
        case 18:
            r.titulo = "Impulso extra";
            r.jcoins = 1100;
            r.miniBoxes = 1;
            break;
        case 19:
            r.titulo = "Rumbo al 20";
            r.jcoins = 1200;
            break;
        case 20:
            r.titulo = "Hito Nivel 20";
            r.jcoins = 2000;
            r.rubies = 2;
            r.empoweredBoxes = 1;
            r.chest = 1;
            break;
        default:
            if (nivel > 20) {
                r.titulo = "Nivel " + std::to_string(nivel);
                r.jcoins = 500 + (nivel * 50);
                if (nivel % 10 == 0) {
                    r.empoweredBoxes = 1;
                    r.rubies = 2;
                } else if (nivel % 5 == 0) {
                    r.specialBoxes = 1;
                    r.rubies = 1;
                }
            }
            break;
    }

    return r;
}

std::vector<RecompensaNivel> LevelRewards::obtenerRecompensasEntreNiveles(int nivelAnterior, int nivelActual) {
    std::vector<RecompensaNivel> lista;
    if (nivelActual <= nivelAnterior) return lista;

    for (int lvl = nivelAnterior + 1; lvl <= nivelActual; ++lvl) {
        RecompensaNivel rec = obtenerRecompensaNivel(lvl);
        if (rec.tieneRecompensa()) {
            lista.push_back(std::move(rec));
        }
    }
    return lista;
}

std::vector<RecompensaNivel> LevelRewards::obtenerPrimeros20Niveles() {
    std::vector<RecompensaNivel> lista;
    lista.reserve(20);
    for (int lvl = 1; lvl <= 20; ++lvl) {
        lista.push_back(obtenerRecompensaNivel(lvl));
    }
    return lista;
}