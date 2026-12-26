#include "Profile.h"
#include "../embeds/UIHelpers.h"
#include "../embeds/ProgressBar.h"
#include "../RENDERING/DownloadUtils.h"
#include "../RENDERING/ImageUtils.h"
#include "../DATABASE(CODE)/LogrosDB.h"
#include "../CCODE/Fan.h"

#include <algorithm>
#include <cmath>
#include <sstream>
#include <string>
#include <vector>

namespace {

    // Extrae el primer emoji personalizado (<:nombre:id> o <a:nombre:id>) si el nombre del logro lo incluye
    std::string extraerEmojiLogro(const std::string& nombreLogro) {
        size_t inicio = nombreLogro.find('<');
        if (inicio == std::string::npos) return "";
        size_t fin = nombreLogro.find('>', inicio);
        if (fin == std::string::npos) return "";
        return nombreLogro.substr(inicio, fin - inicio + 1);
    }

    dpp::component crearGaleriaLocal(const std::string& attachmentUrl) {
        dpp::component galeria;
        galeria.set_type(dpp::cot_media_gallery);
        galeria.add_media_gallery_item(
            dpp::component()
                .set_type(dpp::cot_thumbnail)
                .set_thumbnail(attachmentUrl)
        );
        return galeria;
    }

    dpp::message crearPanelPerfil(
        const std::string& username,
        long long fechaRegistro,
        const Fan& fan,
        int dinero,
        int rubies,
        int cantidadCartas,
        int miniBoxes,
        int specialBoxes,
        int empoweredBoxes,
        int logrosDesbloqueados,
        int logrosTotales,
        const std::vector<std::string>& iconosLogros,
        const std::vector<Carta>& cartasDisplay,
        const std::vector<unsigned char>& pngCollageDisplay,
        const std::vector<unsigned char>& pngSpecialFoto
    ) {
        dpp::message mensaje;
        mensaje.set_flags(dpp::m_using_components_v2);

        dpp::component contenedor = UIHelpers::crearContenedorBase();

        // Título principal
        contenedor.add_component_v2(
            UIHelpers::crearTexto("<:USER:1574841827398258818> ***PERFIL DE " + username + "***")
        );
        contenedor.add_component_v2(UIHelpers::crearSeparador(true));

        // 1. Registro + Etiqueta de Fama
        std::string textoRegistro = (fechaRegistro > 0)
            ? "**Miembro desde:** <t:" + std::to_string(fechaRegistro) + ":D> (<t:" + std::to_string(fechaRegistro) + ":R>)"
            : "**Miembro desde:** Desconocido";
        textoRegistro += "\n**Estatus:** **" + fan.getEtiquetaFama() + "** · Nivel `" + std::to_string(fan.getNivel()) + "`";
        contenedor.add_component_v2(UIHelpers::crearTexto(textoRegistro));
        contenedor.add_component_v2(UIHelpers::crearSeparador());

        // 2. Fans y Progresión de Nivel + Barra celeste
        const int fansActuales = fan.fansDentroDeNivel();
        const int fansNecesarios = fan.fansRequeridosTramoActual();
        const int porcentaje = (fansNecesarios <= 0)
            ? 100
            : std::clamp(
                static_cast<int>(std::floor((static_cast<double>(fansActuales) / fansNecesarios) * 100.0)),
                0,
                100
            );

        std::string textoFans =
            "> ⭐ **FAMA**\n"
            "> **Fans totales:** `" + std::to_string(fan.getFans()) + "`\n" +
            "> **Progreso " + std::to_string(fan.getNivel() + 1) + ":** `" +
            std::to_string(fansActuales) + "/" + std::to_string(fansNecesarios) + "\n" +
            "> -# Fame bar: " + std::to_string(porcentaje) + "%";
        contenedor.add_component_v2(UIHelpers::crearTexto(textoFans));
        contenedor.add_component_v2(ProgressBar::crearGaleriaFame(fansActuales, fansNecesarios));
        contenedor.add_component_v2(UIHelpers::crearSeparador());

        // 2. Logros + Vitrina de iconos
        std::string textoLogros =
            "> **LOGROS** <:TROPHIE:1574794614387515392> \n"
            "> Desbloqueados: `" + std::to_string(logrosDesbloqueados) + "/" + std::to_string(logrosTotales) + "`";
        if (!iconosLogros.empty()) {
            textoLogros += "\n> ";
            for (size_t i = 0; i < iconosLogros.size(); ++i) {
                if (i > 0) textoLogros += " ";
                textoLogros += iconosLogros[i];
            }
        }
        contenedor.add_component_v2(UIHelpers::crearTexto(textoLogros));

        // 6. Abajo de todo: Cartas Favoritas (/display) + Special Photo grupal
        if (!cartasDisplay.empty()) {
            contenedor.add_component_v2(UIHelpers::crearSeparador());
            std::ostringstream listaFavs;
            listaFavs << "> ***SHOWCASE***\n";
            for (size_t i = 0; i < cartasDisplay.size(); ++i) {
                const auto& c = cartasDisplay[i];
                if (i > 0) listaFavs << "\n";
                listaFavs << "> **" << c.getArtista() << "** · _" << c.getEntidadPrincipal()
                          << "_ · `" << c.getEra() << "` " << "`#" << c.getIndiceFormateado() << "`"
                          << " · `" << c.getCodigo() << "`";
            }
            contenedor.add_component_v2(UIHelpers::crearTexto(listaFavs.str()));
        }

        if (!pngCollageDisplay.empty()) {
            std::string contenidoPng(pngCollageDisplay.begin(), pngCollageDisplay.end());
            mensaje.add_file("profile_display.png", contenidoPng);
            contenedor.add_component_v2(crearGaleriaLocal("attachment://profile_display.png"));
        }

        if (!pngSpecialFoto.empty()) {
            contenedor.add_component_v2(UIHelpers::crearSeparador());
            contenedor.add_component_v2(UIHelpers::crearTexto("> ***GROUPAL CARD***"));
            std::string contenidoSpecial(pngSpecialFoto.begin(), pngSpecialFoto.end());
            mensaje.add_file("profile_special.png", contenidoSpecial);
            contenedor.add_component_v2(crearGaleriaLocal("attachment://profile_special.png"));
        }

        contenedor.add_component_v2(UIHelpers::crearSeparador());
        contenedor.add_component_v2(
            UIHelpers::crearTexto("-# Usa `/display` para personalizar tus cartas favoritas y Special Photo")
        );

        mensaje.add_component_v2(contenedor);
        return mensaje;
    }

} // namespace

