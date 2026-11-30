/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "i2c.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

#include "keypad.h"
#include <string.h>
#include "ssd1306.h"
#include "fonts.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

typedef enum
{

	STATE_LOCKED, STATE_UNLOCKED

} DoorState;

typedef struct
{
    GPIO_PinState stable;
    GPIO_PinState lastRaw;
    uint32_t changedAt;
} SensorInput;


/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

#define REED_DEBOUNCE_MS    50U
#define PIR_DEBOUNCE_MS     100U
#define PIR_WARMUP_MS       30000U

#define MOTION_LED_TIMEOUT_MS 10000U

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
volatile char lastKey = '\0';

static const char correctPin[] = "2468";
static const char masterPin[] = "9999";

uint8_t wrongAttempts = 0;
uint8_t alarmActive = 0;

uint32_t alarmBlinkTime = 0;

#define ALARM_BLINK_MS 300U

uint32_t ledStartTime = 0;
uint8_t ledTimerActive = 0;
// Authentication result :
// 0 = Not submitted
// 1 = Correct PIN
// 2 = Incorrect PIN
// 3  = Incomplete PIN

volatile uint8_t authResult = 0;

// Store four PIN digits plus null
char enteredPin[5] = {0};

// Track how many digits
uint8_t pinIndex = 0;

DoorState currentState = STATE_LOCKED;

uint32_t unlockStartedAT = 0;
#define UNLOCK_TIMEOUT_MS 5000U

uint8_t doorOpenedSinceUnlock = 0;

uint8_t oledReady = 0;

static SensorInput reedSensor;
static SensorInput pirSensor;

static uint32_t sensorStartedAt = 0;

uint32_t lastMotionAt = 0;
uint8_t motionLedActive = 0;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

void Servo_SetPulse(uint16_t pulse);
void Servo_Lock(void);
void Servo_Unlock(void);


/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */


void RGB_Off(void)
{
    HAL_GPIO_WritePin(GPIOB,
        GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_3,
        GPIO_PIN_RESET);
}

void RGB_Green(void)
{
    RGB_Off();
    HAL_GPIO_WritePin(GPIOB,
        GPIO_PIN_1, GPIO_PIN_SET);
}

void RGB_Red(void)
{
    RGB_Off();
    HAL_GPIO_WritePin(GPIOB,
        GPIO_PIN_0, GPIO_PIN_SET);
}

void RGB_White(void)
{
    HAL_GPIO_WritePin(GPIOB,
        GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_3,
        GPIO_PIN_SET);
}



void Sensors_Init(void)
{
    sensorStartedAt = HAL_GetTick();

    reedSensor.stable =
        HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_9);

    reedSensor.lastRaw = reedSensor.stable;
    reedSensor.changedAt = sensorStartedAt;

    pirSensor.stable =
        HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_10);

    pirSensor.lastRaw = pirSensor.stable;
    pirSensor.changedAt = sensorStartedAt;
}

void Sensor_Update(SensorInput *sensor,
                   GPIO_PinState raw,
                   uint32_t debounceMs)
{
    uint32_t now = HAL_GetTick();

    if (raw != sensor->lastRaw)
    {
        sensor->lastRaw = raw;
        sensor->changedAt = now;
    }

    if (raw != sensor->stable &&
        (now - sensor->changedAt) >= debounceMs)
    {
        sensor->stable = raw;
    }
}

void Sensors_Update(void)
{
    Sensor_Update(
        &reedSensor,
        HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_9),
        REED_DEBOUNCE_MS
    );

    Sensor_Update(
        &pirSensor,
        HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_10),
        PIR_DEBOUNCE_MS
    );
}

uint8_t DoorSensor_IsOpen(void)
{
    return reedSensor.stable == GPIO_PIN_SET;
}

uint8_t PIR_MotionDetected(void)
{
    if ((HAL_GetTick() - sensorStartedAt)
        < PIR_WARMUP_MS)
    {
        return 0;
    }

    return pirSensor.stable == GPIO_PIN_SET;
}


