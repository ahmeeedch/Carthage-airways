
#ifndef VOLS_H
#define VOLS_H
#define MAX_VOLS          100
#define MAX_AVIONS        20
#define MAX_AEROPORTS     20
#define MAX_MEMBRES       50
#define MAX_RESERVATIONS  500
#define LG_TXT            40
#define LG_NUM            10


typedef struct { 
int jour, mois, annee; 
}Date;
typedef struct { 
int heure, minute; 
}Heure;

typedef struct {
    int  id;
    char modele[LG_TXT];        
    char immat[LG_TXT];         
    int  capacite;
} Avion;

typedef struct {
    char ville[LG_TXT];
    int  ouvert;                
} Aeroport;

typedef struct {
    int  id;
    char nom[LG_TXT];
    char fonction[LG_TXT];
    char vol[LG_NUM];           
} Membre;

typedef struct {
    char  numero[LG_NUM];       
    char  depart[LG_TXT];
    char  destination[LG_TXT];
    Date  date;
    Heure hdep;
    Heure harr;
    int   duree;                
    int   nb_passagers;         
    int   id_avion;             
} Vol;

typedef struct {
    int  id;
    char numero_vol[LG_NUM];
    char passager[LG_TXT];
    int  actif;
} Reservation;

/* - Saisi
void lire_texte(const char *invite, char *dest, int taille);
int  lire_entier(const char *invite);

/* - Initialisation - */
void initialiser_donnees(void);

/* - Administrateur : vols - */
void afficher_vols(void);
void filtrer_vols(void);          /* recherche / filtrage multi-criteres */
void ajouter_vol(void);           /* avec unicite + controles (option 1) */
void modifier_vol(void);
void supprimer_vol(void);         /* annulation en cascade (option 2) */
void affecter_avion(void);        /* fonction specifique */

/* - Administrateur : autres listes - */
void afficher_reservations(void);
void afficher_avions(void);
void afficher_personnel(void);
void affecter_equipage(void);
void gerer_aeroports(void);

/* - Passager - */
void passager_rechercher(void);   /* recherche, details, reservation */
void mes_reservations(void);

#endif 
