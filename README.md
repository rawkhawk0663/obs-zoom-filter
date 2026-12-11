# Content Zoom (mask-safe) für OBS Studio

**Deutsch** · [English below](#english)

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

## Selbst bauen

Das Projekt basiert auf dem offiziellen
[obs-plugintemplate](https://github.com/obsproject/obs-plugintemplate).
Jeder Push baut automatisch über GitHub Actions für Windows, macOS und Linux.
Ein Tag wie `1.0.1` erzeugt ein neues Release mit Installer.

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

License: GPL-2.0-or-later.
