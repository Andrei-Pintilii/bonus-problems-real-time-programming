#include <Arduino_FreeRTOS.h> // biblioteca rtos 
#include <semphr.h> // biblioteca pentr utilizarea semafoarelor

#define nr_cutii 6 // numarul de cutii

// definirea celor 3 functii ce vor fi utilizate
void Produce(void *pvParameters);
void Consuma(void *pvParameters);
void AfiseazaStoc(void *pvParameters);

// 2 handle-uri pentru semafoare
SemaphoreHandle_t EmptyBoxes; // tine evidenta la numarul de cutii disponibile
SemaphoreHandle_t FullBoxes; // tine evidenta la numarul de cutii care au produse in ele

int stoc = 0; // variabila globala pentru a retine si afisa numarul de produse din stoc

void setup() {
  Serial.begin(9600); // inceperea comunicarii seriale

  EmptyBoxes = xSemaphoreCreateCounting(nr_cutii, nr_cutii); // vezi randurile 12 si 13
  FullBoxes = xSemaphoreCreateCounting(nr_cutii, 0);

// crearea celor 3 taskuri, fiecare de 128 cuvinte, cel de afisare avand prioritate ridicata pentru a puteaa afisa oricand
  xTaskCreate(Produce, "Produce", 128, NULL, 2, NULL);
  xTaskCreate(Consuma, "Consuma", 128, NULL, 2, NULL);
  xTaskCreate(AfiseazaStoc, "Afisare", 128, NULL, 1, NULL);
// se porneste algoritmul de planificare
  vTaskStartScheduler();

}

void loop() {} //nimic in loop

// functia care adauga produse in stoc, atat timp cat este loc
void Produce(void *pvParameters)
{
  while(1) // bucla infinita
  {
    xSemaphoreTake(EmptyBoxes, portMAX_DELAY); // asteapta sa vada daca exista cutii goale

    stoc++; // incremeteaza stocul pentru a putea afisa corect stocul curent
    Serial.println("A fost produs un obiect");

    xSemaphoreGive(FullBoxes); // adauga un obiect in stoc

    vTaskDelay(pdMS_TO_TICKS(1000)); // timp de producere al unui obiect
  }
}

// functia care scoate produse din stoc, daca exista ceva in el
void Consuma(void *pvParameters)
{
  while(1) // bucla infinita
  {
    xSemaphoreTake(FullBoxes, portMAX_DELAY); // asteapta sa vada daca exista cutii pline in stoc

    stoc--; // decrementeaza stocul pentru a putea afisa corect stocul curent
    Serial.println("A fost consumat un obiect");

    xSemaphoreGive(EmptyBoxes); // scoate un obiect din stoc

    vTaskDelay(pdMS_TO_TICKS(1500)); // timp de consum al unui obiect / frecventa de consum
  }
}

// functia care afiseaza stocul curent
void AfiseazaStoc(void *pvParameters)
{
  while(1) // bucla infinita
  {
    Serial.print("Stoc curent: "); // se printeaza stocul curent
    Serial.println(stoc);
    vTaskDelay(pdMS_TO_TICKS(2000)); // frecventa de afisare a stocului
  }
}