#pragma once
namespace pins {
constexpr unsigned DOCK_SCK_CC1101_SCK = 12;
constexpr unsigned DOCK_MOSI_CC1101_MOSI = 11;
constexpr unsigned DOCK_MISO_CC1101_MISO = 13;
constexpr unsigned DOCK_SDA = 8;
constexpr unsigned DOCK_SCL = 9;
constexpr unsigned DOCK_CS0_IRQ = 10;
constexpr unsigned DOCK_CS1_IRQ = 14;
constexpr unsigned DOCK_SEAT = 3;
constexpr unsigned DOCK_EN = 21;
constexpr unsigned CC1101_CS = 35;
constexpr unsigned CC1101_GDO0 = 36;
constexpr unsigned CC1101_GDO2 = 37;
constexpr unsigned LCD_SCLK = 39;
constexpr unsigned LCD_MOSI = 40;
constexpr unsigned LCD_CS = 41;
constexpr unsigned LCD_DC = 42;
constexpr unsigned LCD_RST = 17;
constexpr unsigned LCD_BL = 18;
constexpr unsigned USB_DM = 19;
constexpr unsigned USB_DP = 20;
constexpr unsigned VBAT_ADC = 1;
constexpr unsigned OK = 2;
constexpr unsigned UP = 4;
constexpr unsigned DOWN = 5;
constexpr unsigned LEFT = 6;
constexpr unsigned RIGHT = 7;
constexpr unsigned CENTER = 15;
constexpr unsigned BACK = 16;
constexpr unsigned PIEZO = 38;
constexpr unsigned IR_TX = 47;
constexpr unsigned IR_RX = 48;
constexpr unsigned KEY_BL = 33;
// B2 reserved input only. U5 is unfitted, so never report live charge status.
constexpr unsigned CHG_N = 34;
}
