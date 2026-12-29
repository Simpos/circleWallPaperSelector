#include "ui.h"
#include "rlgl.h"
#include "debug.h"
#include <math.h>

#define BULGE 1.25f        // courbure des bandes : plus proche de 1 = plus arrondi
#define SCROLL_SPEED 14.0f
#define OPEN_DURATION 0.25f

// Hauteur de chaque case, en fraction du rayon
static const float SLOT_HEIGHT[SLOT_COUNT] = {
  0.04, 0.06, 0.1, 0.15, 0.2, 0.6, 0.2, 0.15, 0.1, 0.06, 0.04
};

static const char *VERTEX_SHADER =
  "#version 330\n"
  "in vec3 vertexPosition;\n"
  "uniform mat4 mvp;\n"
  "out vec2 pos;\n"
  "void main() { pos = vertexPosition.xy; gl_Position = mvp * vec4(vertexPosition, 1.0); }\n";

// Dessine une bande en forme de croissant : les bords suivent des ellipses et le tout est coupé par le disque
static const char *FRAGMENT_SHADER =
  "#version 330\n"
  "in vec2 pos;\n"
  "uniform sampler2D texture0;\n"
  "uniform vec2 center;\n"
  "uniform float radius;\n"
  "uniform float bulge;\n"
  "uniform vec2 band;\n"        // bords haut et bas, relatifs au centre
  "uniform float halfWidth;\n"
  "uniform float ratio;\n"      // largeur / hauteur de l'image
  "uniform float focus;\n"      // 1 pour l'image sélectionnée
  "uniform float shade;\n"      // luminosité
  "uniform vec4 accent;\n"
  "out vec4 finalColor;\n"
  "void main() {\n"
  "  vec2 p = pos - center;\n"
  "  float t = p.x / (radius * bulge);\n"
  "  float y = p.y / sqrt(max(1.0 - t * t, 0.01));\n"
  "  float aa = max(fwidth(y), 0.0001);\n"
  "  float inside = min(y - band.x, band.y - y);\n"
  "  float dist = length(p);\n"
  "  float mask = clamp(inside / aa + 0.5, 0.0, 1.0)\n"
  "             * clamp((radius - dist) / max(fwidth(dist), 0.0001) + 0.5, 0.0, 1.0);\n"
  "  float mid = (band.x + band.y) * 0.5;\n"
  "  vec2 uv = vec2(0.5 + p.x / (2.0 * halfWidth), 0.5 + (y - mid) * ratio / (2.0 * halfWidth));\n"
  "  vec3 color = texture(texture0, uv).rgb * shade;\n"
  "  float r = dist / radius;\n"
  "  color *= 1.0 - 0.45 * r * r * r * r;\n"  // assombrit le bord, pour le relief
  "  float line = clamp((radius * 0.012 - inside) / aa + 0.5, 0.0, 1.0);\n"
  "  color = mix(color, accent.rgb, line * focus * accent.a);\n"
  "  finalColor = vec4(color, mask);\n"
  "}\n";

// Disque de fond, anneau et arc de position
static const char *FRAME_SHADER =
  "#version 330\n"
  "in vec2 pos;\n"
  "uniform vec2 center;\n"
  "uniform vec3 radii;\n"       // rayon du disque, rayon de l'anneau, épaisseur de l'arc
  "uniform vec2 arc;\n"         // angle du milieu et demi-ouverture, en radians
  "uniform vec4 bg;\n"
  "uniform vec4 ring;\n"
  "uniform vec4 accent;\n"
  "out vec4 finalColor;\n"
  "float cover(float d) { return clamp(0.5 - d, 0.0, 1.0); }\n"
  "vec4 over(vec4 dst, vec4 src, float mask) {\n"  // couleurs multipliées par leur alpha
  "  float a = src.a * mask;\n"
  "  return vec4(src.rgb * a, a) + dst * (1.0 - a);\n"
  "}\n"
  "void main() {\n"
  "  vec2 p = pos - center;\n"
  "  float dist = length(p);\n"
  "  vec4 color = over(vec4(0.0), bg, cover(dist - radii.x));\n"
  "  color = over(color, ring, cover(abs(dist - radii.y) - radii.z * 0.25));\n"
  "  float c = cos(arc.x), s = sin(arc.x);\n"
  "  vec2 q = vec2(c * p.x + s * p.y, abs(c * p.y - s * p.x));\n"  // repère centré sur l'arc
  "  vec2 end = radii.y * vec2(cos(arc.y), sin(arc.y));\n"
  "  bool inArc = atan(q.y, q.x) < arc.y;\n"
  "  float d = inArc ? abs(dist - radii.y) : length(q - end);\n"
  "  color = over(color, accent, cover(d - radii.z * 0.5));\n"
  "  finalColor = vec4(color.rgb / max(color.a, 0.0001), color.a);\n"
  "}\n";

