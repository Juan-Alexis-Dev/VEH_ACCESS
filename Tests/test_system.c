/* Prueba del sistema completo en la PC: Access + Barrier (sin RC522) + Interface.
   Simula el microinterruptor, las tarjetas, los botones y la hora, y revisa
   servo, LEDs y decisiones. Tambien imprime lo que saldria en la terminal. */
#include <stdio.h>
#include <string.h>
#include "main.h"
#include "access.h"
#include "lockout.h"
#include "barrier.h"
#include "presence.h"
#include "servo.h"
#include "tag_reader.h"
#include "buttons.h"
#include "indicators.h"
#include "terminal.h"
#include "hour_source.h"

/* ---- falsos: lector RC522, servo y potenciometro ---- */
bool        rc522_found = true;
uint8_t     rc522_version = 0x92;
tag_id_t    current_tag;
user_type_t tag_user_type;
uint16_t    tag_read_count;
bool        tag_in_field;
card_req_t  card_write_mode;
bool        card_write_ok;
uint16_t    card_write_done_count;

static uint16_t servo_us;
void servo_init(void) { servo_us = SERVO_US_CLOSED; }
void servo_set_us(uint16_t us) { servo_us = us; }

uint8_t hour_read_adc(void) { return 0; }   /* el potenciometro no se usa (CLOCK_USE_POT = 0) */

/* ---- ayuda ---- */
static int fails = 0, total = 0;
#define CHECK(c) do { total++; if (!(c)) { fails++; printf("   FALLA linea %d: %s\n", __LINE__, #c); } } while (0)

static void loop_once(void)
{
    presence_read();
    btn_read();
    access_update();
    barrier_update();
    ind_update();
    term_update();
}

static void run_ms(uint32_t ms)              /* avanza el tiempo en pasos de 5 ms */
{
    for (uint32_t t = 0; t < ms; t += 5) {
        fake_tick += 5;
        loop_once();
    }
}

static void car(bool on)       { fake_set_input(PRESENCE_SW_GPIO_Port, PRESENCE_SW_Pin, !on); run_ms(100); }
static void hour(uint8_t h)    { clock_set(h, 0); run_ms(200); }

static void card(user_type_t type, uint8_t id)
{
    current_tag.len = 4;
    current_tag.id[0] = 0xA1; current_tag.id[1] = 0; current_tag.id[2] = 0; current_tag.id[3] = id;
    tag_user_type = type;
    tag_read_count++;
    run_ms(50);
}

static void press(uint16_t pin)
{
    fake_set_input(GPIOB, pin, false); run_ms(100);
    fake_set_input(GPIOB, pin, true);  run_ms(100);
}

static bool is_open(void) { return barrier_state == BARRIER_OPEN && servo_us == SERVO_US_OPEN; }
static bool green(void)   { return fake_get_output(LED_GREEN_GPIO_Port, LED_GREEN_Pin); }
static bool red(void)     { return fake_get_output(LED_RED_GPIO_Port, LED_RED_Pin); }
static bool yellow(void)  { return fake_get_output(LED_YELLOW_GPIO_Port, LED_YELLOW_Pin); }

static void pass_and_close(void)              /* el auto avanza, suelta y pasan 15 s */
{
    car(false);
    run_ms(15100);
}

#define SCENE(t) printf("\n--- %s ---\n", t)

