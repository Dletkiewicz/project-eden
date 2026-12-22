# Project Eden · 0.2.6 — Dłoń i kamienie

Prywatny prototyp UE 5.9 dla Windows. Pierwszą wyspę można oglądać z góry i z bliska. Mapa ładuje teren, zabudowania i punkty drzew z lokalnej instalacji Black & White. Scena nie zawiera kampanii, mieszkańców ani symulacji chowańca.

## Start

Na przygotowanym komputerze uruchom **Play.cmd**. Otwiera wersję Development w oknie 1600 × 900. Do widoku pełnoekranowego służy Alt+Enter. Plik wykonywalny musi pozostać obok pozostałych katalogów buildu.

| Klawisze | Działanie |
|---|---|
| Mysz | Wskaż miejsce na ziemi. Palec podąża za myszą, a nadgarstek reaguje na kierunek ruchu |
| LPM + ruch | Chwyć i przeciągnij teren. Przy krawędzi obróć lub pochyl kamerę |
| Podwójny LPM | Przenieś punkt obserwacji |
| Wciśnięte kółko + ruch | Obrót i nachylenie |
| LPM + PPM + ruch | Obrót i zoom |
| Kółko | Zoom względem środka widoku |
| Page Up / Page Down | Zoom względem środka widoku |
| Spacja | Przywróć nachylenie kamery |
| WASD, Shift, Q/E, R/F | Przesuwanie, przyspieszenie, obrót i nachylenie |
| 1 / 2 / 3 / 4 / 6 | Zatoka, wioska, panorama, dolina palm i samouczek |
| 5 | Ustaw widok na głaz |
| Krótki PPM na ruchomym głazie | Rozłup go na dwie części. Drobne odłamki można już tylko podnieść |
| Przytrzymanie PPM przez 0,20 s lub ruch z PPM | Podnieś przedmiot. Puść przycisk, a przedmiot pozostanie w dłoni |
| Ponowny PPM | Odłóż przedmiot |
| Ponowny PPM z zamachem | Przytrzymaj, przesuń mysz i puść w ruchu. Podczas wznoszenia skieruj tor w bok ruchem myszy |
| Backspace | Przywróć całe głazy i początkowe pozycje przedmiotów |
| Esc | Wyjście |

### Dłoń nad wyspą

Naciśnij **6** i przytrzymaj wskaźnik nieruchomo na piasku. Zwróć uwagę na ruch palców. Przesuń mysz w bok, zatrzymaj i najedź na mały kamień po lewej. Dłoń zmieni ułożenie przed chwytem. Przy przeciąganiu gruntu palec schodzi niżej, a nadgarstek dostosowuje się do stoku.

### Pierwszy rzut

Naciśnij **6**. Krótko stuknij **PPM** w kamień po lewej, aby rozłupać go na dwie części. Przytrzymaj **PPM** na jednej z nich, aż dłoń ją podniesie. Puść przycisk i poruszaj myszą. Chwyt podąża bez opóźnienia, o ile drogi nie blokuje przeszkoda. Dopiero po ponownym przytrzymaniu **PPM** poczujesz opór zamachu. Puść podczas ruchu, by rzucić. Mocne uderzenie po szybkim rzucie również może rozłupać kamień. Krótkie kliknięcie bez zamachu odkłada trzymany przedmiot. Zmiany dotyczą bieżącej sesji. Po kontakcie z wodą obiekt wraca na swoje miejsce.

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