static const char *PILL_SHADER =
  "#version 330\n"
  "in vec2 pos;\n"
  "uniform vec2 center;\n"
  "uniform vec2 halfSize;\n"
  "uniform vec4 color;\n"
  "out vec4 finalColor;\n"
  "void main() {\n"
  "  vec2 p = abs(pos - center);\n"
  "  float d = length(vec2(max(p.x - halfSize.x + halfSize.y, 0.0), p.y)) - halfSize.y;\n"
  "  finalColor = vec4(color.rgb, color.a * clamp(0.5 - d, 0.0, 1.0));\n"
  "}\n";

static Shader load_shader(const char *fragment){
  Shader shader = LoadShaderFromMemory(VERTEX_SHADER, fragment);
  if(shader.id == rlGetShaderIdDefault())
    fprintf(stderr, "Shader non compilé (OpenGL 3.3 requis), l'affichage sera dégradé\n");
  return shader;
}

static void set_color(Shader shader, int loc, Color color){
  Vector4 value = ColorNormalize(color);
  SetShaderValue(shader, loc, &value, SHADER_UNIFORM_VEC4);
}

static Font load_ui_font(const Config *cfg, bool *custom){
  char path[1024] = {0};
  if(cfg->FONT_PATH){
    expand_home(cfg->FONT_PATH, path, sizeof(path));
  }else{
    // Police sans-serif du système, la police intégrée à raylib étant pixelisée
    FILE *p = popen("fc-match -f '%{file}' sans-serif 2>/dev/null", "r");
    if(p){
      if(!fgets(path, sizeof(path), p)) path[0] = '\0';
      pclose(p);
    }
  }
  *custom = false;
  if(!path[0] || !FileExists(path)) return GetFontDefault();

  int codepoints[0x180 - 32]; // latin avec accents
  int count = sizeof(codepoints) / sizeof(*codepoints);
  for(int i = 0; i < count; ++i) codepoints[i] = 32 + i;
  Font font = LoadFontEx(path, 48, codepoints, count);
  DBG("police : %s (%d caractères)", path, font.glyphCount);
  if(font.texture.id == 0 || font.texture.id == GetFontDefault().texture.id) return GetFontDefault();
  SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
  *custom = true;
  return font;
}

void init_ui(Ui *ui, Config *cfg){
  ui->frame = load_shader(FRAME_SHADER);
  ui->loc_frame_center = GetShaderLocation(ui->frame, "center");
  ui->loc_frame_radii = GetShaderLocation(ui->frame, "radii");
  ui->loc_frame_arc = GetShaderLocation(ui->frame, "arc");
  ui->loc_frame_bg = GetShaderLocation(ui->frame, "bg");
  ui->loc_frame_ring = GetShaderLocation(ui->frame, "ring");
  ui->loc_frame_accent = GetShaderLocation(ui->frame, "accent");

  ui->pill = load_shader(PILL_SHADER);
  ui->loc_pill_center = GetShaderLocation(ui->pill, "center");
  ui->loc_pill_half = GetShaderLocation(ui->pill, "halfSize");
  ui->loc_pill_color = GetShaderLocation(ui->pill, "color");

  ui->shader = load_shader(FRAGMENT_SHADER);
  ui->loc_center = GetShaderLocation(ui->shader, "center");
  ui->loc_radius = GetShaderLocation(ui->shader, "radius");
  ui->loc_band = GetShaderLocation(ui->shader, "band");
  ui->loc_half_width = GetShaderLocation(ui->shader, "halfWidth");
  ui->loc_ratio = GetShaderLocation(ui->shader, "ratio");
  ui->loc_focus = GetShaderLocation(ui->shader, "focus");
  ui->loc_shade = GetShaderLocation(ui->shader, "shade");
  ui->loc_accent = GetShaderLocation(ui->shader, "accent");
  float bulge = BULGE;
  SetShaderValue(ui->shader, GetShaderLocation(ui->shader, "bulge"), &bulge, SHADER_UNIFORM_FLOAT);
  if(cfg->ENABLE_FILENAME) ui->font = load_ui_font(cfg, &ui->custom_font);
}

void unload_ui(Ui *ui){
  if(ui->custom_font) UnloadFont(ui->font);
  if(ui->shader.id) UnloadShader(ui->shader);
  if(ui->frame.id) UnloadShader(ui->frame);
  if(ui->pill.id) UnloadShader(ui->pill);
}

