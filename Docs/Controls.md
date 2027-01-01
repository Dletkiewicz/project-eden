# Sterowanie na pierwszej wyspie

[Project Eden](../README.md) · [Mapa dokumentacji](Index.md)

## Wychowanie chowańca

**Nauka przez doświadczenie.** Zostaw na otwartym terenie kamień, zboże lub drewno i odczep smycz. Gdy krowa coś zrobi, sprawdź nazwę czynności przy podpisie **PPM**. Kliknij krowę prawym przyciskiem, pogłaszcz ją lub wykonaj szybki ruch w bok. Żeby ocenić rzut, zaczekaj na podpis **Rzut kamienia**. Wcześniejszy podpis oznacza, że oceniasz samo podniesienie. [Próby z przedmiotami](CreatureObjects.md).

**Po zamknięciu gry** krowa zachowuje oceny, więź, pokazy, nawyki i naukę cudów. Podstawowy i klasyczny wariant mają osobne [profile i kopie zapasowe](CreatureMemory.md). `Play.cmd -EdenNoMemory` uruchamia jednorazową sesję bez odczytu i zapisu profilu.

**Obserwacja krowy.** Puść trzymaną smycz przez **L** i wciśnij **Shift + 9**. Kamera podąży za krową, a podpis u dołu pokaże, co robi. Wróć do sterowania przez **WASD** albo ponownie **Shift + 9**. Zwykłe **9** ustawia zbliżenie. [Jak sprawdzić nowe zachowania](CreatureMind.md).

**Szybkie lekcje do testów.** Na smyczy nauki wystarczą dwa udane pokazy każdego cudu z osobnych rogów w odstępie co najmniej sekundy. Polecenie `Play.cmd -EdenClassicLearning` przywraca wcześniejsze progi 9 i 11 pokazów.

**Nauka cudów.** Przywołaj smycz nauki gestem **E**. Wybierz **G** lub **H** i pokaż krowie, jak przywołujesz zboże do spichlerza lub leczysz rannego. Gdy pojawi się „Krowa obserwuje”, użyj gotowego cudu. Żarówka i procent nad głową pokażą postęp. Jeden róg to jedna lekcja. Po opanowaniu cudu odłóż czar i puść trzymaną smycz klawiszem **L**. PPM na krowie pokaże oba wyniki, jej moc i możliwość oceny ostatniego rzutu. [Szczegóły nauki](CreatureLearning.md).

## Cuda w dłoni

Pustą dłonią, **bez klikania**, narysuj okrągłą spiralę zgodnie z ruchem wskazówek zegara. Zacznij po lewej, rusz w górę i zrób około półtora obrotu do środka. Zatrzymaj dłoń na moment. Kiedy zobaczysz dwa znaki w prawym dolnym rogu, narysuj **S** dla jedzenia lub **serce** dla leczenia. S możesz zacząć z dowolnego końca, a serca nie trzeba dokładnie domykać. Czerwony ślad potwierdzi rozpoznanie. Samo serce bez spirali wciąż wybiera smycz współczucia.

