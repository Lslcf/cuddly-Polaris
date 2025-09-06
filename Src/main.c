#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#ifdef __GNUC__
#define PUTCHAR_PROTOTYPE int __io_putchar(int ch)
#else
#define PUTCHAR_PROTOTYPE int fputc(int ch, FILE *f)
#endif

PUTCHAR_PROTOTYPE
{
  HAL_UART_Transmit(&huart2, (uint8_t *)&ch, 1, 0xFFFF); // 阻塞方式打印
  return ch;
}
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
UART_HandleTypeDef huart1;
UART_HandleTypeDef huart2;
UART_HandleTypeDef huart3;
IWDG_HandleTypeDef hiwdg;

osThreadId defaultTaskHandle;
TO_SENSOR_TYPE to_sensor = {
    .head = SENSOR_DATA_HEAD,
    .id = DevId,
    .tail = SENSOR_DATA_TAIL

};
TABBLE_TRIG table_update_trig = {

    .mcu_send_to_app_to_pc = false,

};

__485_CMD_Type __485_send_cmd = {
    .head = _485_CMD_HEAD,
    .tail = _485_CMD_TAIL,
};

uint32_t get_tamp;

/* USER CODE BEGIN PV */
USARTx_RCV_Typedef usart1_rcv;
USARTx_RCV_Typedef usart2_rcv;
USARTx_RCV_Typedef usart3_rcv;

uint8_t network_pc_count = 0; // wifi PC端转换计数器
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_USART3_UART_Init(void);
void StartDefaultTask(void const *argument);

/* USER CODE BEGIN PFP */
/************************************************任务创建配置*********************************************/
/**********freeRtos开始任务函数*******************/
#define START_TASK_PRIO 1
#define START_STK_SIZE 128
TaskHandle_t StartTask_Handler;
void start_task(void *pvParameters);

/**********温湿度读取任务*******************/
#define TEMP_HUMI_TASK_PRIO 2
#define TEMP_HUMI_STK_SIZE 350
TaskHandle_t TEMP_HUMI_Task_Handler;
void temp_humi_task(void *pvParameters);

/**********pc端通信任务*******************/
#define PC_DEAL_TASK_PRIO 3
#define PC_DEAL_STK_SIZE 250
TaskHandle_t PC_DEAL_Task_Handler;
void pc_deal_task(void *pvParameters);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
 * @brief  The application entry point.
 * @retval int
 */

int main(void)
{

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
  MX_USART1_UART_Init();
  MX_USART2_UART_Init();
  MX_USART3_UART_Init();

  /* USER CODE BEGIN 2 */

  xTaskCreate((TaskFunction_t)start_task,          // 任务函数
              (const char *)"start_task",          // 任务名称
              (uint16_t)START_STK_SIZE,            // 任务堆栈大小
              (void *)NULL,                        // 传递给任务函数的参数
              (UBaseType_t)START_TASK_PRIO,        // 任务优先级
              (TaskHandle_t *)&StartTask_Handler); // 任务句柄
  vTaskStartScheduler();                           // 开启任务

  while (1)
  {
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

  /** Initializes the RCC Oscillators according to the specified parameters
   * in the RCC_OscInitTypeDef structure.
   */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }
  /** Initializes the CPU, AHB and APB buses clocks
   */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
 * @brief USART1 Initialization Function
 * @param None
 * @retval None
 */
static void MX_USART1_UART_Init(void)//串口1初始化
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */
  __HAL_UART_ENABLE_IT(&huart1, UART_IT_IDLE);
  HAL_UART_Receive_IT(&huart1, usart1_rcv.arry, USARTx_RCV_MAX_LEN);
  /* USER CODE END USART1_Init 2 */
}

/**
 * @brief USART2 Initialization Function
 * @param None
 * @retval None
 */
static void MX_USART2_UART_Init(void)//串口二初始化
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */
  __HAL_UART_ENABLE_IT(&huart2, UART_IT_IDLE);
  HAL_UART_Receive_IT(&huart2, usart2_rcv.arry, USARTx_RCV_MAX_LEN);
  /* USER CODE END USART2_Init 2 */
}

/**
 * @brief USART3 Initialization Function
 * @param None
 * @retval None
 */
