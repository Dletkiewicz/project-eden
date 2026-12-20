# Praca nad Project Eden

- Rozmawiaj i dokumentuj po polsku. Kod, logi i identyfikatory techniczne pisz po angielsku.
- Zacznij od PROJECT_STATE.md, ROADMAP.md i git status. W większych zadaniach rozdziel niezależne moduły między agentów. Integrację i weryfikację wykonaj wspólnie w głównym projekcie.
- Gra w Complete Collection jest źródłem tylko do odczytu. Nie zmieniaj Light, BW-Light-Tools, profili, zapisów ani rejestru gry. Nie obchodź zabezpieczeń i nie instaluj płatnych usług.
- Dane i ich pochodne zapisuj pod Content/Local, Content/Generated i Saved. Buildy przechowuj w Builds. Nie dodawaj ich do Git nawet przez LFS. Nie publikuj oryginalnych plików, zrzutów, lokalnych konfiguracji, sekretów ani wycinków danych.
- Repozytorium ma pozostać prywatne. Sprawdzaj licencje i pochodzenie. OpenBlack jest odniesieniem do formatów. Nie kopiuj ani nie linkuj jego implementacji.
- Przed zmianami w wygenerowanych materiałach edytuj Tools/materials.py i HLSL. Najpierw testy importerów, potem kompilacja i rzeczywisty render. Po zmianach renderera lub kamery sprawdź edytor oraz pakiet Win64 według Docs/Build.md. Oglądaj obrazy i czytaj logi.
- Dla każdej wyspy potwierdź skrypt wejściowy, LND, przekątne i współrzędne obiektów. Nie dodawaj losowej scenerii do domyślnego układu. Zachowuj możliwość porównania z oryginałem i wykaz braków.
- Aktualizuj PROJECT_STATE.md po każdym etapie. Utrzymuj SemVer i CHANGELOG.md. Grupuj powiązane zmiany. Przed commitem wykonaj git diff --cached --check i przegląd listy plików. Uważaj na automatycznie dodawane ustawienia usług UE.