void Profile::execute(
    const dpp::slashcommand_t& event,
    Database& database,
    JugadorDB& jugadores,
    InventarioDB& inventario,
    DisplayDB& displayDB
) {
    event.thinking();

    const std::string discordId = std::to_string(event.command.usr.id);
    const std::string username = event.command.usr.username;

    if (!jugadores.existeJugador(discordId)) {
        event.edit_response(
            UIHelpers::crearMensajeError(
                "PROFILE",
                "❌ Aún no tienes una cuenta registrada. Usa `/start` para empezar a jugar."
            )
        );
        return;
    }

    const long long fechaRegistro = jugadores.obtenerFechaCreacion(discordId);
    const Fan fan = jugadores.obtenerObjetoFan(discordId);
    const int dinero = jugadores.obtenerDinero(discordId);
    const int rubies = jugadores.obtenerRubies(discordId);
    const int cantidadCartas = inventario.obtenerCantidadCartas(discordId);

    const int miniBoxes = jugadores.obtenerMiniBoxes(discordId);
    const int specialBoxes = jugadores.obtenerSpecialBoxes(discordId);
    const int empoweredBoxes = jugadores.obtenerEmpoweredBoxes(discordId);

    // Consultar logros reales en LogrosDB
    LogrosDB logrosDB(database);
    const std::vector<InfoLogro> todosLosLogros = logrosDB.obtenerTodosLosLogros();
    const int logrosTotales = static_cast<int>(todosLosLogros.size());
    const int logrosDesbloqueados = logrosDB.obtenerCantidadLogrosReclamados(discordId);

    std::vector<std::string> iconosLogros;
    for (const auto& logro : todosLosLogros) {
        if (logrosDB.estaReclamado(discordId, logro.id)) {
            std::string emoji = extraerEmojiLogro(logro.nombre);
            if (!emoji.empty()) {
                iconosLogros.push_back(emoji);
            }
        }
    }

    const DisplayUsuario dispRaw = displayDB.obtenerDisplay(discordId);
    const std::vector<Carta> cartasDisplay = displayDB.obtenerCartasDisplay(discordId);

    // Renderizar collage de cartas favoritas (1, 2 o 3 en fila)
    std::vector<unsigned char> pngCollageDisplay;
    if (!cartasDisplay.empty()) {
        auto buffers = DownloadUtils::descargarMultiplesImagenesAsync(cartasDisplay);
        if (!buffers.empty()) {
            pngCollageDisplay = ImageUtils::generarColageCartas(buffers, static_cast<int>(buffers.size()));
        }
    }

    // Descargar la Special Photo grupal si está equipada
    std::vector<unsigned char> pngSpecialFoto;
    if (!dispRaw.specialFotoUrl.empty()) {
        pngSpecialFoto = DownloadUtils::descargarImagenDesdeURL(dispRaw.specialFotoUrl);
    }

    event.edit_response(
        crearPanelPerfil(
            username,
            fechaRegistro,
            fan,
            dinero,
            rubies,
            cantidadCartas,
            miniBoxes,
            specialBoxes,
            empoweredBoxes,
            logrosDesbloqueados,
            logrosTotales,
            iconosLogros,
            cartasDisplay,
            pngCollageDisplay,
            pngSpecialFoto
        )
    );
}