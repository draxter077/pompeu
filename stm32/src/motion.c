#include "motion.h"
#include "config.h"
#include "display.h"

TIM_HandleTypeDef htim2;

void motion_init(void){
    __HAL_RCC_TIM2_CLK_ENABLE(); // Habilita o clock do timer 2

    GPIO_InitTypeDef GPIO_InitStruct = {0}; // Configuração dos pinos do PWM
    GPIO_InitStruct.Pin = MOTOR_LEFT_PWM_PIN | MOTOR_RIGHT_PWM_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF1_TIM2;
    HAL_GPIO_Init(MOTOR_LEFT_PWM_PORT, &GPIO_InitStruct);

    htim2.Instance = TIM2; // Configuração do timer
    htim2.Init.Prescaler = 3;
    htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim2.Init.Period = MAX_PWM_VALUE;
    htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
    HAL_TIM_Base_Init(&htim2);

    TIM_OC_InitTypeDef sConfigOC = {0}; // Configuração do canal PWM
    sConfigOC.OCMode = TIM_OCMODE_PWM1;
    sConfigOC.Pulse = 0;
    sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
    sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
    HAL_TIM_PWM_ConfigChannel(&htim2, &sConfigOC, MOTOR_LEFT_PWM_CHANNEL); // Inicialização e configuração finais do PWM
    HAL_TIM_PWM_ConfigChannel(&htim2, &sConfigOC, MOTOR_RIGHT_PWM_CHANNEL);
    HAL_TIM_PWM_Start(&htim2, MOTOR_LEFT_PWM_CHANNEL);
    HAL_TIM_PWM_Start(&htim2, MOTOR_RIGHT_PWM_CHANNEL);

    GPIO_InitTypeDef GPIO_InitStruct2 = {0}; // Configuração de pinos digitais
    GPIO_InitStruct2.Pin = MOTOR_LEFT_DIR_EN1 | MOTOR_LEFT_DIR_EN2 | MOTOR_RIGHT_DIR_EN1 | MOTOR_RIGHT_DIR_EN2;
    GPIO_InitStruct2.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct2.Pull = GPIO_NOPULL;
    GPIO_InitStruct2.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(MOTOR_LEFT_DIR_PORT, &GPIO_InitStruct2);

    motion_stop(); // Começa zerado
}

void motion_stop(void){
    __HAL_TIM_SET_COMPARE(&htim2, MOTOR_LEFT_PWM_CHANNEL, 0); // Zera o PWM
    __HAL_TIM_SET_COMPARE(&htim2, MOTOR_RIGHT_PWM_CHANNEL, 0);
    HAL_GPIO_WritePin(MOTOR_LEFT_DIR_PORT, MOTOR_LEFT_DIR_EN1, GPIO_PIN_RESET); // Zera o envio de sinais de direção
    HAL_GPIO_WritePin(MOTOR_LEFT_DIR_PORT, MOTOR_LEFT_DIR_EN2, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(MOTOR_RIGHT_DIR_PORT, MOTOR_RIGHT_DIR_EN1, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(MOTOR_RIGHT_DIR_PORT, MOTOR_RIGHT_DIR_EN2, GPIO_PIN_RESET);
}

static void motion_set_speeds(float left_power, float right_power, int left_dir, int right_dir){ // Define potência e sentido dos motores
    HAL_GPIO_WritePin(MOTOR_LEFT_DIR_PORT, MOTOR_LEFT_DIR_EN1, left_dir ? GPIO_PIN_SET : GPIO_PIN_RESET); // Envio do sentido desejado
    HAL_GPIO_WritePin(MOTOR_LEFT_DIR_PORT, MOTOR_LEFT_DIR_EN2, left_dir ? GPIO_PIN_RESET : GPIO_PIN_SET);
    HAL_GPIO_WritePin(MOTOR_RIGHT_DIR_PORT, MOTOR_RIGHT_DIR_EN1, right_dir ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(MOTOR_RIGHT_DIR_PORT, MOTOR_RIGHT_DIR_EN2, right_dir ? GPIO_PIN_RESET : GPIO_PIN_SET);
    __HAL_TIM_SET_COMPARE(&htim2, MOTOR_LEFT_PWM_CHANNEL, left_power*MOTOR_MAX_POTENCY*MAX_PWM_VALUE); // Envia a potência de cada lado
    __HAL_TIM_SET_COMPARE(&htim2, MOTOR_RIGHT_PWM_CHANNEL, right_power*MOTOR_MAX_POTENCY*MAX_PWM_VALUE);
}

void motion_process_command(float x, float y){
    if (y > 0.25f){ // Movimento para frente
        if (x > 0.25f) motion_set_speeds(1.0, 0.75, 1, 1); // Vira a direita
        else if (x < -0.25f) motion_set_speeds(0.75, 1.0, 1, 1); // Vira a esquerda
        else motion_set_speeds(1.0, 1.0, 1, 1); // Linha reta
    }
    else if (y < -0.25f){ // Movimento para trás
        if (x > 0.25f) motion_set_speeds(1.0, 0.75, 0, 0); // Vira para a direita
        else if (x < -0.25f) motion_set_speeds(0.75, 1.0, 0, 0); // Vira para a esquerda
        else motion_set_speeds(1.0, 1.0, 0, 0); // Linha reta
    }
    else if (x > 0.25f) motion_set_speeds(1.0, 1.0, 1, 0); // Gira no eixo para a direita
    else if (x < -0.25f) motion_set_speeds(1.0, 1.0, 0, 1); // Gira no eixo para a esquerda
    else motion_stop(); // Caso não tenha valor relevante, zera os motores
}