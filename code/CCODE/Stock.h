//
// Created by sergi on 27/09/2026.
//

#ifndef PROYECTJ_STOCK_H
#define PROYECTJ_STOCK_H
#include "Carta.h"
#include "Inventario.h"
const int Stocktam = 500;
class Stock {
private:
    Carta cartas[Stocktam];
    int CantidadStock=0;

public:
    Stock();
    Stock(int cstock,Carta c[]) {
        for (int i = 0; i < cstock; i++) {
            cartas[i] = c[i];
        }

        CantidadStock = cstock;
    }

    Carta getCarta (int cual) {
        return cartas[cual];
    }

    int getCantidadStock() {
        return CantidadStock;
    }
    void DarCarta(int cual, Inventario &inv);



};
#endif //PROYECTJ_STOCK_H