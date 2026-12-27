/*
 * vol_admin.c - module 2 (Vols) : remplit les écrans et réagit aux boutons.
 * Les vols et les avions sont des DONNÉES D'EXEMPLE en mémoire (perdues à la fermeture) :
 * remplacez-les par les appels à votre vol.c aux endroits marqués « VOTRE BACK ».
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "vol_admin.h"
#include "ui_theme.h"
#include "ui_anim.h"
#include "ui_shell.h"

typedef struct {
    char num[12], depart[24], dest[24], date[12], hdep[6], harr[6], avion[32];
} Vol;

typedef struct { const char *modele, *court, *immat; int capacite; } Avion;

#define MAX_VOLS 100
static Vol vols[MAX_VOLS] = {          /* VOTRE BACK : lire le fichier des vols */
    {"TU101", "Tunis",    "Paris",     "03/11/2026", "08:15", "11:00", "A320 · TS-IMA"},
    {"TU107", "Tunis",    "Paris",     "03/11/2026", "15:40", "18:30", "A320 · TS-IMB"},
    {"TU205", "Tunis",    "Lyon",      "03/11/2026", "10:30", "12:40", "B737 · TS-IOK"},
    {"TU318", "Tunis",    "Istanbul",  "04/11/2026", "06:50", "10:05", ""},
    {"TU412", "Djerba",   "Marseille", "04/11/2026", "14:00", "16:20", "ATR72 · TS-LBA"},
    {"TU530", "Tunis",    "Rome",      "05/11/2026", "09:40", "11:10", "A320 · TS-IMB"},
    {"TU624", "Monastir", "Paris",     "06/11/2026", "12:25", "15:15", ""},
};
static int nb_vols = 7;
static const Avion AVIONS[3] = {       /* VOTRE BACK : avions disponibles (module 5) */
    {"Airbus A320", "A320", "TS-IMA", 180},
    {"Boeing 737",  "B737", "TS-IOK", 189},
    {"ATR 72",      "ATR72", "TS-LBA", 70},
};

enum { P_LISTE, P_FICHE, P_AVION, P_ANNUL };
static GtkWidget *fa = NULL, *fe = NULL;
static int courant = -1;               /* vol en cours de modification (-1 : ajout) */
static int resultats[3];

#define W(n)  ui_w (fa, n)
#define WE(n) ui_w (fe, n)

static const char *texte (GtkWidget *f, const char *n) { return gtk_entry_get_text (GTK_ENTRY (ui_w (f, n))); }
static void ecrire (GtkWidget *f, const char *n, const char *t) { gtk_entry_set_text (GTK_ENTRY (ui_w (f, n)), t); }
static void label (GtkWidget *f, const char *n, const char *t) { gtk_label_set_text (GTK_LABEL (ui_w (f, n)), t); }

static void toast (GtkWidget *w, gboolean ok, const char *t)
{
    Shell *s = shell_de (w);
    if (s) anim_toast (&s->toast, ok, t);
}

static int minutes (const char *h)      /* "08:15" -> 495, -1 si invalide */
{
    int hh, mm; char reste;
    if (sscanf (h, "%d:%d%c", &hh, &mm, &reste) != 2 || hh < 0 || hh > 23 || mm < 0 || mm > 59) return -1;
    return hh * 60 + mm;
}

static gboolean date_valide (const char *d)
{
    int j, m, a; char reste;
    if (strlen (d) != 10 || sscanf (d, "%2d/%2d/%4d%c", &j, &m, &a, &reste) != 3) return FALSE;
    return g_date_valid_dmy (j, m, a);
}

static void duree_de (const Vol *v, char *out, size_t n)
{
    int d = minutes (v->harr) - minutes (v->hdep);
    g_snprintf (out, n, "%d h %02d", d / 60, d % 60);
}

