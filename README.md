# Waveshare 3.5inch DSI LCD (H)

Комплект для проверки дисплея Waveshare **SKU 33087** на Radxa Dragon Q6A через J10 и шлейф AC005.
На Q6A с ядром `7.0.11-7-qcom` Goodix GT911 передаёт события касания в `evtest`.
Панель выводит 480×800 при 60 Гц, но изображение мерцает во всех трёх проверенных режимах DSI.
Причина мерцания и поведение после холодного старта остаются открытыми.

Скопируйте содержимое [каталога для Q6A](target/sbc/radxa_dragon_q6a/) в `~/waveshare-35h` на плате и выполните:

```sh
sudo python3 ~/waveshare-35h/install.py
```

В меню embloader появится отдельная запись **Waveshare 35H (auto)**.
Для возврата выберите прежнюю запись. Один оверлей описывает панель, питание и сенсор.
Параметры `--sync-pulse` и `--burst` добавляют пробные записи с другими режимами передачи.

- [Подключение, доставка по SSH, выбор профиля и диагностика ICN6211](docs/guides/sbc/radxa_dragon_q6a.md)
- [Исходная работа и история испытаний в репозитории платы](https://github.com/pOmelchenko/radxa_dragon_q6a/pull/2)

## Qualification issues

- Flicker and cold-start stability · [#2](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/issues/2)
- [ESP32-P4 display test and DSI profiles](target/mcu/waveshare_esp32_p4_wifi6_dev_kit/README.md) · [#4](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/issues/4)
- [BTT Pi 2 console and GT911](docs/guides/sbc/btt_pi_2.md) · [#6](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/issues/6)

Check the linked issues for scope, prerequisites and current decisions.
Only the documented test configuration carries a hardware result.

## BTT Pi 2

The [BTT Pi 2 guide](docs/guides/sbc/btt_pi_2.md) covers the universal
DSI socket, CB2 Armbian overlay and recovery. The 35H displayed a stable
console after reboot. Linux detected the GT911 on I²C2. Physical touch
and cold-start checks remain open.
