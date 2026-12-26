#ifndef PROYECTJ_DISPLAYDB_H
#define PROYECTJ_DISPLAYDB_H

#include <sqlite3.h>
#include <string>
#include <vector>
#include "Database.h"
#include "../CCODE/Carta.h"

struct DisplayUsuario {
    std::string slot1;
    std::string slot2;
    std::string slot3;
    std::string specialFotoUrl; // Preparado para futuras fotos grupales especiales
};

class DisplayDB {
private:
    Database& database;

public:
    explicit DisplayDB(Database& db);

    void crearTabla();

    // Asigna un código de carta a un slot (1, 2 o 3). Devuelve false si la carta no pertenece al usuario.
    bool establecerCartaSlot(const std::string& discordId, int slot, const std::string& codigoCarta);

    // Limpia un slot específico (1, 2 o 3) o todos (slot = 0)
    bool limpiarSlot(const std::string& discordId, int slot);

    // Reservado para futuras Special Photos grupales
    bool establecerSpecialFoto(const std::string& discordId, const std::string& urlFoto);

    // Obtiene la configuración raw del display
    DisplayUsuario obtenerDisplay(const std::string& discordId);

    // Obtiene las cartas completas (JOIN con catalogo + validación de que sigan en su inventario)
    std::vector<Carta> obtenerCartasDisplay(const std::string& discordId);
};

#endif // PROYECTJ_DISPLAYDB_H