void OLED_ShowMessage(char *line1, char *line2)
{
    if (!oledReady)
        return;

    SSD1306_Clear();

    SSD1306_GotoXY(0, 0);
    SSD1306_Puts(line1, Font_7x10, White);

    if (line2 != NULL)
    {
        SSD1306_GotoXY(0, 20);
        SSD1306_Puts(line2, Font_7x10, White);
    }

    SSD1306_UpdateScreen();
}



void OLED_ShowPinEntry(void)
{
    char displayPin[5];
    strcpy(displayPin, enteredPin);

    if (alarmActive)
    {
        OLED_ShowMessage("MASTER PIN:", displayPin);
    }
    else
    {
        OLED_ShowMessage("ENTER PIN:", displayPin);
    }
}




void OLED_ShowDoorStatus(void)
{
    if (alarmActive)
    {
        OLED_ShowMessage("ALARM ACTIVE", "ENTER MASTER PIN");
        return;
    }

    char *lockStatus;
    char *doorStatus;

    if (currentState == STATE_LOCKED)
        lockStatus = "DOOR LOCKED";
    else
        lockStatus = "DOOR UNLOCKED";

    if (DoorSensor_IsOpen())
        doorStatus = "DOOR OPEN";
    else
        doorStatus = "DOOR CLOSED";

    OLED_ShowMessage(lockStatus, doorStatus);
}



void UART_Print(const char *message)
{
    HAL_UART_Transmit(&huart2, (uint8_t *)message, strlen(message), 100);
}




void Door_PrintState(void)
{
    const char *message;

    if (currentState == STATE_LOCKED)
    {
        message = "DOOR LOCKED\r\n";
    }
    else
    {
        message = "DOOR UNLOCKED\r\n";
    }

    HAL_UART_Transmit(&huart2,
                      (uint8_t *)message, strlen(message), 100);
}


void Door_SetState(DoorState newState)
{
    if (newState == STATE_LOCKED &&
        DoorSensor_IsOpen())
    {
        // Never engage the lock while door is open
        UART_Print("LOCK BLOCKED - DOOR OPEN\r\n");
        return;
    }

    if (currentState != newState)
    {
        currentState = newState;

        if (newState == STATE_UNLOCKED)
        {
            unlockStartedAT = HAL_GetTick();
            doorOpenedSinceUnlock = DoorSensor_IsOpen();

            Servo_Unlock();
        }
        else
        {
            Servo_Lock();
            doorOpenedSinceUnlock = 0;
        }

        Door_PrintState();
        OLED_ShowDoorStatus();
    }
}





typedef struct
{
    uint16_t frequency;
    uint16_t duration;
} BuzzerStep;

// Each keypad digit: one short beep
static const BuzzerStep keySound[] = {
    {2000, 50}
};

// Correct PIN: two rising tones
static const BuzzerStep correctSound[] = {
    {1700, 100},
    {0, 70},
    {2600, 170}
};

// Incorrect PIN: one low tone
static const BuzzerStep wrongSound[] = {
    {850, 320}
};

// Alarm: 150 ms beep, 850 ms silence
static const BuzzerStep alarmSound[] = {
    {2000, 150},
    {0, 850}
};

static const BuzzerStep doorReminderSound[] = {
		{2000, 150}
};

static const BuzzerStep *activeSound = NULL;
static uint8_t soundLength = 0;
static uint8_t soundIndex = 0;
static uint8_t soundRepeat = 0;
static uint8_t playingAlarm = 0;
static uint32_t soundStartTime = 0;


// Set the buzzer's frequency and volume
void Buzzer_SetTone(uint16_t frequency)
{
    HAL_TIM_PWM_Stop(&htim1, TIM_CHANNEL_1);

    if (frequency == 0)
        return;

    // TIM1 clock = 8 MHz, prescaler = 7
    // Timer counter frequency = 1 MHz
    uint32_t period = 1000000U / frequency;

    __HAL_TIM_SET_AUTORELOAD(&htim1, period - 1U);

    // Approximately 10% PWM duty cycle
    __HAL_TIM_SET_COMPARE(&htim1,
                          TIM_CHANNEL_1,
                          period / 10U);

    __HAL_TIM_SET_COUNTER(&htim1, 0);

    // Load the new timer settings
    htim1.Instance->EGR = TIM_EGR_UG;

    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
}


