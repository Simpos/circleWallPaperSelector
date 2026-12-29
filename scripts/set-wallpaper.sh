#!/bin/sh
# Change le fond d'écran. Appelé par circlePaper avec le chemin de l'image.
img="$1"
[ -f "$img" ] || { echo "Usage : $0 image" >&2; exit 1; }

has() { command -v "$1" >/dev/null 2>&1; }

case "$XDG_CURRENT_DESKTOP" in
  *GNOME*|*Unity*)
    uri="file://$img"
    gsettings set org.gnome.desktop.background picture-uri "$uri" &&
      gsettings set org.gnome.desktop.background picture-uri-dark "$uri"
    exit ;;
  *KDE*)
    exec plasma-apply-wallpaperimage "$img" ;;
esac

if [ -n "$WAYLAND_DISPLAY" ]; then
  if has swww; then exec swww img "$img" --transition-type grow; fi
  if has swaybg; then
    pkill -x swaybg
    swaybg -i "$img" -m fill >/dev/null 2>&1 &
    exit 0
  fi
elif has feh; then
  exec feh --bg-fill "$img"
elif has xwallpaper; then
  exec xwallpaper --zoom "$img"
elif has nitrogen; then
  exec nitrogen --set-zoom-fill --save "$img"
fi

echo "Aucun outil trouvé : installe swww ou swaybg (Wayland), feh, xwallpaper ou nitrogen (X11)" >&2
exit 1
