# Project Eden · 0.2.0 — The First Island

Prywatny prototyp UE 5.9 dla Windows. Pierwszą wyspę można oglądać z góry i z bliska. Mapa ładuje teren, zabudowania i punkty drzew z lokalnej instalacji Black & White. Scena nie zawiera kampanii, mieszkańców ani symulacji chowańca.

## Start

Na przygotowanym komputerze uruchom **Play.cmd**. Otwiera wersję Development w oknie 1600 × 900. Do widoku pełnoekranowego służy Alt+Enter. Plik wykonywalny musi pozostać obok pozostałych katalogów buildu.

| Klawisze | Działanie |
|---|---|
| WASD lub przeciągnięcie środkowym przyciskiem | Przesuwanie punktu obserwacji |
| Lewy Shift | Szybszy ruch klawiaturą |
| Prawy przycisk i ruch myszy | Obrót i nachylenie |
| Q / E, R / F | Obrót, nachylenie |
| Kółko, Page Up / Page Down | Zmiana odległości |
| 1 / 2 / 3 / 4 | Zatoka, wioska, panorama, dolina palm |
| 6 | Powrót do kadru nauki przesuwania widoku (Drag) |
| 5 | Ustaw widok na obiekt i włącz dłoń |
| H | Włącz lub wyłącz tryb dłoni |
| Ruch myszy w trybie dłoni | Przesuń biały znacznik. Złoty pierścień wskazuje wybrany obiekt |
| Przytrzymany LPM | Podnieś głaz lub zabawkę. Przenieś myszą albo WASD |
| Kółko podczas chwytu | Zmień wysokość nad ziemią w zakresie 0,2–8 m |
| Puszczenie LPM | Po zatrzymaniu upuść, po szybkim ruchu myszą rzuć w kierunku gestu |
| Spacja podczas chwytu | Rzuć do przodu zgodnie z kierunkiem kamery |
| Backspace | Przywróć początkowe pozycje wszystkich przenoszonych obiektów |
| Esc | Wyjście z gry |

Dłoń wybiera najbliższy dostępny obiekt w promieniu 5 m od białego znacznika. Złote punkty pokazują przybliżony tor rzutu spacją, zielone tor rzutu gestem. Podgląd pomija opór i przeszkody. Po kontakcie z wodą obiekt wraca na swoje miejsce. Zmiany dotyczą tylko bieżącej sesji.

Domyślnie teren zachowuje płaszczyzny z LND. Uruchomienie `Play.cmd -EdenSmooth` włącza łagodniejsze przejścia między węzłami. [Zakres zgodności z Land1](Docs/Fidelity.md).

### Pierwszy rzut

Naciśnij **5**, przytrzymaj **LPM** i zaczekaj, aż głaz uniesie się nad ziemią. Naciśnij **spację**, obserwuj lot, a następnie naciśnij **Backspace**, żeby powtórzyć próbę. Przy rzucie myszą puść LPM jeszcze podczas zamachu. Żeby położyć przedmiot delikatnie, obniż go kółkiem i zatrzymaj mysz na pół sekundy przed puszczeniem.

## Po sklonowaniu

Repozytorium zawiera kod i generatory. Wymaga zgodnej rewizji Complete Collection, w tym Scripts/Quests/challenge.chl. Szczegóły w [instrukcji budowania](Docs/Build.md).

```powershell
git lfs install --local
.\Tools\Eden.ps1 Prepare
.\Tools\Eden.ps1 Test
.\Tools\Eden.ps1 Editor
```

W edytorze wybierz Play. Po zamknięciu edytora wywołaj `Tools/Eden.ps1 Package`, a następnie `Tools/Eden.ps1 Tour` dla testu automatycznego.

## Dokumentacja

- [Stan i wyniki testów](PROJECT_STATE.md) · [Historia](CHANGELOG.md) · [Kierunek rozwoju](ROADMAP.md)
- [Architektura](Docs/Architecture.md) · [Decyzje](Docs/Decisions.md) · [Środowisko i budowanie](Docs/Build.md)
- [Formaty](Docs/Formats.md) · [Teren](Docs/Terrain.md) · [Obiekty](Docs/Props.md) · [Drzewa](Docs/Trees.md)

Oryginalne zasoby, skonwertowane modele i tekstury, zrzuty i buildy pozostają lokalne. Projekt nie uruchamia instalatora Light ani wykonywalnych plików oryginału.
