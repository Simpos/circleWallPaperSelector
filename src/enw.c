#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "image_manager.h"
#include "ui.h"
#include "event_handler.h"
#include "hyprland.h"
#include "debug.h"

#include "da_header.h"

#define CONFIG_PARSER_IMPLEMENTATION
#include "configParser.h"

#define IMG_RATIO 1.8

// Cherche $XDG_CONFIG_HOME/circlePaper/config (ou ~/.config/...), puis `config` à côté de l'exécutable
static bool find_user_config(char *path, size_t size){
  const char *xdg = getenv("XDG_CONFIG_HOME");
  const char *home = getenv("HOME");
  if(xdg && *xdg){
    snprintf(path, size, "%s/circlePaper/config", xdg);
    if(access(path, R_OK) == 0) return true;
  }else if(home){
    snprintf(path, size, "%s/.config/circlePaper/config", home);
    if(access(path, R_OK) == 0) return true;
  }
  snprintf(path, size, "%sconfig", GetApplicationDirectory());
  return access(path, R_OK) == 0;
}

int init_config(Config *cfg){
  init_default_config(cfg);
  ConfigMapping *cfg_map = NULL;
  da_push(cfg_map,((ConfigMapping){"window-title",  TYPE_STRING, &(cfg->W_TITLE)}));
  da_push(cfg_map,((ConfigMapping){"folder-path",  TYPE_STRING, &(cfg->IMG_FOLDER)}));
  da_push(cfg_map,((ConfigMapping){"font-path",  TYPE_STRING, &(cfg->FONT_PATH)}));
  da_push(cfg_map,((ConfigMapping){"script",  TYPE_STRING, &(cfg->SCRIPT)}));

  da_push(cfg_map,((ConfigMapping){"scroll-delay",  TYPE_FLOAT, &(cfg->SCROLL_DELAY)}));
  da_push(cfg_map,((ConfigMapping){"scroll-rate",  TYPE_FLOAT, &(cfg->SCROLL_RATE)}));

  da_push(cfg_map,((ConfigMapping){"background-color",  TYPE_LONG_INT, &(cfg->BG_COLOR)}));
  da_push(cfg_map,((ConfigMapping){"foreground-color",  TYPE_LONG_INT, &(cfg->FG_COLOR)}));
  da_push(cfg_map,((ConfigMapping){"foreground-hover-color",  TYPE_LONG_INT, &(cfg->FG_HOVER_COLOR)}));
  da_push(cfg_map,((ConfigMapping){"background-hover-color",  TYPE_LONG_INT, &(cfg->BG_HOVER_COLOR)}));


  da_push(cfg_map,((ConfigMapping){"view-count",  TYPE_INT, &(cfg->VIEW_COUNT)}));
  da_push(cfg_map,((ConfigMapping){"font-size",  TYPE_INT, &(cfg->FONT_SIZE)}));
  da_push(cfg_map,((ConfigMapping){"text-x-offset",  TYPE_INT, &(cfg->TEXT_X_OFFSET)}));
  da_push(cfg_map,((ConfigMapping){"max-number-img",  TYPE_INT, &(cfg->MAX_NUMBER_IMG)}));
  da_push(cfg_map,((ConfigMapping){"enable-flag",  TYPE_BOOL, &(cfg->ENABLE_FLAG)}));
  da_push(cfg_map,((ConfigMapping){"offset",  TYPE_INT, &(cfg->OFFSET)}));
  da_push(cfg_map,((ConfigMapping){"radius",  TYPE_INT, &(cfg->RADIUS)}));
  da_push(cfg_map,((ConfigMapping){"silent",  TYPE_BOOL, &(cfg->SILENT)}));
  da_push(cfg_map,((ConfigMapping){"log-info",  TYPE_BOOL, &(cfg->LOG_INFO)}));
  da_push(cfg_map,((ConfigMapping){"enable-filename",  TYPE_BOOL, &(cfg->ENABLE_FILENAME)}));
  da_push(cfg_map,((ConfigMapping){"enable-texture",  TYPE_BOOL, &(cfg->ENABLE_TEXTURE)}));

  da_push(cfg_map,((ConfigMapping){NULL, 0, NULL}));

  if(cfg_map == NULL){
    fprintf(stderr, "Memory allocation error during init_config\n");
    return 1;
  }

  // Les deux fichiers sont optionnels : sans eux on garde les valeurs de init_default_config
  char path[1024];
  snprintf(path, sizeof(path), "%sdefault-config", GetApplicationDirectory());
  DBG("default-config : %s (%s)", path, access(path, R_OK) == 0 ? "trouvé" : "absent");
  if(access(path, R_OK) == 0) read_file(path,cfg,cfg_map);

  if(find_user_config(path, sizeof(path))){
    DBG("config : %s", path);
    read_file(path,cfg,cfg_map);
  }
  else fprintf(stderr, "No config file found, using default config\n");

  // Miniatures à la largeur de la case centrale (la plus grande)
  cfg->IMG_W = 2 * cfg->RADIUS;
  cfg->IMG_H = cfg->IMG_W / IMG_RATIO;

#ifdef DEBUG
  // En debug on ignore silent et log-info, qui masquent les erreurs
  cfg->SILENT = false;
  cfg->LOG_INFO = false;
#endif
  DBG("radius=%d offset=%d max-number-img=%d enable-texture=%d enable-filename=%d miniatures=%dx%d",
      cfg->RADIUS, cfg->OFFSET, cfg->MAX_NUMBER_IMG, cfg->ENABLE_TEXTURE, cfg->ENABLE_FILENAME, cfg->IMG_W, cfg->IMG_H);

  da_free(cfg_map);
  return 0;
}