static void combo_villes (GtkWidget *f, const char *nom)     /* combo box dynamique */
{
    GtkComboBox *c = GTK_COMBO_BOX (ui_w (f, nom));
    static const char *v[] = {"Toutes", "Tunis", "Djerba", "Monastir", "Paris", "Lyon", "Istanbul", "Marseille", "Rome"};
    unsigned i;
    gtk_list_store_clear (GTK_LIST_STORE (gtk_combo_box_get_model (c)));
    for (i = 0; i < G_N_ELEMENTS (v); i++) gtk_combo_box_append_text (c, v[i]);
    gtk_combo_box_set_active (c, 0);
}

static gboolean correspond (GtkWidget *f, const char *combo, const char *valeur)
{
    gchar *t = gtk_combo_box_get_active_text (GTK_COMBO_BOX (ui_w (f, combo)));
    gboolean ok = (t == NULL || !strcmp (t, "Toutes") || !strcmp (t, valeur));
    g_free (t);
    return ok;
}

/* ---------- liste ---------- */

static int selection (void)
{
    GtkTreeModel *m; GtkTreeIter it; int i;
    GtkTreeSelection *s = gtk_tree_view_get_selection (GTK_TREE_VIEW (W ("vol_table_liste")));
    if (!gtk_tree_selection_get_selected (s, &m, &it)) return -1;
    gtk_tree_model_get (m, &it, 8, &i, -1);
    return i;
}

static void compte (void)
{
    int n = gtk_tree_model_iter_n_children (gtk_tree_view_get_model (GTK_TREE_VIEW (W ("vol_table_liste"))), NULL);
    int i = selection ();
    char t[128];
    if (i >= 0) g_snprintf (t, sizeof t, "%d vol(s) affiché(s) · ligne sélectionnée : %s", n, vols[i].num);
    else g_snprintf (t, sizeof t, "%d vol(s) affiché(s)", n);
    label (fa, "vol_t2_compte", t);
}

static void remplir_liste (void)
{
    GtkTreeView *tv = GTK_TREE_VIEW (W ("vol_table_liste"));
    GtkListStore *st = GTK_LIST_STORE (gtk_tree_view_get_model (tv));
    char *q = g_utf8_strdown (texte (fa, "vol_entry_recherche"), -1);
    const char *date = texte (fa, "vol_entry_f_date");
    GtkTreeIter it;
    int i;
    gtk_list_store_clear (st);
    for (i = 0; i < nb_vols; i++) {
        Vol *v = &vols[i];
        char d[16], *tout, *bas;
        tout = g_strdup_printf ("%s %s %s", v->num, v->depart, v->dest);
        bas = g_utf8_strdown (tout, -1);
        if (strstr (bas, q) && (!date[0] || !strcmp (date, v->date))
            && correspond (fa, "vol_combo_f_depart", v->depart) && correspond (fa, "vol_combo_f_dest", v->dest)) {
            duree_de (v, d, sizeof d);
            gtk_list_store_append (st, &it);
            gtk_list_store_set (st, &it, 0, v->num, 1, v->depart, 2, v->dest, 3, v->date, 4, v->hdep,
                                5, v->harr, 6, d, 7, v->avion[0] ? v->avion : "Non affecté", 8, i, -1);
        }
        g_free (tout); g_free (bas);
    }
    g_free (q);
    if (gtk_tree_model_get_iter_first (GTK_TREE_MODEL (st), &it))
        gtk_tree_selection_select_iter (gtk_tree_view_get_selection (tv), &it);
    compte ();
}

/* ---------- navigation : le titre « Vols » n'apparaît que sur la liste ---------- */

static void titres (Shell *s, int index)
{
    int page = gtk_notebook_get_current_page (GTK_NOTEBOOK (W ("vol_notebook_onglets")));
    if (index == 1 && page != P_LISTE) { gtk_widget_hide (s->titre); gtk_widget_hide (s->sous_titre); }
    else { gtk_widget_show (s->titre); gtk_widget_show (s->sous_titre); }
}

static void montrer (int page)
{
    Shell *s = shell_de (fa);
    gtk_notebook_set_current_page (GTK_NOTEBOOK (W ("vol_notebook_onglets")), page);
    if (s) titres (s, s->actif);
}

