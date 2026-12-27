
#include <stdio.h>
#include "vol.h"

static void menu_admin(void)
{
    int c;
    do {
        printf("\n========== ADMINISTRATEUR ==========\n");
        printf("  1.  Afficher tous les vols\n");
        printf("  2.  Rechercher / filtrer les vols\n");
        printf("  3.  Ajouter un vol\n");
        printf("  4.  Modifier un vol\n");
        printf("  5.  Supprimer / annuler un vol (cascade)\n");
        printf("  6.  Affecter un avion a un vol\n");
        printf("  7.  Affecter un membre d'equipage\n");
        printf("  8.  Reservations\n");
        printf("  9.  Avions\n");
        printf("  10. Personnel navigant\n");
        printf("  11. Aeroports (ouvrir / fermer)\n");
        printf("  0.  Retour\n");
        c = lire_entier("Choix : ");
        switch (c) {
            case 1:  afficher_vols();         break;
            case 2:  filtrer_vols();          break;
            case 3:  ajouter_vol();           break;
            case 4:  modifier_vol();          break;
            case 5:  supprimer_vol();         break;
            case 6:  affecter_avion();        break;
            case 7:  affecter_equipage();     break;
            case 8:  afficher_reservations(); break;
            case 9:  afficher_avions();       break;
            case 10: afficher_personnel();    break;
            case 11: gerer_aeroports();       break;
            case 0:  break;
            default: printf("  Choix invalide.\n");
        }
    } while (c != 0);
}

static void menu_passager(void)
{
    int c;
    do {
        printf("\n============= PASSAGER =============\n");
        printf("  1. Rechercher un vol (et reserver)\n");
        printf("  2. Mes reservations\n");
        printf("  0. Retour\n");
        c = lire_entier("Choix : ");
        switch (c) {
            case 1:  passager_rechercher(); break;
            case 2:  mes_reservations();    break;
            case 0:  break;
            default: printf("  Choix invalide.\n");
        }
    } while (c != 0);
}

int main(void)
{
    int c;

    initialiser_donnees();
    do {
        printf("\n########  CARTHAGE AIRWAYS - GESTION DES VOLS  ########\n");
        printf("  1. Espace administrateur\n");
        printf("  2. Espace passager\n");
        printf("  0. Quitter\n");
        c = lire_entier("Choix : ");
        switch (c) {
            case 1:  menu_admin();    break;
            case 2:  menu_passager(); break;
            case 0:  printf("Au revoir.\n"); break;
            default: printf("  Choix invalide.\n");
        }
    } while (c != 0);
    return 0;
}