int init_img(int argc, char **argv, Config *cfg, ImageObjList *img_list){
  const char* folder_name;
  if (argc == 1) {
    folder_name = cfg->IMG_FOLDER;
  } else {
    folder_name = argv[1];
  }
  if(!folder_name){
    pprint(cfg,stderr,"Error memory allocation went wrong for the folder\n");
    return 1;
  }
  DBG("dossier d'images : %s (%s)", folder_name, argc == 1 ? "config" : "argument");
  img_list->list = (ImageObj*)malloc(sizeof(ImageObj) * cfg->MAX_NUMBER_IMG);
  if(!img_list->list){
    fprintf(stderr, "Couldn't allocate memory for the image list\n");
    return 1;
  }
  img_list->capacity = cfg->MAX_NUMBER_IMG;
  fetch_file(folder_name, img_list,cfg->IMG_W,cfg->IMG_H);
  return 0;
}

int init_raylib(Config *cfg){
#ifdef DEBUG
  SetTraceLogLevel(LOG_DEBUG);
#endif
  if(cfg->LOG_INFO)SetTraceLogLevel(LOG_NONE);
  // Pas de FLAG_MSAA_4X_HINT : sur certains GPU, GLFW abandonne la transparence pour l'obtenir
  // et la fenêtre devient un carré opaque. Les bords sont lissés par les shaders.
  if(cfg->ENABLE_FLAG)SetConfigFlags(FLAG_WINDOW_TRANSPARENT | FLAG_WINDOW_UNDECORATED);
  int size = 2 * cfg->RADIUS * (1 + RING_MARGIN);
  if(cfg->ENABLE_FLAG)setup_hyprland(cfg->W_TITLE);
  InitWindow(size + 2 * cfg->OFFSET, size, cfg->W_TITLE);
  SetTargetFPS(60);
  return 0;
}

// Remplace le programme par le script, qui reçoit le chemin de l'image en premier argument.
// Ne revient qu'en cas d'erreur.
static int run_script(const char *script, const char *img_path){
  // Le chemin passe par $1 et n'est jamais interprété par le shell
  size_t size = strlen(script) + sizeof(" \"$1\"");
  char *command = malloc(size);
  if(!command) return 1;
  snprintf(command, size, strstr(script, "$1") ? "%s" : "%s \"$1\"", script);
  DBG("script : %s (image : %s)", command, img_path);
  execl("/bin/sh", "sh", "-c", command, "circlePaper", img_path, (char*)NULL);
  perror("Impossible de lancer le script");
  free(command);
  return 1;
}

int main(int argc, char *argv[]){
  int return_code = 0;

  Config cfg = {0};
  ImageObjList img_list = {0};
  Ui ui = {0};
  char *selected = NULL;

  if(init_config(&cfg)){
    return_code = 1;
    goto FREE;
  }
  
  init_raylib(&cfg);
  if(init_img(argc,argv,&cfg,&img_list)){
    return_code = 1;
    goto FREE;
  }

  if (img_list.current == 0) {
      fprintf(stderr,"Aucune image chargée depuis le dossier : %s\n", argc == 1 ? cfg.IMG_FOLDER : argv[1]);
      return_code = 1;
      goto FREE;
  }

  init_ui(&ui,&cfg);

  View v = {0};
  v.nombre_img = img_list.current;

  Scroller scr = {0};
  scr.scroll_rate = cfg.SCROLL_RATE;
  scr.scroll_delay = cfg.SCROLL_DELAY;
  scr.current_index = &(v.begin);
  scr.next_scroll_time = 0.0;
  scr.number_img = img_list.current;

  while(!WindowShouldClose()){
    BeginDrawing();
      ClearBackground(BLANK);
      draw_ui(&ui,img_list,&v,&cfg);
    EndDrawing();

    reset_scroller(&scr);
    
    if (IsKeyPressed(KEY_DOWN) | IsKeyPressed(KEY_J)) {
      press(&scr,&(scr.down));
    } 
    else if (IsKeyDown(KEY_DOWN) | IsKeyDown(KEY_J)) {
      scroll(&scr,&(scr.down));
    }

    if (IsKeyPressed(KEY_UP) | IsKeyPressed(KEY_K)) {
      press(&scr,&(scr.up));
    } 
    else if (IsKeyDown(KEY_UP) | IsKeyDown(KEY_K)) {
      scroll(&scr,&(scr.up));
    }

    if(IsKeyPressed(KEY_ENTER)){
      // Chemin absolu, pour que le script marche depuis n'importe quel dossier
      const char *path = img_list.list[selected_index(&v)].file_path;
      selected = realpath(path, NULL);
      if(!selected) selected = strdup(path);
      break;
    }
    
    move(&scr);
    update_view(&v, scr.down - scr.up, GetFrameTime());
  }

FREE:
  if(IsWindowReady()){
    unload_ui(&ui);
    unload_img_list(img_list);
    CloseWindow();
  }
  free(img_list.list);

  if(selected){
    printf("%s\n",selected);
    fflush(stdout);
    if(cfg.SCRIPT && *cfg.SCRIPT) return_code = run_script(cfg.SCRIPT, selected);
    free(selected);
  }
  return return_code;
}
