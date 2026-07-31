// ======================================================================
// \title  ZephyrUartDriver.cpp
// \author ethanchee
// \brief  cpp file for ZephyrUartDriver component implementation class
// ======================================================================


#include "fprime-zephyr/Drv/ZephyrUartDriver/ZephyrUartDriver.hpp"
#include "Fw/Types/BasicTypes.hpp"
#include "Fw/Types/Assert.hpp"
#include <Fw/FPrimeBasicTypes.hpp>

namespace Zephyr {

    // Longest wait for the last byte of a send to leave the pin before the
    // RS-485 receiver is switched on again: two bytes at 9600 baud
    static constexpr U32 TX_TAIL_WAIT_US = 2000;
    static constexpr U32 TX_TAIL_STEP_US = 10;

    // ----------------------------------------------------------------------
    // Construction, initialization, and destruction
    // ----------------------------------------------------------------------

    ZephyrUartDriver ::
        ZephyrUartDriver(
            const char *const compName
        ) : ZephyrUartDriverComponentBase(compName), m_dev(nullptr)
    {
    }

    ZephyrUartDriver ::
        ~ZephyrUartDriver()
    {

    }

    void ZephyrUartDriver::configure(const struct device *dev, U32 baud_rate, bool flow) {
        FW_ASSERT(dev != nullptr);
        m_dev = dev;

        if (!device_is_ready(this->m_dev)) {
            return;
        }

        struct uart_config uart_cfg = {
            .baudrate = baud_rate,
            .parity = UART_CFG_PARITY_NONE,
            .stop_bits = UART_CFG_STOP_BITS_1,
            .data_bits = UART_CFG_DATA_BITS_8,
            .flow_ctrl = UART_CFG_FLOW_CTRL_NONE,
        };

        if(flow){
            uart_cfg.flow_ctrl = UART_CFG_FLOW_CTRL_RS485;
        }
        uart_configure(this->m_dev, &uart_cfg);

        ring_buf_init(&this->m_ring_buf, RING_BUF_SIZE, this->m_ring_buf_data);
        uart_irq_callback_user_data_set(this->m_dev, serial_cb, &this->m_ring_buf);

        uart_irq_rx_enable(this->m_dev);
	    uart_irq_tx_disable(this->m_dev);

        if (this->isConnected_ready_OutputPort(0)) {
            this->ready_out(0);
        }
    }

    void ZephyrUartDriver::muteReceiverDuringSend(const struct gpio_dt_spec *receiverEnable) {
        FW_ASSERT(receiverEnable != nullptr);
        this->m_receiverEnable = receiverEnable;
    }

    void ZephyrUartDriver::serial_cb(const struct device *dev, void *user_data)
    {
        struct ring_buf *ring_buf = reinterpret_cast<struct ring_buf *>(user_data);

        if (!uart_irq_update(dev)) {
            return;
        }

        if (!uart_irq_rx_ready(dev)) {
            return;
        }

        U8 c;
        // TODO: Get rid of the endless loop (in an IRQ handler!).
        while (uart_fifo_read(dev, &c, 1) == 1) {
            if (ring_buf_put(ring_buf, &c, 1) != 1) {
                // TODO: Handle properly.
                printk("UART buffer overrun\n");
            }
        }
    }

    // ----------------------------------------------------------------------
    // Handler implementations for user-defined typed input ports
    // ----------------------------------------------------------------------

    void ZephyrUartDriver ::
        schedIn_handler(
            const FwIndexType portNum,
            U32 context
        )
    {
        Fw::Buffer recv_buffer = this->allocate_out(0, SERIAL_BUFFER_SIZE);

        U32 recv_size = ring_buf_get(&this->m_ring_buf, recv_buffer.getData(), recv_buffer.getSize());
        if (recv_size == 0) {
            // No data received, deallocate buffer
            this->deallocate_out(0, recv_buffer);
        } else {
            recv_buffer.setSize(recv_size);
            recv_out(0, recv_buffer, Drv::ByteStreamStatus::OP_OK);
        }
    }

    void ZephyrUartDriver ::
        rateIn_handler(
            const FwIndexType portNum,
            U32 rate
        )
    {
        // No-op when configure() never bound a device (e.g. boards whose
        // devicetree omits this driver's alias -- FSW-154 single image)
        if ((this->m_dev == nullptr) || !device_is_ready(this->m_dev)) {
            return;
        }

        // Let any in-flight transmission finish shifting out before touching
        // the peripheral: uart_poll_out returns on FIFO acceptance, not line
        // idle, and reconfiguring mid-shift truncates the sender's last bytes
        // (e.g. the SERIALCONFIG command that precedes a GNSS baud change --
        // found by INT-07). 50 ms covers a full command line even at 9600.
        k_msleep(50);

        struct uart_config uart_cfg = {
            .baudrate = rate,
            .parity = UART_CFG_PARITY_NONE,
            .stop_bits = UART_CFG_STOP_BITS_1,
            .data_bits = UART_CFG_DATA_BITS_8,
            .flow_ctrl = UART_CFG_FLOW_CTRL_NONE,
        };
        uart_irq_rx_disable(this->m_dev);
        (void)uart_configure(this->m_dev, &uart_cfg);
        uart_irq_rx_enable(this->m_dev);
        // Ring buffer contents from the old rate are stale bytes; downstream
        // parsers must resync (the GNSS parser does).
    }

    Drv::ByteStreamStatus ZephyrUartDriver ::
        send_handler(
            const FwIndexType portNum,
            Fw::Buffer &sendBuffer
        )
    {
        // Half-duplex RS-485: with the receiver on, every byte sent comes back in.
        // schedIn then has data during each send and waits for this (guarded)
        // handler through recvReturnIn, for the whole frame. So the receiver is
        // off (/RE high) while the frame goes out.
        const bool mute = (this->m_receiverEnable != nullptr);
        if (mute) {
            (void)gpio_pin_set_raw(this->m_receiverEnable->port, this->m_receiverEnable->pin, 1);
        }
        for (U32 i = 0; i < sendBuffer.getSize(); i++) {
            uart_poll_out(this->m_dev, sendBuffer.getData()[i]);
        }
        if (mute) {
            // uart_poll_out returns with the last bytes still in the shifter: listen
            // again only when they have left the pin, or after TX_TAIL_WAIT_US
            for (U32 waited = 0; (uart_irq_tx_complete(this->m_dev) <= 0) && (waited < TX_TAIL_WAIT_US);
                 waited += TX_TAIL_STEP_US) {
                k_busy_wait(TX_TAIL_STEP_US);
            }
            (void)gpio_pin_set_raw(this->m_receiverEnable->port, this->m_receiverEnable->pin, 0);
        }
        return Drv::ByteStreamStatus::OP_OK;
    }

    void ZephyrUartDriver ::recvReturnIn_handler(const FwIndexType portNum, Fw::Buffer &returnBuffer) {
        this->deallocate_out(0, returnBuffer);
    }

} // end namespace Zephyr
