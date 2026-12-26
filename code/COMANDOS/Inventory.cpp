#include "Inventory.h"
#include "../CCODE/Carta.h"
#include "../embeds/UIHelpers.h"

#include <dpp/dpp.h>
#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>
#include <sstream>

namespace {

    constexpr std::size_t CARTAS_POR_PAGINA = 8;
    constexpr uint32_t COLOR_INVENTARIO = 0xBF0F2F;

    // Estructura serializable para botones de interacción
    struct EstadoInventario {
        dpp::snowflake usuarioId;
        std::size_t pagina = 0;
        std::string grupo = "";
        std::string persona = "";
        std::string era = "";
        std::string category = "";
    };

    std::string serializarEstado(const std::string& accion, const EstadoInventario& estado) {
        std::stringstream ss;
        ss << "inv_" << accion << "_" << estado.usuarioId << "_" << estado.pagina << "_";
        ss << (estado.grupo.empty() ? "-" : estado.grupo) << "|";
        ss << (estado.persona.empty() ? "-" : estado.persona) << "|";
        ss << (estado.era.empty() ? "-" : estado.era) << "|";
        ss << (estado.category.empty() ? "-" : estado.category);
        return ss.str();
    }

    bool deserializarEstado(const std::string& customId, std::string& accion, EstadoInventario& estado) {
        if (customId.rfind("inv_", 0) != 0) return false;

        std::size_t p1 = customId.find('_', 4);
        if (p1 == std::string::npos) return false;
        accion = customId.substr(4, p1 - 4);

        std::size_t p2 = customId.find('_', p1 + 1);
        if (p2 == std::string::npos) return false;
        estado.usuarioId = dpp::snowflake(customId.substr(p1 + 1, p2 - p1 - 1));

        std::size_t p3 = customId.find('_', p2 + 1);
        if (p3 == std::string::npos) return false;
        estado.pagina = std::stoull(customId.substr(p2 + 1, p3 - p2 - 1));

        std::string filtrosStr = customId.substr(p3 + 1);
        std::stringstream ss(filtrosStr);
        std::string fGrupo, fPersona, fEra, fCategory;

        std::getline(ss, fGrupo, '|');
        std::getline(ss, fPersona, '|');
        std::getline(ss, fEra, '|');
        std::getline(ss, fCategory, '|');

        estado.grupo = (fGrupo == "-") ? "" : fGrupo;
        estado.persona = (fPersona == "-") ? "" : fPersona;
        estado.era = (fEra == "-") ? "" : fEra;
        estado.category = (fCategory == "-") ? "" : fCategory;

        return true;
    }

    // ==========================================
    // CONSTRUIR EL CONTENEDOR DEL INVENTARIO (V2)
    // ==========================================
    dpp::component crearContenedorInventario(
        const std::vector<Carta>& cartas,
        const EstadoInventario& estado,
        std::size_t totalPaginas,
        int totalCartas
    ) {
        dpp::component contenedor;
        contenedor.set_type(dpp::cot_container)
                  .set_accent(COLOR_INVENTARIO);

        // 1. TÍTULO Y PAGINACIÓN ARRIBA
        contenedor.add_component_v2(UIHelpers::crearTexto("INVENTORY OF <@" + std::to_string(estado.usuarioId) + ">"));

        std::size_t paginaMostrada = estado.pagina + 1;
        std::size_t maxPaginas = (totalPaginas == 0) ? 1 : totalPaginas;
        contenedor.add_component_v2(UIHelpers::crearTexto("-# page " + std::to_string(paginaMostrada) + "/" + std::to_string(maxPaginas)));

        // 2. UN ÚNICO SEPARADOR INICIAL
        contenedor.add_component_v2(UIHelpers::crearSeparador(true));

        // Filtros activos opcionales
        std::vector<std::string> filtrosActivos;
        if (!estado.grupo.empty()) filtrosActivos.push_back("Grupo: " + estado.grupo);
        if (!estado.persona.empty()) filtrosActivos.push_back("Persona: " + estado.persona);
        if (!estado.era.empty()) filtrosActivos.push_back("Era: " + estado.era);
        if (!estado.category.empty()) filtrosActivos.push_back("Cat: " + estado.category);

        if (!filtrosActivos.empty()) {
            std::string textFiltros = "-# 🔍 *Filtros:* ";
            for (size_t i = 0; i < filtrosActivos.size(); ++i) {
                textFiltros += "`" + filtrosActivos[i] + "`" + (i + 1 < filtrosActivos.size() ? ", " : "");
            }
            contenedor.add_component_v2(UIHelpers::crearTexto(textFiltros));
        }

        // 3. LISTADO DE CARTAS CON BLOQUE QUOTE (>) Y SIN SEPARADORES INTERMEDIOS
        if (cartas.empty()) {
            contenedor.add_component_v2(
                UIHelpers::crearTexto("_No se encontraron cartas en este inventario._")
            );
        } else {
            for (const auto& carta : cartas) {
                // Limpiar índice (ej: "21/50" -> "21")
                std::string indiceLimpio = carta.getIndice();
                size_t posBarra = indiceLimpio.find('/');
                if (posBarra != std::string::npos) {
                    indiceLimpio = indiceLimpio.substr(0, posBarra);
                }

                // FORMATO CON BLOQUE DE CITA (>) PARA CADA CARTA:
                // > `codigo` *GRUPO - ERA | Nombre*
                // > `#indice`
                std::string lineaCarta = "> `" + carta.getCodigo() + "` *";
                if (carta.getIsGrupo() && !carta.getGrupo().empty() && carta.getGrupo() != "NULL") {
                    lineaCarta += carta.getGrupo() + " - " + carta.getEra();
                } else {
                    lineaCarta += carta.getEra();
                }
                lineaCarta += " | " + carta.getNombrePersona() + "*\n> `#" + indiceLimpio + "`";

                contenedor.add_component_v2(UIHelpers::crearTexto(lineaCarta));
            }
        }

        contenedor.add_component_v2(UIHelpers::crearSeparador(true));

        // 4. BOTONES DE NAVEGACIÓN DE PÁGINA
        dpp::component fila;
        fila.set_type(dpp::cot_action_row);

        EstadoInventario estadoAnt = estado;
        estadoAnt.pagina = (estado.pagina > 0) ? estado.pagina - 1 : 0;

        dpp::component anterior;
        anterior.set_type(dpp::cot_button)
                .set_style(dpp::cos_secondary)
                .set_label("◀ Anterior")
                .set_id(serializarEstado("prev", estadoAnt))
                .set_disabled(estado.pagina == 0);

        EstadoInventario estadoSig = estado;
        estadoSig.pagina = estado.pagina + 1;

        dpp::component siguiente;
        siguiente.set_type(dpp::cot_button)
                 .set_style(dpp::cos_secondary)
                 .set_label("Siguiente ▶")
                 .set_id(serializarEstado("next", estadoSig))
                 .set_disabled(estado.pagina + 1 >= totalPaginas || totalPaginas == 0);

        fila.add_component(anterior);
        fila.add_component(siguiente);

        contenedor.add_component_v2(fila);

        return contenedor;
    }

