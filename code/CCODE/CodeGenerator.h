#ifndef CODE_GENERATOR_H
#define CODE_GENERATOR_H

#include "Carta.h"
#include <string>

class CodeGenerator {
public:
    CodeGenerator() = default;

    std::string CodeGenerador(const Carta& carta);

private:
    static std::string extraerSeguro(const std::string& texto, size_t longitud);
};

#endif // CODE_GENERATOR_H