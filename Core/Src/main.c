/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file main.c
  * @brief Gra PONG
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "stm32f429i_discovery_lcd.h"
#include "stm32f429i_discovery.h"
extern LTDC_HandleTypeDef LtdcHandler;
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
typedef enum {
    STAN_INTRO = 0,
    STAN_MENU_GLOWNE,
    STAN_WYBOR_MAPY,
    STAN_GRA,
    STAN_MENU_KONIEC_GRY
} StanGry;

typedef struct {
	uint16_t czestotliwosc;
	uint16_t czas_trwania;
} Nuta;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define SZEROKOSC_PALETKI 10
#define WYSOKOSC_PALETKI 60
#define ROZMIAR_PILKI 8
#define PREDKOSC_PALETKI 6
#define MARGINES_PALETKI 20
#define KANAL_JOY1 11
#define KANAL_JOY2 12
#define LCD_BUFOR_RAMKI_2 ((uint32_t)(SDRAM_DEVICE_ADDR + 240 * 320 * 4))
#define PUNKTACJA_WYGRYWAJACA 11

#define NUTA_A3  220
#define NUTA_B3  247
#define NUTA_C4  262
#define NUTA_CS4 277
#define NUTA_D4  294
#define NUTA_E4  330
#define NUTA_F4  349
#define NUTA_FS4 370
#define NUTA_G4  392
#define NUTA_A4  440
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

const Nuta korobeiniki[] = {
    {NUTA_E4, 300}, {NUTA_B3, 150}, {NUTA_C4, 150}, {NUTA_D4, 300}, {NUTA_C4, 150}, {NUTA_B3, 150},
    {NUTA_A3, 300}, {NUTA_A3, 150}, {NUTA_C4, 150}, {NUTA_E4, 300}, {NUTA_D4, 150}, {NUTA_C4, 150},
    {NUTA_B3, 450}, {NUTA_C4, 150}, {NUTA_D4, 300}, {NUTA_E4, 300},
    {NUTA_C4, 300}, {NUTA_A3, 300}, {NUTA_A3, 600},
    {NUTA_D4, 450}, {NUTA_F4, 150}, {NUTA_A4, 300}, {NUTA_G4, 150}, {NUTA_F4, 150},
    {NUTA_E4, 450}, {NUTA_C4, 150}, {NUTA_E4, 300}, {NUTA_D4, 150}, {NUTA_C4, 150},
    {NUTA_B3, 300}, {NUTA_B3, 150}, {NUTA_C4, 150}, {NUTA_D4, 300}, {NUTA_E4, 300},
    {NUTA_C4, 300}, {NUTA_A3, 300}, {NUTA_A3, 300}, {0, 300},
};

const Nuta melodia_konca_gry[] = {
    {NUTA_G4, 200}, {NUTA_FS4, 200}, {NUTA_F4, 200}, {NUTA_E4, 600},
    {0, 200},
    {NUTA_A3, 200}, {NUTA_C4, 200}, {NUTA_E4, 200}, {NUTA_A4, 800}
};

const Nuta* aktualny_utwor = NULL;
int dlugosc_aktualnego_utworu = 0;
int indeks_aktualnej_nuty = 0;
uint32_t czas_startu_nuty = 0;
uint8_t czy_nuta_gra = 0;
uint8_t muzyka_wlaczona = 0;

uint8_t wybrana_mapa = 0;
uint32_t aktualny_kolor_tla = LCD_COLOR_BLACK;
uint32_t aktualny_kolor_paletek = LCD_COLOR_WHITE;

uint8_t koniec_gry = 0;
float predkosc_pilki = 2.5f;
int gracz1_wysokosc = WYSOKOSC_PALETKI;
int gracz2_wysokosc = WYSOKOSC_PALETKI;
int gracz1_y = (320 - WYSOKOSC_PALETKI) / 2;
int gracz2_y = (320 - WYSOKOSC_PALETKI) / 2;
int gracz1_mod_predkosci = 0;
int gracz2_mod_predkosci = 0;

int typy_bonusow[3] = {0, 0, 0};
int bonus_x[3] = {0, 0, 0};
int bonus_y[3] = {0, 0, 0};
uint32_t czas_ostatniego_bonusu[3] = {0, 0, 0};
int rozmiar_bonusu = 20;

uint8_t gracz1_tarcza = 0;
uint8_t gracz2_tarcza = 0;
uint8_t gracz1_zdezorientowany = 0;
uint8_t gracz2_zdezorientowany = 0;
uint8_t gracz1_zamrozony = 0;
uint8_t gracz2_zamrozony = 0;
uint8_t pilka_widmo_aktywna = 0;

uint32_t gracz1_czas_efektu = 0;
uint32_t gracz2_czas_efektu = 0;
uint32_t pilka_czas_efektu = 0;

uint8_t ostatnie_odbicie_przez = 0;
int pilka_x = 240 / 2;
int pilka_y = 320 / 2;
int pilka_dx = 2;
int pilka_dy = 1;
int wynik1 = 0, wynik2 = 0;
int wygrane_serie1 = 0, wygrane_serie2 = 0;

uint8_t aktywna_warstwa = 0;
uint16_t wartosc_adc1 = 0;
uint16_t wartosc_adc2 = 0;

StanGry stan_gry = STAN_INTRO;
uint8_t wybor_w_menu = 0;
uint8_t menu_wymaga_odswiezenia = 1;
/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;
DMA2D_HandleTypeDef hdma2d;
I2C_HandleTypeDef hi2c3;
LTDC_HandleTypeDef hltdc;
SPI_HandleTypeDef hspi5;
TIM_HandleTypeDef htim3;
SDRAM_HandleTypeDef hsdram1;

/* USER CODE BEGIN PV */
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA2D_Init(void);
static void MX_FMC_Init(void);
static void MX_I2C3_Init(void);
static void MX_LTDC_Init(void);
static void MX_SPI5_Init(void);
static void MX_ADC1_Init(void);
static void MX_TIM3_Init(void);

/* USER CODE BEGIN PFP */
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

// Ustawia częstotliwość PWM timera dla buzzera.
void UstawCzestotliwosc(uint32_t czestotliwosc)
{
    if (czestotliwosc == 0)
    {
        HAL_TIM_PWM_Stop(&htim3, TIM_CHANNEL_1);
        return;
    }

    uint32_t okres = 1000000 / czestotliwosc - 1;
    TIM3->ARR = okres;
    TIM3->CCR1 = okres / 2;
    TIM3->CNT = 0;

    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
}

// Zatrzymuje odtwarzanie muzyki.
void ZatrzymajMuzyke() {
    muzyka_wlaczona = 0;
    UstawCzestotliwosc(0);
}

