#include "Logro.h"

Logro::Logro()
    : id(0), nombre(""), descripcion(""), tipoMeta(""), metaValor(0), recompensaJCoins(0), recompensaRubies(0) {}

Logro::Logro(int id, std::string nombre, std::string descripcion, std::string tipoMeta, int metaValor, int recompensaJCoins, int recompensaRubies)
    : id(id), nombre(std::move(nombre)), descripcion(std::move(descripcion)),
      tipoMeta(std::move(tipoMeta)), metaValor(metaValor),
      recompensaJCoins(recompensaJCoins), recompensaRubies(recompensaRubies) {}

int Logro::getId() const { return id; }
std::string Logro::getNombre() const { return nombre; }
std::string Logro::getDescripcion() const { return descripcion; }
std::string Logro::getTipoMeta() const { return tipoMeta; }
int Logro::getMetaValor() const { return metaValor; }
int Logro::getRecompensaJCoins() const { return recompensaJCoins; }
int Logro::getRecompensaRubies() const { return recompensaRubies; }