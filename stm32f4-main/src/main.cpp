#include <cstdint>
#include <cstring>

extern "C" {
    #include "FreeRTOS.h"
    #include "task.h"
}

#include "stm32f4.hpp"
#include "rcc.hpp"
#include "dma.hpp"
#include "tim.hpp"
#include "usart.hpp"
#include "spi.hpp"
#include "gpio.hpp"
#include "nvic.hpp"

#include "dshot.hpp"
#include "init.hpp"
#include "rtos_tasks.hpp"
#include "kiss_telemetry.hpp"

constexpr DmaStreamConfig dma1s3config { //SPI2 RX - FOR IMU
    PeripheralBaseAddr::DMA1_BASEADDR,
    DMA_SETUP::STREAM_3,
    DmaChannel::ch0,
    DmaDirection::per_to_mem,
    DmaPriority::medium,
    DmaMode::single,
    DmaMSIZE::byte,
    DmaPSIZE::byte,
    DMA_SETUP::SPI_NDTR_VAL
};

constexpr DmaStreamConfig dma1s4config { //SPI2 TX - FOR IMU
    PeripheralBaseAddr::DMA1_BASEADDR,
    DMA_SETUP::STREAM_4,
    DmaChannel::ch0,
    DmaDirection::mem_to_per,
    DmaPriority::low,
    DmaMode::single,
    DmaMSIZE::byte,
    DmaPSIZE::byte,
    DMA_SETUP::SPI_NDTR_VAL
};

constexpr DmaStreamConfig dma2s1config { // TIM1 CH1 - FOR M1 MOTOR
    PeripheralBaseAddr::DMA2_BASEADDR,
    DMA_SETUP::STREAM_1,
    DmaChannel::ch6,
    DmaDirection::mem_to_per,
    DmaPriority::very_high,
    DmaMode::single,
    DmaMSIZE::half_word,
    DmaPSIZE::half_word,
    DMA_SETUP::DSHOT_NDTR_VAL
};

constexpr DmaStreamConfig dma2s2config { // TIM1 CH2 - FOR M2 MOTOR
    PeripheralBaseAddr::DMA2_BASEADDR,
    DMA_SETUP::STREAM_2,
    DmaChannel::ch6,
    DmaDirection::mem_to_per,
    DmaPriority::very_high,
    DmaMode::single,
    DmaMSIZE::half_word,
    DmaPSIZE::half_word,
    DMA_SETUP::DSHOT_NDTR_VAL
};

constexpr DmaStreamConfig dma2s6config { // TIM1 CH3 - FOR M3 MOTOR
    PeripheralBaseAddr::DMA2_BASEADDR,
    DMA_SETUP::STREAM_6,
    DmaChannel::ch6,
    DmaDirection::mem_to_per,
    DmaPriority::very_high,
    DmaMode::single,
    DmaMSIZE::half_word,
    DmaPSIZE::half_word,
    DMA_SETUP::DSHOT_NDTR_VAL
};

constexpr DmaStreamConfig dma2s4config { // TIM1 CH4 - FOR M4 MOTOR
    PeripheralBaseAddr::DMA2_BASEADDR,
    DMA_SETUP::STREAM_4,
    DmaChannel::ch6,
    DmaDirection::mem_to_per,
    DmaPriority::very_high,
    DmaMode::single,
    DmaMSIZE::half_word,
    DmaPSIZE::half_word,
    DMA_SETUP::DSHOT_NDTR_VAL
};

constexpr DmaStreamConfig dma1s5config { //TELEMETRY RX
    PeripheralBaseAddr::DMA1_BASEADDR,
    DMA_SETUP::STREAM_5,
    DmaChannel::ch4,
    DmaDirection::per_to_mem,
    DmaPriority::medium,
    DmaMode::double_buffer,
    DmaMSIZE::byte,
    DmaPSIZE::byte,
    sizeof(KissTelemetry)
};

constexpr DmaStreamConfig dma2s5config { //UART1 RX - FOR ESP-RECEIVER
    PeripheralBaseAddr::DMA2_BASEADDR,
    DMA_SETUP::STREAM_5,
    DmaChannel::ch4,
    DmaDirection::per_to_mem,
    DmaPriority::medium,
    DmaMode::double_buffer,
    DmaMSIZE::byte,
    DmaPSIZE::byte,
    DMA_SETUP::UART_NDTR_VAL
};

