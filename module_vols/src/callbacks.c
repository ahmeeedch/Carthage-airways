/*
 * callbacks.c — les fonctions appelées par les signaux déclarés dans Glade.
 *
 * Règle du projet : un callback ne contient (presque) pas de logique, il appelle
 * la fonction du module concerné. Quand tu ajoutes un signal dans Glade puis
 * « Construire », Glade ajoute le squelette vide à la FIN de ce fichier sans
 * toucher au reste : il suffit alors de le remplir.
 *
 * Dans ce gabarit, les pages vol_, res_, pn_, av_ et ae_ partagent les mêmes
 * signaux on_gabarit_... ; dans votre projet, renommez-les pour votre module
 * (ex. on_vol_btnp_enregistrer_clicked) comme l'a fait le module 1.
 */
#ifdef HAVE_CONFIG_H
#  include <config.h>
#endif

#include <gtk/gtk.h>

#include "callbacks.h"
#include "interface.h"
#include "support.h"

#include "ui_theme.h"
#include "ui_shell.h"
#include "connexion.h"
#include "gabarit.h"

/* ===================== communs à toutes les fenêtres ===================== */

gboolean
on_bascule_theme_button_press_event    (GtkWidget       *widget,
                                        GdkEventButton  *event,
                                        gpointer         user_data)
{
  theme_basculer ();
  return TRUE;
}

gboolean
on_icone_burger_button_press_event     (GtkWidget       *widget,
                                        GdkEventButton  *event,
                                        gpointer         user_data)
{
  Shell *s = shell_de (widget);
  if (s) shell_menu_basculer (s);
  return TRUE;
}

gboolean
on_nav_button_press_event              (GtkWidget       *widget,
                                        GdkEventButton  *event,
                                        gpointer         user_data)
{
  Shell *s = shell_de (widget);
  int i = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (widget), "index"));
  if (s && i != s->actif) shell_selectionner (s, i, TRUE);
  return TRUE;
}

void
on_btnf_deconnexion_clicked            (GtkButton       *button,
                                        gpointer         user_data)
{
  /* détruire la fenêtre déclenche on_window_xxx_destroy, qui revient à la connexion */
  gtk_widget_destroy (gtk_widget_get_toplevel (GTK_WIDGET (button)));
}

/* ===================== window_connexion ===================== */

gboolean
on_window_connexion_delete_event       (GtkWidget       *widget,
                                        GdkEvent        *event,
                                        gpointer         user_data)
{
  gtk_main_quit ();
  return FALSE;
}

void
on_cnx_entry_login_activate            (GtkEntry        *entry,
                                        gpointer         user_data)
{
  connexion_focus_mdp ();
}

void
on_cnx_entry_mdp_activate              (GtkEntry        *entry,
                                        gpointer         user_data)
{
  connexion_valider ();
}

void
on_cnx_btnp_connecter_clicked          (GtkButton       *button,
                                        gpointer         user_data)
{
  connexion_valider ();
}

void
on_cnx_btnf_quitter_clicked            (GtkButton       *button,
                                        gpointer         user_data)
{
  gtk_main_quit ();
}

/* ===================== window_admin ===================== */

void
on_window_admin_destroy                (GtkObject       *object,
                                        gpointer         user_data)
{
  gabarit_admin_fermer ();
}

gboolean
on_window_admin_key_press_event        (GtkWidget       *widget,
                                        GdkEventKey     *event,
                                        gpointer         user_data)
{
  return gabarit_touche (widget, event);
}

/* ===================== pages modèles (vol_, res_, pn_, av_, ae_) ===================== */

void
on_gabarit_recherche_changed           (GtkEditable     *editable,
                                        gpointer         user_data)
{
  gabarit_recherche (GTK_WIDGET (editable));
}

void
on_gabarit_filtre_changed              (GtkComboBox     *combobox,
                                        gpointer         user_data)
{
  gabarit_filtre (GTK_WIDGET (combobox));
}

