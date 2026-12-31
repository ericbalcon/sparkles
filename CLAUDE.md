# diamondRain: règles du dépôt

Reverb d'Eric Tripper (AU + VST3 Mac, VST3 Windows), JUCE 8.0.15, façade HTML dans une WebView. Pas de version autonome.

## Architecture
- Le son vient uniquement de `engine/DiamondEngine.h`. Jamais de Web Audio dans le plugin. Ni allocation ni verrou dans `process()`.
- La même `src/index.html` sert au navigateur (`tools/build.sh`) et au plugin (`tools/build-plugin-ui.js`, qui ajoute `bridge.js`, `plugin.css`, `errors.js` et les polices). `plugin/Resources/ui.html` est généré, ne pas le modifier.
- Un réglage existe à trois endroits, même ordre, mêmes courbes : `dr::Params`, `P` dans `src/index.html`, `plugin/Source/Params.h`. Ne jamais changer un identifiant après publication.
- La page dit `hello`, reçoit `restore`, et n'envoie rien avant.
- Presets utilisateur : `Documents/TripperMusic/diamondRain/Presets/`. Erreurs de la page : `ui-errors.txt` à côté.

## Goûts d'Eric
- Métal noir sobre, vumètres à aiguille rétroéclairés vert fluo. Pas de rose, aucun diamant dessiné, aucun cadre de focus.
- Les presets d'usine ne doivent rien avoir à voir entre eux. Après un changement DSP : `tools/presets.js` et `tools/harsh.js`.
- Manuel et interface en ANGLAIS. Refaire le manuel après tout changement de réglage ou de preset.

## Mac (Mac d'Eric : Intel, macOS Catalina 10.15.7)
- Cible 10.13 (jamais 11), universel arm64 + x86_64, runner `macos-15`.
- Ne jamais effacer les caches Audio Unit. Incrémenter `VERSION` dans `plugin/CMakeLists.txt` à chaque livraison.
- Vieux WebKit : pas de `color-mix`, `:has`, `?.`, `??`, `aspect-ratio`, `gap` sur flexbox, ni de bloc nu autour du script. `tools/build-plugin-ui.js` refuse ces écritures.
- Codes AU `aufx Dmdr Etrp` : ne jamais les changer.
- La CI doit passer : universel, macOS minimum, codesign, installation du `.pkg`, HostTest, auval natif et Rosetta, pluginval 5 (VST3, AU, Windows).

## Livraison
Incrémenter VERSION, pousser, puis Releases > Draft a new release > tag `vX.Y.Z` > Publish : le workflow joint les zips.
