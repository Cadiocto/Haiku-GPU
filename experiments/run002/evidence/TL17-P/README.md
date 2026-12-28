# TL17-P · Совместная проверка нативных компонентов

Компоненты от b121e0131b4cb60a8b7fbcb09c6898adb560b493 с новым запуском build-media.sh, verify-media.py и check-streams.py. Входы RenkuOS/Source 1bc93cc8, libva 217da1c2, FFmpeg a44ab442. При запуске ожидается очередь за Live №118. Пакеты и установленная RC2 не меняются.

На Linux с Python 3.12 выполнены python3 -B experiments/run002/evidence/TL17-P/check.py и python3 -B experiments/run002/integration/check-streams.py experiments/run002/evidence/TL17-O/va-transport.log --require-transport. Код 0 у обеих проверок. Результаты реальной пользовательской DSO с тестовой заменой ioctl сравниваются с отдельным эталонным VA. Пять искажений отклонены. Синтетические кадры не подтверждают VCS. Проверка загрузки медиа в ОС ещё не выполнена.

На экспорте M вызов bash experiments/run002/evidence/TL15-E/cp35.sh вернул 3 из-за отсутствия истории. 110 из 221 объектов совпали с локальными. Остальные 111 получены через GitHub с 6ad37a384037100e5f5d0fbecedf7a82af5bf10c и проверены по Git blob. После распаковки cp35-replay-inputs.tar.xz выполнена штатная команда CP35_REFERENCE_KIT=KIT bash experiments/run002/review/replay-cp35.sh --dir CP35. Совпало 221 из 221, код 0. Повтор с историей включён в Live.
