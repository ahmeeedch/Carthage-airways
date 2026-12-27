
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "vol.h"

/* ================= Donnees (privees a ce fichier) ================= */
static Vol         vols[MAX_VOLS];
static Avion       avions[MAX_AVIONS];
static Aeroport    aeroports[MAX_AEROPORTS];
static Membre      membres[MAX_MEMBRES];
static Reservation reservations[MAX_RESERVATIONS];
static int nb_vols = 0, nb_avions = 0, nb_aeroports = 0;
static int nb_membres = 0, nb_reservations = 0;

/* ================= Saisie ================= */
void lire_texte(const char *invite, char *dest, int taille)
{
    printf("%s", invite);
    fflush(stdout);
    if (fgets(dest, taille, stdin) == NULL) {       /* fin de saisie (Ctrl+D) */
        printf("\n");
        exit(0);
    }
    if (strchr(dest, '\n') == NULL) {               /* ligne trop longue : on vide */
        int c;
        while ((c = getchar()) != '\n' && c != EOF) { }
    }
    dest[strcspn(dest, "\r\n")] = '\0';
}

int lire_entier(const char *invite)
{
    char buf[64];
    int n;
    for (;;) {
        lire_texte(invite, buf, sizeof buf);
        if (sscanf(buf, "%d", &n) == 1) return n;
        printf("  Entree invalide, recommencez.\n");
    }
}

static int confirmer(const char *invite)
{
    char buf[16];
    lire_texte(invite, buf, sizeof buf);
    return tolower((unsigned char)buf[0]) == 'o';
}

/* ================= Outils texte ================= */
static int egal_ci(const char *a, const char *b)
{
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
        a++; b++;
    }
    return *a == *b;
}

static int contient_ci(const char *texte, const char *motif)
{
    size_t n = strlen(motif), i, j;
    size_t t = strlen(texte);
    if (n == 0) return 1;
    for (i = 0; i + n <= t; i++) {
        for (j = 0; j < n; j++)
            if (tolower((unsigned char)texte[i + j]) != tolower((unsigned char)motif[j])) break;
        if (j == n) return 1;
    }
    return 0;
}

static void en_majuscules(char *s)
{
    for (; *s; s++) *s = (char)toupper((unsigned char)*s);
}

