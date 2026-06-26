# NI-KOP Úkol 1 - Srovnání GSAT a probSAT

Tomáš Peterka

## O projektu

Tento repozitář obsahuje implementaci a experimentální srovnání dvou lokálních SAT solverů - **GSAT** a **probSAT** - na obtížných instancích 3-SAT v rozsahu 20–75 proměnných. Cílem je určit, který algoritmus dospěje rychleji (v menším počtu iterací) k řešení, a zdůvodnit použité metody a metriky.

Experimenty probíhají na uniformně náhodných splnitelných instancích z benchmarků SATLIB (sady uf20-91, uf50-218, uf75-325) s ratio klauzulí blízko kritického bodu 3-SAT. Algoritmy jsou porovnávány při pevných parametrech dle zadání: GSAT `p = 0.4`, probSAT `c_m = 0`, `c_b = 2.3`.

Kompletní popis designu experimentu, metrik, výsledků, diskuse a závěrů je v reportu:

**[results/KOP_hw1_petert13.pdf](results/KOP_hw1_petert13.pdf)**

## Struktura repozitáře

| Cesta | Obsah |
|-------|-------|
| `src/` | Zdrojové kódy solverů (`gsat2`, `probSAT`), skript pro běh experimentů (`run_stats.sh`) a analýza (`sat_analysis.ipynb`) |
| `src/data/` | Benchmark instance (CNF) a surová data z experimentů |
| `results/` | Finální report experimentu (PDF) |

## Build

```bash
cd src
make
```
