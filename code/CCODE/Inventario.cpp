#include "Inventario.h"
#include <utility>

// ==========================================
// AGREGAR CARTA (COPIA Y MOVIMIENTO)
// ==========================================

void Inventario::agregarCarta(const Carta& carta) {
    cartas.push_back(carta);
}

void Inventario::agregarCarta(Carta&& carta) {
    cartas.push_back(std::move(carta));
}

// ==========================================
// ELIMINAR CARTA (CONSERVANDO ORDEN)
// ==========================================

bool Inventario::eliminarCarta(size_t posicion) {
    if (posicion >= cartas.size()) {
        return false;
    }

    cartas.erase(cartas.begin() + posicion);
    return true;
}

// ==========================================
// ELIMINAR CARTA (RÁPIDO O(1) SIN CONSERVAR ORDEN)
// ==========================================

bool Inventario::eliminarCartaRapido(size_t posicion) {
    if (posicion >= cartas.size()) {
        return false;
    }

    cartas[posicion] = std::move(cartas.back());
    cartas.pop_back();
    return true;
}