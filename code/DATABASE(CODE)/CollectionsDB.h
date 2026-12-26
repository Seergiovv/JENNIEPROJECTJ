#ifndef PROYECTJ_COLLECTIONSDB_H
#define PROYECTJ_COLLECTIONSDB_H

#include "Database.h"
#include <string>
#include <vector>

struct IdolProgreso {
    std::string nombre;
    bool obtenido = false;
};

struct EraProgreso {
    int collectionId = 0;
    std::string tipo;
    std::string grupo;
    std::string era;
    std::string specialImage;
    std::vector<IdolProgreso> idols;

    int totalIdols() const { return static_cast<int>(idols.size()); }
    int conseguidos() const {
        int c = 0;
        for (const auto& i : idols) {
            if (i.obtenido) ++c;
        }
        return c;
    }
    bool completada() const {
        return !idols.empty() && conseguidos() >= totalIdols();
    }
};

struct ResumenColeccionesUsuario {
    int totalEras = 0;
    int erasCompletadas = 0;
    int totalIdols = 0;
    int idolsConseguidos = 0;
};

class CollectionsDB {
private:
    Database& database;

public:
    explicit CollectionsDB(Database& db);

    bool crearTablas();
    bool verificarCatalogo();

    // Lista de entidades (grupos, solistas o eventos)
    std::vector<std::string> obtenerEntidadesPorTipo(const std::string& tipo);

    // Todas las eras de una entidad con el progreso real del usuario resuelto en SQL
    std::vector<EraProgreso> obtenerProgresoEntidad(
        const std::string& usuarioId,
        const std::string& entidad
    );

    // Todas las eras completadas al 100% por el usuario
    std::vector<EraProgreso> obtenerErasCompletadas(const std::string& usuarioId);

    // Resumen global para la portada de /collections
    ResumenColeccionesUsuario obtenerResumenUsuario(const std::string& usuarioId);
};

#endif // PROYECTJ_COLLECTIONSDB_H