// Zmienia aktualnie odtwarzany utwór na nowy.
void ZmienUtwor(const Nuta* nowy_utwor, int dlugosc) {
    if (nowy_utwor == NULL) {
        ZatrzymajMuzyke();
        return;
    }
    aktualny_utwor = nowy_utwor;
    dlugosc_aktualnego_utworu = dlugosc;
    indeks_aktualnej_nuty = 0;
    czy_nuta_gra = 0;
    czas_startu_nuty = HAL_GetTick();
    muzyka_wlaczona = 1;
    UstawCzestotliwosc(0);
}

// Obsługuje nieblokujące odtwarzanie kolejnych nut.
void AktualizujMuzyke(void) {
    if (!muzyka_wlaczona || aktualny_utwor == NULL) return;

    uint32_t teraz = HAL_GetTick();
    uint16_t czas_trwania = czy_nuta_gra ? aktualny_utwor[indeks_aktualnej_nuty].czas_trwania : 20;

    if (teraz - czas_startu_nuty >= czas_trwania)
    {
        if (czy_nuta_gra) {
            UstawCzestotliwosc(0);
            czy_nuta_gra = 0;
            czas_startu_nuty = teraz;

            indeks_aktualnej_nuty++;
            if (indeks_aktualnej_nuty >= dlugosc_aktualnego_utworu) {
                if (aktualny_utwor == korobeiniki) indeks_aktualnej_nuty = 0;
                else ZatrzymajMuzyke();
            }
        } else {
            UstawCzestotliwosc(aktualny_utwor[indeks_aktualnej_nuty].czestotliwosc);
            czy_nuta_gra = 1;
            czas_startu_nuty = teraz;
        }
    }
}

// Odtwarza krótki dźwięk punktu.
void ZrobPikniecie()
{
	UstawCzestotliwosc(444);
	HAL_Delay(100);
	UstawCzestotliwosc(0);
    if(muzyka_wlaczona) czas_startu_nuty = HAL_GetTick();
}

// Odtwarza krótki dźwięk odbicia.
void ZrobDzwiekOdbicia()
{
    UstawCzestotliwosc(777);
    HAL_Delay(30);
    UstawCzestotliwosc(0);
    if(muzyka_wlaczona) czas_startu_nuty = HAL_GetTick();
}

// Resetuje pozycję i parametry piłki po golu.
void ResetujPilke(void) {
    pilka_x = 240 / 2;
    pilka_y = 320 / 2;
    predkosc_pilki = 2.5f;
    pilka_widmo_aktywna = 0;
    int kierunekX = (rand() % 2 == 0) ? 1 : -1;
    int kierunekY = (rand() % 2 == 0) ? 1 : -1;
    pilka_dx = kierunekX;
    pilka_dy = kierunekY * ((rand() % 2) + 1);
}

