#include "image_manager.h"
#include "debug.h"
#include <string.h>
#include <stdio.h>
#include <sys/stat.h>
#include <stdlib.h>
#include <dirent.h>


static bool load_img(ImageObj *img,int width, int height);

void fetch_file(const char* folder_path, ImageObjList *img_list,int width,int height) {
  DIR *dir;
  struct dirent *entry;
  struct stat statbuf;

  // Le shell remplace ~ dans un argument, mais pas dans le fichier de config
  char folder[1024];
  const char *home = getenv("HOME");
  if (home && folder_path[0] == '~' && (folder_path[1] == '/' || folder_path[1] == '\0'))
      snprintf(folder, sizeof(folder), "%s%s", home, folder_path + 1);
  else
      snprintf(folder, sizeof(folder), "%s", folder_path);

  dir = opendir(folder);
  if (dir == NULL) {
      fprintf(stderr,"Couldn't open the folder : %s\n",folder);
      perror("opendir");
      return;
  }

  while ((entry = readdir(dir)) != NULL) {
      if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
          continue;
      }

      char fullpath[2048];
      snprintf(fullpath, sizeof(fullpath), "%s/%s", folder, entry->d_name);
      
      if (stat(fullpath, &statbuf) == 0) {
          if (!S_ISDIR(statbuf.st_mode)) {
            if (img_list->current < img_list->capacity) {
              img_list->list[img_list->current].file_path = strdup(fullpath);
              // Une image illisible ne prend pas de place dans la liste
              if (load_img(&img_list->list[img_list->current],width,height)) {
                img_list->current++;
              } else {
                fprintf(stderr,"Image ignorée (illisible ou format non géré par raylib) : %s\n",fullpath);
                free((void*)img_list->list[img_list->current].file_path);
              }
            } else {
              DBG("ignoré, max-number-img atteint : %s", fullpath);
            }
          } else {
            DBG("ignoré, sous-dossier : %s", fullpath);
          }
      }
  }

  closedir(dir);
  DBG("%zu image(s) chargée(s) depuis %s", img_list->current, folder);

}




void unload_img(ImageObj *img) {
  UnloadTexture(img->texture);
  if (img->file_path != NULL) {
    free((void*)img->file_path);
  }
}



void unload_img_list(ImageObjList img) {
  for (size_t i = 0 ; i < img.current; ++i) {
    unload_img(&img.list[i]);
  }
}

// Dossier des miniatures ($XDG_CACHE_HOME ou ~/.cache), créé si besoin
static void get_cache_dir(char *path, size_t size) {
    const char *xdg = getenv("XDG_CACHE_HOME");
    const char *home = getenv("HOME");
    if (xdg && *xdg) snprintf(path, size, "%s", xdg);
    else snprintf(path, size, "%s/.cache", home ? home : ".");
    mkdir(path, 0755);

    size_t len = strlen(path);
    snprintf(path + len, size - len, "/wallpaper_thumbnail");
    mkdir(path, 0755);
}

static bool load_img(ImageObj *img,int width, int height) {
    const char *fileName = GetFileName(img->file_path); 
    
    char cache_dir[1024];
    get_cache_dir(cache_dir, sizeof(cache_dir));

    // La taille fait partie du nom pour ne pas réutiliser une miniature d'une autre dimension
    char cache_path[2048];
    snprintf(cache_path, sizeof(cache_path), "%s/wallpaper_cache_%dx%d_%s", cache_dir, width, height, fileName);

    if (FileExists(cache_path)) {
        img->texture = LoadTexture(cache_path);
        DBG("cache %s : %s", img->texture.id ? "ok" : "illisible", cache_path);
        if (img->texture.id != 0) return true;
    }

    // Pas de miniature utilisable : on la crée depuis l'image d'origine
    Image temp = LoadImage(img->file_path);
    if (temp.data == NULL) return false;
    DBG("image %dx%d : %s", temp.width, temp.height, img->file_path);

    ImageResize(&temp, width, height);
    if (!ExportImage(temp, cache_path)) DBG("miniature non enregistrée : %s", cache_path);

    img->texture = LoadTextureFromImage(temp);
    UnloadImage(temp);
    return img->texture.id != 0;
}