size_t selected_index(const View *v){
  return (v->begin + CENTER_SLOT) % v->nombre_img;
}

void update_view(View *v, int move, float dt){
  v->shift = fmaxf(-2, fminf(2, v->shift + move)) * expf(-SCROLL_SPEED * dt);
  if(fabsf(v->shift) < 0.002f) v->shift = 0;
}

// Bords (relatifs au centre, en fraction du rayon) d'une case ; -1 et SLOT_COUNT sont des cases de hauteur nulle
static Vector2 slot_edges(int slot){
  if(slot < 0) return (Vector2){-1, -1};
  if(slot >= SLOT_COUNT) return (Vector2){1, 1};

  float total = 0, before = 0;
  for(int i = 0; i < SLOT_COUNT; ++i){
    if(i < slot) before += SLOT_HEIGHT[i];
    total += SLOT_HEIGHT[i];
  }
  float gap = (2 - total) / (SLOT_COUNT + 1);
  float top = -1 + before + gap * (slot + 1);
  return (Vector2){top, top + SLOT_HEIGHT[slot]};
}

// Demi-largeur du disque à la hauteur `y` (en fraction du rayon) en suivant la courbure des bandes
static float half_width(float y){
  float y2 = y * y;
  return sqrtf(fmaxf(1 - y2, 0) / (1 - y2 / (BULGE * BULGE)));
}

static void draw_band(const Ui *ui, Texture2D tex, float slot, Vector2 center, const Config *cfg){
  float base = floorf(slot);
  float t = slot - base;
  Vector2 a = slot_edges(base), b = slot_edges(base + 1);
  float top = a.x + (b.x - a.x) * t;
  float bottom = a.y + (b.y - a.y) * t;
  if(bottom - top < 0.002f) return;

  float r = cfg->RADIUS;
  float distance = fabsf(slot - CENTER_SLOT);
  float widest = (top < 0 && bottom > 0) ? 0 : fminf(fabsf(top), fabsf(bottom));

  float band[2] = {top * r, bottom * r};
  float width = half_width(widest) * r;
  float ratio = (float)tex.width / tex.height;
  float focus = fmaxf(1 - distance, 0);
  float shade = 1 - 0.3f * fminf(distance, 1) - 0.08f * fmaxf(distance - 1, 0);
  Vector4 accent = ColorNormalize(GetColor(cfg->BG_HOVER_COLOR));

  BeginShaderMode(ui->shader);
    SetShaderValue(ui->shader, ui->loc_center, &center, SHADER_UNIFORM_VEC2);
    SetShaderValue(ui->shader, ui->loc_radius, &r, SHADER_UNIFORM_FLOAT);
    SetShaderValue(ui->shader, ui->loc_band, band, SHADER_UNIFORM_VEC2);
    SetShaderValue(ui->shader, ui->loc_half_width, &width, SHADER_UNIFORM_FLOAT);
    SetShaderValue(ui->shader, ui->loc_ratio, &ratio, SHADER_UNIFORM_FLOAT);
    SetShaderValue(ui->shader, ui->loc_focus, &focus, SHADER_UNIFORM_FLOAT);
    SetShaderValue(ui->shader, ui->loc_shade, &shade, SHADER_UNIFORM_FLOAT);
    SetShaderValue(ui->shader, ui->loc_accent, &accent, SHADER_UNIFORM_VEC4);
    // Le shader découpe la forme : on lui donne le rectangle qui la contient, courbure comprise
    float flat = sqrtf(1 - 1 / (BULGE * BULGE));
    float y0 = band[0] * (band[0] > 0 ? flat : 1) - 1;
    float y1 = band[1] * (band[1] < 0 ? flat : 1) + 1;
    DrawTexturePro(tex, (Rectangle){0, 0, tex.width, tex.height},
                   (Rectangle){center.x - r - 1, center.y + y0, 2 * r + 2, y1 - y0}, (Vector2){0}, 0, WHITE);
  EndShaderMode();
}

