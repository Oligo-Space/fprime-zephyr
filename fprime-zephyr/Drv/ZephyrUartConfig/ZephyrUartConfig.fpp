module Zephyr {

    @ Runtime UART rate change (FSW-154). Autocode-only module so components
    @ built for native unit testing may reference this port without pulling in
    @ Zephyr headers.
    port UartRate(
        rate: U32 @< New baud rate (bits/s)
    )

}