//Pointers to objects are needed for IRQ_table, they have to be global and non-const because they are being initialized in main function
//NOLINTBEGIN(cppcoreguidelines-avoid-non-const-global-variables)
namespace IRQ_Config {
    using IRQFunc = void(*)(void);

    inline DmaStreamHandle<dma1s3config, uint8_t>* volatile dma1s3 = nullptr;
    inline DmaStreamHandle<dma2s5config, uint8_t>* volatile dma2s5 = nullptr;
    inline DmaStreamHandle<dma1s5config, uint8_t>* volatile dma1s5 = nullptr;
    inline UsartHandle* uart1 = nullptr;
    inline UsartHandle* uart2 = nullptr;
}
//NOLINTEND(cppcoreguidelines-avoid-non-const-global-variables)

// extern "C" block excluded from linter, due to freertos function breaking the rules
//NOLINTBEGIN(cppcoreguidelines-avoid-magic-numbers, cppcoreguidelines-pro-bounds-array-to-pointer-decay,hicpp-no-array-decay)
extern "C" {
    void _init(void) {}
    void vApplicationGetIdleTaskMemory( StaticTask_t **ppxIdleTaskTCBBuffer,
                                        StackType_t **ppxIdleTaskStackBuffer,
                                        uint32_t *pulIdleTaskStackSize )
    {
        static StaticTask_t xIdleTaskTCB;
        static StackType_t uxIdleTaskStack[128];

        *ppxIdleTaskTCBBuffer = &xIdleTaskTCB;
        *ppxIdleTaskStackBuffer = uxIdleTaskStack;
        *pulIdleTaskStackSize = 128;
    }

    void DMA1_Stream3_IRQHandler() { //SPI_RX
        if (IRQ_Config::dma1s3 != nullptr) {
            IRQ_Config::dma1s3->handleIRQ();
        }
    }

    void DMA1_Stream5_IRQHandler() { //TELEMETRY_RX
        if (IRQ_Config::dma1s5 != nullptr) {
            IRQ_Config::dma1s5->handleIRQ();
        }
    }

    void DMA2_Stream5_IRQHandler() { //UART_RX
        if (IRQ_Config::dma2s5 != nullptr) {
            IRQ_Config::dma2s5->handleIRQ();
        }
    }

    void USART2_IRQHandler() {
        if (IRQ_Config::uart2 != nullptr) {
            IRQ_Config::uart2->handleIRQ();
        }
    }
} //NOLINTEND(cppcoreguidelines-avoid-magic-numbers, cppcoreguidelines-pro-bounds-array-to-pointer-decay,hicpp-no-array-decay)

