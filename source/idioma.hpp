#pragma once

enum class Idioma { PT, EN };

inline Idioma idiomaAtual = Idioma::PT;

inline const char *tr(const char *pt, const char *en) { return idiomaAtual == Idioma::PT ? pt : en; }