static void MX_USART3_UART_Init(void)//串口三初始化
{

  /* USER CODE BEGIN USART3_Init 0 */

  /* USER CODE END USART3_Init 0 */

  /* USER CODE BEGIN USART3_Init 1 */

  /* USER CODE END USART3_Init 1 */
  huart3.Instance = USART3;
  huart3.Init.BaudRate = 115200;//频率
  huart3.Init.WordLength = UART_WORDLENGTH_8B;
  huart3.Init.StopBits = UART_STOPBITS_1;
  huart3.Init.Parity = UART_PARITY_NONE;
  huart3.Init.Mode = UART_MODE_TX_RX;
  huart3.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart3.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart3) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART3_Init 2 */
  __HAL_UART_ENABLE_IT(&huart3, UART_IT_IDLE);
  HAL_UART_Receive_IT(&huart3, usart3_rcv.arry, USARTx_RCV_MAX_LEN);
  /* USER CODE END USART3_Init 2 */
}

/**
 * @brief GPIO Initialization Function
 * @param None
 * @retval None
 */
static void MX_GPIO_Init(void)//I/O口初始化
{

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();

  // 看门狗时间 LSI 频率40khz,最小的时间:0.8
  //	hiwdg.Instance =  IWDG;
  //	hiwdg.Init.Prescaler = IWDG_PRESCALER_32;
  //	hiwdg.Init.Reload = 0xFFF;
  //  HAL_IWDG_Init(&hiwdg);
  //	HAL_IWDG_Refresh(&hiwdg);
}

/* USER CODE BEGIN 4 */

// 传感器
void huart1_recive_idel_reback(void)
{
	uint8_t usart_end_tall;
  uint32_t idel_flag;
  idel_flag = __HAL_UART_GET_FLAG(&huart1, UART_FLAG_IDLE);
  if (idel_flag != RESET)
  {
    __HAL_UART_CLEAR_IDLEFLAG(&huart1);//
    usart1_rcv.count = huart1.RxXferCount;
    usart1_rcv.count = USARTx_RCV_MAX_LEN - usart1_rcv.count;
		usart_end_tall=usart1_rcv.count-3;
    usart1_rcv.rcv_ok = true;
    HAL_UART_AbortReceive_IT(&huart1);
    __485_CMD_Type cmd_type;

    if (usart1_rcv.arry[0] == _485_CMD_HEAD && usart1_rcv.arry[usart_end_tall] == _485_CMD_TAIL)
    {
      cmd_type = *((__485_CMD_Type *)&usart1_rcv.arry[0]);
      uint16_t crc = CRC16_2_modbus((uint8_t *)&cmd_type, sizeof(__485_CMD_Type) - 2);
      if (strcmp(cmd_type.id, to_sensor.id) == 0)
      {
        if (crc == cmd_type.crc)
          switch (cmd_type.cmd)
          {
          case DEV_ALIVE_PACK:
            table_update_trig.mcu_send_to_app_to_pc = true;
            break;
          }
      }
    }
	  memset(usart1_rcv.arry, 0, sizeof(usart1_rcv.arry));
  }
  HAL_UART_Receive_IT(&huart1, usart1_rcv.arry, USARTx_RCV_MAX_LEN);
}

// 屏幕
void huart2_recive_idel_reback(void)
{
  uint32_t idel_flag;

  idel_flag = __HAL_UART_GET_FLAG(&huart2, UART_FLAG_IDLE);
  if (idel_flag != RESET)
  {
    __HAL_UART_CLEAR_IDLEFLAG(&huart2);
    usart2_rcv.count = USARTx_RCV_MAX_LEN - huart2.RxXferCount;
    
    usart2_rcv.rcv_ok = true;

    HAL_UART_AbortReceive_IT(&huart2);
    HAL_UART_Receive_IT(&huart2, usart2_rcv.arry, USARTx_RCV_MAX_LEN);
  }
}

