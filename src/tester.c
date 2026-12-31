#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "gps_biblioteka.h"

#include "FreeRTOSConfig.h"
#include "FreeRTOS.h"
#include "task.h"
#include "event_groups.h"

/* multicore */
#include "pico/multicore.h"
#include "pico/sync.h"  // For spinlocks

#define pozycja_gotowa (1u<<0)

static EventGroupHandle_t flagi;


TaskHandle_t t1 = NULL;
struct pozycja polozenie_anteny;

void Task_odczyt_pozycji_gps(void *params){
    inicjalizacja_gps();
    while(!pelen_odczyt_danych(&polozenie_anteny)) printf("trwa odczyta danych\n");
    printf("pozycja ustalona\n");
    xEventGroupSetBits(flagi, pozycja_gotowa);
    vTaskDelete(NULL);
}
void jakies_drugie_zadanie_test(void *params){
    printf("blaf");
    //                             (zachowanie bitu), nie istotne przy jednej fladze, czas
    xEventGroupWaitBits(flagi, pozycja_gotowa,pdFALSE, pdTRUE, portMAX_DELAY);
    while(true)
    {
        wypisanie_pozycji(polozenie_anteny);
         vTaskDelay(1000);

    }
}
int main()
{
    stdio_init_all();
    //tworzenie grupy
    flagi = xEventGroupCreate();
    configASSERT(flagi != NULL);
    //tworzenie zadania
    BaseType_t status = xTaskCreate(Task_odczyt_pozycji_gps, "gps", 1024, NULL, 2, &t1);

    configASSERT(status == pdPASS);

    status = xTaskCreate(jakies_drugie_zadanie_test, "testing", 1024, NULL, 1, &t1);

    configASSERT(status == pdPASS);

    vTaskStartScheduler();

    // code will never reach here if everything goes well.
    while (true) {
        printf("Hello, world!\n");
    }

    return 0;
}
