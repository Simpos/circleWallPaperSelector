#include "hyprland.h"
#include "debug.h"
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Lance une commande hyprctl. Il répond « ok » (une fois par requête) si tout a été accepté.
static bool hyprctl(const char *command){
  FILE *p = popen(command, "r");
  if(!p) return false;
  char line[256];
  bool answered = false, ok = true;
  while(fgets(line, sizeof(line), p)){
    line[strcspn(line, "\n")] = '\0';
    if(!line[0]) continue;
    answered = true;
    if(strcmp(line, "ok") != 0){
      DBG("hyprctl : %s", line);
      ok = false;
    }
  }
  pclose(p);
  return answered && ok;
}

// Transforme le titre en regex sans caractère spécial, pour l'insérer sans risque dans une commande
static void title_to_regex(const char *title, char *out, size_t size){
  size_t len = 0;
  bool wildcard = false;
  for(const char *c = title; *c && len + 3 < size; ++c){
    if(isascii((unsigned char)*c) && isalnum((unsigned char)*c)){
      out[len++] = *c;
      wildcard = false;
    }else if(!wildcard){
      out[len++] = '.';
      out[len++] = '+';
      wildcard = true;
    }
  }
  out[len] = '\0';
}

void setup_hyprland(const char *window_title){
  if(!getenv("HYPRLAND_INSTANCE_SIGNATURE") || !window_title || !*window_title) return;

  char title[128], command[1024];
  title_to_regex(window_title, title, sizeof(title));

  // Config en Lua (0.55 et plus). La règle a un nom : la relancer la met à jour sans l'empiler.
  snprintf(command, sizeof(command),
    "hyprctl eval 'hl.window_rule({ name = \"circlepaper\", match = { title = \"^(%s)$\" }, "
    "float = true, center = true, decorate = false, border_size = 0, no_shadow = true, no_blur = true, rounding = 0 })' 2>&1",
    title);
  if(hyprctl(command)){
    DBG("règles Hyprland appliquées (Lua)");
    return;
  }

  // Config en hyprlang, à partir de la 0.53
  snprintf(command, sizeof(command),
    "hyprctl keyword windowrule 'match:title ^(%s)$, float 1, center 1, decorate 0, border_size 0, "
    "no_shadow 1, no_blur 1, rounding 0' 2>&1", title);
  if(hyprctl(command)){
    DBG("règles Hyprland appliquées (hyprlang)");
    return;
  }

  // Avant la 0.53 : une règle par effet
  static const char *RULES[] = {"float", "center", "noborder", "noshadow", "noblur", "rounding 0"};
  size_t len = snprintf(command, sizeof(command), "hyprctl --batch '");
  for(size_t i = 0; i < sizeof(RULES) / sizeof(*RULES) && len < sizeof(command); ++i)
    len += snprintf(command + len, sizeof(command) - len, "keyword windowrulev2 %s,title:^(%s)$ ; ", RULES[i], title);
  if(len < sizeof(command)) snprintf(command + len, sizeof(command) - len, "' 2>&1");
  if(hyprctl(command)){
    DBG("règles Hyprland appliquées (windowrulev2)");
    return;
  }

  fprintf(stderr, "Hyprland a refusé les règles de fenêtre : la bordure restera visible (voir le README)\n");
}