// PC WIFI 红外
void huart3_recive_idel_reback(void)
{
  uint32_t idel_flag;
  // uint32_t clr_3;
  //__485_CMD_Type cmd_type;
  idel_flag = __HAL_UART_GET_FLAG(&huart3, UART_FLAG_IDLE);
  if (idel_flag != RESET)
  {
    __HAL_UART_CLEAR_IDLEFLAG(&huart3);
    usart3_rcv.count = USARTx_RCV_MAX_LEN - huart3.RxXferCount;
    ;
    usart3_rcv.rcv_ok = true;
    //__485_CMD_Type cmd_type;

    HAL_UART_AbortReceive_IT(&huart3);
    HAL_UART_Receive_IT(&huart3, usart3_rcv.arry, USARTx_RCV_MAX_LEN);
  }
}

// 开始任务任务函数
void start_task(void *pvParameters)
{
  taskENTER_CRITICAL(); // 进入临界区
  // 创建NET_WORK任务

  // 创建TEMP_HUMI任务
  xTaskCreate((TaskFunction_t)temp_humi_task,
              (const char *)"temp_humi_task",
              (uint16_t)TEMP_HUMI_STK_SIZE,
              (void *)NULL,
              (UBaseType_t)TEMP_HUMI_TASK_PRIO,
              (TaskHandle_t *)&TEMP_HUMI_Task_Handler);

  // 创建任务
  xTaskCreate((TaskFunction_t)pc_deal_task,
              (const char *)"pc_deal_task",
              (uint16_t)PC_DEAL_STK_SIZE,
              (void *)NULL,
              (UBaseType_t)PC_DEAL_TASK_PRIO,
              (TaskHandle_t *)&PC_DEAL_Task_Handler);

  vTaskDelete(StartTask_Handler); // 删除开始任务
  taskEXIT_CRITICAL();            // 退出临界区
}

void temp_humi_task(void *pvParameters)
{

  // 传感器接收标志位
  static uint8_t ok_count[4][4] = {0};
  while (1)
  {

    SINGLE_SENSOR_Typedef *now_sensor;
    // printf("hello world\r\n");
    /* 一氧化碳 */
    for (uint8_t i = 0; i < 4; i++)
    {
      now_sensor = read_temp_humi(i + 1, CO_ADDR);

      if (now_sensor != NULL)
      {
        to_sensor.single_co[i].data = now_sensor->data;
        to_sensor.single_co[i].sensor_status = SENSOR_OK;
        ok_count[0][i] = 0;
      }
      else
      {
        if (ok_count[0][i]++ >= 6)
        {
          ok_count[0][i] = 0;
          to_sensor.single_co[i].sensor_status = SENSOR_DIS_CON;
          to_sensor.single_co[i].data = 0;
        }
      }
    }

    /* 二氧化碳 */
    for (uint8_t i = 0; i < 4; i++)
    {
      now_sensor = read_temp_humi(i + 1, CO2_ADDR);

      if (now_sensor != NULL)
      {
        to_sensor.single_co2[i].data = now_sensor->data;
        to_sensor.single_co2[i].sensor_status = SENSOR_OK;
        ok_count[1][i] = 0;
      }
      else
      {
        if (ok_count[1][i]++ >= 6)
        {
          ok_count[1][i] = 0;
          to_sensor.single_co2[i].sensor_status = SENSOR_DIS_CON;
          to_sensor.single_co2[i].data = 0;
        }
      }
    }

    //		/* 氮气 */
    for (uint8_t i = 0; i < 4; i++)
    {
      now_sensor = read_temp_humi(i + 1, Nh3_ADDR);

      if (now_sensor != NULL)
      {
        to_sensor.single_nh3[i].data = now_sensor->data;
        to_sensor.single_nh3[i].sensor_status = SENSOR_OK;
        ok_count[2][i] = 0;
      }
      else
      {
        if (ok_count[2][i]++ >= 6)
        {
          ok_count[2][i] = 0;
          to_sensor.single_nh3[i].sensor_status = SENSOR_DIS_CON;
          to_sensor.single_nh3[i].data = 0;
        }
      }
    }

    /* 二氧化氯 */
    /* 		for( uint8_t i = 2 ; i < 4 ; i++ ){
              now_sensor = read_temp_humi(i + 1,Nh3_ADDR);

              if( now_sensor != NULL ){
                  to_sensor.single_cio2[i].data = now_sensor->data;
                  to_sensor.single_cio2[i].sensor_status = SENSOR_OK;
                  ok_count[3][i] = 0;
              }else{
                  if( ok_count[3][i]++ >= 6 ){
                      ok_count[3][i] = 0;
                      to_sensor.single_cio2[i].sensor_status = SENSOR_DIS_CON;
                      to_sensor.single_cio2[i].data = 0;
                  }
              }
        } */

    /* 计算出各类传感器的总和 */
    uint32_t sensor_add_co = 0, count_co = 0;
    uint32_t sensor_add_co2 = 0, count_co2 = 0;
    uint32_t sensor_add_n2 = 0, count_n2 = 0;
    // uint32_t sensor_add_cio2 	= 	0	,	count_cio2 	= 0;
    for (uint8_t i = 0; i < 4; i++)
    {

      if (to_sensor.single_co[i].sensor_status == SENSOR_OK)
      {
        count_co++;
        sensor_add_co += to_sensor.single_co[i].data;
      }

      if (to_sensor.single_co2[i].sensor_status == SENSOR_OK)
      {
        count_co2++;
        sensor_add_co2 += to_sensor.single_co2[i].data;
      }

      if (to_sensor.single_nh3[i].sensor_status == SENSOR_OK)
      {
        count_n2++;
        sensor_add_n2 += to_sensor.single_nh3[i].data;
      }

      /* 				if( to_sensor.single_cio2[i].sensor_status
                == SENSOR_OK){
                      count_cio2++;
                      sensor_add_cio2 += to_sensor.single_cio2[i].data;
                } */
    }
//求平均值
    if (count_co != 0)
      to_sensor.co = sensor_add_co / count_co;
    else
      to_sensor.co = 0;

    if (count_co2 != 0)
      to_sensor.co2 = sensor_add_co2 / count_co2;
    else
      to_sensor.co2 = 0;

    if (count_n2 != 0)
      to_sensor.nh3 = sensor_add_n2 / count_n2;
    else
      to_sensor.nh3 = 0;

    /* 		if( count_cio2 != 0 ) to_sensor.cio2 = sensor_add_cio2 / count_cio2;
        else to_sensor.cio2 = 0; */

    vTaskDelay(500);//系统延时
  }
}

