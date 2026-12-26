#ifndef PROYECTJ_UIHELPERS_H
#define PROYECTJ_UIHELPERS_H

#include <dpp/dpp.h>
#include <string>

namespace UIHelpers {

    constexpr uint32_t COLOR_PROJECTJ = 0xBF0F2F;

    // Elementos base de Componentes V2
    dpp::component crearTexto(const std::string& contenido);
    dpp::component crearSeparador(bool grande = false);
    
    // Contenedor estandarizado para mantener la identidad visual del bot
    dpp::component crearContenedorBase();

    // Generadores universales de mensajes de respuesta
    dpp::message crearMensajeError(const std::string& titulo, const std::string& mensaje);
    dpp::message crearMensajeExito(const std::string& titulo, const std::string& mensaje);
  
// Sanitiza y limpia URLs para evitar bloqueos de formato en Discord/Cloudflare
    inline std::string sanitizarUrlImagen(std::string url) {
        if (url.empty()) return "";
        
        // Si contiene parámetros de Discord CDN (?ex=...), recorta los query params
        size_t posQuery = url.find('?');
        if (posQuery != std::string::npos) {
            url = url.substr(0, posQuery);
        }

        // Verificar que empiece por http:// o https://
        if (url.rfind("http://", 0) != 0 && url.rfind("https://", 0) != 0) {
            return "";
        }
        
        return url;
    }
}

#endif // PROYECTJ_UIHELPERS_H