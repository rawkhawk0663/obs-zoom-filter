# Content Zoom (mask-safe) für OBS Studio

**Deutsch** · [English below](#english)

Zwei Werkzeuge für OBS Studio:

- **Inhalts-Zoom (maskenfest):** Filter, der den Bildinhalt zoomt, ohne die Maske zu verändern
- **Quellen-Instanz (eigene Filter):** dieselbe Kamera in jeder Szene mit anderen Filtern

### Inhalts-Zoom

Ein Filter für OBS Studio, der den **Bildinhalt** einer Quelle (z. B. einer
Kamera) hinein- oder herauszoomt, **ohne die Grösse der Quelle zu verändern**.
Filter, die danach kommen, zum Beispiel **„Bildmaske/Überblendung“**, bleiben
dadurch genau an ihrem Platz.

Typischer Fall: Die Kamera ist zu weitwinklig. Du willst reinzoomen, die
runde oder eckige Maske soll aber gleich bleiben.

![Test: Die Kreismaske bleibt gleich, nur der Inhalt zoomt](docs/test-ergebnis.png)

*Links Zoom 1.0, Mitte Zoom 2.0, rechts Zoom 0.5. Die Maske bleibt unverändert.*

## Installation (Windows)

1. Unter [**Releases**](https://github.com/rawkhawk0663/obs-zoom-filter/releases/latest)
   die Datei `obs-zoom-filter-…-windows-x64-Installer.exe` herunterladen.
2. OBS schliessen und den Installer starten.
   Windows fragt eventuell nach: *„Weitere Informationen“* → *„Trotzdem ausführen“*.
   Der Installer ist nicht digital signiert.
3. OBS starten.

Ohne Installer: die ZIP-Datei `…-windows-x64.zip` entpacken und den Ordner
`obs-zoom-filter` nach `C:\ProgramData\obs-studio\plugins\` kopieren.

macOS (`.pkg`) und Ubuntu (`.deb`) liegen ebenfalls unter Releases.

Benötigt **OBS Studio 31 oder neuer**.

## Benutzung

1. Rechtsklick auf die Kamera-Quelle → **Filter**
2. Unter **Effektfilter** mit **+** den Filter **„Inhalts-Zoom (maskenfest)“** hinzufügen
3. **Wichtig:** Den Filter in der Liste **über** die Bildmaske ziehen.
   OBS wendet Filter von oben nach unten an: zuerst Zoom, dann Maske.

| Einstellung | Bedeutung |
|---|---|
| Zoom-Faktor | 1.0 = normal, 2.0 = doppelt so gross, 0.5 = halb so gross |
| Mittelpunkt horizontal/vertikal | Welcher Bildteil im Zentrum steht (50/50 = Mitte) |
| Im Bild bleiben | Verhindert beim Reinzoomen leere Ränder |
| Ränder beim Rauszoomen | Transparent, schwarz oder Randpixel strecken |
| Glättung | Weiche Übergänge bei Änderungen (0 = sofort) |
| Zoom-Schritt pro Hotkey | Wie stark ein Hotkey-Druck zoomt (1.10 = 10 %) |

**Hotkeys:** Unter *Einstellungen → Hotkeys* gibt es für jede Quelle mit
diesem Filter „Inhalts-Zoom: Reinzoomen / Rauszoomen / Zurücksetzen“.

## Filter pro Szene: „Quellen-Instanz (eigene Filter)“

In OBS hängen Filter immer an der **Quelle**. Benutzt du dieselbe Kamera in
mehreren Szenen, wirkt jede Filteränderung in allen Szenen. Mit diesem Plugin
gibt es dafür eine neue Quelle: die **Quellen-Instanz**. Sie zeigt das Bild
einer anderen Quelle, hat aber **ihre eigene Filterliste**. Die Kamera wird
trotzdem nur einmal geöffnet.

So richtest du es ein:

1. Lege eine Szene **„Quellen“** an und füge dort deine Kamera ein. Diese
   Szene zeigst du nie live, sie dient nur als Ablage.
2. In jeder Szene, in der du die Kamera brauchst: **+** →
   **„Quellen-Instanz (eigene Filter)“** → als *Quelle* deine Kamera auswählen.
3. Filter (Zoom, Maske, Farbkorrektur …) legst du **auf die Instanz**, nicht
   auf die Kamera. Jede Szene hat so ihre eigenen Filter.

Filter auf der Original-Kamera gelten weiterhin **überall**. Das ist praktisch
für Dinge wie Farbkorrektur, die in allen Szenen gleich sein sollen.

Die Instanz zeigt nur das Bild. Den Ton der Kamera oder des Mikrofons
behältst du wie bisher in der Audio-Mischpult-Spalte.

> Tipp: Willst du einen Filter auf **alles** in einer Szene legen, geht das
> schon ohne Plugin: Rechtsklick auf die Szene in der Liste „Szenen“ → **Filter**.

## Selbst bauen

Das Projekt basiert auf dem offiziellen
[obs-plugintemplate](https://github.com/obsproject/obs-plugintemplate).
Jeder Push baut automatisch über GitHub Actions für Windows, macOS und Linux.
Für ein neues Release die Versionsnummer in `buildspec.json` erhöhen und auf
`main` pushen: Das Release mit Installer wird dann automatisch erstellt.

Lokal unter Windows (Visual Studio 2022, CMake 3.28+):

```bash
cmake --preset windows-x64
```

```bash
cmake --build --preset windows-x64
```

## Lizenz

GPL-2.0 oder neuer, siehe [LICENSE](LICENSE). Du darfst das Plugin frei
benutzen, verändern und weitergeben.

---

<a name="english"></a>
## English

An OBS Studio filter that zooms the **content** of a source (e.g. a camera) in
or out **without changing the size of the source**. Filters below it, such as
**Image Mask/Blend**, stay exactly where they are.

**Install (Windows):** download the `…-windows-x64-Installer.exe` from
[Releases](https://github.com/rawkhawk0663/obs-zoom-filter/releases/latest),
close OBS and run it. macOS and Ubuntu packages are on the same page.
Requires OBS Studio 31 or newer.

**Usage:** add the effect filter **“Content Zoom (mask-safe)”** to your source
and drag it **above** the image mask in the filter list. Settings: zoom
factor, center X/Y, stay inside the image, edge mode for zooming out,
smoothing, and hotkeys for zoom in, zoom out and reset.

**Per-scene filters:** add the source **“Source Instance (own filters)”**,
pick your camera as its source and put filters on the instance. Each scene can
have its own instance with its own filters, while the camera is opened only
once. Filters on the original source still apply everywhere.

License: GPL-2.0-or-later.
