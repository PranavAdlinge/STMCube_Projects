/**
  ******************************************************************************
  * @file    nrf24.c
  * @brief   nRF24L01(+) driver with software SPI. See nrf24.h.
  *
  *  Pins:      NRF_CE / NRF_CSN / NRF_SCK / NRF_MOSI / NRF_MISO from
  *             board_config.h (plain GPIO, not in the .ioc).
  *  Settings:  radio_config.h (shared by both boards).
  ******************************************************************************
  */
#include "nrf24.h"
#include "main.h"
#include "board_config.h"
#include "radio_config.h"
#include <stdio.h>

/* ---- commands ----------------------------------------------------------- */
#define CMD_R_REGISTER     0x00u
#define CMD_W_REGISTER     0x20u
#define CMD_R_RX_PAYLOAD   0x61u
#define CMD_W_TX_PAYLOAD   0xA0u
#define CMD_FLUSH_TX       0xE1u
#define CMD_FLUSH_RX       0xE2u
#define CMD_NOP            0xFFu

/* ---- register bits ------------------------------------------------------ */
#define CONFIG_PRIM_RX     0x01u
#define CONFIG_PWR_UP      0x02u
#define CONFIG_CRCO        0x04u   /* 2-byte CRC */
#define CONFIG_EN_CRC      0x08u
#define STATUS_MAX_RT      0x10u
#define STATUS_TX_DS       0x20u
#define STATUS_RX_DR       0x40u
#define STATUS_ALL_IRQ     (STATUS_MAX_RT | STATUS_TX_DS | STATUS_RX_DR)
#define FIFO_RX_EMPTY      0x01u
#define FIFO_TX_FULL       0x20u
#define RF_DR_LOW          0x20u
#define RF_DR_HIGH         0x08u

/* ---- settings from radio_config.h, as register values ------------------- */
#if   (RADIO_DATA_RATE_KBPS == 250)
#define RF_SETUP_DR        RF_DR_LOW
#elif (RADIO_DATA_RATE_KBPS == 2000)
#define RF_SETUP_DR        RF_DR_HIGH
#else
#define RF_SETUP_DR        0x00u
#endif

#if   (RADIO_PA_LEVEL_DBM == 0)
#define RF_SETUP_PWR       0x06u
#elif (RADIO_PA_LEVEL_DBM == -6)
#define RF_SETUP_PWR       0x04u
#elif (RADIO_PA_LEVEL_DBM == -12)
#define RF_SETUP_PWR       0x02u
#else
#define RF_SETUP_PWR       0x00u
#endif

#define RF_SETUP_VALUE     ((uint8_t)(RF_SETUP_DR | RF_SETUP_PWR))
#define SETUP_RETR_VALUE   ((uint8_t)((((RADIO_RETRY_DELAY_US / 250) - 1) << 4) | RADIO_RETRY_COUNT))
#define CONFIG_BASE        ((uint8_t)(CONFIG_EN_CRC | CONFIG_CRCO))

#define TX_WAIT_TIMEOUT_MS 25u

static const uint8_t s_address[5] = RADIO_ADDRESS;
static uint32_t s_half_period_cycles = 20u;

/* ======================================================================== */
/*  Pin and timing helpers                                                   */
/* ======================================================================== */
static inline void pin_high(GPIO_TypeDef *port, uint16_t pin) { port->BSRR = pin; }
static inline void pin_low(GPIO_TypeDef *port, uint16_t pin)  { port->BSRR = (uint32_t)pin << 16; }

static void dwt_init(void)
{
  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
  DWT->CYCCNT = 0u;
  DWT->CTRL  |= DWT_CTRL_CYCCNTENA_Msk;
}

static inline void delay_cycles(uint32_t cycles)
{
  uint32_t start = DWT->CYCCNT;
  while ((DWT->CYCCNT - start) < cycles)
  {
  }
}

void NRF24_DelayUs(uint32_t us)
{
  delay_cycles(us * (SystemCoreClock / 1000000u));
}

