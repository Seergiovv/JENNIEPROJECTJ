//
// Created by sergi on 01/11/2026.
//

#pragma once

#include <string>

enum class TipoCaja {
    Mini,
    Special,
    Empowered
};

class Caja {
private:
    TipoCaja tipo;
    std::string nombre;
    int cantidadCartas;

public:
    explicit Caja(TipoCaja t);

    TipoCaja obtenerTipo() const;
    std::string obtenerNombre() const;
    int obtenerCantidadCartas() const;

    static std::string tipoAString(TipoCaja t);
    static int obtenerCartasPorTipo(TipoCaja t);
};