void vol_retour (GtkWidget *w) { montrer (P_LISTE); }
void vol_filtrer (GtkWidget *w) { remplir_liste (); }

/* ---------- ajouter / modifier ---------- */

static void choisir_ville (const char *combo, const char *ville)
{
    GtkComboBox *c = GTK_COMBO_BOX (W (combo));
    GtkTreeModel *m = gtk_combo_box_get_model (c);
    GtkTreeIter it;
    gboolean ok = gtk_tree_model_get_iter_first (m, &it);
    int i = 0;
    for (; ok; ok = gtk_tree_model_iter_next (m, &it), i++) {
        gchar *t; gtk_tree_model_get (m, &it, 0, &t, -1);
        if (!strcmp (t, ville)) { gtk_combo_box_set_active (c, i); g_free (t); return; }
        g_free (t);
    }
    gtk_combo_box_set_active (c, -1);
}

static gboolean lire_fiche (Vol *v, gboolean signaler)
{
    gchar *d = gtk_combo_box_get_active_text (GTK_COMBO_BOX (W ("vol_combo_depart")));
    gchar *a = gtk_combo_box_get_active_text (GTK_COMBO_BOX (W ("vol_combo_dest")));
    int hd = minutes (texte (fa, "vol_entry_hdep")), ha = minutes (texte (fa, "vol_entry_harr"));
    gboolean villes = d && a && strcmp (d, a), heures = hd >= 0 && ha > hd;
    const char *num = texte (fa, "vol_entry_num"), *faux = NULL;
    char t[160];
    int i;

    label (fa, "vol_t2_ctrl1", villes ? "✓ Départ différent de la destination" : "✗ Choisissez deux villes différentes");
    label (fa, "vol_t2_ctrl2", heures ? "✓ Heure d'arrivée postérieure à l'heure de départ" : "✗ L'arrivée doit suivre le départ (hh:mm)");
    if (villes) g_snprintf (t, sizeof t, "✓ Aéroports de %s et de %s ouverts", d, a);   /* VOTRE BACK : module 6 */
    else g_snprintf (t, sizeof t, "– Aéroports : choisissez les villes");
    label (fa, "vol_t2_ctrl3", t);
    if (heures) g_snprintf (t, sizeof t, "%d h %02d min", (ha - hd) / 60, (ha - hd) % 60);
    else t[0] = '\0';
    ecrire (fa, "vol_entry_duree", t);

    if (!num[0] || strlen (num) >= sizeof v->num) faux = "vol_entry_num";
    for (i = 0; i < nb_vols; i++)
        if (i != courant && !g_ascii_strcasecmp (vols[i].num, num)) faux = "vol_entry_num";
    if (!faux && !date_valide (texte (fa, "vol_entry_date"))) faux = "vol_entry_date";
    if (!faux && !heures) faux = hd < 0 ? "vol_entry_hdep" : "vol_entry_harr";
    if (signaler && faux) { ui_marquer_erreur (W (faux)); toast (fa, FALSE, "Vérifiez le champ signalé"); }
    else if (signaler && !villes) toast (fa, FALSE, "Départ et destination doivent être différents");

    if (!faux && villes && v) {
        memset (v, 0, sizeof *v);
        g_strlcpy (v->num, num, sizeof v->num);
        g_strlcpy (v->depart, d, sizeof v->depart);
        g_strlcpy (v->dest, a, sizeof v->dest);
        g_strlcpy (v->date, texte (fa, "vol_entry_date"), sizeof v->date);
        g_snprintf (v->hdep, sizeof v->hdep, "%02d:%02d", hd / 60, hd % 60);
        g_snprintf (v->harr, sizeof v->harr, "%02d:%02d", ha / 60, ha % 60);
    }
    g_free (d); g_free (a);
    return !faux && villes;
}

void vol_controler (GtkWidget *w) { if (fa) lire_fiche (NULL, FALSE); }