static inline void ce_high(void)  { pin_high(NRF_CE_GPIO_PORT, NRF_CE_GPIO_PIN); }
static inline void ce_low(void)   { pin_low(NRF_CE_GPIO_PORT, NRF_CE_GPIO_PIN); }
static inline void csn_high(void) { pin_high(NRF_CSN_GPIO_PORT, NRF_CSN_GPIO_PIN); }
static inline void csn_low(void)
{
  pin_low(NRF_CSN_GPIO_PORT, NRF_CSN_GPIO_PIN);
  delay_cycles(s_half_period_cycles);
}

/* One byte, SPI mode 0 (clock idles low, data sampled on the rising edge),
   most significant bit first. */
static uint8_t spi_transfer(uint8_t out)
{
  uint8_t in = 0u;

  for (int bit = 7; bit >= 0; bit--)
  {
    if ((out & (1u << bit)) != 0u)
    {
      pin_high(NRF_MOSI_GPIO_PORT, NRF_MOSI_GPIO_PIN);
    }
    else
    {
      pin_low(NRF_MOSI_GPIO_PORT, NRF_MOSI_GPIO_PIN);
    }
    delay_cycles(s_half_period_cycles);

    pin_high(NRF_SCK_GPIO_PORT, NRF_SCK_GPIO_PIN);
    delay_cycles(s_half_period_cycles);

    in = (uint8_t)(in << 1);
    if ((NRF_MISO_GPIO_PORT->IDR & NRF_MISO_GPIO_PIN) != 0u)
    {
      in |= 1u;
    }
    pin_low(NRF_SCK_GPIO_PORT, NRF_SCK_GPIO_PIN);
  }
  return in;
}

static void gpio_init(void)
{
  GPIO_InitTypeDef init = {0};

  NRF_CE_GPIO_CLK_ENABLE();
  NRF_CSN_GPIO_CLK_ENABLE();
  NRF_SCK_GPIO_CLK_ENABLE();
  NRF_MOSI_GPIO_CLK_ENABLE();
  NRF_MISO_GPIO_CLK_ENABLE();

  /* idle levels before the pins become outputs */
  ce_low();
  csn_high();
  pin_low(NRF_SCK_GPIO_PORT, NRF_SCK_GPIO_PIN);
  pin_low(NRF_MOSI_GPIO_PORT, NRF_MOSI_GPIO_PIN);

  init.Mode  = GPIO_MODE_OUTPUT_PP;
  init.Pull  = GPIO_NOPULL;
  init.Speed = GPIO_SPEED_FREQ_MEDIUM;

  init.Pin = NRF_CE_GPIO_PIN;   HAL_GPIO_Init(NRF_CE_GPIO_PORT, &init);
  init.Pin = NRF_CSN_GPIO_PIN;  HAL_GPIO_Init(NRF_CSN_GPIO_PORT, &init);
  init.Pin = NRF_SCK_GPIO_PIN;  HAL_GPIO_Init(NRF_SCK_GPIO_PORT, &init);
  init.Pin = NRF_MOSI_GPIO_PIN; HAL_GPIO_Init(NRF_MOSI_GPIO_PORT, &init);

  /* MISO: input with pull-up, so a missing wire reads 0xFF (easy to spot) */
  init.Mode = GPIO_MODE_INPUT;
  init.Pull = GPIO_PULLUP;
  init.Pin  = NRF_MISO_GPIO_PIN;
  HAL_GPIO_Init(NRF_MISO_GPIO_PORT, &init);
}

/* ======================================================================== */
/*  Register access                                                          */
/* ======================================================================== */
uint8_t NRF24_ReadReg(uint8_t reg)
{
  csn_low();
  (void)spi_transfer((uint8_t)(CMD_R_REGISTER | (reg & 0x1Fu)));
  uint8_t value = spi_transfer(CMD_NOP);
  csn_high();
  return value;
}

void NRF24_WriteReg(uint8_t reg, uint8_t value)
{
  csn_low();
  (void)spi_transfer((uint8_t)(CMD_W_REGISTER | (reg & 0x1Fu)));
  (void)spi_transfer(value);
  csn_high();
}

static void read_multi(uint8_t reg, uint8_t *buf, uint8_t len)
{
  csn_low();
  (void)spi_transfer((uint8_t)(CMD_R_REGISTER | (reg & 0x1Fu)));
  for (uint8_t i = 0; i < len; i++)
  {
    buf[i] = spi_transfer(CMD_NOP);
  }
  csn_high();
}

