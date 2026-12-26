#include "Display.h"
#include "../embeds/UIHelpers.h"
#include "../RENDERING/DownloadUtils.h"
#include "../RENDERING/ImageUtils.h"

#include <algorithm>
#include <sstream>
#include <string>
#include <vector>

namespace {

    std::vector<std::string> dividirCustomId(const std::string& customId) {
        std::vector<std::string> partes;
        std::stringstream ss(customId);
        std::string item;
        while (std::getline(ss, item, ':')) {
            partes.push_back(item);
        }
        return partes;
    }

    dpp::message construirMensajeDisplay(
        const std::string& discordId,
        DisplayDB& displayDB,
        CollectionsDB& collectionsDB,
        const std::vector<std::string>& logs = {}
    ) {
        DisplayUsuario disp = displayDB.obtenerDisplay(discordId);
        std::vector<Carta> cartasActivas = displayDB.obtenerCartasDisplay(discordId);
        std::vector<EraProgreso> completadas = collectionsDB.obtenerErasCompletadas(discordId);

        // Validar que el jugador siga teniendo completada la colección de su Special Photo equipada
        const EraProgreso* specialEquipada = nullptr;
        if (!disp.specialFotoUrl.empty()) {
            for (const auto& era : completadas) {
                if (UIHelpers::sanitizarUrlImagen(era.specialImage) == disp.specialFotoUrl) {
                    specialEquipada = &era;
                    break;
                }
            }
            if (!specialEquipada) {
                displayDB.limpiarSlot(discordId, 4);
                disp.specialFotoUrl.clear();
            }
        }

        // Generar collage PNG en RAM con las cartas equipadas
        std::vector<unsigned char> pngCollage;
        if (!cartasActivas.empty()) {
            auto buffers = DownloadUtils::descargarMultiplesImagenesAsync(cartasActivas);
            if (!buffers.empty()) {
                pngCollage = ImageUtils::generarColageCartas(buffers, static_cast<int>(buffers.size()));
            }
        }

        auto describirSlot = [&](int numSlot, const std::string& codigoSlot) -> std::string {
            if (codigoSlot.empty()) {
                return "**Slot " + std::to_string(numSlot) + ":** *Vacío*";
            }
            for (const auto& c : cartasActivas) {
                if (c.getCodigo() == codigoSlot) {
                    return "**Slot " + std::to_string(numSlot) + ":** `" + c.getCodigo() + "` · **" +
                           c.getArtista() + "** (*" + c.getEntidadPrincipal() + " · " + c.getEra() + "*) " +
                           c.getIndiceFormateado();
                }
            }
            return "**Slot " + std::to_string(numSlot) + ":** *Vacío*";
        };

        dpp::embed embed;
        embed.set_color(UIHelpers::COLOR_PROJECTJ)
             .set_title("ACTUAL SHOWCASE (/DISPLAY)")
                .set_description("Elige hasta **3 de tus cartas favoritas** y **1 GROUPAL Photo** (de tus colecciones COMPLETADAS) para lucirlas en tu `/profile`.");

        if (!logs.empty()) {
            std::ostringstream resTxt;
            for (size_t i = 0; i < logs.size(); ++i) {
                if (i > 0) resTxt << "\n";
                resTxt << logs[i];
            }
            embed.add_field("📋 Cambios realizados", resTxt.str(), false);
        }

        std::string estadoSlots =
            describirSlot(1, disp.slot1) + "\n" +
            describirSlot(2, disp.slot2) + "\n" +
            describirSlot(3, disp.slot3);

        embed.add_field("🃏 Cartas Equipadas", estadoSlots, false);

        std::string textoSpecial = specialEquipada
            ? "🏆 **" + specialEquipada->grupo + " — " + specialEquipada->era + "**"
            : "*Ninguna equipada*";
        embed.add_field("🖼️ Special Photo Equipada", textoSpecial, false);

        embed.set_footer(dpp::embed_footer().set_text("Usa /display carta1:CODIGO para equipar · /profile para ver tu perfil"));

        dpp::message msg;
        if (!pngCollage.empty()) {
            std::string contenidoPng(pngCollage.begin(), pngCollage.end());
            msg.add_file("display_collage.png", contenidoPng);
            embed.set_image("attachment://display_collage.png");
        } else if (!disp.specialFotoUrl.empty()) {
            embed.set_image(disp.specialFotoUrl);
        }

        if (!disp.specialFotoUrl.empty() && !pngCollage.empty()) {
            embed.set_thumbnail(disp.specialFotoUrl);
        }

        msg.add_embed(embed);

        // Desplegable con las Special Photos de colecciones completadas al 100%
        std::vector<EraProgreso> conImagen;
        for (const auto& era : completadas) {
            if (!UIHelpers::sanitizarUrlImagen(era.specialImage).empty()) {
                conImagen.push_back(era);
            }
        }

        if (!conImagen.empty()) {
            dpp::component menu;
            menu.set_type(dpp::cot_selectmenu)
                .set_id("disp:special:" + discordId)
                .set_placeholder("🖼️ Equipar Special Photo desbloqueada...")
                .set_min_values(1)
                .set_max_values(1);

            menu.add_select_option(
                dpp::select_option("❌ Quitar Special Photo", "none", "Dejar el espacio de Special Photo vacío")
                    .set_default(disp.specialFotoUrl.empty())
            );

            std::size_t maxItems = std::min<std::size_t>(conImagen.size(), 24);
            for (std::size_t i = 0; i < maxItems; ++i) {
                std::string etiqueta = conImagen[i].grupo + " — " + conImagen[i].era;
                std::string urlLimpia = UIHelpers::sanitizarUrlImagen(conImagen[i].specialImage);
                menu.add_select_option(
                    dpp::select_option(etiqueta, std::to_string(conImagen[i].collectionId), "Equipar Special Photo en tu perfil")
                        .set_default(!disp.specialFotoUrl.empty() && urlLimpia == disp.specialFotoUrl)
                );
            }

            dpp::component fila;
            fila.set_type(dpp::cot_action_row)
                .add_component(menu);
            msg.add_component(fila);
        }

        return msg;
    }

} // namespace

