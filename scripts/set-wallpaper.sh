#!/bin/sh
# Change le fond d'écran. Appelé par circlePaper avec le chemin de l'image.
#
# Usage : set-wallpaper.sh [outil] image
#   outil : hyprpaper, swww, swaybg, feh, xwallpaper, nitrogen, gnome ou kde
#           (détecté automatiquement s'il n'est pas donné)

tool=""
if [ $# -ge 2 ]; then tool="$1"; shift; fi
img="$1"
[ -f "$img" ] || { echo "Usage : $0 [outil] image" >&2; exit 1; }

has() { command -v "$1" >/dev/null 2>&1; }
running() { pgrep -x "$1" >/dev/null 2>&1; }

# Envoie une image à hyprpaper pour un écran. hyprctl peut échouer avec un code 0 : on lit aussi sa réponse.
hyprpaper_set() {
  answer=$(hyprctl hyprpaper wallpaper "$1,$2" 2>&1) || return 1
  case "$answer" in ""|ok) return 0 ;; *) return 1 ;; esac
}

set_hyprpaper() {
  has hyprctl || { echo "hyprctl introuvable" >&2; return 1; }

  if ! running hyprpaper; then
    has hyprpaper || { echo "hyprpaper n'est pas installé" >&2; return 1; }
    setsid hyprpaper >/dev/null 2>&1 &
    sleep 1
  fi

  monitors=$(hyprctl monitors | awk '/^Monitor / { print $2 }')
  [ -n "$monitors" ] || { echo "Aucun écran trouvé avec hyprctl monitors" >&2; return 1; }

  # Une virgule sépare les arguments de hyprpaper : on passe alors par un lien au nom simple
  path="$img"
  link=""
  case "$img" in
    *,*)
      link="${XDG_RUNTIME_DIR:-/tmp}/circlepaper-$$"
      ln -s "$img" "$link" && path="$link" ;;
  esac

  status=0
  preloaded=""
  for monitor in $monitors; do
    hyprpaper_set "$monitor" "$path" && continue
    # Avant hyprpaper 0.8, l'image doit d'abord être préchargée (et la virgule ne pose pas problème)
    case "$answer" in
      *preload*)
        hyprctl hyprpaper preload "$img" >/dev/null 2>&1
        preloaded=1
        hyprpaper_set "$monitor" "$img" && continue ;;
    esac
    echo "hyprpaper ($monitor) : $answer" >&2
    status=1
  done
  if [ -n "$preloaded" ]; then hyprctl hyprpaper unload unused >/dev/null 2>&1; fi
  if [ -n "$link" ]; then rm -f "$link"; fi
  return $status
}

detect() {
  case "$XDG_CURRENT_DESKTOP" in
    *GNOME*|*Unity*) echo gnome; return ;;
    *KDE*) echo kde; return ;;
  esac
  if [ -n "$HYPRLAND_INSTANCE_SIGNATURE" ] && running hyprpaper; then echo hyprpaper
  elif [ -n "$WAYLAND_DISPLAY" ]; then
    if running swww-daemon; then echo swww
    elif [ -n "$HYPRLAND_INSTANCE_SIGNATURE" ] && has hyprpaper; then echo hyprpaper
    elif has swww; then echo swww
    elif has swaybg; then echo swaybg
    fi
  elif has feh; then echo feh
  elif has xwallpaper; then echo xwallpaper
  elif has nitrogen; then echo nitrogen
  fi
}

[ -n "$tool" ] || tool=$(detect)

case "$tool" in
  hyprpaper) set_hyprpaper ;;
  swww) swww img "$img" --transition-type grow ;;
  swaybg)
    pkill -x swaybg
    setsid swaybg -i "$img" -m fill >/dev/null 2>&1 & ;;
  feh) feh --bg-fill "$img" ;;
  xwallpaper) xwallpaper --zoom "$img" ;;
  nitrogen) nitrogen --set-zoom-fill --save "$img" ;;
  gnome)
    gsettings set org.gnome.desktop.background picture-uri "file://$img" &&
      gsettings set org.gnome.desktop.background picture-uri-dark "file://$img" ;;
  kde) plasma-apply-wallpaperimage "$img" ;;
  "")
    echo "Aucun outil trouvé : installe hyprpaper, swww ou swaybg (Wayland), feh, xwallpaper ou nitrogen (X11)" >&2
    exit 1 ;;
  *) echo "Outil inconnu : $tool" >&2; exit 1 ;;
esac
