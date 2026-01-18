#ifndef SDK_CONFIG_H
#define SDK_CONFIG_H

// Minimal set of SDK config options needed by this demo.

#define NRF_LOG_ENABLED 1
#define NRF_LOG_DEFAULT_LEVEL 3
#define NRF_LOG_BACKEND_RTT_ENABLED 1
#define NRF_LOG_BACKEND_UART_ENABLED 0
#define NRF_LOG_DEFERRED 0

#define APP_TIMER_ENABLED 1
#define APP_TIMER_V2 1
#define APP_TIMER_CONFIG_RTC_FREQUENCY 0
#define APP_TIMER_CONFIG_IRQ_PRIORITY 7
#define APP_TIMER_CONFIG_OP_QUEUE_SIZE 10

// Required for app_error
#define APP_ERROR_CHECK_BOOL_ENABLED 1

#endif // SDK_CONFIG_H
