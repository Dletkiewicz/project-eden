# Jak nauczyć krowę cudu

[Mapa projektu](Index.md) · [Sterowanie cudami](Miracles.md) · [Smycze i ocena](Creatures.md) · [Dane i źródła](CreatureLearningData.md) · [Próby w UE](Build.md)

Krowa uczy się równolegle **jak rzucić cud** i **komu warto pomóc**. Żarówka pokazuje pierwszą z tych rzeczy. Po jednym pokazie jedzenia nad niemal pustym spichlerzem krowa może już zanieść tam znalezione zboże, choć sama jeszcze nie umie go wyczarować. Przy pełnym spichlerzu znacznie trudniej wywnioskować z pokazu, że chodziło o pomoc.

Domyślnie działa **szybka nauka do testów**. Krowa z nowym [profilem](CreatureMemory.md) zaczyna od 0%. Dwa udane pokazy tego samego cudu na smyczy nauki dają kolejno **50% i 100%**. Każdy pokaz jedzenia wymaga osobnego rogu. Do porównań z poprzednimi progami uruchom pakiet poleceniem `Play.cmd -EdenClassicLearning`.

| Tryb Eden | Pokazy jedzenia | Pokazy leczenia | Minimalna przerwa dla tego samego cudu |
|---|---:|---:|---:|
| Szybki, domyślny | 2 | 2 | 10 tur, 1 s |
| Klasyczny, `-EdenClassicLearning` | 9 | 11 | 51 tur, 5,1 s |

## Lekcja przy spichlerzu

1. Przydziel wiernych do modlitwy. Wciśnij **2**, podciągnij totem prawym przyciskiem, wróć do spichlerza klawiszem **8**.
2. Pustą dłonią narysuj **E** bez klikania. Sprawdź, czy widać smycz nauki. Możesz trzymać linkę albo dwukrotnie kliknąć PPM na budynku lub drzewie, żeby przywiązać krowę w miejscu z widokiem na pokaz. Serce wybiera smycz współczucia, a pionowy zygzak smycz agresji. Sama zmiana smyczy nie daje punktów.
3. Naciśnij **G** lub narysuj okrągłą spiralę w prawo, a po krótkim zatrzymaniu **S**. Nakieruj dłoń na zapas zboża. Krowa odwraca się ku miejscu rzutu. Poczekaj na napis **Krowa obserwuje** i gotowy róg.
4. Użyj PPM nad spichlerzem. Żarówka i procent nad głową potwierdzają postęp. Kolejne porcje z tego samego rogu są częścią jednego pokazu, nawet po przerwie. Opróżnij róg lub odwołaj resztę przez **Esc**. Przywołaj nowy róg i powtórz pokaz po wymaganej przerwie.
5. Puść trzymaną smycz klawiszem **L**. Przy uwiązanej krowie pierwsze **L** zwraca koniec linki, drugie ją odpina. Krowa może też rzucać przywiązana do obiektu. **9** ustawia podgląd, **Shift + 9** podąża za krową. Po pokazie krowa może raz spróbować go powtórzyć. Po opanowaniu cudu potrafi też zaopatrzyć inny widoczny spichlerz z niedoborem.
6. W ciągu 10 s od jej udanego rzutu kliknij PPM na krowie. Po ustabilizowaniu widoku sprawdź, jaką czynność oceniasz. Przesuń dłoń po głowie lub brzuchu i wróć, żeby pochwalić. Szybki, wyraźny ruch w bok po ciele karci. Pierwsza ocena wpływa na wybór celu i częstość rzucania. PPM lub **Esc** zamyka zbliżenie.

Żeby sprawdzić przenoszenie wiedzy na inną czynność, po pierwszym pokazie przy niedoborze odwołaj róg i puść smycz. Zostaw na widoku zboże na ziemi. Obserwuj, czy krowa sama podniesie je i zaniesie do spichlerza. Przy ocenie dostawy poczekaj na wypuszczenie ładunku. Wcześniejszy dotyk może dotyczyć samego podniesienia. Głód, zmęczenie, odległość, dostępność drogi oraz wcześniejsze doświadczenia zmieniają wybór.

