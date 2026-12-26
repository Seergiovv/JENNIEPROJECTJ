#ifndef PROYECTJ_CARTA_H
#define PROYECTJ_CARTA_H

#include <string>

enum class CategoriaCarta {
    GROUP,
    SOLOIST
};

class Carta {
private:
    std::string codigo;
    bool isKpop = true;
    CategoriaCarta categoriaEnum = CategoriaCarta::GROUP;
    std::string category = "GROUP";     // "GROUP" o "SOLOIST"
    std::string entidadPrincipal;       // Nombre del Grupo o del Sello Solista
    std::string artista;                // Idol o Artist
    std::string era;
    std::string indice;
    std::string imagen;
    int collection_id = 0;

    bool isUnique = false;
    bool isSecret = false;

public:
    Carta() = default;

    // --- CONVERSIÓN DE CATEGORÍA ---
    static CategoriaCarta stringACategoria(const std::string& cat);
    static std::string categoriaAString(CategoriaCarta cat);

    // --- GETTERS ---
    std::string getCodigo() const { return codigo; }
    bool getIsKpop() const { return isKpop; }
    CategoriaCarta getCategoriaEnum() const { return categoriaEnum; }
    std::string getCategory() const { return category; }
    std::string getEntidadPrincipal() const { return entidadPrincipal; }
    std::string getArtista() const { return artista; }
    std::string getEra() const { return era; }
    std::string getIndice() const { return indice; }
    std::string getImagen() const { return imagen; }
    int getCollectionId() const { return collection_id; }

    bool getIsUnique() const;
    bool getIsSecret() const;

    // --- GETTERS DE COMPATIBILIDAD ---
    bool getIsGrupo() const { return categoriaEnum == CategoriaCarta::GROUP; }
    std::string getGrupo() const { return entidadPrincipal; }
    std::string getNombrePersona() const { return artista; }

    // --- SETTERS ---
    void setCodigo(const std::string& c) { codigo = c; }
    void setIsKpop(bool kpop) { isKpop = kpop; }
    void setCategoria(CategoriaCarta cat);
    void setCategory(const std::string& cat);
    void setEntidadPrincipal(const std::string& entidad) { entidadPrincipal = entidad; }
    void setArtista(const std::string& art) { artista = art; }
    void setEra(const std::string& e) { era = e; }
    void setIndice(const std::string& idx);
    void setImagen(const std::string& img) { imagen = img; }
    void setCollectionId(int id) { collection_id = id; }

    void setIsUnique(bool u) { isUnique = u; }
    void setIsSecret(bool s) { isSecret = s; }

    // --- SETTERS DE COMPATIBILIDAD ---
    void setIsGrupo(bool g);
    void setGrupo(const std::string& g) { entidadPrincipal = g; }
    void setNombrePersona(const std::string& np) { artista = np; }

    // --- RENDERIZADO POR CATEGORÍA ---
    std::string getEtiquetaEntidad() const; // "Group" o "Soloist"
    std::string getEtiquetaArtista() const; // "Idol" o "Artist"
    std::string getIndiceFormateado() const;
    std::string formatearFichaEmbed() const;
};

#endif // PROYECTJ_CARTA_H