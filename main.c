#include <stdio.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "driver/gpio.h"
#include "driver/adc.h"

#include "esp_log.h"

#include "HCF_SOFT.h"
#include "HCF_DHT.h"
#include "HCF_WNOLOGY.h"

//#define PINO_PONTO     18
#define CANAL_LDR      ADC1_CHANNEL_6 // GPIO34
#define CANAL_CORRENTE ADC1_CHANNEL_7 // GPIO35
#define DHT_PIN        23

#define WIFI_SSID "coqueiro"
#define WIFI_PASS "amigos12"

#define DEVICE_ID "6a031af56e25a9d0f4f62fee"

#define W_ACCESS_KEY "34d0d2be-214c-4af0-bd32-86ffb8e993a6"
#define W_PASSWORD   "09f2a2cd28d12dc432b6f5d3f4140eaec1ba63d092ff6cabdfa9483510c13372"

char *TAG = "ROVER";
uint8_t entradas, saidas = 0; //variáveis de controle de entradas e saídas
char tecla = '-' ;
char escrever[40];
bool direcao = false;
int angulo = 0;
//float temperatura = 0.0, umidade = 0.0;

// Funções e ramos auxiliares
void handler_led(const char *value)
{
    if (strcmp(value, "true") == 0) {
        gpio_set_level(GPIO_NUM_2, 1);
    }
    else {
        gpio_set_level(GPIO_NUM_2, 0);
    }
}

void app_main(void)
{
    piscar_LED(3,2,100,100);
  //  gpio_reset_pin(PINO_PONTO);
 //   gpio_set_direction(PINO_PONTO, GPIO_MODE_INPUT);
   // gpio_set_pull_mode(PINO_PONTO, GPIO_PULLDOWN_ONLY);

    adc1_config_width(ADC_WIDTH_BIT_12);

    adc1_config_channel_atten(CANAL_LDR, ADC_ATTEN_DB_11);
    adc1_config_channel_atten(CANAL_CORRENTE, ADC_ATTEN_DB_11);

    iniciar_DHT(DHT_PIN);

    vTaskDelay(pdMS_TO_TICKS(1000));

    iniciar_wnology_wifi(WIFI_SSID, WIFI_PASS, DEVICE_ID, W_ACCESS_KEY, W_PASSWORD);
    wegnology_register_key_handler("LED", handler_led);

    printf("=== ROVER ONLINE ===\n");


    while (1)
    {
        // Só coleta quando detectar o ponto
      //  if (gpio_get_level(PINO_PONTO) == 1)
        {
            int leitura_luz = adc1_get_raw(CANAL_LDR);
            int leitura_corr = adc1_get_raw(CANAL_CORRENTE);

            float corrente =
                (leitura_corr * 3.3) / 4095.0;

            float temperatura = 0;
            float umidade = 0;

            if (DHT_temp_umidade(&temperatura, &umidade))
            {

                char temp_str[16];
                char umid_str[16];
                char luz_str[16];
                char corr_str[16];

                snprintf(temp_str,sizeof(temp_str),"%.2f", temperatura);

                snprintf(umid_str,sizeof(umid_str),"%.2f", umidade);

                snprintf(luz_str,sizeof(luz_str),"%d", leitura_luz);

                snprintf(corr_str,sizeof(corr_str),"%.2f",corrente);

                const char *keys[] = {
                    "temperatura",
                    "umidade",
                    "luminosidade",
                    "corrente",
                };

                const char *values[] = {
                    temp_str,
                    umid_str,
                    luz_str,    
                    corr_str
                };

                mqtt_wegnology_publish_json(
                    keys,
                    values,
                    4,
                    1
                );

                printf("\n=== DADOS ENVIADOS ===\n");

                printf("Temperatura: %.2f C\n",
                       temperatura);

                printf("Umidade: %.2f %%\n",
                       umidade);

                printf("Luminosidade: %d\n",
                       leitura_luz);

                printf("Corrente: %.2f A\n",
                       corrente);

                if (corrente > 2.0)
                {
                    printf("STATUS: DESTRANQUILO\n");
                }
                else
                {
                    printf("STATUS: TRANQUILO\n");
                }

                printf("======================\n");
            }
            else
            {
                printf("Erro no DHT\n");
            }

            // Evita várias leituras
            vTaskDelay(pdMS_TO_TICKS(3000));
        }

        vTaskDelay(pdMS_TO_TICKS(100));
    }
}