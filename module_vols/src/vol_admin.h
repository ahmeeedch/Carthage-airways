/* vol_admin.h - module 2 (Vols) : ce que font les boutons des écrans vol_ */
#ifndef VOL_ADMIN_H
#define VOL_ADMIN_H
#include <gtk/gtk.h>

void vol_admin_ouvrir (GtkWidget *fenetre);    /* après shell_attacher () */
void vol_espace_ouvrir (GtkWidget *fenetre);

void vol_filtrer (GtkWidget *w);
void vol_nouveau (GtkWidget *w);
void vol_modifier (GtkWidget *w);
void vol_enregistrer (GtkWidget *w);
void vol_controler (GtkWidget *w);
void vol_ouvrir_affectation (GtkWidget *w);
void vol_passagers (GtkWidget *w);
void vol_avion_choisi (GtkWidget *w);
void vol_affecter (GtkWidget *w);
void vol_demander_annulation (GtkWidget *w);
void vol_annuler_vol (GtkWidget *w);
void vol_retour (GtkWidget *w);
void vol_chercher (GtkWidget *w);
void vol_details (GtkWidget *w);
void vol_reserver (GtkWidget *w);
#endif
