# Album E-Ink

*Open-source firmware and web tools that turn the Waveshare ESP32-S3-PhotoPainter
(7.3" six-colour Spectra E6 e-paper) into a family photo frame: automatic slideshow,
Wi-Fi hotspot with a web album to add, remove and convert photos, all offline.
The user interface is in French.*

Album E-Ink remplace le firmware d'origine du cadre **Waveshare ESP32-S3-PhotoPainter 7.3" E6**
(écran e-paper 6 couleurs, 800×480). Le cadre affiche les photos de sa carte SD les unes après
les autres. Pour en ajouter ou en retirer, il ouvre son propre Wi-Fi et sert une page web
« album » depuis sa mémoire : pas de cloud, pas d'appli, pas de compte, les photos ne quittent
pas la maison.

![Écran du cadre en mode configuration](docs/ecran-configuration.png)

## Ce que fait le cadre

- **Diaporama** : une nouvelle photo toutes les 10 min, 30 min, 1 h, 3 h ou une fois par jour,
  avec une **pause la nuit** facultative (horloge PCF85063 de la carte, heure de Paris).
  Entre deux photos, le cadre est en veille profonde.
- **Appui court sur BOOT** (ou KEY) : photo suivante tout de suite.
- **BOOT maintenu 5 s** : mode configuration. Le cadre crée le Wi-Fi « Album E-Ink »
  (mot de passe `albumeink`), affiche l'écran d'explications ci-dessus et sert la page
  `http://192.168.4.1` (elle s'ouvre souvent toute seule : portail captif).
- **Fin du mode configuration** : BOOT maintenu 2 s, bouton « Terminer » de la page,
  ou 15 minutes sans activité.

## La page de l'album

- **Galerie** : les photos du cadre comme des tirages dans un album à pages noires, numérotés
  dans l'ordre de passage, avec les couleurs simulées de l'encre ; « Retirer » sous chaque photo.
- **Ajouter des photos** : les BMP déjà au format partent tels quels ; les JPEG/PNG passent par
  le convertisseur intégré (recadrage, couleurs, styles Photo / Cartoon / Peinture / Pop art,
  tramage Floyd–Steinberg, Atkinson…, aperçu fidèle à l'écran). En lot, « Convertir et envoyer
  tout » convertit et envoie toutes les photos d'un coup, avec la progression de chacune.
- **Mélanger l'ordre** : tire au sort l'ordre de passage (enregistré sur la carte SD).
- **Réglages** : intervalle, pause de nuit, autonomie estimée sur batterie ; la page met
  l'horloge du cadre à l'heure à chaque connexion.

## Matériel

- Waveshare ESP32-S3-PhotoPainter 7.3" E6 (ESP32-S3, 16 Mo de flash, 8 Mo de PSRAM octale,
  AXP2101, PCF85063, lecteur microSD).
- Une carte microSD en FAT32. Les photos vont dans `06_user_Foundation_img/` (le même dossier
  que le mode 1 du firmware d'origine : la carte reste compatible).
- Facultatif : une batterie lithium 3,7 V (environ 1500 mAh, connecteur MX1.25).

## Compiler et installer

Il faut **ESP-IDF v5.5.1** ([guide d'installation](https://docs.espressif.com/projects/esp-idf/en/v5.5.1/esp32s3/get-started/)).

1. Optionnel : changez le nom et le mot de passe du Wi-Fi dans
   [`firmware/main/album_config.h`](firmware/main/album_config.h), puis redessinez l'écran
   d'explications (il faut Python avec Pillow et les polices Noto) :
   ```bash
   python3 firmware/tools/make_screens.py
   ```
2. Branchez le cadre en USB-C. S'il dort, réveillez-le en maintenant BOOT 5 s
   (le mode configuration le garde éveillé), ou passez en mode téléchargement :
   BOOT enfoncé, un appui sur PWR, relâchez BOOT.
3. **Sauvegardez d'abord le firmware d'origine** (16 Mo, environ 4 minutes) :
   ```bash
   python -m esptool --chip esp32s3 -p /dev/ttyACM0 read_flash 0 0x1000000 photopainter-origine.bin
   ```
4. Compilez et flashez :
   ```bash
   cd firmware
   idf.py set-target esp32s3
   idf.py -p /dev/ttyACM0 flash
   ```

Pour revenir au firmware d'origine :
`python -m esptool --chip esp32s3 -p /dev/ttyACM0 write_flash 0 photopainter-origine.bin`.

Sous Linux, si le port est refusé : `sudo usermod -aG dialout $USER` (puis reconnexion),
ou ponctuellement `sudo chmod a+rw /dev/ttyACM0`.

## Le contenu du dépôt

| Chemin | Rôle |
|---|---|
| `firmware/` | le firmware ESP-IDF (diaporama, veille, Wi-Fi, serveur web, horloge) |
| `firmware/main/www/index.html` | la page de l'album, un seul fichier hors ligne, compressé dans la flash à la compilation |
| `firmware/tools/make_screens.py` | dessine les écrans e-paper du cadre (`main/assets/*.bin`) |
| `firmware/tools/mock_server.py` | faux cadre pour travailler sur la page sans le matériel : `python3 firmware/tools/mock_server.py 8765` |
| `docs/demo/` | démo en ligne : la page du cadre avec un faux cadre dans le navigateur, générée par `python3 docs/tools/make_demo.py` |
| `index.html` | le convertisseur seul, à ouvrir dans un navigateur, pour préparer des BMP sans le cadre |
| `convert.py` | le même convertisseur en ligne de commande (Pillow) : `python3 convert.py --paysage sortie/ photo1.jpg photo2.jpg` |

## Détails techniques

- Format des photos : BMP 24 bits non compressé, 800×480 (ou 480×800, affiché tourné d'un quart
  de tour), avec les six couleurs pures noir, blanc, jaune, rouge, bleu, vert. Toute autre
  couleur est ramenée à la plus proche.
- L'écran est monté à l'envers sur la carte : le firmware dessine avec une rotation de 180°.
- API du mode configuration : `GET /api/list`, `GET /photos/<nom>`, `GET /thumbs/<nom>.jpg`,
  `POST /api/upload?name=`, `POST /api/thumb?name=`, `POST /api/delete?name=`,
  `POST /api/shuffle`, `GET|POST /api/settings`, `POST /api/time?t=`, `POST /api/exit`.
- Les vignettes sont fabriquées par le navigateur et rangées dans `album_miniatures/` sur la
  carte ; l'ordre de passage est dans `album_ordre.txt`.

## Crédits et licences

Album E-Ink est sous licence MIT (voir [LICENSE](LICENSE)). Il reprend des pilotes de la démo
Waveshare ESP32-S3-PhotoPainter (MIT), XPowersLib de Lewis He (MIT), le serveur DNS des exemples
ESP-IDF (CC0) ; la page embarque la police Kalam (SIL OFL 1.1) et les écrans sont dessinés avec
Noto (SIL OFL 1.1).

Projet indépendant, sans lien avec Waveshare ni Espressif. Installer un autre firmware se fait à
vos risques : gardez la sauvegarde du firmware d'origine.