int main(void)
{
    SCENE("0. Reset con REPARTIDOR presionado: modo grabar RESIDENTE");
    fake_set_input(GPIOB, BTN_DELIVERY_Pin, false);    /* boton presionado al arrancar */
    barrier_init(); presence_init(); btn_init();
    fake_set_input(GPIOB, BTN_DELIVERY_Pin, true);     /* se suelta enseguida (antes de term_init) */
    access_init(); ind_init(); term_init();
    CHECK(card_req == CARD_REQ_RESIDENT && card_req_count == 1);
    run_ms(100);
    CHECK(btn_delivery_count == 0);                    /* soltarlo no cuenta como presion */

    SCENE("1. Arranque");
    CHECK(barrier_state == BARRIER_CLOSED && servo_us == SERVO_US_CLOSED);
    CHECK(red() && !green() && !yellow());

    SCENE("2. Tarjeta sin auto: se ignora");
    uint16_t d = access_decision_count;
    card(USER_RESIDENT, 1);
    CHECK(access_decision_count == d && !is_open());

    SCENE("3. Llega auto y residente a las 23 h");
    hour(23);
    car(true);
    CHECK(vehicle_present && yellow());
    card(USER_RESIDENT, 1);
    CHECK(access_result == ACCESS_AUTHORIZED && is_open() && green() && !red());

    SCENE("4. Auto encima 20 s: sigue abierta; suelta: baja a los 15 s");
    run_ms(20000);
    CHECK(is_open());
    car(false);
    run_ms(14700);
    CHECK(is_open());
    run_ms(400);
    CHECK(barrier_state == BARRIER_CLOSED && servo_us == SERVO_US_CLOSED && red());

    SCENE("5. Vuelve a pisar antes de 15 s: se cancela el cierre");
    car(true);  card(USER_RESIDENT, 1);  CHECK(is_open());
    car(false); run_ms(8000);
    car(true);  run_ms(20000);           CHECK(is_open());
    pass_and_close();                    CHECK(!is_open());

    SCENE("6. Visitante: 23 h rechaza, 12 h abre");
    car(true);
    card(USER_VISITOR, 2);
    CHECK(access_result == ACCESS_REJECTED && reject_reason == REASON_OUT_OF_HOURS && !is_open());
    hour(12);
    run_ms(2100);
    card(USER_VISITOR, 2);
    CHECK(access_result == ACCESS_AUTHORIZED && is_open());
    pass_and_close();

    SCENE("7. Tarjeta abierta: otra tarjeta o boton no hacen nada");
    car(true); card(USER_RESIDENT, 1);
    d = access_decision_count;
    card(USER_VISITOR, 2); press(BTN_EMERGENCY_Pin);
    CHECK(access_decision_count == d);
    pass_and_close();

    SCENE("8. Repartidor (boton): 8 h abre, 18 h rechaza");
    hour(18); car(true);
    press(BTN_DELIVERY_Pin);
    CHECK(user_type == USER_DELIVERY && access_result == ACCESS_REJECTED && !is_open());
    hour(8);
    press(BTN_DELIVERY_Pin);
    CHECK(access_result == ACCESS_AUTHORIZED && is_open());
    pass_and_close();

    SCENE("9. Emergencia (boton) a las 3 h");
    hour(3); car(true);
    press(BTN_EMERGENCY_Pin);
    CHECK(user_type == USER_EMERGENCY && access_result == ACCESS_AUTHORIZED && is_open());
    pass_and_close();

    SCENE("10. El auto se va sin identificarse");
    car(true); car(false); run_ms(16000);
    CHECK(!is_open());

    SCENE("11. 3 tarjetas sin grabar -> bloqueo 30 s");
    hour(12); car(true);
    for (uint8_t i = 0; i < 3; i++) { card(USER_NONE, 9); run_ms(2100); }
    CHECK(is_locked_out && reject_reason == REASON_UNKNOWN_CARD);
    card(USER_VISITOR, 2);
    CHECK(access_result == ACCESS_REJECTED && reject_reason == REASON_LOCKED);
    run_ms(2100);
    card(USER_RESIDENT, 1);
    CHECK(access_result == ACCESS_AUTHORIZED);   /* residente pasa aun en bloqueo */
    pass_and_close();
    run_ms(15000);
    CHECK(!is_locked_out);
    car(true); card(USER_VISITOR, 2);
    CHECK(access_result == ACCESS_AUTHORIZED);
    pass_and_close();

    SCENE("12. Tarjeta ya en el lector antes de que llegue el auto");
    car(false); run_ms(16000);
    card(USER_RESIDENT, 1);                 /* se lee sin auto: se ignora */
    tag_in_field = true;                    /* y se queda encima del lector */
    d = access_decision_count;
    CHECK(access_decision_count == d && !is_open());
    car(true);                              /* llega el auto */
    CHECK(access_decision_count == d + 1 && access_result == ACCESS_AUTHORIZED && is_open());
    run_ms(5000);
    CHECK(access_decision_count == d + 1);  /* tarjeta encima: no se repite la decision */
    pass_and_close();
    tag_in_field = false;

    SCENE("13. Llega el auto sin tarjeta en el lector: no decide nada");
    d = access_decision_count;
    car(true); run_ms(1000);
    CHECK(access_decision_count == d && !is_open());
    car(false);

    printf("\ntest_system: %d pruebas, %d fallidas -> %s\n", total, fails, fails ? "REVISAR" : "TODO OK");
    return fails != 0;
}
