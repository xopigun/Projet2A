/**
 * @file qualite.h
 * @brief Contrôle de qualité du bus : un nœud émet, les autres comptent.
 *
 * Le nœud sans écran (N4) émet un nombre défini de trames à cadence régulière
 * pendant une minute. Les trois nœuds à écran (N1 à N3) les comptent et
 * affichent deux nombres : les trames envoyées et les trames reçues.
 *
 * Chaque trame de mesure porte son numéro (1, 2, 3...) et le total prévu. À la
 * fin, l'émetteur répète une trame de bilan avec le nombre réellement envoyé :
 * un récepteur affiche donc le bon total même si les dernières trames de mesure
 * ne lui sont pas parvenues.
 *
 * Aucune dépendance HAL : testé nativement (tests_host/test_qualite.c).
 */

#ifndef BENCH_APP_QUALITE_H
#define BENCH_APP_QUALITE_H

#include <stdbool.h>
#include <stdint.h>

#include "can_if.h"

/** Nombre de trames de l'essai et sa durée : 6000 trames en 60 s, soit une toutes les 10 ms. */
#define BENCH_QUALITE_NB_TRAMES 6000u
#define BENCH_QUALITE_DUREE_MS  60000u

/** Identifiants réservés à cet essai (hors de ceux de l'ICD). */
#define BENCH_QUALITE_ID_MESURE 0x0C0u
#define BENCH_QUALITE_ID_BILAN  0x0C1u

/** Compteurs d'un récepteur. */
typedef struct {
    uint32_t envoyees;   /**< trames envoyées par l'émetteur, d'après ce qu'il annonce */
    uint32_t recues;     /**< trames de mesure reçues pendant l'essai en cours */
    uint32_t dernier;    /**< numéro de la dernière trame de mesure reçue */
    bool     termine;    /**< le bilan de l'émetteur est arrivé */
} bench_qualite_rx_t;

/** @brief Trame de mesure numéro @p numero (à partir de 1) sur @p total. */
void bench_qualite_trame_mesure(bench_can_frame_t *trame, uint32_t numero, uint32_t total);

/** @brief Trame de bilan : @p envoyees trames réellement envoyées sur @p total. */
void bench_qualite_trame_bilan(bench_can_frame_t *trame, uint32_t envoyees, uint32_t total);

/** @brief Date d'émission (ms depuis le début) de la trame @p numero, sans dérive. */
uint32_t bench_qualite_echeance_ms(uint32_t numero);

/** @brief Remet les compteurs d'un récepteur à zéro. */
void bench_qualite_rx_init(bench_qualite_rx_t *rx);

/**
 * @brief Prend en compte une trame reçue. Les trames étrangères à l'essai sont ignorées.
 *
 * Un numéro qui repart en arrière signale un nouvel essai (émetteur relancé) :
 * les compteurs repartent de zéro.
 */
void bench_qualite_rx_trame(bench_qualite_rx_t *rx, const bench_can_frame_t *trame);

/** @brief Dessine l'écran : « Trames envoyees : n » et « Trames recues : n ». */
void bench_qualite_ecran(uint8_t *fb, const bench_qualite_rx_t *rx);

#endif /* BENCH_APP_QUALITE_H */
