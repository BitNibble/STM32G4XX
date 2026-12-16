#include <stdint.h>

#pragma pack(push, 1)

// ============================================================================
// 1. WIRE-READY MBAP HEADER (Bytes 0–6)
// ============================================================================

// Bytes 0–1: Transaction ID (Pre-packed Big-Endian)
typedef union {
    uint8_t raw[2];
    struct {
        uint8_t high; // Byte 0 (MSB on wire)
        uint8_t low;  // Byte 1 (LSB on wire)
    } bytes;
    struct {
        uint8_t seq_high  : 4; // Upper 4 bits of 12-bit sequence
        uint8_t client_id : 4; // 4-bit client tag (MSB of Byte 0)
        uint8_t seq_low   : 8; // Lower 8 bits of 12-bit sequence (Byte 1)
    } fields;
} modbus_trans_id_u;

// Bytes 2–3: Protocol ID (Always 0x0000)
typedef union {
    uint8_t raw[2];
    struct {
        uint8_t high; // Byte 2: 0x00
        uint8_t low;  // Byte 3: 0x00
    } bytes;
} modbus_proto_id_u;

// Bytes 4–5: Length (Unit ID + PDU byte count)
typedef union {
    uint8_t raw[2];
    struct {
        uint8_t high; // Byte 4 (MSB)
        uint8_t low;  // Byte 5 (LSB)
    } bytes;
} modbus_length_u;

// Byte 6: Unit / Slave ID
typedef union {
    uint8_t raw;
    struct {
        uint8_t slave_addr : 8; // 0 = Broadcast, 1–247 = Slave, 255 = Gateway
    } fields;
} modbus_unit_id_u;

typedef struct {
    modbus_trans_id_u transaction; // Bytes 0–1
    modbus_proto_id_u protocol;    // Bytes 2–3
    modbus_length_u   length;      // Bytes 4–5
    modbus_unit_id_u  unit;        // Byte 6
} modbus_mbap_header_t;

// ============================================================================
// 2. WIRE-READY PDU PARAMETERS (Bytes 7+)
// ============================================================================

// Byte 7: Function Code + Error Bit
typedef union {
    uint8_t raw;
    struct {
        uint8_t code     : 7; // Bits 0–6: Function Code (0x01–0x7F)
        uint8_t is_error : 1; // Bit 7 (MSB): 1 = Exception Response
    } fields;
} modbus_func_code_u;

// 16-Bit Address / Quantity / Register Word (Pre-packed Big-Endian)
typedef union {
    uint8_t raw[2];
    struct {
        uint8_t high; // First byte on wire (MSB)
        uint8_t low;  // Second byte on wire (LSB)
    } bytes;
} modbus_be16_u;

// FC 01–04: Read Request (4 bytes)
typedef struct {
    modbus_be16_u start_address;
    modbus_be16_u quantity;
} modbus_read_req_t;

// FC 05–06: Write Single Coil / Register (4 bytes)
typedef struct {
    modbus_be16_u address;
    modbus_be16_u value;
} modbus_write_single_t;

// Complete PDU
typedef struct {
    modbus_func_code_u function;
    union {
        modbus_read_req_t     read_req;
        modbus_write_single_t write_single;
        uint8_t               raw[252];
    } data;
} modbus_pdu_t;

// Complete Wire-Ready TCP Packet
typedef struct {
    modbus_mbap_header_t header;
    modbus_pdu_t         pdu;
} modbus_tcp_packet_t;

#pragma pack(pop)

