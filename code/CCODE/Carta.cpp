#include "Carta.h"
#include <algorithm>
#include <cctype>
#include <sstream>

namespace {
    std::string normalizarMayus(std::string s) {
        std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
            return static_cast<char>(std::toupper(c));
        });
        return s;
    }
} // namespace

CategoriaCarta Carta::stringACategoria(const std::string& cat) {
    std::string norm = normalizarMayus(cat);
    if (norm == "SOLO" || norm == "SOLOIST" || norm == "SOLISTA") {
        return CategoriaCarta::SOLOIST;
    }
    return CategoriaCarta::GROUP;
}

std::string Carta::categoriaAString(CategoriaCarta cat) {
    switch (cat) {
        case CategoriaCarta::GROUP:   return "GROUP";
        case CategoriaCarta::SOLOIST: return "SOLOIST";
    }
    return "GROUP";
}

void Carta::setCategoria(CategoriaCarta cat) {
    categoriaEnum = cat;
    category = categoriaAString(cat);
}

void Carta::setCategory(const std::string& cat) {
    std::string norm = normalizarMayus(cat);
    if (norm == "SECRET") {
        isSecret = true;
    }
    categoriaEnum = stringACategoria(norm);
    category = categoriaAString(categoriaEnum);
}

void Carta::setIsGrupo(bool g) {
    setCategoria(g ? CategoriaCarta::GROUP : CategoriaCarta::SOLOIST);
}

void Carta::setIndice(const std::string& idx) {
    indice = idx;
    std::string norm = normalizarMayus(idx);

    if (norm.empty() || norm == "SECRET") {
        indice = "";
        isSecret = true;
        isUnique = false;
    } else if (norm == "UNIQUE" || norm == "0") {
        indice = "UNIQUE";
        isUnique = true;
        isSecret = false;
    } else {
        isUnique = false;
        isSecret = false;
    }
}

bool Carta::getIsUnique() const {
    return isUnique || normalizarMayus(indice) == "UNIQUE" || indice == "0";
}

bool Carta::getIsSecret() const {
    return isSecret || indice.empty() || normalizarMayus(indice) == "SECRET" || normalizarMayus(category) == "SECRET";
}

std::string Carta::getEtiquetaEntidad() const {
    return (categoriaEnum == CategoriaCarta::SOLOIST) ? "Soloist" : "Group";
}

std::string Carta::getEtiquetaArtista() const {
    if (categoriaEnum == CategoriaCarta::SOLOIST) {
        return "Artist";
    }
    return isKpop ? "Idol" : "Artist";
}

std::string Carta::getIndiceFormateado() const {
    if (getIsSecret()) return "";
    if (getIsUnique()) return "UNIQUE";
    return indice;
}

std::string Carta::formatearFichaEmbed() const {
    std::stringstream ss;

    if (!entidadPrincipal.empty() && entidadPrincipal != "NULL") {
        ss << "**" << getEtiquetaEntidad() << ":** " << entidadPrincipal << "\n";
    }

    ss << "**" << getEtiquetaArtista() << ":** " << artista << "\n"
       << "**Era:** " << era;

    std::string idx = getIndiceFormateado();
    if (!idx.empty()) {
        ss << "\n**Index:** `" << idx << "`";
    }

    return ss.str();
}