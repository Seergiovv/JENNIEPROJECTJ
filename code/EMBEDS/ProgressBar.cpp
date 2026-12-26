#include "ProgressBar.h"

#include <algorithm>
#include <cmath>

namespace {

    constexpr const char* GITHUB_RAW_BASE =
        "https://raw.githubusercontent.com/Seergiovv/JENNIESGALERY/main/PROGRESSBAR/";

    constexpr const char* FAMEBAR_FOLDER = "FAMEBAR/";
    constexpr const char* COLLECTIONBAR_FOLDER = "COLLECTIONBAR/";

    int calcularPorcentaje(int actual, int necesario) {
        if (necesario <= 0 || actual >= necesario) {
            return 100;
        }
        if (actual <= 0) {
            return 0;
        }

        const double ratio = static_cast<double>(actual) / static_cast<double>(necesario);
        return std::clamp(static_cast<int>(std::floor(ratio * 100.0)), 0, 100);
    }

    std::string obtenerSufijoTramo(int actual, int necesario) {
        const int pct = calcularPorcentaje(actual, necesario);

        if (pct <= 0)        return "0.png";
        if (pct <= 15)       return "1_15.png";
        if (pct <= 25)       return "16_25.png";
        if (pct <= 49)       return "26_49.png";
        if (pct == 50)       return "50.png";
        if (pct <= 65)       return "51-65.png";
        if (pct <= 75)       return "66-75.png";
        if (pct <= 85)       return "75_85.png";
        if (pct <= 99)       return "85_99.png";
        return "100.png";
    }

    dpp::component crearGaleriaDesdeUrl(const std::string& url) {
        dpp::component galeria;
        galeria.set_type(dpp::cot_media_gallery);
        galeria.add_media_gallery_item(
            dpp::component()
                .set_type(dpp::cot_thumbnail)
                .set_thumbnail(url)
        );
        return galeria;
    }

} // namespace

std::string ProgressBar::obtenerNombreArchivoFame(int actual, int necesario) {
    return "FAMEBAR" + obtenerSufijoTramo(actual, necesario);
}

std::string ProgressBar::obtenerUrlFame(int actual, int necesario) {
    return std::string(GITHUB_RAW_BASE) + FAMEBAR_FOLDER + obtenerNombreArchivoFame(actual, necesario);
}

dpp::component ProgressBar::crearGaleriaFame(int actual, int necesario) {
    return crearGaleriaDesdeUrl(obtenerUrlFame(actual, necesario));
}

std::string ProgressBar::obtenerNombreArchivoCollection(int actual, int necesario) {
    return "COLLECTIONBAR" + obtenerSufijoTramo(actual, necesario);
}

std::string ProgressBar::obtenerUrlCollection(int actual, int necesario) {
    return std::string(GITHUB_RAW_BASE) + COLLECTIONBAR_FOLDER + obtenerNombreArchivoCollection(actual, necesario);
}

dpp::component ProgressBar::crearGaleriaCollection(int actual, int necesario) {
    return crearGaleriaDesdeUrl(obtenerUrlCollection(actual, necesario));
}