/*
 * Gestiune studenti - aplicatie de consola in C
 *
 * Proiect didactic pentru portofoliul de facultate.
 * Demonstreaza:
 *   - alocarea dinamica a memoriei (malloc / realloc / free);
 *   - lucrul cu structuri si tablouri de structuri;
 *   - validarea datelor citite de la tastatura;
 *   - persistenta datelor intr-un fisier binar.
 *
 * Compilare (GCC):
 *   gcc -std=c11 -Wall -Wextra -Wpedantic -O2 main.c -o gestiune-studenti
 */

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NUME_FISIER "studenti.dat"
#define NUME_TEMP   "studenti.dat.tmp"
#define SEMNATURA   "STUD01"
#define VERSIUNE    1u

#define MAX_NUME    80
#define MAX_GRUPA   32
#define MAX_LINIE   512

typedef struct {
    uint32_t id;
    char nume[MAX_NUME];
    char grupa[MAX_GRUPA];
    float nota;
} Student;

/*
 * Tabloul dinamic are trei componente:
 *   date       - zona alocata cu malloc/realloc;
 *   numar      - cate elemente sunt folosite;
 *   capacitate - cate elemente incap in zona alocata.
 */
typedef struct {
    Student *date;
    size_t numar;
    size_t capacitate;
} Catalog;

typedef struct {
    char semnatura[8];
    uint32_t versiune;
    uint32_t numar_studenti;
} AntetFisier;

/* Elimina spatiile de la inceputul si sfarsitul unui sir. */
static void elimina_spatii(char *sir)
{
    char *start = sir;
    size_t lungime;

    while (*start != '\0' && isspace((unsigned char)*start)) {
        ++start;
    }

    if (start != sir) {
        memmove(sir, start, strlen(start) + 1);
    }

    lungime = strlen(sir);
    while (lungime > 0 && isspace((unsigned char)sir[lungime - 1])) {
        sir[--lungime] = '\0';
    }
}

/* Citeste o linie intreaga si elimina terminatorul de linie. */
static int citeste_linie(const char *mesaj, char *destinatie, size_t dimensiune)
{
    int caracter;

    fputs(mesaj, stdout);
    fflush(stdout);

    if (fgets(destinatie, (int)dimensiune, stdin) == NULL) {
        return 0;
    }

    /* Daca linia nu incape in buffer, aruncam restul ei. */
    if (strchr(destinatie, '\n') == NULL && !feof(stdin)) {
        while ((caracter = getchar()) != '\n' && caracter != EOF) {
            /* se ignora restul liniei prea lungi */
        }
    }

    destinatie[strcspn(destinatie, "\r\n")] = '\0';
    return 1;
}

/*
 * Citeste un text, elimina spatiile exterioare si verifica:
 *   - daca textul poate fi gol (permite_gol);
 *   - daca lungimea incape in destinatie.
 * Returneaza 1 la succes si 0 daca intrarea s-a incheiat (EOF).
 */
static int citeste_text(const char *mesaj, char *destinatie,
                        size_t dimensiune, int permite_gol)
{
    char linie[MAX_LINIE];

    for (;;) {
        if (!citeste_linie(mesaj, linie, sizeof linie)) {
            return 0;
        }

        elimina_spatii(linie);

        if (linie[0] == '\0' && !permite_gol) {
            puts("  Textul nu poate fi gol. Incearca din nou.");
            continue;
        }

        if (strlen(linie) >= dimensiune) {
            printf("  Textul este prea lung (maximum %u caractere).\n",
                   (unsigned int)(dimensiune - 1));
            continue;
        }

        strcpy(destinatie, linie);
        return 1;
    }
}

/* Citeste un ID intreg pozitiv, fara caractere suplimentare. */
static int citeste_id(const char *mesaj, uint32_t *id)
{
    char linie[128];

    for (;;) {
        char *sfarsit;
        char *start;
        unsigned long valoare;

        if (!citeste_linie(mesaj, linie, sizeof linie)) {
            return 0;
        }

        start = linie;
        while (*start != '\0' && isspace((unsigned char)*start)) {
            ++start;
        }

        if (*start == '\0') {
            puts("  ID-ul nu poate fi gol. Incearca din nou.");
            continue;
        }

        if (*start == '-') {
            puts("  ID-ul trebuie sa fie un numar intreg pozitiv.");
            continue;
        }

        errno = 0;
        valoare = strtoul(start, &sfarsit, 10);
        while (*sfarsit != '\0' && isspace((unsigned char)*sfarsit)) {
            ++sfarsit;
        }

        if (errno == ERANGE || sfarsit == start || *sfarsit != '\0' ||
            valoare == 0 || valoare > UINT32_MAX) {
            puts("  ID invalid. Introdu un numar intreg pozitiv (ex. 1001).");
            continue;
        }

        *id = (uint32_t)valoare;
        return 1;
    }
}

