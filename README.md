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
Un script prêt à l'emploi est fourni pour hyprpaper, GNOME, KDE, swww, swaybg, feh, xwallpaper et nitrogen :

```bash
mkdir -p ~/.config/circlePaper
cp scripts/set-wallpaper.sh ~/.config/circlePaper/
```

```
script = ~/.config/circlePaper/set-wallpaper.sh
```

L'outil est détecté automatiquement. Pour l'imposer, ajoute son nom :

```
script = ~/.config/circlePaper/set-wallpaper.sh hyprpaper
```

hyprpaper est lancé s'il ne tourne pas. Il ne retient pas l'image après un redémarrage :
pour la garder, mets-la aussi dans `~/.config/hypr/hyprpaper.conf`.

Avec `--wal`, [pywal](https://github.com/dylanaraps/pywal) génère une palette à partir de l'image.
Elle est appliquée aux terminaux et, sous Hyprland, aux bordures des fenêtres :

```
script = ~/.config/circlePaper/set-wallpaper.sh --wal hyprpaper
```

Les bordures reviennent à celles de ta config Hyprland après `hyprctl reload` ou un redémarrage.
Leurs couleurs se choisissent dans la fonction `set_hyprland_borders` du script.

Une commande simple marche aussi : `script = feh --bg-fill`.

### Hyprland

Avec `enable-flag = 1`, l'application demande à Hyprland de n'afficher que le cercle : fenêtre
flottante et centrée, sans bordure, ombre ni flou. Il n'y a rien à configurer.

Si Hyprland refuse ces règles, ajoute-les à la main (`title` est le `window-title` de ta config),
dans `hyprland.lua` :

```lua
hl.window_rule({
  name = "circlepaper",
  match = { title = "^(RaylibCircle)$" },
  float = true, center = true, decorate = false, no_blur = true, rounding = 0,
})
```

### Apparence

| Option | Rôle |
|---|---|
| `radius` | rayon du disque, en pixels |
| `offset` | marge transparente à gauche et à droite (0 pour une fenêtre au plus près du cercle) |
| `background-color` | fond du disque |
| `foreground-color` | anneau |
| `background-hover-color` | accent : image choisie et position sur l'anneau |
| `foreground-hover-color` | nom de l'image |
| `enable-filename` | affiche le nom de l'image choisie |
| `font-path`, `font-size` | police du nom (par défaut, celle du système) |

Les couleurs sont au format `0xRRGGBBAA`.
