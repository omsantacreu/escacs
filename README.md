# Bot d'escacs

De moment li posaria la llicència GPL v3  - mirar LICENSE.md

## COMPILAR EL PROGRAMA:

Només compila amb el gcc i potser amb el clang, i requereix cmake

Per instalar-lo amb windows es pot fer amb el mingw-w64

```bash
mkdir build
cd build
cmake ..
cmake --build .
```

Per executar-lo, només has d'escollir profunditat de perft
```bash
./chess 5
```


## ERRORS:

En aquesta posició:
8/8/2Pp3r/8/1K3p1k/8/4P1P1/1R6 b - - 0 3
si c5+ no veu bxc6

ja ho arreglaré


## INFO:

Només he programat les funcions de fer, des fer movimnet i generar moviments

En el test de perft ha sortit més ràpid que stockfish

qualsevol preguna em podeu demanar

Om