/* Citeste o nota reala intre 0 si 10. */
static int citeste_nota(const char *mesaj, float *nota)
{
    char linie[128];

    for (;;) {
        char *sfarsit;
        char *start;
        double valoare;

        if (!citeste_linie(mesaj, linie, sizeof linie)) {
            return 0;
        }

        start = linie;
        while (*start != '\0' && isspace((unsigned char)*start)) {
            ++start;
        }

        if (*start == '\0') {
            puts("  Nota nu poate fi goala. Incearca din nou.");
            continue;
        }

        errno = 0;
        valoare = strtod(start, &sfarsit);
        while (*sfarsit != '\0' && isspace((unsigned char)*sfarsit)) {
            ++sfarsit;
        }

        if (errno == ERANGE || sfarsit == start || *sfarsit != '\0' ||
            valoare < 0.0 || valoare > 10.0) {
            puts("  Nota invalida. Introdu o valoare intre 0 si 10 (ex. 9.50).");
            continue;
        }

        *nota = (float)valoare;
        return 1;
    }
}

/* Citeste un raspuns de tip da/nu. Returneaza 0 la EOF. */
static int citeste_confirmare(const char *mesaj, int *confirmat)
{
    char linie[32];

    for (;;) {
        if (!citeste_linie(mesaj, linie, sizeof linie)) {
            return 0;
        }

        elimina_spatii(linie);

        if (linie[0] == 'd' || linie[0] == 'D') {
            *confirmat = 1;
            return 1;
        }
        if (linie[0] == 'n' || linie[0] == 'N') {
            *confirmat = 0;
            return 1;
        }

        puts("  Raspunde cu d (da) sau n (nu).");
    }
}

/* Asigura loc pentru cel putin 'necesar' studenti in tabloul dinamic. */
static int asigura_capacitate(Catalog *catalog, size_t necesar)
{
    size_t noua_capacitate;
    Student *nou;

    if (necesar <= catalog->capacitate) {
        return 1;
    }

    noua_capacitate = (catalog->capacitate == 0) ? 8 : catalog->capacitate;
    while (noua_capacitate < necesar) {
        if (noua_capacitate > SIZE_MAX / 2) {
            return 0;
        }
        noua_capacitate *= 2;
    }

    nou = realloc(catalog->date, noua_capacitate * sizeof *nou);
    if (nou == NULL) {
        return 0;
    }

    catalog->date = nou;
    catalog->capacitate = noua_capacitate;
    return 1;
}

/* Cauta un student dupa ID. Returneaza adresa sau NULL. */
static Student *gaseste_student(Catalog *catalog, uint32_t id)
{
    size_t i;

    for (i = 0; i < catalog->numar; ++i) {
        if (catalog->date[i].id == id) {
            return &catalog->date[i];
        }
    }
    return NULL;
}

static void afiseaza_student(const Student *student)
{
    printf("  ID: %-8u | Nume: %-32s | Grupa: %-10s | Nota: %.2f\n",
           student->id, student->nume, student->grupa,
           (double)student->nota);
}

static void afiseaza_rand_tabel(const Student *student)
{
    printf("  %-8u | %-32s | %-10s | %6.2f\n",
           student->id, student->nume, student->grupa,
           (double)student->nota);
}

static void afiseaza_toti_studentii(const Catalog *catalog)
{
    size_t i;

    if (catalog->numar == 0) {
        puts("  Catalogul este gol. Adauga un student cu optiunea 1.");
        return;
    }

    printf("\n  %-8s | %-32s | %-10s | %6s\n",
           "ID", "Nume", "Grupa", "Nota");
    puts("  ---------+----------------------------------+------------+------");
    for (i = 0; i < catalog->numar; ++i) {
        afiseaza_rand_tabel(&catalog->date[i]);
    }
    printf("  Total: %u student(i).\n", (unsigned int)catalog->numar);
}

