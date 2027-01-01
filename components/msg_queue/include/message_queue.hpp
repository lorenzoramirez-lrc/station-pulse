#pragma once

#include <type_traits>

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include <cstdlib>

template <typename T> class MessageQueue {
  QueueHandle_t queueHandle_;

public:
  explicit MessageQueue(UBaseType_t length);
  ~MessageQueue();
  bool sendFromISR(const T &data);
  bool receive(T &data, TickType_t timeout);
  bool send(const T &data, TickType_t timeout);

  MessageQueue(const MessageQueue &) = delete;
  MessageQueue &operator=(const MessageQueue &) = delete;
  MessageQueue(MessageQueue &&) = delete;
  MessageQueue &operator=(MessageQueue &&) = delete;

  static_assert(std::is_trivially_copyable<T>::value,
                "Type must be trivially copyable");
};

template <typename T>
MessageQueue<T>::MessageQueue(UBaseType_t length)
    : queueHandle_{xQueueCreate(length, sizeof(T))} {
  if (queueHandle_ == nullptr)
    std::abort();
}

template <typename T> MessageQueue<T>::~MessageQueue() {
  vQueueDelete(queueHandle_);
}

template <typename T> bool MessageQueue<T>::sendFromISR(const T &data) {
  BaseType_t higherPriorityTaskWoken = pdFALSE;

  if (xQueueSendFromISR(queueHandle_, &data, &higherPriorityTaskWoken) !=
      pdPASS)
    return false;

  portYIELD_FROM_ISR(higherPriorityTaskWoken);

  return true;
}

template <typename T>
bool MessageQueue<T>::receive(T &data, TickType_t timeout) {
  return xQueueReceive(queueHandle_, &data, timeout) == pdPASS;
}

template <typename T>
bool MessageQueue<T>::send(const T &data, TickType_t timeout) {
  return xQueueSend(queueHandle_, &data, timeout) == pdPASS;
}
