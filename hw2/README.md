# KOP – Domácí úkol 2

Implementace lokálního prohledávání s **simulovaným žíháním** (Simulated Annealing) pro řešení instance **váženého maximálně uspokojitelného problému** (weighted max-SAT) ve formátu WUF.

Program `sasat` hledá přiřazení proměnných, které maximalizuje součet vah splněných proměnných při co nejmenším počtu nesplněných klauzulí. Podrobný popis algoritmu, volby parametrů a výsledky experimentů jsou uvedeny v dokumentu [results/KOP_hw2_petert13.pdf](results/KOP_hw2_petert13.pdf).

## Sestavení

Zdrojové kódy se nacházejí v adresáři `src`. Pro sestavení projektu použijte přiložený `Makefile`.

1. Přejděte do adresáře `src`:
   ```bash
   cd src
   ```

2. Spusťte kompilaci příkazem `make`:
   ```bash
   make
   ```

Po úspěšné kompilaci vznikne v adresáři `src` spustitelný soubor `sasat`.

### Použití

```bash
./sasat -c <cooling_factor> -n <iterations> <input_file>
```

## Automatizované experimenty

Součástí projektu je skript `experiment.py`, který slouží k hromadnému spouštění testů na sadách instancí.

Spuštění experimentu:
```bash
python3 experiment.py
```
