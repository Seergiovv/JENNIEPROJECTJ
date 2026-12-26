#pragma once

#include <vector>
#include <string>
#include <iostream>
#include <cstdio>
#include <future>
#include "../CCODE/Carta.h"

#ifdef _WIN32
#define POPEN _popen
#define PCLOSE _pclose
#else
#define POPEN popen
#define PCLOSE pclose
#endif

class DownloadUtils {
private:
    static std::string escaparUrlWindows(const std::string& url) {
        std::string resultado;
        for (char c : url) {
            if (c == '&') resultado += "^&";
            else resultado += c;
        }
        return resultado;
    }

public:
    static std::vector<unsigned char> descargarImagenDesdeURL(const std::string& url) {
        std::vector<unsigned char> bytes;
        if (url.empty()) return bytes;

        std::string urlEscapada = escaparUrlWindows(url);
        std::string comando = "curl -sL --compressed \"" + urlEscapada + "\"";

        // Usamos "rb" (modo binario) para evitar que Windows corrompa los bytes
        FILE* pipe = POPEN(comando.c_str(), "rb");
        if (!pipe) {
            std::cerr << "[ERROR HTTP] No se pudo abrir cURL para: " << url << std::endl;
            return bytes;
        }

        char buffer[4096];
        while (size_t bytesRead = fread(buffer, 1, sizeof(buffer), pipe)) {
            bytes.insert(bytes.end(), buffer, buffer + bytesRead);
        }
        PCLOSE(pipe);

        return bytes;
    }

    // 🚀 MULTITHREADING PURO (Sin caché)
    static std::vector<std::vector<unsigned char>> descargarMultiplesImagenesAsync(const std::vector<Carta>& cartas) {
        std::vector<std::future<std::vector<unsigned char>>> futuros;

        for (const auto& carta : cartas) {
            std::string url = carta.getImagen();
            if (url.rfind("http://", 0) == 0 || url.rfind("https://", 0) == 0) {
                futuros.push_back(std::async(std::launch::async, [url]() {
                    return descargarImagenDesdeURL(url);
                }));
            } else {
                futuros.push_back(std::async(std::launch::deferred, []() {
                    return std::vector<unsigned char>();
                }));
            }
        }

        std::vector<std::vector<unsigned char>> buffers;
        for (size_t i = 0; i < futuros.size(); ++i) {
            std::vector<unsigned char> imgBytes = futuros[i].get();
            if (!imgBytes.empty()) {
                buffers.push_back(std::move(imgBytes));
            } else {
                std::cerr << "[WARNING ASYNC] Carta en índice " << i << " no descargó bytes válidos.\n";
            }
        }

        return buffers;
    }
};