/*
 * keypad.c
 *
 *  Created on: Nov 10, 2026
 *      Author: troysengmany
 */


#include "main.h"
#include "keypad.h"

// Number of rows and columns
#define KEYPAD_ROWS 4
#define KEYPAD_COLS 4

// GPIO ports for each row
static GPIO_TypeDef *const rowPorts[4] =
{
    GPIOA, GPIOA, GPIOB, GPIOB
};

// GPIO pins for each row
static const uint16_t rowPins[4] =
{
    GPIO_PIN_12,
    GPIO_PIN_11,
    GPIO_PIN_5,
    GPIO_PIN_4
};

// GPIO ports for each column
static GPIO_TypeDef *const colPorts[4] =
{
    GPIOA, GPIOA, GPIOA, GPIOA
};

// GPIO pins for each column
static const uint16_t colPins[4] =
{
    GPIO_PIN_1,
    GPIO_PIN_3,
    GPIO_PIN_4,
    GPIO_PIN_7
};

// Keypad button layout
static const char keyMap[4][4] =
{
    {'1', '2', '3', 'A'},
    {'4', '5', '6', 'B'},
    {'7', '8', '9', 'C'},
    {'*', '0', '#', 'D'}
};


char Keypad_Scan(void)
{
    // Check each row
    for (int row = 0; row < KEYPAD_ROWS; row++)
    {
        // Pull the selected row LOW
        HAL_GPIO_WritePin(rowPorts[row],
                          rowPins[row],
                          GPIO_PIN_RESET);

        // Allow the signal to settle
        HAL_Delay(1);

        // Check all four columns
        for (int col = 0; col < KEYPAD_COLS; col++)
        {
            if (HAL_GPIO_ReadPin(colPorts[col],
                                 colPins[col]) == GPIO_PIN_RESET)
            {
                // Release the selected row
                HAL_GPIO_WritePin(rowPorts[row],
                                  rowPins[row],
                                  GPIO_PIN_SET);

                // Return the detected key
                return keyMap[row][col];
            }
        }

        // Release the row before moving on
        HAL_GPIO_WritePin(rowPorts[row],
                          rowPins[row],
                          GPIO_PIN_SET);
    }

    // No key found after checking ALL rows
    return '\0';
}


char Keypad_GetKey(void)
{
    static char lastReading = '\0';
    static char stableKey = '\0';
    static uint32_t lastChangeTime = 0;

    char reading = Keypad_Scan();
    uint32_t now = HAL_GetTick();

    // Detect a change in the raw keypad reading
    if (reading != lastReading)
    {
        lastReading = reading;
        lastChangeTime = now;
    }

    // Wait until the reading is stable for 30 ms
    if ((uint32_t)(now - lastChangeTime) >= 30)
    {
        if (reading != stableKey)
        {
            stableKey = reading;

            // Only return a newly pressed key
            if (stableKey != '\0')
            {
                return stableKey;
            }
        }
    }

    // No new keypress
    return '\0';
}
