//
// Created by sergi on 11/11/2026.
//

#ifndef COFRE_H
#define COFRE_H

#include <string>
#include <random>

struct RecompensaCofre {
    int monedas;
    int rubies;
};

class Cofre {
private:
    std::string idCofre;
    std::string propietarioId;

public:
    Cofre() = default;
    Cofre(std::string id, std::string propietario);

    // --- GETTERS Y SETTERS ---
    std::string getIdCofre() const;
    void setIdCofre(const std::string& id);

    std::string getPropietarioId() const;
    void setPropietarioId(const std::string& id);

    // --- LÓGICA DE APERTURA ---
    // Genera aleatoriamente de 500 a 1000 monedas y de 0 a 1 rubí
    static RecompensaCofre abrirCofre();
};


#endif //PROYECTJ_COFRE_H