int main() {
    static RccHandle rcc(PeripheralBaseAddr::RCC_BASEADDR);
    
    static GpioHandle gpioA(PeripheralBaseAddr::GPIOA_BASEADDR);
    static GpioHandle gpioB(PeripheralBaseAddr::GPIOB_BASEADDR);
    static GpioHandle gpioC(PeripheralBaseAddr::GPIOC_BASEADDR);

    static DmaStreamHandle<dma1s3config, uint8_t> dma1s3_spirx; //SPI_RX
    static DmaStreamHandle<dma1s4config, uint8_t> dma1s4_spitx; //SPI_TX
    static DmaStreamHandle<dma2s5config, uint8_t> dma2s5_uartrx; //UART_RX
    static DmaStreamHandle<dma2s1config, uint16_t> dma2s1_m1; //TIM1_CH1
    static DmaStreamHandle<dma2s2config, uint16_t> dma2s2_m2; //TIM1_CH2
    static DmaStreamHandle<dma2s6config, uint16_t> dma2s6_m3; //TIM1_CH3
    static DmaStreamHandle<dma2s4config, uint16_t> dma2s4_m4; //TIM1_CH4
    static DmaStreamHandle<dma1s5config, uint8_t> dma1s5_telemetry_rx; // TELEMETRY_RX

    static SpiHandle spi2(PeripheralBaseAddr::SPI2_BASEADDR, &gpioB);
    static UsartHandle uart1(PeripheralBaseAddr::USART1_BASEADDR);
    static UsartHandle uart2(PeripheralBaseAddr::USART2_BASEADDR);
    
    static Tim1Handle tim1(PeripheralBaseAddr::TIM1_BASEADDR);

    static DShot m1;
    static DShot m2;
    static DShot m3;
    static DShot m4;

    m1.registerStreamEnableFunc([]() {
        dma2s1_m1.enableStream();
    });

    m1.registerWritingFunc([](const uint16_t* src, size_t size) {
        dma2s1_m1.writeToBuffer(src, size);
    });

    m2.registerStreamEnableFunc([]() {
        dma2s2_m2.enableStream();
    });

    m2.registerWritingFunc([](const uint16_t* src, size_t size) {
        dma2s2_m2.writeToBuffer(src, size);
    });

    m3.registerStreamEnableFunc([]() {
        dma2s6_m3.enableStream();
    });

    m3.registerWritingFunc([](const uint16_t* src, size_t size) {
        dma2s6_m3.writeToBuffer(src, size);
    });

    m4.registerStreamEnableFunc([]() {
        dma2s4_m4.enableStream();
    });

    m4.registerWritingFunc([](const uint16_t* src, size_t size) {
        dma2s4_m4.writeToBuffer(src, size);
    });

    static Nvic nvic(PeripheralBaseAddr::NVIC_BASEADDR);

    IRQ_Config::uart1 = &uart1;
    IRQ_Config::uart2 = &uart2;
    IRQ_Config::dma1s3 = &dma1s3_spirx;
    IRQ_Config::dma1s5 = &dma1s5_telemetry_rx;
    IRQ_Config::dma2s5 = &dma2s5_uartrx;

    initClocks(rcc);
    initGpio(gpioA, gpioB, gpioC);

    tim1.init();
    
    static flightControlTaskContext flightControlTaskCtx {
        []() {
            dma1s4_spitx.disableStream();
            dma1s3_spirx.disableStream();
            
            dma1s3_spirx.enableStream();
            dma1s4_spitx.enableStream();
        },
        spi2,
        tim1,
        m1,
        m2,
        m3,
        m4
    };

    static receiverTaskContext receiverTaskCtx {
        gpioC
    };

    initTasks(&flightControlTaskCtx, &receiverTaskCtx);
    
    TaskHandle_t receiverTaskPtr = getReceiverTaskHandle();
    TaskHandle_t flightControlTaskPtr = getFlightControlTaskHandle();
    //TaskHandle_t telemetryTaskPtr = getTelemetryTaskHandle();
    
    dma1s3_spirx.init(spi2.getDataRegAddr(), flightControlTaskPtr);
    dma1s4_spitx.init(spi2.getDataRegAddr(), nullptr);
    //dma1s5_telemetry_rx.init(uart2.getDataRegAddr(), telemetryTaskPtr);
    dma2s5_uartrx.init(uart1.getDataRegAddr(), receiverTaskPtr);
    dma2s1_m1.init(tim1.getCh1Address(), nullptr);
    dma2s2_m2.init(tim1.getCh2Address(), nullptr);
    dma2s6_m3.init(tim1.getCh3Address(), nullptr);
    dma2s4_m4.init(tim1.getCh4Address(), nullptr);
    
    spi2.init(GPIOB_PINS::SPI2_SCS);
    uart1.init();
    // uart1.enableIdleLineInterrupt();

    // uart1.setDmaFunc([]() {
    //     return dma2s5_uartrx.checkBuffer();
    // });

    // uart1.setDmaResetFunc([]() {
    //     dma2s5_uartrx.disableStream();
    //     dma2s5_uartrx.enableStream();
    // });

    // uart2.init();
    // uart2.enableIdleLineInterrupt();

    // uart2.setDmaFunc([]() {
    //     return dma1s5_telemetry_rx.checkBuffer();
    // }); // Passing lambda which executes DmaStream method to avoid passing complicated template object to another class

    // uart2.setDmaResetFunc([]() {
    //     dma1s5_telemetry_rx.disableStream();
    //     dma1s5_telemetry_rx.enableStream();
    // });

    initIRQs(nvic);
    
    vTaskStartScheduler();

    while (1) {
    
    }

    return 0;
}