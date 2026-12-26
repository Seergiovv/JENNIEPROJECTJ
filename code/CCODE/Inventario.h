#ifndef PROYECTJ_INVENTARIO_H
#define PROYECTJ_INVENTARIO_H

#include <vector>
#include <cstddef>
#include "Carta.h"

class Inventario {
private:
    std::vector<Carta> cartas;

public:
    Inventario() = default;

    // Métodos para agregar con soporte de copia y movimiento (Move Semantics)
    void agregarCarta(const Carta& carta);
    void agregarCarta(Carta&& carta);

    // Métodos para eliminar con seguridad
    bool eliminarCarta(size_t posicion);
    bool eliminarCartaRapido(size_t posicion); // O(1) si no importa el orden

    // Consultas y accesos
    const std::vector<Carta>& getCartas() const { return cartas; }
    size_t getCantidadCartas() const { return cartas.size(); }
    bool estaVacio() const { return cartas.empty(); }

    void limpiar() { cartas.clear(); }
};

#endif // PROYECTJ_INVENTARIO_H