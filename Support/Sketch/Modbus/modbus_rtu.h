/**
 * @file modbus_rtu.h
 * @brief Zero-copy, wire-ready Modbus RTU (Serial RS-485 / RS-232) definitions.
 *
 * Reuses modbus_pdu_t from modbus_tcp.h and adds the 1-byte Slave Address and
 * 2-byte Little-Endian CRC-16 checksum with fast inline framing helpers.
 */

#ifndef MODBUS_RTU_H
#define MODBUS_RTU_H

#include "modbus_tcp.h" // Reuses modbus_pdu_t, modbus_be16_u, and Function Code enums

#ifdef __cplusplus
extern "C" {
#endif

// ============================================================================
// 1. MODBUS RTU CONSTANTS & WIRE-ORDER UNIONS
// ============================================================================

#define MODBUS_RTU_MIN_FRAME_SIZE   4   // 1-byte Addr + 1-byte FC + 2-byte CRC
#define MODBUS_RTU_MAX_FRAME_SIZE   256 // 1-byte Addr + 253-byte PDU + 2-byte CRC
#define MODBUS_RTU_BROADCAST_ADDR   0x00

#pragma pack(push, 1)

// 16-bit Little-Endian Word (Used strictly for Modbus RTU CRC-16: Low byte first)
typedef union {
    uint8_t raw[2];
    struct {
        uint8_t low;  // LSB (First CRC byte on wire)
        uint8_t high; // MSB (Second CRC byte on wire)
    } bytes;
} modbus_le16_u;

// Complete Modbus RTU Frame Buffer
typedef struct {
    uint8_t      slave_addr; // 0 = Broadcast, 1–247 = Target Slave Device
    modbus_pdu_t pdu;        // Variable 2 to 253 bytes (CRC immediately follows active PDU)
    modbus_le16_u crc_pad;   // Ensures 256-byte max capacity when PDU is full (253 bytes)
} modbus_rtu_frame_t;

#pragma pack(pop)

// ============================================================================
// 2. FAST MODBUS CRC-16 CALCULATOR (Polynomial 0xA001, Init 0xFFFF)
// ============================================================================

/** Compute standard Modbus RTU CRC-16 over a raw byte buffer */
static inline uint16_t modbus_rtu_crc16(const uint8_t *buf, size_t len) {
    uint16_t crc = 0xFFFF;
    for (size_t i = 0; i < len; i++) {
        crc ^= (uint16_t)buf[i];
        for (uint8_t bit = 0; bit < 8; bit++) {
            if (crc & 0x0001) {
                crc = (crc >> 1) ^ 0xA001;
            } else {
                crc >>= 1;
            }
        }
    }
    return crc;
}

// ============================================================================
// 3. ZERO-OVERHEAD RTU FRAMING & VALIDATION HELPERS
// ============================================================================

/**
 * @brief Appends the 2-byte Little-Endian CRC-16 immediately after the active PDU
 *        and returns the exact total wire length to transmit over UART/RS-485.
 *
 * @param frame        Pointer to populated modbus_rtu_frame_t
 * @param pdu_byte_len Number of active bytes in frame->pdu (1 byte FC + data bytes)
 * @return Total frame size in bytes (1 + pdu_byte_len + 2)
 */
static inline uint16_t modbus_rtu_finalize(modbus_rtu_frame_t *frame, uint16_t pdu_byte_len) {
    uint16_t payload_len = 1 + pdu_byte_len; // Slave Address + active PDU
    uint8_t *raw_bytes   = (uint8_t *)frame;
    uint16_t crc         = modbus_rtu_crc16(raw_bytes, payload_len);

    // Place CRC in Little-Endian order directly after the last active PDU byte
    modbus_le16_u *crc_slot = (modbus_le16_u *)(raw_bytes + payload_len);
    crc_slot->bytes.low     = (uint8_t)(crc & 0xFF);
    crc_slot->bytes.high    = (uint8_t)((crc >> 8) & 0xFF);

    return payload_len + 2;
}

/**
 * @brief Validates the CRC-16 of a received RTU frame buffer.
 *
 * @param rx_buf   Pointer to raw UART receive buffer
 * @param rx_len   Total number of bytes received
 * @return 1 if CRC is valid and frame meets minimum length, 0 otherwise
 */
static inline uint8_t modbus_rtu_validate(const uint8_t *rx_buf, size_t rx_len) {
    if (rx_len < MODBUS_RTU_MIN_FRAME_SIZE || rx_len > MODBUS_RTU_MAX_FRAME_SIZE) {
        return 0;
    }

    uint16_t calc_crc = modbus_rtu_crc16(rx_buf, rx_len - 2);
    const modbus_le16_u *rx_crc = (const modbus_le16_u *)(rx_buf + rx_len - 2);
    uint16_t wire_crc = ((uint16_t)rx_crc->bytes.high << 8) | rx_crc->bytes.low;

    return (calc_crc == wire_crc) ? 1 : 0;
}

#ifdef __cplusplus
}
#endif

#endif // MODBUS_RTU_H


