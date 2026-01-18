PROJECT_NAME     := lightnet_demo
TARGETS          := nrf52840_xxaa
OUTPUT_DIRECTORY := _build
SHELL            := cmd.exe

# --- VERIFIED SDK PATHS ---
SDK_ROOT := C:/nrf_project/nRF5_SDK_17.1.0_ddde560/nRF5_SDK_17.1.0_ddde560
GNU_INSTALL_ROOT := C:/Program Files (x86)/GNU Arm Embedded Toolchain/10 2021.10/bin/
GNU_PREFIX := arm-none-eabi

CC      := "$(GNU_INSTALL_ROOT)$(GNU_PREFIX)-gcc.exe"
CXX     := "$(GNU_INSTALL_ROOT)$(GNU_PREFIX)-g++.exe"
LD      := "$(GNU_INSTALL_ROOT)$(GNU_PREFIX)-gcc.exe"
OBJCOPY := "$(GNU_INSTALL_ROOT)$(GNU_PREFIX)-objcopy.exe"
SIZE    := "$(GNU_INSTALL_ROOT)$(GNU_PREFIX)-size.exe"

LINKER_SCRIPT := $(SDK_ROOT)/modules/nrfx/mdk/nrf52840_xxaa.ld

# Source files
SRC_FILES += \
  gcc_startup_nrf52840.S \
  system_nrf52840.c \
  app_error.c \
  app_error_handler_gcc.c \
  app_error_weak.c \
  app_util_platform.c \
  nrf_strerror.c \
  app_timer.c \
  nrf_log_backend_rtt.c \
  nrf_log_backend_serial.c \
  nrf_log_default_backends.c \
  nrf_log_frontend.c \
  nrf_log_str_formatter.c \
  nrf_memobj.c \
  nrf_atomic.c \
  nrf_balloc.c \
  nrf_ringbuf.c \
  nrf_sortlist.c \
  SEGGER_RTT.c \
  SEGGER_RTT_printf.c \
  boards.c \
  nrf_delay.c \
  rng.cpp \
  radio_phy.cpp \
  lightnet.cpp \
  main.cpp \
  sdk_config.c

# Include folders - Specifically added integration/nrfx for nrf_delay.h
INC_FOLDERS += \
  . \
  ../../include \
  ../../stack \
  $(SDK_ROOT)/modules/nrfx \
  $(SDK_ROOT)/modules/nrfx/hal \
  $(SDK_ROOT)/modules/nrfx/mdk \
  $(SDK_ROOT)/components/boards \
  $(SDK_ROOT)/components/softdevice/s140/headers \
  $(SDK_ROOT)/components/libraries/util \
  $(SDK_ROOT)/components/libraries/strerror \
  $(SDK_ROOT)/components/libraries/timer \
  $(SDK_ROOT)/components/libraries/log \
  $(SDK_ROOT)/components/libraries/log/src \
  $(SDK_ROOT)/components/libraries/log/include \
  $(SDK_ROOT)/components/libraries/memobj \
  $(SDK_ROOT)/components/libraries/atomic \
  $(SDK_ROOT)/components/libraries/balloc \
  $(SDK_ROOT)/components/libraries/ringbuf \
  $(SDK_ROOT)/components/libraries/sortlist \
  $(SDK_ROOT)/components/libraries/experimental_section_vars \
  $(SDK_ROOT)/components/libraries/delay \
  $(SDK_ROOT)/external/segger_rtt \
  $(SDK_ROOT)/components/drivers_nrf/delay \
  $(SDK_ROOT)/integration/nrfx \
  $(SDK_ROOT)/integration/nrfx/legacy \
  $(SDK_ROOT)/components/toolchain/cmsis/include

