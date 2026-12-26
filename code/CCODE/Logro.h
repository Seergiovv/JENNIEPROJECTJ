//
// Created by sergi on 02/11/2026.
//

#ifndef PROYECTJ_LOGRO_H
#define PROYECTJ_LOGRO_H

#pragma once

#include <string>

class Logro {
private:
    int id;
    std::string nombre;
    std::string descripcion;
    std::string tipoMeta; // ej: "start", "cartas_total", "completar_coleccion"
    int metaValor;        // ej: 1 para start, 50 para cartas
    int recompensaJCoins;
    int recompensaRubies;

public:
    Logro();
    Logro(int id, std::string nombre, std::string descripcion, std::string tipoMeta, int metaValor, int recompensaJCoins, int recompensaRubies);

    // Getters
    int getId() const;
    std::string getNombre() const;
    std::string getDescripcion() const;
    std::string getTipoMeta() const;
    int getMetaValor() const;
    int getRecompensaJCoins() const;
    int getRecompensaRubies() const;
};

#endif //PROYECTJ_LOGRO_H