Po wybraniu cudu usłyszysz jego polską nazwę. Gdy wierni się modlą, wokół dłoni pojawia się delikatny czerwony okrąg. Im bliżej do pełnego naładowania, tym częściej się pojawia i szybciej kurczy. Możesz od razu przesunąć kamerę w stronę celu. Aby odwołać cud, potrząśnij dłonią na boki albo naciśnij **Esc**. Usłyszysz dźwięk potrząśnięcia, a czar zgaśnie w dłoni. [Sprawdzanie obrazu i dźwięku](Build.md#aktualizacja-do-0161).

Naciśnij **2**, chwyć czerwony totem na agorze prawym przyciskiem myszy i podciągnij go do około **18%**. Stuknięcie PPM wymienia wiernych, opuszczenie do zera odwołuje wszystkich. **T** pokazuje świątynię, zagrodę i plac modlitw. [Import z lokalnego Data.zip](Build.md#aktualizacja-do-0130) obejmuje również bramę, ołtarz i proporce. Kliknij PPM na jabłku na murze. Gdy w dłoni pojawi się róg obfitości, **przytrzymaj PPM** nad spichlerzem, ziemią lub misą. Puść i przytrzymaj ponownie nad kolejnym celem. Zboże przy misie nakarmi wiernych. Po wybraniu serca i naładowaniu cudu **kliknij PPM** na rannym. **8** wraca do spichlerza. **M** otwiera dodatkowy panel, **Esc** odwołuje wybrany cud. [Instrukcja, skróty i ograniczenia](Miracles.md) oraz [źródła mechaniki](Worship.md).

Przytrzymaj dłoń nad agorą przez **2 sekundy**. Zobaczysz początkowe wpisy wiary dla osady. Kreska oznacza brak wpisu. **F3** pokazuje także liczbę osób w zasięgu ostatniej czynności. Przyrost wiary i przejmowanie osad pozostają do ustalenia. [Odczyt i pomiary](BeliefWitnesses.md).

Pierwszą wyspę można oglądać z góry i z bliska. Mapa ładuje teren, zabudowania i punkty drzew z lokalnej instalacji Black & White. W obu osadach żyje początkowo 55 osób. Nordowie mają 20 000 jednostek zboża i 30 000 drewna. Mieszkańcy zbierają plony, łowią ryby, ścinają drzewa i zakładają rodziny. [Opis wioski i zasad symulacji](Village.md).

Dźwięk pochodzi z lokalnego zestawu przygotowanego z dostarczonego pliku music.zip. Zbliżenie kamery odsłania poszczególne kroki i pracę, a nad wodą zmienia się tło. Gra zachowuje działanie także bez dostępnych nagrań. [Odsłuch, import i ograniczenia](Audio.md).

## Start

Na przygotowanym komputerze uruchom **Play.cmd**. Otwiera wersję Development w oknie 1600 × 900. Do widoku pełnoekranowego służy Alt+Enter. Plik wykonywalny musi pozostać obok pozostałych katalogów buildu.

Wybierz **Graj**, żeby zobaczyć spichlerz pierwszej wioski. Wskaż go dłonią, żeby odczytać zapasy. Zbliż kamerę i najedź na mieszkańca, żeby sprawdzić, co robi. W menu używaj myszy albo strzałek i Enter. **Esc** zamyka zbliżenie krowy, a w widoku świata zatrzymuje symulację. Wybierz **Wznów** lub ponownie naciśnij Esc. **Wyjdź z gry** wymaga potwierdzenia. Ustawienia są zapamiętywane lokalnie, stan wyspy pozostaje tylko w bieżącej sesji.

W ustawieniach klikaj kolejne pozycje lub używaj strzałek w lewo i prawo. Dostępne są tryb okna i pełny ekran bez ramek, limit FPS, synchronizacja pionowa, szybkość przesuwania kamery klawiszami WASD i pierścień wskazanego drzewa.

**Krowa** czeka przy pierwszym spichlerzu. Naciśnij **9**, żeby ją zobaczyć. Kliknij ją prawym przyciskiem myszy (PPM) i puść przycisk. Po dojeździe kamery przesuń dłoń po głowie lub brzuchu i wróć bez klikania. Wystarczy jeden spokojny ruch tam i z powrotem. Pasek w prawym dolnym rogu podpowie, kiedy zawrócić. Po udanym geście pojawi się „Nagroda!” i wzrośnie ocena po lewej. Szybki ruch w bok karci. Kliknij PPM lub naciśnij Esc, aby wrócić.

[Zestaw dźwięków 0.8.6](Audio.md#archiwum-086) obejmuje też krowę, smycz i polskie zapowiedzi. W tym trybie gra nie generuje zastępczych dźwięków.

**Smycz nauki** przywołasz, rysując pustą dłonią literę **E** nad terenem. Zacznij w prawym górnym rogu, narysuj dwie połączone krzywe i zatrzymaj dłoń. Wszystko bez klikania. Czerwony dym potwierdza udany gest. Serce wybiera współczucie, a pionowy zygzak agresję. Pojedynczy PPM na ziemi wysyła krowę biegiem do celu. Małe wzory po prawej pokazują, jak zmienić rodzaj smyczy. [Pełny opis kontaktu, prowadzenia i oceny posiłku](Creatures.md).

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
| 7 | Zbliż kamerę na drzewo z wolnym miejscem wokół pnia |
| 8 | Ustaw widok na spichlerz, także podczas przenoszenia drzewa |
| 9 | Ustaw widok na krowę |
| L | Weź ostatnią smycz, przejmij koniec z uwięzi lub puść trzymaną smycz |
| Kwadratowa spirala bez klikania | Przywołaj smycz nauki i wzory wyboru |
| PPM na dojrzałym polu | Zbierz plon do dłoni |
| PPM nad workami lub drewnem | Pobierz 12 jednostek. Przytrzymanie nabiera kolejne porcje do 72 jednostek |
| PPM z zapasami | Przekaż je do spichlerza lub odłóż na ląd. PPM na stosie podnosi go ponownie |
| Rzut drzewem do spichlerza | Dostarcz drewno, gdy cały pień mieści się w zapasach |
| PPM na mieszkańcu, potem PPM nad ziemią | Przenieś postać. Odłożenie przy lesie, polu, łowisku lub spichlerzu zmienia preferencję pracy dorosłego |
| F z dorosłym w dłoni | Odłóż i wskaż priorytet rodziny |
| Okrągła spirala w prawo, potem S lub serce | Przywołaj jedzenie lub leczenie |
| Potrząśnięcie dłonią na boki albo Esc | Przerwij wybór lub odwołaj cud |
| E, serce, pionowy zygzak bez klikania | Wybierz naukę, współczucie lub agresję, także przy uwięzi |
| PPM na krowie z pustą dłonią lub smyczą | Otwórz zbliżenie. Kolejny PPM lub Esc przywraca poprzedni widok |
| PPM na ziemi ze smyczą w ręce | Jednym kliknięciem wyślij krowę biegiem we wskazane miejsce |
| Podwójny PPM na budynku lub drzewie | Przywiąż krowę. Powtórz na tym samym obiekcie, aby przejąć koniec |
| PPM na przywiązanej linie | Kliknij, aby skrócić. Przeciągnij wzdłuż liny, aby ją wydłużyć lub skrócić |
| Szybkie potrząśnięcie myszą w lewo i prawo | Puść trzymaną smycz |
| Ruch w zbliżeniu bez klikania | Spokojnie głaszcz głowę lub brzuch w obie strony. Szybki zamach w bok karci |
| Przytrzymaj PPM ze zbożem nad krową | Podaj do 12 jednostek. Wejdź w zbliżenie w ciągu 3 s od posiłku, żeby go ocenić |
| F3 | Pokaż stan osad i oceny decyzji wskazanej postaci |
| PPM na drzewie lub płocie | Podnieś drzewo albo pojedynczy segment ogrodzenia |
| Krótki PPM na ruchomym głazie | Rozłup go na dwie części. Drobne odłamki można już tylko podnieść |
| Przytrzymanie PPM przez 0,20 s lub ruch z PPM | Podnieś przedmiot. Puść przycisk, a przedmiot pozostanie w dłoni |
| Ponowny PPM | Odłóż przedmiot |
| Ponowny PPM z zamachem | Przytrzymaj, przesuń mysz i puść w ruchu. Podczas wznoszenia skieruj tor w bok ruchem myszy |
| Backspace | Przywróć początkowe pozycje przedmiotów, całe głazy, mieszkańców i zapasy |
| Esc | Pauza, wznowienie lub powrót z podmenu |

**Przydzielanie profesji.** Podnieś dorosłego PPM, wskaż drzewo, pole, stanowisko połowu lub dorosłego mieszkańca przeciwnej płci. Zielone narożniki i etykieta pokazują planowany zawód. PPM przydziela go, F w dłoni przydziela rolę rozpłodnika. Rozmnażanie nadal zależy od partnera, zdrowia, żywności i wolnych miejsc w domach.

**Dostawa drewna.** Wyrwij drzewo, naciśnij **8**, wskaż środek spichlerza i odłóż drzewo bez zamachu. Magazyn przyjmuje całą dostawę, jeżeli ma na nią miejsce.

### Dłoń nad wyspą

Naciśnij **6** i przytrzymaj wskaźnik nieruchomo na piasku. Zwróć uwagę na ruch palców. Przesuń mysz w bok, zatrzymaj i najedź na mały kamień po lewej. Dłoń zmieni ułożenie przed chwytem. Przy przeciąganiu gruntu palec schodzi niżej, a nadgarstek dostosowuje się do stoku.

### Które drzewo chwyci dłoń?

Złoty pierścień przy pniu pokazuje wybrane drzewo przed kliknięciem. Gdy korony się pokrywają, celuj w widoczny pień albo fragment korony. Przez prześwit można wskazać drzewo z tyłu. Przy całkowitym zasłonięciu obróć kamerę.

### Wyrywanie drzewa

Naciśnij **7**, a następnie raz kliknij **PPM**. Dłoń zamyka się, a drzewo unosi się pionowo. Podczas przenoszenia pień zachowuje pion i zatrzymuje się razem z kursorem. Drugie kliknięcie przed oderwaniem anuluje chwyt. Po odsłonięciu korzeni przesuń dłoń na bok i zatrzymaj ją. Kliknij ponownie, żeby upuścić drzewo, lub wykonaj zamach. **Backspace** przywraca wyspę, **7** wybiera kolejne dostępne drzewo.

### Pierwszy rzut

Naciśnij **6**. Krótko stuknij **PPM** w kamień po lewej, aby rozłupać go na dwie części. Przytrzymaj **PPM** na jednej z nich, aż dłoń ją podniesie. Puść przycisk i poruszaj myszą. Chwyt podąża bez opóźnienia, o ile drogi nie blokuje przeszkoda. Dopiero po ponownym przytrzymaniu **PPM** poczujesz opór zamachu. Puść podczas ruchu, by rzucić. Mocne uderzenie po szybkim rzucie również może rozłupać kamień. Krótkie kliknięcie bez zamachu odkłada trzymany przedmiot. Zmiany dotyczą bieżącej sesji. Po kontakcie z wodą obiekt wraca na swoje miejsce.
