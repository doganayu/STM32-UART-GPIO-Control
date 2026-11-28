/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : UART'tan gelen komuta göre 2 GPIO pinini kontrol eder
  ******************************************************************************
  * ITU Rover - Gömülü Sistemler Ödevi
  *
  * Kart: NUCLEO-F446RE
  * UART: USART2, 115200 8N1 (PA2 TX, PA3 RX)
  * Çıkışlar: OUT1 = PA5 (LD2), OUT2 = PA6
  *
  * Komut 2 karakterden oluşur, 1. karakter OUT1'i, 2. karakter OUT2'yi kontrol eder.
  * 0 = LOW, 1 = HIGH, 2 = TOGGLE
  * Örnek: "11" iki pin HIGH, "21" OUT1 toggle, OUT2 HIGH
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <string.h>                    // strlen, strcat için
/* USER CODE END Includes */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define CMD_LENGTH      2U             // komut uzunluğu
#define UART_TIMEOUT_MS 100U           // gönderme zaman aşımı
#define RX_SIZE         64U            // alım tamponu boyutu
/* USER CODE END PD */

/* Private variables ---------------------------------------------------------*/
UART_HandleTypeDef huart2;             // USART2 handle

/* USER CODE BEGIN PV */
static uint8_t rx_byte;                       // gelen tek byte
static volatile uint8_t rx_ring[RX_SIZE];     // gelen byte'lar burada birikir
static volatile uint16_t rx_head = 0;         // interrupt buraya yazar
static volatile uint16_t rx_tail = 0;         // ana döngü buradan okur
static volatile uint8_t rx_overflow = 0;      // tampon doldu bayrağı
static uint8_t rx_buffer[CMD_LENGTH];         // komut tamponu
static uint8_t rx_index = 0;                  // tampondaki karakter sayısı
static uint8_t command[CMD_LENGTH];           // işlenecek komut
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
/* USER CODE BEGIN PFP */
static void UART_SendString(const char *text);
static void Apply_PinCommand(GPIO_TypeDef *port, uint16_t pin, uint8_t c);
static const char *Command_ToText(uint8_t c);
static void Process_Command(void);
static void Parse_Byte(uint8_t c);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

// UART'tan string gönderir
static void UART_SendString(const char *text)
{
  HAL_UART_Transmit(&huart2, (const uint8_t *)text, (uint16_t)strlen(text), UART_TIMEOUT_MS); // gönder
}

// Tek pine komutu uygular
static void Apply_PinCommand(GPIO_TypeDef *port, uint16_t pin, uint8_t c)
{
  switch (c)
  {
    case '0':
      HAL_GPIO_WritePin(port, pin, GPIO_PIN_RESET);   // LOW
      break;
    case '1':
      HAL_GPIO_WritePin(port, pin, GPIO_PIN_SET);     // HIGH
      break;
    case '2':
      HAL_GPIO_TogglePin(port, pin);                  // TOGGLE
      break;
    default:
      break;                                          // geçersiz, bir şey yapma
  }
}

// Komut karakterini yazıya çevirir
static const char *Command_ToText(uint8_t c)
{
  if (c == '0') return "LOW";
  if (c == '1') return "HIGH";
  if (c == '2') return "TOGGLE";
  return "?";
}

// Gelen komutu pinlere uygular ve terminale sonucu yazar
static void Process_Command(void)
{
  char reply[96];
  GPIO_PinState s1;
  GPIO_PinState s2;

  Apply_PinCommand(OUT1_GPIO_Port, OUT1_Pin, command[0]); // 1. pin
  Apply_PinCommand(OUT2_GPIO_Port, OUT2_Pin, command[1]); // 2. pin

  s1 = HAL_GPIO_ReadPin(OUT1_GPIO_Port, OUT1_Pin);        // pinlerin son durumunu oku
  s2 = HAL_GPIO_ReadPin(OUT2_GPIO_Port, OUT2_Pin);

  // cevap mesajını oluştur, örn: [21] OUT1(PA5): TOGGLE->1  OUT2(PA6): HIGH->1
  reply[0] = '\0';
  strcat(reply, "\r\n[");
  strncat(reply, (const char *)command, CMD_LENGTH);
  strcat(reply, "] OUT1(PA5): ");
  strcat(reply, Command_ToText(command[0]));
  strcat(reply, (s1 == GPIO_PIN_SET) ? "->1" : "->0");
  strcat(reply, "  OUT2(PA6): ");
  strcat(reply, Command_ToText(command[1]));
  strcat(reply, (s2 == GPIO_PIN_SET) ? "->1" : "->0");
  strcat(reply, "\r\n> ");

  UART_SendString(reply);
}