// Begin playing a sound pattern
void Buzzer_StartSound(const BuzzerStep *sound,
                       uint8_t length,
                       uint8_t repeat,
                       uint8_t isAlarm)
{
    activeSound = sound;
    soundLength = length;
    soundIndex = 0;
    soundRepeat = repeat;
    playingAlarm = isAlarm;

    soundStartTime = HAL_GetTick();

    Buzzer_SetTone(sound[0].frequency);
}


// Sound for one keypad digit
void Buzzer_PlayKey(void)
{
    Buzzer_StartSound(keySound, 1, 0, 0);
}


// Sound for correct PIN
void Buzzer_PlayCorrect(void)
{
    Buzzer_StartSound(correctSound, 3, 0, 0);
}


// Sound for incorrect PIN
void Buzzer_PlayWrong(void)
{
    Buzzer_StartSound(wrongSound, 1, 0, 0);
}


// Called continuously from while(1)
void Buzzer_Update(void)
{
    uint32_t now = HAL_GetTick();

    // Stop the repeating alarm if master PIN cleared it
    if (activeSound != NULL &&
        playingAlarm &&
        !alarmActive)
    {
        Buzzer_SetTone(0);
        activeSound = NULL;
    }

    // Start alarm after other feedback sounds finish
    if (activeSound == NULL && alarmActive)
    {
        Buzzer_StartSound(alarmSound, 2, 1, 1);
    }

    if (activeSound == NULL)
        return;

    // Wait for current sound step to finish
    if ((uint32_t)(now - soundStartTime) <
        activeSound[soundIndex].duration)
    {
        return;
    }

    soundIndex++;

    // End of sound pattern
    if (soundIndex >= soundLength)
    {
        if (soundRepeat)
        {
            soundIndex = 0;
        }
        else
        {
            Buzzer_SetTone(0);
            activeSound = NULL;
            return;
        }
    }

    // Play next tone or silence
    Buzzer_SetTone(activeSound[soundIndex].frequency);
    soundStartTime = now;
}



#define SERVO_LOCK_PULSE    1500U
#define SERVO_UNLOCK_PULSE 	900U

void Servo_SetPulse(uint16_t pulse)
{
    if (pulse < 900U)
    {
        pulse = 900U;
    }
    else if (pulse > 2000U)
    {
        pulse = 2000U;
    }

    __HAL_TIM_SET_COMPARE(
        &htim2,
        TIM_CHANNEL_1,
        pulse
    );
}


void Servo_Unlock(void)
{
    Servo_SetPulse(SERVO_UNLOCK_PULSE);
}


