#ifndef PROYECTJ_JUGADOR_H
#define PROYECTJ_JUGADOR_H

#include "Inventario.h"
#include <string>
#include <utility>
#include <cstdint>

class Jugador {
private:
    std::string discordId;              // Clave primaria de Discord
    std::string nombreusuario = "jugador";

    int dinero = 0;                     // Moneda estándar
    int rubies = 0;                     // Moneda premium (v0.0.4)
    uint32_t badgesMask = 0;            // Bitmask para logros (v0.0.4)

    // Estado de Misiones Diarias (v0.0.4)
    int misionDiariaId = 0;
    bool misionCompletada = false;

    Inventario inv;

public:
    Jugador() = default;

    Jugador(std::string idDiscord, std::string usuario, int dineroInicial = 5000, int rubiesIniciales = 0)
        : discordId(std::move(idDiscord)),
          nombreusuario(std::move(usuario)),
          dinero(dineroInicial),
          rubies(rubiesIniciales) {}

    // ==========================================
    // DISCORD ID Y NOMBRE DE USUARIO
    // ==========================================

    const std::string& getDiscordId() const { return discordId; }
    void setDiscordId(const std::string& id) { discordId = id; }

    const std::string& getNombreUsuario() const { return nombreusuario; }
    void setNombreUsuario(const std::string& usuario) { nombreusuario = usuario; }

    // ==========================================
    // MONEDAS Y RUBÍES (CON OPERACIONES SEGURAS)
    // ==========================================

    int getDinero() const { return dinero; }
    void setDinero(int cantidad) { dinero = (cantidad < 0) ? 0 : cantidad; }

    void añadirDinero(int cantidad) {
        if (cantidad > 0) dinero += cantidad;
    }

    bool restarDinero(int cantidad) {
        if (cantidad <= 0 || dinero < cantidad) return false;
        dinero -= cantidad;
        return true;
    }

    int getRubies() const { return rubies; }
    void setRubies(int cantidad) { rubies = (cantidad < 0) ? 0 : cantidad; }

    void añadirRubies(int cantidad) {
        if (cantidad > 0) rubies += cantidad;
    }

    bool restarRubies(int cantidad) {
        if (cantidad <= 0 || rubies < cantidad) return false;
        rubies -= cantidad;
        return true;
    }

    // ==========================================
    // BADGES / LOGROS (BITMASK)
    // ==========================================

    uint32_t getBadgesMask() const { return badgesMask; }
    void setBadgesMask(uint32_t mask) { badgesMask = mask; }

    void otorgarBadge(uint32_t badgeFlag) {
        badgesMask |= badgeFlag;
    }

    bool tieneBadge(uint32_t badgeFlag) const {
        return (badgesMask & badgeFlag) != 0;
    }

    // ==========================================
    // MISIONES DIARIAS
    // ==========================================

    int getMisionDiariaId() const { return misionDiariaId; }
    void setMisionDiariaId(int id) { misionDiariaId = id; }

    bool isMisionCompletada() const { return misionCompletada; }
    void setMisionCompletada(bool completada) { misionCompletada = completada; }

    // ==========================================
    // INVENTARIO
    // ==========================================

    Inventario& getInventario() { return inv; }
    const Inventario& getInventario() const { return inv; }
};

#endif // PROYECTJ_JUGADOR_H