/*
 * Salveaza catalogul in format binar:
 *   antet (semnatura, versiune, numar de inregistrari), apoi structurile Student.
 * Se scrie intai intr-un fisier temporar, care este apoi redenumit.
 */
static int salveaza_catalog(const Catalog *catalog)
{
    FILE *fisier;
    AntetFisier antet;
    size_t i;

    if (catalog->numar > UINT32_MAX) {
        puts("  Catalogul este prea mare pentru formatul de fisiere folosit.");
        return 0;
    }

    fisier = fopen(NUME_TEMP, "wb");
    if (fisier == NULL) {
        printf("  Eroare: nu pot deschide fisierul '%s' pentru scriere.\n", NUME_TEMP);
        return 0;
    }

    memset(&antet, 0, sizeof antet);
    memcpy(antet.semnatura, SEMNATURA, strlen(SEMNATURA));
    antet.versiune = VERSIUNE;
    antet.numar_studenti = (uint32_t)catalog->numar;

    if (fwrite(&antet, sizeof antet, 1, fisier) != 1) {
        fclose(fisier);
        remove(NUME_TEMP);
        puts("  Eroare la scrierea antetului fisierului binar.");
        return 0;
    }

    for (i = 0; i < catalog->numar; ++i) {
        if (fwrite(&catalog->date[i], sizeof catalog->date[i], 1, fisier) != 1) {
            fclose(fisier);
            remove(NUME_TEMP);
            puts("  Eroare la scrierea datelor in fisierul binar.");
            return 0;
        }
    }

    if (fclose(fisier) != 0) {
        remove(NUME_TEMP);
        puts("  Eroare la inchiderea fisierului binar.");
        return 0;
    }

    remove(NUME_FISIER);
    if (rename(NUME_TEMP, NUME_FISIER) != 0) {
        remove(NUME_TEMP);
        printf("  Eroare: nu pot inlocui fisierul '%s'.\n", NUME_FISIER);
        return 0;
    }

    return 1;
}

/*
 * Incarca fisierul binar. Returneaza:
 *   1  - incarcare reusita;
 *   0  - fisierul nu exista (catalogul curent ramane neatins);
 *  -1  - fisier invalid sau eroare de citire/alocare.
 */
static int incarca_catalog(Catalog *catalog)
{
    FILE *fisier;
    AntetFisier antet;
    Catalog incarcat = {NULL, 0, 0};
    size_t i;
    int rezultat = -1;

    fisier = fopen(NUME_FISIER, "rb");
    if (fisier == NULL) {
        if (errno == ENOENT) {
            return 0;
        }
        printf("  Eroare la deschiderea fisierului '%s'.\n", NUME_FISIER);
        return -1;
    }

    if (fread(&antet, sizeof antet, 1, fisier) != 1) {
        puts("  Fisierul binar este gol sau are un antet incomplet.");
        goto inchide;
    }

    if (memcmp(antet.semnatura, SEMNATURA, strlen(SEMNATURA)) != 0 ||
        antet.versiune != VERSIUNE) {
        puts("  Fisierul nu are formatul asteptat (semnatura/versiune invalida).");
        goto inchide;
    }

    if (antet.numar_studenti > 100000u) {
        puts("  Numarul de inregistrari din fisier este nerealist.");
        goto inchide;
    }

    if (antet.numar_studenti > 0 &&
        !asigura_capacitate(&incarcat, antet.numar_studenti)) {
        puts("  Memorie insuficienta pentru incarcarea catalogului.");
        goto inchide;
    }

    for (i = 0; i < antet.numar_studenti; ++i) {
        Student student;
        size_t j;

        if (fread(&student, sizeof student, 1, fisier) != 1) {
            puts("  Fisierul binar este trunchiat sau corupt.");
            goto elibereaza;
        }

        /* Protectie pentru fisiere care nu ar avea terminator NULL. */
        student.nume[MAX_NUME - 1] = '\0';
        student.grupa[MAX_GRUPA - 1] = '\0';
        if (student.nume[0] == '\0' || student.grupa[0] == '\0') {
            puts("  Fisierul binar contine inregistrari invalide.");
            goto elibereaza;
        }

        for (j = 0; j < incarcat.numar; ++j) {
            if (incarcat.date[j].id == student.id) {
                puts("  Fisierul binar contine ID-uri duplicate.");
                goto elibereaza;
            }
        }

        incarcat.date[incarcat.numar++] = student;
    }

    free(catalog->date);
    *catalog = incarcat;
    incarcat.date = NULL;
    rezultat = 1;
    goto inchide;

elibereaza:
    free(incarcat.date);

inchide:
    fclose(fisier);
    return rezultat;
}

