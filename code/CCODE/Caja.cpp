//
// Created by sergi on 01/11/2026.
//

#include "Caja.h"

Caja::Caja(TipoCaja t) : tipo(t) {
    switch (tipo) {
        case TipoCaja::Mini:
            nombre = "Mini Box";
            cantidadCartas = 4;
            break;
        case TipoCaja::Special:
            nombre = "Special Box";
            cantidadCartas = 8;
            break;
        case TipoCaja::Empowered:
            nombre = "Empowered Box";
            cantidadCartas = 15;
            break;
    }
}

TipoCaja Caja::obtenerTipo() const {
    return tipo;
}

std::string Caja::obtenerNombre() const {
    return nombre;
}

int Caja::obtenerCantidadCartas() const {
    return cantidadCartas;
}

std::string Caja::tipoAString(TipoCaja t) {
    switch (t) {
        case TipoCaja::Mini: return "Mini Box";
        case TipoCaja::Special: return "Special Box";
        case TipoCaja::Empowered: return "Empowered Box";
    }
    return "Desconocida";
}

int Caja::obtenerCartasPorTipo(TipoCaja t) {
    switch (t) {
        case TipoCaja::Mini: return 4;
        case TipoCaja::Special: return 8;
        case TipoCaja::Empowered: return 15;
    }
    return 0;
}