#ifndef UI_H
#define UI_H

#include "configParser.h"
#include "image_manager.h"

#define SLOT_COUNT 11                 // nombre d'images visibles
#define CENTER_SLOT (SLOT_COUNT / 2)  // case de l'image sélectionnée
#define RING_MARGIN 0.12f             // place autour du disque pour l'anneau, en fraction du rayon

typedef struct {
  size_t begin;      // index de l'image dans la première case
  size_t nombre_img;
  float shift;       // décalage de l'animation, en nombre de cases (0 = au repos)
} View;

typedef struct {
  Shader shader;
  int loc_center, loc_radius, loc_band, loc_half_width, loc_ratio, loc_focus, loc_shade, loc_accent;
  Shader frame;      // disque de fond et anneau
  int loc_frame_center, loc_frame_radii, loc_frame_arc, loc_frame_bg, loc_frame_ring, loc_frame_accent;
  Shader pill;       // étiquette du nom
  int loc_pill_center, loc_pill_half, loc_pill_color;
  Font font;
  bool custom_font;
} Ui;

void init_ui(Ui *ui, Config *cfg);
void unload_ui(Ui *ui);

size_t selected_index(const View *v);

// Fait avancer l'animation, `move` vaut -1, 0 ou 1 selon le défilement de cette frame
void update_view(View *v, int move, float dt);

void draw_ui(const Ui *ui, ImageObjList img_list, const View *v, const Config *cfg);

#endif
