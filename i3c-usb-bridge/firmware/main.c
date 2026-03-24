/**
 * I3C USB Bridge Firmware - Main Entry
 * Target: STM32H5 (ARM Cortex-M7)
 * USB: TinyUSB Bulk Transfer
 * I3C: MIPI I3C Communication
 * 
 * Author: Caro
 * Date: 2026-03-21
 */

#include "main.h"
#include "usb_device.h"
#include "i3c.h"
#include "protocol.h"

/* Private variables */
volatile uint32_t system_tick = 0;
uint8_t usb_rx_buffer[512];
uint8_t usb_tx_buffer[512];

/* Function prototypes */
void SystemClock_Config(void);
void Error_Handler(void);

/**
 * Main entry point
 */
int main(void) {
    // Reset of all peripherals, Initialize the Flash interface and the Systick
    HAL_Init();
    
    // Configure the system clock
    SystemClock_Config();
    
    // Initialize all configured peripherals
    MX_GPIO_Init();
    MX_I3C1_Init();
    MX_USB_Device_Init();
    
    // Initialize protocol handler
    protocol_init();
    
    printf("I3C USB Bridge Firmware v1.0\r\n");
    printf("Build: %s %s\r\n", __DATE__, __TIME__);
    
    // Main loop
    while (1) {
        // Process USB commands
        protocol_process();
        
        // Process I3C data
        i3c_process();
    }
}

/**
 * System Clock Configuration
 */
void SystemClock_Config(void) {
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
    
    // Supply configuration update enable
    HAL_PWREx_ConfigSupply(PWR_LDO_SUPPLY);
    
    // Configure voltage scaling
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);
    
    while (!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {}
    
    // Initialize HSI oscillator
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI|RCC_OSCILLATORTYPE_HSE;
    RCC_OscInitStruct.HSEState = RCC_HSE_BYPASS;
    RCC_OscInitStruct.HSIState = RCC_HSI_DIV1;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
    
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) {
        Error_Handler();
    }
    
    // Initialize CPU, AHB and APB buses clocks
    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                                  |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2
                                  |RCC_CLOCKTYPE_D3PCLK1|RCC_CLOCKTYPE_D1PCLK1;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSE;
    RCC_ClkInitStruct.SYSCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_HCLK_DIV2;
    RCC_ClkInitStruct.APB3CLKDivider = RCC_APB3_DIV2;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_APB1_DIV2;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_APB2_DIV2;
    RCC_ClkInitStruct.APB4CLKDivider = RCC_APB4_DIV2;
    
    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK) {
        Error_Handler();
    }
}

/**
 * Error handler
 */
void Error_Handler(void) {
    __disable_irq();
    while (1) {
        // Blink LED to indicate error
        HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_0);
        HAL_Delay(100);
    }
}

#ifdef USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line) {
    (void)file;
    (void)line;
}
#endif
