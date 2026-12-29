# circleWallPaperSelector
A wallpaper selector but different from wallpaperselector


## Compilation

Il faut [raylib](https://www.raylib.com/) (testé avec la 5.5) et OpenGL 3.3.

```bash
./build.sh        # ou ./build.sh debug pour les logs détaillés
./circlePaper     # ou ./circlePaper /dossier/images
```

Touches : `↑`/`↓` ou `K`/`J` pour défiler, `Entrée` pour choisir, `Échap` pour quitter.

## Configuration

Le fichier est cherché dans `~/.config/circlePaper/config`, puis à côté de l'exécutable.

### Changer le fond d'écran

`script` est lancé après `Entrée`, avec le chemin de l'image en premier argument (`$1`).
Un script prêt à l'emploi est fourni pour GNOME, KDE, swww, swaybg, feh, xwallpaper et nitrogen :

```bash
mkdir -p ~/.config/circlePaper
cp scripts/set-wallpaper.sh ~/.config/circlePaper/
```

```
script = ~/.config/circlePaper/set-wallpaper.sh
```

Une commande simple marche aussi : `script = feh --bg-fill`.

### Apparence

| Option | Rôle |
|---|---|
| `radius` | rayon du disque, en pixels |
| `background-color` | fond du disque |
| `foreground-color` | anneau |
| `background-hover-color` | accent : image choisie et position sur l'anneau |
| `foreground-hover-color` | nom de l'image |
| `enable-filename` | affiche le nom de l'image choisie |
| `font-path`, `font-size` | police du nom (par défaut, celle du système) |

Les couleurs sont au format `0xRRGGBBAA`.