// Główna logika fizyki gry, kolizji i bonusów.
void AktualizujGre(void) {
    pilka_x += (int)(pilka_dx * predkosc_pilki);
    pilka_y += (int)(pilka_dy * predkosc_pilki);

    if (pilka_y <= 0 || pilka_y >= 320 - ROZMIAR_PILKI) {
        pilka_dy = -pilka_dy;
        ZrobDzwiekOdbicia();
    }

    int tolerancja_krawedzi = 4;

    if (pilka_dx < 0 &&
        pilka_x <= 15 + SZEROKOSC_PALETKI && pilka_x >= 15 &&
        pilka_y + ROZMIAR_PILKI >= gracz1_y + tolerancja_krawedzi &&
        pilka_y <= gracz1_y + gracz1_wysokosc - tolerancja_krawedzi)
    {
        pilka_x = 15 + SZEROKOSC_PALETKI;
        pilka_dx = -pilka_dx;
        pilka_dy = (rand() % 5) - 2; if (pilka_dy == 0) pilka_dy = 1;
        if (predkosc_pilki < 5.0f && !pilka_widmo_aktywna) predkosc_pilki += 0.2f;

        ZrobDzwiekOdbicia();
        ostatnie_odbicie_przez = 1;
    }

    if (pilka_dx > 0 &&
        pilka_x >= 240 - 15 - SZEROKOSC_PALETKI - ROZMIAR_PILKI && pilka_x <= 240 - 15 - ROZMIAR_PILKI &&
        pilka_y + ROZMIAR_PILKI >= gracz2_y + tolerancja_krawedzi &&
        pilka_y <= gracz2_y + gracz2_wysokosc - tolerancja_krawedzi)
    {
        pilka_x = 240 - 15 - SZEROKOSC_PALETKI - ROZMIAR_PILKI;
        pilka_dx = -pilka_dx;
        pilka_dy = (rand() % 5) - 2; if (pilka_dy == 0) pilka_dy = 1;
        if (predkosc_pilki < 5.0f && !pilka_widmo_aktywna) predkosc_pilki += 0.2f;
        ZrobDzwiekOdbicia();
        ostatnie_odbicie_przez = 2;
    }

    if (pilka_x < 0) {
        if (gracz1_tarcza) {
            gracz1_tarcza = 0; pilka_x = 5; pilka_dx = -pilka_dx; ZrobDzwiekOdbicia();
        }
        else {
            wynik2++;
            ZrobPikniecie();
            ResetujPilke();
            ostatnie_odbicie_przez = 0;
            if (wynik2 >= PUNKTACJA_WYGRYWAJACA) {
                koniec_gry = 1; wygrane_serie2++;
                ZmienUtwor(melodia_konca_gry, sizeof(melodia_konca_gry) / sizeof(Nuta));
            }
        }
    }
    if (pilka_x > 240 - ROZMIAR_PILKI) {
        if (gracz2_tarcza) {
            gracz2_tarcza = 0; pilka_x = 240 - 5 - ROZMIAR_PILKI; pilka_dx = -pilka_dx; ZrobDzwiekOdbicia();
        }
        else {
            wynik1++; ZrobPikniecie(); ResetujPilke(); ostatnie_odbicie_przez = 0;
            if (wynik1 >= PUNKTACJA_WYGRYWAJACA) {
                koniec_gry = 1; wygrane_serie1++;
                ZmienUtwor(melodia_konca_gry, sizeof(melodia_konca_gry) / sizeof(Nuta));
            }
        }
    }

    uint32_t teraz = HAL_GetTick();

    if (typy_bonusow[0] == 0 && !koniec_gry) {
        if (teraz - czas_ostatniego_bonusu[0] > 6000) {
            if (rand() % 100 < 50) {
                typy_bonusow[0] = (rand() % 3) + 1;
                bonus_x[0] = 80 + (rand() % 80);
                bonus_y[0] = 40 + (rand() % 240);
            }
            czas_ostatniego_bonusu[0] = teraz;
        }
    }
    if (typy_bonusow[1] == 0 && !koniec_gry) {
        if (teraz - czas_ostatniego_bonusu[1] > 10000) {
            if (rand() % 100 < 40) { typy_bonusow[1] = (rand() % 3) + 4; bonus_x[1] = 80 + (rand() % 80); bonus_y[1] = 40 + (rand() % 240); }
            czas_ostatniego_bonusu[1] = teraz;
        }
    }
    if (typy_bonusow[2] == 0 && !koniec_gry) {
        if (teraz - czas_ostatniego_bonusu[2] > 15000) {
            if (rand() % 100 < 30) { typy_bonusow[2] = (rand() % 3) + 7; bonus_x[2] = 80 + (rand() % 80); bonus_y[2] = 40 + (rand() % 240); }
            czas_ostatniego_bonusu[2] = teraz;
        }
    }

    for (int i = 0; i < 3; i++) {
        if (typy_bonusow[i] > 0) {
            if (pilka_x < bonus_x[i] + rozmiar_bonusu && pilka_x + ROZMIAR_PILKI > bonus_x[i] &&
                pilka_y < bonus_y[i] + rozmiar_bonusu && pilka_y + ROZMIAR_PILKI > bonus_y[i])
            {
                if (ostatnie_odbicie_przez > 0)
                {
                    int typ = typy_bonusow[i];
                    uint8_t beneficjent = ostatnie_odbicie_przez;
                    uint8_t przeciwnik = (beneficjent == 1) ? 2 : 1;
                    ZrobDzwiekOdbicia();

                    switch(typ) {
                        case 1: if(beneficjent==1) { gracz1_wysokosc = 100; gracz1_czas_efektu = teraz; } else { gracz2_wysokosc = 100; gracz2_czas_efektu = teraz; } break;
                        case 2: if(beneficjent==1) gracz1_tarcza = 1; else gracz2_tarcza = 1; break;
                        case 3: if(beneficjent==1) { gracz1_mod_predkosci = 5; gracz1_czas_efektu = teraz; } else { gracz2_mod_predkosci = 5; gracz2_czas_efektu = teraz; } break;

                        case 4: predkosc_pilki = 3.5f; pilka_czas_efektu = teraz; break;
                        case 5: predkosc_pilki = 1.5f; pilka_czas_efektu = teraz; break;
                        case 6: pilka_widmo_aktywna = 1; pilka_czas_efektu = teraz; break;

                        case 7: if(przeciwnik==1) { gracz1_zdezorientowany = 1; gracz1_czas_efektu = teraz; } else { gracz2_zdezorientowany = 1; gracz2_czas_efektu = teraz; } break;
                        case 8: if(przeciwnik==1) { gracz1_wysokosc = 30; gracz1_czas_efektu = teraz; } else { gracz2_wysokosc = 30; gracz2_czas_efektu = teraz; } break;
                        case 9: if(przeciwnik==1) { gracz1_zamrozony = 1; gracz1_czas_efektu = teraz; } else { gracz2_zamrozony = 1; gracz2_czas_efektu = teraz; } break;
                    }
                    typy_bonusow[i] = 0;
                }
            }
        }
    }

    if (teraz - gracz1_czas_efektu > 7000) {
        if (gracz1_wysokosc != WYSOKOSC_PALETKI) gracz1_wysokosc = WYSOKOSC_PALETKI;
        gracz1_zdezorientowany = 0; gracz1_mod_predkosci = 0; gracz1_zamrozony = 0;
    }
    if (teraz - gracz2_czas_efektu > 7000) {
        if (gracz2_wysokosc != WYSOKOSC_PALETKI) gracz2_wysokosc = WYSOKOSC_PALETKI;
        gracz2_zdezorientowany = 0; gracz2_mod_predkosci = 0; gracz2_zamrozony = 0;
    }
    if (teraz - pilka_czas_efektu > 5000) {
        if (predkosc_pilki > 3.0f || predkosc_pilki < 2.0f) predkosc_pilki = 2.5f;
        pilka_widmo_aktywna = 0;
    }

    if (!gracz1_zamrozony) {
        int predkosc1 = PREDKOSC_PALETKI + gracz1_mod_predkosci;
        int kierunek1 = predkosc1;
        if (gracz1_zdezorientowany) kierunek1 = -predkosc1;

        if (wartosc_adc1 < 1500) gracz1_y += kierunek1;
        else if (wartosc_adc1 > 2600) gracz1_y -= kierunek1;

        if (gracz1_y < MARGINES_PALETKI) gracz1_y = MARGINES_PALETKI;
        if (gracz1_y > 320 - gracz1_wysokosc - MARGINES_PALETKI) gracz1_y = 320 - gracz1_wysokosc - MARGINES_PALETKI;
    }

    if (!gracz2_zamrozony) {
        int predkosc2 = PREDKOSC_PALETKI + gracz2_mod_predkosci;
        int kierunek2 = predkosc2;
        if (gracz2_zdezorientowany) kierunek2 = -predkosc2;

        if (wartosc_adc2 < 1500) gracz2_y += kierunek2;
        else if (wartosc_adc2 > 2600) gracz2_y -= kierunek2;

        if (gracz2_y < MARGINES_PALETKI) gracz2_y = MARGINES_PALETKI;
        if (gracz2_y > 320 - gracz2_wysokosc - MARGINES_PALETKI) gracz2_y = 320 - gracz2_wysokosc - MARGINES_PALETKI;
    }
}

// Konfiguruje ADC1 i GPIO bezpośrednio na rejestrach.
void KonfigurujRejestryADC(void) {
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOCEN;
    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;
    GPIOC->MODER |= (3U << 2) | (3U << 4);
    GPIOC->PUPDR &= ~((3U << 2) | (3U << 4));
    ADC1->CR1 = 0;
    ADC1->CR2 = 0;
    ADC1->SMPR1 |= (7U << 3) | (7U << 6);
    ADC1->CR2 |= ADC_CR2_ADON;
    for (volatile int i = 0; i < 10000; ++i);
}

// Odczytuje wartość ADC (0-4095) dla podanego kanału.
uint16_t CzytajADC(uint8_t kanal) {
    ADC1->SQR3 = kanal;
    ADC1->CR2 |= ADC_CR2_SWSTART;
    while (!(ADC1->SR & ADC_SR_EOC));
    return ADC1->DR;
}
/* USER CODE END 0 */

