// Created by sergi on 03/10/2026.
// Refactored for v0.0.4

#ifndef PROYECTJ_DATABASE_H
#define PROYECTJ_DATABASE_H

#include "../SQL/sqlite3.h"
#include <fstream>
#include <string>

void cargarDotenv();

class Database {
private:
    sqlite3* db = nullptr;

public:
    bool abrirDatabase();
    void cerrarDatabase();
    bool inicializarEsquema(); // Crea de cero la estructura v0.0.4 limpia
    void comprobarDatos();
    void actualizarBaseDatos();
    bool SQLEjecution(const char* sql);
    void SQLSelect(const char* sql);
    sqlite3* getDB();
};

#endif //PROYECTJ_DATABASE_H