/* Adauga un student nou. Returneaza 1 (adaugat), 0 (fara modificare) sau -1 (EOF). */
static int adauga_student(Catalog *catalog)
{
    Student student;

    memset(&student, 0, sizeof student);

    for (;;) {
        if (!citeste_id("  ID student: ", &student.id)) {
            return -1;
        }
        if (gaseste_student(catalog, student.id) != NULL) {
            printf("  Exista deja un student cu ID-ul %u. Alege alt ID.\n",
                   student.id);
            continue;
        }
        break;
    }

    if (!citeste_text("  Nume complet: ", student.nume,
                      sizeof student.nume, 0)) {
        return -1;
    }
    if (!citeste_text("  Grupa: ", student.grupa,
                      sizeof student.grupa, 0)) {
        return -1;
    }
    if (!citeste_nota("  Nota (0-10): ", &student.nota)) {
        return -1;
    }

    if (!asigura_capacitate(catalog, catalog->numar + 1)) {
        puts("  Memorie insuficienta. Studentul nu a fost adaugat.");
        return 0;
    }

    catalog->date[catalog->numar++] = student;
    printf("  Studentul '%s' a fost adaugat.\n", student.nume);
    return 1;
}

/* Cauta si afiseaza un student. Returneaza 0 la EOF, altfel 1. */
static int cauta_student(Catalog *catalog)
{
    uint32_t id;
    Student *student;

    if (!citeste_id("  ID-ul cautat: ", &id)) {
        return 0;
    }

    student = gaseste_student(catalog, id);
    if (student == NULL) {
        printf("  Nu exista niciun student cu ID-ul %u.\n", id);
    } else {
        puts("  Student gasit:");
        afiseaza_student(student);
    }
    return 1;
}

/* Modifica numele, grupa si nota unui student existent. */
static int modifica_student(Catalog *catalog)
{
    uint32_t id;
    Student *student;
    char nume_nou[MAX_NUME];
    char grupa_noua[MAX_GRUPA];
    float nota_noua;

    if (!citeste_id("  ID-ul studentului de modificat: ", &id)) {
        return -1;
    }

    student = gaseste_student(catalog, id);
    if (student == NULL) {
        printf("  Nu exista niciun student cu ID-ul %u.\n", id);
        return 0;
    }

    puts("  Datele actuale:");
    afiseaza_student(student);
    puts("  Introdu noile valori:");

    if (!citeste_text("  Nume complet: ", nume_nou, sizeof nume_nou, 0) ||
        !citeste_text("  Grupa: ", grupa_noua, sizeof grupa_noua, 0) ||
        !citeste_nota("  Nota (0-10): ", &nota_noua)) {
        return -1;
    }

    strcpy(student->nume, nume_nou);
    strcpy(student->grupa, grupa_noua);
    student->nota = nota_noua;
    printf("  Datele studentului cu ID-ul %u au fost actualizate.\n", id);
    return 1;
}

/* Sterge un student dupa ID, numai dupa confirmare. */
static int sterge_student(Catalog *catalog)
{
    uint32_t id;
    size_t i;
    int confirmat;
    char mesaj[160];

    if (!citeste_id("  ID-ul studentului de sters: ", &id)) {
        return -1;
    }

    for (i = 0; i < catalog->numar; ++i) {
        if (catalog->date[i].id == id) {
            break;
        }
    }

    if (i == catalog->numar) {
        printf("  Nu exista niciun student cu ID-ul %u.\n", id);
        return 0;
    }

    snprintf(mesaj, sizeof mesaj,
             "  Stergi studentul '%s' (ID %u)? (d/n): ",
             catalog->date[i].nume, id);
    if (!citeste_confirmare(mesaj, &confirmat)) {
        return -1;
    }

    if (!confirmat) {
        puts("  Stergere anulata.");
        return 0;
    }

    if (i + 1 < catalog->numar) {
        memmove(&catalog->date[i], &catalog->date[i + 1],
                (catalog->numar - i - 1) * sizeof catalog->date[0]);
    }
    catalog->numar--;
    printf("  Studentul cu ID-ul %u a fost sters.\n", id);
    return 1;
}

