/**
 * @file modbus_tcp.h
 * @brief Zero-copy, wire-ready Modbus TCP protocol definitions using packed structs,
 *        unions, and semantic bitfields.
 *
 * All multi-byte fields are explicitly ordered Big-Endian (high byte first) using
 * uint8_t members so structs can be cast directly onto/from raw network buffers
 * on Little-Endian CPUs (x86, ARM, ESP32, STM32) with zero alignment traps.
 */

#ifndef MODBUS_TCP_H
#define MODBUS_TCP_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// ============================================================================
// 1. PROTOCOL CONSTANTS & FUNCTION CODES
// ============================================================================

#define MODBUS_TCP_PORT             502
#define MODBUS_PROTOCOL_ID          0x0000
#define MODBUS_MBAP_HEADER_SIZE     7
#define MODBUS_MAX_PDU_SIZE         253
#define MODBUS_MAX_PACKET_SIZE      (MODBUS_MBAP_HEADER_SIZE + MODBUS_MAX_PDU_SIZE) // 260 bytes

// Standard Function Codes
typedef enum {
    MODBUS_FC_READ_COILS                = 0x01,
    MODBUS_FC_READ_DISCRETE_INPUTS      = 0x02,
    MODBUS_FC_READ_HOLDING_REGISTERS    = 0x03,
    MODBUS_FC_READ_INPUT_REGISTERS      = 0x04,
    MODBUS_FC_WRITE_SINGLE_COIL         = 0x05,
    MODBUS_FC_WRITE_SINGLE_REGISTER     = 0x06,
    MODBUS_FC_WRITE_MULTIPLE_COILS      = 0x0F,
    MODBUS_FC_WRITE_MULTIPLE_REGISTERS  = 0x10
} modbus_function_code_e;

// Standard Exception Codes
typedef enum {
    MODBUS_EX_ILLEGAL_FUNCTION          = 0x01,
    MODBUS_EX_ILLEGAL_DATA_ADDRESS      = 0x02,
    MODBUS_EX_ILLEGAL_DATA_VALUE        = 0x03,
    MODBUS_EX_SERVER_DEVICE_FAILURE     = 0x04,
    MODBUS_EX_ACKNOWLEDGE               = 0x05,
    MODBUS_EX_SERVER_DEVICE_BUSY        = 0x06,
    MODBUS_EX_GATEWAY_PATH_UNAVAILABLE  = 0x0A,
    MODBUS_EX_GATEWAY_TARGET_FAILED     = 0x0B
} modbus_exception_code_e;

#pragma pack(push, 1)

// ============================================================================
// 2. WIRE-READY PRIMITIVE UNIONS (8-BIT & 16-BIT BIG-ENDIAN)
// ============================================================================

// 16-bit Big-Endian Word (High byte at offset 0, Low byte at offset 1)
typedef union {
    uint8_t raw[2];
    struct {
        uint8_t high; // MSB (First byte on wire)
        uint8_t low;  // LSB (Second byte on wire)
    } bytes;
} modbus_be16_u;

// 8-bit Coil Byte Packing (8 Coils per byte)
typedef union {
    uint8_t raw;
    struct {
        uint8_t coil_0 : 1; // LSB: Lowest coil address in this byte
        uint8_t coil_1 : 1;
        uint8_t coil_2 : 1;
        uint8_t coil_3 : 1;
        uint8_t coil_4 : 1;
        uint8_t coil_5 : 1;
        uint8_t coil_6 : 1;
        uint8_t coil_7 : 1; // MSB: Highest coil address in this byte
    } bits;
} modbus_coil_byte_u;

// ============================================================================
// 3. STATIC 7-BYTE MBAP HEADER (Bytes 0–6)
// ============================================================================

// Bytes 0–1: Transaction Identifier
typedef union {
    uint8_t raw[2];
    struct {
        uint8_t high; // Byte 0
        uint8_t low;  // Byte 1
    } bytes;
    struct {
        uint8_t seq_high  : 4; // Upper 4 bits of 12-bit rolling counter
        uint8_t client_id : 4; // 4-bit client/socket tag (MSB of Byte 0)
        uint8_t seq_low   : 8; // Lower 8 bits of 12-bit rolling counter (Byte 1)
    } fields;
} modbus_trans_id_u;

// Bytes 2–3: Protocol Identifier (Always 0x0000 for Modbus)
typedef union {
    uint8_t raw[2];
    struct {
        uint8_t high; // Byte 2: 0x00
        uint8_t low;  // Byte 3: 0x00
    } bytes;
} modbus_proto_id_u;

// Bytes 4–5: Length Field (Remaining bytes: Unit ID + PDU)
typedef union {
    uint8_t raw[2];
    struct {
        uint8_t high; // Byte 4
        uint8_t low;  // Byte 5
    } bytes;
} modbus_length_u;

// Byte 6: Unit / Slave Identifier
typedef union {
    uint8_t raw;
    struct {
        uint8_t slave_addr : 8; // 0 = Broadcast, 1–247 = Slave ID, 255 = TCP Gateway
    } fields;
} modbus_unit_id_u;

// Complete 7-Byte MBAP Header
typedef struct {
    modbus_trans_id_u transaction; // Bytes 0–1
    modbus_proto_id_u protocol;    // Bytes 2–3
    modbus_length_u   length;      // Bytes 4–5
    modbus_unit_id_u  unit;        // Byte 6
} modbus_mbap_header_t;