void pc_deal_task(void *pvParameters)
{
  // static uint16_t time_out = 0;
  while (1)
  {
    // printf("hello world\r\n");
    if (table_update_trig.mcu_send_to_app_to_pc == true)
    {
      static TO_SENSOR_TYPE to_app_data;
      to_app_data = to_sensor;
      to_app_data.crc = CRC16_2_modbus((uint8_t *)&to_app_data, sizeof(TO_SENSOR_TYPE) - 2);
      HAL_UART_Transmit(&huart1, (uint8_t *)&to_app_data, sizeof(TO_SENSOR_TYPE), 0xffff);
      table_update_trig.mcu_send_to_app_to_pc = false;
    }
    vTaskDelay(500);
  }
}

// void Send_Air_Cmd(uint8_t mode)
//{
//		memset(&read_data,0,sizeof(read_data));
//						readFlashTest((uint16_t*)&read_data,sizeof(read_data)/2,mode);
//
//		if( read_data.len > 50 &&  read_data.len < 500 ){
//				printf("start to send\r\n");
//				app->ir->valid = 1;
//				app->ir->len = read_data.len;
//				memcpy(app->ir->data, read_data.data, read_data.len * sizeof(uint16_t));
//				IrSend_Start(app->ir);
//		}
// }
/* USER CODE END 4 */

/* USER CODE BEGIN Header_StartDefaultTask */
/**
 * @brief  Function implementing the defaultTask thread.
 * @param  argument: Not used
 * @retval None
 */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void const *argument)
{
  /* USER CODE BEGIN 5 */
  /* Infinite loop */
  for (;;)
  {
    printf("hello\r\n");
    osDelay(1000);
  }
  /* USER CODE END 5 */
}

/**
 * @brief  Period elapsed callback in non blocking mode
 * @note   This function is called  when TIM1 interrupt took place, inside
 * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
 * a global variable "uwTick" used as application time base.
 * @param  htim : TIM handle
 * @retval None
 */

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

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
