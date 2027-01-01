# Project Eden · 0.20.0 · Wychowanie chowańca

[Mapa projektu](Docs/Index.md) · [Plan pierwszej wyspy](ROADMAP.md) · [Budowanie i testy](Docs/Build.md) · [Historia zmian](CHANGELOG.md) · [Poprzednie stany](PROJECT_HISTORY.md)

## Start kolejnego zadania

1. Sprawdź `git status --short`, `git log -1 --oneline` i plan. Zachowaj istniejące zmiany.
2. W [mapie](Docs/Index.md) wybierz obszar. W tabeli są dokumenty, pliki wejściowe i scenariusze testowe. [Źródła do porównań z grą](Docs/BWSystems.md) opisują pochodzenie danych.
3. Uruchomienie lokalnego pakietu zapewnia [Play.cmd](Play.cmd). Zasoby lokalne, materiały wygenerowane, nagrania i buildy pozostają poza Git. Zasady pracy zawiera [AGENTS.md](AGENTS.md).

## 0.20.0 · 1 stycznia 2027

Etap 1. Audyt na FirstIsland. Testy bazowe 0.19.0 obejmują 128 testów Pythona, Tour i cztery procesy TestBrain przy 60 Hz. Dostawa zboża zmieniła zapas o 186. [Plan i kryteria](Docs/CreatureEducation.md).

Etap 2. Rozdzielono przewidywania opinii od fizycznych skutków. Zbliżenie przypina decyzję, zapis v2 migruje przykłady v1. Pierwszy build ProjectEdenEditor zakończony powodzeniem. TestBrain porównał prognozy w oddzielnych procesach przy 30, 60 i 120 Hz.

Etap 3. [Wyniki i diagnostyka](Docs/CreatureEducation.md) obejmują percepcję, relacje, naukę z obserwacji, decyzje i planowanie. Edytor i Win64 Development przeszły trzy zestawy prób, w tym 44 kontrole percepcji i interakcji. Dwie godziny symulacji po poprawkach ruchu zakończyły się bez zakleszczeń.

Etap 4. [Sterowanie](Docs/Controls.md) i [dokumentacja profili](Docs/CreatureMemory.md) są oddzielone od wprowadzenia w README. Przeszło 128 testów Pythona. Pozostaje ocena czytelności zachowania z kamery przez graczy, pełny zapis wyspy i test dwóch zastosowań wody.
