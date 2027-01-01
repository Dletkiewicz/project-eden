# Chram, totem i stosy zboża

Stan z 1 stycznia 2027, Project Eden 0.13.0. [Sterowanie i koszty](Miracles.md) oraz [dane czarów](MiracleData.md) uzupełniają ten indeks. W grze działają na razie dwa cuda pierwszej wyspy. Do sprawdzenia mechaniki wystarcza sam totem, mur i dłoń.

## Jak odróżniać źródła

1. Lokalna pomoc z Complete Collection opisuje sposób gry. Numery wierszy poniżej dotyczą polskiego pliku `Scripts/InfoScript2.txt` czytanego jako UTF-16. Po zmianie wydania te numery mogą być inne.
2. [sp00nznet/bw](https://github.com/sp00nznet/bw/tree/eb48ae2773c016723778957ff19665a9beb72e52) to niezależna rekonstrukcja. Przy porównaniach wykorzystano lokalne archiwum rewizji `eb48ae2`. [openblack/bw1-decomp](https://github.com/openblack/bw1-decomp) pomaga rozpoznać typy oraz zakres odpowiedzialności obiektów. Poniższe odwołania do nagłówków dotyczą kopii w `vendor/bw1-decomp/black/` w analizowanej rewizji. Oba zestawy są powiązane, więc ich zgodność nie stanowi dwóch niezależnych potwierdzeń.
3. [OpenBlack](https://github.com/openblack/openblack) służy wyłącznie do porównań formatów. [Opis L3D](https://github.com/openblack/openblack/wiki/Mesh-File-%28.L3D%29) podaje sygnaturę i układ odsyłaczy do siatek. Porównano je z własnym odczytem w `Tools/props.py`, funkcja `parts`. Dla totemu Eden używa granic już umieszczonej bryły. Przy znakach korzysta z macierzy w modelu. Kod OpenBlack nie jest dołączony do gry.
4. [Poradnik graczy](https://www.wischik.com/lu/senses/bwhints.html) opisuje dostarczanie pożywienia, odwoływanie grupy i leczenie wiernych. Ilustracje rozgrywki, w tym [galeria UVL](https://www.uvlist.net/game-1886-Black%2BWhite), służyły jako odniesienie dla czytelności obiektów i kolorów. Ruchomy totem i kopiec wciąż powstają w kodzie Eden. Obecna zmiana nie przebudowuje innych budynków osady.

## Zgodność modeli cytadeli

Mapa podaje plan cytadeli. Dane zewnętrzne pochodzą z przekazanego przez użytkownika `Data.zip`. [Instrukcja budowania](Build.md#aktualizacja-do-0130) opisuje odtworzenie danych lokalnych.

| Obiekt | Co potwierdzono | Znaczenie dla Eden |
|---|---|---|
| Domy i agory | `Scripts/Land1.txt` wskazuje `Land1.lnd`, 36 poleceń `CREATE_ABODE` i 2 polecenia `CREATE_TOWN_CENTRE` | `Tools/props.py` rozpoznaje te polecenia i korzysta z `AllMeshes.g3d` |
| Cytadela gracza | Skrypt podaje jeden `CREATE_PLANNED_CITADEL`. Rekord `Citadel Heart` w lokalnej tabeli wskazuje `MSH_B_DUMMY_CITADEL`. Filtr statycznej geometrii znajduje 12 trójkątów | Eden odczytuje położenie z planu. Wskazany model zastępczy nie przedstawia zewnętrznej bryły wieży |
| Obiekty osady nordyckiej | `Norse Worship Site` wskazuje ołtarz `MSH_B_CITADEL_NORS_ALTAR`. Osobne wpisy dotyczą placu i zboża. Nagłówki ich tekstur są zgodne z formatami obsługiwanymi przez importer | Nazwa `MSH_B_NORS_TEMPLE` w spisie modeli nie potwierdza związku tego obiektu z cytadelą gracza |
| Zewnętrzne modele cytadeli | W `Data/Citadel/OutsideMeshes` jest 18 plików ZZZ z nagłówkami L3D. Nazwy wskazują pierwszy wariant świątyni, 15 numerowanych wariantów, wejście i miejsce kultu. Obok jest 12 plików 16B o wymiarach 256 × 256 | `Tools/temple_mesh.py` odczytuje ZZZ, L3D, punkty i macierze. `Tools/temple_skin.py` odczytuje tekstury, a `Tools/citadel.py` łączy dane w pakiet dla UE |

### Połączenie modeli

- Wieża `b_first_temple` zawiera również zagrodę i widoczny łuk bramy. Pomijamy rusztowanie oraz bryłę kolizji. Po końcu zadeklarowanego L3D jest identyfikator i 256 × 256 pikseli ARGB4444. Wynik dekodowania jest identyczny z `neutral0.16B`. Osobne `Entrance` zawiera 50 trójkątów i jednolity zielony kolor. Służy do wykrywania dłoni wraz z prześwitem między filarami. Nie ma jeszcze widoku wnętrza.
- `B_WORSHIP` zawiera mur i 16 macierzy. Numeracja od zera. W Eden punkty 0 i 1 wyznaczają proporce, 8 środek ołtarza, 12 i 13 dwa miejsca na cuda. Każdy znak ma teraz dodatkowo własny uchwyt. Punkt 15 z **wieży** wyznacza środek zagrody. Z `Data/AllMeshes.g3d` pochodzą ołtarz nordycki (101) oraz proporce głodu (96) i snu (97). Numery dotyczą przekazanej wersji archiwum.
- Używamy pozycji planu `CREATE_PLANNED_CITADEL` z `Land1.txt`, (1915,05 m, 2508,89 m). Obrót jak dla pozostałych budynków wynosi w UE −36 rad, po normalizacji ok. 97,352°. Pomocniczy obrót osi podejścia o 115° jest cofany przed obrotem mapy. Podłoża 128 × 128 i 64 × 64 pochodzą z modeli. Ich wysokości wynikają z interpolacji trójkątów siatki `Land1.lnd` przez `FIslandGrid::Ground`, z zachowaniem przekątnych mapy.
- `CitadelModel.cpp` sprawdza pakiet przed utworzeniem komponentów. W logu `EDEN_CITADEL loaded` oznacza w EDCT0004 22 sekcje, 17 tekstur modeli oraz 2736 trójkątów przed powieleniem uchwytów i symboli, bez podłoża i wejścia. `-EdenMiraclesTest -EdenRequireCitadel` sprawdza m.in. komplet modeli, trafienie w bramę, trafienie poza bramą i obsługę znaków. Wariant awaryjny można sprawdzić przez `-EdenPlainTemple`.

## Symbole i światło

Wszystkie użyte zasoby pochodzą z przekazanego archiwum. Nazwy i indeksy wzięto z `Data/AllMeshes.h`, geometrię oraz strony tekstur z `Data/AllMeshes.g3d`. W archiwalnym materiale `Data/pre_intro.bik` widać dłonie na murze i rozszerzające się światło nad misą, szczególnie w klatkach 406 i 703. Klatki 4, 20 i 29 w `Data/tips.bik` pokazują wiązkę nad wieżą, czerwony blask i kolor podłoża podczas tańca. Klatki liczone od zera. Filmów nie dołączamy do produktu.

| Element | Plik, model lub skrypt | Realizacja |
|---|---|---|
| Leczenie | `MSH_I_HEAL` 310, strona 70 | Serce, 30 trójkątów |
| Jedzenie | `MSH_I_FOOD` 307, strony 70 i 22 | Jabłko, liść i ogonek, razem 60 trójkątów. W archiwum jest też osobny róg obfitości 534 z grupy modeli efektów |
| Dłoń | `MSH_B_VILLAGECENTRE_SPELLHAND` 203, strona 48 | 36 trójkątów. Gniazdo 0 określa podstawę symbolu. Na murze używamy macierzy 12 i 13, w nordyckiej agorze 179 macierzy 0 i 2 |
| Światło wieży | `MSH_S_COLUMN` 530, strona 94 | Pionowy, półprzezroczysty promień, obracany do kamery |
| Modlitwa | `SF_VolFXCitadel`, `SF_SimpleBeamCitadel`, `SF_ManaPathNew` | `S_VolLight`, druga kolumna `S_Beam`, klatki 40–47 z `S_SpriteSheet2`. Barwa pochodzi ze środka `DanceLightRed.raw` |
| Poświata i wybór | `SF_HealChakraOnHolder`, `SF_SpellSelection` | Klatki 57–63 i 48–55 z `S_SpriteSheet1`, pierścień z pierwszego pola tekstury `Data/Spells/Meshes/Power_Up_Band.L3d` |

`Tools/temple_fx.py` odczytuje pary RAW z maską alfa oraz właściwości emitera w `Data/Spells/ZSpellFiles/SF_*_txt.zzz`. Nie uruchamia skryptów. `Tools/citadel.py` zapisuje 20 liczb i pięć warstw efektów. `CitadelLight.cpp` korzysta z nich w materiale addytywnym z testem głębokości. Model i światła można potwierdzić w logu po `EDEN_SPELL_ART loaded`.

Przypisanie materiału 0 do `S_VolLight`, dobór dwóch gniazd agory, skala i przebieg poświaty oraz użycie promienia 530 nad wieżą są dopasowane wizualnie. Nie znaleziono oddzielnego skryptu `SF_FoodOnHolder`. Jabłko korzysta ze złotych klatek tego samego atlasu. Obecna implementacja dotyczy wyboru na placu i przy agorze. Nie zmienia efektów trafienia po rzuceniu czaru w świat.

## Pierścienie mocy

Polska pomoc z głównej gry, wpis `HELP_TEXT_DYK_92` w wierszu 4221, określa kierunek do ręki i zakończenie przepływu po osiągnięciu kosztu. W `Data/HandDemo/castfood.hnd` kursor po wyborze jedzenia przez około 1,5 s pozostaje na miejscu. To zapis pojedynczego pokazu. W filmach BIK brak wyraźnego ujęcia całego transferu do dłoni.

- Maska z `Power_Up_Band.L3d` ma 64 × 64 piksele. Środek jest przezroczysty przy białych składowych RGB. W HUD stosujemy mieszanie z uwzględnieniem alfy. Wcześniejsze rysowanie addytywne iskier pokazywało białe prostokąty.
- Środek okręgu leży w rzucie środka widocznego modelu dłoni. Promień początkowy uwzględnia rozmiar ręki i wysokość ekranu. Okrąg łagodnie się pojawia, zwęża i zanika. Dłoń może się przemieszczać, nawet gdy ołtarz jest za kamerą.
- Dla części kosztu pokrytej przez zapas mocy `p` w zakresie od 0 do 1 częstotliwość wynosi `0,75 + 2,25 × p²` cykli na sekundę. Daje to około 1,29 s przy 10%, 0,76 s przy 50% i 0,39 s przy 90%. Tempo i przezroczystość dobrano do opisu gracza. Pozostaje je porównać z nagraniem oryginalnej gry.
- Okrąg znika po ustaniu modlitwy, anulowaniu wyboru lub osiągnięciu kosztu. Wybór przy pełnym zapasie daje pojedynczy szybki impuls. Można rzucić cud od razu.

[Próba zrzutów i nagranie](Build.md#aktualizacja-do-0151) obejmują ruch, postój dłoni oraz kamerę oddaloną od placu. [Banki dźwięków](Audio.md) zawierają także dwie polskie kwestie.

## Gdzie sprawdzać zachowanie

| Zagadnienie | Pomoc i materiały odniesienia | Kod Eden |
|---|---|---|
| Procent, kierunek ruchu, stuknięcie, odwołanie | Pomoc 4153. Town.h 229–236, TownCentre.h 83–86. [Town.cpp](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/src/core/Town.cpp#L420) zawiera sposób zaokrąglania docelowej liczby | TempleInput.cpp, VillagePrayer.cpp |
| Kto dociera na plac i kiedy zaczyna modły | Villager.h 351–354 i [opis stanów](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/docs/villager-states.md#L61). [Rozdział o chramach](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/docs/players.md#L98) omawia oddzielne miejsca kultu | VillagePrayer.cpp, VillagerDecision.cpp, VillagerMovement.cpp, VillageNavigation.cpp |
| Znaki przy agorze i na murze, pierścienie ładowania | Pomoc 4221. WorshipSite.h 50–51 i 82–92, WorshipTotem.h 26–45, WorshipSpellIcon.h 67–102. [Ładowanie](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/docs/players.md#L193) | WorshipCourt.cpp, TempleArt.cpp, TempleInput.cpp, Miracles.h, HandVisual.cpp, VillageHUD.cpp |
| Głód, odpoczynek, zapas na miejscu, wymiana ludzi | Pomoc 4153 i 4221. WorshipSite.h 107–109, 129 i 137. Sama deklaracja przyjmowania zasobów nie podaje tempa zużycia | VillagePrayer.cpp, VillagerDecision.cpp, VillageFamily.cpp |
| Zrzut jedzenia, ląd i kopiec | PileFood.h 54–75, WorshipSite.h 129. [Badania zrzutu](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/docs/gestures.md#L126) wymagają porównania wariantu zaklęcia z lokalnymi tabelami | Miracles.cpp, HandGoods.cpp, HandSupply.cpp, HandVisual.cpp |

## Co jest założeniem Eden

- [Pozycja i dane czarów](MiracleData.md) wynikają z mapy i tabel. Ołtarz jest oddalony od wieży o ok. 28,2 m. Wybór sektora muru bez dodatkowego obrotu oraz użycie neutralnej tekstury wieży w lokalnym slocie 1 muru na podstawie układu UV są założeniami. Nie potwierdzono przypisania wszystkich gniazd przez grę. Założeniami są też promienie przeszkód i posiłków, wysokość znaków, oświetlenie i sygnalizacja potrzeb. Warianty moralności i sekwencja budowy nie są przełączane.
- Totem ustawia 0–100% populacji osady. Przy dodatnim procencie Eden próbuje wysłać co najmniej jednego dorosłego. Obowiązuje limit miejsc i kwalifikacja kandydatów. Dokładna klasyfikacja seniorów w liczniku populacji źródłowej i reguła dla bardzo małych odsetków wymagają pomiaru.
- W obecnej symulacji wskaźnik głodu rośnie od 0 do 1. Proporzec głodu i przerwa w modlitwie uruchamiają się przy 0,75, czyli przy sytości 0,25. Wskaźnik odpoczynku reaguje poniżej 0,20 energii lub podczas snu i odpoczynku. Automatyczna zmiana następuje poniżej 0,08, jeśli jest dostępny zastępca z energią co najmniej 0,52 i głodem poniżej 0,75. Ręczna zmiana uwzględnia dostępność zastępców. Te progi są robocze.
- Posiłek odejmuje zboże odpowiednio do apetytu dopiero przy kopcu. Przy małym zapasie częściowy posiłek zmniejsza głód proporcjonalnie. Jeśli gracz podniesie go w trakcie marszu, zapas nie zostanie odjęty drugi raz. Zrzut na misę kieruje zboże na wolne miejsce przed nią. [Wydajność rogu](MiracleData.md#ile-zboża-daje-róg) pozostaje przybliżeniem. W Eden nie zmierzono osobnego przyspieszenia głodu podczas ładowania wybranego cudu.

## Powtarzalna kontrola

`-EdenMiraclesTest` używa wejścia dłoni do podniesienia totemu, wyboru znaków, leczenia, zrzutu na magazyn i misę oraz wymiany grupy. Pierwsze ładowanie wynika z symulacji. Stan potrzeb, zapas mocy na kolejne rzuty i przepełnienie magazynu są ustawiane na potrzeby prób. EDEN_PRAYER obejmuje stan po 165 s, EDEN_CAST pokazuje podział zboża z jednego rogu, a EDEN_COURT potwierdza rozliczenie posiłku. EDEN_MAGIC PASS obejmuje też odwołanie grupy, ręczne przydzielenie dorosłego, zastępstwo, leczenie chowańca i reset. `-EdenSupplyTest` sprawdza przenoszenie i łączenie zboża oraz wskazanie kopca z różnych odległości. Zobacz [budowanie i kontrolę](Build.md).
