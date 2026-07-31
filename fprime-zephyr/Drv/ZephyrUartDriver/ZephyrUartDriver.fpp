module Zephyr {

  passive component ZephyrUartDriver {
    import Drv.ByteStreamDriver

    @ Polled sched-in for reading UART
    sync input port schedIn: Svc.Sched

    @ Runtime baud rate change (FSW-154: operator baud alignment for the GNSS
    @ receiver, GNSSManager SDD 3.2.4). No-op until configure() has bound a
    @ device. Guarded: serializes against send/recv/sched on the same mutex.
    guarded input port rateIn: Zephyr.UartRate

    @Allocate new buffer
    output port allocate: Fw.BufferGet

    @return the allocated buffer
    output port deallocate: Fw.BufferSend
  }
}