static void afiseaza_meniu(const Catalog *catalog)
{
    printf("\n================ GESTIUNE STUDENTI ================\n");
    printf("  Studenti in catalog: %u\n", (unsigned int)catalog->numar);
    puts("  1. Adauga student");
    puts("  2. Afiseaza toti studentii");
    puts("  3. Cauta student dupa ID");
    puts("  4. Modifica student");
    puts("  5. Sterge student");
    puts("  6. Salveaza catalogul in fisierul binar");
    puts("  7. Reincarca datele din fisierul binar");
    puts("  0. Iesire");
    puts("===================================================");
    puts("Modificarile sunt salvate automat in studenti.dat.");
}

int main(void)
{
    Catalog catalog = {NULL, 0, 0};
    int incarcare;
    int ruleaza = 1;

    incarcare = incarca_catalog(&catalog);
    if (incarcare == 1) {
        printf("Catalog incarcat din '%s': %u student(i).\n",
               NUME_FISIER, (unsigned int)catalog.numar);
    } else if (incarcare == 0) {
        puts("Fisierul studenti.dat nu exista inca; se porneste cu un catalog gol.");
    } else {
        puts("Catalogul nu a putut fi incarcat; se porneste cu un catalog gol.");
    }

    while (ruleaza) {
        char optiune[32];
        int rezultat;

        afiseaza_meniu(&catalog);
        if (!citeste_linie("Alege o optiune: ", optiune, sizeof optiune)) {
            puts("\nIntrarea s-a incheiat. La revedere!");
            break;
        }
        elimina_spatii(optiune);

        if (strlen(optiune) != 1) {
            puts("Optiune invalida. Alege un numar din meniu.");
            continue;
        }

        switch (optiune[0]) {
        case '1':
            rezultat = adauga_student(&catalog);
            if (rezultat < 0) {
                puts("\nIntrarea s-a incheiat. La revedere!");
                ruleaza = 0;
                break;
            }
            if (rezultat > 0 && !salveaza_catalog(&catalog)) {
                puts("  Atentie: modificarea nu a putut fi salvata pe disc.");
            }
            break;

        case '2':
            afiseaza_toti_studentii(&catalog);
            break;

        case '3':
            if (!cauta_student(&catalog)) {
                puts("\nIntrarea s-a incheiat. La revedere!");
                ruleaza = 0;
            }
            break;

        case '4':
            rezultat = modifica_student(&catalog);
            if (rezultat < 0) {
                puts("\nIntrarea s-a incheiat. La revedere!");
                ruleaza = 0;
                break;
            }
            if (rezultat > 0 && !salveaza_catalog(&catalog)) {
                puts("  Atentie: modificarea nu a putut fi salvata pe disc.");
            }
            break;

        case '5':
            rezultat = sterge_student(&catalog);
            if (rezultat < 0) {
                puts("\nIntrarea s-a incheiat. La revedere!");
                ruleaza = 0;
                break;
            }
            if (rezultat > 0 && !salveaza_catalog(&catalog)) {
                puts("  Atentie: modificarea nu a putut fi salvata pe disc.");
            }
            break;

        case '6':
            if (salveaza_catalog(&catalog)) {
                printf("  Catalogul a fost salvat in '%s' (%u student(i)).\n",
                       NUME_FISIER, (unsigned int)catalog.numar);
            }
            break;

        case '7':
            incarcare = incarca_catalog(&catalog);
            if (incarcare == 1) {
                printf("  Catalog reincarcat din '%s': %u student(i).\n",
                       NUME_FISIER, (unsigned int)catalog.numar);
            } else if (incarcare == 0) {
                puts("  Fisierul studenti.dat nu exista.");
            } else {
                puts("  Incarcarea a esuat; catalogul din memorie a ramas neschimbat.");
            }
            break;

        case '0':
            puts("La revedere!");
            ruleaza = 0;
            break;

        default:
            puts("Optiune invalida. Alege un numar din meniu.");
            break;
        }
    }

    free(catalog.date);
    return 0;
}
