/**
  ******************************************************************************
  * @file    console.c
  * @brief   printf() over the UART named CONSOLE_UART_HANDLE in board_config.h,
  *          plus non-blocking key input. See console.h.
  ******************************************************************************
  */
#include "console.h"
#include "main.h"
#include "board_config.h"

extern UART_HandleTypeDef CONSOLE_UART_HANDLE;

void Console_Init(void)
{
  /* No stdio buffering: every printf() goes out immediately. */
  setvbuf(stdout, NULL, _IONBF, 0);
}

static void uart_send(const uint8_t *data, uint16_t len)
{
  if (len > 0u)
  {
    /* ~87 us per byte at 115200 baud; generous timeout */
    (void)HAL_UART_Transmit(&CONSOLE_UART_HANDLE, (uint8_t *)data, len, 10u + len);
  }
}

/* Replaces the weak _write() in syscalls.c: printf() ends up here.
   '\n' is sent as "\r\n" so every terminal starts a new line correctly. */
int _write(int file, char *ptr, int len)
{
  (void)file;
  int start = 0;
  for (int i = 0; i < len; i++)
  {
    if (ptr[i] == '\n')
    {
      uart_send((const uint8_t *)&ptr[start], (uint16_t)(i - start));
      uart_send((const uint8_t *)"\r\n", 2u);
      start = i + 1;
    }
  }
  uart_send((const uint8_t *)&ptr[start], (uint16_t)(len - start));
  return len;
}

int Console_GetChar(void)
{
  USART_TypeDef *u = CONSOLE_UART_HANDLE.Instance;
  uint32_t sr = u->SR;

  if ((sr & USART_SR_RXNE) != 0u)
  {
    return (int)(u->DR & 0xFFu);
  }
  if ((sr & (USART_SR_ORE | USART_SR_FE | USART_SR_NE | USART_SR_PE)) != 0u)
  {
    (void)u->DR;   /* reading SR then DR clears the error flags */
  }
  return -1;
}

static const char *reset_cause(void)
{
  uint32_t csr = RCC->CSR;
  const char *cause = "unknown";

  if      (csr & RCC_CSR_LPWRRSTF) cause = "low-power";
  else if (csr & RCC_CSR_WWDGRSTF) cause = "window watchdog";
  else if (csr & RCC_CSR_IWDGRSTF) cause = "independent watchdog";
  else if (csr & RCC_CSR_SFTRSTF)  cause = "software (debugger / NVIC_SystemReset)";
  else if (csr & RCC_CSR_PORRSTF)  cause = "power-on";
  else if (csr & RCC_CSR_BORRSTF)  cause = "brown-out";
  else if (csr & RCC_CSR_PINRSTF)  cause = "NRST pin (reset button)";

  RCC->CSR |= RCC_CSR_RMVF;  /* clear, so the next reset is reported correctly */
  return cause;
}

void Console_PrintBanner(const char *role, int task_number, const char *task_name)
{
  uint32_t uid0 = HAL_GetUIDw0();
  uint32_t uid1 = HAL_GetUIDw1();
  uint32_t uid2 = HAL_GetUIDw2();
  uint32_t hal  = HAL_GetHalVersion();

  printf("\n\n");
  printf("==============================================================\n");
  printf(" Trolley %s  -  Task %d: %s\n", role, task_number, task_name);
  printf("==============================================================\n");
  printf(" Board      : %s\n", BOARD_NAME);
  printf(" Core clock : %lu Hz (expected 84000000)\n", (unsigned long)SystemCoreClock);
  printf(" Chip ID    : %08lX-%08lX-%08lX  (dev 0x%03lX rev 0x%04lX)\n",
         (unsigned long)uid2, (unsigned long)uid1, (unsigned long)uid0,
         (unsigned long)HAL_GetDEVID(), (unsigned long)HAL_GetREVID());
  printf(" HAL        : %lu.%lu.%lu\n", (unsigned long)(hal >> 24),
         (unsigned long)((hal >> 16) & 0xFFu), (unsigned long)((hal >> 8) & 0xFFu));
  printf(" Reset by   : %s\n", reset_cause());
  printf(" Built      : %s %s\n", __DATE__, __TIME__);
  printf("==============================================================\n");
}