int main(void)
{
  /* USER CODE BEGIN 1 */
    srand(HAL_GetTick());
  /* USER CODE END 1 */
  HAL_Init();
  SystemClock_Config();
  MX_GPIO_Init(); MX_DMA2D_Init(); MX_FMC_Init(); MX_I2C3_Init();
  MX_LTDC_Init(); MX_SPI5_Init(); MX_ADC1_Init(); MX_TIM3_Init();

  /* USER CODE BEGIN 2 */
  BSP_LCD_Init();
  BSP_SDRAM_Init();

  BSP_LCD_LayerDefaultInit(LCD_BACKGROUND_LAYER, LCD_FRAME_BUFFER);
  BSP_LCD_LayerDefaultInit(LCD_FOREGROUND_LAYER, LCD_BUFOR_RAMKI_2);

  BSP_LCD_SelectLayer(LCD_BACKGROUND_LAYER);
  BSP_LCD_Clear(LCD_COLOR_BLACK);
  BSP_LCD_SetTransparency(LCD_BACKGROUND_LAYER, 255);

  BSP_LCD_SelectLayer(LCD_FOREGROUND_LAYER);
  BSP_LCD_Clear(LCD_COLOR_BLACK);
  BSP_LCD_SetTransparency(LCD_FOREGROUND_LAYER, 0);

  aktywna_warstwa = 0;
  KonfigurujRejestryADC();
  HAL_Delay(100);
  ZrobPikniecie();

  stan_gry = STAN_INTRO;
  menu_wymaga_odswiezenia = 1;
  /* USER CODE END 2 */

  /* USER CODE BEGIN WHILE */
  while (1)
  {
      uint16_t joystick1 = CzytajADC(KANAL_JOY1);
      uint16_t joystick2 = CzytajADC(KANAL_JOY2);
      uint8_t uzytkownik_wcisnal = (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == GPIO_PIN_SET);
      wartosc_adc1 = joystick1;
      wartosc_adc2 = joystick2;

      switch (stan_gry)
      {
      case STAN_INTRO:
          {
        	  BSP_LCD_SelectLayer(aktywna_warstwa);
        	  BSP_LCD_Clear(LCD_COLOR_BLACK);
        	  BSP_LCD_SetBackColor(LCD_COLOR_BLACK);
        	  BSP_LCD_SetFont(&Font20);
        	  BSP_LCD_SetTextColor(LCD_COLOR_CYAN);
        	  BSP_LCD_DisplayStringAt(0, 80,  (uint8_t*)"Jakub Blada", CENTER_MODE);
        	  BSP_LCD_SetTextColor(LCD_COLOR_WHITE);
        	  BSP_LCD_DisplayStringAt(0, 120, (uint8_t*)"prezentuje", CENTER_MODE);
        	  BSP_LCD_SetTextColor(LCD_COLOR_YELLOW);
        	  BSP_LCD_DisplayStringAt(0, 170, (uint8_t*)"P  O  N  G", CENTER_MODE);
        	  HAL_Delay(3000);

        	  for (int alpha = 255; alpha >= 0; alpha--) {
        	      BSP_LCD_SetTransparency(aktywna_warstwa, alpha);
        	      HAL_Delay(10);
        	  }
        	  BSP_LCD_SetTransparency(aktywna_warstwa, 255);

        	  ZmienUtwor(korobeiniki, sizeof(korobeiniki) / sizeof(Nuta));
        	  stan_gry = STAN_MENU_GLOWNE;
        	  menu_wymaga_odswiezenia = 1;
              break;
          }

          case STAN_MENU_GLOWNE:
          {
        	  AktualizujMuzyke();

        	  if (menu_wymaga_odswiezenia) {
        	      BSP_LCD_SelectLayer(aktywna_warstwa);
        	      BSP_LCD_Clear(LCD_COLOR_BLACK);
        	      BSP_LCD_SetBackColor(LCD_COLOR_BLACK);
        	      BSP_LCD_SetFont(&Font20);
        	      BSP_LCD_SetTextColor(LCD_COLOR_YELLOW);
        	      BSP_LCD_DisplayStringAt(0, 80, (uint8_t*)"P  O  N  G", CENTER_MODE);
        	      BSP_LCD_SetTextColor(LCD_COLOR_CYAN);
        	      BSP_LCD_DisplayStringAt(0, 160, (uint8_t*)"PLAY", CENTER_MODE);
        	      BSP_LCD_SetTextColor(LCD_COLOR_GREEN);
        	      BSP_LCD_DrawRect(90, 152, 60, 36);
        	      BSP_LCD_SetFont(&Font16);
        	      BSP_LCD_SetTextColor(LCD_COLOR_GRAY);
        	      BSP_LCD_DisplayStringAt(0, 260, (uint8_t*)"USER = start", CENTER_MODE);
        	      menu_wymaga_odswiezenia = 0;
        	  }

        	  if (uzytkownik_wcisnal) {
        	      HAL_Delay(200);
        	      while (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == GPIO_PIN_SET);

        	      wybrana_mapa = 0;
        	      menu_wymaga_odswiezenia = 1;
        	      stan_gry = STAN_WYBOR_MAPY;
        	  }
        	  break;
          }

          case STAN_WYBOR_MAPY:
          {
        	                AktualizujMuzyke();

        	          	  if (menu_wymaga_odswiezenia) {
        	          	      uint8_t ukryta_warstwa = (aktywna_warstwa == 0) ? 1 : 0;
        	          	      BSP_LCD_SelectLayer(ukryta_warstwa);
        	          	      BSP_LCD_Clear(LCD_COLOR_BLACK);
        	          	      BSP_LCD_SetBackColor(LCD_COLOR_BLACK);

        	          	      BSP_LCD_SetFont(&Font20);
        	          	      BSP_LCD_SetTextColor(LCD_COLOR_CYAN);
        	          	      BSP_LCD_DisplayStringAt(0, 50, (uint8_t*)"WYBIERZ MAPE", CENTER_MODE);

        	          	      BSP_LCD_SetFont(&Font24);
        	          	      if (wybrana_mapa == 0) {
        	          	          BSP_LCD_SetTextColor(LCD_COLOR_WHITE); BSP_LCD_DisplayStringAt(0, 140, (uint8_t*)"< CLASSIC >", CENTER_MODE);
        	          	          BSP_LCD_SetTextColor(LCD_COLOR_GRAY); BSP_LCD_SetFont(&Font16); BSP_LCD_DisplayStringAt(0, 170, (uint8_t*)"(Czarna)", CENTER_MODE);
        	          	      }
        	          	      else if (wybrana_mapa == 1) {
        	          	          BSP_LCD_SetTextColor(LCD_COLOR_GREEN); BSP_LCD_DisplayStringAt(0, 140, (uint8_t*)"< TENNIS >", CENTER_MODE);
        	          	          BSP_LCD_SetTextColor(LCD_COLOR_GRAY); BSP_LCD_SetFont(&Font16); BSP_LCD_DisplayStringAt(0, 170, (uint8_t*)"(Zielona)", CENTER_MODE);
        	          	      }
        	          	      else if (wybrana_mapa == 2) {
        	          	          BSP_LCD_SetTextColor(LCD_COLOR_BLUE); BSP_LCD_DisplayStringAt(0, 140, (uint8_t*)"< SPACE >", CENTER_MODE);
        	          	          BSP_LCD_SetTextColor(LCD_COLOR_GRAY); BSP_LCD_SetFont(&Font16); BSP_LCD_DisplayStringAt(0, 170, (uint8_t*)"(Granatowa)", CENTER_MODE);
        	          	      }

        	          	      BSP_LCD_SetFont(&Font16);
        	          	      BSP_LCD_SetTextColor(LCD_COLOR_WHITE);
        	          	      BSP_LCD_DisplayStringAt(5, 240, (uint8_t*)"JOY PLAYER1 = Zmien", CENTER_MODE);
        	          	      BSP_LCD_DisplayStringAt(5, 260, (uint8_t*)"BUTTON USER = Start", CENTER_MODE);

        	          	      BSP_LCD_SetTransparency(ukryta_warstwa, 255);
        	          	      BSP_LCD_SetTransparency(aktywna_warstwa, 0);
        	          	      aktywna_warstwa = ukryta_warstwa;

        	          	      menu_wymaga_odswiezenia = 0;
        	          	  }

        	          	  static uint32_t ostatnia_zmiana_mapy = 0;
        	          	  if (HAL_GetTick() - ostatnia_zmiana_mapy > 200) {
        	          	      if (joystick1 < 1400) { wybrana_mapa++; if(wybrana_mapa > 2) wybrana_mapa = 0; menu_wymaga_odswiezenia = 1; ostatnia_zmiana_mapy = HAL_GetTick(); }
        	          	      if (joystick1 > 2700) { if(wybrana_mapa == 0) wybrana_mapa = 2; else wybrana_mapa--; menu_wymaga_odswiezenia = 1; ostatnia_zmiana_mapy = HAL_GetTick(); }
        	          	  }

        	          	  if (uzytkownik_wcisnal) {
        	          	      HAL_Delay(200);
        	          	      while (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == GPIO_PIN_SET);

        	          	      if (wybrana_mapa == 0) { aktualny_kolor_tla = LCD_COLOR_BLACK; aktualny_kolor_paletek = LCD_COLOR_WHITE; }
        	          	      else if (wybrana_mapa == 1) { aktualny_kolor_tla = 0xFF004000; aktualny_kolor_paletek = LCD_COLOR_WHITE; }
        	          	      else if (wybrana_mapa == 2) { aktualny_kolor_tla = 0xFF000040; aktualny_kolor_paletek = LCD_COLOR_CYAN; }

        	          	      ZatrzymajMuzyke();

        	          	      wynik1 = wynik2 = 0;
        	          	      gracz1_y = gracz2_y = (320 - WYSOKOSC_PALETKI) / 2;
        	          	      ResetujPilke();
        	          	      koniec_gry = 0;

        	          	      gracz1_wysokosc = WYSOKOSC_PALETKI; gracz2_wysokosc = WYSOKOSC_PALETKI;
        	          	      for(int k=0;k<3;k++) { typy_bonusow[k]=0; czas_ostatniego_bonusu[k]=HAL_GetTick(); }
        	          	      gracz1_tarcza = 0; gracz2_tarcza = 0; gracz1_zdezorientowany = 0; gracz2_zdezorientowany = 0;
                              gracz1_zamrozony = 0; gracz2_zamrozony = 0; gracz1_mod_predkosci = 0; gracz2_mod_predkosci = 0;
                              pilka_widmo_aktywna = 0; ostatnie_odbicie_przez = 0;

        	          	      stan_gry = STAN_GRA;
        	          	  }
        	          	  break;
          }

          case STAN_GRA:
          {
        	  if (!koniec_gry)
        	  {
        	      AktualizujGre();

        	      uint8_t ukryta_warstwa = (aktywna_warstwa == 0) ? 1 : 0;
        	      BSP_LCD_SelectLayer(ukryta_warstwa);
        	      BSP_LCD_Clear(aktualny_kolor_tla);

        	      if(wybrana_mapa == 0) BSP_LCD_SetTextColor(LCD_COLOR_GRAY);
        	      else BSP_LCD_SetTextColor(LCD_COLOR_WHITE);
        	      for (int y = 0; y < 320; y += 20) BSP_LCD_FillRect(240/2 - 1, y, 2, 10);

        	      if (wybrana_mapa == 1) {
        	          BSP_LCD_SetTextColor(0xFF006000);
        	          for(int i=0; i<320; i+=40) BSP_LCD_DrawHLine(0, i, 240);
        	          for(int i=0; i<240; i+=40) BSP_LCD_DrawVLine(i, 0, 320);
        	      }

        	      for (int i = 0; i < 3; i++) {
        	          if (typy_bonusow[i] > 0) {
        	              int typ = typy_bonusow[i]; int x = bonus_x[i]; int y = bonus_y[i];

        	              if(typ == 1) BSP_LCD_SetTextColor(LCD_COLOR_GREEN);
        	              else if(typ == 2) BSP_LCD_SetTextColor(LCD_COLOR_YELLOW);
        	              else if(typ == 3) BSP_LCD_SetTextColor(LCD_COLOR_BLUE);
        	              else if(typ == 4) BSP_LCD_SetTextColor(LCD_COLOR_ORANGE);
        	              else if(typ == 5) BSP_LCD_SetTextColor(LCD_COLOR_WHITE);
        	              else if(typ == 6) BSP_LCD_SetTextColor(LCD_COLOR_GRAY);
        	              else if(typ == 7) BSP_LCD_SetTextColor(LCD_COLOR_MAGENTA);
        	              else if(typ == 8) BSP_LCD_SetTextColor(LCD_COLOR_RED);
        	              else if(typ == 9) BSP_LCD_SetTextColor(LCD_COLOR_CYAN);

        	              if (typ <= 3) BSP_LCD_FillRect(x, y, rozmiar_bonusu, rozmiar_bonusu);
        	              else if (typ <= 6) BSP_LCD_FillCircle(x + rozmiar_bonusu/2, y + rozmiar_bonusu/2, rozmiar_bonusu/2);
        	              else {
        	                  Point Punkty[3];
        	                  Punkty[0].X = x + rozmiar_bonusu/2; Punkty[0].Y = y;
        	                  Punkty[1].X = x + rozmiar_bonusu; Punkty[1].Y = y + rozmiar_bonusu;
        	                  Punkty[2].X = x; Punkty[2].Y = y + rozmiar_bonusu;
        	                  BSP_LCD_FillPolygon(Punkty, 3);
        	              }
        	          }
        	      }

        	      if (gracz1_tarcza) { BSP_LCD_SetTextColor(LCD_COLOR_YELLOW); BSP_LCD_DrawVLine(2, 0, 320); }
        	      if (gracz2_tarcza) { BSP_LCD_SetTextColor(LCD_COLOR_YELLOW); BSP_LCD_DrawVLine(237, 0, 320); }

        	      if (gracz1_zamrozony) BSP_LCD_SetTextColor(LCD_COLOR_CYAN);
        	      else if (gracz1_zdezorientowany) BSP_LCD_SetTextColor(LCD_COLOR_MAGENTA);
        	      else if (gracz1_wysokosc > WYSOKOSC_PALETKI) BSP_LCD_SetTextColor(LCD_COLOR_GREEN);
        	      else if (gracz1_wysokosc < WYSOKOSC_PALETKI) BSP_LCD_SetTextColor(LCD_COLOR_RED);
        	      else if (gracz1_mod_predkosci > 0) BSP_LCD_SetTextColor(LCD_COLOR_BLUE);
        	      else BSP_LCD_SetTextColor(aktualny_kolor_paletek);
        	      BSP_LCD_FillRect(15, gracz1_y, SZEROKOSC_PALETKI, gracz1_wysokosc);

        	      if (gracz2_zamrozony) BSP_LCD_SetTextColor(LCD_COLOR_CYAN);
        	      else if (gracz2_zdezorientowany) BSP_LCD_SetTextColor(LCD_COLOR_MAGENTA);
        	      else if (gracz2_wysokosc > WYSOKOSC_PALETKI) BSP_LCD_SetTextColor(LCD_COLOR_GREEN);
        	      else if (gracz2_wysokosc < WYSOKOSC_PALETKI) BSP_LCD_SetTextColor(LCD_COLOR_RED);
        	      else if (gracz2_mod_predkosci > 0) BSP_LCD_SetTextColor(LCD_COLOR_BLUE);
        	      else BSP_LCD_SetTextColor(aktualny_kolor_paletek);
        	      BSP_LCD_FillRect(240 - 15 - SZEROKOSC_PALETKI, gracz2_y, SZEROKOSC_PALETKI, gracz2_wysokosc);

        	      if (pilka_widmo_aktywna) {
        	          if (pilka_x < 80 || pilka_x > 160) { BSP_LCD_SetTextColor(LCD_COLOR_GRAY); BSP_LCD_FillRect(pilka_x, pilka_y, ROZMIAR_PILKI, ROZMIAR_PILKI); }
        	      }
        	      else {
        	          if (predkosc_pilki > 3.0f) BSP_LCD_SetTextColor(LCD_COLOR_ORANGE);
        	          else if (predkosc_pilki < 2.0f) BSP_LCD_SetTextColor(LCD_COLOR_WHITE);
        	          else BSP_LCD_SetTextColor(LCD_COLOR_RED);
        	          BSP_LCD_FillRect(pilka_x, pilka_y, ROZMIAR_PILKI, ROZMIAR_PILKI);
        	      }

        	      char wynik_txt[20];
        	      BSP_LCD_SetTextColor(LCD_COLOR_YELLOW); BSP_LCD_SetFont(&Font20); BSP_LCD_SetBackColor(aktualny_kolor_tla);
        	      sprintf(wynik_txt, "%d : %d", wynik1, wynik2);
        	      BSP_LCD_DisplayStringAt(0, 10, (uint8_t*)wynik_txt, CENTER_MODE);

        	      BSP_LCD_SetTransparency(ukryta_warstwa, 255); BSP_LCD_SetTransparency(aktywna_warstwa, 0); aktywna_warstwa = ukryta_warstwa;
        	      HAL_Delay(10);
        	  }
        	  else
        	  {
        	      wybor_w_menu = 0;
        	      menu_wymaga_odswiezenia = 1;
        	      uint8_t ukryta = (aktywna_warstwa == 0) ? 1 : 0;
        	      BSP_LCD_SelectLayer(ukryta); BSP_LCD_Clear(LCD_COLOR_BLACK);
        	      BSP_LCD_SetTransparency(ukryta, 255); BSP_LCD_SetTransparency(aktywna_warstwa, 0); aktywna_warstwa = ukryta;
        	      stan_gry = STAN_MENU_KONIEC_GRY;
        	  }
        	  break;
          }

          case STAN_MENU_KONIEC_GRY:
          {
        	  AktualizujMuzyke();

        	  if (menu_wymaga_odswiezenia)
        	  {
        	      uint8_t ukryta_warstwa = (aktywna_warstwa == 0) ? 1 : 0;
        	      BSP_LCD_SelectLayer(ukryta_warstwa);
        	      BSP_LCD_Clear(LCD_COLOR_BLACK);
        	      BSP_LCD_SetBackColor(LCD_COLOR_BLACK);

        	      char buf[30];
        	      BSP_LCD_SetFont(&Font20);
        	      BSP_LCD_SetTextColor(LCD_COLOR_YELLOW);
        	      sprintf(buf, "Wynik: %d : %d", wynik1, wynik2);
        	      BSP_LCD_DisplayStringAt(0, 30, (uint8_t*)buf, CENTER_MODE);

        	      BSP_LCD_SetTextColor(LCD_COLOR_CYAN);
        	      if (wynik1 >= PUNKTACJA_WYGRYWAJACA) BSP_LCD_DisplayStringAt(0, 60, (uint8_t*)"WYGRAL GRACZ 1!", CENTER_MODE);
        	      else                         BSP_LCD_DisplayStringAt(0, 60, (uint8_t*)"WYGRAL GRACZ 2!", CENTER_MODE);

        	      BSP_LCD_SetTextColor(LCD_COLOR_GRAY);
        	      BSP_LCD_DrawHLine(20, 95, 200);

        	      BSP_LCD_SetFont(&Font16);
        	      BSP_LCD_SetTextColor(LCD_COLOR_WHITE);
        	      BSP_LCD_DisplayStringAt(0, 110, (uint8_t*)"WYNIK SERII", CENTER_MODE);

        	      BSP_LCD_SetTextColor(LCD_COLOR_GREEN);
        	      BSP_LCD_DisplayStringAt(10, 135, (uint8_t*)"GRACZ 1", LEFT_MODE);
        	      BSP_LCD_DisplayStringAt(0, 135, (uint8_t*)"GRACZ 2", RIGHT_MODE);

        	      char wygrane_txt[10];
        	      BSP_LCD_SetFont(&Font24);
        	      BSP_LCD_SetTextColor(LCD_COLOR_YELLOW);
        	      sprintf(wygrane_txt, "%d", wygrane_serie1);
        	      BSP_LCD_DisplayStringAt(45, 160, (uint8_t*)wygrane_txt, LEFT_MODE);
        	      sprintf(wygrane_txt, "%d", wygrane_serie2);
        	      BSP_LCD_DisplayStringAt(195, 160, (uint8_t*)wygrane_txt, RIGHT_MODE);

        	      BSP_LCD_SetFont(&Font20);
        	      if (wybor_w_menu == 0) BSP_LCD_SetTextColor(LCD_COLOR_CYAN); else BSP_LCD_SetTextColor(LCD_COLOR_WHITE);
        	      BSP_LCD_DisplayStringAt(0, 210, (uint8_t*)"> Nowa gra", LEFT_MODE);

        	      if (wybor_w_menu == 1) BSP_LCD_SetTextColor(LCD_COLOR_CYAN); else BSP_LCD_SetTextColor(LCD_COLOR_WHITE);
        	      BSP_LCD_DisplayStringAt(0, 250, (uint8_t*)"> Menu glowne", LEFT_MODE);

        	      BSP_LCD_SetFont(&Font16);
        	      BSP_LCD_SetTextColor(LCD_COLOR_GRAY);
        	      BSP_LCD_DisplayStringAt(0, 290, (uint8_t*)"Joystick + USER", CENTER_MODE);

        	      BSP_LCD_SetTransparency(ukryta_warstwa, 255); BSP_LCD_SetTransparency(aktywna_warstwa, 0); aktywna_warstwa = ukryta_warstwa;
        	      menu_wymaga_odswiezenia = 0;
        	  }

        	  static uint32_t ostatni_ruch_joya = 0;
        	  if (HAL_GetTick() - ostatni_ruch_joya > 150)
        	  {
        	      if (joystick1 < 1500 && wybor_w_menu != 1) { wybor_w_menu = 1; menu_wymaga_odswiezenia = 1; ostatni_ruch_joya = HAL_GetTick(); }
        	      if (joystick1 > 2500 && wybor_w_menu != 0) { wybor_w_menu = 0; menu_wymaga_odswiezenia = 1; ostatni_ruch_joya = HAL_GetTick(); }
        	  }

        	  if (uzytkownik_wcisnal)
        	  {
        	      HAL_Delay(50);
        	      while (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == GPIO_PIN_SET);

        	      if (wybor_w_menu == 0) {
        	          ZatrzymajMuzyke();

        	          wynik1 = wynik2 = 0;
        	          gracz1_y = gracz2_y = (320 - WYSOKOSC_PALETKI) / 2;
        	          gracz1_wysokosc = WYSOKOSC_PALETKI; gracz2_wysokosc = WYSOKOSC_PALETKI;
        	          for(int k=0;k<3;k++) { typy_bonusow[k]=0; czas_ostatniego_bonusu[k]=HAL_GetTick(); }
        	          gracz1_tarcza = 0; gracz2_tarcza = 0; gracz1_zdezorientowany = 0; gracz2_zdezorientowany = 0;
                      gracz1_zamrozony = 0; gracz2_zamrozony = 0; gracz1_mod_predkosci = 0; gracz2_mod_predkosci = 0;
                      pilka_widmo_aktywna = 0; ostatnie_odbicie_przez = 0;

        	          ResetujPilke();
        	          koniec_gry = 0;

        	          uint8_t ukryta = (aktywna_warstwa == 0) ? 1 : 0;
        	          BSP_LCD_SelectLayer(ukryta); BSP_LCD_Clear(LCD_COLOR_BLACK);
        	          BSP_LCD_SetTransparency(ukryta, 255); BSP_LCD_SetTransparency(aktywna_warstwa, 0); aktywna_warstwa = ukryta;

        	          stan_gry = STAN_GRA;
        	      }
        	      else {
        	          ZmienUtwor(korobeiniki, sizeof(korobeiniki) / sizeof(Nuta));

        	          wygrane_serie1 = 0; wygrane_serie2 = 0;
        	          menu_wymaga_odswiezenia = 1;

        	          aktywna_warstwa = 0;
        	          BSP_LCD_SelectLayer(LCD_BACKGROUND_LAYER);
        	          BSP_LCD_SetTransparency(LCD_BACKGROUND_LAYER, 255);
        	          BSP_LCD_SetTransparency(LCD_FOREGROUND_LAYER, 0);

        	          stan_gry = STAN_MENU_GLOWNE;
        	      }
        	  }
        	  break;
          }
      }
  }
}




