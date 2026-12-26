#ifndef PROYECTJ_BOTEXCEPTION_H
#define PROYECTJ_BOTEXCEPTION_H

#include <exception>
#include <string>

class BotException : public std::exception {
private:
    std::string modulo;
    std::string mensaje;
    std::string mensajeCompleto;

public:
    BotException(const std::string& modulo, const std::string& mensaje)
        : modulo(modulo), mensaje(mensaje) {
        mensajeCompleto = "[" + modulo + "] " + mensaje;
    }

    const char* what() const noexcept override {
        return mensajeCompleto.c_str();
    }

    const std::string& getModulo() const { return modulo; }
    const std::string& getMensaje() const { return mensaje; }
};

// Excepciones especializadas por sub-sistema
class SQLException : public BotException {
public:
    SQLException(const std::string& consulta, const std::string& errorSql)
        : BotException("SQL / DATABASE", "Error en consulta: " + consulta + " -> " + errorSql) {}
};

class CooldownException : public BotException {
public:
    CooldownException(long long segundosRestantes)
        : BotException("COOLDOWN", "Debes esperar " + std::to_string(segundosRestantes) + " segundos.") {}
};

class StockException : public BotException {
public:
    StockException(const std::string& detalle)
        : BotException("STOCK / CATALOGO", detalle) {}
};

#endif // PROYECTJ_BOTEXCEPTION_H