// ============================================================================
// 4. VARIABLE PDU PAYLOADS (Bytes 7–259)
// ============================================================================

// Byte 7: Function Code & Exception Flag
typedef union {
    uint8_t raw;
    struct {
        uint8_t code     : 7; // Bits 0–6: Base Function Code (0x01–0x7F)
        uint8_t is_error : 1; // Bit 7 (MSB): 0 = Normal, 1 = Exception (FC | 0x80)
    } fields;
} modbus_func_code_u;

// FC 01, 02, 03, 04: Read Coils / Discrete Inputs / Holding / Input Registers (Request)
typedef struct {
    modbus_be16_u start_address;
    modbus_be16_u quantity;
} modbus_read_req_t;

// FC 01, 02, 03, 04: Read Response
typedef struct {
    uint8_t byte_count;
    union {
        uint8_t            raw[250];
        modbus_coil_byte_u coils[250];     // Use for FC 01 / FC 02
        modbus_be16_u      registers[125]; // Use for FC 03 / FC 04
    } payload;
} modbus_read_resp_t;

// FC 05, 06: Write Single Coil / Single Register (Request & Echo Response)
typedef struct {
    modbus_be16_u address;
    union {
        modbus_be16_u reg;      // FC 06: 16-bit register value
        struct {
            uint8_t state;      // FC 05: 0xFF = ON, 0x00 = OFF
            uint8_t reserved;   // FC 05: Always 0x00
        } coil;
    } value;
} modbus_write_single_t;

// FC 15 (0x0F), 16 (0x10): Write Multiple Coils / Registers (Request)
typedef struct {
    modbus_be16_u start_address;
    modbus_be16_u quantity;
    uint8_t       byte_count;
    union {
        uint8_t            raw[246];
        modbus_coil_byte_u coils[246];     // Use for FC 15 (0x0F)
        modbus_be16_u      registers[123]; // Use for FC 16 (0x10)
    } payload;
} modbus_write_mult_req_t;

// FC 15 (0x0F), 16 (0x10): Write Multiple Coils / Registers (Response)
typedef struct {
    modbus_be16_u start_address;
    modbus_be16_u quantity;
} modbus_write_mult_resp_t;

// Exception Response (When function.fields.is_error == 1)
typedef union {
    uint8_t raw;
    struct {
        uint8_t code      : 7; // Exception code (see modbus_exception_code_e)
        uint8_t is_vendor : 1; // 0 = Standard Modbus Exception, 1 = Device-specific
    } fields;
} modbus_exception_u;

// Complete PDU (1-byte Function Code + up to 252-byte Data Union)
typedef struct {
    modbus_func_code_u function;
    union {
        modbus_read_req_t        read_req;
        modbus_read_resp_t       read_resp;
        modbus_write_single_t    write_single;
        modbus_write_mult_req_t  write_mult_req;
        modbus_write_mult_resp_t write_mult_resp;
        modbus_exception_u       exception;
        uint8_t                  raw[252];
    } data;
} modbus_pdu_t;

// ============================================================================
// 5. COMPLETE MODBUS TCP PACKET
// ============================================================================

typedef struct {
    modbus_mbap_header_t header; // Static 7 bytes
    modbus_pdu_t         pdu;    // Variable 2 to 253 bytes
} modbus_tcp_packet_t;

#pragma pack(pop)

// ============================================================================
// 6. ZERO-OVERHEAD INLINE HELPER FUNCTIONS
// ============================================================================

/** Set any 16-bit Big-Endian field from a host uint16_t */
static inline void modbus_set_be16(modbus_be16_u *field, uint16_t val) {
    field->bytes.high = (uint8_t)((val >> 8) & 0xFF);
    field->bytes.low  = (uint8_t)(val & 0xFF);
}

/** Read any 16-bit Big-Endian field into a host uint16_t */
static inline uint16_t modbus_get_be16(const modbus_be16_u *field) {
    return (uint16_t)(((uint16_t)field->bytes.high << 8) | field->bytes.low);
}

/** Set MBAP Length field (pdu_byte_len = total bytes in PDU including function code) */
static inline void modbus_set_pdu_length(modbus_tcp_packet_t *pkt, uint16_t pdu_byte_len) {
    uint16_t total_following = 1 + pdu_byte_len; // 1 byte Unit ID + PDU
    pkt->header.length.bytes.high = (uint8_t)((total_following >> 8) & 0xFF);
    pkt->header.length.bytes.low  = (uint8_t)(total_following & 0xFF);
}

/** Get expected remaining PDU size from a received 7-byte MBAP header */
static inline uint16_t modbus_get_pdu_length(const modbus_mbap_header_t *hdr) {
    uint16_t total_following = ((uint16_t)hdr->length.bytes.high << 8) | hdr->length.bytes.low;
    return (total_following > 0) ? (total_following - 1) : 0;
}

/** Get exact total wire length to transmit (6 bytes before length + length field) */
static inline uint16_t modbus_get_wire_length(const modbus_tcp_packet_t *pkt) {
    uint16_t total_following = ((uint16_t)pkt->header.length.bytes.high << 8) | pkt->header.length.bytes.low;
    return 6 + total_following;
}

#ifdef __cplusplus
}
#endif

#endif // MODBUS_TCP_H

