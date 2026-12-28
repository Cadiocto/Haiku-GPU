# Компоненты №16 и отказ при выделении RGB32

[№16, попытка 1](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52311610647) на 1b847f306548f40042ab456fdb96393f6b8b134f. Артефакт 18058397662, 1916439 байт, SHA-256 d7ec4d2c6247b785eb2c71d558116c353468f4c214bf06e9d0a49720e8a71004. Проверены CRC, source.txt, HOST и 8 OUTPUTS. На этапе проверки метода медиаплагина компилятор остановился на игнорировании результата posix_memalign (-Werror=unused-result). Вызов DSO из №15 на этом пути ещё не компилировался. Код выхода 1.

Воспроизведено локально при принудительном _FORTIFY_SOURCE=2 на том же методе. Теперь присваиваем scratch только после успешного выделения. При отказе проверены B_NO_MEMORY, нулевая длина, отсутствие публикации и восстановление следующего вызова. Предупреждение включено и для тестового аллокатора.

```bash
CXX="$PWD/experiments/run002/evidence/TL17-AJ/cxx" bash experiments/run002/media/test-va-streams.sh "$MEDIA" "$VA" --host-ffmpeg7 "$FF7" >after.log 2>&1
python3 -B experiments/run002/integration/check-streams.py after.log --require-transport --require-conversion
python3 -B tests/run002-tl17/live-inputs.py "$OS" "$MEDIA"
```

После исправления rc=0 для всех трёх команд. Семь потоков, 112 кадров, две раскладки, 672 проверки RGB32. Это исполнение на CPU с моделью VA. В образе №119 прежний участок кода, для нового декодера потребуется следующая сборка.
