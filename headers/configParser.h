#ifndef CONFIG_PARSER_H
#define CONFIG_PARSER_H


#define MAX_LINE_LENGTH 2048

#include <stdbool.h>
#include <stdarg.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>

typedef struct {
  int RADIUS;
  int OFFSET;
  long int BG_COLOR;
  long int FG_COLOR;
  long int BG_HOVER_COLOR;
  long int FG_HOVER_COLOR;
  char *W_TITLE;
  size_t VIEW_COUNT;
  int FONT_SIZE;
  int TEXT_X_OFFSET;
  char *IMG_FOLDER;
  char *FONT_PATH;
  char *SCRIPT; // commande lancée avec l'image choisie

  float SCROLL_DELAY; // 400ms avant que le défilement continu commence
  float SCROLL_RATE; // 80ms entre chaque saut d'image pendant le maintien


  int MAX_NUMBER_IMG;
  int IMG_W;
  int IMG_H;

  bool SILENT;
  bool LOG_INFO;
  bool ENABLE_FILENAME;
  bool ENABLE_FLAG;
  bool ENABLE_TEXTURE;
} Config;


typedef enum {
  TYPE_INT,
  TYPE_STRING,
  TYPE_LONG_INT,
  TYPE_FLOAT,
  TYPE_BOOL
} ParamType;

typedef struct {
  const char *key;
  ParamType type;
  void *target_var;
} ConfigMapping;

int read_file(const char *file_path,Config *cfg,ConfigMapping *cfg_map);

// -- Config part --
void init_default_config(Config *cfg);
void print_config(Config *cfg);

// Copie `path` dans `out` en remplaçant un ~ initial par $HOME
void expand_home(const char *path, char *out, size_t size);

#endif

#ifdef CONFIG_PARSER_IMPLEMENTATION

// ---------------------------- Read and parse config file --------------------------
//
void pprint(Config *cfg,FILE *stream,const char *fmt, ...) {
  if(cfg->SILENT) return;
  va_list args;
  va_start(args, fmt);
  vfprintf(stream,fmt, args);
  va_end(args);
}

static char* trim(char *str) {
    while (isspace((unsigned char)*str)) {
        str++;
    }
    if (*str == '\0') return str; // Chaîne vide
    
    char *end = str + strlen(str) - 1;
    while (end > str && isspace((unsigned char)*end)) {
        end--;
    }
    *(end + 1) = '\0';
    
    return str;
}

static void update_variable(const char *key, const char *value, Config *cfg, ConfigMapping *mappings) {
    for (int i = 0; mappings[i].key != NULL; i++) {
        
        if (strcmp(key, mappings[i].key) == 0) {
            
            // On a trouvé la clé, on agit selon son TYPE
            switch (mappings[i].type) {
                
                case TYPE_INT: {
                    // On convertit le pointeur void* en int*, puis on modifie la valeur pointée
                    int *target = (int *)mappings[i].target_var;
                    char *endptr;
                    long val = strtol(value, &endptr, 0);
                    if(endptr == value || *endptr != '\0'){
                      pprint(cfg,stderr,"Error : invalid value for '%s' : '%s'", key, value);
                      return;
                    }
                    *target = (int)val;
                    pprint(cfg,stderr,"Mis à jour (INT) : %s = %d\n", key, *target);
                    break;
                }
                case TYPE_BOOL: {
                    // Un bool ne fait qu'un octet : l'écrire via un int* écraserait les champs voisins
                    bool *target = (bool *)mappings[i].target_var;
                    char *endptr;
                    long val = strtol(value, &endptr, 0);
                    if(endptr == value || *endptr != '\0'){
                      pprint(cfg,stderr,"Error : invalid value for '%s' : '%s'\n", key, value);
                      return;
                    }
                    *target = val != 0;
                    pprint(cfg,stderr,"Mis à jour (BOOL) : %s = %d\n", key, *target);
                    break;
                }
                case TYPE_LONG_INT : {
                    long int *target = (long int *)mappings[i].target_var;
                    char *endptr;
                    long val = strtol(value, &endptr, 16);
                    if(endptr == value || *endptr != '\0'){
                      pprint(cfg,stderr,"Error : invalid value for '%s' : '%s'", key, value);
                      return;
                    }
                    *target = val;
                    pprint(cfg,stderr,"Mis à jour (LONG_INT) : %s = %ld = %X\n", key, *target, *target);
                    break;
                }

                case TYPE_FLOAT : {
                    float *target = (float *)mappings[i].target_var;
                    char *endptr;
                    float val = strtof(value, &endptr);
                    if(endptr == value || *endptr != '\0'){
                      pprint(cfg,stderr,"Error : invalid value for '%s' : '%s'", key, value);
                      return;
                    }
                    *target = val;
                    pprint(cfg,stderr,"Mis à jour (FLOAT) : %s = %f\n", key, *target);
                    break;
                    
                }
                
                case TYPE_STRING: {
                    char **target = (char **)mappings[i].target_var;
                    char *new_val =strdup(value); 

                    if(new_val == NULL){
                      pprint(cfg,stderr, "Error, invalid memory allocation\n");
                      return;
                    }
                    if (*target != NULL) {
                        free(*target);
                    }
                    *target = new_val;
                    pprint(cfg,stderr,"Mis à jour (STRING) : %s = \"%s\"\n", key, *target);
                    break;
                }
            }
            return;
        }
    }
    pprint(cfg,stderr,"Avertissement : Option '%s' inconnue.\n", key);
}

