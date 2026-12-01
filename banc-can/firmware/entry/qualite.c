/**
 * @file qualite.c
 * @brief Contrôle de qualité du bus : N4 émet, N1 à N3 comptent et affichent.
 *
 * Remplace `main.c` lorsque le firmware est compilé avec `-DBENCH_QUALITE=ON`
 * (presets `n1-qualite` à `n4-qualite`).
 *
 * - **N4**, le nœud sans écran, émet @c BENCH_QUALITE_NB_TRAMES trames de mesure
 *   (0x0C0) à cadence régulière pendant une minute, puis répète une trame de
 *   bilan (0x0C1) avec le nombre réellement envoyé. L'essai démarre 3 s après la
 *   mise sous tension ; il se relance par le bouton RESET de N4 ou en envoyant
 *   le caractère `r` sur son port série.
 * - **N1, N2, N3** comptent les trames de mesure et affichent deux lignes sur
 *   leur écran OLED : « Trames envoyees » et « Trames recues ».
 *
 * Aucune trame de l'ICD n'est émise : ni heartbeat, ni capteur.
 *
 * Chaque nœud écrit son état sur son port série (VCP du ST-LINK, 115200 bauds)
 * quatre fois par seconde, sur une ligne que lit `pc/qualite_direct.py` :
 *
 *     QC noeud=2 role=RX envoyees=1234 recues=1234 total=6000 etat=en_cours bus=error-active tec=0 rec=0
 */

#include <stdio.h>

#include "app/qualite.h"
#include "app/screen.h"
#include "board.h"
#include "can_port.h"
#include "clock.h"
#include "oled.h"
#include "serial.h"
#include "util/ring_buffer.h"

#ifndef BENCH_NODE_ID
#error "BENCH_NODE_ID doit etre defini (1 a 4) ; utiliser un preset n1-qualite a n4-qualite."
#endif

/** Le nœud sans écran émet ; les autres reçoivent. */
#define EST_EMETTEUR (BENCH_NODE_ID == 4)

#define DELAI_DEPART_MS   3000u  /* laisse les récepteurs démarrer */
#define PERIODE_BILAN_MS  200u
#define PERIODE_ECRAN_MS  250u
#define PERIODE_JOURNAL_MS 250u
/** Après la minute, délai laissé aux dernières trames en attente d'émission. */
#define GRACE_FIN_MS      500u

typedef enum { ATTENTE = 0, EN_COURS = 1, TERMINE = 2 } etat_t;

static bench_ring_t       s_rx_ring;
static bench_port_can_t   s_port;
static bench_can_t        s_can;
static bench_qualite_rx_t s_rx;
static uint8_t            s_ecran[BENCH_SCREEN_BYTES];

static void leds_init(void) {
    GPIO_InitTypeDef gpio = {0};

    BENCH_LED_CLK_ENABLE();
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    gpio.Pin = BENCH_LED_ERROR_PIN;
    HAL_GPIO_Init(BENCH_LED_ERROR_PORT, &gpio);
    gpio.Pin = BENCH_LED_BUSOFF_PIN;
    HAL_GPIO_Init(BENCH_LED_BUSOFF_PORT, &gpio);
    HAL_GPIO_WritePin(BENCH_LED_TX_PORT, BENCH_LED_TX_PIN, BENCH_LED_TX_OFF);
    gpio.Pin = BENCH_LED_TX_PIN;
    HAL_GPIO_Init(BENCH_LED_TX_PORT, &gpio);
}

static bool open_can(void) {
    bench_can_config_t config = {0};

    config.timing.prescaler = BENCH_CAN_PRESCALER;
    config.timing.tseg1 = BENCH_CAN_TSEG1;
    config.timing.tseg2 = BENCH_CAN_TSEG2;
    config.timing.sjw = BENCH_CAN_SJW;
    config.busoff_policy = BENCH_BUSOFF_AUTO;
    config.silent = false;
    config.loopback = false;
    config.auto_retransmit = true;
    return s_can.ops->open(s_can.ctx, &config);
}

/** Caractère reçu sur le port série, ou -1. Lecture directe : pas d'interruption. */
static int serie_lit(void) {
#if BENCH_HAS_SERIAL_LOG
    if ((BENCH_UART_INSTANCE->ISR & USART_ISR_ORE) != 0u) {
        BENCH_UART_INSTANCE->ICR = USART_ICR_ORECF;
    }
    if ((BENCH_UART_INSTANCE->ISR & USART_ISR_RXNE) != 0u) {
        return (int)(BENCH_UART_INSTANCE->RDR & 0xFFu);
    }
#endif
    return -1;
}