void SystemClock_Config(void) {
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    RCC_OscInitStruct.HSEState = RCC_HSE_ON;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLM = 8;
    RCC_OscInitStruct.PLL.PLLN = 360;
    RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
    RCC_OscInitStruct.PLL.PLLQ = 7;
    HAL_RCC_OscConfig(&RCC_OscInitStruct);
    HAL_PWREx_EnableOverDrive();
    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK|RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;
    HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5);
}
static void MX_ADC1_Init(void) {
  ADC_ChannelConfTypeDef sConfig = {0};
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.ScanConvMode = DISABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = 1;
  hadc1.Init.DMAContinuousRequests = DISABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  HAL_ADC_Init(&hadc1);
  sConfig.Channel = ADC_CHANNEL_11;
  sConfig.Rank = 1;
  sConfig.SamplingTime = ADC_SAMPLETIME_3CYCLES;
  HAL_ADC_ConfigChannel(&hadc1, &sConfig);
}
static void MX_DMA2D_Init(void) {
  hdma2d.Instance = DMA2D;
  hdma2d.Init.Mode = DMA2D_M2M;
  hdma2d.Init.ColorMode = DMA2D_OUTPUT_RGB565;
  hdma2d.Init.OutputOffset = 0;
  hdma2d.LayerCfg[1].InputOffset = 0;
  hdma2d.LayerCfg[1].InputColorMode = DMA2D_INPUT_RGB565;
  hdma2d.LayerCfg[1].AlphaMode = DMA2D_NO_MODIF_ALPHA;
  hdma2d.LayerCfg[1].InputAlpha = 0;
  HAL_DMA2D_Init(&hdma2d);
  HAL_DMA2D_ConfigLayer(&hdma2d, 1);
}
static void MX_I2C3_Init(void) {
  hi2c3.Instance = I2C3;
  hi2c3.Init.ClockSpeed = 100000;
  hi2c3.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c3.Init.OwnAddress1 = 0;
  hi2c3.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c3.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c3.Init.OwnAddress2 = 0;
  hi2c3.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c3.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  HAL_I2C_Init(&hi2c3);
  HAL_I2CEx_ConfigAnalogFilter(&hi2c3, I2C_ANALOGFILTER_ENABLE);
  HAL_I2CEx_ConfigDigitalFilter(&hi2c3, 0);
}
static void MX_LTDC_Init(void) {
  LTDC_LayerCfgTypeDef pLayerCfg = {0};
  LTDC_LayerCfgTypeDef pLayerCfg1 = {0};
  hltdc.Instance = LTDC;
  hltdc.Init.HSPolarity = LTDC_HSPOLARITY_AL;
  hltdc.Init.VSPolarity = LTDC_VSPOLARITY_AL;
  hltdc.Init.DEPolarity = LTDC_DEPOLARITY_AL;
  hltdc.Init.PCPolarity = LTDC_PCPOLARITY_IPC;
  hltdc.Init.HorizontalSync = 7;
  hltdc.Init.VerticalSync = 3;
  hltdc.Init.AccumulatedHBP = 14;
  hltdc.Init.AccumulatedVBP = 5;
  hltdc.Init.AccumulatedActiveW = 254;
  hltdc.Init.AccumulatedActiveH = 325;
  hltdc.Init.TotalWidth = 260;
  hltdc.Init.TotalHeigh = 327;
  hltdc.Init.Backcolor.Blue = 0;
  hltdc.Init.Backcolor.Green = 0;
  hltdc.Init.Backcolor.Red = 0;
  HAL_LTDC_Init(&hltdc);
  pLayerCfg.WindowX0 = 0;
  pLayerCfg.WindowX1 = 0;
  pLayerCfg.WindowY0 = 0;
  pLayerCfg.WindowY1 = 0;
  pLayerCfg.PixelFormat = LTDC_PIXEL_FORMAT_ARGB8888;
  pLayerCfg.Alpha = 0;
  pLayerCfg.Alpha0 = 0;
  pLayerCfg.BlendingFactor1 = LTDC_BLENDING_FACTOR1_CA;
  pLayerCfg.BlendingFactor2 = LTDC_BLENDING_FACTOR2_CA;
  pLayerCfg.FBStartAdress = 0;
  pLayerCfg.ImageWidth = 0;
  pLayerCfg.ImageHeight = 0;
  pLayerCfg.Backcolor.Blue = 0;
  pLayerCfg.Backcolor.Green = 0;
  pLayerCfg.Backcolor.Red = 0;
  HAL_LTDC_ConfigLayer(&hltdc, &pLayerCfg, 0);
  pLayerCfg1.WindowX0 = 0;
  pLayerCfg1.WindowX1 = 0;
  pLayerCfg1.WindowY0 = 0;
  pLayerCfg1.WindowY1 = 0;
  pLayerCfg1.PixelFormat = LTDC_PIXEL_FORMAT_ARGB8888;
  pLayerCfg1.Alpha = 0;
  pLayerCfg1.Alpha0 = 0;
  pLayerCfg1.BlendingFactor1 = LTDC_BLENDING_FACTOR1_CA;
  pLayerCfg1.BlendingFactor2 = LTDC_BLENDING_FACTOR2_CA;
  pLayerCfg1.FBStartAdress = 0;
  pLayerCfg1.ImageWidth = 0;
  pLayerCfg1.ImageHeight = 0;
  pLayerCfg1.Backcolor.Blue = 0;
  pLayerCfg1.Backcolor.Green = 0;
  pLayerCfg1.Backcolor.Red = 0;
  HAL_LTDC_ConfigLayer(&hltdc, &pLayerCfg1, 1);
}
static void MX_SPI5_Init(void) {
  hspi5.Instance = SPI5;
  hspi5.Init.Mode = SPI_MODE_MASTER;
  hspi5.Init.Direction = SPI_DIRECTION_2LINES;
  hspi5.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi5.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi5.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi5.Init.NSS = SPI_NSS_SOFT;
  hspi5.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_2;
  hspi5.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi5.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi5.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi5.Init.CRCPolynomial = 10;
  HAL_SPI_Init(&hspi5);
}
static void MX_TIM3_Init(void) {
  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};
  htim3.Instance = TIM3;
  htim3.Init.Prescaler = 179;
  htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim3.Init.Period = 2252;
  htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  HAL_TIM_Base_Init(&htim3);
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  HAL_TIM_ConfigClockSource(&htim3, &sClockSourceConfig);
  HAL_TIM_PWM_Init(&htim3);
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  HAL_TIMEx_MasterConfigSynchronization(&htim3, &sMasterConfig);
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 1126;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_1);
  HAL_TIM_MspPostInit(&htim3);
}
static void MX_FMC_Init(void) {
  FMC_SDRAM_TimingTypeDef SdramTiming = {0};
  hsdram1.Instance = FMC_SDRAM_DEVICE;
  hsdram1.Init.SDBank = FMC_SDRAM_BANK2;
  hsdram1.Init.ColumnBitsNumber = FMC_SDRAM_COLUMN_BITS_NUM_8;
  hsdram1.Init.RowBitsNumber = FMC_SDRAM_ROW_BITS_NUM_12;
  hsdram1.Init.MemoryDataWidth = FMC_SDRAM_MEM_BUS_WIDTH_16;
  hsdram1.Init.InternalBankNumber = FMC_SDRAM_INTERN_BANKS_NUM_4;
  hsdram1.Init.CASLatency = FMC_SDRAM_CAS_LATENCY_1;
  hsdram1.Init.WriteProtection = FMC_SDRAM_WRITE_PROTECTION_DISABLE;
  hsdram1.Init.SDClockPeriod = FMC_SDRAM_CLOCK_DISABLE;
  hsdram1.Init.ReadBurst = FMC_SDRAM_RBURST_DISABLE;
  hsdram1.Init.ReadPipeDelay = FMC_SDRAM_RPIPE_DELAY_0;
  SdramTiming.LoadToActiveDelay = 16;
  SdramTiming.ExitSelfRefreshDelay = 16;
  SdramTiming.SelfRefreshTime = 16;
  SdramTiming.RowCycleDelay = 16;
  SdramTiming.WriteRecoveryTime = 16;
  SdramTiming.RPDelay = 16;
  SdramTiming.RCDDelay = 16;
  HAL_SDRAM_Init(&hsdram1, &SdramTiming);
}
static void MX_GPIO_Init(void) {
  __HAL_RCC_GPIOF_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOG_CLK_ENABLE();
  __HAL_RCC_GPIOE_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
}
void Error_Handler(void) {
  __disable_irq();
  while (1) {}
}
#ifdef  USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line) {}
#endif