/* ================= Dates et heures ================= */
static int date_valide(Date d)
{
    static const int jm[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    int max;
    if (d.annee < 2000 || d.annee > 2100 || d.mois < 1 || d.mois > 12) return 0;
    max = jm[d.mois - 1];
    if (d.mois == 2 && ((d.annee % 4 == 0 && d.annee % 100 != 0) || d.annee % 400 == 0))
        max = 29;
    return d.jour >= 1 && d.jour <= max;
}

static int analyser_date(const char *s, Date *d)
{
    Date t;
    if (sscanf(s, "%d/%d/%d", &t.jour, &t.mois, &t.annee) != 3) return 0;
    if (!date_valide(t)) return 0;
    *d = t;
    return 1;
}

static int analyser_heure(const char *s, Heure *h)
{
    Heure t;
    if (sscanf(s, "%d:%d", &t.heure, &t.minute) != 2) return 0;
    if (t.heure < 0 || t.heure > 23 || t.minute < 0 || t.minute > 59) return 0;
    *h = t;
    return 1;
}

static int date_egale(Date a, Date b)
{
    return a.jour == b.jour && a.mois == b.mois && a.annee == b.annee;
}

static int minutes_du_jour(Heure h) { return h.heure * 60 + h.minute; }

/* duree = heure d'arrivee - heure de depart (calcul automatique) */
static int calculer_duree(Heure dep, Heure arr)
{
    return minutes_du_jour(arr) - minutes_du_jour(dep);
}

static void duree_texte(int minutes, char *out, size_t n)
{
    snprintf(out, n, "%d h %02d min", minutes / 60, minutes % 60);
}

/* ================= Recherches internes ================= */
static int trouver_vol(const char *numero)
{
    int i;
    for (i = 0; i < nb_vols; i++)
        if (egal_ci(vols[i].numero, numero)) return i;
    return -1;
}

static Avion *chercher_avion(int id)
{
    int i;
    for (i = 0; i < nb_avions; i++)
        if (avions[i].id == id) return &avions[i];
    return NULL;
}

static int chercher_aeroport(const char *ville)
{
    int i;
    for (i = 0; i < nb_aeroports; i++)
        if (egal_ci(aeroports[i].ville, ville)) return i;
    return -1;
}

/* numero du vol auquel l'avion est affecte, ou -1 s'il est libre */
static int vol_de_avion(int id_avion)
{
    int i;
    for (i = 0; i < nb_vols; i++)
        if (vols[i].id_avion == id_avion) return i;
    return -1;
}

static int compter_reservations(const char *numero)
{
    int i, n = 0;
    for (i = 0; i < nb_reservations; i++)
        if (reservations[i].actif && strcmp(reservations[i].numero_vol, numero) == 0) n++;
    return n;
}

static int compter_equipage(const char *numero)
{
    int i, n = 0;
    for (i = 0; i < nb_membres; i++)
        if (strcmp(membres[i].vol, numero) == 0) n++;
    return n;
}

static void nom_avion(int id, char *out, size_t n)
{
    Avion *a = (id > 0) ? chercher_avion(id) : NULL;
    if (a) snprintf(out, n, "%s %s", a->modele, a->immat);
    else   snprintf(out, n, "Non affecte");
}

/* ================= Initialisation (donnees des maquettes) ================= */
static void init_aeroport(const char *ville, int ouvert)
{
    strcpy(aeroports[nb_aeroports].ville, ville);
    aeroports[nb_aeroports].ouvert = ouvert;
    nb_aeroports++;
}

static void init_avion(const char *modele, const char *immat, int capacite)
{
    avions[nb_avions].id = nb_avions + 1;
    strcpy(avions[nb_avions].modele, modele);
    strcpy(avions[nb_avions].immat, immat);
    avions[nb_avions].capacite = capacite;
    nb_avions++;
}

static void init_membre(const char *nom, const char *fonction, const char *vol)
{
    membres[nb_membres].id = nb_membres + 1;
    strcpy(membres[nb_membres].nom, nom);
    strcpy(membres[nb_membres].fonction, fonction);
    strcpy(membres[nb_membres].vol, vol);
    nb_membres++;
}

static void init_vol(const char *num, const char *dep, const char *dest,
                     int j, int m, int a, int h1, int m1, int h2, int m2,
                     int passagers, int id_avion)
{
    Vol *v = &vols[nb_vols++];
    strcpy(v->numero, num);
    strcpy(v->depart, dep);
    strcpy(v->destination, dest);
    v->date.jour = j; v->date.mois = m; v->date.annee = a;
    v->hdep.heure = h1; v->hdep.minute = m1;
    v->harr.heure = h2; v->harr.minute = m2;
    v->duree = calculer_duree(v->hdep, v->harr);
    v->nb_passagers = passagers;
    v->id_avion = id_avion;
}

static void init_reservation(const char *num, const char *passager)
{
    Reservation *r = &reservations[nb_reservations];
    r->id = nb_reservations + 1;
    strcpy(r->numero_vol, num);
    strcpy(r->passager, passager);
    r->actif = 1;
    nb_reservations++;
}

void initialiser_donnees(void)
{
    init_aeroport("Tunis", 1);   init_aeroport("Djerba", 1);
    init_aeroport("Monastir", 1);init_aeroport("Paris", 1);
    init_aeroport("Lyon", 1);    init_aeroport("Rome", 1);
    init_aeroport("Istanbul", 1);init_aeroport("Marseille", 1);
    init_aeroport("Alger", 0);                         /* ferme : pour tester */

    init_avion("A320",  "TS-IMA", 180);
    init_avion("B737",  "TS-IOK", 160);
    init_avion("ATR72", "TS-LBA",  70);
    init_avion("A320",  "TS-IMB", 180);
    init_avion("A319",  "TS-IMC", 140);                /* libre au depart */
    init_avion("ATR72", "TS-LBB",  70);                /* libre au depart */

    init_vol("TU101", "Tunis",    "Paris",     3,11,2026,  8,15, 11, 0, 150, 1);
    init_vol("TU107", "Tunis",    "Paris",     3,11,2026, 15,40, 18,30, 120, 0);
    init_vol("TU205", "Tunis",    "Lyon",      3,11,2026, 10,30, 12,40, 120, 2);
    init_vol("TU318", "Tunis",    "Istanbul",  4,11,2026,  6,50, 10, 5, 100, 0);
    init_vol("TU412", "Djerba",   "Marseille", 4,11,2026, 14, 0, 16,20,  60, 3);
    init_vol("TU530", "Tunis",    "Rome",      5,11,2026,  9,40, 11,10, 140, 4);
    init_vol("TU624", "Monastir", "Paris",     6,11,2026, 12,25, 15,15, 130, 0);

    init_membre("Ali Ben Salah",   "Pilote",   "TU101");
    init_membre("Sara Mansour",    "Copilote", "TU101");
    init_membre("Nour Gharbi",     "Hotesse",  "TU101");
    init_membre("Karim Trabelsi",  "Steward",  "TU101");
    init_membre("Mariem Jlassi",   "Hotesse",  "TU101");
    init_membre("Youssef Ayari",   "Pilote",   "");
    init_membre("Ines Bouaziz",    "Copilote", "");
    init_membre("Hedi Saidi",      "Steward",  "");

    init_reservation("TU101", "Amine Khelifi");
    init_reservation("TU101", "Leila Hamdi");
    init_reservation("TU101", "Omar Dridi");
    init_reservation("TU107", "Rania Mejri");
}

/* ================= Affichage ================= */
static void afficher_en_tete(void)
{
    printf("\n  %-6s %-10s %-10s %-10s %-5s %-5s %-11s %s\n",
           "N VOL", "DEPART", "DEST.", "DATE", "DEP.", "ARR.", "DUREE", "AVION");
    printf("  ------------------------------------------------------------------------------\n");
}

static void afficher_ligne(const Vol *v)
{
    char dur[32], av[LG_TXT * 2];
    duree_texte(v->duree, dur, sizeof dur);
    nom_avion(v->id_avion, av, sizeof av);
    printf("  %-6s %-10s %-10s %02d/%02d/%04d %02d:%02d %02d:%02d %-11s %s\n",
           v->numero, v->depart, v->destination,
           v->date.jour, v->date.mois, v->date.annee,
           v->hdep.heure, v->hdep.minute, v->harr.heure, v->harr.minute,
           dur, av);
}

static void afficher_details(const Vol *v)
{
    char dur[32], av[LG_TXT * 2];
    duree_texte(v->duree, dur, sizeof dur);
    nom_avion(v->id_avion, av, sizeof av);
    printf("\n  ===== Details du vol %s =====\n", v->numero);
    printf("  Depart           : %s - %02d/%02d/%04d - %02d:%02d\n", v->depart,
           v->date.jour, v->date.mois, v->date.annee, v->hdep.heure, v->hdep.minute);
    printf("  Arrivee          : %s - %02d/%02d/%04d - %02d:%02d\n", v->destination,
           v->date.jour, v->date.mois, v->date.annee, v->harr.heure, v->harr.minute);
    printf("  Duree (calculee) : %s\n", dur);
    printf("  Passagers prevus : %d\n", v->nb_passagers);
    printf("  Avion            : %s\n", av);
}

void afficher_vols(void)
{
    int i;
    printf("\n--- Liste des vols ---");
    if (nb_vols == 0) { printf("\n  Aucun vol.\n"); return; }
    afficher_en_tete();
    for (i = 0; i < nb_vols; i++) afficher_ligne(&vols[i]);
    printf("\n  %d vol(s) affiche(s)\n", nb_vols);
}

/* ================= Recherche / filtrage ================= */
/* Lit une date facultative : 1 si saisie valide, 0 si vide */
static int lire_date_facultative(const char *invite, Date *d)
{
    char buf[32];
    for (;;) {
        lire_texte(invite, buf, sizeof buf);
        if (!buf[0]) return 0;
        if (analyser_date(buf, d)) return 1;
        printf("  Date invalide (format jj/mm/aaaa).\n");
    }
}

static int correspond(const Vol *v, const char *txt, const char *dep,
                      const char *dest, const Date *d)
{
    if (txt[0] && !contient_ci(v->numero, txt) && !contient_ci(v->depart, txt)
               && !contient_ci(v->destination, txt)) return 0;
    if (dep[0]  && !contient_ci(v->depart, dep))          return 0;
    if (dest[0] && !contient_ci(v->destination, dest))    return 0;
    if (d && !date_egale(v->date, *d))                    return 0;
    return 1;
}

void filtrer_vols(void)
{
    char txt[LG_TXT], dep[LG_TXT], dest[LG_TXT];
    Date d;
    int a_date, i, n = 0;

    printf("\n--- Rechercher / filtrer les vols (Entree = ignorer le critere) ---\n");
    lire_texte("  Recherche (n de vol, ville) : ", txt, sizeof txt);
    lire_texte("  Ville de depart             : ", dep, sizeof dep);
    lire_texte("  Destination                 : ", dest, sizeof dest);
    a_date = lire_date_facultative("  Date (jj/mm/aaaa)           : ", &d);

    for (i = 0; i < nb_vols; i++)
        if (correspond(&vols[i], txt, dep, dest, a_date ? &d : NULL)) {
            if (n == 0) afficher_en_tete();
            afficher_ligne(&vols[i]);
            n++;
        }
    if (n == 0) printf("\n  Aucun vol ne correspond aux criteres.\n");
    else        printf("\n  %d vol(s) trouve(s)\n", n);
}

/* ================= Saisie des champs d'un vol ================= */
static void saisir_ville(const char *lib, char *champ, int garder)
{
    char inv[100], buf[LG_TXT];
    for (;;) {
        if (garder) snprintf(inv, sizeof inv, "  %s [%s] : ", lib, champ);
        else        snprintf(inv, sizeof inv, "  %s : ", lib);
        lire_texte(inv, buf, sizeof buf);
        if (buf[0]) { strcpy(champ, buf); return; }
        if (garder) return;
        printf("  Champ obligatoire.\n");
    }
}

static void saisir_date(const char *lib, Date *d, int garder)
{
    char inv[100], buf[32];
    Date t;
    for (;;) {
        if (garder)
            snprintf(inv, sizeof inv, "  %s [%02d/%02d/%04d] : ", lib, d->jour, d->mois, d->annee);
        else
            snprintf(inv, sizeof inv, "  %s (jj/mm/aaaa) : ", lib);
        lire_texte(inv, buf, sizeof buf);
        if (!buf[0] && garder) return;
        if (analyser_date(buf, &t)) { *d = t; return; }
        printf("  Date invalide (format jj/mm/aaaa).\n");
    }
}

static void saisir_heure(const char *lib, Heure *h, int garder)
{
    char inv[100], buf[32];
    Heure t;
    for (;;) {
        if (garder)
            snprintf(inv, sizeof inv, "  %s [%02d:%02d] : ", lib, h->heure, h->minute);
        else
            snprintf(inv, sizeof inv, "  %s (hh:mm) : ", lib);
        lire_texte(inv, buf, sizeof buf);
        if (!buf[0] && garder) return;
        if (analyser_heure(buf, &t)) { *h = t; return; }
        printf("  Heure invalide (format hh:mm).\n");
    }
}

static void saisir_passagers(int *n, int garder)
{
    char inv[100], buf[32];
    int t;
    for (;;) {
        if (garder) snprintf(inv, sizeof inv, "  Passagers prevus [%d] : ", *n);
        else        snprintf(inv, sizeof inv, "  Passagers prevus : ");
        lire_texte(inv, buf, sizeof buf);
        if (!buf[0] && garder) return;
        if (sscanf(buf, "%d", &t) == 1 && t >= 0) { *n = t; return; }
        printf("  Nombre invalide.\n");
    }
}

static void saisir_champs(Vol *v, int garder)
{
    if (garder) printf("  (Entree = conserver la valeur entre crochets)\n");
    saisir_ville("Ville de depart", v->depart, garder);
    saisir_ville("Destination", v->destination, garder);
    saisir_date("Date du vol", &v->date, garder);
    saisir_heure("Heure de depart", &v->hdep, garder);
    saisir_heure("Heure d'arrivee", &v->harr, garder);
    saisir_passagers(&v->nb_passagers, garder);
}

/* ================= Option 1 : controles de coherence ================= */
/* Verifie l'existence et l'ouverture d'un aeroport, normalise le nom */
static int verifier_aeroport(char *ville, const char *role)
{
    int k = chercher_aeroport(ville);
    if (k < 0) {
        printf("   [X]  Aeroport de %s inconnu : %s\n", role, ville);
        return 0;
    }
    strcpy(ville, aeroports[k].ville);
    if (!aeroports[k].ouvert) {
        printf("   [X]  Aeroport de %s ferme : %s\n", role, ville);
        return 0;
    }
    printf("   [OK] Aeroport de %s ouvert : %s\n", role, ville);
    return 1;
}

static int controler_coherence(Vol *v)
{
    int ok = 1;

    printf("\n  Controles de coherence :\n");

    if (egal_ci(v->depart, v->destination)) {
        printf("   [X]  La ville de depart doit etre differente de la destination\n");
        ok = 0;
    } else {
        printf("   [OK] Depart different de la destination\n");
    }

    if (minutes_du_jour(v->harr) <= minutes_du_jour(v->hdep)) {
        printf("   [X]  L'heure d'arrivee doit etre posterieure a l'heure de depart\n");
        ok = 0;
    } else {
        printf("   [OK] Heure d'arrivee posterieure a l'heure de depart\n");
    }

    if (!verifier_aeroport(v->depart, "depart"))      ok = 0;
    if (!verifier_aeroport(v->destination, "arrivee")) ok = 0;

    if (ok) {
        char dur[32];
        v->duree = calculer_duree(v->hdep, v->harr);
        duree_texte(v->duree, dur, sizeof dur);
        printf("   [OK] Duree calculee automatiquement : %s\n", dur);
    }
    return ok;
}

/* ================= Ajouter un vol ================= */
void ajouter_vol(void)
{
    Vol v;
    char num[LG_NUM];
    int garder = 0;

    printf("\n--- Ajouter un vol ---\n");
    if (nb_vols >= MAX_VOLS) { printf("  [!] Nombre maximal de vols atteint.\n"); return; }

    for (;;) {                                    /* unicite du numero */
        lire_texte("  N de vol (Entree = annuler) : ", num, sizeof num);
        if (!num[0]) { printf("  Ajout annule.\n"); return; }
        en_majuscules(num);
        if (trouver_vol(num) == -1) break;
        printf("  [!] Ce numero de vol existe deja. Il doit etre unique.\n");
    }

    memset(&v, 0, sizeof v);
    strcpy(v.numero, num);
    v.date.jour = 1; v.date.mois = 1; v.date.annee = 2026;

    for (;;) {
        saisir_champs(&v, garder);
        if (controler_coherence(&v)) break;
        if (!confirmer("\n  Corriger la saisie ? (o/n) : ")) {
            printf("  Ajout annule.\n");
            return;
        }
        garder = 1;
    }

    vols[nb_vols++] = v;
    printf("\n  Vol %s enregistre.\n", v.numero);
}

/* ================= Modifier un vol ================= */
void modifier_vol(void)
{
    char num[LG_NUM], nouveau[LG_NUM], ancien[LG_NUM];
    Vol v;
    int i, k;

    printf("\n--- Modifier un vol ---\n");
    lire_texte("  N de vol a modifier : ", num, sizeof num);
    en_majuscules(num);
    i = trouver_vol(num);
    if (i < 0) { printf("  [!] Vol introuvable.\n"); return; }

    v = vols[i];
    strcpy(ancien, v.numero);
    printf("\n  Modification du vol %s\n", ancien);

    for (;;) {                                    /* numero : unique */
        char inv[64];
        snprintf(inv, sizeof inv, "  N de vol [%s] : ", ancien);
        lire_texte(inv, nouveau, sizeof nouveau);
        if (!nouveau[0]) break;
        en_majuscules(nouveau);
        k = trouver_vol(nouveau);
        if (k == -1 || k == i) { strcpy(v.numero, nouveau); break; }
        printf("  [!] Ce numero de vol existe deja.\n");
    }

    for (;;) {
        saisir_champs(&v, 1);
        if (controler_coherence(&v)) break;
        if (!confirmer("\n  Corriger la saisie ? (o/n) : ")) {
            printf("  Modification annulee.\n");
            return;
        }
    }

    /* un avion devenu trop petit est libere */
    if (v.id_avion > 0) {
        Avion *a = chercher_avion(v.id_avion);
        if (a && a->capacite < v.nb_passagers) {
            printf("  [!] L'avion %s %s (%d places) est insuffisant pour %d passagers : il est libere.\n",
                   a->modele, a->immat, a->capacite, v.nb_passagers);
            v.id_avion = 0;
        }
    }

    /* si le numero change, on met a jour reservations et equipage */
    if (strcmp(ancien, v.numero) != 0) {
        for (k = 0; k < nb_reservations; k++)
            if (strcmp(reservations[k].numero_vol, ancien) == 0)
                strcpy(reservations[k].numero_vol, v.numero);
        for (k = 0; k < nb_membres; k++)
            if (strcmp(membres[k].vol, ancien) == 0)
                strcpy(membres[k].vol, v.numero);
    }

    vols[i] = v;
    printf("\n  Vol %s modifie.\n", v.numero);
}

/* ================= Option 2 : annulation en cascade ================= */
void supprimer_vol(void)
{
    char num[LG_NUM], av[LG_TXT * 2];
    int i, k, nres, nequ;
    const Vol *v;

    printf("\n--- Annuler / supprimer un vol (cascade) ---\n");
    lire_texte("  N de vol : ", num, sizeof num);
    en_majuscules(num);
    i = trouver_vol(num);
    if (i < 0) { printf("  [!] Vol introuvable.\n"); return; }

    v = &vols[i];
    nres = compter_reservations(v->numero);
    nequ = compter_equipage(v->numero);
    nom_avion(v->id_avion, av, sizeof av);

    printf("\n  Annuler le vol %s ?\n", v->numero);
    printf("  %s -> %s | %02d/%02d/%04d | %02d:%02d - %02d:%02d\n",
           v->depart, v->destination, v->date.jour, v->date.mois, v->date.annee,
           v->hdep.heure, v->hdep.minute, v->harr.heure, v->harr.minute);
    printf("\n  Cette action est definitive et entraine l'annulation en cascade :\n");
    printf("    Reservations annulees        : %d\n", nres);
    printf("    Avion libere                 : %s\n", av);
    printf("    Membres d'equipage liberes   : %d\n", nequ);

    if (!confirmer("\n  Confirmer l'annulation ? (o/n) : ")) {
        printf("  Annulation abandonnee.\n");
        return;
    }

    for (k = 0; k < nb_reservations; k++)         /* reservations */
        if (reservations[k].actif && strcmp(reservations[k].numero_vol, v->numero) == 0)
            reservations[k].actif = 0;
    for (k = 0; k < nb_membres; k++)              /* equipage libere */
        if (strcmp(membres[k].vol, v->numero) == 0)
            membres[k].vol[0] = '\0';

    printf("\n  Vol %s annule.\n", v->numero);      /* avion libere = vol supprime */
    for (k = i; k < nb_vols - 1; k++) vols[k] = vols[k + 1];
    nb_vols--;
}

/* ================= Fonction specifique : affecter un avion ================= */
void affecter_avion(void)
{
    char num[LG_NUM];
    int i, k, id, occupe;
    Avion *a;

    printf("\n--- Affecter un avion a un vol ---\n");
    lire_texte("  N de vol : ", num, sizeof num);
    en_majuscules(num);
    i = trouver_vol(num);
    if (i < 0) { printf("  [!] Vol introuvable.\n"); return; }

    printf("\n  Vol %s : %d passager(s) prevu(s)\n\n", vols[i].numero, vols[i].nb_passagers);
    printf("  %-3s %-8s %-8s %-9s %s\n", "ID", "MODELE", "IMMAT.", "CAPACITE", "ETAT");
    for (k = 0; k < nb_avions; k++) {
        occupe = vol_de_avion(avions[k].id);
        printf("  %-3d %-8s %-8s %-9d ", avions[k].id, avions[k].modele,
               avions[k].immat, avions[k].capacite);
        if (occupe < 0)                printf("disponible");
        else if (occupe == i)          printf("deja affecte a ce vol");
        else                           printf("affecte au vol %s", vols[occupe].numero);
        printf("\n");
    }

    id = lire_entier("\n  ID de l'avion a affecter (0 = annuler) : ");
    if (id == 0) { printf("  Affectation annulee.\n"); return; }

    a = chercher_avion(id);
    if (!a) { printf("  [!] Avion inexistant.\n"); return; }

    occupe = vol_de_avion(id);
    if (occupe >= 0 && occupe != i) {
        printf("  [!] Cet avion est deja affecte au vol %s.\n", vols[occupe].numero);
        return;
    }
    if (a->capacite < vols[i].nb_passagers) {      /* verification de capacite */
        printf("  [!] Capacite insuffisante : %d places pour %d passagers prevus.\n",
               a->capacite, vols[i].nb_passagers);
        return;
    }

    vols[i].id_avion = id;
    printf("\n  Avion %s %s (%d places) affecte au vol %s.\n",
           a->modele, a->immat, a->capacite, vols[i].numero);
}

/* ================= Reservations / avions / personnel / aeroports ================= */
void afficher_reservations(void)
{
    int i, n = 0;
    printf("\n--- Reservations ---\n");
    for (i = 0; i < nb_reservations; i++)
        if (reservations[i].actif) {
            printf("  #%-3d vol %-6s passager : %s\n", reservations[i].id,
                   reservations[i].numero_vol, reservations[i].passager);
            n++;
        }
    if (!n) printf("  Aucune reservation.\n");
}

void afficher_avions(void)
{
    int i, occ;
    printf("\n--- Avions ---\n");
    printf("  %-3s %-8s %-8s %-9s %s\n", "ID", "MODELE", "IMMAT.", "CAPACITE", "ETAT");
    for (i = 0; i < nb_avions; i++) {
        occ = vol_de_avion(avions[i].id);
        printf("  %-3d %-8s %-8s %-9d ", avions[i].id, avions[i].modele,
               avions[i].immat, avions[i].capacite);
        if (occ < 0) printf("disponible\n");
        else         printf("affecte au vol %s\n", vols[occ].numero);
    }
}

void afficher_personnel(void)
{
    int i;
    printf("\n--- Personnel navigant ---\n");
    printf("  %-3s %-18s %-9s %s\n", "ID", "NOM", "FONCTION", "VOL");
    for (i = 0; i < nb_membres; i++)
        printf("  %-3d %-18s %-9s %s\n", membres[i].id, membres[i].nom,
               membres[i].fonction, membres[i].vol[0] ? membres[i].vol : "libre");
}

void affecter_equipage(void)
{
    char num[LG_NUM];
    int i, id, k;

    printf("\n--- Affecter un membre d'equipage ---\n");
    lire_texte("  N de vol : ", num, sizeof num);
    en_majuscules(num);
    i = trouver_vol(num);
    if (i < 0) { printf("  [!] Vol introuvable.\n"); return; }

    afficher_personnel();
    id = lire_entier("\n  ID du membre (0 = annuler) : ");
    if (id == 0) return;
    for (k = 0; k < nb_membres; k++)
        if (membres[k].id == id) {
            if (membres[k].vol[0]) {
                printf("  [!] Ce membre est deja affecte au vol %s.\n", membres[k].vol);
                return;
            }
            strcpy(membres[k].vol, vols[i].numero);
            printf("  %s affecte au vol %s.\n", membres[k].nom, vols[i].numero);
            return;
        }
    printf("  [!] Membre inexistant.\n");
}

void gerer_aeroports(void)
{
    int i, c;
    printf("\n--- Aeroports ---\n");
    for (i = 0; i < nb_aeroports; i++)
        printf("  %d. %-10s %s\n", i + 1, aeroports[i].ville,
               aeroports[i].ouvert ? "ouvert" : "ferme");
    c = lire_entier("\n  Numero a ouvrir/fermer (0 = retour) : ");
    if (c >= 1 && c <= nb_aeroports) {
        aeroports[c - 1].ouvert = !aeroports[c - 1].ouvert;
        printf("  %s est maintenant %s.\n", aeroports[c - 1].ville,
               aeroports[c - 1].ouvert ? "ouvert" : "ferme");
    }
}

/* ================= Passager ================= */
static void reserver_vol(int i)
{
    char nom[LG_TXT];
    Avion *a;
    Reservation *r;

    if (nb_reservations >= MAX_RESERVATIONS) { printf("  [!] Reservations pleines.\n"); return; }

    a = (vols[i].id_avion > 0) ? chercher_avion(vols[i].id_avion) : NULL;
    if (a && compter_reservations(vols[i].numero) >= a->capacite) {
        printf("  [!] Vol complet.\n");
        return;
    }

    lire_texte("  Nom du passager : ", nom, sizeof nom);
    if (!nom[0]) { printf("  Reservation annulee.\n"); return; }

    r = &reservations[nb_reservations];
    r->id = nb_reservations + 1;
    strcpy(r->numero_vol, vols[i].numero);
    strcpy(r->passager, nom);
    r->actif = 1;
    nb_reservations++;
    printf("  Reservation #%d enregistree pour le vol %s.\n", r->id, vols[i].numero);
}

void passager_rechercher(void)
{
    char dep[LG_TXT], dest[LG_TXT], num[LG_NUM];
    Date d;
    int a_date, i, n = 0;

    printf("\n--- Rechercher un vol (Entree = ignorer le critere) ---\n");
    lire_texte("  Ville de depart : ", dep, sizeof dep);
    lire_texte("  Destination     : ", dest, sizeof dest);
    a_date = lire_date_facultative("  Date (jj/mm/aaaa) : ", &d);

    for (i = 0; i < nb_vols; i++)
        if (correspond(&vols[i], "", dep, dest, a_date ? &d : NULL)) {
            char dur[32];
            duree_texte(vols[i].duree, dur, sizeof dur);
            printf("  %-6s %02d:%02d %-10s -> %02d:%02d %-10s %s\n", vols[i].numero,
                   vols[i].hdep.heure, vols[i].hdep.minute, vols[i].depart,
                   vols[i].harr.heure, vols[i].harr.minute, vols[i].destination, dur);
            n++;
        }
    if (n == 0) { printf("\n  Aucun vol trouve.\n"); return; }
    printf("\n  %d vol(s) trouve(s)\n", n);

    lire_texte("\n  N de vol pour voir les details (Entree = retour) : ", num, sizeof num);
    if (!num[0]) return;
    en_majuscules(num);
    i = trouver_vol(num);
    if (i < 0) { printf("  [!] Vol introuvable.\n"); return; }

    afficher_details(&vols[i]);
    if (confirmer("\n  Reserver ce vol ? (o/n) : ")) reserver_vol(i);
}

void mes_reservations(void)
{
    char nom[LG_TXT];
    int i, n = 0;

    printf("\n--- Mes reservations ---\n");
    lire_texte("  Votre nom : ", nom, sizeof nom);
    if (!nom[0]) return;
    for (i = 0; i < nb_reservations; i++)
        if (reservations[i].actif && contient_ci(reservations[i].passager, nom)) {
            int k = trouver_vol(reservations[i].numero_vol);
            printf("  #%-3d %s - vol %s", reservations[i].id, reservations[i].passager,
                   reservations[i].numero_vol);
            if (k >= 0)
                printf(" : %s -> %s le %02d/%02d/%04d a %02d:%02d",
                       vols[k].depart, vols[k].destination,
                       vols[k].date.jour, vols[k].date.mois, vols[k].date.annee,
                       vols[k].hdep.heure, vols[k].hdep.minute);
            printf("\n");
            n++;
        }
    if (!n) printf("  Aucune reservation trouvee.\n");
}

