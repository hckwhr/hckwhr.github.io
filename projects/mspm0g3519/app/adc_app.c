
#include "adc_app.h"





//adc数据直接读取
// void adc_dac_init(void)
// {
//     dac_timer_init();
    
//     DL_ADC12_clearInterruptStatus(
//         ADC12_0_INST,
//         DL_ADC12_INTERRUPT_MEM0_RESULT_LOADED);

//     DL_ADC12_enableConversions(ADC12_0_INST);
//     DL_ADC12_startConversion(ADC12_0_INST);
// }

//     uint16_t adc;
//     uint32_t mv;

// void adc_dac_task(void)
// {
//  DL_ADC12_startConversion(ADC12_0_INST);
//     while (DL_ADC12_getRawInterruptStatus(
//                ADC12_0_INST,
//                DL_ADC12_INTERRUPT_MEM0_RESULT_LOADED) == 0U) {
//     }

//     adc = DL_ADC12_getMemResult(
//         ADC12_0_INST,
//         DL_ADC12_MEM_IDX_0);

   

//     mv = ((uint32_t)adc * 3300U + 2047U) / 4095U;

//     my_printf(
//         UART_0_INST,
//         "ADC=%u, Voltage=%lu mV\r\n",
//         adc,
//         (unsigned long)mv);

//          DL_ADC12_enableConversions(ADC12_0_INST);
// }

//dma + ringbuffer 
//#define ADC_DMA_SAMPLES    16
//#define ADC_RB_SAMPLES     256
//#define ADC_VREF_MV        3300

//static uint16_t adc_dma_buf[ADC_DMA_SAMPLES];

//static struct rt_ringbuffer adc_rb;
//static rt_uint8_t adc_rb_pool[ADC_RB_SAMPLES * sizeof(uint16_t)];

//static void adc_dma_start(void)
//{
//    DL_DMA_disableChannel(DMA, DMA_ADC_CHAN_ID);

//    DL_DMA_setSrcAddr(
//        DMA,
//        DMA_ADC_CHAN_ID,
//        DL_ADC12_getMemResultAddress(
//            ADC12_0_INST,
//            DL_ADC12_MEM_IDX_0));

//    DL_DMA_setDestAddr(
//        DMA,
//        DMA_ADC_CHAN_ID,
//        (uint32_t)&adc_dma_buf[0]);

//    DL_DMA_setTransferSize(
//        DMA,
//        DMA_ADC_CHAN_ID,
//        ADC_DMA_SAMPLES);

//    DL_DMA_enableChannel(
//        DMA,
//        DMA_ADC_CHAN_ID);
//}

//void adc_dac_init(void)
//{
//    dac_timer_init();

//    rt_ringbuffer_init(
//        &adc_rb,
//        adc_rb_pool,
//        sizeof(adc_rb_pool));

//    adc_dma_start();

//    NVIC_ClearPendingIRQ(ADC12_0_INST_INT_IRQN);
//    NVIC_EnableIRQ(ADC12_0_INST_INT_IRQN);

//    DL_ADC12_enableConversions(ADC12_0_INST);
//    DL_ADC12_startConversion(ADC12_0_INST);
//}

//void ADC12_0_INST_IRQHandler(void)
//{
//    switch (DL_ADC12_getPendingInterrupt(ADC12_0_INST)) {
//    case DL_ADC12_IIDX_DMA_DONE:
//    // 剩余空间不足一批（32字节）→ 丢弃本批，不写入破坏已有数据
//        if (rt_ringbuffer_space_len(&adc_rb) >= sizeof(adc_dma_buf)) {
//            rt_ringbuffer_put(
//                &adc_rb,
//                (const rt_uint8_t *)adc_dma_buf,
//                sizeof(adc_dma_buf));
//        }

//        adc_dma_start();
//        break;

//    default:
//        break;
//    }
//}

//void adc_dac_task(void)
//{
//    uint16_t raw;
//    uint16_t latest = 0;
//    uint32_t mv;
//    bool has_data = false;

//    while (rt_ringbuffer_get(
//               &adc_rb,
//               (rt_uint8_t *)&raw,
//               sizeof(raw)) == sizeof(raw)) {

//        latest = raw;
//        has_data = true;
//    }

//    if (!has_data) {
//        return;
//    }

//    mv = ((uint32_t)latest * ADC_VREF_MV + 2047) / 4095;

//    my_printf(
//        UART_0_INST,
//        "ADC=%u, Voltage=%lu mV\r\n",
//        latest,
//        (unsigned long)mv);
//}