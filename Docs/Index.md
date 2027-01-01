# Mapa projektu

Zacznij od [bieżącego stanu](../PROJECT_STATE.md), [planu](../ROADMAP.md) i `git status --short`. Pierwszy wpis w stanie projektu podsumowuje ostatnią zmianę. Przy szukaniu konkretnej funkcji skorzystaj z tabeli.

[Sterowanie](Controls.md) · [Budowanie i testy](Build.md) · [Architektura](Architecture.md) · [Decyzje](Decisions.md) · [Historia wydań](../CHANGELOG.md) · [Poprzednie stany projektu](../PROJECT_HISTORY.md) · [Zasady pracy](../AGENTS.md)

## Od objawu do kodu

[EdenCamera.cpp](../Source/ProjectEden/EdenCamera.cpp) łączy wejście gracza z symulacją. W zwykłej rozgrywce `Tick` wywołuje `TickVillage` i `HandFrame`. Testy uruchamiane flagami mają własne ścieżki. Dla próby wioski lub cudów sprawdź też `TestVillage` w [VillageRuntime.cpp](../Source/ProjectEden/VillageRuntime.cpp).

| Obszar i opis | Gdzie zacząć w kodzie | Próba |
|---|---|---|
| [Wychowanie](CreatureEducation.md) i [opinie](CreatureOpinion.md) | [Decyzje](../Source/ProjectEden/CalfExperience.cpp), [planer](../Source/ProjectEden/CalfPlanner.cpp) | `-EdenBrainTest -EdenEducation`, `-EdenBrainTest -EdenSoak` |
| [Podnoszenie i próby](CreatureObjects.md) · [ruch dłoni](CreatureGrasp.md) | [Decyzje](../Source/ProjectEden/CalfExperiment.cpp), [przedmioty](../Source/ProjectEden/CalfObjects.cpp), [doświadczenia](../Source/ProjectEden/CalfExperience.cpp), [ruch](../Source/ProjectEden/CalfMotion.cpp) | [Próba](../Source/ProjectEden/CalfBrainCheck.cpp) · `-EdenBrainTest -EdenFieldTrip` |
| [Pamięć po restarcie](CreatureMemory.md) | [Zapis i odczyt](../Source/ProjectEden/CalfMemory.cpp), [wybór profilu](../Source/ProjectEden/Calf.cpp) | [TestBrain.ps1](../Tools/TestBrain.ps1) · `-EdenBrainTest`, `-EdenBrainRecall`, `-EdenBrainRecover`, `-EdenBrainProtect`. Bez profilu użyj `-EdenNoMemory` |
| [Zachowanie bez smyczy](CreatureMind.md) i [dane](CreatureMindData.md) | [Wybór celu](../Source/ProjectEden/CalfMind.cpp), [animacja](../Source/ProjectEden/CalfVisual.cpp), [próba](../Source/ProjectEden/CalfMindCheck.cpp) | `-EdenMindTest` lub [TestAudio.ps1](../Tools/TestAudio.ps1) `-Suite Mind` |
| [Nauka cudów](CreatureLearning.md) i [źródła](CreatureLearningData.md) | [Obserwacja i postęp](../Source/ProjectEden/CalfLearning.cpp), [pamięć](../Source/ProjectEden/CalfLearning.h), [próba](../Source/ProjectEden/CalfLearningCheck.cpp) | `-EdenLearningTest` lub [TestAudio.ps1](../Tools/TestAudio.ps1) `-Suite Learning` |
| [Chowaniec i smycz](Creatures.md) | [TickCalf](../Source/ProjectEden/Calf.cpp), [ruch](../Source/ProjectEden/CalfMotion.cpp), [smycz](../Source/ProjectEden/CalfAnchor.cpp), [nagradzanie](../Source/ProjectEden/CalfContact.cpp) | [CalfCheck](../Source/ProjectEden/CalfCheck.cpp) · `-EdenCalfTest` |
| [Gesty dłoni](Miracles.md#gesty-dłoni) | [Próbki ruchu](../Source/ProjectEden/CalfInput.cpp), [rozpoznanie](../Source/ProjectEden/CalfGesture.cpp) | `-EdenGestureTest`, `-EdenCalfTest` |
| [Rzucanie i odwoływanie](Miracles.md), [liczby](MiracleData.md) | [Wejście i wybór](../Source/ProjectEden/TempleInput.cpp), [CastMiracle i PourFood](../Source/ProjectEden/Miracles.cpp), [dane](../Tools/miracle_data.py) | [MiracleCheck](../Source/ProjectEden/MiracleCheck.cpp) · `-EdenMiraclesTest` |
| [Świątynia, plac i światło](Worship.md) | [Import](../Tools/citadel.py), [modlitwa](../Source/ProjectEden/VillagePrayer.cpp), [plac](../Source/ProjectEden/WorshipCourt.cpp), [efekty](../Source/ProjectEden/CitadelLight.cpp) | `-EdenMiraclesTest -EdenRequireCitadel` |
| [Wioska i mieszkańcy](Village.md) | [Symulacja](../Source/ProjectEden/VillageSimulation.cpp), [decyzje](../Source/ProjectEden/VillagerDecision.cpp), [rodzina](../Source/ProjectEden/VillageFamily.cpp), [drogi](../Source/ProjectEden/VillageNavigation.cpp) | [TestVillage.ps1](../Tools/TestVillage.ps1) `-Suite Logic` |
| [Zapasy i przenoszenie](Village.md) | [Spichlerz](../Source/ProjectEden/VillageEconomy.cpp), [zasoby w dłoni](../Source/ProjectEden/HandSupply.cpp), [mieszkaniec](../Source/ProjectEden/VillageInteraction.cpp) | `-EdenSupplyTest`, `-EdenVillagerHandTest` |
| [Wiara](Belief.md), [świadkowie](BeliefWitnesses.md) | [Obliczenia](../Source/ProjectEden/VillageBelief.cpp), [punkty integracji](BeliefIntegration.md), [audyt danych](../Tools/belief_audit.py) | [BeliefCheck](../Source/ProjectEden/BeliefCheck.cpp) · `-EdenBeliefTest` |
| [Dłoń i chwyt](Architecture.md#dłoń-i-kontakt-z-podłożem) | [Wejście](../Source/ProjectEden/HandInput.cpp), [poza](../Source/ProjectEden/HandVisual.cpp), [rysowanie interfejsu](../Source/ProjectEden/VillageHUD.cpp) | `-EdenLiving`, `-EdenPickup` |
| [Drzewa](Trees.md), [obiekty](Props.md) | [Wybór](../Source/ProjectEden/TreePicking.cpp), [wyrwanie](../Source/ProjectEden/TreePull.cpp), [rozpad skał](../Source/ProjectEden/RockBreak.cpp) | `-EdenDepth`, `-EdenRock` |
| [Wyspa](Terrain.md), [roślinność](Flora.md), [formaty](Formats.md) | [Pierwsza mapa](../Tools/land1.py), [materiały](../Tools/materials.py), [siatka](../Source/ProjectEden/IslandGrid.cpp), [scena](../Source/ProjectEden/EdenIsland.cpp) | [Eden.ps1](../Tools/Eden.ps1) `Tour`, [zgodność](Fidelity.md) |
| [Dźwięk i dubbing](Audio.md) | [Przypisania](../Tools/audio_events.py), [wyzwalanie](../Source/ProjectEden/EdenAudio.cpp), [mikser](../Source/ProjectEden/EdenMixer.cpp) | [TestAudio.ps1](../Tools/TestAudio.ps1) `-Suite Gestures` lub `-Suite Miracles` |
| [Menu](Build.md#menu) | [EdenMenu.cpp](../Source/ProjectEden/EdenMenu.cpp) | `-EdenMenuTest` |

Flagi z tabeli identyfikują scenariusz. Parametry uruchomienia, oczekiwane wpisy w logu i ujęcia do porównania znajdziesz w [Build.md](Build.md). W sprawach związanych z pierwowzorem zacznij od [indeksu źródeł](BWSystems.md) i notatek danej mechaniki.

## Po każdej zmianie

1. W opisie mechaniki zapisz sposób użycia, warunki działania i znane braki. Dla nowych liczb wskaż wersję gry, źródło, jednostkę i sposób sprawdzenia. Oznacz osobno ustawienia dobrane w Eden.
2. Przy nowym module lub zmianie nazw popraw jeden wiersz tabeli. Sposób uruchomienia nowej próby dopisz w [Build.md](Build.md).
3. Poprzedni wpis przenieś bez zmian na początek [archiwum](../PROJECT_HISTORY.md). W [PROJECT_STATE.md](../PROJECT_STATE.md) podaj krótko, co działa, jak to sprawdzono i co pozostaje do weryfikacji. Podlinkuj opis mechaniki. Zmiany widoczne dla gracza wpisz w [CHANGELOG.md](../CHANGELOG.md), a najbliższe prace w [ROADMAP.md](../ROADMAP.md).
4. Uruchom z katalogu projektu `python Tools/check_docs.py`. Skrypt porównuje pierwsze nagłówki wydań z [ProjectVersion](../Config/DefaultGame.ini) i sprawdza względne odnośniki Markdown do plików i nagłówków w katalogu głównym i w Docs. Sprawdza też, czy nazwy flag z tabeli nadal występują w kodzie gry. Działa bez UE i lokalnych archiwów.
