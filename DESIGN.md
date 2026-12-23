---
name: Album E-Ink
description: Free firmware that turns a six-colour e-paper panel into an offline family photo frame, printed as a six-ink risograph zine.
colors:
  ink-black: "#1c1c1e"
  ink-white: "#e6e6de"
  ink-yellow: "#e8d228"
  ink-red: "#aa1e1c"
  ink-blue: "#284a9e"
  ink-green: "#30643e"
  paper: "#f1f2ef"
  sheet: "#fbfbf7"
  ink-soft: "#4a4a4c"
  red-lift: "#bb2421"
  yellow-lift: "#f2df4a"
typography:
  display:
    fontFamily: "Bricolage, Trebuchet MS, sans-serif"
    fontSize: "clamp(64px, 10.4vw, 168px)"
    fontWeight: 800
    lineHeight: 0.84
    letterSpacing: "-0.05em"
    fontVariation: "'wdth' 75"
  headline:
    fontFamily: "Bricolage, Trebuchet MS, sans-serif"
    fontSize: "clamp(46px, 7vw, 112px)"
    fontWeight: 800
    lineHeight: 0.92
    letterSpacing: "-0.04em"
    fontVariation: "'wdth' 80"
  hook:
    fontFamily: "Bricolage, Trebuchet MS, sans-serif"
    fontSize: "clamp(24px, 2.3vw, 36px)"
    fontWeight: 700
    lineHeight: 1.08
    letterSpacing: "-0.02em"
  title:
    fontFamily: "Bricolage, Trebuchet MS, sans-serif"
    fontSize: "clamp(24px, 2vw, 32px)"
    fontWeight: 800
    lineHeight: 1.02
    letterSpacing: "-0.02em"
  lede:
    fontFamily: "Bricolage, Trebuchet MS, sans-serif"
    fontSize: "clamp(20px, 1.5vw, 25px)"
    fontWeight: 500
    lineHeight: 1.42
  body:
    fontFamily: "Bricolage, Trebuchet MS, sans-serif"
    fontSize: "clamp(17px, 1.05vw + 12px, 20px)"
    fontWeight: 400
    lineHeight: 1.55
  app-title:
    fontFamily: "Bricolage, Trebuchet MS, system-ui, sans-serif"
    fontSize: "46px"
    fontWeight: 800
    lineHeight: 1
    letterSpacing: "-0.04em"
  app-body:
    fontFamily: "Bricolage, Trebuchet MS, system-ui, sans-serif"
    fontSize: "16px"
    fontWeight: 400
    lineHeight: 1.5
    fontFeature: "'tnum'"
  label:
    fontFamily: "Bricolage, Trebuchet MS, sans-serif"
    fontSize: "0.78em"
    fontWeight: 650
    lineHeight: 1.2
    letterSpacing: "0.08em"
  mono:
    fontFamily: "ui-monospace, SFMono-Regular, DejaVu Sans Mono, Menlo, monospace"
    fontSize: "0.82em"
    fontWeight: 400
    lineHeight: 1.5
rounded:
  none: "0px"
  ink: "2px"
  bezel: "3px"
  round: "50%"
spacing:
  gutter: "clamp(20px, 5vw, 72px)"
  spread: "clamp(72px, 11vw, 148px)"
  app-gutter: "32px"
  card: "20px"
  gallery-row: "56px"
  gallery-col: "40px"
