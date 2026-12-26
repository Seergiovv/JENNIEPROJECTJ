#include "CardFactory.h"
#include "CodeGenerator.h"
#include <iostream>

std::vector<Carta> CardFactory::crearCartasGrupo(
    const std::string& grupo,
    const std::string& idol,
    const std::string& era,
    const std::string& imagen,
    int ncopias,
    CatalogoDB& catalogo,
    StockDB& stock,
    bool isUnique,
    bool isSecret
) {
    std::vector<Carta> cartas;
    if (ncopias <= 0 || grupo.empty() || idol.empty() || era.empty()) return cartas;

    int totalAGenerar = (isUnique || isSecret) ? 1 : ncopias;
    cartas.reserve(totalAGenerar);

    for (int i = 0; i < totalAGenerar; ++i) {
        Carta c;
        c.setCategoria(CategoriaCarta::GROUP);
        c.setEntidadPrincipal(grupo);
        c.setArtista(idol);
        c.setEra(era);
        c.setImagen(imagen);
        c.setIsUnique(isUnique);
        c.setIsSecret(isSecret);

        if (isUnique) {
            c.setIndice("UNIQUE");
        } else if (isSecret) {
            c.setIndice("");
        } else {
            c.setIndice(std::to_string(i + 1));
        }

        cartas.push_back(std::move(c));
    }

    if (!procesarYGuardar(cartas, catalogo, stock)) {
        std::cerr << "[ERROR CardFactory] No se pudieron registrar las cartas de GROUP.\n";
    }

    return cartas;
}

std::vector<Carta> CardFactory::crearCartasSolista(
    const std::string& selloSolista,
    const std::string& artista,
    const std::string& era,
    const std::string& imagen,
    int ncopias,
    CatalogoDB& catalogo,
    StockDB& stock,
    bool isUnique,
    bool isSecret
) {
    std::vector<Carta> cartas;
    if (ncopias <= 0 || artista.empty() || era.empty()) return cartas;

    int totalAGenerar = (isUnique || isSecret) ? 1 : ncopias;
    cartas.reserve(totalAGenerar);

    for (int i = 0; i < totalAGenerar; ++i) {
        Carta c;
        c.setCategoria(CategoriaCarta::SOLOIST);
        c.setEntidadPrincipal(selloSolista.empty() ? artista : selloSolista);
        c.setArtista(artista);
        c.setEra(era);
        c.setImagen(imagen);
        c.setIsUnique(isUnique);
        c.setIsSecret(isSecret);

        if (isUnique) {
            c.setIndice("UNIQUE");
        } else if (isSecret) {
            c.setIndice("");
        } else {
            c.setIndice(std::to_string(i + 1));
        }

        cartas.push_back(std::move(c));
    }

    if (!procesarYGuardar(cartas, catalogo, stock)) {
        std::cerr << "[ERROR CardFactory] No se pudieron registrar las cartas de SOLOIST.\n";
    }

    return cartas;
}

bool CardFactory::procesarYGuardar(
    std::vector<Carta>& cartas,
    CatalogoDB& catalogo,
    StockDB& stock
) {
    CodeGenerator generador;

    for (auto& carta : cartas) {
        carta.setCodigo(generador.CodeGenerador(carta));

        if (!catalogo.guardarCarta(carta)) {
            std::cerr << "[ERROR Catalogo] Falló al guardar la carta: " << carta.getCodigo() << '\n';
            return false;
        }

        if (!stock.guardarCarta(carta)) {
            std::cerr << "[ERROR Stock] Falló al vincular la referencia en stock: " << carta.getCodigo() << '\n';
            return false;
        }

        std::cout << "[OK] Carta creada [" << carta.getCategory() << "] y disponible en Stock: " << carta.getCodigo() << '\n';
    }

    return true;
}