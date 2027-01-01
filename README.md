# Project Eden · 0.20.0

**Co zrobi krowa, kiedy po raz drugi znajdzie kamień?** Za pierwszym razem podrzuciła go w powietrze. Gracz ją skarcił i zamknął grę. Po ponownym uruchomieniu, w tych samych warunkach, krowa wybrała odłożenie kamienia.

Project Eden to eksperymentalna gra strategiczna inspirowana *Black & White* z 2001 roku. Na jednej wyspie działają dwie osady, fizyczna dłoń gracza i chowaniec, który uczy się z obserwacji i konsekwencji własnych działań. Projekt powstaje w **C++ na Unreal Engine 5.9 dla Windows**. Narzędzia do przygotowania świata i testy danych są napisane w Pythonie.

[Jak działa AI](Docs/CreatureOpinion.md) · [Sterowanie](Docs/Controls.md) · [Budowanie](Docs/Build.md) · [Historia zmian](CHANGELOG.md) · [Plan rozwoju](ROADMAP.md)

> **Stan projektu** — grywalny prototyp pierwszej wyspy. Repozytorium zawiera kod, narzędzia i dokumentację. Do uruchomienia gry potrzebujesz własnej zgodnej instalacji Complete Collection. Zasoby, nagrania, zapisy i gotowe buildy pozostają lokalne.

## Jedna lekcja pod lupą

W teście na wyspie krowa samodzielnie podeszła do kamienia i rzuciła nim. Po 1,3 sekundy gracz otworzył zbliżenie. Gra przypisała wieloklatkowy gest do jednej decyzji o rzucie. Poniżej widać, jak zmieniała się przewidywana aprobata gracza. Zero oznacza ocenę neutralną.

| Próba | Ocena rzutu |
|---|---:|
| Pierwszy kontakt | 0,000 |
| Po jednym skarceniu | −0,455 |
| Większy kamień, którego model wcześniej nie oceniał | −0,335 |
| Ten sam większy kamień po restarcie procesu | −0,335 |
| Kolejne skarcenie w kopii modelu po restarcie | −0,549 |

Czy pojedyncza lekcja zawsze wystarczy? W osobnym teście modelu na 30 parach sytuacji krowa wybrała odłożenie większego kamienia **20 razy po skarceniu i 10 razy w grupie kontrolnej**. Na ostateczny wybór wpływają też motywacja, ryzyko i dostępne działania. [Metoda pomiaru i granice wniosków](Docs/CreatureOpinion.md)

## Co jeszcze dzieje się na wyspie

| Układ | Co można zaobserwować | Gdzie zajrzeć |
|---|---|---|
| Osady | 55 mieszkańców zbiera plony, łowi ryby, zdobywa drewno i zakłada rodziny. Dostawa wymaga wolnego miejsca w magazynie. | [Gospodarka i mieszkańcy](Docs/Village.md) |
| Dłoń | Przy wyrywaniu drzewa liczy się kierunek ciągnięcia. Kamień można odłożyć, rzucić lub rozłupać. | [Sterowanie i fizyka](Docs/Controls.md) |
| Cuda | Pokaz pomocy głodnej osadzie może skłonić krowę do przyniesienia zboża, zanim opanuje czar. | [Nauka przez obserwację](Docs/CreatureLearning.md) |
| Pamięć | Krowa rozpoznaje mieszkańców po zmianie miejsca i sprawdza zapamiętane źródła pokarmu. Po restarcie odtwarza wiedzę, a świat zaczyna nową sesję. | [Format profilu](Docs/CreatureMemory.md) |

## Od bodźca do decyzji

1. [Percepcja](Source/ProjectEden/CalfPerception.cpp) zapisuje, co chowaniec widział i jak pewna jest ta informacja.
2. [Wybór celu](Source/ProjectEden/CalfMind.cpp) zestawia potrzeby z możliwymi działaniami. [Planer](Source/ProjectEden/CalfPlanner.cpp) może połączyć znane czynności, gdy zwykła metoda zawiedzie.
3. [Interakcja](Source/ProjectEden/CalfExperiment.cpp) sprawdza rzeczywisty wynik chwytu, rzutu lub dostawy. [Ocena gracza](Source/ProjectEden/CalfContact.cpp) trafia do wskazanej decyzji.
4. [Model opinii](Source/ProjectEden/CalfOpinion.cpp) uczy się podobieństw i wyjątków. [Zapis](Source/ProjectEden/CalfMemory.cpp) zachowuje przykłady potrzebne do dalszej nauki.

## Jak zacząć

**Bez instalacji gry** możesz prześledzić [testy uczenia](Source/ProjectEden/CalfOpinionCheck.cpp), przeczytać [opis eksperymentów](Docs/CreatureEducation.md) i sprawdzić spójność dokumentacji poleceniem `python Tools/check_docs.py`.

**Na przygotowanym komputerze** uruchom [Play.cmd](Play.cmd), odepnij smycz klawiszem **L** i wciśnij **Shift + 9**. Obserwuj podpis przy **PPM**. Kliknij krowę prawym przyciskiem, gdy pojawi się czynność, którą chcesz ocenić. Powolne głaskanie nagradza, szybki ruch w bok karci. **F4** w wersji Development pokazuje szczegóły decyzji.

## Po sklonowaniu

Repozytorium zawiera kod i generatory. Wymaga zgodnej rewizji Complete Collection, w tym Scripts/Quests/challenge.chl. Szczegóły w [instrukcji budowania](Docs/Build.md).

```powershell
git lfs install --local
.\Tools\Eden.ps1 Prepare
.\Tools\Eden.ps1 Test
.\Tools\Eden.ps1 Editor
```

W edytorze wybierz Play. Po zamknięciu edytora wywołaj `Tools/Eden.ps1 Package`, a następnie `Tools/Eden.ps1 Tour` oraz `Tools/TestVillage.ps1 All` dla testów automatycznych.

## Dokumentacja

- [Stan i wyniki testów](PROJECT_STATE.md) · [Historia](CHANGELOG.md) · [Kierunek rozwoju](ROADMAP.md)
- [Architektura](Docs/Architecture.md) · [Decyzje](Docs/Decisions.md) · [Środowisko i budowanie](Docs/Build.md)
- [Formaty](Docs/Formats.md) · [Teren](Docs/Terrain.md) · [Obiekty](Docs/Props.md) · [Drzewa](Docs/Trees.md) · [Wioska](Docs/Village.md)

Oryginalne zasoby, skonwertowane modele i tekstury, zrzuty i buildy pozostają lokalne. Projekt nie uruchamia instalatora Light ani wykonywalnych plików oryginału.
