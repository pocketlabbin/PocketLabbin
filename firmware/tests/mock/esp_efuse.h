#pragma once
typedef __SIZE_TYPE__ size_t;
#define ESP_OK 0
#define EFUSE_BLK3 3
extern "C" int esp_efuse_read_block(int,void *,size_t,size_t);
