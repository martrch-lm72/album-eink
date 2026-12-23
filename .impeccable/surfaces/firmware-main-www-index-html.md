---
version: 1
slug: "firmware-main-www-index-html"
primary_target: "firmware/main/www/index.html"
related_targets: []
---

# Surface: Album E-Ink — page du mode configuration

- Scope: firmware/main/www/index.html (galerie, ajout/conversion, terminer) + the e-paper explanation screen shown in config mode.
- Mode: Operate.
- Audience/job: the whole family, mostly at a home computer, sometimes a phone; see the photos on the frame, add, remove, then end config mode.
- Constraints: offline, one inline HTML file embedded in flash (no web fonts from the internet, no CDN), API in PRODUCT.md, keep element ids and JS behaviour.
- Physical scene: a family member at the living-room computer, day or evening lamp; the page is a black album page so the prints are the brightest thing on screen, like the real album → dark ground.

## Direction contract

THESIS: The frame's page is the family album itself: black card pages, white-bordered prints held by four photo corners, captions in white pencil. It refuses the white photo-app grid that every gallery ships.

OWN-WORLD: Album-black page #1d1c1a, darker spine bar #151412, print white #fbfaf6, pencil white #f4f1ea, glassine #d9d3c4 (translucent sheet for tool panels), oxblood #8b2f2a only for removing/ending. Titles and captions in a handwritten system face (Segoe Print / Bradley Hand / Noteworthy), all working UI text in the system sans. Prints carry black corners and a tilt under 2°. Primary actions are print-white buttons on black.

STORY: Someone opens the page, recognises the album, reads each print's number (the slideshow order), adds photos (crop, see the print as the frame will show it, send), removes one through an isolated, confirmed action, and ends with "Terminer".

FIRST VIEWPORT: Spine header: "Album E-Ink" in white pencil left, tabs Galerie / Ajouter des photos, "Terminer" oxblood outline right. Below: "Les photos du cadre" with count and storage, "Ajouter des photos" print-white button right. Then the album page: 4 prints per row on desktop (2 on phone), corners, "n° 01" pencil captions, remove control set apart under each print.

FORM: Impeccable's pick, grounded list position 1 (album à pages noires); seed:3e16d27442fd3424.

FINISH: "unreviewed and undocumented is unfinished; this build ends with the finish review, the verdict, DESIGN.md, and every shipping raster carrying its provenance"

Raises kept from the round: n° as each print's title (catalog sleeve), isolated destructive action (console), progress shown inside the print's own slot without moving the grid (split-flap).