Przy uwięzi krowa wybiera kierunek patrzenia i miejsce, do którego dosięga linka. W trybie nauki śledzi dłoń, a przy spichlerzu także widoczny rozładunek. Na smyczy współczucia wypatruje rannych. Na smyczy agresji pilnuje obrzeża dostępnego obszaru i odwraca się ku ruchowi lub odgłosom. Sam dźwięk podpowiada kierunek. Do rozpoznania osoby potrzebny jest wzrok. Po odpięciu ograniczenia wyboru miejsca znikają.

## Lekcja leczenia

Wybierz **H** lub po spirali narysuj serce. Kliknij PPM na rannym mieszkańcu, na przykład na osłabionym wiernym. Rzut bez pacjenta nie daje postępu. Po udanym pokazie krowa szuka poszkodowanego w zasięgu wzroku. Zdrowie mieszkańca i własne obrażenia to dwie różne obserwacje tego samego cudu. Obie rozwijają wspólną umiejętność, każda buduje osobne oczekiwania wobec opiekuna.

Na tej wyspie krowa nie odnosi jeszcze obrażeń w zwykłej rozgrywce. Skarcenie jej nie rani. Próba T07 ustawia obrażenia w wydzielonej symulacji i sprawdza realne leczenie obu rodzajów pacjentów. To odpowiednik przykładu z wodą w zakresie nauki dwóch zastosowań. Woda, pożar i podlewanie pozostają poza obecną symulacją.

## Co decyduje o wyniku

| Objaw | Co sprawdzić |
|---|---|
| Krowa nie patrzy | Podejdź bliżej, usuń przeszkodę z linii widzenia lub przenieś pokaz. Daj krowie czas na obrócenie się. Karmienie, odpoczynek, duże zmęczenie lub skrajny głód wyłączają obserwację. |
| Ten sam róg | Jedna obserwacja na róg. Przeniesienie strumienia na inny cel nie rozpoczyna nowej lekcji. |
| Chwila przerwy | Każdy cud ma oddzielny licznik. Od ostatniego zaliczenia odczekaj co najmniej 1 s w trybie szybkim lub 5,1 s w klasycznym. |
| Krowa tylko naśladuje rzut | Od 50% krowa może raz przećwiczyć pokaz. Do opanowania cudu potrzebne są kolejne obserwacje. |
| Poza smyczą postęp jest wolny | Zwykła obserwacja daje 1 punkt. Na smyczy nauki daje 3. W obu sytuacjach zauważone skutki mogą uczyć zastosowania. |
| Krowa zna cud, ale go nie rzuca | Pokaż właściwy cel na smyczy nauki. Odłóż własny czar i puść linkę. Sprawdź moc, odpoczynek po rzucie i potrzebę pomocy. Smycz współczucia wzmacnia skłonność do pomocy, a smycz agresji powstrzymuje zwykłą pomoc innym. Ratowanie ciężko rannego ma wyjątek. |

## Jak krowa rozpoznaje cel pokazu

