#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/queue.h>

QueueHandle_t audioQueue;   // queue chứa dữ liệu âm thanh (giả lập)
QueueHandle_t alertQueue;   // queue báo hiệu có ngáy hay không

// Task 1: Thu thập dữ liệu âm thanh giả lập (mỗi 20ms)
void Task_AudioCapture(void *pvParameters) {
  int soundLevel;
  while(1) {
    soundLevel = random(0, 100);
    xQueueSend(audioQueue, &soundLevel, 0);
    vTaskDelay(20 / portTICK_PERIOD_MS);
  }
}

// Task 2: Xử lý suy luận (mỗi 1000ms, lấy dữ liệu mới nhất từ queue)
void Task_Inference(void *pvParameters) {
  int soundLevel;
  int result;
  while(1) {
    if (xQueueReceive(audioQueue, &soundLevel, 0) == pdTRUE) {
      // Giả lập phát hiện ngáy khi soundLevel > 70
      result = (soundLevel > 70) ? 1 : 0;
      if (result) Serial.println("[Inference] Snoring detected!");
      else Serial.println("[Inference] No snore.");
      xQueueSend(alertQueue, &result, 0);
    }
    vTaskDelay(1000 / portTICK_PERIOD_MS);
  }
}

// Task 3: Hiển thị cảnh báo (chạy khi có kết quả từ queue)
void Task_UI_Alert(void *pvParameters) {
  int alert;
  while(1) {
    if (xQueueReceive(alertQueue, &alert, portMAX_DELAY) == pdTRUE) {
      if (alert) Serial.println("[UI] *** ALERT: SNORING ***");
      else Serial.println("[UI] --- No alert ---");
    }
  }
}

void setup() {
  Serial.begin(115200);
  audioQueue = xQueueCreate(10, sizeof(int));
  alertQueue = xQueueCreate(5, sizeof(int));
  
  xTaskCreate(Task_AudioCapture, "AudioCapture", 2048, NULL, 3, NULL);
  xTaskCreate(Task_Inference, "Inference", 2048, NULL, 2, NULL);
  xTaskCreate(Task_UI_Alert, "UI_Alert", 2048, NULL, 1, NULL);
}

void loop() {
  vTaskDelete(NULL);
}