static void ouvrir_fiche (int i)
{
    char t[64];
    courant = i;
    ecrire (fa, "vol_entry_num",  i < 0 ? "" : vols[i].num);
    ecrire (fa, "vol_entry_date", i < 0 ? "" : vols[i].date);
    choisir_ville ("vol_combo_depart", i < 0 ? "" : vols[i].depart);
    choisir_ville ("vol_combo_dest",   i < 0 ? "" : vols[i].dest);
    ecrire (fa, "vol_entry_hdep", i < 0 ? "" : vols[i].hdep);
    ecrire (fa, "vol_entry_harr", i < 0 ? "" : vols[i].harr);
    if (i < 0) g_strlcpy (t, "Ajouter un vol", sizeof t);
    else g_snprintf (t, sizeof t, "Modifier le vol %s", vols[i].num);
    label (fa, "vol_stitre_fiche", t);
    lire_fiche (NULL, FALSE);
    montrer (P_FICHE);
}

void vol_nouveau (GtkWidget *w) { ouvrir_fiche (-1); }

void vol_modifier (GtkWidget *w)
{
    int i = selection ();
    if (i < 0) toast (w, FALSE, "Sélectionnez d'abord un vol");
    else ouvrir_fiche (i);
}

void vol_enregistrer (GtkWidget *w)
{
    Vol v;
    if (!lire_fiche (&v, TRUE)) return;
    if (courant < 0) {
        if (nb_vols == MAX_VOLS) { toast (w, FALSE, "Liste pleine"); return; }
        vols[nb_vols++] = v;                          /* VOTRE BACK : ajouter */
    } else {
        memcpy (v.avion, vols[courant].avion, sizeof v.avion);
        vols[courant] = v;                            /* VOTRE BACK : modifier */
    }
    remplir_liste ();
    montrer (P_LISTE);
    toast (w, TRUE, "Vol enregistré");
}

/* ---------- affecter un avion ---------- */

static int avion_coche (void)
{
    int i; char n[32];
    for (i = 0; i < 3; i++) {
        g_snprintf (n, sizeof n, "vol_coche_av%d", i + 1);
        if (gtk_toggle_button_get_active (GTK_TOGGLE_BUTTON (W (n)))) return i;
    }
    return -1;
}

static void message_capacite (void)
{
    int i = avion_coche (), p = atoi (texte (fa, "vol_entry_passagers"));
    char t[160];
    if (p <= 0) g_strlcpy (t, "Indiquez le nombre de passagers prévus.", sizeof t);
    else if (i < 0 || AVIONS[i].capacite < p) g_strlcpy (t, "✗ Choisissez un avion de capacité suffisante.", sizeof t);
    else g_snprintf (t, sizeof t, "✓ Capacité de l'%s (%d) supérieure ou égale aux passagers prévus (%d).",
                     AVIONS[i].court, AVIONS[i].capacite, p);
    label (fa, "vol_t2_capmsg", t);
}

void vol_passagers (GtkWidget *w)
{
    int p, i, premier = -1; char n[32];
    if (!fa) return;
    p = atoi (texte (fa, "vol_entry_passagers"));
    for (i = 0; i < 3; i++) {
        gboolean ok = p > 0 && AVIONS[i].capacite >= p;
        g_snprintf (n, sizeof n, "vol_coche_av%d", i + 1);
        gtk_widget_set_sensitive (W (n), ok);
        g_snprintf (n, sizeof n, "vol_chipok_av%d", i + 1);
        if (ok) gtk_widget_show (W (n)); else gtk_widget_hide (W (n));
        g_snprintf (n, sizeof n, "vol_chiperr_av%d", i + 1);
        if (ok) gtk_widget_hide (W (n)); else gtk_widget_show (W (n));
        if (ok && premier < 0) premier = i;
    }
    i = avion_coche ();
    if (premier >= 0 && (i < 0 || AVIONS[i].capacite < p)) {
        g_snprintf (n, sizeof n, "vol_coche_av%d", premier + 1);
        gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (W (n)), TRUE);
    }
    message_capacite ();
}

void vol_avion_choisi (GtkWidget *w) { if (fa) message_capacite (); }

