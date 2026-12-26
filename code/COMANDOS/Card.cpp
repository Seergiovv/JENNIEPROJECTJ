#include "Card.h"
#include "../CCODE/Carta.h"
#include "../embeds/UIHelpers.h"
#include "../DATABASE(CODE)/Database.h"
#include "../DATABASE(CODE)/CatalogoDB.h"

#include <sqlite3.h>
#include <string>

namespace {

    bool consultarCollector(
        Database& database,
        const std::string& codigo,
        std::string& collector
    ) {
        sqlite3* db = database.getDB();
        if (db == nullptr) return false;

        const char* sql = "SELECT usuario_id FROM inventario WHERE codigo = ? LIMIT 1;";
        sqlite3_stmt* stmt = nullptr;

        if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) return false;

        if (sqlite3_bind_text(stmt, 1, codigo.c_str(), -1, SQLITE_TRANSIENT) != SQLITE_OK) {
            sqlite3_finalize(stmt);
            return false;
        }

        const int resultado = sqlite3_step(stmt);

        if (resultado == SQLITE_ROW) {
            const unsigned char* usuario = sqlite3_column_text(stmt, 0);
            if (usuario != nullptr) {
                collector = "<@" + std::string(reinterpret_cast<const char*>(usuario)) + ">";
            } else {
                collector = "No disponible";
            }
        } else if (resultado == SQLITE_DONE) {
            collector = "Unclaimed";
        } else {
            sqlite3_finalize(stmt);
            return false;
        }

        sqlite3_finalize(stmt);
        return true;
    }

    dpp::message crearMensajeCarta(
        const Carta& carta,
        const std::string& collector
    ) {
        dpp::component contenedor = UIHelpers::crearContenedorBase();

        const std::string nombreArtista = carta.getArtista().empty() ? "Unknown" : carta.getArtista();
        const std::string codigo = carta.getCodigo();

        contenedor.add_component_v2(
            UIHelpers::crearTexto("<:DROP:1568627772203728967> ***" + nombreArtista + "*** · `" + codigo + "`")
        );
        contenedor.add_component_v2(UIHelpers::crearSeparador(true));

        std::string informacion = "";
        if (!carta.getIsSecret() && !carta.getIndiceFormateado().empty()) {
            informacion += "> ✦ _Índice de carta:_ `" + carta.getIndiceFormateado() + "`\n";
        }
        informacion += "> ✦ _Categoría:_ `" + carta.getCategory() + "`\n";

        if (!carta.getEntidadPrincipal().empty() && carta.getEntidadPrincipal() != "NULL") {
            informacion += "> ✦ _" + carta.getEtiquetaEntidad() + ":_ `" + carta.getEntidadPrincipal() + "`\n";
        }

        informacion += "> ✦ _" + carta.getEtiquetaArtista() + ":_ `" + nombreArtista + "`\n";
        informacion += "> ✦ _Era:_ `" + carta.getEra() + "`";

        contenedor.add_component_v2(UIHelpers::crearTexto(informacion));

        const std::string imagen = carta.getImagen();
        if (!imagen.empty()) {
            dpp::component galeria;
            galeria.set_type(dpp::cot_media_gallery)
                   .add_media_gallery_item(
                       dpp::component()
                           .set_type(dpp::cot_thumbnail)
                           .set_description("Carta " + codigo)
                           .set_thumbnail(imagen)
                   );
            contenedor.add_component_v2(galeria);
        }

        contenedor.add_component_v2(UIHelpers::crearSeparador());

        contenedor.add_component_v2(
            UIHelpers::crearTexto(
                "✦ _Collector:_ " + collector + "\n\n"
                "-# Duplicadas: próximamente"
            )
        );

        dpp::message mensaje;
        mensaje.set_flags(dpp::m_using_components_v2)
               .add_component_v2(contenedor);

        return mensaje;
    }

} // namespace

void Card::execute(
    const dpp::slashcommand_t& event,
    dpp::cluster& bot,
    CatalogoDB& catalogo,
    Database& database
) {
    event.thinking();

    const std::string codigo = std::get<std::string>(event.get_parameter("codigo"));

    Carta carta;
    if (!catalogo.obtenerCarta(codigo, carta)) {
        event.edit_response(
            UIHelpers::crearMensajeError(
                "CARD NOT FOUND",
                "No se ha encontrado ninguna carta con el código `" + codigo + "` en el catálogo de JENNIE."
            )
        );
        return;
    }

    std::string collector;
    if (!consultarCollector(database, carta.getCodigo(), collector)) {
        event.edit_response(
            UIHelpers::crearMensajeError(
                "DATABASE ERROR",
                "No se ha podido consultar la información de propiedad de la carta."
            )
        );
        return;
    }

    event.edit_response(crearMensajeCarta(carta, collector));
}