static void write_multi(uint8_t reg, const uint8_t *buf, uint8_t len)
{
  csn_low();
  (void)spi_transfer((uint8_t)(CMD_W_REGISTER | (reg & 0x1Fu)));
  for (uint8_t i = 0; i < len; i++)
  {
    (void)spi_transfer(buf[i]);
  }
  csn_high();
}

static void command(uint8_t cmd)
{
  csn_low();
  (void)spi_transfer(cmd);
  csn_high();
}

uint8_t NRF24_GetStatus(void)
{
  csn_low();
  uint8_t status = spi_transfer(CMD_NOP);
  csn_high();
  return status;
}

/* ======================================================================== */
/*  Public functions                                                         */
/* ======================================================================== */
bool NRF24_IsConnected(void)
{
  static const uint8_t test[5] = { 0xA5u, 0x5Au, 0xC3u, 0x3Cu, 0x96u };
  uint8_t saved[5];
  uint8_t back[5];

  read_multi(NRF24_REG_TX_ADDR, saved, 5u);
  write_multi(NRF24_REG_TX_ADDR, test, 5u);
  read_multi(NRF24_REG_TX_ADDR, back, 5u);
  write_multi(NRF24_REG_TX_ADDR, saved, 5u);

  for (uint8_t i = 0; i < 5u; i++)
  {
    if (back[i] != test[i])
    {
      return false;
    }
  }
  return true;
}

bool NRF24_Init(void)
{
  dwt_init();

  /* SPI clock half period in CPU cycles (at least 1) */
  s_half_period_cycles = ((SystemCoreClock / 1000000u) * NRF_SPI_HALF_PERIOD_NS) / 1000u;
  if (s_half_period_cycles == 0u)
  {
    s_half_period_cycles = 1u;
  }

  gpio_init();
  HAL_Delay(100);   /* nRF24 power-on reset time */

  if (!NRF24_IsConnected())
  {
    uint8_t status = NRF24_GetStatus();
    printf("[nRF24] NOT DETECTED (STATUS reads 0x%02X). Pins: CE=%s CSN=%s SCK=%s MOSI=%s MISO=%s\n",
           status, BOARD_PIN_NAME(NRF_CE), BOARD_PIN_NAME(NRF_CSN), BOARD_PIN_NAME(NRF_SCK),
           BOARD_PIN_NAME(NRF_MOSI), BOARD_PIN_NAME(NRF_MISO));
    if (status == 0xFFu)
    {
      printf("[nRF24]   MISO is always high: check the MISO (MI) wire, VCC and GND.\n");
    }
    else if (status == 0x00u)
    {
      printf("[nRF24]   MISO is always low: check MISO, CSN and that the module has power.\n");
    }
    else
    {
      printf("[nRF24]   Data is garbled: check SCK / MOSI / CSN wires, keep them short.\n");
    }
    return false;
  }

  ce_low();
  NRF24_WriteReg(NRF24_REG_CONFIG, CONFIG_BASE);              /* CRC 2 bytes, powered down */
  NRF24_WriteReg(NRF24_REG_SETUP_AW, 0x03u);                  /* 5-byte addresses          */
  NRF24_WriteReg(NRF24_REG_SETUP_RETR, SETUP_RETR_VALUE);
  NRF24_WriteReg(NRF24_REG_RF_CH, (uint8_t)RADIO_CHANNEL);
  NRF24_WriteReg(NRF24_REG_RF_SETUP, RF_SETUP_VALUE);
  NRF24_WriteReg(NRF24_REG_EN_AA, 0x01u);                     /* auto-ack on pipe 0        */
  NRF24_WriteReg(NRF24_REG_EN_RXADDR, 0x01u);                 /* only pipe 0 enabled       */
  NRF24_WriteReg(NRF24_REG_DYNPD, 0x00u);                     /* fixed payload length      */
  NRF24_WriteReg(NRF24_REG_FEATURE, 0x00u);
  NRF24_WriteReg(NRF24_REG_RX_PW_P0, (uint8_t)RADIO_PAYLOAD_SIZE);
  write_multi(NRF24_REG_TX_ADDR, s_address, 5u);
  write_multi(NRF24_REG_RX_ADDR_P0, s_address, 5u);           /* TX: needed to get the ACK */
  command(CMD_FLUSH_TX);
  command(CMD_FLUSH_RX);
  NRF24_WriteReg(NRF24_REG_STATUS, STATUS_ALL_IRQ);

  NRF24_WriteReg(NRF24_REG_CONFIG, (uint8_t)(CONFIG_BASE | CONFIG_PWR_UP));
  HAL_Delay(5);     /* power-up -> standby: 1.5 ms (more with some clones) */

  /* Read back the settings. A plain nRF24L01 (without "+") and some clones
     do not support 250 kbit/s and keep RF_DR_LOW at 0. */
  uint8_t rf_setup = NRF24_ReadReg(NRF24_REG_RF_SETUP);
  uint8_t rf_ch    = NRF24_ReadReg(NRF24_REG_RF_CH);
  if ((rf_ch != (uint8_t)RADIO_CHANNEL) || ((rf_setup & 0x2Eu) != (RF_SETUP_VALUE & 0x2Eu)))
  {
    printf("[nRF24] Settings did not stick (RF_CH=%u, RF_SETUP=0x%02X, wanted %u / 0x%02X).\n",
           rf_ch, rf_setup, (unsigned)RADIO_CHANNEL, RF_SETUP_VALUE);
    printf("[nRF24]   If only the data rate differs, the module is not an nRF24L01+:\n");
    printf("[nRF24]   set RADIO_DATA_RATE_KBPS to 1000 in Common/Inc/radio_config.h.\n");
    return false;
  }
  return true;
}