void vol_ouvrir_affectation (GtkWidget *w)
{
    char t[160];
    int i = selection ();
    if (i < 0) { toast (w, FALSE, "Sélectionnez d'abord un vol"); return; }
    courant = i;
    g_snprintf (t, sizeof t, "Vol %s · %s → %s · %s · %s – %s", vols[i].num, vols[i].depart, vols[i].dest,
                vols[i].date, vols[i].hdep, vols[i].harr);
    label (fa, "vol_t2_avion", t);
    ecrire (fa, "vol_entry_passagers", "150");
    vol_passagers (w);
    montrer (P_AVION);
}

void vol_affecter (GtkWidget *w)
{
    int a = avion_coche (), p = atoi (texte (fa, "vol_entry_passagers"));
    if (a < 0 || p <= 0 || AVIONS[a].capacite < p) { toast (w, FALSE, "Aucun avion de capacité suffisante choisi"); return; }
    g_snprintf (vols[courant].avion, sizeof vols[courant].avion, "%s · %s", AVIONS[a].court, AVIONS[a].immat);   /* VOTRE BACK */
    remplir_liste ();
    montrer (P_LISTE);
    toast (w, TRUE, "Avion affecté");
}

/* ---------- annulation ---------- */

void vol_demander_annulation (GtkWidget *w)
{
    char t[160];
    int i = selection ();
    if (i < 0) { toast (w, FALSE, "Sélectionnez d'abord un vol"); return; }
    courant = i;
    g_snprintf (t, sizeof t, "Annuler le vol %s ?", vols[i].num);
    label (fa, "vol_stitre_annul", t);
    g_snprintf (t, sizeof t, "%s → %s · %s · %s – %s", vols[i].depart, vols[i].dest, vols[i].date, vols[i].hdep, vols[i].harr);
    label (fa, "vol_t2_annul", t);
    label (fa, "vol_val_resa", "3");                  /* VOTRE BACK : module 3 */
    label (fa, "vol_val_avion", vols[i].avion[0] ? vols[i].avion : "Aucun");
    label (fa, "vol_val_equipage", "5");              /* VOTRE BACK : module 4 */
    montrer (P_ANNUL);
}

void vol_annuler_vol (GtkWidget *w)
{
    memmove (&vols[courant], &vols[courant + 1], (nb_vols - courant - 1) * sizeof (Vol));   /* VOTRE BACK */
    nb_vols--;
    courant = -1;
    remplir_liste ();
    montrer (P_LISTE);
    toast (w, TRUE, "Vol annulé");
}

/* ---------- ouverture ---------- */

static void fermeture_admin (GtkWidget *w, gpointer d) { fa = NULL; }
static void fermeture_espace (GtkWidget *w, gpointer d) { fe = NULL; }

void vol_admin_ouvrir (GtkWidget *fenetre)
{
    static const char *cols[] = {"N° VOL", "DÉPART", "DESTINATION", "DATE", "DÉP.", "ARR.", "DURÉE", "AVION"};
    GtkTreeView *tv;
    GtkListStore *st;
    Shell *s;
    int i;
    fa = fenetre;
    g_signal_connect (fenetre, "destroy", G_CALLBACK (fermeture_admin), NULL);
    tv = GTK_TREE_VIEW (W ("vol_table_liste"));
    for (i = 0; i < 8; i++) ui_colonne (tv, cols[i], i, -1, 0, i == 0);
    st = gtk_list_store_new (9, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING,
                             G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_INT);
    gtk_tree_view_set_model (tv, GTK_TREE_MODEL (st));
    g_object_unref (st);
    g_signal_connect_swapped (gtk_tree_view_get_selection (tv), "changed", G_CALLBACK (compte), NULL);
    combo_villes (fa, "vol_combo_f_depart");
    combo_villes (fa, "vol_combo_f_dest");
    ui_indice (W ("vol_entry_recherche"), "N° de vol, ville");
    ui_indice (W ("vol_entry_f_date"), "jj/mm/aaaa");
    remplir_liste ();
    s = shell_de (fenetre);
    if (s) s->montree = titres;
}

