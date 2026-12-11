# Mathe-Abenteuer 3.0

https://dykhoffmarco-cpu.github.io/Mathe-Abenteuer/

## Dateien
- `src/main.cpp` – Rechenlogik in C++ für WebAssembly.
- `index.html` – responsive Spieloberfläche.
- `.github/workflows/main.yml` – automatischer Build und GitHub-Pages-Deploy.

## Einbau in dein bestehendes Repository
1. `src/main.cpp` ersetzen.
2. `index.html` im Hauptverzeichnis ersetzen.
3. `.github/workflows/main.yml` anlegen/ersetzen.
4. Alte konkurrierende Deploy-Workflows (z. B. `deploy.yml`) deaktivieren oder entfernen, damit nicht zwei Workflows gleichzeitig Pages veröffentlichen.
5. In GitHub unter **Settings → Pages → Build and deployment** als Source **GitHub Actions** wählen.
6. Änderungen auf `main` hochladen und unter **Actions** den Build kontrollieren.

Es wird kein `main()` benötigt: Emscripten exportiert die C-API-Funktionen ausdrücklich. Es wird kein `EM_ASM` verwendet.
Spielstände werden über `localStorage` im jeweiligen Browser gespeichert.
