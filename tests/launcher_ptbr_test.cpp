#include "common/launcher_i18n.h"
#include <cstring>

int main() {
    if (std::strcmp(launcher_i18n_language(), "pt-BR")) return 1;
    if (std::strcmp(launcher_i18n_text("PLAY"), "JOGAR")) return 2;
    if (std::strcmp(launcher_i18n_text("Save##cc"), "Salvar##cc")) return 3;
    if (std::strcmp(launcher_i18n_text("Power Rangers"), "Power Rangers")) return 4;
    if (*launcher_i18n_text(nullptr)) return 5;
}
