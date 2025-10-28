#include <Arduino_FreeRTOS.h> // includem libraria pentru task-uri
#include <semphr.h> // includem libraria pentru semafoare/mutex-uri

#define BUFFER_SIZE 5   // avem 5 cutii (n > 3)
int buffer[BUFFER_SIZE];  // vectorul care reprezinta cutiile
int inIndex = 0;          // pozitia unde producătorul pune un obiect
int outIndex = 0;         // pozitia de unde consumatorul ia un obiect

int produsID = 1; // contor pentru a vedea cate produse am produs pana acum

SemaphoreHandle_t semEmpty;   // numara cutiile libere
SemaphoreHandle_t semFull;    // numara cutiile pline
SemaphoreHandle_t mutexBuf;   // protejeaza accesul la buffer

void TaskProducer(void *pvParameters);
void TaskConsumer(void *pvParameters);

void setup() { // aici definim taskurile si cream semafoarele
  Serial.begin(9600);
  // deschidem comunicarea seriala
  semEmpty = xSemaphoreCreateCounting(BUFFER_SIZE, BUFFER_SIZE);
  // semafor incremental, initial are valoarea BUFFER_SIZE
  semFull = xSemaphoreCreateCounting(BUFFER_SIZE, 0);
  // semafor incremental, initial are valoarea 0
  mutexBuf = xSemaphoreCreateMutex();
  // mutexul care protejeaza accesul la buffer
  if (semEmpty == NULL || semFull == NULL || mutexBuf == NULL) {
    Serial.println("Eroare la creare semafoare/mutex!");
    while (1); // oprire program daca nu se pot crea semafoarele
  }

  xTaskCreate(TaskProducer, "Producer", 256, NULL, 2, NULL);     // producator
  xTaskCreate(TaskConsumer, "Consumer1", 256, (void*)1, 1, NULL); // consumator 1
  xTaskCreate(TaskConsumer, "Consumer2", 256, (void*)2, 1, NULL); // consumator 2

  vTaskStartScheduler(); // pornim scheduler-ul
}

void loop() {
  // loop() este gol
}

void TaskProducer(void *pvParameters) {

  while (1) {
    vTaskDelay(pdMS_TO_TICKS(750)); // timpul de producere a unui obiect

    xSemaphoreTake(semEmpty, portMAX_DELAY); // se asteapta cutie libera

    xSemaphoreTake(mutexBuf, portMAX_DELAY); // obtinem acces la buffer

    buffer[inIndex] = produsID; // "punem" obiectul nou creat in buffer

    Serial.print("[PRODUCATOR] Am produs obiectul "); // afisam datele despre productie
    Serial.print(produsID);
    Serial.print(" in cutia ");
    Serial.println(inIndex + 1);
    produsID++;

    // Mutam indexul inainte (circular)
    inIndex = (inIndex + 1) % BUFFER_SIZE;

    xSemaphoreGive(mutexBuf);
    // eliberam mutex-ul
    xSemaphoreGive(semFull);
    // actualizam inventarul
  }
}

void TaskConsumer(void *pvParameters) {
  int id = (int) pvParameters;  // pentru afisare

  while (1) {
    xSemaphoreTake(semFull, portMAX_DELAY); // asteptam un obiect

    xSemaphoreTake(mutexBuf, portMAX_DELAY); // obtinem acces la buffer

    int item = buffer[outIndex]; // "luam" obiectul din inventar pentru a-l consuma
    Serial.print("[CONSUMATOR ");
    Serial.print(id);
    Serial.print("] Am consumat obiectul ");
    Serial.print(item);
    Serial.print(" din cutia ");
    Serial.println(outIndex + 1);

    // Mutam indexul inainte (circular)
    outIndex = (outIndex + 1) % BUFFER_SIZE;

    xSemaphoreGive(mutexBuf); // eliberam mutex-ul

    xSemaphoreGive(semEmpty); // anuntam ca o cutie este goala

    vTaskDelay(pdMS_TO_TICKS(500 + (rand() % 1500))); // simulam timpul de consum (aletoriu intre 0.5 - 2 secunde)
  }
}
