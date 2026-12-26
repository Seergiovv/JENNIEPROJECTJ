//
// Created by sergi on 11/11/2026.
//

#include "Cofre.h"

#include "Cofre.h"

Cofre::Cofre(std::string id, std::string propietario)
    : idCofre(std::move(id)), propietarioId(std::move(propietario)) {}

std::string Cofre::getIdCofre() const {
    return idCofre;
}

void Cofre::setIdCofre(const std::string& id) {
    idCofre = id;
}

std::string Cofre::getPropietarioId() const {
    return propietarioId;
}

void Cofre::setPropietarioId(const std::string& id) {
    propietarioId = id;
}

RecompensaCofre Cofre::abrirCofre() {
    std::random_device rd;
    std::mt19937 gen(rd());

    // 500 a 1000 monedas
    std::uniform_int_distribution<> distMonedas(500, 1000);
    // 0 a 1 rubí
    std::uniform_int_distribution<> distRubies(0, 1);

    return {distMonedas(gen), distRubies(gen)};
}