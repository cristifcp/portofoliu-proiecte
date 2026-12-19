# Gestiune studenți — aplicație de consolă în C

Proiect academic simplu, funcțional și comentat, realizat pentru a exersa programarea structurată în C, alocarea dinamică a memoriei și lucrul cu fișiere binare.

## Ce face programul?

Programul administrează un catalog de studenți direct din consolă. Fiecare student are un **ID unic**, un **nume complet**, o **grupă** și o **notă** între 0 și 10.

Funcționalități:

- adăugarea unui student nou, cu verificarea unicității ID-ului și validarea datelor;
- afișarea tuturor studenților sub formă de tabel;
- căutarea unui student după ID;
- modificarea numelui, grupei și notei unui student existent;
- ștergerea unui student, numai după confirmare;
- salvarea automată a catalogului după fiecare modificare;
- salvarea manuală și reîncărcarea datelor din fișierul binar;
- pornirea cu catalogul salvat anterior, dacă fișierul există.

## Cum se compilează și se rulează?

### Cerințe

Un compilator C compatibil cu C11 și o consolă. Instrucțiunile de mai jos folosesc **GCC** (de exemplu MinGW-w64, w64devkit sau MSYS2 pe Windows).

Deschide un terminal în directorul `proiect1-gestiune-studenti` și rulează:

### Windows (PowerShell sau Git Bash)

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 main.c -o gestiune-studenti
```

Pornirea programului:

```powershell
.\gestiune-studenti.exe
```

În Git Bash:

```bash
./gestiune-studenti.exe
```

### Linux / macOS

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 main.c -o gestiune-studenti
./gestiune-studenti
```

Fișierul `gestiune-studenti.exe` (sau `gestiune-studenti` pe Linux/macOS) este generat la compilare și **nu trebuie urcat în Git**. El este exclus prin `.gitignore`, împreună cu fișierele obiect și cu datele locale.

## Meniu

| Opțiune | Acțiune |
|---:|---|
| 1 | Adaugă student |
| 2 | Afișează toți studenții |
| 3 | Caută student după ID |
| 4 | Modifică student |
| 5 | Șterge student |
| 6 | Salvează catalogul în fișierul binar |
| 7 | Reîncarcă datele din fișierul binar |
| 0 | Ieșire |

Exemplu de parcurgere: adaugă un student cu ID-ul `1001`, numele `Popescu Ana`, grupa `211` și nota `9.5`; apoi alege opțiunea `2` pentru afișare. Pentru a verifica persistența, oprește programul cu `0` și pornește-l din nou — studentul trebuie să apară în catalog.

## Persistența datelor

La prima modificare, programul creează în directorul de lucru fișierul binar **`studenti.dat`**. Acesta conține un antet cu semnătură, versiune și numărul de înregistrări, urmat de structurile `Student`.

Salvarea se face întâi în `studenti.dat.tmp`, iar apoi fișierul este înlocuit. Astfel, o eroare de scriere nu distruge imediat ultima versiune salvată. Ambele fișiere sunt locale și sunt ignorate de Git.

## Aspecte tehnice

- `Catalog` păstrează un pointer către zona alocată dinamic, numărul de studenți și capacitatea. Capacitatea crește prin `realloc`, de la 8 elemente, dublându-se când este necesar.
- Intrările sunt citite cu `fgets`, apoi validate cu `strtoul` / `strtod`; ID-ul trebuie să fie un întreg pozitiv, iar nota trebuie să fie cuprinsă între 0 și 10.
- Se resping ID-urile duplicate și textele mai lungi decât câmpurile structurii.
- La încărcare se verifică semnătura, versiunea, lungimea fișierului și unicitatea ID-urilor. Un fișier corupt nu înlocuiește catalogul aflat deja în memorie.
- La ieșire, memoria alocată este eliberată cu `free`.

## Structura directorului

```text
proiect1-gestiune-studenti/
├── main.c
└── README.md
```

## Testare

Programul a fost compilat fără avertizări cu `gcc -std=c11 -Wall -Wextra -Wpedantic -O2` (GCC 16.2.0, w64devkit, Windows) și testat pentru adăugare, afișare, căutare, modificare, ștergere, salvare, reîncărcare și pornire cu datele deja salvate.

## Posibile extinderi

Sortarea catalogului după nume sau notă, filtrarea pe grupă, export CSV și o interfață grafică. Acestea nu fac parte din versiunea actuală.
