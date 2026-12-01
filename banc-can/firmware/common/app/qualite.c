/**
 * @file qualite.c
 * @brief Contrôle de qualité du bus : un nœud émet, les autres comptent.
 */

#include "app/qualite.h"

#include "app/screen.h"

static void ecrit_u32(uint8_t *octets, uint32_t v) {
    octets[0] = (uint8_t)v;
    octets[1] = (uint8_t)(v >> 8);
    octets[2] = (uint8_t)(v >> 16);
    octets[3] = (uint8_t)(v >> 24);
}

static uint32_t lit_u32(const uint8_t *octets) {
    return (uint32_t)octets[0] | ((uint32_t)octets[1] << 8) | ((uint32_t)octets[2] << 16) |
           ((uint32_t)octets[3] << 24);
}

static void trame(bench_can_frame_t *t, uint16_t id, uint32_t a, uint32_t b) {
    t->timestamp_us = 0u;
    t->id = id;
    t->dlc = 8u;
    t->flags = 0u;
    ecrit_u32(&t->data[0], a);
    ecrit_u32(&t->data[4], b);
}

void bench_qualite_trame_mesure(bench_can_frame_t *t, uint32_t numero, uint32_t total) {
    trame(t, BENCH_QUALITE_ID_MESURE, numero, total);
}

void bench_qualite_trame_bilan(bench_can_frame_t *t, uint32_t envoyees, uint32_t total) {
    trame(t, BENCH_QUALITE_ID_BILAN, envoyees, total);
}

uint32_t bench_qualite_echeance_ms(uint32_t numero) {
    /* (numero - 1) * durée / nombre, en 64 bits : pas de dérive, pas de débordement. */
    return (uint32_t)(((uint64_t)(numero - 1u) * BENCH_QUALITE_DUREE_MS) / BENCH_QUALITE_NB_TRAMES);
}

void bench_qualite_rx_init(bench_qualite_rx_t *rx) {
    rx->envoyees = 0u;
    rx->recues = 0u;
    rx->dernier = 0u;
    rx->termine = false;
}

void bench_qualite_rx_trame(bench_qualite_rx_t *rx, const bench_can_frame_t *t) {
    if (t->flags != 0u || t->dlc != 8u) {
        return;
    }
    const uint32_t valeur = lit_u32(&t->data[0]);

    if (t->id == BENCH_QUALITE_ID_MESURE) {
        if (valeur == 0u) {
            return;
        }
        if (rx->termine || valeur <= rx->dernier) {
            bench_qualite_rx_init(rx);  /* nouvel essai */
        }
        rx->dernier = valeur;
        rx->envoyees = valeur;
        rx->recues++;
    } else if (t->id == BENCH_QUALITE_ID_BILAN) {
        rx->envoyees = valeur;
        rx->termine = true;
    }
}

/** Écrit @p v en décimal dans @p out (11 octets au moins). */
static void decimal(char *out, uint32_t v) {
    char    inverse[10];
    uint8_t n = 0u;

    do {
        inverse[n++] = (char)('0' + (v % 10u));
        v /= 10u;
    } while (v != 0u);
    for (uint8_t i = 0u; i < n; i++) {
        out[i] = inverse[n - 1u - i];
    }
    out[n] = '\0';
}

void bench_qualite_ecran(uint8_t *fb, const bench_qualite_rx_t *rx) {
    char nombre[11];

    /* Une ligne de l'écran fait 21 caractères : le libellé puis le nombre dessous. */
    bench_screen_clear(fb);
    bench_screen_text(fb, 0u, 1u, "Trames envoyees :");
    decimal(nombre, rx->envoyees);
    bench_screen_text(fb, 2u, 2u, nombre);
    bench_screen_text(fb, 0u, 5u, "Trames recues :");
    decimal(nombre, rx->recues);
    bench_screen_text(fb, 2u, 6u, nombre);
}
