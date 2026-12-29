#ifndef HYPRLAND_H
#define HYPRLAND_H

// Demande à Hyprland de n'afficher que le contenu de la fenêtre : flottante, centrée,
// sans bordure, ombre ni flou. À appeler avant l'ouverture de la fenêtre.
// Sans effet en dehors de Hyprland.
void setup_hyprland(const char *window_title);

#endif