// Fond et anneau : l'application est un seul cercle plein.
// L'arc coloré indique la position dans la liste, qui boucle elle aussi.
static void draw_frame(const Ui *ui, const View *v, Vector2 center, const Config *cfg){
  float outer = cfg->RADIUS * (1 + RING_MARGIN) - 1;
  float radii[3] = {outer, cfg->RADIUS * (1 + RING_MARGIN * 0.45f), fmaxf(cfg->RADIUS * 0.018f, 2)};
  float step = 2 * PI / v->nombre_img;
  float arc[2] = {(selected_index(v) - v->shift) * step - PI / 2, fmaxf(step, 10 * DEG2RAD) / 2};

  BeginShaderMode(ui->frame);
    SetShaderValue(ui->frame, ui->loc_frame_center, &center, SHADER_UNIFORM_VEC2);
    SetShaderValue(ui->frame, ui->loc_frame_radii, radii, SHADER_UNIFORM_VEC3);
    SetShaderValue(ui->frame, ui->loc_frame_arc, arc, SHADER_UNIFORM_VEC2);
    set_color(ui->frame, ui->loc_frame_bg, GetColor(cfg->BG_COLOR));
    set_color(ui->frame, ui->loc_frame_ring, GetColor(cfg->FG_COLOR));
    set_color(ui->frame, ui->loc_frame_accent, GetColor(cfg->BG_HOVER_COLOR));
    DrawRectangleRec((Rectangle){center.x - outer - 1, center.y - outer - 1, 2 * outer + 2, 2 * outer + 2}, WHITE);
  EndShaderMode();
}

static void draw_name(const Ui *ui, const char *path, float alpha, Vector2 center, const Config *cfg){
  char name[256];
  snprintf(name, sizeof(name), "%s", GetFileNameWithoutExt(path));
  float size = cfg->FONT_SIZE > 0 ? cfg->FONT_SIZE : cfg->RADIUS * 0.09f;
  float max_width = cfg->RADIUS * 1.5f;

  // Raccourcit les noms trop longs, sans couper un caractère UTF-8 en deux
  Vector2 dim = MeasureTextEx(ui->font, name, size, 1);
  size_t len = strlen(name);
  while(dim.x > max_width && len > 0){
    do { len--; } while(len > 0 && ((unsigned char)name[len] & 0xC0) == 0x80);
    snprintf(name + len, sizeof(name) - len, "...");
    dim = MeasureTextEx(ui->font, name, size, 1);
  }

  float y = center.y + cfg->RADIUS * SLOT_HEIGHT[CENTER_SLOT] / 2 - dim.y * 1.7f;
  Vector2 half = {dim.x / 2 + size * 0.7f, dim.y / 2 + size * 0.2f};
  Vector2 middle = {center.x, y + dim.y / 2};
  BeginShaderMode(ui->pill);
    SetShaderValue(ui->pill, ui->loc_pill_center, &middle, SHADER_UNIFORM_VEC2);
    SetShaderValue(ui->pill, ui->loc_pill_half, &half, SHADER_UNIFORM_VEC2);
    set_color(ui->pill, ui->loc_pill_color, Fade(BLACK, 0.55f * alpha));
    DrawRectangleRec((Rectangle){middle.x - half.x - 1, middle.y - half.y - 1, 2 * half.x + 2, 2 * half.y + 2}, WHITE);
  EndShaderMode();

  Color color = GetColor(cfg->FG_HOVER_COLOR);
  color.a *= alpha;
  DrawTextEx(ui->font, name, (Vector2){center.x - dim.x / 2, y}, size, 1, color);
}

void draw_ui(const Ui *ui, ImageObjList img_list, const View *v, const Config *cfg){
  Vector2 center = {GetScreenWidth() / 2.0f, GetScreenHeight() / 2.0f};

  // Ouverture : le disque grandit depuis le centre
  static float opened = 0;
  opened = fminf(opened + GetFrameTime() / OPEN_DURATION, 1);
  float zoom = 1 - 0.3f * powf(1 - opened, 3);
  BeginMode2D((Camera2D){.offset = center, .target = center, .zoom = zoom});

  // L'alpha est composé à part, sinon les bords lissés deviennent troués sur une fenêtre transparente
  rlSetBlendFactorsSeparate(RL_SRC_ALPHA, RL_ONE_MINUS_SRC_ALPHA, RL_ONE, RL_ONE_MINUS_SRC_ALPHA, RL_FUNC_ADD, RL_FUNC_ADD);
  BeginBlendMode(BLEND_CUSTOM_SEPARATE);

  draw_frame(ui, v, center, cfg);

  if(cfg->ENABLE_TEXTURE){
    int n = v->nombre_img;
    for(int i = -2; i < SLOT_COUNT + 2; ++i){
      float slot = i + v->shift;
      if(slot <= -1 || slot >= SLOT_COUNT) continue;
      size_t index = ((int)v->begin + i % n + n) % n;
      draw_band(ui, img_list.list[index].texture, slot, center, cfg);
    }
  }

  if(cfg->ENABLE_FILENAME)
    draw_name(ui, img_list.list[selected_index(v)].file_path, fmaxf(1 - fabsf(v->shift), 0), center, cfg);

  EndBlendMode();
  EndMode2D();
}