components:
  button-ink:
    backgroundColor: "{colors.ink-red}"
    textColor: "{colors.paper}"
    rounded: "{rounded.ink}"
    padding: ".72em 1.25em .78em"
  button-ink-hover:
    backgroundColor: "{colors.red-lift}"
  button-yellow:
    backgroundColor: "{colors.ink-yellow}"
    textColor: "{colors.ink-black}"
    rounded: "{rounded.ink}"
  button-yellow-hover:
    backgroundColor: "{colors.yellow-lift}"
  button-outline:
    backgroundColor: "{colors.paper}"
    textColor: "{colors.ink-black}"
    rounded: "{rounded.ink}"
    padding: "10px 18px"
    height: "44px"
  tab-active:
    backgroundColor: "{colors.ink-black}"
    textColor: "{colors.ink-yellow}"
    rounded: "{rounded.ink}"
  input:
    backgroundColor: "{colors.sheet}"
    textColor: "{colors.ink-black}"
    rounded: "{rounded.ink}"
    padding: "8px 10px"
    height: "44px"
  print:
    backgroundColor: "{colors.sheet}"
    rounded: "{rounded.none}"
    padding: "10px 10px 0"
  coupon:
    backgroundColor: "{colors.paper}"
    rounded: "{rounded.none}"
    padding: "clamp(22px, 3.5vw, 48px)"
  command:
    backgroundColor: "{colors.ink-black}"
    textColor: "{colors.paper}"
    typography: "{typography.mono}"
    rounded: "{rounded.ink}"
    padding: "14px 16px"
---

# Design System: Album E-Ink

## Overview

**Creative North Star: "The Six-Ink Riso Zine"**

Every surface of Album E-Ink is printed, not lit. The project page, the frame's own album web page and the e-paper screens the frame draws itself are all pulls of one risograph fanzine whose only inks are the six the panel can physically show: black, white, yellow, red, blue, green, at their measured values. Colour comes from ink on stock, never from glows, gradients or glass. Whole spreads change paper stock (sunflower yellow cover, white riso paper, a blue, red or green ink flood), and a picture is always a dot-dithered plate, the same truth the frame shows.

The print process stays visible on purpose: headings are overprinted with a second, slightly misregistered pull of the same words; halftone dot fields bleed off the edges of the cover; a fine paper grain multiplies over everything; photos are mounted prints held by yellow tape strips and tilted a degree or so off square; the install commands sit inside a dashed cut-out coupon. One typeface, Bricolage Grotesque, does all the talking from hairline captions to 800-weight titles condensed on its width axis.

The world refuses the dark maker hero with a product shot over three feature cards, and refuses anything that makes the e-paper look nicer than it is.

**Key Characteristics:**
- Six measured inks on a near-white riso paper, nothing else.
- Overprinted, misregistered headings in a second ink.
- Halftone dot fields and paper grain as the only texture.
- Mounted prints with yellow tape, tilted, with soft paper drop shadows.
- Flat ink blocks for actions, 2px corners, 2px black rules.
- One family, Bricolage Grotesque; mono only for shell commands.

## Colors

A six-drum riso palette: each ink is the colour the panel measures, printed flat on paper, overprinted with multiply where two pulls meet.

