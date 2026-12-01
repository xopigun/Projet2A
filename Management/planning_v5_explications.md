# Planning v5.0 — ce que veut dire chaque ligne

Accompagne `Planning Projet Groupe 69 - Bus CAN.html`. Séances : S1 = 22/09/2026, S10 = 01/12/2026 (aujourd'hui), S24 = 06/04/2027.
Jusqu'à S10, le calendrier montre ce qui a été fait (dates des commits du dépôt et `banc-can/docs/ETAT_PROJET.md`). À partir de S11, c'est une prévision.

## L0 — Pilotage projet

Organisation de l'équipe : qui fait quoi, quand, avec quels moyens, et comment on en rend compte.

| Tâche | Qui | Séances | Ce que c'est concrètement | Par rapport à la v4.0 |
|---|---|---|---|---|
| Dépôt partagé : Git + Drive | Ensemble | S1–S2, S5 | Créer l'espace commun où tout le projet est rangé : le dépôt GitHub (code, PCB, documents) et le Drive. En S5 le dépôt banc-can a été intégré dans Projet2A. | modifiée |
| Matrice RACI | Ensemble | S1–S2 | Tableau qui fixe, pour chaque activité, qui la réalise, qui en répond, qui est consulté et qui est informé (document G69-GP-001). | gardée |
| Registre de risques | Ensemble | S2–S3, S11, S18 | Liste des risques du projet (retard de commande, composant introuvable, carte en panne…), avec leur gravité et la parade prévue. Revu à chaque revue. | gardée |
| Nomenclature, commandes et suivi des coûts | Samuel | S2–S4, S7–S8, S11 | Liste des composants à acheter, bons de commande (GLPI, BC-2026-G69-001) et suivi du budget. Reprise en S7-S8 pour les transceivers SOP8 et les OLED, puis en S11 pour les composants des PCB. | modifiée |
| Compte rendu de séance (tournant) | Ensemble | S1–S24 | À chaque séance, un membre différent note ce qui a été fait, décidé et ce qui reste à faire. | gardée |
| Mise à jour du planning et de l'état du projet | Hugo | S2, S5, S8, S10, S14, S17, S20, S23 | Tenir ce GANTT à jour et le document ETAT_PROJET.md, qui dit ce qui est fait, ce qui a été abandonné et pourquoi (créé le 13/11). | modifiée |
| Revues d'avancement (encadrants) | Ensemble | S5, S7, S11, S18, S22 | Points réguliers avec les enseignants. La présentation d'avancement du 10/11 (S7) est ajoutée. | modifiée |
| Carnet de bord DD et ACV | Dylan | S1–S24 | Suivi de l'impact environnemental du projet (développement durable, analyse du cycle de vie) : matériel réutilisé, commandes, impressions 3D, fabrication des PCB. | gardée |

## L1 — Standard & ICD

Le socle commun à tous les groupes : les règles du bus CAN partagé et le document d'interface (ICD) que chaque projet remplit.

| Tâche | Qui | Séances | Ce que c'est concrètement | Par rapport à la v4.0 |
|---|---|---|---|---|
| Standard commun CAN (500 kbit/s, CAN 2.0A) | Dylan | S1–S2 | Le « point commun CAN » : les règles que tous les groupes respectent pour que leurs cartes se comprennent (débit, format des trames, topologie, deux terminaisons de 120 Ω, transceiver TJA1051T/3). | nouvelle |
| Présentation du bus CAN aux groupes partenaires | Ensemble | S1 | Exposé fait aux autres groupes pour expliquer le bus CAN et annoncer le recueil de leurs besoins. | nouvelle |
| Formulaire ICD et diffusion aux groupes | Hugo | S1–S2, S5 | L'ICD est la fiche où un groupe décrit ses messages CAN (identifiant, contenu, cadence). On a rédigé le formulaire vierge (LaTeX, PDF) et on l'a envoyé aux groupes. | modifiée |
| Relances et collecte des retours | Hugo | S2–S8 | Relancer les groupes partenaires et récupérer leurs formulaires remplis. | modifiée |
| ICD Ecomarathon v1 | Hugo | S5–S6 | Première version de l'ICD du groupe Ecomarathon, relue et intégrée par nous. | gardée |
| ICD Formula Student v1 | Hugo | S5–S6 | Même chose pour le groupe Formula Student. | gardée |
| ICD COBOT v1 et schéma de son bus CAN | Hugo | S6–S8 | ICD du Cobot RMD-X, et schéma du bus CAN du Cobot dessiné le 03/11 comme exemple d'application. | modifiée |
| ICD MIR1000 v1 | Hugo | S7–S8 | Même chose pour le groupe Retrofit MIR1000. | gardée |
| Accompagnement des groupes prêts à intégrer | Ensemble | S13–S22 | Aider les groupes qui branchent leur carte sur le bus : vérifier leur ICD sur le banc, diagnostiquer leurs trames. | gardée |

## L2 — Banc de test (matériel)

Tout ce qui se touche : les cartes, le câblage, les PCB conçus par le groupe, la boîte.

| Tâche | Qui | Séances | Ce que c'est concrètement | Par rapport à la v4.0 |
|---|---|---|---|---|
| Inventaire, réservation et commandes du matériel | Samuel | S1–S4, S7–S8 | Recenser le matériel de l'école (Nucleo, oscilloscope), le réserver et commander le reste : transceivers, adaptateurs SOP8, écrans OLED, MPU-6050, interface USB-CAN, hub USB. | modifiée |
| Modification des Nucleo (HW1, ponts SB9/SB10) | Samuel | S2, S6–S7, S11 | Deux retouches sur chaque Nucleo-G431KB : retirer le cavalier HW1 qui bloque le bus, et souder SB9/SB10 pour utiliser le quartz (l'horloge interne est trop imprécise pour le CAN). Fait sur N1 à N3, reste N4 (S11). | nouvelle |
| Câblage du bus : transceivers, terminaisons | Samuel | S3–S6, S8–S10 | Relier physiquement les nœuds : d'abord bus direct sans transceiver, puis modules CAN Pal (démo du 03/11), puis TJA1051T/3 sur adaptateurs SOP8, et recâblage complet sur labdec (S9-S10). | modifiée |
| Schéma de câblage du bus (KiCad) | Hugo | S2, S6, S8–S10 | Le plan électrique du banc, tenu à jour à chaque changement : schéma fonctionnel (S2), bus à 3 nœuds (S6), bus à 4 Nucleo et TJA1051 (S8), reprise d'après le câblage réel (S9-S10). | modifiée |
| Interface PC : ZLG USBCAN-UC12 et pilote WinUSB | Hugo | S6–S8 | Le boîtier qui relie le bus CAN au PC. Le CANable prévu n'a pas pu être commandé : on utilise un ZLG USBCAN-UC12, avec un pilote WinUSB écrit par nous car celui du fabricant est refusé par Windows 11. | nouvelle |
| Adaptateur USB-CAN G69 : schéma, PCB et boîtier | Hugo | S6–S8, S10 | Notre propre interface USB-CAN, conçue sous KiCad pour remplacer le CANable : v0.1 (S6), v0.2 au format clé USB 60 × 30 mm (S7), mise aux règles du cours PCB et boîtier imprimé (S8), v0.3 après relecture (S10). | nouvelle |
| Carte porteuse d'un nœud : PCB v0.1 à v0.4 | Hugo | S8–S10 | Le PCB sur lequel s'enfiche une Nucleo, avec son transceiver, son écran OLED et son bornier, pour supprimer les fils volants. v0.1 et v0.2 (S8), v0.3 à un seul bornier après la remarque de l'enseignant (S9), v0.4 après relecture (S10). | nouvelle |
| Jonction du bus : « pieuvre » sur 3 bornes Wago | Ensemble | S9, S11 | Le point où toutes les branches du bus se rejoignent : une borne Wago 221-420 par signal (CAN_H, CAN_L, masse). Conçue en S9, à réaliser en S11. | nouvelle |
| Écrans des nœuds : LCD 16×2 puis OLED SSD1306 | Samuel | S5–S6, S8 | L'afficheur de chaque nœud. Essai et schéma des LCD 16×2 (S5-S6), abandonnés au profit d'écrans OLED en I2C, qui demandent moins de fils (S8). | nouvelle |
| Boîte imprimée du banc (bac et couvercle) | Samuel | S9, S11, S13 | Boîte imprimée en 3D qui enferme tout le banc et ne laisse voir que les 4 écrans et les 3 interrupteurs de faute. Modélisée en S9, cotes à ajuster (S11), impression (S13). | nouvelle |
| Fabrication et brasage des PCB (factory ENSEA) | Hugo | S11–S15 | Faire graver l'adaptateur et les 4 cartes porteuses à la factory de l'école, commander les composants, souder et tester chaque carte. | nouvelle |
| Interrupteurs de faute SW1 à SW3 | Samuel | S13–S15 | Trois interrupteurs qui provoquent des pannes électriques : SW1 retire une terminaison, SW2 court-circuite CAN_H et CAN_L, SW3 débranche N4 à chaud. Remplace le « nœud défaillant » prévu. | modifiée |
| Intégration du banc dans la boîte | Ensemble | S16–S17 | Monter les cartes fabriquées dans la boîte, câbler le bus et le hub USB, vérifier que tout fonctionne boîte fermée. | nouvelle |

## L3 — Briques logicielles

Le code : celui des cartes (firmware) et celui du PC.

| Tâche | Qui | Séances | Ce que c'est concrètement | Par rapport à la v4.0 |
|---|---|---|---|---|
| Bit timing 500 kbit/s et point d'échantillonnage | Dylan | S1–S2 | Calculer les réglages du contrôleur CAN pour obtenir 500 kbit/s et lire chaque bit à 87,5 % de sa durée (prescaler 10, 16 quanta). | modifiée |
| ICD du banc : source unique, générateur de code | Hugo | S1–S2, S8 | Un seul fichier (bench_icd.yaml) décrit tous les messages ; un programme en tire le code C, le Python, le fichier DBC et les tableaux LaTeX. Trame QUALITY ajoutée en S8. | modifiée |
| Firmware commun : heartbeat, arbitrage, fautes | Dylan | S1–S2, S8 | Le programme des nœuds, indépendant du microcontrôleur : signal de vie périodique, protocole de test d'arbitrage, modes de faute commandés à distance (BENCH_CFG). | modifiée |
| Port FDCAN STM32G431 et autotest de mise en route | Dylan | S1–S2, S5, S8 | La couche qui pilote le contrôleur CAN du STM32G431, et l'autotest (bouclage interne puis ping/pong). Passage de N4 sur Nucleo-G431KB en S8 : la Blue Pill et la L476 sont abandonnées. | modifiée |
| Tests unitaires natifs et intégration continue | Dylan | S1–S2, S8, S10 | Tests automatiques du code commun, exécutés sur PC sans carte à chaque modification (12 tests natifs, 120 tests Python). | modifiée |
| Firmwares de démonstration : scope et dialogue | Hugo | S5–S6 | Deux programmes simples pour montrer le bus : « scope » envoie une trame fixe lisible à l'oscilloscope (S5), « dialogue » fait échanger du texte entre nœuds (S6). | nouvelle |
| Outils PC : canbench, interface, BancCAN.exe | Hugo | S1–S2, S6, S8 | Les logiciels côté PC : ligne de commande canbench (moniteur, tests, rapports), interface graphique et BancCAN.exe, moniteur de dialogue (S6), panneau Qualité (S8). Remplace « IHM, écran de contrôle ». | modifiée |
| Écran OLED et note de qualité par trame | Hugo | S8, S10 | Pilote de l'écran OLED et calcul, par chaque récepteur, d'une note de qualité de chaque trame reçue (S8) ; correction du comptage des pertes (S10). | nouvelle |
| Contrôle de qualité simple : N4 émet, N1 à N3 comptent | Samuel | S9–S11 | Programme de recette simple : N4 envoie 6000 trames en une minute, les trois autres affichent « trames envoyées / trames reçues ». Page web de suivi en direct. Écrit en S9-S10, essai sur le banc en S11. | nouvelle |
| Simulation et visualisation 3D du banc | Hugo | S6, S9, S13 | Le banc en 3D dans un navigateur : simulation du bus au bit près (S6), visualisation avec les cartes porteuses et la jonction Wago (S9), mise à jour à prévoir (S13). | nouvelle |
| Lecture du MPU-6050 sur N2 (trame IMU_SPEED) | Dylan | S13–S14 | Lire l'accéléromètre du nœud N2 en I2C et envoyer ses mesures sur le bus. | nouvelle |
| Firmware de l'adaptateur USB-CAN (slcan) | Dylan | S14–S16 | Le programme de notre adaptateur USB-CAN : il traduit les trames CAN en texte sur le port série (protocole slcan), à écrire quand la carte sera fabriquée. | nouvelle |
| Notice d'utilisation du banc | Dylan | S16–S18 | Mode d'emploi du banc pour les autres groupes : branchement, lancement des tests, lecture des résultats. | gardée |

## L4 — Mesures & validation

Prouver par la mesure que le banc et le bus fonctionnent : les sept tests T1 à T7.

| Tâche | Qui | Séances | Ce que c'est concrètement | Par rapport à la v4.0 |
|---|---|---|---|---|
| Mise en route : bouclage, bus direct, dialogue | Ensemble | S2, S5–S6 | Les trois étapes déjà franchies : bouclage interne 8 trames sur 8 (29/09), trame décodée à l'oscilloscope en bus direct (20/10), dialogue entre 3 nœuds et le PC sans erreur (03/11). | nouvelle |
| Protocole de validation T1 à T7 (cahier de recette) | Hugo | S1–S2, S11–S13 | Le document qui décrit chaque test : objectif, montage, procédure, critère chiffré de réussite. Rédigé en S1-S2, à finaliser avant la campagne. | modifiée |
| T1 Couche physique : signal différentiel, terminaisons | Samuel | S12–S14 | Mesurer à l'oscilloscope les niveaux de CAN_H et CAN_L et l'effet d'une terminaison manquante. | modifiée |
| T2 Débit et point d'échantillonnage à l'oscilloscope | Samuel | S13–S14 | Vérifier contre une référence indépendante que le bit dure bien 2 µs. Jamais mesuré jusqu'ici : c'est une limite connue. | nouvelle |
| T3 Arbitrage (correctif D1) et T4 Encodage ICD | Samuel | S15–S16 | Tests automatiques avec canbench : priorité entre trois nœuds qui émettent ensemble, et conformité des données à l'ICD. Demande d'abord de corriger le défaut D1 côté PC. | modifiée |
| T5 / T6 Injection de fautes, bus-off | Samuel | S17–S19 | Provoquer des pannes (interrupteurs SW1 à SW3, modes de faute logiciels) et vérifier que le bus se défend : compteurs d'erreurs, passage en bus-off, reprise. | modifiée |
| T7 Isolation galvanique et analyse sécurité du banc | Samuel | S16–S17 | Vérifier l'isolation et faire l'analyse de sécurité et réglementaire du banc. | modifiée |
| Mesure de charge du bus | Samuel | S19–S20 | Mesurer le pourcentage du temps où le bus est occupé, avec tous les nœuds en émission. | gardée |
| Exécution de la recette | Samuel | S20–S22 | Dérouler tous les tests du protocole, sur le banc final dans sa boîte. | gardée |
| Dossier de mesures | Samuel | S21–S22 | Rassembler captures, tableaux et verdicts dans un dossier. | gardée |

## L5 — Livrables évalués & Jalons Officiels

Ce qui est noté : rapport, soutenances, bilan.

| Tâche | Qui | Séances | Ce que c'est concrètement | Par rapport à la v4.0 |
|---|---|---|---|---|
| Rapport écrit | Ensemble | S16–S23 | Le rapport final du projet. | gardée |
| Support oral | Ensemble | S7, S11–S12, S22–S24 | Les diaporamas : présentation d'avancement du 10/11 (S7), soutenance de mi-parcours, soutenance finale. | modifiée |
| Répétition de la soutenance | Ensemble | S12, S24 | S'entraîner à l'oral avant chaque soutenance. | gardée |
| Bilan de clôture, écart prévu / réalisé | Ensemble | S23–S24 | Comparer ce planning à ce qui a réellement été fait et en tirer les leçons. | gardée |

## Jalons

| Jalon | Séance |
|---|---|
| JALON 1 : Soutenance mi-parcours (15 Décembre 2026) | S12 |
| JALON 2 : Remise du dossier final (30 Mars 2027) | S23 |
| JALON 3 : Soutenance finale & démo (6 Avril 2027) | S24 |

## Lignes retirées de la v4.0

| Ligne retirée | Pourquoi |
|---|---|
| ICD Gyropode v1 | Le Gyropode ne fait pas partie des quatre groupes partenaires de la matrice RACI. |
| Alimentation et masse commune | L'alimentation 12 V et le régulateur LM2596 sont abandonnés : chaque Nucleo est alimentée par son USB, via le hub. |
| Points de test oscilloscope | Pas de points de test dédiés : la sonde se pose sur le bornier du bus. La mesure est dans T1 et T2. |
| Plaque de montage | Remplacée par la boîte imprimée du banc. |
| Nœud 1 : STM32 + capteurs / Nœud 2 : STM32 récepteur | Les quatre nœuds sont des Nucleo-G431KB identiques : le travail est dans le firmware commun et la carte porteuse. |
| Nœud 3 : ESP32 / Nœud 4 : Arduino + MCP2515 | Jamais réalisés : un seul type de carte, un seul firmware. |
| Nœud défaillant (injection de fautes) | Remplacé par les interrupteurs SW1 à SW3 et les modes de faute logiciels. |
| IHM, écran de contrôle | Devenu « Outils PC : canbench, interface graphique, BancCAN.exe » dans L3. |
| Analyseur USB-CAN + SavvyCAN | Le CANable n'a pas pu être commandé : remplacé par le ZLG USBCAN-UC12 puis par notre adaptateur USB-CAN. |
| Réglage du point d'échantillonnage | Fusionné avec le calcul du bit timing. |
| Filtres de réception | Non réalisé et non nécessaire : les nœuds acceptent toutes les trames. |
| Bibliothèque encodage / décodage | Remplacée par le code généré depuis l'ICD. |
| Portage ESP32 et Arduino | Abandonné avec les nœuds ESP32 et Arduino. |
| Générateur de code depuis l'ICD / Export DBC | Faits dès S1-S2, regroupés dans « ICD du banc : source unique ». |
| Oscillo signal différentiel / Effet d'une terminaison manquante | Regroupés dans le test T1. |
| Arbitrage à l'analyseur logique | Devenu le test T3, fait avec canbench et non à l'analyseur logique. |
| Analyse sécurité et réglementaire du banc | Regroupée avec le test T7. |
| Injection de fautes, bus-off | Devenu les tests T5 et T6. |
