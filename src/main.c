#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <stdbool.h>

/*
 * FRDM-KL25Z - LED RGB interno
 *
 * Pela observação feita na placa:
 * led0 -> LED verde
 * led1 -> LED azul
 * led2 -> LED vermelho
 *
 * Sequência desejada:
 * verde   -> 3 s
 * amarelo -> 1 s  (vermelho + verde)
 * vermelho -> 3 s
 */

#define GREEN_TIME_MS   3000
#define YELLOW_TIME_MS  1000
#define RED_TIME_MS     3000

// Mapeamento corrigido conforme o comportamento observado na placa
#define GREEN_LED_NODE  DT_ALIAS(led0)
#define BLUE_LED_NODE   DT_ALIAS(led1)
#define RED_LED_NODE    DT_ALIAS(led2)

// Verificações em tempo de compilação
#if !DT_NODE_HAS_STATUS(GREEN_LED_NODE, okay)
#error "Unsupported board: led0 alias is not defined"
#endif

#if !DT_NODE_HAS_STATUS(BLUE_LED_NODE, okay)
#error "Unsupported board: led1 alias is not defined"
#endif

#if !DT_NODE_HAS_STATUS(RED_LED_NODE, okay)
#error "Unsupported board: led2 alias is not defined"
#endif

// Estruturas GPIO vindas do Device Tree
static const struct gpio_dt_spec led_green = GPIO_DT_SPEC_GET(GREEN_LED_NODE, gpios);
static const struct gpio_dt_spec led_blue  = GPIO_DT_SPEC_GET(BLUE_LED_NODE, gpios);
static const struct gpio_dt_spec led_red   = GPIO_DT_SPEC_GET(RED_LED_NODE, gpios);

// Máquina de estados do semáforo
typedef enum {
    STATE_GREEN,
    STATE_YELLOW,
    STATE_RED
} traffic_state_t;

// Liga ou desliga um LED usando lógica do Zephyr
static void set_led(const struct gpio_dt_spec *led, bool on)
{
    gpio_pin_set_dt(led, on ? 1 : 0);
}

// Apaga todos os LEDs
static void all_leds_off(void)
{
    set_led(&led_green, false);
    set_led(&led_blue, false);
    set_led(&led_red, false);
}

// Aplica o estado atual nos LEDs
static void apply_traffic_state(traffic_state_t state)
{
    all_leds_off();

    switch (state) {
    case STATE_GREEN:
        // Verde
        set_led(&led_green, true);
        break;

    case STATE_YELLOW:
        // Amarelo = vermelho + verde
        set_led(&led_green, true);
        set_led(&led_red, true);
        break;

    case STATE_RED:
        // Vermelho
        set_led(&led_red, true);
        break;
    }
}

// Define o próximo estado
static traffic_state_t next_state(traffic_state_t current_state)
{
    switch (current_state) {
    case STATE_GREEN:
        return STATE_YELLOW;

    case STATE_YELLOW:
        return STATE_RED;

    case STATE_RED:
    default:
        return STATE_GREEN;
    }
}

// Define o tempo de permanência em cada estado
static int get_state_time_ms(traffic_state_t state)
{
    switch (state) {
    case STATE_GREEN:
        return GREEN_TIME_MS;

    case STATE_YELLOW:
        return YELLOW_TIME_MS;

    case STATE_RED:
        return RED_TIME_MS;

    default:
        return 1000;
    }
}

void main(void)
{
    int ret;
    traffic_state_t current_state = STATE_GREEN;

    // Verifica se os GPIOs estão prontos
    if (!gpio_is_ready_dt(&led_green)) {
        printk("Error: green LED device is not ready\n");
        return;
    }

    if (!gpio_is_ready_dt(&led_blue)) {
        printk("Error: blue LED device is not ready\n");
        return;
    }

    if (!gpio_is_ready_dt(&led_red)) {
        printk("Error: red LED device is not ready\n");
        return;
    }

    // Configura os LEDs como saída, inicialmente desligados
    ret = gpio_pin_configure_dt(&led_green, GPIO_OUTPUT_INACTIVE);
    if (ret < 0) {
        printk("Error %d: failed to configure green LED\n", ret);
        return;
    }

    ret = gpio_pin_configure_dt(&led_blue, GPIO_OUTPUT_INACTIVE);
    if (ret < 0) {
        printk("Error %d: failed to configure blue LED\n", ret);
        return;
    }

    ret = gpio_pin_configure_dt(&led_red, GPIO_OUTPUT_INACTIVE);
    if (ret < 0) {
        printk("Error %d: failed to configure red LED\n", ret);
        return;
    }

    printk("Traffic light started\n");
    printk("Green LED: %s pin %d\n", led_green.port->name, led_green.pin);
    printk("Blue LED: %s pin %d\n", led_blue.port->name, led_blue.pin);
    printk("Red LED: %s pin %d\n", led_red.port->name, led_red.pin);

    while (1) {
        apply_traffic_state(current_state);

        k_msleep(get_state_time_ms(current_state));

        current_state = next_state(current_state);
    }
}