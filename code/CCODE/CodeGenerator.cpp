#include "CodeGenerator.h"
#include <algorithm>
#include <cctype>

std::string CodeGenerator::extraerSeguro(const std::string& texto, size_t longitud) {
    if (texto.empty()) return "";
    // Devuelve el texto recortado a la longitud máxima permitida, sin rellenar con nada si es más corto
    return texto.substr(0, std::min(texto.size(), longitud));
}

std::string CodeGenerator::CodeGenerador(const Carta& carta) {
    std::string base6;

    // 1. Primera letra: Categoría
    std::string catStr = carta.getCategory();
    char letraCat = catStr.empty() ? 'G' : catStr[0];

    // 2. Extraer los caracteres de contenido según si tiene grupo o no (sin relleno de 'X')
    if (carta.getIsGrupo() && !carta.getGrupo().empty() && carta.getGrupo() != "NULL") {
        std::string idol2  = extraerSeguro(carta.getNombrePersona(), 2);
        std::string grupo2 = extraerSeguro(carta.getGrupo(), 2);
        std::string era1   = extraerSeguro(carta.getEra(), 1);

        base6 = std::string(1, letraCat) + idol2 + grupo2 + era1;
    } else {
        std::string persona3 = extraerSeguro(carta.getNombrePersona(), 3);
        std::string era2     = extraerSeguro(carta.getEra(), 2);

        base6 = std::string(1, letraCat) + persona3 + era2;
    }

    // Convertir la base a mayúsculas
    std::transform(
        base6.begin(),
        base6.end(),
        base6.begin(),
        [](unsigned char c) { return static_cast<char>(std::toupper(c)); }
    );

    // 3. Limpiar el índice para quitar el total (ej: de "29/50" extrae "29")
    std::string indiceStr = carta.getIndice();
    if (indiceStr.empty() || indiceStr == "NULL") {
        indiceStr = "1";
    } else {
        size_t posBarra = indiceStr.find('/');
        if (posBarra != std::string::npos) {
            indiceStr = indiceStr.substr(0, posBarra);
        }
    }

    return base6 + indiceStr;
}