void NRF24_StartTxMode(void)
{
  ce_low();
  NRF24_WriteReg(NRF24_REG_CONFIG, (uint8_t)(CONFIG_BASE | CONFIG_PWR_UP));
  NRF24_WriteReg(NRF24_REG_STATUS, STATUS_ALL_IRQ);
  command(CMD_FLUSH_TX);
  NRF24_DelayUs(150u);
}

void NRF24_StartRxMode(void)
{
  ce_low();
  NRF24_WriteReg(NRF24_REG_CONFIG, (uint8_t)(CONFIG_BASE | CONFIG_PWR_UP | CONFIG_PRIM_RX));
  NRF24_WriteReg(NRF24_REG_STATUS, STATUS_ALL_IRQ);
  command(CMD_FLUSH_RX);
  ce_high();
  NRF24_DelayUs(150u);   /* standby -> RX settling (130 us) */
}

NRF24_TxResult NRF24_Send(const uint8_t *data, uint8_t *retries)
{
  if (retries != NULL)
  {
    *retries = 0u;
  }

  ce_low();
  NRF24_WriteReg(NRF24_REG_STATUS, STATUS_ALL_IRQ);
  if ((NRF24_ReadReg(NRF24_REG_FIFO_STATUS) & FIFO_TX_FULL) != 0u)
  {
    command(CMD_FLUSH_TX);
  }

  csn_low();
  (void)spi_transfer(CMD_W_TX_PAYLOAD);
  for (uint8_t i = 0; i < (uint8_t)RADIO_PAYLOAD_SIZE; i++)
  {
    (void)spi_transfer(data[i]);
  }
  csn_high();

  /* CE pulse of at least 10 us starts the transmission */
  ce_high();
  NRF24_DelayUs(15u);
  ce_low();

  uint32_t start = HAL_GetTick();
  uint8_t status;
  for (;;)
  {
    status = NRF24_GetStatus();
    if ((status & 0x80u) != 0u)          /* bit 7 is always 0 on a real chip */
    {
      return NRF24_TX_TIMEOUT;
    }
    if ((status & (STATUS_TX_DS | STATUS_MAX_RT)) != 0u)
    {
      break;
    }
    if ((HAL_GetTick() - start) > TX_WAIT_TIMEOUT_MS)
    {
      command(CMD_FLUSH_TX);
      return NRF24_TX_TIMEOUT;
    }
  }

  if (retries != NULL)
  {
    *retries = (uint8_t)(NRF24_ReadReg(NRF24_REG_OBSERVE_TX) & 0x0Fu);
  }
  NRF24_WriteReg(NRF24_REG_STATUS, (uint8_t)(STATUS_TX_DS | STATUS_MAX_RT));

  if ((status & STATUS_MAX_RT) != 0u)
  {
    command(CMD_FLUSH_TX);
    return NRF24_TX_NO_ACK;
  }
  return NRF24_TX_OK;
}