static void journal(uint32_t envoyees, uint32_t recues, etat_t etat) {
    static const char *const k_etats[] = {"attente", "en_cours", "termine"};
    static const char *const k_bus[] = {"error-active", "error-warning", "error-passive", "BUS-OFF"};
    bench_can_status_t       status;

    s_can.ops->status(s_can.ctx, &status);
    printf("QC noeud=%u role=%s envoyees=%lu recues=%lu total=%lu etat=%s bus=%s tec=%u rec=%u\r\n",
           (unsigned)BENCH_NODE_ID, EST_EMETTEUR ? "TX" : "RX", (unsigned long)envoyees,
           (unsigned long)recues, (unsigned long)BENCH_QUALITE_NB_TRAMES, k_etats[etat],
           k_bus[status.state], (unsigned)status.tec, (unsigned)status.rec);

    HAL_GPIO_WritePin(BENCH_LED_ERROR_PORT, BENCH_LED_ERROR_PIN,
                      (status.state == BENCH_CAN_ERROR_PASSIVE) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(BENCH_LED_BUSOFF_PORT, BENCH_LED_BUSOFF_PIN,
                      (status.state == BENCH_CAN_BUS_OFF) ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

int main(void) {
    HAL_Init();
    bench_clock_config();
    leds_init();
    (void)bench_serial_open();

    printf("\r\n\r\nControle de qualite du bus - noeud N%u (%s) - %s\r\n", (unsigned)BENCH_NODE_ID,
           EST_EMETTEUR ? "emetteur" : "recepteur", bench_clock_source_name());
    printf("%lu trames en %lu s, identifiants 0x%03X (mesure) et 0x%03X (bilan)\r\n",
           (unsigned long)BENCH_QUALITE_NB_TRAMES, (unsigned long)(BENCH_QUALITE_DUREE_MS / 1000u),
           BENCH_QUALITE_ID_MESURE, BENCH_QUALITE_ID_BILAN);

    bench_ring_init(&s_rx_ring);
    bench_port_can_bind(&s_port, &s_rx_ring, &s_can);
    if (!open_can()) {
        bench_fatal("ouverture du controleur " BENCH_CAN_PERIPH_NAME " impossible.");
    }
    bench_qualite_rx_init(&s_rx);
    (void)bench_oled_init();  /* sans écran, les appels suivants sont sans effet */

    etat_t   etat = ATTENTE;
    uint32_t debut_ms = HAL_GetTick() + DELAI_DEPART_MS;  /* date de la trame 1 */
    uint32_t envoyees = 0u;
    uint32_t bilan_ms = 0u;
    uint32_t ecran_ms = 0u;
    uint32_t journal_ms = 0u;
    uint32_t tx_ms = 0u;

    for (;;) {
        const uint32_t    now_ms = HAL_GetTick();
        bench_can_frame_t trame;

        bench_port_can_poll(&s_port);
        while (bench_ring_pop(&s_rx_ring, &trame)) {
            bench_qualite_rx_trame(&s_rx, &trame);
        }

        if (serie_lit() == 'r') {
            /* Relance : nouvel essai sur l'émetteur, remise à zéro sur un récepteur. */
            etat = ATTENTE;
            debut_ms = now_ms + DELAI_DEPART_MS;
            envoyees = 0u;
            bench_qualite_rx_init(&s_rx);
        }

#if EST_EMETTEUR
        if (etat == ATTENTE && (int32_t)(now_ms - debut_ms) >= 0) {
            etat = EN_COURS;
        }
        if (etat == EN_COURS) {
            const uint32_t ecoule_ms = now_ms - debut_ms;

            /* Une trame à chaque échéance ; si le contrôleur refuse (file pleine,
             * bus absent), la même trame est représentée au tour suivant. */
            while (envoyees < BENCH_QUALITE_NB_TRAMES &&
                   bench_qualite_echeance_ms(envoyees + 1u) <= ecoule_ms) {
                bench_qualite_trame_mesure(&trame, envoyees + 1u, BENCH_QUALITE_NB_TRAMES);
                if (!s_can.ops->send(s_can.ctx, &trame)) {
                    break;
                }
                envoyees++;
                tx_ms = now_ms;
            }
            if (envoyees >= BENCH_QUALITE_NB_TRAMES ||
                ecoule_ms >= BENCH_QUALITE_DUREE_MS + GRACE_FIN_MS) {
                etat = TERMINE;
                bilan_ms = now_ms;  /* premier bilan une période après la dernière trame */
            }
        }
        if (etat == TERMINE && (now_ms - bilan_ms) >= PERIODE_BILAN_MS) {
            bilan_ms = now_ms;
            bench_qualite_trame_bilan(&trame, envoyees, BENCH_QUALITE_NB_TRAMES);
            (void)s_can.ops->send(s_can.ctx, &trame);
        }
        HAL_GPIO_WritePin(BENCH_LED_TX_PORT, BENCH_LED_TX_PIN,
                          ((now_ms - tx_ms) < BENCH_LED_TX_PULSE_MS && etat == EN_COURS)
                              ? BENCH_LED_TX_ON : BENCH_LED_TX_OFF);
        /* L'émetteur n'a pas d'écran ; s'il en a un, il y montre ce qu'il envoie. */
        s_rx.envoyees = envoyees;
#else
        (void)debut_ms; (void)bilan_ms; (void)tx_ms; (void)envoyees;
        etat = s_rx.termine ? TERMINE : (s_rx.recues != 0u ? EN_COURS : ATTENTE);
#endif

        if ((now_ms - journal_ms) >= PERIODE_JOURNAL_MS) {
            journal_ms = now_ms;
            journal(s_rx.envoyees, s_rx.recues, etat);
        }

        if (bench_oled_present()) {
            if (bench_oled_idle() && (now_ms - ecran_ms) >= PERIODE_ECRAN_MS) {
                ecran_ms = now_ms;
                bench_qualite_ecran(s_ecran, &s_rx);
                bench_oled_show(s_ecran);
            }
            bench_oled_poll();
        }
    }
}

#ifdef USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line) {
    (void)file;
    (void)line;
    bench_fatal("assertion HAL en echec.");
}
#endif
