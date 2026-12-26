#ifndef PROYECTJ_LOGROSDB_H
#define PROYECTJ_LOGROSDB_H

#pragma once

#include "Database.h"
#include "InventarioDB.h"
#include "JugadorDB.h"
#include <string>
#include <vector>

struct InfoLogro {
    int id = 0;
    std::string nombre;
    std::string descripcion;
    std::string tipoMeta;
    int metaValor = 1;
    int recompensaJcoins = 0;
    int recompensaRubies = 0;
};

class LogrosDB {
private:
    Database& database;

public:
    explicit LogrosDB(Database& db);

    bool crearTablas();
    bool inicializarLogrosBase();

    std::vector<InfoLogro> obtenerTodosLosLogros();
    int obtenerProgresoLogro(const std::string& discordId, const InfoLogro& logro, JugadorDB& jugadorDB, InventarioDB& inventarioDB);
    int obtenerCantidadLogrosReclamados(const std::string& discordId);

    bool estaReclamado(const std::string& discordId, int logroId);
    bool reclamarLogro(const std::string& discordId, int logroId, JugadorDB& jugadorDB);
};

#endif // PROYECTJ_LOGROSDB_H