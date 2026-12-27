# Module 2 (Vols) - écrans des maquettes

## Lancer (depuis ce dossier)
    sudo apt-get install build-essential libgtk2.0-dev     # si ce n'est pas déjà fait
    make -f Makefile.simple
    ./src/carthage

- Identifiant `admin` + n'importe quel mot de passe : liste, ajout / modification, affectation, annulation.
- Autre identifiant + n'importe quel mot de passe : menu « Rechercher un vol » (Ctrl+2).

## Où est quoi
| Fichier | Contenu |
|---|---|
| carthage.glade | les écrans (widgets vol_) |
| src/interface.c | code généré par Glade : ne pas modifier à la main |
| src/vol_admin.c | ce que font les boutons + données d'exemple |
| src/callbacks.c | les signaux on_vol_... (à la fin) |

## Modifier un écran
`glade-2 carthage.glade`, window_admin > page Vols (vol_notebook_onglets : liste, fiche, avion, annul),
changer le widget, Enregistrer, Construire, puis `make -f Makefile.simple`.
Page passager : window_espace > « Rechercher un vol ».
Avant le premier « Construire », faites une copie du dossier.

## Brancher votre vol.c
1. Copier vol.c et vol.h dans src/, les ajouter à src/Makefile.am et à Makefile.simple.
2. Dans src/vol_admin.c, remplacer les endroits marqués « VOTRE BACK » par vos fonctions.
