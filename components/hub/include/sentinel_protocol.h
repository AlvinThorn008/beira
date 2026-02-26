#ifndef SENTINEL_PROTOCOL_H
#define SENTINEL_PROTOCOL_H

#include <stdint.h>

// ==============================================================================
// 1. PHYSICAL LAYER CONSTANTS
// ==============================================================================
#define SENTINEL_BAUD_RATE    115200
#define SENTINEL_START_BYTE   0x7E
#define SENTINEL_END_BYTE     0x7F
#define SENTINEL_BROADCAST_ID 0xFF
#define SENTINEL_CRC_POLY     0x07 

// ==============================================================================
// 2. COMMAND REGISTRY
// ==============================================================================
#define CMD_PING        0x01 
#define CMD_RESET       0x02 
#define CMD_ACK         0x06 
#define CMD_NACK        0x15 

// --- VISUAL & LCD COMMANDS ---
#define CMD_IMG_TRIG    0x10  // [NEW] Trigger LCD Image (Payload: Image ID)
#define CMD_LED_SET     0x20  // Set RGB Color
#define CMD_ANIM_START  0x21  // Trigger Animation

// --- TELEMETRY ---
#define CMD_GET_SENSORS 0x41  

// --- SAFETY ---
#define CMD_EMERGENCY   0x99  

// ==============================================================================
// 3. ANIMATION & IMAGE REGISTRY
// ==============================================================================
#define ANIM_WAVE       0xB2
#define ANIM_GOAL_HOME  0xA1

// LCD Image IDs (Stored on Seat SD Card)
#define IMG_LOGO        0x00
#define IMG_GOAL        0x01
#define IMG_VOTE_MVP    0x02

#define MAX_PAYLOAD     32

// ==============================================================================
// 4. PACKET STRUCTURES
// ==============================================================================

// --- TYPE A: COMMAND PACKET (Hub -> Seat) ---
typedef struct __attribute__((packed)) {
    uint8_t start_byte;   
    uint8_t target_id;    
    uint8_t cmd_id;       
    uint8_t payload_len;  
    uint8_t payload[MAX_PAYLOAD];  
    uint8_t crc;          
    uint8_t end_byte;     
} Sentinel_Request_t;

// Updated to include VOTING DATA
// --- TYPE B: TELEMETRY RESPONSE (Seat Master ESP -> STM32 Hub) --- 
typedef struct __attribute__((packed)) {
    uint8_t start_byte;   // 0x7E
    uint8_t seat_id;      // Unique Node ID
    uint8_t cmd_id;       // 0x41 (GET_SENSORS)
    uint8_t len;          // 0x06 (Now 6 bytes of payload!)
    
    // --- SENSOR PAYLOAD (6 Bytes) ---
    uint16_t cup_weight;   // 2 Bytes: Raw grams from Load Cell
    uint8_t  temperature;  // 1 Byte: Thermistor reading (e.g., in Celsius)
    uint8_t  noise_level;  // 1 Byte: Mic amplitude (0-255)
    
    // 1 Byte: Bitmask for boolean sensors
    // Bit 0: Occupancy from ToF (1 = Sitting, 0 = Empty)
    // Bit 1: RFID Tag Detect (1 = Drink Present, 0 = No Cup)
    uint8_t  status_flags; 
    
    uint8_t  vote_data;    // 1 Byte: Polling Input (0=None, 1=A, 2=B)
    
    uint8_t crc;          // CRC-8 of Bytes 1 through 9
    uint8_t end_byte;     // 0x7F
} Sentinel_Sensor_Response_t;

#endif // SENTINEL_PROTOCOL_H