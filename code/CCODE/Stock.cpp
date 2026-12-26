//
// Created by sergi on 27/09/2026.
//

#include "Stock.h"
#include "Inventario.h"
#include <stdexcept>

void Stock::DarCarta(int cual, Inventario &inv) {
    if (cual<0||cual>=CantidadStock) {
        throw std::out_of_range("ERROR: la posición que has elegido no contiene ninguna carta");
    }else{
        inv.agregarCarta(cartas[cual]);
        for (int i = cual; i < CantidadStock - 1; i++) {
            cartas[i] = cartas[i + 1];
        }
        CantidadStock--;
    }
}