    dpp::message crearMensajeInventario(
        const std::vector<Carta>& cartas,
        const EstadoInventario& estado,
        int totalCartas
    ) {
        std::size_t totalPaginas = (totalCartas + CARTAS_POR_PAGINA - 1) / CARTAS_POR_PAGINA;
        if (totalPaginas == 0) totalPaginas = 1;

        dpp::message mensaje;
        mensaje.set_flags(dpp::m_using_components_v2)
               .add_component_v2(
                   crearContenedorInventario(cartas, estado, totalPaginas, totalCartas)
               );

        return mensaje;
    }

} // namespace

// ==========================================
// 1. EJECUCIÓN DEL COMANDO SLASH (/inventory)
// ==========================================
void Inventory::execute(
    const dpp::slashcommand_t& event,
    dpp::cluster& /*bot*/,
    InventarioDB& inventario
) {
    event.thinking();

    dpp::snowflake targetUsuarioId = event.command.usr.id;
    if (event.get_parameter("usuario").index() != 0) {
        targetUsuarioId = std::get<dpp::snowflake>(event.get_parameter("usuario"));
    }

    const std::string usuarioIdStr = std::to_string(targetUsuarioId);

    EstadoInventario estado;
    estado.usuarioId = targetUsuarioId;
    estado.pagina = 0;

    if (event.get_parameter("grupo").index() != 0) {
        estado.grupo = std::get<std::string>(event.get_parameter("grupo"));
    }
    if (event.get_parameter("nombre").index() != 0) {
        estado.persona = std::get<std::string>(event.get_parameter("nombre"));
    }
    if (event.get_parameter("era").index() != 0) {
        estado.era = std::get<std::string>(event.get_parameter("era"));
    }
    if (event.get_parameter("categoria").index() != 0) {
        estado.category = std::get<std::string>(event.get_parameter("categoria"));
    }

    FiltrosInventario filtrosSql;
    filtrosSql.grupo = estado.grupo;
    filtrosSql.persona = estado.persona;
    filtrosSql.era = estado.era;
    filtrosSql.category = estado.category;
    filtrosSql.pagina = 1;
    filtrosSql.limitePorPagina = CARTAS_POR_PAGINA;

    const int totalCartas = inventario.obtenerCantidadCartas(usuarioIdStr, filtrosSql);
    const std::vector<Carta> cartas = inventario.obtenerInventarioFiltrado(usuarioIdStr, filtrosSql);

    if (totalCartas == 0 && estado.grupo.empty() && estado.persona.empty() && estado.era.empty() && estado.category.empty()) {
        event.edit_response(
            UIHelpers::crearMensajeError(
                "INVENTORY",
                "Este usuario no tiene ninguna carta en su inventario."
            )
        );
        return;
    }

    event.edit_response(crearMensajeInventario(cartas, estado, totalCartas));
}

// ==========================================
// 2. MANEJO DE CLICS DE BOTONES (Paginación)
// ==========================================
void Inventory::handleButton(
    const dpp::button_click_t& event,
    InventarioDB& inventario
) {
    std::string accion;
    EstadoInventario estado;

    if (!deserializarEstado(event.custom_id, accion, estado)) return;

    const std::string usuarioIdStr = std::to_string(estado.usuarioId);

    FiltrosInventario filtrosSql;
    filtrosSql.grupo = estado.grupo;
    filtrosSql.persona = estado.persona;
    filtrosSql.era = estado.era;
    filtrosSql.category = estado.category;
    filtrosSql.pagina = static_cast<int>(estado.pagina + 1);
    filtrosSql.limitePorPagina = CARTAS_POR_PAGINA;

    const int totalCartas = inventario.obtenerCantidadCartas(usuarioIdStr, filtrosSql);
    const std::vector<Carta> cartas = inventario.obtenerInventarioFiltrado(usuarioIdStr, filtrosSql);

    event.reply(
        dpp::ir_update_message,
        crearMensajeInventario(cartas, estado, totalCartas)
    );
}