void
on_gabarit_nouveau_clicked             (GtkButton       *button,
                                        gpointer         user_data)
{
  gabarit_nouveau (GTK_WIDGET (button));
}

void
on_gabarit_enregistrer_clicked         (GtkButton       *button,
                                        gpointer         user_data)
{
  gabarit_enregistrer (GTK_WIDGET (button));
}

void
on_gabarit_vider_clicked               (GtkButton       *button,
                                        gpointer         user_data)
{
  gabarit_vider (GTK_WIDGET (button));
}

void
on_gabarit_supprimer_clicked           (GtkButton       *button,
                                        gpointer         user_data)
{
  gabarit_supprimer (GTK_WIDGET (button));
}

void
on_gabarit_action_clicked              (GtkButton       *button,
                                        gpointer         user_data)
{
  gabarit_action (GTK_WIDGET (button));
}

/* ===================== window_espace ===================== */

void
on_window_espace_destroy               (GtkObject       *object,
                                        gpointer         user_data)
{
  gabarit_espace_fermer ();
}

gboolean
on_window_espace_key_press_event       (GtkWidget       *widget,
                                        GdkEventKey     *event,
                                        gpointer         user_data)
{
  return gabarit_touche (widget, event);
}

#include "vol_admin.h"

/* ===================== module Vols (vol_) ===================== */

void
on_vol_entry_filtre_activate (GtkEntry *entry, gpointer user_data)
{
  vol_filtrer (GTK_WIDGET (entry));
}

void
on_vol_btn_filtrer_clicked (GtkButton *button, gpointer user_data)
{
  vol_filtrer (GTK_WIDGET (button));
}

void
on_vol_btnp_nouveau_clicked (GtkButton *button, gpointer user_data)
{
  vol_nouveau (GTK_WIDGET (button));
}

void
on_vol_btn_modifier_clicked (GtkButton *button, gpointer user_data)
{
  vol_modifier (GTK_WIDGET (button));
}

void
on_vol_btnd_supprimer_clicked (GtkButton *button, gpointer user_data)
{
  vol_demander_annulation (GTK_WIDGET (button));
}

void
on_vol_btn_affecter_clicked (GtkButton *button, gpointer user_data)
{
  vol_ouvrir_affectation (GTK_WIDGET (button));
}

void
on_vol_entry_heure_changed (GtkEditable *editable, gpointer user_data)
{
  vol_controler (GTK_WIDGET (editable));
}

void
on_vol_btnp_enregistrer_clicked (GtkButton *button, gpointer user_data)
{
  vol_enregistrer (GTK_WIDGET (button));
}

void
on_vol_btnf_retour_clicked (GtkButton *button, gpointer user_data)
{
  vol_retour (GTK_WIDGET (button));
}

void
on_vol_entry_passagers_changed (GtkEditable *editable, gpointer user_data)
{
  vol_passagers (GTK_WIDGET (editable));
}

void
on_vol_coche_avion_toggled (GtkToggleButton *togglebutton, gpointer user_data)
{
  vol_avion_choisi (GTK_WIDGET (togglebutton));
}

void
on_vol_btnp_affecter_clicked (GtkButton *button, gpointer user_data)
{
  vol_affecter (GTK_WIDGET (button));
}

void
on_vol_btnp_confirmer_clicked (GtkButton *button, gpointer user_data)
{
  vol_annuler_vol (GTK_WIDGET (button));
}

void
on_vol_btnp_chercher_clicked (GtkButton *button, gpointer user_data)
{
  vol_chercher (GTK_WIDGET (button));
}

void
on_vol_btn_details_clicked (GtkButton *button, gpointer user_data)
{
  vol_details (GTK_WIDGET (button));
}

void
on_vol_btnp_reserver_clicked (GtkButton *button, gpointer user_data)
{
  vol_reserver (GTK_WIDGET (button));
}