static void parse_line(char *line,Config *cfg, ConfigMapping *cfg_map){
    if (line[0] == '\0' || line[0] == '\n') return;

    char *comment = strchr(line, '#');
    if (comment != NULL) {
        *comment = '\0'; 
    }

    char *equals = strchr(line, '=');
    if (equals == NULL) {
        return; // Pas de '=' trouvé, on ignore la ligne
    }

    *equals = '\0';

    char *key = trim(line);
    char *value = trim(equals + 1); // La valeur commence juste après le '='

    if (strlen(key) > 0) {
        update_variable(key, value, cfg, cfg_map);
    }
}

int read_file(const char *file_path,Config *cfg, ConfigMapping *cfg_map){
    FILE *file = fopen(file_path, "r");
    if (file == NULL) {
        pprint(cfg,stderr,"Erreur d'ouverture du fichier de configuration : %s\n", file_path);
        return 0; 
    }

    char line[MAX_LINE_LENGTH];
    while (fgets(line, MAX_LINE_LENGTH, file)) {
        parse_line(line,cfg,cfg_map);
    }

    fclose(file);
    return 1;
}

void expand_home(const char *path, char *out, size_t size){
  const char *home = getenv("HOME");
  if(home && path[0] == '~' && (path[1] == '/' || path[1] == '\0'))
    snprintf(out, size, "%s%s", home, path + 1);
  else
    snprintf(out, size, "%s", path);
}

// --------------- Config part -------------------
void init_default_config(Config *cfg){
  // Mêmes valeurs que default-config, pour pouvoir démarrer sans aucun fichier
  cfg->RADIUS = 200;
  cfg->BG_COLOR = 0x12121ae6;
  cfg->FG_COLOR = 0xffffff33;
  cfg->BG_HOVER_COLOR = 0xffb86cff;
  cfg->FG_HOVER_COLOR = 0xffffffff;
  cfg->SCROLL_DELAY = 0.4;
  cfg->SCROLL_RATE = 0.08;
  cfg->MAX_NUMBER_IMG = 50;
  cfg->SILENT = true;
  cfg->LOG_INFO = true;
  cfg->ENABLE_FLAG = true;
  cfg->ENABLE_TEXTURE = true;
  cfg->W_TITLE = strdup("circlePaper");

  const char *home = getenv("HOME");
  char folder[1024];
  snprintf(folder, sizeof(folder), "%s/Images/wallpaper/", home ? home : ".");
  cfg->IMG_FOLDER = strdup(folder);
}

#endif