[Richard Evans, Game Developer, sierpień 2001, s. 46–49](https://media.gdcvault.com/GD_Mag_Archives/GDM_August_2001.pdf#page=24) opisuje rozdzielenie potrzeb, przekonań i ocen oraz prosty model potrzeb opiekuna. [Stephen Cass, IEEE Spectrum, grudzień 2002, s. 44](https://tilde.ini.uzh.ch/~tobi/fun/mind_games_cass_ieee_spectrum_01088444.pdf#page=5) ilustruje wnioskowanie o celu pokazu i wybór innego działania. W Eden sprawdzamy tę zasadę na obserwowalnych zmianach wioski. Interpretacja, liczby i procedury testowe poniżej są założeniami projektu.

1. Krowa rejestruje stan przed pokazem i po nim. Liczy się przyrost zapasu, pojawienie się zboża albo poprawa zdrowia tego samego pacjenta. Odbiorcy to spichlerz z żywnością, zapas drewna, plac modlitw, ziemia, mieszkaniec i sama krowa. Spóźnione spojrzenie może nauczyć ruchu. Bez widocznej zmiany brakuje podstaw, by przypisać graczowi zamiar pomocy.
2. Przy zmianie stanu krowa porównuje hipotezy o pomocy i o samym pokazie. Siła przesłanki za pomocą równa się pierwiastkowi z zaobserwowanego niedoboru przed działaniem. Reszta przemawia za pokazem. Każda nowa obserwacja tego zastosowania zachowuje 84% wcześniejszych przesłanek. Waga pokazu wynosi 1 na smyczy nauki i 0,45 poza nią. Gdy widać kilka skutków jednego zdarzenia, dzielą tę wagę.
3. Decyzja o dostawie uwzględnia bieżący niedobór. Model dzieli różnicę między przesłankami pomocy a jedną czwartą przesłanek pokazu przez ich sumę powiększoną o 0,65. Ta stała ogranicza pewność po pierwszym przykładzie. Oceny gracza mogą zmienić wynik. Przykład przenoszenia zboża przez gracza lub pracownika daje mniejszą, osobną zachętę. Krowa obserwuje najwyżej jednego rozładowującego się pracownika naraz. Nauka od niego wymaga także widocznego wzrostu zapasu i nie zmienia przekonań o graczu.
4. Przy wyborze czaru konkurują potrzeba, znajomość zastosowania, aprobata, relacja z pacjentem i skuteczność własnych prób. Oczekiwanie powodzenia zaczyna się od 2/3 i po każdej próbie wynosi `(udane + 2) / (wszystkie + 3)`. Porównanie pomniejsza wynik o koszt mocy i odległość. Ogólna ocena kontekstu ma współczynnik 0,08. Przy utracie co najmniej 88% zdrowia leczenie dostaje pilny priorytet, o ile krowa może rzucić cud.

## Zasady przyjęte w Eden

[Badanie danych](CreatureLearningData.md) opisuje podstawę progów klasycznych. Dla jedzenia jest to 12 × 2,2 punktu, dla leczenia 15 × 2,2 punktu. W trybie szybkim ustawiliśmy próg obu cudów na 6 punktów i skróciliśmy przerwę między pokazami. Tura symulacji trwa 0,1 s w obu trybach. Zmiana smyczy i odwołanie czaru zachowują zdobyty postęp.

Po ponownym uruchomieniu gry [profil](CreatureMemory.md) w wersji 2 odtwarza punkty, wiedzę o zastosowaniach, skuteczność prób, oceny, zapas mocy i pozostały czas do ponownego użycia każdego cudu. Przerwany rzut i oczekujące naśladowanie wygasają. Tryb szybki i klasyczny mają osobne profile. Do próby od zera bez odczytu i zapisu użyj `Play.cmd -EdenNoMemory`. W wersji Development możesz uruchomić dwa razy `Play.cmd -EdenMindSlot=Lekcja`, żeby sprawdzić trwałość nauki w osobnym katalogu `Saved/MindLab/Lekcja`. Za drugim razem dodaj `-EdenFreezeMind`, żeby sprawdzić wyuczoną decyzję bez kolejnych zmian modelu.

Na smyczy nauki można też pokazać krowie [użycie przedmiotu](CreatureObjects.md). Taki pokaz wpływa na wybór czynności po odpięciu. Nie daje punktów cudu jedzenia. Gdy krowa sama [podniesie i obejrzy zapasy](CreatureGrasp.md), możesz ocenić podniesienie. Jeśli chcesz pochwalić dostawę, poczekaj, aż dotrze do spichlerza i wypuści ładunek.

- Etap rozwoju 8 obu cudów uznajemy w piaskownicy za odblokowany. Nie ma jeszcze scenariusza przejścia przez wszystkie lekcje pierwszej wyspy.
- Zasięg zależy od rozmiaru. Przy początkowym rozmiarze w Eden wynosi 169 m. Sprawdzamy kierunek głowy do 120° od celu, teren, świątynię i przeszkody. Bliskie cele do 2,5 m nie wymagają obrotu. Na smyczy nauki po szybkim rzucie krowa ma sekundę na dostrzeżenie efektu. Wskaźnik odświeża się co 0,1 s, sam rzut jest sprawdzany od razu.
- Ostatnie miejsce pokazu służy do pojedynczego naśladowania. Trwalsze wnioski o zastosowaniach przenoszą się na innych pacjentów i spichlerze. Pokaz na placu może pomóc głodnym wiernym. Pokaz na ziemi otwiera plan wyczarowania stosu do zjedzenia przy braku żywności. Wyjątek przy skrajnym głodzie dotyczy tylko przygotowanego planu i opanowanego cudu. Krowa korzysta z tych samych reguł dostawy, przepełnienia i leczenia co gracz.
- Od połowy postępu krowa może ćwiczyć po puszczeniu linki lub przywiązaniu. Po jednym pokazie na smyczy nauki przysługuje jedna próba. W obu trybach Eden ćwiczenie nie przyznaje punktów, nie zużywa mocy i nie wywołuje skutku cudu. Po kolejnym pokazie krowa może spróbować ponownie.
- Samodzielny rzut wymaga 1,2 s przygotowania. Krowa może przerwać swobodny bieg, gdy ma dość mocy i widzi odpowiedni cel. Priorytet zachowuje polecenie gracza. Krowa ponownie sprawdza cel tuż przed rzutem. Własny rzut aktualizuje ocenę skuteczności bez przyznawania punktów za obserwację.
- Koszt jedzenia wynosi 0,7, a leczenia 0,6 z osobnego zapasu 1,0. Założyliśmy regenerację od zera w 120 s aktywności oraz odzyskiwanie mocy po karmieniu według przelicznika jedzenia na energię. Odstęp dla tego samego cudu to początkowo 120 s. Pełna nagroda skraca go o 6 s, kara wydłuża o 6 s. Łączna korekta mieści się w granicach 60%. Ocena ma większy wpływ na zastosowanie cudu niż na ogólną ocenę kontekstu. Pierwsze dostaje 75% siły gestu, druga 25%.
- Czas animacji, wybór potrzeb, kolejność celów, obsługa wczesnych prób, regeneracja, wpływ oceny i szczegóły widoczności pozostają przybliżeniami. Jednorazowe bańki i nauka od innych chowańców pozostają poza zakresem tej wersji.

## Gdzie wprowadzać zmiany

| Obszar | Punkt wejścia |
|---|---|
| PPM, symbole na murze, początek rogu | [HandleMiracles](../Source/ProjectEden/TempleInput.cpp) |
| Model opiekuna, metody, hipotezy i skutki | [FCalfMentor](../Source/ProjectEden/CalfMentor.h), [Watch, DeliveryBias, CastPriority](../Source/ProjectEden/CalfMentor.cpp) |
| Rzeczywista dostawa dłonią i widoczność pracowników | [HandSupply.cpp](../Source/ProjectEden/HandSupply.cpp), [CalfPerception.cpp](../Source/ProjectEden/CalfPerception.cpp) |
| Wybór miejsca i uwagi przy uwięzi | [HitchFocus, TickLead](../Source/ProjectEden/CalfAnchor.cpp) |
| Progi, pamięć, samodzielne decyzje | [FCalfLessons](../Source/ProjectEden/CalfLearning.h) i [Observe, WantsToCast, Tick, Choose, Release](../Source/ProjectEden/CalfLearning.cpp) |
| Odczyt i zapis wiedzy po zamknięciu gry | [FCalfMemory](../Source/ProjectEden/CalfMemory.cpp) i [SaveCalf](../Source/ProjectEden/Calf.cpp) |
| Wspólne skutki i rozliczenia gracza | [ApplyHealing, DeliverMiracleFood](../Source/ProjectEden/Miracles.cpp) |
| Ruch głowy, kończyny i ocena | [CalfMotion.cpp](../Source/ProjectEden/CalfMotion.cpp), [CalfVisual.cpp](../Source/ProjectEden/CalfVisual.cpp), [CalfContact.cpp](../Source/ProjectEden/CalfContact.cpp) |
| Żarówka, zbliżenie i efekty | [VillageHUD.cpp](../Source/ProjectEden/VillageHUD.cpp), [HandVisual.cpp](../Source/ProjectEden/HandVisual.cpp) |
| Powtarzalna próba, dźwięk i kadry | [TestCalfLearning](../Source/ProjectEden/CalfLearningCheck.cpp) i [TestVillage](../Source/ProjectEden/VillageRuntime.cpp) |

## Próby nauki i przenoszenia wiedzy

Próba `-EdenLearningTest` sprawdza progi obu trybów, w tym odrzucenie pokazu o jedną turę za wcześnie. Wynik zapisuje jako `EDEN_LEARNING_RULES PASS fast=2/2 classic=9/11 gap=10/51`. W trybie szybkim scena zaczyna się od zera. Po dodaniu `-EdenClassicLearning` scenę poprzedza siedem pokazów jedzenia. W obu przebiegach ostatnie dwa pokazy przechodzą przez obsługę dłoni, a końcowy wynik obejmuje samodzielny rzut i stan spichlerza.

W pakiecie Development uruchom `Play.cmd -EdenLearningTest -EdenMentorTest -UseFixedTimeStep -FPS=60 -unattended -RenderOffscreen`. [Próby modelu i leczenia](../Source/ProjectEden/CalfMentorCheck.cpp) działają także przy zwykłym teście nauki. Dodatkowy przełącznik zastępuje scenę z dwoma rogami próbą dostawy T06.

| Wpis w logu | Warunek |
|---|---|
| `EDEN_LEASH_INTENT` | Te same bodźce przy trzech rodzajach smyczy kierują uwagę na inne cele. Kontrole obejmują zanik bodźca, wpływ uwiązania przy spichlerzu i odpięcie bez przyznania nagrody. |
| `EDEN_MENTOR_MODEL` | 32 pary z ziarnami 17001–17032. Jedna grupa uczy się z pokazu, druga ma zablokowaną naukę. Pole `delta` opisuje średnią zmianę oceny dostawy w nowym kontekście. `sd` i `ci95` to odchylenie i przybliżony przedział t dla średniej różnicy w parach. Jednostką jest wynik modelu. Częstość rzeczywistych dostaw wymaga oddzielnych prób w grze. `resumed` sprawdza odtworzenie dodatkowej części profilu na nowym zegarze symulacji. |
| `EDEN_MENTOR_GOAL` i `EDEN_MENTOR_WORLD` | W T06 po jednym użyciu rogu rośnie skłonność do pomocy. Bez znajomości całego cudu i bez dalszej nauki od opiekuna krowa ma dostarczyć 186 jednostek z dostępnego stosu w ciągu 40 s. Liczy się zaksięgowana dostawa. |
| `EDEN_MENTOR_HEAL` | W T07 dwa osobniki mają tyle samo punktów leczenia, ale widziały różne skutki. Trzeci był poza zasięgiem. W nowym miejscu, przy jednakowym ubytku zdrowia, pierwszy ma wyleczyć siebie, drugi innego mieszkańca niż podczas pokazu. Wynik sprawdza stan obu pacjentów po rzucie. |

Próba T06 żąda również kadrów `MentorWatch.png`, `MentorFree.png` i `MentorCarry.png` w katalogu zrzutów uruchomionej gry. Ostatni powstaje po rozpoczęciu samodzielnego przenoszenia zboża. Wynik dostawy trzeba dodatkowo sprawdzić w logu.