### Primary
- **Riso Red** (#aa1e1c): the action ink. Primary buttons, the misregistered second pull on cover titles, step numerals in the coupon, focus rings, the "now showing" sticker, the manifesto flood.
- **Riso Blue** (#284a9e): the name ink. The « Album E-Ink » wordmark and cover title, upload progress fills, the frame-gestures flood spread.

### Secondary
- **Sunflower Yellow** (#e8d228): the cover stock and the tape. The cover spread, the album's sticky header and send bar, tape strips (at 78-80% alpha, multiply), selected options, text on black, copy buttons.

### Tertiary
- **Riso Green** (#30643e): the hardware flood spread and the "sent" state in the upload queue. Used sparingly.

### Neutral
- **Drum Black** (#1c1c1e): body ink, 2px rules, borders, the command block, the colophon stock, active tabs.
- **Panel White** (#e6e6de): the e-paper's own white, used only as the plate behind dithered images and empty image wells, so a preview reads like the panel.
- **Riso Paper** (#f1f2ef): the default page stock and text colour on floods.
- **Mount Sheet** (#fbfbf7): the brighter sheet of a mounted print, the frame bezel, form fields.
- **Soft Ink** (#4a4a4c): secondary text in the album UI (notes, estimates, ledes).
- **Red Lift** (#bb2421) and **Yellow Lift** (#f2df4a): hover tones of the red and yellow ink blocks.

### Named Rules
**The Six Drums Rule.** Every hue on any surface is one of the six measured inks; paper, sheet and soft ink are the only additions. If a colour cannot be named as a drum, it does not belong.

**The Honest Plate Rule.** Dithered previews sit on Panel White (#e6e6de) and render `image-rendering: pixelated`; never smooth, sharpen or brighten them beyond what the frame will show.

**The One Flood Per Spread Rule.** A spread is either paper or one full-bleed ink flood (yellow, blue, red, green, black); text on a flood is paper, accents on a flood are yellow.

## Typography

**Display, Body and Label Font:** Bricolage Grotesque (variable, weight 200-800, width axis), fallback Trebuchet MS, sans-serif. Self-hosted woff2 on the page; embedded as base64 in the album UI because the hotspot is offline; read by Pillow for the e-paper screens.
**Mono Font:** ui-monospace stack, only inside shell command blocks.

Bricolage carries the whole voice: condensed (wdth 75-80) and extra-bold for titles that feel stamped, normal width and regular weight for reading text.

### Hierarchy
- **Display** (800, clamp(64px, 10.4vw, 168px), line-height 0.84, -0.05em, wdth 75): cover title, manifesto line, colophon masthead only.
- **Headline** (800, clamp(46px, 7vw, 112px), 0.92, -0.04em, wdth 80): one per spread, always overprinted.
- **Hook** (700, clamp(24px, 2.3vw, 36px), 1.08, max 18ch): the one-line promise under the cover title.
- **Title** (800, clamp(24px, 2vw, 32px), 1.02, -0.02em): item heads in lists and steps.
- **Lede** (500, clamp(20px, 1.5vw, 25px), 1.42, max 40ch): the paragraph that opens a spread.
- **Body** (400, clamp(17px, 1.05vw + 12px, 20px), 1.55, max 62ch).
- **App Title / App Body** (800 46px / 400 16px, tabular numerals): the album UI's section titles and text; its header wordmark is 800 36px.
- **Label** (650-750, ~0.72-0.78em, uppercase, +0.06-0.08em): drum names, compare tags, meta lines, colophon column heads, the "now showing" sticker.

### Named Rules
**The One Family Rule.** Only Bricolage Grotesque; mono is allowed in command blocks and nowhere else.

## Layout

The page is a stack of full-bleed spreads, each a single stock or flood, with content held in a 1360px wrap and a fluid gutter (clamp(20px, 5vw, 72px)) and spread padding (clamp(72px, 11vw, 148px)). Inside a spread, two asymmetric columns (for example 0.8fr / 1.35fr, 1.5fr / 0.9fr) with clamp(32px, 5vw, 80px) gaps collapse to one column between 820px and 980px. The album UI is a 1240px column with 32px gutters (14px under 600px), a sticky yellow header band and a sticky yellow send bar, and a gallery grid of mounted prints (auto-fill, min 220px, 56px rows by 40px columns, leaving room for tape and tilt). Breakpoints in use: 600px, 760px, 820px, 900px, 980px (page) and 600px, 1000px (album).

## Elevation & Depth

Depth is paper on paper: the surface is flat ink, and only physical objects (mounted prints, the frame bezel, staples, the loupe) cast soft, low, warm drop shadows as if lying on the table. Shadows always sit under a slight rotation (-1.4deg to 1.3deg).

**Shadow Vocabulary:**
- **Bezel** (`0 1px 0 rgba(28,28,30,.12), 0 18px 40px -14px rgba(60,40,0,.45), 0 4px 10px -4px rgba(60,40,0,.3)`): the frame on the yellow cover.
- **Pasted print** (`0 26px 50px -22px rgba(0,0,0,.6)`): large mounted screenshots on the page.
- **Gallery print** (`0 14px 26px -14px rgba(28,28,30,.55)`): photos in the album UI; the workshop preview uses `0 16px 30px -14px` of the same.
- **Staple** (`1px 2px 2px rgba(28,28,30,.3)`): staples on the cover fold.

### Named Rules
**The Flat Ink Rule.** Buttons, tabs, fields, cards and bands have no shadow. Only an object that could be lifted off the page casts one.

## Shapes

Corners are nearly square: 2px on ink blocks, buttons, toggles and fields; 0 on cards, sheets, coupons and prints; 3px on the frame bezel and key caps; full circles only for the loupe and the compare handle. Borders are 2px Drum Black (1.5px on small swatches and tags, 3px on the coupon and the album header and send bar). The dashed 3px border is reserved for cut-out zones: the install coupon, the upload queue, the empty album, the drop stage.

## Components

### Buttons
Flat ink blocks with no shadow and 2px corners.
- **Ink button** (Riso Red, paper text, weight 750, .72em 1.25em padding): the primary action. Hover lifts 2px (`translateY(-2px)`, 0.35s ease-out-expo) and brightens; active presses down 1px.
- **Yellow button**: the same block in yellow with black text on dark floods (hardware spread) and as the copy button of a command block.
- **Outline button** (album UI: paper ground, 2px black border, 700 15px, min-height 44px): secondary actions; hover turns the ground white and nudges up-left 1px. Primary album actions fill red.
- **Danger** (album): red outline that floods red on hover.
- Disabled: 40% opacity, no movement.

### Toggles and tabs
Black outline group; the pressed state fills Drum Black with yellow text (FR/EN toggle, album tabs). Option rows in settings fill yellow with a black border when checked.

### Inputs
Sheet ground, 2px black border, 2px corners, min-height 44px; range sliders take red accent, checkboxes black.

### Mounted print (signature)
A sheet with 2px black border and 10px mat, tilted by a repeating -1.2/0.8/-0.4/1.3deg cycle, two yellow tape strips (74x24px, multiply) across the top edge, a soft paper shadow. Hover straightens it and lifts 3px. The current photo wears a red uppercase "now showing" sticker; uploads show a blue progress bar.

### Overprinted heading (signature)
The heading text duplicated in a second ink (`data-pull`), offset 2-4px, multiply blend, at 35-100% opacity; red over blue on the cover, yellow under black on paper spreads, yellow on blue flood.

### Coupon
3px dashed black border with scissors, red numerals (800, clamp(34px, 3.4vw, 52px)) counting the steps, black command blocks with yellow prompt and yellow copy button.

### E-paper screens
Drawn at 800x480 in the six pure panel indices: yellow cover stock, a red halftone field in the corner, the SSID in blue over a red pull offset 4px/3px, a white dashed coupon for steps with red numerals, a black footer band with yellow then white text.

## Do's and Don'ts

### Do:
- **Do** use only the six measured inks (#1c1c1e, #e6e6de, #e8d228, #aa1e1c, #284a9e, #30643e) plus Riso Paper (#f1f2ef), Mount Sheet (#fbfbf7) and Soft Ink (#4a4a4c).
- **Do** overprint every spread headline with a misregistered second pull in another ink, multiply blend.
- **Do** show photos as dithered plates on Panel White with `image-rendering: pixelated`.
- **Do** mount photos as tilted prints with yellow tape strips and a soft paper shadow.
- **Do** keep touch targets at least 44px and body text at 16px or more in the album UI.
- **Do** keep the album UI self-contained: embedded font, inline SVG icons, no network.

### Don't:
- **Don't** add a dark hero with a product shot over three feature cards.
- **Don't** use colour-wash gradients, glows, glassmorphism or any hue outside the six drums; gradients exist only as halftone dot geometry, fade masks and the staple's metal.
- **Don't** put shadows on buttons, fields, cards or bands, and never a hard offset shadow.
- **Don't** add a second typeface; mono only inside command blocks.
- **Don't** round corners beyond 3px except the loupe and compare handle.
- **Don't** put a small uppercase label above a heading; labels live on drums, tags, stickers and meta lines only.