// Tampondan gelen her byte'ı işler
static void Parse_Byte(uint8_t c)
{
  if ((c >= '0') && (c <= '2'))                       // geçerli karakter
  {
    rx_buffer[rx_index] = c;                          // tampona ekle
    rx_index++;
    if (rx_index >= CMD_LENGTH)                       // 2 karakter tamamlandı
    {
      command[0] = rx_buffer[0];                      // komutu kopyala
      command[1] = rx_buffer[1];
      rx_index = 0;
      Process_Command();                              // pinlere uygula
    }
  }
  else if ((c == '\r') || (c == '\n'))                // enter
  {
    if (rx_index != 0)                                // yarım komut varsa hata
    {
      rx_index = 0;
      UART_SendString("\r\nHATA: Komut 2 karakter olmalidir (ornek: 21).\r\n> ");
    }
  }
  else if (c == ' ')
  {
    // boşlukları atla
  }
  else                                                // geçersiz karakter
  {
    rx_index = 0;
    UART_SendString("\r\nHATA: Sadece 0, 1 ve 2 karakterleri gecerlidir.\r\n> ");
  }
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  /* USER CODE BEGIN 1 */
  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  HAL_Init();                          // HAL ve SysTick başlat

  /* USER CODE BEGIN Init */
  /* USER CODE END Init */

  SystemClock_Config();                // saat ayarı, 84 MHz

  /* USER CODE BEGIN SysInit */
  /* USER CODE END SysInit */

  MX_GPIO_Init();                      // PA5, PA6 çıkış
  MX_USART2_UART_Init();               // USART2 115200

  /* USER CODE BEGIN 2 */
  UART_SendString("\r\nITU Rover - UART ile GPIO Kontrolu (NUCLEO-F446RE)\r\n");
  UART_SendString("Komut: 2 karakter, 0=LOW 1=HIGH 2=TOGGLE\r\n");
  UART_SendString("1. karakter OUT1(PA5/LD2), 2. karakter OUT2(PA6/D12)\r\n");
  UART_SendString("Ornek: 11, 10, 01, 00, 21, 22\r\n> ");

  if (HAL_UART_Receive_IT(&huart2, &rx_byte, 1) != HAL_OK) // interrupt ile okumayı başlat
  {
    Error_Handler();
  }
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    while (rx_tail != rx_head)         // okunmamış byte varsa
    {
      uint8_t c = rx_ring[rx_tail];    // sıradaki byte
      rx_tail = (rx_tail + 1U) % RX_SIZE;
      Parse_Byte(c);
    }

    if (rx_overflow)                   // tampon dolduysa
    {
      rx_overflow = 0;
      rx_index = 0;
      UART_SendString("\r\nHATA: Tampon doldu, komutlar kayboldu.\r\n> ");
    }
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  __HAL_RCC_PWR_CLK_ENABLE();                                        // PWR saatini aç
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);     // voltaj ölçeği 3

  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;         // HSI 16 MHz
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;                       // PLL aç
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;               // PLL girişi HSI
  RCC_OscInitStruct.PLL.PLLM = 16;                                   // 16 / 16 = 1 MHz
  RCC_OscInitStruct.PLL.PLLN = 336;                                  // 1 * 336 = 336 MHz
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV4;                        // 336 / 4 = 84 MHz
  RCC_OscInitStruct.PLL.PLLQ = 2;
  RCC_OscInitStruct.PLL.PLLR = 2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
                              | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;          // sistem saati PLL'den
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;                 // AHB 84 MHz
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;                  // APB1 42 MHz
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;                  // APB2 84 MHz

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK) // 84 MHz için 2 wait state
  {
    Error_Handler();
  }
}

/**
  * @brief USART2 Initialization Function
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;    // 8 bit
  huart2.Init.StopBits = UART_STOPBITS_1;         // 1 stop bit
  huart2.Init.Parity = UART_PARITY_NONE;          // parity yok
  huart2.Init.Mode = UART_MODE_TX_RX;             // gönderme ve alma
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief GPIO Initialization Function
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  __HAL_RCC_GPIOA_CLK_ENABLE();                   // GPIOA saatini aç

  HAL_GPIO_WritePin(GPIOA, OUT1_Pin | OUT2_Pin, GPIO_PIN_RESET); // başlangıçta LOW

  GPIO_InitStruct.Pin = OUT1_Pin | OUT2_Pin;      // PA5 ve PA6
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;     // push-pull çıkış
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}

/* USER CODE BEGIN 4 */

// UART'tan 1 byte gelince çağrılır, byte'ı sadece tampona atar
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART2)
  {
    uint16_t next = (rx_head + 1U) % RX_SIZE;
    if (next != rx_tail)                              // tampon dolu değilse
    {
      rx_ring[rx_head] = rx_byte;                     // byte'ı kaydet
      rx_head = next;
    }
    else
    {
      rx_overflow = 1;                                // yer yok, byte kayboldu
    }

    HAL_UART_Receive_IT(&huart2, &rx_byte, 1);        // sonraki byte için tekrar başlat
  }
}

// UART hatasında okumayı yeniden başlatır
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART2)
  {
    HAL_UART_Receive_IT(&huart2, &rx_byte, 1);
  }
}

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  __disable_irq();                                      // kesmeleri kapat
  while (1)
  {
    HAL_GPIO_TogglePin(OUT1_GPIO_Port, OUT1_Pin);       // hata olunca LED yanıp söner
    for (volatile uint32_t i = 0; i < 400000U; i++);    // bekleme
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  (void)file;
  (void)line;
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