bool NRF24_Available(void)
{
  uint8_t fifo = NRF24_ReadReg(NRF24_REG_FIFO_STATUS);
  if (fifo == 0xFFu)          /* module missing */
  {
    return false;
  }
  return (fifo & FIFO_RX_EMPTY) == 0u;
}

void NRF24_Read(uint8_t *data)
{
  csn_low();
  (void)spi_transfer(CMD_R_RX_PAYLOAD);
  for (uint8_t i = 0; i < (uint8_t)RADIO_PAYLOAD_SIZE; i++)
  {
    data[i] = spi_transfer(CMD_NOP);
  }
  csn_high();
  NRF24_WriteReg(NRF24_REG_STATUS, STATUS_RX_DR);
}

bool NRF24_StrongSignal(void)
{
  return (NRF24_ReadReg(NRF24_REG_RPD) & 0x01u) != 0u;
}

void NRF24_PrintDetails(void)
{
  uint8_t config   = NRF24_ReadReg(NRF24_REG_CONFIG);
  uint8_t rf_setup = NRF24_ReadReg(NRF24_REG_RF_SETUP);
  uint8_t retr     = NRF24_ReadReg(NRF24_REG_SETUP_RETR);
  uint8_t tx_addr[5];
  uint8_t rx_addr[5];
  read_multi(NRF24_REG_TX_ADDR, tx_addr, 5u);
  read_multi(NRF24_REG_RX_ADDR_P0, rx_addr, 5u);

  const char *rate = ((rf_setup & RF_DR_LOW) != 0u) ? "250 kbps" :
                     ((rf_setup & RF_DR_HIGH) != 0u) ? "2 Mbps" : "1 Mbps";
  static const char *const pwr[4] = { "-18 dBm", "-12 dBm", "-6 dBm", "0 dBm" };

  printf("---- nRF24L01 registers ----------------------------------\n");
  printf(" CONFIG      0x%02X  (%s, %s, CRC %s)\n", config,
         (config & CONFIG_PWR_UP) ? "powered up" : "POWERED DOWN",
         (config & CONFIG_PRIM_RX) ? "RX mode" : "TX mode",
         (config & CONFIG_EN_CRC) ? ((config & CONFIG_CRCO) ? "2 bytes" : "1 byte") : "off");
  printf(" RF_CH       %u     (%u MHz)\n", NRF24_ReadReg(NRF24_REG_RF_CH),
         2400u + NRF24_ReadReg(NRF24_REG_RF_CH));
  printf(" RF_SETUP    0x%02X  (%s, %s)\n", rf_setup, rate, pwr[(rf_setup >> 1) & 0x03u]);
  printf(" SETUP_RETR  0x%02X  (delay %u us, %u retries)\n", retr,
         (unsigned)(((retr >> 4) + 1u) * 250u), (unsigned)(retr & 0x0Fu));
  printf(" EN_AA 0x%02X  EN_RXADDR 0x%02X  SETUP_AW 0x%02X  RX_PW_P0 %u\n",
         NRF24_ReadReg(NRF24_REG_EN_AA), NRF24_ReadReg(NRF24_REG_EN_RXADDR),
         NRF24_ReadReg(NRF24_REG_SETUP_AW), NRF24_ReadReg(NRF24_REG_RX_PW_P0));
  printf(" TX_ADDR     %02X %02X %02X %02X %02X   RX_ADDR_P0 %02X %02X %02X %02X %02X\n",
         tx_addr[0], tx_addr[1], tx_addr[2], tx_addr[3], tx_addr[4],
         rx_addr[0], rx_addr[1], rx_addr[2], rx_addr[3], rx_addr[4]);
  printf("             (expected %02X %02X %02X %02X %02X on both boards)\n",
         s_address[0], s_address[1], s_address[2], s_address[3], s_address[4]);
  printf(" STATUS      0x%02X  FIFO_STATUS 0x%02X\n",
         NRF24_GetStatus(), NRF24_ReadReg(NRF24_REG_FIFO_STATUS));
  printf("----------------------------------------------------------\n");
}
