# Product

<!-- impeccable:product-schema 1 -->

## Platform

web

## Users

The whole household of one family, including people who are not comfortable with technology (grandparents, teenagers, a partner). They open the frame's own page to look at which photos are on the frame, add new ones and remove old ones. Most often from a computer at home, sorting photos calmly; sometimes from a phone.

## Product Purpose

"Album E-Ink" is a 7.3" six-colour e-paper photo frame (Waveshare ESP32-S3-PhotoPainter) running a custom firmware. It shows the next photo on a schedule set in the page (10 minutes to once a day, optional night pause). Holding BOOT 5 s opens a configuration mode: the frame creates its own Wi-Fi hotspot and serves a web page from its flash memory. That page is the product surface: see the photos stored on the frame's SD card, delete some, and add new ones, either as ready-made BMP files or by cropping and converting any photo in the browser (dithering to the frame's 6 colours). Success: anyone in the family can add a photo to the frame without help, and sees beforehand how it will look on the e-paper.

## Positioning

The photos never leave the house: no cloud, no app, no account. The frame is its own server, and the conversion to the six e-paper inks happens in the visitor's browser, with an honest preview of the coarse dithered result.

## Operating Context

- Page served by the ESP32-S3 over its own hotspot (192.168.4.1), fully offline: no CDN, no web fonts from the internet, everything inline in one HTML file embedded in flash (keep it small, tens of kB).
- Config mode ends from the page ("Terminer"), by holding BOOT 2 s on the frame, or after inactivity; while it is on, the e-paper shows an explanation screen.
- Photos: 800×480 (or 480×800) 24-bit BMP, pure palette black/white/yellow/red/blue/green, folder 06_user_Foundation_img on the SD card. The family prefers landscape.

## Capabilities and Constraints

- API (firmware): GET /api/list, GET /photos/<name>, GET /thumbs/<name>.jpg, POST /api/upload?name=, POST /api/thumb?name=, POST /api/delete?name=, POST /api/shuffle, GET|POST /api/settings, POST /api/time?t=, POST /api/exit.
- Converter features to keep: crop/zoom/rotate/mirror, exposure/contrast/gamma/saturation/sharpness, styles (Photo, Cartoon, Peinture, Pop art), dithering algorithm and diffusion, editable measured palette, simulated e-paper preview, download BMP/PNG.
- Upload over the hotspot is slow (~1.1 MB per photo): progress must be visible.
- Order: alphabetical until "Mélanger l'ordre" saves a shuffled order on the card; new photos go last.

## Brand Commitments

- Product name: "Album E-Ink" (also the default Wi-Fi name, set in firmware/main/album_config.h).
- UI language: French.
- The user asked for an impactful, craft ("artisanal") feel that puts forward the image of a family photo frame.

## Evidence on Hand

- Local test photos may live in export/ (git-ignored, never published).
- No logo or brand assets exist.

## Product Principles

1. Anyone in the family can do it alone: one obvious action per screen, plain words.
2. Show the truth of the e-paper: previews look like the frame, not like the original photo.
3. The photos are the heroes; the interface stays out of their way.
4. Nothing leaves the house: offline, local, no account.

## Accessibility & Inclusion

Older family members: large readable text, big touch/click targets, strong contrast, no gesture-only controls.