dpp::slashcommand Display::registrarComando(dpp::snowflake botId) {
    dpp::slashcommand cmd("display", "Configura tus hasta 3 cartas favoritas y tu Special Photo en /profile", botId);

    cmd.add_option(dpp::command_option(dpp::co_string, "carta1", "Código de tu 1ª carta favorita", false));
    cmd.add_option(dpp::command_option(dpp::co_string, "carta2", "Código de tu 2ª carta favorita", false));
    cmd.add_option(dpp::command_option(dpp::co_string, "carta3", "Código de tu 3ª carta favorita", false));

    cmd.add_option(
        dpp::command_option(dpp::co_integer, "limpiar", "Quitar carta de un slot específico, Special Photo o vaciar todo", false)
            .add_choice(dpp::command_option_choice("Slot 1", 1))
            .add_choice(dpp::command_option_choice("Slot 2", 2))
            .add_choice(dpp::command_option_choice("Slot 3", 3))
            .add_choice(dpp::command_option_choice("Special Photo", 4))
            .add_choice(dpp::command_option_choice("Todo el display", 0))
    );

    return cmd;
}

void Display::execute(
    const dpp::slashcommand_t& event,
    JugadorDB& jugadores,
    DisplayDB& displayDB,
    CollectionsDB& collectionsDB
) {
    event.thinking();

    const std::string discordId = std::to_string(event.command.usr.id);

    if (!jugadores.existeJugador(discordId)) {
        event.edit_response(
            UIHelpers::crearMensajeError(
                "DISPLAY",
                "❌ Aún no tienes una cuenta registrada. Usa **/start** para empezar a jugar."
            )
        );
        return;
    }

    auto pLimpiar = event.get_parameter("limpiar");
    auto pCarta1  = event.get_parameter("carta1");
    auto pCarta2  = event.get_parameter("carta2");
    auto pCarta3  = event.get_parameter("carta3");

    std::vector<std::string> logs;

    if (std::holds_alternative<int64_t>(pLimpiar)) {
        int slotLimpiar = static_cast<int>(std::get<int64_t>(pLimpiar));
        displayDB.limpiarSlot(discordId, slotLimpiar);
        if (slotLimpiar == 0) {
            logs.push_back("🧹 Has vaciado todos los slots y la Special Photo de tu vitrina.");
        } else if (slotLimpiar == 4) {
            logs.push_back("🧹 Has quitado tu **Special Photo**.");
        } else {
            logs.push_back("🧹 Has limpiado el **Slot " + std::to_string(slotLimpiar) + "**.");
        }
    }

    auto procesarSlot = [&](int slot, const dpp::command_value& param) {
        if (!std::holds_alternative<std::string>(param)) return;
        std::string codigo = std::get<std::string>(param);
        if (codigo.empty()) return;

        if (displayDB.establecerCartaSlot(discordId, slot, codigo)) {
            logs.push_back("✅ **Slot " + std::to_string(slot) + ":** Carta `" + codigo + "` equipada.");
        } else {
            logs.push_back("❌ **Slot " + std::to_string(slot) + ":** No tienes ninguna carta con código `" + codigo + "` en tu inventario.");
        }
    };

    procesarSlot(1, pCarta1);
    procesarSlot(2, pCarta2);
    procesarSlot(3, pCarta3);

    event.edit_response(construirMensajeDisplay(discordId, displayDB, collectionsDB, logs));
}

bool Display::handleSelectMenu(
    const dpp::select_click_t& event,
    DisplayDB& displayDB,
    CollectionsDB& collectionsDB
) {
    if (event.custom_id.rfind("disp:special:", 0) != 0) return false;

    const auto partes = dividirCustomId(event.custom_id);
    if (partes.size() < 3) return true;

    const std::string& duenoId = partes[2];
    const dpp::user& clicker   = event.command.get_issuing_user();

    if (clicker.id.str() != duenoId) {
        event.reply(
            dpp::message("❌ Este menú pertenece a otro usuario. Usa `/display` para abrir tu vitrina.")
                .set_flags(dpp::m_ephemeral)
        );
        return true;
    }

    if (event.values.empty()) return true;

    // Deferimos la actualización de inmediato para evitar timeouts al descargar/generar el collage
    event.thinking(true);

    const std::string& seleccion = event.values[0];
    std::vector<std::string> logs;

    if (seleccion == "none") {
        displayDB.limpiarSlot(duenoId, 4);
        logs.push_back("🧹 Has quitado tu **Special Photo**.");
    } else {
        int colId = std::stoi(seleccion);
        auto completadas = collectionsDB.obtenerErasCompletadas(duenoId);
        bool encontrada = false;

        for (const auto& era : completadas) {
            if (era.collectionId == colId) {
                std::string urlLimpia = UIHelpers::sanitizarUrlImagen(era.specialImage);
                if (!urlLimpia.empty()) {
                    displayDB.establecerSpecialFoto(duenoId, urlLimpia);
                    logs.push_back("✅ **Special Photo:** `" + era.grupo + " — " + era.era + "` equipada.");
                    encontrada = true;
                }
                break;
            }
        }

        if (!encontrada) {
            logs.push_back("❌ Ya no tienes esa colección completada al 100%.");
        }
    }

    event.edit_response(construirMensajeDisplay(duenoId, displayDB, collectionsDB, logs));
    return true;
}