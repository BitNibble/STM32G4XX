#include "modbus_tcp.h"

void example_usage(int sock) {
    // --- 1. BUILD & TRANSMIT READ HOLDING REGISTERS (FC 0x03) ---
    modbus_tcp_packet_t tx = {0};
    tx.header.transaction.fields.client_id = 1;
    tx.header.transaction.fields.seq_low   = 10;
    tx.header.unit.fields.slave_addr       = 1;

    tx.pdu.function.fields.code = MODBUS_FC_READ_HOLDING_REGISTERS;
    modbus_set_be16(&tx.pdu.data.read_req.start_address, 0x0000);
    modbus_set_be16(&tx.pdu.data.read_req.quantity, 2);

    modbus_set_pdu_length(&tx, 1 + sizeof(modbus_read_req_t)); // 5-byte PDU -> 12-byte packet
    send(sock, &tx, modbus_get_wire_length(&tx), 0);

    // --- 2. RECEIVE & ZERO-COPY DECODE ---
    uint8_t rx_buf[MODBUS_MAX_PACKET_SIZE];
    int n = recv(sock, rx_buf, sizeof(rx_buf), 0);

    if (n >= 9) {
        const modbus_tcp_packet_t *rx = (const modbus_tcp_packet_t *)rx_buf;

        if (rx->pdu.function.fields.is_error) {
            uint8_t err = rx->pdu.data.exception.fields.code;
            // Handle Modbus exception
        } else if (rx->pdu.function.fields.code == MODBUS_FC_READ_HOLDING_REGISTERS) {
            uint16_t reg0 = modbus_get_be16(&rx->pdu.data.read_resp.payload.registers[0]);
            uint16_t reg1 = modbus_get_be16(&rx->pdu.data.read_resp.payload.registers[1]);
        }
    }
}