/* ---------- espace passager ---------- */

static void montrer_details (int i)
{
    char t[96], n[32];
    int k;
    for (k = 0; k < 3; k++) {
        g_snprintf (n, sizeof n, "vol_carte_res%d", k + 1);
        gtk_widget_queue_draw (WE (n));
    }
    g_snprintf (t, sizeof t, "Détails du vol %s", vols[i].num);
    label (fe, "vol_stitre_det", t);
    g_snprintf (t, sizeof t, "%s · %s · %s", vols[i].depart, vols[i].date, vols[i].hdep);
    label (fe, "vol_val_ddep", t);
    g_snprintf (t, sizeof t, "%s · %s · %s", vols[i].dest, vols[i].date, vols[i].harr);
    label (fe, "vol_val_darr", t);
    k = minutes (vols[i].harr) - minutes (vols[i].hdep);
    g_snprintf (t, sizeof t, "%d h %02d min", k / 60, k % 60);
    label (fe, "vol_val_ddur", t);
    gtk_widget_show (WE ("vol_carte_details"));
}

void vol_chercher (GtkWidget *w)
{
    const char *date = texte (fe, "vol_entry_e_date");
    char t[128], n[32];
    int i, total = 0, k;
    for (i = 0; i < nb_vols; i++) {
        if ((date[0] && strcmp (date, vols[i].date)) || !correspond (fe, "vol_combo_e_depart", vols[i].depart)
            || !correspond (fe, "vol_combo_e_dest", vols[i].dest)) continue;
        if (total < 3) resultats[total] = i;
        total++;
    }
    for (k = 0; k < 3; k++) {
        g_snprintf (n, sizeof n, "vol_carte_res%d", k + 1);
        if (k >= total) { gtk_widget_hide (WE (n)); continue; }
        gtk_widget_show (WE (n));
        i = resultats[k];
        g_snprintf (n, sizeof n, "vol_val_rnum%d", k + 1);  label (fe, n, vols[i].num);
        g_snprintf (t, sizeof t, "%s %s  →  %s %s", vols[i].hdep, vols[i].depart, vols[i].harr, vols[i].dest);
        g_snprintf (n, sizeof n, "vol_t2_rtraj%d", k + 1);  label (fe, n, t);
        duree_de (&vols[i], t, sizeof t);
        g_snprintf (n, sizeof n, "vol_t2_rdur%d", k + 1);   label (fe, n, t);
    }
    if (total > 3) g_snprintf (t, sizeof t, "%d vols trouvés · 3 affichés, précisez la recherche", total);
    else g_snprintf (t, sizeof t, "%d vol(s) trouvé(s)", total);
    label (fe, "vol_t2_nb", t);
    if (total) montrer_details (resultats[0]);
    else gtk_widget_hide (WE ("vol_carte_details"));
}

void vol_details (GtkWidget *w)
{
    int k; char n[32];
    for (k = 0; k < 3; k++) {
        g_snprintf (n, sizeof n, "vol_btn_details%d", k + 1);
        if (w == WE (n)) montrer_details (resultats[k]);
    }
}

void vol_reserver (GtkWidget *w) { toast (w, TRUE, "La réservation sera faite par le module 3"); }

void vol_espace_ouvrir (GtkWidget *fenetre)
{
    fe = fenetre;
    g_signal_connect (fenetre, "destroy", G_CALLBACK (fermeture_espace), NULL);
    combo_villes (fe, "vol_combo_e_depart");
    combo_villes (fe, "vol_combo_e_dest");
    ui_indice (WE ("vol_entry_e_date"), "jj/mm/aaaa");
    gtk_combo_box_set_active (GTK_COMBO_BOX (WE ("vol_combo_e_depart")), 1);   /* Tunis, comme la maquette */
    gtk_combo_box_set_active (GTK_COMBO_BOX (WE ("vol_combo_e_dest")), 4);     /* Paris */
    ecrire (fe, "vol_entry_e_date", "03/11/2026");
    vol_chercher (fenetre);
}