void Servo_Lock(void)
{
    Servo_SetPulse(SERVO_LOCK_PULSE);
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

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_USART2_UART_Init();
  MX_I2C1_Init();
  MX_TIM1_Init();
  MX_TIM2_Init();
  /* USER CODE BEGIN 2 */

  Sensors_Init();


  oledReady =
      (HAL_I2C_IsDeviceReady(&hi2c1, SSD1306_I2C_ADDR, 2, 100) == HAL_OK);

  if (oledReady)
  {
      SSD1306_Init();
      OLED_ShowDoorStatus();
  }

  Door_PrintState();



  __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 50);


  Servo_SetPulse(1500U);
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {

	  Sensors_Update();
	  static uint8_t lastDoorOpen = 2;

	  static uint32_t doorOpenedAt = 0;
	  static uint32_t lastReminderAt = 0;
	  static uint8_t reminderStarted = 0;


	  uint8_t doorOpen = DoorSensor_IsOpen();


	  static uint8_t lastMotion = 2;

	  uint8_t motion = PIR_MotionDetected();

	  if (motion != lastMotion)
	  {
	      if (motion)
	      {
	          UART_Print("MOTION DETECTED\r\n");
	      }
	      else
	      {
	          UART_Print("NO MOTION\r\n");
	      }

	      lastMotion = motion;
	  }




	  if (doorOpen != lastDoorOpen)
	  {
	      if (doorOpen)
	      {
	          UART_Print("DOOR IS OPEN\r\n");

	          doorOpenedAt = HAL_GetTick();
	          lastReminderAt = 0;
	          reminderStarted = 0;

	          if (currentState == STATE_UNLOCKED)
	          {
	              doorOpenedSinceUnlock = 1;
	          }
	      }
	      else
	      {
	          UART_Print("DOOR IS CLOSED\r\n");

	          reminderStarted = 0;

	          if (currentState == STATE_UNLOCKED &&
	              doorOpenedSinceUnlock)
	          {
	              Door_SetState(STATE_LOCKED);
	          }

	          // Stop an active door reminder,
	          // but don't interrupt other buzzer sounds.
	          if (activeSound == doorReminderSound)
	          {
	              Buzzer_SetTone(0);
	              activeSound = NULL;
	          }
	      }

	      lastDoorOpen = doorOpen;

	      if (pinIndex == 0 &&
	          !ledTimerActive &&
	          !alarmActive)
	      {
	          OLED_ShowDoorStatus();
	      }
	  }


	  char key = Keypad_GetKey();

	  if (key != '\0')  // check keypad rows and columns
	  {
		  lastKey = key;

		  // Check whether the key is a digit
		  if (key >= '0' && key <= '9')
		  {
			  // Only accept up to four digits
			  if (pinIndex < 4)
			  {
				  enteredPin[pinIndex] = key;
				  pinIndex++;

				  // Keep the string null- terminated
				  enteredPin[pinIndex] = '\0';

				  // Update OLED with each digit
				  OLED_ShowPinEntry();
				  Buzzer_PlayKey();
			  }
		  }


		  else if (key == '*')
		  {
		      pinIndex = 0;

		      for (int i = 0; i < 5; i++)
		      {
		          enteredPin[i] = '\0';
		      }

		      OLED_ShowPinEntry();
		  }


		  else if (key == '#')
		  {
		      // Check that exactly four digits were entered
		      if (pinIndex != 4)
		      {
		          authResult = 3;

		          UART_Print("INCOMPLETE PIN\r\n");

		          OLED_ShowMessage("ENTER 4 DIGITS", NULL);
		      }

		      // While alarm is active, accept only the master PIN
		      else if (alarmActive)
		      {
		          if (strcmp(enteredPin, masterPin) == 0)
		          {
		              alarmActive = 0;
		              wrongAttempts = 0;
		              authResult = 0;
		              ledTimerActive = 0;

		              HAL_GPIO_WritePin(GPIOB,
		                  GPIO_PIN_0 | GPIO_PIN_1,
		                  GPIO_PIN_RESET);

		              UART_Print("MASTER CODE ACCEPTED - ALARM CLEARED\r\n");

		              OLED_ShowMessage("ALARM CLEARED", "ENTER PIN");
		              Buzzer_PlayCorrect();
		          }
		          else
		          {
		              authResult = 2;

		              UART_Print("ALARM ACTIVE - MASTER PIN REQUIRED\r\n");

		              OLED_ShowMessage("ALARM ACTIVE", "MASTER PIN ONLY");
		              Buzzer_PlayWrong();
		          }
		      }

		      // Normal PIN is correct
		      else if (strcmp(enteredPin, correctPin) == 0)
		      {
		          authResult = 1;
		          wrongAttempts = 0;

		          UART_Print("CODE CORRECT\r\n");

		          Door_SetState(STATE_UNLOCKED);
		          OLED_ShowMessage("ACCESS GRANTED", "DOOR UNLOCKED");
		          Buzzer_PlayCorrect();

		          RGB_Green();

		          ledStartTime = HAL_GetTick();
		          ledTimerActive = 1;

		          ledStartTime = HAL_GetTick();
		          ledTimerActive = 1;
		      }

		      // Normal PIN is incorrect
		      else
		      {
		          authResult = 2;
		          wrongAttempts++;

		          UART_Print("CODE INCORRECT\r\n");
		          Door_PrintState();

		          ledTimerActive = 0;

		          HAL_GPIO_WritePin(GPIOB,
		              GPIO_PIN_0 | GPIO_PIN_1,
		              GPIO_PIN_RESET);

		          if (wrongAttempts >= 3)
		          {
		              alarmActive = 1;
		              alarmBlinkTime = HAL_GetTick();

		              // Red LED starts ON
		              RGB_Red();

		              // Lock the logical FSM state
		              Door_SetState(STATE_LOCKED);

		              UART_Print("ALARM ACTIVE - MASTER PIN REQUIRED\r\n");

		              OLED_ShowMessage("ALARM ACTIVE", "ENTER MASTER PIN");
		          }
		          else
		          {
		              // Normal incorrect-PIN feedback
		        	  RGB_Red();
		        	  Buzzer_PlayWrong();

		              ledStartTime = HAL_GetTick();
		              ledTimerActive = 1;

		              OLED_ShowMessage("ACCESS DENIED", "TRY AGAIN");
		          }
		      }

		      // Clear PIN buffer after every submission
		      pinIndex = 0;
		      memset(enteredPin, 0, sizeof(enteredPin));
		  }


		  else if (key == 'D')
		    {
		        Door_SetState(STATE_LOCKED);
		    }


		  } // End of if (key != '\0')

		  // Check timer continuously, even without a keypress
		  if (ledTimerActive && (uint32_t)(HAL_GetTick() - ledStartTime) >= 2000U)
		  {
			  RGB_Off();
		      ledTimerActive = 0;
		      OLED_ShowDoorStatus();
		  }




		  if (currentState == STATE_UNLOCKED &&
		      !doorOpen &&
		      !doorOpenedSinceUnlock &&
		      (uint32_t)(HAL_GetTick() - unlockStartedAT)
		          >= UNLOCK_TIMEOUT_MS)
		  {
		      // Automatic relock after timeout
		      const char msg[] = "AUTO LOCK ACTIVATED\r\n";

		      HAL_UART_Transmit(&huart2, (uint8_t *)msg, sizeof(msg) - 1, 100);

		      Door_SetState(STATE_LOCKED);
		  }


		  // Blink red LED continuously while alarm is active
		  if (alarmActive &&
		      (uint32_t)(HAL_GetTick() - alarmBlinkTime) >= ALARM_BLINK_MS)
		  {
		      HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_0);

		      alarmBlinkTime = HAL_GetTick();
		  }

		  /* Refrigerator-style door reminder */

		  uint32_t now = HAL_GetTick();

		  if (doorOpen &&
		      !alarmActive &&
		      (uint32_t)(now - doorOpenedAt) >= 10000U)
		  {
		      if ((!reminderStarted ||
		          (uint32_t)(now - lastReminderAt) >= 2000U) &&
		          activeSound == NULL)
		      {
		          Buzzer_StartSound(doorReminderSound, 1, 0, 0);

		          lastReminderAt = now;
		          reminderStarted = 1;

		          UART_Print("REMINDER: CLOSE DOOR\r\n");

		          if (pinIndex == 0 && !ledTimerActive)
		          {
		              OLED_ShowMessage(
		                  "DOOR LEFT OPEN",
		                  "PLEASE CLOSE"
		              );
		          }
		      }

		  }
		  /* PIR Motion RGB Control */

		  /* PIR Motion RGB Control */

		  if (motion)
		  {
		      lastMotionAt = HAL_GetTick();
		      motionLedActive = 1;
		  }

		  if (motionLedActive &&
		      (HAL_GetTick() - lastMotionAt) >= MOTION_LED_TIMEOUT_MS)
		  {
		      motionLedActive = 0;
		  }

		  // Alarm and PIN feedback have higher priority
		  if (!alarmActive && !ledTimerActive)
		  {
		      if (motionLedActive)
		      {
		          RGB_White();
		      }
		      else
		      {
		          RGB_Off();
		      }
		  }
		  Buzzer_Update();



	  }
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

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
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_I2C1|RCC_PERIPHCLK_TIM1;
  PeriphClkInit.I2c1ClockSelection = RCC_I2C1CLKSOURCE_HSI;
  PeriphClkInit.Tim1ClockSelection = RCC_TIM1CLK_HCLK;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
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
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
