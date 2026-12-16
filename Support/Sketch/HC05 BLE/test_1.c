#include "bt_hc05.h"

int main(void) {
    // ... System clock & irq() dispatcher initialization ...

    // 1. Initialize USART2 for BT05 at 9600 bps
    HC05_Handler bt = HC05_enable(9600);

    // 2. Send an AT test command (only works while BLE is disconnected)
    bt.run->send(&bt.par, "AT\r\n");

    // Or configure the module name using the built-in helper:
    // bt.run->set_name(&bt.par, "STM32_BT05");

    while (1) {
        // 3. Poll for incoming AT responses or BLE data
        if (bt.run->available()) {
            const char *msg = bt.run->read();
            
            // Echo received message back over BLE (wait until TX isn't busy)
            while (bt.run->is_busy());
            bt.run->send(&bt.par, msg);
        }
    }
}
