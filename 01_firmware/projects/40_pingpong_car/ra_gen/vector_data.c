/* generated vector source file - do not edit */
#include "bsp_api.h"
/* Do not build these data structures if no interrupts are currently allocated because IAR will have build errors. */
#if VECTOR_DATA_IRQ_COUNT > 0
        BSP_DONT_REMOVE const fsp_vector_t g_vector_table[BSP_ICU_VECTOR_NUM_ENTRIES] BSP_PLACE_IN_SECTION(BSP_SECTION_APPLICATION_VECTORS) =
        {
                        [0] = glcdc_line_detect_isr, /* GLCDC LINE DETECT (Specified line) */
            [1] = sci_b_uart_rxi_isr, /* SCI9 RXI (Receive data full) */
            [2] = sci_b_uart_txi_isr, /* SCI9 TXI (Transmit data empty) */
            [3] = sci_b_uart_tei_isr, /* SCI9 TEI (Transmit end) */
            [4] = sci_b_uart_eri_isr, /* SCI9 ERI (Receive error) */
            [5] = sci_b_i2c_txi_isr, /* SCI0 TXI (Transmit data empty) */
            [6] = sci_b_i2c_tei_isr, /* SCI0 TEI (Transmit end) */
            [7] = sci_b_i2c_rxi_isr, /* SCI0 RXI (Receive data full) */
            [8] = ceu_isr, /* CEU CEUI (CEU interrupt) */
            [9] = rm_ethosu_isr, /* NPU IRQ (NPU IRQ) */
            [10] = sdhimmc_accs_isr, /* SDHIMMC0 ACCS (Card access) */
            [11] = sdhimmc_card_isr, /* SDHIMMC0 CARD (Card detect) */
            [12] = dmac_int_isr, /* DMAC1 INT (DMAC1 transfer end) */
            [13] = drw_int_isr, /* DRW INT (DRW interrupt) */
            [14] = r_icu_isr, /* ICU IRQ15 (External pin interrupt 15) */
            [15] = r_icu_isr, /* ICU IRQ13 (External pin interrupt 13) */
            [16] = r_icu_isr, /* ICU IRQ12 (External pin interrupt 12) */
            [17] = r_icu_isr, /* ICU IRQ28 (External pin interrupt 28) */
            [18] = iic_master_rxi_isr, /* IIC0 RXI (Receive data full) */
            [19] = iic_master_txi_isr, /* IIC0 TXI (Transmit data empty) */
            [20] = iic_master_tei_isr, /* IIC0 TEI (Transmit end) */
            [21] = iic_master_eri_isr, /* IIC0 ERI (Transfer error) */
        };
        #if BSP_FEATURE_ICU_HAS_IELSR
        const bsp_interrupt_event_t g_interrupt_event_link_select[BSP_ICU_VECTOR_NUM_ENTRIES] =
        {
            [0] = BSP_PRV_VECT_ENUM(EVENT_GLCDC_LINE_DETECT,GROUP0), /* GLCDC LINE DETECT (Specified line) */
            [1] = BSP_PRV_VECT_ENUM(EVENT_SCI9_RXI,GROUP1), /* SCI9 RXI (Receive data full) */
            [2] = BSP_PRV_VECT_ENUM(EVENT_SCI9_TXI,GROUP2), /* SCI9 TXI (Transmit data empty) */
            [3] = BSP_PRV_VECT_ENUM(EVENT_SCI9_TEI,GROUP3), /* SCI9 TEI (Transmit end) */
            [4] = BSP_PRV_VECT_ENUM(EVENT_SCI9_ERI,GROUP4), /* SCI9 ERI (Receive error) */
            [5] = BSP_PRV_VECT_ENUM(EVENT_SCI0_TXI,GROUP5), /* SCI0 TXI (Transmit data empty) */
            [6] = BSP_PRV_VECT_ENUM(EVENT_SCI0_TEI,GROUP6), /* SCI0 TEI (Transmit end) */
            [7] = BSP_PRV_VECT_ENUM(EVENT_SCI0_RXI,GROUP7), /* SCI0 RXI (Receive data full) */
            [8] = BSP_PRV_VECT_ENUM(EVENT_CEU_CEUI,GROUP0), /* CEU CEUI (CEU interrupt) */
            [9] = BSP_PRV_VECT_ENUM(EVENT_NPU_IRQ,GROUP1), /* NPU IRQ (NPU IRQ) */
            [10] = BSP_PRV_VECT_ENUM(EVENT_SDHIMMC0_ACCS,GROUP2), /* SDHIMMC0 ACCS (Card access) */
            [11] = BSP_PRV_VECT_ENUM(EVENT_SDHIMMC0_CARD,GROUP3), /* SDHIMMC0 CARD (Card detect) */
            [12] = BSP_PRV_VECT_ENUM(EVENT_DMAC1_INT,GROUP4), /* DMAC1 INT (DMAC1 transfer end) */
            [13] = BSP_PRV_VECT_ENUM(EVENT_DRW_INT,GROUP5), /* DRW INT (DRW interrupt) */
            [14] = BSP_PRV_VECT_ENUM(EVENT_ICU_IRQ15,GROUP6), /* ICU IRQ15 (External pin interrupt 15) */
            [15] = BSP_PRV_VECT_ENUM(EVENT_ICU_IRQ13,GROUP7), /* ICU IRQ13 (External pin interrupt 13) */
            [16] = BSP_PRV_VECT_ENUM(EVENT_ICU_IRQ12,GROUP0), /* ICU IRQ12 (External pin interrupt 12) */
            [17] = BSP_PRV_VECT_ENUM(EVENT_ICU_IRQ28,GROUP1), /* ICU IRQ28 (External pin interrupt 28) */
            [18] = BSP_PRV_VECT_ENUM(EVENT_IIC0_RXI,GROUP2), /* IIC0 RXI (Receive data full) */
            [19] = BSP_PRV_VECT_ENUM(EVENT_IIC0_TXI,GROUP3), /* IIC0 TXI (Transmit data empty) */
            [20] = BSP_PRV_VECT_ENUM(EVENT_IIC0_TEI,GROUP4), /* IIC0 TEI (Transmit end) */
            [21] = BSP_PRV_VECT_ENUM(EVENT_IIC0_ERI,GROUP5), /* IIC0 ERI (Transfer error) */
        };
        #endif
        #endif
