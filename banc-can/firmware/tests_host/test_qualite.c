/**
 * @file test_qualite.c
 * @brief Tests du contrôle de qualité : trames, cadence, comptage, écran.
 */

#include "app/qualite.h"
#include "app/screen.h"
#include "bench_test.h"
#include "util/font5x7.h"

static uint8_t s_fb[BENCH_SCREEN_BYTES];

BENCH_TEST(cadence_sans_derive) {
    BENCH_ASSERT_EQ_UINT(0u, bench_qualite_echeance_ms(1u));
    BENCH_ASSERT_EQ_UINT(10u, bench_qualite_echeance_ms(2u));
    /* La dernière trame part avant la fin de la minute. */
    BENCH_ASSERT_EQ_UINT(59990u, bench_qualite_echeance_ms(BENCH_QUALITE_NB_TRAMES));
}

BENCH_TEST(essai_complet_sans_perte) {
    bench_qualite_rx_t rx;
    bench_can_frame_t  t;

    bench_qualite_rx_init(&rx);
    for (uint32_t n = 1u; n <= BENCH_QUALITE_NB_TRAMES; n++) {
        bench_qualite_trame_mesure(&t, n, BENCH_QUALITE_NB_TRAMES);
        bench_qualite_rx_trame(&rx, &t);
    }
    BENCH_ASSERT_EQ_UINT(BENCH_QUALITE_NB_TRAMES, rx.envoyees);
    BENCH_ASSERT_EQ_UINT(BENCH_QUALITE_NB_TRAMES, rx.recues);
    BENCH_ASSERT(!rx.termine);

    /* Le bilan, répété, ne change pas le nombre de trames reçues. */
    bench_qualite_trame_bilan(&t, BENCH_QUALITE_NB_TRAMES, BENCH_QUALITE_NB_TRAMES);
    bench_qualite_rx_trame(&rx, &t);
    bench_qualite_rx_trame(&rx, &t);
    BENCH_ASSERT(rx.termine);
    BENCH_ASSERT_EQ_UINT(BENCH_QUALITE_NB_TRAMES, rx.recues);
}

BENCH_TEST(pertes_comptees) {
    bench_qualite_rx_t rx;
    bench_can_frame_t  t;

    bench_qualite_rx_init(&rx);
    for (uint32_t n = 1u; n <= 100u; n++) {
        if (n % 10u == 0u || n > 97u) {
            continue;  /* 10 trames perdues en route, puis les 3 dernières */
        }
        bench_qualite_trame_mesure(&t, n, 100u);
        bench_qualite_rx_trame(&rx, &t);
    }
    BENCH_ASSERT_EQ_UINT(97u, rx.envoyees);  /* dernier numéro vu */
    BENCH_ASSERT_EQ_UINT(88u, rx.recues);

    /* Le bilan rétablit le nombre réellement envoyé. */
    bench_qualite_trame_bilan(&t, 100u, 100u);
    bench_qualite_rx_trame(&rx, &t);
    BENCH_ASSERT_EQ_UINT(100u, rx.envoyees);
    BENCH_ASSERT_EQ_UINT(88u, rx.recues);
}

BENCH_TEST(nouvel_essai_remet_a_zero) {
    bench_qualite_rx_t rx;
    bench_can_frame_t  t;

    bench_qualite_rx_init(&rx);
    for (uint32_t n = 1u; n <= 50u; n++) {
        bench_qualite_trame_mesure(&t, n, 100u);
        bench_qualite_rx_trame(&rx, &t);
    }
    /* Émetteur relancé en cours d'essai : le numéro repart à 1. */
    bench_qualite_trame_mesure(&t, 1u, 100u);
    bench_qualite_rx_trame(&rx, &t);
    BENCH_ASSERT_EQ_UINT(1u, rx.envoyees);
    BENCH_ASSERT_EQ_UINT(1u, rx.recues);

    /* Émetteur relancé après un essai terminé. */
    bench_qualite_trame_bilan(&t, 100u, 100u);
    bench_qualite_rx_trame(&rx, &t);
    bench_qualite_trame_mesure(&t, 5u, 100u);
    bench_qualite_rx_trame(&rx, &t);
    BENCH_ASSERT(!rx.termine);
    BENCH_ASSERT_EQ_UINT(5u, rx.envoyees);
    BENCH_ASSERT_EQ_UINT(1u, rx.recues);
}

BENCH_TEST(trames_etrangeres_ignorees) {
    bench_qualite_rx_t rx;
    bench_can_frame_t  t;

    bench_qualite_rx_init(&rx);
    bench_qualite_trame_mesure(&t, 1u, 100u);
    t.id = 0x100u;                       /* trame de l'ICD */
    bench_qualite_rx_trame(&rx, &t);
    bench_qualite_trame_mesure(&t, 1u, 100u);
    t.dlc = 4u;                          /* longueur inattendue */
    bench_qualite_rx_trame(&rx, &t);
    bench_qualite_trame_mesure(&t, 1u, 100u);
    t.flags = BENCH_FRAME_OWN_TX;        /* confirmation d'émission, pas une réception */
    bench_qualite_rx_trame(&rx, &t);
    BENCH_ASSERT_EQ_UINT(0u, rx.recues);
    BENCH_ASSERT_EQ_UINT(0u, rx.envoyees);
}

BENCH_TEST(ecran_deux_lignes) {
    bench_qualite_rx_t rx = {.envoyees = 6000u, .recues = 5998u, .dernier = 6000u, .termine = true};

    bench_qualite_ecran(s_fb, &rx);
    BENCH_ASSERT_EQ_MEM(bench_font_glyph('T'), &s_fb[1u * 128u], 5u, "libelle envoyees");
    BENCH_ASSERT_EQ_MEM(bench_font_glyph('6'), &s_fb[2u * 128u + 12u], 5u, "6000");
    BENCH_ASSERT_EQ_MEM(bench_font_glyph('T'), &s_fb[5u * 128u], 5u, "libelle recues");
    BENCH_ASSERT_EQ_MEM(bench_font_glyph('5'), &s_fb[6u * 128u + 12u], 5u, "5998");
    BENCH_ASSERT_EQ_MEM(bench_font_glyph('8'), &s_fb[6u * 128u + 12u + 18u], 5u, "dernier chiffre");

    /* Le plus grand nombre possible tient dans la ligne. */
    rx.envoyees = 4294967295u;
    bench_qualite_ecran(s_fb, &rx);
    BENCH_ASSERT_EQ_MEM(bench_font_glyph('5'), &s_fb[2u * 128u + 12u + 9u * 6u], 5u, "10 chiffres");
}

BENCH_TEST_MAIN(cadence_sans_derive, essai_complet_sans_perte, pertes_comptees,
                nouvel_essai_remet_a_zero, trames_etrangeres_ignorees, ecran_deux_lignes)
