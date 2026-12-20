# Drzewa pierwszej wyspy

Uruchomienie `python Tools/trees.py` odczytuje identyfikatory CREATE_NEW_TREE z Scripts/Land1.txt i wyszukuje przypisane im modele w Scripts/info.dat oraz Data/AllMeshes.g3d. Opcja --game wskazuje katalog lokalnej instalacji. Pliki wynikowe pozostają poza repozytorium.

W Content/Local/Trees.json znajduje się 16 modeli o łącznej liczbie 329 trójkątów przed rozmieszczeniem. Nazwa Tree_N odpowiada typowi N. Wierzchołki mają układ [x,z,y,255,255,255,u,v] względem osi źródłowych. Zamianie osi towarzyszy zamiana kolejności dwóch ostatnich indeksów trójkąta. Wartość height to najwyższy punkt modelu w metrach. Położenie, orientacja i skala pochodzą z Props.json. Skala instancji w UE wynosi `trees[i][3] * 10 / height`, co odwraca normalizację wysokości w importerze obiektów.

Saved/Trees.tga to atlas 1024 × 1024 z dziewięcioma teksturami DXT3 po rozkodowaniu, z zachowaniem 16 poziomów alfy. Każdy kafel ma 256 × 256 pikseli i okresowo powtórzony margines szerokości 32 pikseli. Oryginalne korony składają się z niewielu przecinających się płaszczyzn, które wymagają dwustronnego materiału z maską. Widoczność drobnych liści zależy od progu maski i filtrowania tekstury w UE.

Testy `python -m unittest discover -s Tools -p test_trees.py -v` sprawdzają kompletność typów, indeksy, wysokości i zakres UV. Dla palmy typu 8 porównują także osie, kolejność indeksów i UV z wpisem L3D. Dla każdego kafla sprawdzają próbki BGRA w środku i w marginesie.
