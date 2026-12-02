#ifndef CLIENT_H
#define CLIENT_H

#include <stdint.h>

#define MAX_PAYLOAD 64
#define TIMOUT 300
#define MAX_RETRY 3


//请求接口号
#define A_NAMEPLATE 0x01
#define A_SAMPLING   0x02
#define A_NOTE      0x03
#define A_DIRECT     0x20
#define A_TRACK      0x30
#define A_CONFIRM   0x40
//应答接口号
#define R_NAMEPLATE 0X81
#define R_SAMPLING  0X82
#define R_NOTE      0X83
#define R_DIRECT    0XA0
#define R_TRACK     0X80
#define R_CONFIRM   0x80
//应答状态码
#define ST_OK          0x00
#define ST_BAD_TYPE    0x01
#define ST_BAD_LEN     0x02
#define ST_MISMATCH    0x04
#define ST_NO_SAMPLE   0x05
#define ST_SEQ_CONFLICT 0x06
#define ST_BAD_VER     0x07
#define ST_NOT_READY   0x08
#define ST_LOCKED      0x09


typedef struct {
    uint16_t id;
    float current_angle;
    float target_angle;
    uint16_t light[3];
    uint8_t moving;                 /* 0 停稳 1 转动中 */
    uint8_t repair;                 /* 修复刻度 0..100 */
} sampling;

typedef struct {
    float current_angle;
    float target_angle;
    uint8_t moving;                 /* 0 停稳 1 转动中 */
} direct;


typedef struct {
    uint16_t id;
    float raw_angle[3];
    float rate;
    uint16_t shreshold;
}nameplate ;


typedef struct {
    uint16_t sample;
    uint8_t road;
    float current_angle;
    uint16_t light;
} track;

typedef struct {
    float look_maxangle[3];
    float record_maxangle[3];
    uint8_t repire;
    uint8_t turn;
} note;

typedef struct {
    uint8_t type;
    uint8_t seq;
    uint8_t data[MAX_PAYLOAD];
    size_t len;
} reply;

#endif