# Flags
COMMON_FLAGS := -mcpu=cortex-m4 -mthumb -mabi=aapcs -mfloat-abi=hard -mfpu=fpv4-sp-d16
COMMON_FLAGS += -ffunction-sections -fdata-sections -fno-strict-aliasing
CFLAGS += $(COMMON_FLAGS) -O2 -DNRF52840_XXAA -DBOARD_PCA10056 -DNRF52 -DNRF_LOG_ENABLED=1
CFLAGS += -DNRF_LOG_BACKEND_RTT_ENABLED=1 -DNRF_LOG_BACKEND_UART_ENABLED=0 -DAPP_TIMER_V2
CXXFLAGS += $(COMMON_FLAGS) -std=c++17 -fno-exceptions -fno-rtti
LDFLAGS += $(COMMON_FLAGS) -L"$(SDK_ROOT)/modules/nrfx/mdk" -T"$(LINKER_SCRIPT)" -Wl,--gc-sections -Wl,-Map=$(OUTPUT_DIRECTORY)/$(PROJECT_NAME).map
LIB_FILES += -lc -lnosys -lm

# Build rules
OBJECTS := $(addprefix $(OUTPUT_DIRECTORY)/,$(notdir $(SRC_FILES:.c=.o)))
OBJECTS := $(OBJECTS:.cpp=.o)
OBJECTS := $(OBJECTS:.S=.o)

# Virtual Search Paths
vpath %.c $(SDK_ROOT)/modules/nrfx/mdk \
          $(SDK_ROOT)/components/libraries/util \
          $(SDK_ROOT)/components/libraries/strerror \
          $(SDK_ROOT)/components/libraries/timer \
          $(SDK_ROOT)/components/libraries/log/src \
          $(SDK_ROOT)/components/libraries/memobj \
          $(SDK_ROOT)/components/libraries/atomic \
          $(SDK_ROOT)/components/libraries/balloc \
          $(SDK_ROOT)/components/libraries/ringbuf \
          $(SDK_ROOT)/components/libraries/sortlist \
          $(SDK_ROOT)/components/boards \
          $(SDK_ROOT)/components/drivers_nrf/delay \
          $(SDK_ROOT)/external/segger_rtt \
          .
vpath %.cpp ../../stack .
vpath %.S $(SDK_ROOT)/modules/nrfx/mdk

all: $(OUTPUT_DIRECTORY)/$(PROJECT_NAME).hex

$(OUTPUT_DIRECTORY):
	if not exist $(OUTPUT_DIRECTORY) mkdir $(OUTPUT_DIRECTORY)

$(OUTPUT_DIRECTORY)/%.o: %.c | $(OUTPUT_DIRECTORY)
	$(CC) $(CFLAGS) $(addprefix -I,$(INC_FOLDERS)) -c $< -o $@

$(OUTPUT_DIRECTORY)/%.o: %.cpp | $(OUTPUT_DIRECTORY)
	$(CXX) $(CFLAGS) $(CXXFLAGS) $(addprefix -I,$(INC_FOLDERS)) -c $< -o $@

$(OUTPUT_DIRECTORY)/%.o: %.S | $(OUTPUT_DIRECTORY)
	$(CC) $(CFLAGS) $(addprefix -I,$(INC_FOLDERS)) -c $< -o $@

$(OUTPUT_DIRECTORY)/$(PROJECT_NAME).elf: $(OBJECTS)
	$(LD) $(LDFLAGS) $(OBJECTS) -o $@ $(LIB_FILES)
	$(SIZE) $@

$(OUTPUT_DIRECTORY)/$(PROJECT_NAME).hex: $(OUTPUT_DIRECTORY)/$(PROJECT_NAME).elf
	$(OBJCOPY) -O ihex $< $@

clean:
	if exist $(OUTPUT_DIRECTORY) rd /s /q $(OUTPUT_DIRECTORY)

flash: all
	nrfjprog --program $(OUTPUT_DIRECTORY)/$(PROJECT_NAME).hex --sectorerase --verify --reset

.PHONY: all flash clean