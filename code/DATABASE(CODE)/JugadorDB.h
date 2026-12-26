#ifndef PROYECTJ_JUGADORDB_H
#define PROYECTJ_JUGADORDB_H

#include <sqlite3.h>
#include <string>
#include "Database.h"
#include "../CCODE/Fan.h"
#include <vector>

struct StatsJugador {
    long long fechaCreacion = 0;
    int fans = 0;
    int tradesRealizados = 0;
    int logrosDesbloqueados = 0;
    int rankingGlobal = 0; // Posición en leaderboard (por fans/cartas)
    int nivel = 0;
    std::string etiquetaFama = "Desconocido";
};

class JugadorDB {
private:
    Database& database;

public:
    explicit JugadorDB(Database& db);

    void crearTabla();
    bool existeJugador(const std::string& discordId);
    bool crearJugador(const std::string& discordId, const std::string& nombre);

    // --- MONEDAS Y RUBÍES ---
    int obtenerDinero(const std::string& discordId);
    bool añadirDinero(const std::string& discordId, int cantidad);
    bool restarDinero(const std::string& discordId, int cantidad);

    int obtenerRubies(const std::string& discordId);
    bool añadirRubies(const std::string& discordId, int cantidad);
    bool restarRubies(const std::string& discordId, int cantidad);

    // --- ESTADÍSTICAS Y TIEMPO (v0.0.5) ---
    long long obtenerFechaCreacion(const std::string& discordId);
    StatsJugador obtenerStatsJugador(const std::string& discordId);

    int obtenerFans(const std::string& discordId);
    bool añadirFans(const std::string& discordId, int cantidad);
    int obtenerNivel(const std::string& discordId);
    Fan obtenerObjetoFan(const std::string& discordId);
    ResultadoGananciaFans ganarFans(const std::string& discordId, int cantidad);

    int obtenerTradesRealizados(const std::string& discordId);
    bool incrementarTrades(const std::string& discordId, int cantidad = 1);

    int obtenerLogrosDesbloqueados(const std::string& discordId);
    bool actualizarLogrosDesbloqueados(const std::string& discordId, int total);

    // --- COOLDOWNS Y CLAIMS ATÓMICOS ---
    long long obtenerUltimoDaily(const std::string& discordId);
    long long obtenerCooldownDaily(const std::string& discordId);
    bool intentarReclamarDaily(const std::string& discordId);

    long long obtenerUltimoDrop(const std::string& discordId);
    bool actualizarUltimoDrop(const std::string& discordId);

    long long obtenerUltimoPack(const std::string& discordId);
    long long obtenerCooldownPack(const std::string& discordId);
    bool actualizarUltimoPack(const std::string& discordId);
    bool intentarReclamarPack(const std::string& discordId);

    long long obtenerUltimoTrain(const std::string& discordId);
    bool actualizarUltimoTrain(const std::string& discordId);

    long long obtenerUltimoPerformance(const std::string& discordId);
    bool actualizarUltimoPerformance(const std::string& discordId);

    long long obtenerUltimoComeback(const std::string& discordId);
    bool actualizarUltimoComeback(const std::string& discordId);

    // --- BOXES Y CHEST ---
    int obtenerMiniBoxes(const std::string& discordId);
    int obtenerSpecialBoxes(const std::string& discordId);
    int obtenerEmpoweredBoxes(const std::string& discordId);

    bool modificarMiniBoxes(const std::string& discordId, int cantidad);
    bool modificarSpecialBoxes(const std::string& discordId, int cantidad);
    bool modificarEmpoweredBoxes(const std::string& discordId, int cantidad);

    int obtenerChest(const std::string& discordId);
    bool modificarChest(const std::string& discordId, int cantidad);

    // --- TRIVIA DROP ---
    long long obtenerUltimoTriviaDrop(const std::string& discordId);
    bool actualizarUltimoTriviaDrop(const std::string& discordId);
    long long obtenerCooldownTriviaDrop(const std::string& discordId);
    bool intentarReclamarTriviaDrop(const std::string& discordId);

    void crearTablaRecompensasNivel();
    bool haReclamadoNivel(const std::string& discordId, int nivel);
    bool marcarNivelReclamado(const std::string& discordId, int nivel);
    std::vector<int> obtenerNivelesReclamados(const std::string& discordId);
};

#endif // PROYECTJ_JUGADORDB_H